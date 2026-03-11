/*
 * from  "@(#)boot/ufssys.c       1.1 90/03/28 SMI"
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sm_ufsops.c	1.7	92/07/14 SMI"

/*
 * The routines in this file are called only after the PROM
 * version has been determined to be sunMON.
 *
 * Basic file system reading code for standalone I/O system.
 * Simulates a primitive UNIX I/O system (read(), write(), open(), etc).
 * Does not support writes.
 */

#include <sys/param.h>
#include <sys/saio.h>
#include <sys/sysmacros.h>
#include <sys/vnode.h>
#include <sys/fs/ufs_fsdir.h>
#include <sys/fs/ufs_fs.h>
#include <sys/fs/ufs_inode.h>
#include <sys/iob.h>
#include <sys/comvec.h>		/* probably not needed */
#include <sys/promif.h>

#define	NULL	0

#ifdef SM_UFS_DEBUG
static int debug = 1;
#else SM_UFS_DEBUG
static int debug = 0;
#endif SM_UFS_DEBUG

#define	dprintf		if (debug) printf

struct dirstuff {
	int loc;
	iob_t *io;
};

/* These are the pools of buffers, iob's, etc. */
#define	NBUFS	(NIADDR+1)	/* NOT! a variable */

/* Compilers like to play with alignment, so force the issue */
static union {
	char		b[NBUFS][MAXBSIZE];
	daddr_t		*dummy;
} b;

static daddr_t		blknos[NBUFS];
static iob_t		*head;
static struct device_desc	dd[1];

/*  This is the fd for the file(s) */
static int iob_fd = 1;

/*
 * Non-local prototypes
 */
extern int devread(struct saioreq *s);
extern int devopen(struct saioreq *s);
extern int devclose(struct saioreq *s);

/*
 *  Local prototypes
 */
static struct direct *readdir(struct dirstuff *);
static ino_t dlook(char *, struct iob *);
static ino_t find(char *path, struct iob *file);
static int openi(ino_t n, struct iob *io);
static daddr_t sbmap(struct iob *io, daddr_t bn);

/*
 * Exported functions
 */
extern int sm_open(char *str, int flags);
extern int sm_close(int fd);
extern void sm_closeall(void);
extern int sm_read(int fdesc, char *buf, int count);
extern int sm_lseek(int fdesc, off_t addr);
extern int sm_mountroot(char *str);

static int
openi(ino_t n, iob_t *io)
{
	struct dinode *dp;
	int err;

	io->iob_offset = 0;
	io->iob_bn = fsbtodb(&dd->dd_fs, itod(&dd->dd_fs, n));
	io->iob_cc = dd->dd_fs.fs_bsize;
	io->iob_ma = io->iob_buf;
	if ((err = devread(&io->iob_si)) != dd->dd_fs.fs_bsize) {
		printf("openi: err = %x\n", err);
		return (0);
	}
	dp = (struct dinode *)io->iob_buf;
	io->iob_ino.i_ic = dp[itoo(&dd->dd_fs, n)].di_ic;

	dprintf("ic_size = %x\n", io->iob_ino.i_size);
	return (1);
}

static ino_t
find(char *path, iob_t *file)
{
	char *q;
	char c;
	ino_t n;

	if (path == NULL || *path == '\0')
		return (0);

	if (openi((ino_t)UFSROOTINO, file) == 0)
		return (0);

	while (*path) {
		while (*path == '/')
			path++;
		q = path;
		while (*q != '/' && *q != '\0')
			q++;
		c = *q;
		*q = '\0';

		if ((n = dlook(path, file)) != 0) {
			if (c == '\0')
				break;
			if (openi(n, file) == 0)
				return (0);
			*q = c;
			path = q;
			continue;
		} else {
			return (0);
		}
	}
	return ((ino_t)n);
}

static daddr_t
sbmap(iob_t *io, daddr_t bn)
{
	register struct inode *ip;
	register int i, j, sh;
	register daddr_t nb, *bap;
	register daddr_t *db;

	ip = &io->iob_ino;
	db = ip->i_db;

	/*
	 * blocks 0..NDADDR are direct blocks
	 */
	if (bn < NDADDR) {
		nb = db[bn];
		return (nb);
	}

	/*
	 * addresses NIADDR have single and double indirect blocks.
	 * the first step is to determine how many levels of indirection.
	 */
	sh = 1;
	bn -= NDADDR;
	for (j = NIADDR; j > 0; j--) {
		sh *= NINDIR(&dd->dd_fs);
		if (bn < sh)
			break;
		bn -= sh;
	}
	if (j == 0) {
		return ((daddr_t)0);
	}

	/*
	 * fetch the first indirect block address from the inode
	 */
	nb = ip->i_ib[NIADDR - j];
	if (nb == 0) {
		return ((daddr_t)0);
	}

	/*
	 * fetch through the indirect blocks
	 */
	for (; j <= NIADDR; j++) {
		if (blknos[j] != nb) {
			io->iob_bn = fsbtodb(&dd->dd_fs, nb);
			io->iob_ma = b.b[j];
			io->iob_cc = dd->dd_fs.fs_bsize;
			if (devread(&io->iob_si) != io->iob_cc)
				return ((daddr_t)0);
			blknos[j] = nb;
		}
		bap = (daddr_t *)b.b[j];
		sh /= NINDIR(&dd->dd_fs);
		i = (bn / sh) % NINDIR(&dd->dd_fs);
		nb = bap[i];
		if (nb == 0) {
			return ((daddr_t)0);
		}
	}
	return (nb);
}

