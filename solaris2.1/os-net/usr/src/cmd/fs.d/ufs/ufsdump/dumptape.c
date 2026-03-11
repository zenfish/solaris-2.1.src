#ident	"@(#)dumptape.c	1.45	92/07/21 SMI" /* from Caltech 5.4 7/1/86 */

#include <setjmp.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/fcntl.h>
#include <sys/types.h>
#ifdef USG
#include <sys/fdio.h>		/* for FDEJECT */
#else
#include <sun/fdio.h>		/* for FDKEJECT */
#endif
#include <sys/mtio.h>
#include "dump.h"

#ifdef USG
#define	setjmp(b)	sigsetjmp((b), 1)
#define	longjmp		siglongjmp
#define	jmp_buf		sigjmp_buf
#endif

static int writesize;		/* size of malloc()ed buffer for tape */
static long lastspclrec = -1;	/* tape block number of last written header */
static int dumptoarchive = 1;	/* mark records to be archived */
static int trecno = 0;		/* next record to write in current block */
static int arch;		/* descriptor to which to write archive file */
static long inos[TP_NINOS];	/* starting inodes on each tape */
extern int ntrec;		/* blocking factor on tape */
extern int tenthsperirg;	/* tenths of an inch per inter-record gap */
extern int read(), write();
extern char *host;

/*
 * Concurrent dump mods (Caltech) - disk block reading and tape writing
 * are exported to several slave processes.  While one slave writes the
 * tape, the others read disk blocks; they pass control of the tape in
 * a ring via signals.	The parent process traverses the filesystem and
 * sends spclrec()'s and lists of daddr's to the slaves via pipes.
 */

/*
 * The req structure is used to pass commands from the parent
 * process through the pipes to the slave processes.
 *
 * XXX - we pass the number of blocks to read/write in "count"
 * and the number of bytes to read/write in "size".  Strictly
 * speaking, only "size" is required.  "size" must not be rounded
 * up to TP_BSIZE units to prevent dump from accidentally reading
 * beyond the end of the disk partition.  However, when writing
 * to tape, "size" must be rounded up.  "count" effectively holds
 * that rounded up size.  Doing it this way was easier than fixing
 * all uses of "count".
 */
struct req {
	short	count;		/* number of TP_BSIZE blocks to read/write */
	short	flag;		/* write data to archive process as well */
	daddr_t	dblk;		/* disk address to read */
	long	size;		/* number of bytes to read from disk */
};
static int reqsiz;

#define SLAVES 3		/* 1 reading pipe, 1 reading disk, 1 writing */
struct slaves {
	int	sl_slavefd;		/* pipe from master to slave */
	int	sl_slavepid;		/* slave pid; used by killall() */
	int	sl_inos;		/* inos, if this record starts tape */
	int	sl_count;		/* first header, if starting tape */
	int	sl_tapea;		/* header number, if starting tape */
	int	sl_firstrec;		/* record number of this block */
	char	(*sl_tblock)[TP_BSIZE];	/* pointer to malloc()ed tape buffer */
	struct	req *sl_req;		/* instruction packets to slave */
} slaves[SLAVES + 1], *slp;

static int recsout;		/* number of req's sent to slaves */
static int totalrecsout;	/* total number of req's sent to slaves */
static int rotor;		/* next slave to be instructed */
static int master;		/* pid of master, for sending error signals */
static int bufrecs;		/* tape records (not blocks) per buffer */
union u_spcl *nextspcl; 	/* where to copy next taprec record */

/*
 * Allocate tape buffer, on page boundary for tape write() efficiency,
 * with array of req packets immediately preceeding it so both can be
 * written together by flusht().
 */