static ino_t
dlook(char *s, iob_t *io)
{
	register struct direct *dp;
	register struct inode *ip;
	struct dirstuff dirp;
	register int len;

	ip = &io->iob_ino;
	if (s == NULL || *s == '\0')
		return (0);
	if ((ip->i_smode & IFMT) != IFDIR) {
		return (0);
	}
	if (ip->i_size == 0) {
		return (0);
	}
	len = strlen(s);
	dirp.loc = 0;
	dirp.io = io;
	for (dp = readdir(&dirp); dp != NULL; dp = readdir(&dirp)) {
		if (dp->d_ino == 0)
			continue;
		if (dp->d_namlen == len && !strcmp(s, dp->d_name))
			return (dp->d_ino);
		/* Allow "*" to print all names at that level, w/out match */
		if (!strcmp(s, "*"))
			printf("%s\n", dp->d_name);
	}
	return (0);
}

/*
 * get next entry in a directory.
 */
static struct direct *
readdir(struct dirstuff *dirp)
{
	struct direct *dp;
	iob_t *io;
	daddr_t lbn, d;
	int off;

	io = dirp->io;
	for (;;) {
		if (dirp->loc >= io->iob_ino.i_size){
			return (NULL);
		}
		off = blkoff(&dd->dd_fs, dirp->loc);
		if (off == 0) {
			lbn = lblkno(&dd->dd_fs, dirp->loc);
			d = sbmap(io, lbn);
			if (d == 0){
				return (NULL);
			}
			io->iob_bn = fsbtodb(&dd->dd_fs, d);
			io->iob_ma = io->iob_buf;
			io->iob_cc = blksize(&dd->dd_fs, &io->iob_ino, lbn);
			if (devread(&io->iob_si) != io->iob_cc) {
				return (NULL);
			}
		}
		dp = (struct direct *)(io->iob_buf + off);
		dirp->loc += dp->d_reclen;
		if (dp->d_ino == 0)
			continue;
		return (dp);
	}
}

static int
getblock(iob_t *io)
{
	register struct fs *fs;
	register int off, size, diff;
	register daddr_t lbn;
	static int	pos;
	static char	ind[] = "|/-\\";
	static int	blks_read;

	diff = io->iob_ino.i_size - io->iob_offset;
	if (diff <= 0) {
		printf("Short read.\n");
		return (-1);
	}

	fs = &dd->dd_fs;

	/* which block (or frag) in the file do we read? */
	lbn = lblkno(fs, io->iob_offset);
	io->iob_bn = fsbtodb(fs, sbmap(io, lbn));

	off = blkoff(fs, io->iob_offset);
	size = blksize(fs, &io->iob_ino, lbn);
	io->iob_ma = io->iob_buf;
	io->iob_cc = size;

	if (devread(&io->iob_si) != size)	/* Trap errors */
		return (-1);

	/*
	 * round and round she goes (though not on every block..
	 * - Even SunMON proms take some time to actually print stuff)
	 */
	if ((blks_read++ & 0x3) == 0)
		printf("%c\b", ind[pos++ & 3]);

	if (io->iob_offset - off + size >= io->iob_ino.i_size)
		io->iob_cc = diff + off;
	io->iob_cc -= off;

	io->iob_ma = &io->iob_buf[off];
	return (0);
}

int
sm_read(int fd, caddr_t buf, int count)
{
	register i, j;
	register struct iob *file;
	iob_t *io = head;
	caddr_t n;

	n = buf;

	while ((io = io->iob_forw) != head)
		if (fd == io->iob_fd)
			break;

	if (io == head) {
		printf("read:  Bad file descriptor.  fd = %d\n", fd);
		return (-1);
	}

	if (io->iob_offset + count > io->iob_ino.i_size)
		count = io->iob_ino.i_size - io->iob_offset;

	if ((i = count) <= 0)
		return (0);

	while (i > 0) {
		if (io->iob_cc <= 0) {
			if (getblock(io) == -1)
				return (0);
		}
		j = MIN(i, io->iob_cc);
		bcopy(io->iob_ma, buf, (unsigned)j);
		buf += j;
		io->iob_ma += j;
		io->iob_offset += j;
		io->iob_cc -= j;
		i -= j;
	}
	return (buf - n);
}