alloctape()
{
	int pgoff = getpagesize() - 1;	    /* pagesize better be power of 2 */
	char *buf, *malloc();

	writesize = ntrec * TP_BSIZE;
	msg("Writing %d Kilobyte records\n", writesize / 1024);

	if (diskette) {
		bufrecs = ntrec;
	} else {
		bufrecs = ntrec + (20/ntrec)*ntrec;
	}
	reqsiz = (bufrecs+1) * sizeof (struct req);
	for (slp = &slaves[0]; slp < &slaves[SLAVES + 1]; slp++) {
		if ((buf = malloc((u_int)(reqsiz + bufrecs*TP_BSIZE + pgoff)))
		    == NULL)
			return (0);
		slp->sl_tblock = (char (*)[TP_BSIZE])
			(((long)buf + reqsiz + pgoff) &~ pgoff);
		slp->sl_req = (struct req *) (slp->sl_tblock[0] - reqsiz);
	}
	slp = &slaves[0];
	slp->sl_count = 1;
	slp->sl_inos = 2;
	slp->sl_firstrec = 1;
	slp->sl_tapea = 0;
	nextspcl = (union u_spcl *) slp->sl_tblock;
	return (1);
}

/*
 * Start a process to collect the bitmap and directory information
 * being written to the front of the tape. When the pipe to this
 * process is closed, it writes out the collected data to the
 * requested file.
 */
setuparchive()
{
	struct list {
		struct	list *next;
		char	*data;
		long	size;
	} bufhead;
	register struct list *blp, *nblp;
	int cmd[2], pid, fd, punt = 0;
	char *buf;

	if (pipe(cmd) < 0 || (pid = fork()) < 0) {
		perror("  DUMP: cannot create child to write archive file");
		return (0);
	}
	if (pid > 0) {
		/* parent process */
		close(cmd[0]);
		arch = cmd[1];
		return (pid);
	}
	/* child process */
	close(cmd[1]);
	blp = &bufhead;
	do {
		nblp = (struct list *)malloc(sizeof (struct list));
		buf = (char *)malloc((u_int)writesize);
		if (nblp == 0 || buf == 0) {
			if (!punt)
				msg("Out of memory to create archive file %s\n",
					archivefile);
			punt++;
			if (blp == &bufhead)
				dumpabort();
			blp->next = 0;
		} else {
			nblp->data = buf;
			nblp->next = 0;
			blp->next = nblp;
			blp = nblp;
		}
		blp->size = atomic(read, cmd[0], blp->data, writesize);
	} while (blp->size > 0);
	if (punt)
		Exit(X_ABORT);
	close(cmd[0]);
	if ((fd = open(archivefile, O_WRONLY|O_CREAT|O_TRUNC, 0644)) < 0) {
		msg("Cannot create archive file %s: ", archivefile);
		perror("");
	}
	for (blp = bufhead.next; blp && blp->size > 0; blp = blp->next)
		if (write(fd, blp->data, blp->size) != blp->size)
			perror(archivefile);
	close(fd);
	Exit(X_FINOK);
	/* NOTREACHED */
}

spclrec()
{
	register int s, i, *ip;

	if (spcl.c_type == TS_END) {
		spcl.c_flags |= DR_INODEINFO;
		bcopy((char *)inos, (char *)spcl.c_inos, sizeof inos);
	}
	spcl.c_inumber = ino;
	spcl.c_magic = NFS_MAGIC;
	spcl.c_checksum = 0;
	ip = (int *)&spcl;
	s = CHECKSUM;
	i = howmany(sizeof (struct s_spcl), 8 * sizeof (int));
	do {
		s -= *ip++; s -= *ip++; s -= *ip++; s -= *ip++;
		s -= *ip++; s -= *ip++; s -= *ip++; s -= *ip++;
	} while (--i > 0);
	spcl.c_checksum = s;
	taprec((char *)&spcl);
	if (spcl.c_type == TS_END)
		spcl.c_flags &=~ DR_INODEINFO;
}

taprec(dp)
	char *dp;
{
	struct s_spcl *spclp;

	spclp = &((union u_spcl *)dp)->s_spcl;
	if (spclp->c_type == TS_INODE &&
	    (spclp->c_dinode.di_mode & IFMT) != IFDIR)
		dumptoarchive = 0;
	slp->sl_req[trecno].flag = dumptoarchive || (spclp->c_type == TS_END);
	slp->sl_req[trecno].dblk = (daddr_t)0;
	slp->sl_req[trecno].count = 1;
	*nextspcl++ = *(union u_spcl *)dp;			/* block move */
	lastspclrec = spcl.c_tapea;
	trecno++;
	spcl.c_tapea++;
	if (trecno >= bufrecs || spcl.c_type == TS_END && trecno % ntrec == 0)
		flusht();
}

dmpblk(blkno, size)
	daddr_t blkno;
	long size;
{
	register int avail, tpblks;
	daddr_t dblkno;

	dblkno = fsbtodb(sblock, blkno);
	size = (size + DEV_BSIZE-1) & ~(DEV_BSIZE-1);
	while ((avail = MIN(size, (bufrecs - trecno) * TP_BSIZE)) > 0) {
		tpblks = howmany(avail, TP_BSIZE);
		slp->sl_req[trecno].dblk = dblkno;
		slp->sl_req[trecno].count = tpblks;
		slp->sl_req[trecno].size = avail;
		slp->sl_req[trecno].flag = dumptoarchive;
		trecno += tpblks;
		spcl.c_tapea += tpblks;
		if (trecno >= bufrecs)
			flusht();
		dblkno += avail / DEV_BSIZE;
		size -= avail;
	}
}

static int nogripe = 0;

void
tperror()
{

	if (pipeout) {
		msg("Write error on %s\n", tape);
		msg("Cannot recover\n");
		dumpabort();
		/* NOTREACHED */
	}
	if (!doingverify) {
		if (diskette)
			msg("Diskette write error %ld blocks into volume %d\n",
				asize*2, tapeno);
		else
			msg("Tape write error %ld feet into tape %d\n",
			    (cartridge ? asize/tracks : asize)/120L, tapeno);
		broadcast("WRITE ERROR!\n");
		if (!query("Do you want to restart?"))
			dumpabort();
		if (!diskette) {
			msg("This tape will rewind.  After it is rewound,\n");
			msg("replace the faulty tape with a new one;\n");
			msg("this dump volume will be rewritten.\n");
		}
		killall();
		nogripe = 1;
		close_rewind();
		Exit(X_REWRITE);
	} else {
		if (diskette)
			msg("Diskette verification error %ld blocks into volume %d\n",
				asize*2, tapeno);
		else
			msg("Tape verification error %ld feet into tape %d\n",
				asize/120L, tapeno);
		broadcast("TAPE VERIFICATION ERROR!\n");
		if (!query("Do you want to rewrite?"))
			dumpabort();
		msg("This volume will be rewritten and then verified\n");
		killall();
		trewind(0);	/* rewind, but don't take the tape offline */
		Exit(X_REWRITE);
	}
}

flusht()
{
	int i, blks, got;
	int siz = (char *)nextspcl - (char *)slp->sl_req;

	slp->sl_req[trecno].count = 0;			/* Sentinel */
	if (atomic(write, slp->sl_slavefd, (char *)slp->sl_req, siz) != siz) {
		perror("  DUMP: error writing command pipe");
		dumpabort();
	}
	recsout++;
	if (++rotor >= SLAVES) {
		rotor = 0;
	}
	slp = &slaves[rotor];
	got = writesize;
	if (recsout >= SLAVES &&
	    (atomic(read, slp->sl_slavefd, (char *)&got, sizeof got) !=
		sizeof got ||
	     got < 0)) {
		perror("  DUMP: error reading command pipe");
		dumpabort();
	}
	/*
	 * Check to see if hit end of tape
	 */
	if (got < writesize) {
		msg("End-of-tape detected\n");
		killall();
		if (verify && !doingverify)
			trewind(0);	/* rewind, but don't take it offline */
		else
			close_rewind();
		rollforward();
		return;
	}
	blks = 0;
	if (spcl.c_type != TS_END)
		for (i = 0; i < spcl.c_count; i++)
			if (spcl.c_addr[i] != 0)
				blks++;
	slp->sl_count = blks + 1 - spcl.c_tapea + lastspclrec;
	slp->sl_inos = ino;
	slp->sl_firstrec = 1 + totalrecsout + recsout * bufrecs / ntrec;
	slp->sl_tapea = spcl.c_tapea;
	nextspcl = (union u_spcl *)slp->sl_tblock;
	if (diskette)
		asize += trecno;  /* asize == blocks written to diskette */
	else
		asize += (writesize/density + tenthsperirg) * trecno / ntrec;
	blockswritten += trecno;
	trecno = 0;

	if (spcl.c_type == TS_END || (!pipeout && tsize > 0 && asize > tsize)) {
		for (i = 0; i < (recsout < SLAVES ? recsout : SLAVES); i++) {
			if (i == rotor)
				continue;
			if (atomic(read, slaves[i].sl_slavefd, (char *)&got,
			    sizeof got) != sizeof got || got != writesize) {
				perror("  DUMP: error flushing command pipe");
				dumpabort();
			}
		}
	}
	if (!pipeout && tsize > 0 && asize > tsize) {
		if (verify && !doingverify)
			trewind(0);	/* rewind, but don't take it offline */
		else
			close_rewind();
		otape(0);
	}
	timeest(0);
}