/*
 *  We don't dynamically allocate a device fd cuz there is only
 *  one of them (by design).  But we gotta allocate the file fd
 *  so that we can access multiple files at once.
 *  We gotta conz up an iob just to read the superblock (sigh).  But
 *  we also have to construct a headnode of our list, so the effort is
 *  not wasted (yippee!).
 */
int
sm_mountroot(char *path)
{
	struct bootparam *bp = prom_bootparam();
	int err;

	dd->dd_desc = (char *)bkmem_alloc(strlen(path) + 1);
	strcpy(dd->dd_desc, path);
	dprintf("Opening device: (%s)\n", dd->dd_desc);

/* we gotta conz up a file des just to read the superblock.  sigh.  */
/* we'll just use the headnode to do this */
	head = (iob_t *)bkmem_alloc(sizeof (iob_t));
	head->iob_fd = iob_fd++;
	head->iob_forw = head->iob_back = head;

	head->iob_boottab = bp->bp_boottab;
	head->iob_ino.i_dev = 0;
	head->iob_ctlr = bp->bp_ctlr;
	head->iob_unit = bp->bp_unit;
	head->iob_boff = bp->bp_part;

	/* make the prom open the device */
	if (err = devopen(&head->iob_si)) {
		printf("Error opening device driver:  devopen returned %x.\n", err);
		return (-1);	/* if devopen fails, open fails */
	}

	/* now opening file system; read the superblock. */
	head->iob_ma = (char *)(&dd->dd_fs);
	head->iob_cc = SBSIZE;
	head->iob_bn = SBLOCK;
	head->iob_offset = 0;
	if ((err = devread(&head->iob_si)) != SBSIZE) {
		printf("Error reading superblock: devread returned %x.\n", err);
		return (-1);
	}

	if (dd->dd_fs.fs_magic != FS_MAGIC) {
		printf("%s not a UFS filesystem.\n", path);
		return (-1);
	}
	return (0);

}

/*
 * Open a file. For the bootblock, we assume one file can be opened
 * on a ufs filesystem. The underlying device is the one we rode in on.
 */
int
sm_open(char *str, int flags)
{
	register iob_t *ior;
	register struct bootparam *bp = prom_bootparam();
	ino_t ino;
	int err;

	ior = (iob_t *)bkmem_alloc(sizeof (iob_t));
	ior->iob_fd = iob_fd++;
	ior->iob_desc = (char *)bkmem_alloc(strlen(str) + 1);
	strcpy(ior->iob_desc, str);
	dprintf("Opening file: (%s)\n", str);

	/* thread our lists */
	ior->iob_back = head->iob_back;
	ior->iob_forw = head;
	head->iob_back->iob_forw = ior;
	head->iob_back = ior;

	ior->iob_boottab = bp->bp_boottab;
	ior->iob_ino.i_dev = 0;
	ior->iob_ctlr = bp->bp_ctlr;
	ior->iob_unit = bp->bp_unit;
	ior->iob_boff = bp->bp_part;
	ior->iob_si = head->iob_si;

	if ((ino = find(str, ior)) == 0) {
		dprintf("Could not find inode of %s\n", str);
		return (-1);
	}

	if (openi(ino, ior) == 0)
		return (-1);

	ior->iob_offset = 0;
	ior->iob_cc = 0;

	dprintf("sm_open returning fd = %d\n", ior->iob_fd);
	return (ior->iob_fd);
}

int
sm_close(int fd)
{
	iob_t *io = head;
	int err;

	while ((io = io->iob_forw) != head)
		if (fd == io->iob_fd)
			break;

	if (io == head) {
		printf("close:  Bad file descriptor.  fd = %d\n", fd);
		return (-1);
	}

	/* tidy up the lists */
	io->iob_forw->iob_back = io->iob_back;
	io->iob_back->iob_forw = io->iob_forw;

	bkmem_free(io->iob_desc, strlen(io->iob_desc) + 1);
	bkmem_free(io, sizeof (ino_t));
	iob_fd--;

	return (0);
}

void
sm_closeall()
{
	iob_t *io = head;

	while ((io = io->iob_forw) != head)
		if (close(io->iob_fd))
			prom_panic("Filesystem may be inconsistent.\n");

	/* close device */
	devclose(&head->iob_si);
	return;
}

/*
 * This version of seek() only performs absolute seeks (whence == 0).
 */
int
sm_lseek(int fd, off_t addr)
{
	iob_t *io = head;

	while ((io = io->iob_forw) != head)
		if (fd == io->iob_fd)
			break;

	if (io == head) {
		printf("lseek:  Bad file descriptor.  fd = %d\n", fd);
		return (-1);
	}

	io->iob_offset = addr;
	io->iob_bn = addr / DEV_BSIZE;
	io->iob_cc = 0;
	return (0);
}