rollforward()
{
	register struct req *p, *q, *prev;
	register struct slaves *tslp;
	int i, size, savedtapea, got;
	union u_spcl *ntb, *otb;

	if (recsout < SLAVES + 1) {
		msg("Tape too short\n");
		dumpabort();
	}
	tslp = &slaves[SLAVES];
	ntb = (union u_spcl *)tslp->sl_tblock[1];
	for (i = 0; i < SLAVES; i++) {
		q = &tslp->sl_req[1];
		otb = (union u_spcl *)slp->sl_tblock;
		for (p = slp->sl_req; p->count > 0; p += p->count) {
			*q = *p;
			if (p->dblk == 0)
				*ntb++ = *otb++;
			prev = q;
			q += q->count;
		}
		if (prev->dblk != 0) {
			prev->count -= 1;
			prev->size -= TP_BSIZE;
		} else
			ntb--;
		q -= 1;
		q->count = 0;
		q = &tslp->sl_req[0];
		if (i == 0) {
			q->flag = slp->sl_req[0].flag;
			q->dblk = 0;
			q->count = 1;
			trecno = 0;
			nextspcl = (union u_spcl *)tslp->sl_tblock;
			savedtapea = spcl.c_tapea;
			spcl.c_tapea = slp->sl_tapea;
			otape(0);
			spcl.c_tapea = savedtapea;
			lastspclrec = savedtapea - 1;
		}
		size = (char *)ntb - (char *)q;
		if (atomic(write, slp->sl_slavefd, (char *)q, size) != size) {
			perror("  DUMP: error writing command pipe");
			dumpabort();
		}
		recsout++;
		if (++rotor >= SLAVES) {
			rotor = 0;
		}
		slp = &slaves[rotor];
		q->count = 1;
		q->flag = prev->flag;
		if (prev->dblk != 0) {
			q->dblk = prev->dblk +
				prev->count * (TP_BSIZE / DEV_BSIZE);
			q->size = TP_BSIZE;
			ntb = (union u_spcl *)tslp->sl_tblock;
		} else {
			q->dblk = 0;
			*((union u_spcl *)tslp->sl_tblock) = *ntb;
			ntb = (union u_spcl *)tslp->sl_tblock[1];
		}
	}
	if (atomic(read, slp->sl_slavefd, (char *)&got, sizeof got) !=
	    sizeof got || got < 0) {
		perror("  DUMP: error reading command pipe");
		dumpabort();
	}
	slp->sl_req[0] = *q;
	nextspcl = (union u_spcl *)slp->sl_tblock;
	if (q->dblk == 0)
		nextspcl++;
	trecno = 1;
}

static void
alrm()
{
	/* XXX - hopefully it's safe to do this from a signal handler */
	msg("Tape rewinding\n");
}

trewind(dooffl)
	int dooffl;
{
	register struct slaves *slp;
	void (*savalrm)();

	for (slp = &slaves[0]; slp < &slaves[SLAVES]; slp++)
		close(slp->sl_slavefd);
	while (wait(NULL) >= 0)
		;	/* wait for any signals from slaves */
	if (pipeout) {
		close(to);
		return;
	}

	if (doingverify) {
		/*
		 * Space to the end of the tape.
		 * Backup first in case we already read the EOF.
		 */
		if (host) {
			(void) rmtioctl(MTBSR, 1);
			if (rmtioctl(MTEOM, 1) < 0)
				(void) rmtioctl(MTFSF, 1);
		} else {
			static struct mtop bsr = { MTBSR, 1 };
			static struct mtop eom = { MTEOM, 1 };
			static struct mtop fsf = { MTFSF, 1 };

			(void) ioctl(to, MTIOCTOP, &bsr);
			if (ioctl(to, MTIOCTOP, &eom) < 0)
				(void) ioctl(to, MTIOCTOP, &fsf);
		}
	}

	/*
	 * In order to guess whether the tape is rewinding,
	 * so we can tell the operator if it's going to take
	 * a long time, we set an alarm and wait for a few
	 * seconds while trying to reopen the tape.  If the
	 * tape hasn't reopened before the alarm goes off,
	 * it's probably because it is rewinding.
	 *
	 * Note that it's important that the SIGALRM not interrupt
	 * (but rather restart) anything in progress (particularly
	 * the rmtclose and rmtopen).
	 */
	savalrm = signal(SIGALRM, alrm);
	alarm(20);
	if (host) {
		rmtclose();
		while (rmtopen(tape, 0) < 0)
			sleep(10);
	} else {
		close(to);
		while ((to = open(tape, 0)) < 0)
			sleep(10);
	}
	alarm(0);
	(void) signal(SIGALRM, savalrm);

	if (host) {
		if (dooffl)
			(void) rmtioctl(MTOFFL, 0);
		rmtclose();
	} else {
		if (dooffl) {
			static struct mtop offl = { MTOFFL, 0 };

			(void) ioctl(to, MTIOCTOP, &offl);
			if (diskette)
				(void) ioctl(to, FDEJECT, 0);
		}
		close(to);
	}
}

close_rewind()
{
	char buf[128];

	trewind(offline);

	if (autoload && !nogripe) {
		int tries;

		msg("Mounting volume #%d\n", tapeno+1);
		sprintf(buf, "LOADING VOLUME #%d\n", tapeno+1);
		broadcast(buf);

		/* wait up to 2 minutes for the tape to autoload */
		for (tries = 0; tries < 12; tries++) {
			if (host) {
				if (rmtopen(tape, 0) >= 0) {
					rmtclose();
					return;
				}
			} else {
				int f;

				if ((f = open(tape, 0)) >= 0) {
					close(f);
					return;
				}
			}
			sleep(10);
		}
		/* auto-load timed out, ask the operator to do it */
	}
	if (!nogripe) {
		timeest(1);
		msg("Change Volumes: Mount volume #%d\n", tapeno+1);
		broadcast("CHANGE VOLUMES!\7\7\n");
	}
	sprintf(buf, "Is the new volume (#%d) mounted and ready to go?",
		tapeno+1);
	while (!query(buf))
		if (query ("Do you want to abort?")) {
			dumpabort();
			/*NOTREACHED*/
		}
}

/*
 *	We implement taking and restoring checkpoints on the tape level.
 *	When each tape is opened, a new process is created by forking; this
 *	saves all of the necessary context in the parent.  The child
 *	continues the dump; the parent waits around, saving the context.
 *	If the child returns X_REWRITE, then it had problems writing that tape;
 *	this causes the parent to fork again, duplicating the context, and
 *	everything continues as if nothing had happened.
 */
otape(top)
	int top;
{
	int parentpid;
	int childpid;
	int status;
	int waitpid, killedpid;
	static int archivepid = 0;
	void (*interrupt)() = signal(SIGINT, SIG_IGN);

	parentpid = getpid();

	if (verify) {
		if (doingverify)
			doingverify = 0;
		else
			Exit(X_VERIFY);
	}
    restore_check_point:
	if (archive && top && !doingverify) {
		killedpid = archivepid;
		if (archivepid)
			kill(archivepid, SIGKILL);
		archivepid = setuparchive();
	}

	(void)signal(SIGINT, interrupt);
	fflush(stderr);
	/*
	 *	All signals are inherited...
	 */
	childpid = fork();
	if (childpid < 0) {
		msg("Context save fork fails in parent %d\n", parentpid);
		Exit(X_ABORT);
	}
	if (childpid != 0) {
		/*
		 *	PARENT:
		 *	save the context by waiting
		 *	until the child doing all of the work returns.
		 *	don't catch the interrupt
		 */
		(void)signal(SIGINT, SIG_IGN);
#ifdef TDEBUG
		msg("Volume: %d; parent process: %d child process %d\n",
			tapeno+1, parentpid, childpid);
#endif /* TDEBUG */
		for (;;) {
			waitpid = wait(&status);
			if (waitpid == childpid)
				break;
			if (waitpid == killedpid)
				continue;
			msg("Parent %d waiting for child %d has another child %d return\n",
			    parentpid, childpid, waitpid);
		}
		if (status & 0xFF) {
			msg("Child %d returns LOB status %d\n",
				childpid, status&0xFF);
		}
		status = (status >> 8) & 0xFF;
#ifdef TDEBUG
		switch (status) {
		case X_FINOK:
			msg("Child %d finishes X_FINOK\n", childpid);
			break;
		case X_ABORT:
			msg("Child %d finishes X_ABORT\n", childpid);
			break;
		case X_REWRITE:
			msg("Child %d finishes X_REWRITE\n", childpid);
			break;
		case X_VERIFY:
			msg("Child %d finishes X_VERIFY\n", childpid);
			break;
		default:
			msg("Child %d finishes unknown %d\n", childpid, status);
			break;
		}
#endif /* TDEBUG */
		switch (status) {
		case X_FINOK:
			close(arch);
			while (wait(NULL) >= 0)
				;	/* wait for archive process */
			Exit(X_FINOK);
		case X_ABORT:
			Exit(X_ABORT);
		case X_VERIFY:
			doingverify++;
			goto restore_check_point;
		case X_REWRITE:
			if (archive && !top && dumptoarchive)
				Exit(X_REWRITE);
			doingverify = 0;
			goto restore_check_point;
		default:
			msg("Bad return code from dump: %d\n", status);
			Exit(X_ABORT);
		}
		/*NOTREACHED*/
	} else {	/* we are the child; just continue */
#ifdef TDEBUG
		sleep(4);	/* allow time for parent's message to get out */
		msg("Child on Volume %d has parent %d, my pid = %d\n",
		    tapeno+1, parentpid, getpid());
#endif
		while ((to = host ? rmtopen(tape, 2) :
		    pipeout ? 1 :
		    doingverify ? open(tape, 0) : creat(tape, 0666)) < 0)
			if (!query("Cannot open volume.  Do you want to retry the open?"))
				dumpabort();

		if (doingverify) {
			/*
			 * If we're using the non-rewinding tape device,
			 * the tape will be left positioned after the
			 * EOF mark.  We need to back up to the beginning
			 * of this tape file (cross two tape marks in the
			 * reverse direction and one in the forward
			 * direction) before the verify pass.
			 */
			if (host) {
				if (rmtioctl(MTBSF, 2) >= 0)
					(void) rmtioctl(MTFSF, 1);
				else
					(void) rmtioctl(MTNBSF, 1);
			} else if (diskette) {
				lseek(to, 0, 0);
			} else {
				static struct mtop bsf = { MTBSF, 2 };
				static struct mtop fsf = { MTFSF, 1 };
				static struct mtop nbsf = { MTNBSF, 1 };

				if (ioctl(to, MTIOCTOP, &bsf) >= 0)
					(void) ioctl(to, MTIOCTOP, &fsf);
				else
					(void) ioctl(to, MTIOCTOP, &nbsf);
			}
		}

		enslave();  /* Share open tape file descriptor with slaves */
		asize = 0;
		tapeno++;		/* current tape sequence */
		if (top)
			newtape++;	/* new dump indication */
		spcl.c_count = slp->sl_count;
		if (tapeno < TP_NINOS)
			inos[tapeno] = slp->sl_inos;
		spcl.c_firstrec = slp->sl_firstrec;
		spcl.c_volume++;
		spcl.c_type = TS_TAPE;
		spcl.c_flags |= DR_NEWHEADER;
		spclrec();
		spcl.c_flags &=~ DR_NEWHEADER;
		if (doingverify)
			msg("Starting verify pass\n");
		else if (tapeno > 1)
			msg("Volume %d begins with blocks from ino %d\n",
			    tapeno, slp->sl_inos);
	}
}

void
dumpabort()
{

	if (master != 0 && master != getpid())
		kill(master, SIGTERM);	/* Signals master to call dumpabort */
	else {
		killall();
		msg("The ENTIRE dump is aborted.\n");
	}
	Exit(X_ABORT);
}

Exit(status)
{

#ifdef TDEBUG
	msg("pid = %d exits with status %d\n", getpid(), status);
#endif /* TDEBUG */
	exit(status);
}

void
sigpipe()
{

	msg("Broken pipe\n");
	dumpabort();
}

killall()
{
	register struct slaves *slp;

	for (slp = &slaves[0]; slp < &slaves[SLAVES]; slp++)
		if (slp->sl_slavepid > 0)
			kill(slp->sl_slavepid, SIGKILL);
}

static int ready, caught;
static jmp_buf jbuf;

void
proceed()
{

	if (ready)
		longjmp(jbuf, 1);
	caught++;
}

enslave()
{
	int cmd[2];			/* file descriptors */
	register int i;
	register struct slaves *sp;

	master = getpid();
	(void)signal(SIGTERM, dumpabort); /* Slave sends SIGTERM on dumpabort */
	(void)signal(SIGPIPE, sigpipe);
	(void)signal(SIGIOT, tperror);    /* Slave sends SIGIOT on tape errs */
	(void)signal(SIGTRAP, proceed);
	totalrecsout += recsout;
	recsout = 0;
	for (i = 0; i < SLAVES; i++) {
		if (socketpair(AF_UNIX, SOCK_STREAM, 0, cmd) < 0 ||
		    (slaves[i].sl_slavepid = fork()) < 0) {
			perror("  DUMP: can't create child");
			dumpabort();
		}
		slaves[i].sl_slavefd = cmd[1];
		if (slaves[i].sl_slavepid == 0) {   /* Slave starts up here */
			int next;		    /* pid of neighbor */
#ifdef TDEBUG
		sleep(4);	/* allow time for parent's message to get out */
		msg("Neighbor has pid = %d\n", getpid());
#endif

			for (sp = &slaves[0]; sp < &slaves[SLAVES]; sp++)
				close(sp->sl_slavefd);
			close(fi);		    /* Need our own seek ptr */
			if ((fi = open(disk, 0)) < 0) {
				perror("  DUMP: can't reopen disk");
				dumpabort();
			}
			(void)signal(SIGINT, SIG_IGN); /* Master handles this */
			atomic(read, cmd[0], (char *)&next, sizeof (next));
			doslave(cmd[0], next, i);
			Exit(X_FINOK);
		}
		close(cmd[0]);
	}
	for (i = 0; i < SLAVES; i++)
		atomic(write, slaves[i].sl_slavefd,
		    (char *)&(slaves[(i + 1) % SLAVES].sl_slavepid),
		    sizeof (int));
	kill(slp->sl_slavepid, SIGTRAP);
	master = 0;
}

doslave(cmd, next, mynum)
	int cmd, next, mynum;
{
	int nread, siz;
	char *rbuf;
	long archivesize, size;
	register struct slaves *slp = &slaves[mynum];

	if (doingverify) {
		rbuf = (char *)malloc((u_int)writesize);
		if (rbuf == 0) {
			kill(master, SIGIOT);	/* Restart from checkpoint */
			pause();
		}
	}
	while ((nread = atomic(read, cmd, (char *)slp->sl_req, reqsiz)) ==
	    reqsiz) {
		register struct req *p;
		register int nrec = 0, trec;
		register char *tp;

		/*
		 * Go through each request structure we've read counting
		 * the number of data blocks to read from the pipe.
		 */
		for (p = slp->sl_req, trecno = 0; p->count > 0;
		    trecno += p->count, p += p->count) {
			if (p->dblk == 0)
				trec = trecno - nrec++;
		}

		/*
		 * If necessary, read some data blocks from our parent.
		 */
		if (nrec > 0 &&
		    atomic(read, cmd, slp->sl_tblock[trec], nrec*TP_BSIZE) !=
		    nrec*TP_BSIZE) {
			msg("Master/slave protocol botched\n");
			dumpabort();
		}

		/*
		 * Go through each request structure either moving the data
		 * block read above into the proper place in the write buffer,
		 * or reading the requested data block from the disk.  Also,
		 * keep track of the amount of data we need to write to the
		 * archive file.
		 */
		archivesize = 0;
		for (p = slp->sl_req, trecno = 0; p->count > 0;
		    trecno += p->count, p += p->count) {
			size = p->count * TP_BSIZE;
			if (p->flag)
				archivesize += size;
			if (p->dblk)
				bread(p->dblk, slp->sl_tblock[trecno], p->size);
			else if (trecno < trec)
				*(union u_spcl *)slp->sl_tblock[trecno] =
				    *(union u_spcl *)slp->sl_tblock[trec++];
		}

		/*
		 * All ready to write data to tape, wait for the
		 * signal to do so.
		 */
		if (setjmp(jbuf) == 0) {
			ready = 1;
			if (!caught)
				pause();
		}
		ready = caught = 0;

		/*
		 * It's our turn to write.  First, go through the request
		 * structures and write any flagged data to the archive
		 * file.  Note that flagged data may be intermixed with
		 * unflagged data, so we write them as we discover them,
		 * a block at a time.
		 */
		if (archive && !doingverify & archivesize > 0) {
			for (p = slp->sl_req, trec = 0; p->count > 0;
			    trec += p->count, p += p->count) {
				if (!p->flag)
					continue;
				size = p->count * TP_BSIZE;
				tp = slp->sl_tblock[trec];
				if (atomic(write, arch, tp, (int)size) !=
				    size) {
					msg("Cannot write archive file %s",
						archivefile);
					perror("");
					archive = 0;
					break;
				}
			}
			archivesize = 0;
		}

		/*
		 * Write the data to tape.
		 */
		for (tp = slp->sl_tblock[0]; (trecno -= ntrec) >= 0;
		     tp += writesize) {
			if (host) {
				if (!doingverify) {
#ifdef notdef
					/*
					 * XXX - removed pipelining of remote
					 * writes so that EOT detection will
					 * work properly.
					 */
					rmtwrite0(writesize);
					rmtwrite1(tp, writesize);
					if (mynum == 0) {
						/* prime the pipeline */
						--mynum;
						continue;
					}
					if ((siz = rmtwrite2()) == writesize)
						continue;
					rmtwrite2();	/* ignore 2nd error */
#else
					if ((siz = rmtwrite(tp, writesize)) ==
					    writesize)
						continue;
#endif
				} else {
					if ((siz = rmtread(rbuf, writesize)) ==
					    writesize &&
					    !bcmp(rbuf, tp, writesize))
						continue;
				}
			} else {
				if (!doingverify) {
					if ((siz = write(to, tp, writesize)) ==
					    writesize)
						continue;
				} else {
					if ((siz = read(to, rbuf, writesize)) ==
					    writesize &&
					    !bcmp(rbuf, tp, writesize))
						continue;
				}
			}
			atomic(write, cmd, (char *)&siz, sizeof siz);
			if (siz < 0 || doingverify)
				/* Restart from checkpoint */
				kill(master, SIGIOT);
			pause();
		}
		kill(next, SIGTRAP);	    /* Next slave's turn */
		atomic(write, cmd, (char *)&siz, sizeof siz);
	}
	if (nread != 0) {
		perror("  DUMP: error reading command pipe");
		dumpabort();
	}
	if (host) {
		if (setjmp(jbuf) == 0) {
			ready++;
			if (!caught)
				pause();
		}
		ready = caught = 0;
#ifdef notdef
		if (mynum < 0 && rmtwrite2() != writesize) {
			kill(master, SIGIOT);
			pause();
		}
#endif
		kill(next, SIGTRAP);
	}
}

/*
 * Since a read from a pipe may not return all we asked for,
 * or a write may not write all we ask if we get a signal,
 * loop until the count is satisfied (or error).
 */
atomic(func, fd, buf, count)
	int (*func)(), fd, count;
	char *buf;
{
	int got, need = count;
	extern int errno;

	while (need > 0) {
		got = (*func)(fd, buf, MIN(need, 4096));
		if (got < 0 && errno == EINTR)
			continue;
		if (got <= 0)
			break;
		buf += got;
		need -= got;
	}
	return ( (count-=need) == 0 ? got : count);
}
