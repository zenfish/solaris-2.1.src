#ident	"@(#)ufs.c	1.5	92/07/14 SMI"

/*
 * from  "@(#)boot/ufssys.c       1.1 90/03/28 SMI"
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

/*
 * Basic file system reading code for standalone I/O system.
 * Simulates a primitive UNIX I/O system (read(), write(), open(), etc).
 * Does not support writes.
 */

#include <sys/param.h>
#include <sys/saio.h>
#include <sys/vnode.h>
#include <sys/fs/ufs_fsdir.h>
#include <sys/fs/ufs_fs.h>
#include <sys/fs/ufs_inode.h>
#include <iob.h>
#include <sys/comvec.h>

#define	NULL	0

struct dirstuff {
	int loc;
	struct iob *io;
};

/* These are the pools of buffers, iob's, etc. */
#define	NBUFS	(NIADDR+1)
/* Compilers like to play with alignment, so force the issue here */
static union {
	char		b[NBUFS][MAXBSIZE];
	daddr_t		*dummy;
	} b;

daddr_t		blknos[NBUFS];
struct iob	iob[1];

static struct direct *readdir(register struct dirstuff *);
static ino_t dlook(char *, register struct iob *);

extern void bcopy(char *, char *, unsigned);
extern int devread();
extern int devopen();
extern int devclose();
extern int strcmp(char *, char *);
extern int strlen(char *);

static
openi(ino_t n, register struct iob *io)
{
	register struct dinode *dp;

	io->i_offset = 0;
	io->i_bn = fsbtodb(&io->iob_fs, itod(&io->iob_fs, n));
	io->i_cc = io->iob_fs.fs_bsize;
	io->i_ma = io->i_buf;
	if (devread(&io->i_si) != io->iob_fs.fs_bsize)
		return (0);
	dp = (struct dinode *)io->i_buf;
	io->i_ino.i_ic = dp[itoo(&io->iob_fs, n)].di_ic;
	return (1);
}

static ino_t
find(register char *path, struct iob *file)
{
	register char *q;
	char c;
	ino_t n;

	if (path==NULL || *path=='\0')
		return(0);
	if (openi((ino_t) UFSROOTINO, file) == 0)
		return (0);
	while (*path) {
		while (*path == '/')
			path++;
		q = path;
		while (*q != '/' && *q != '\0')
			q++;
		c = *q;
		*q = '\0';

		if ((n = dlook(path, file))!=0) {
			if (c == '\0')
				break;
			if (openi(n, file) == 0)
				return (0);
			*q = c;
			path = q;
			continue;
		} else {
			return(0);
		}
	}
	return(n);
}

static daddr_t
sbmap(register struct iob *io, daddr_t bn)
{
	register struct inode *ip;
	register int i, j, sh;
	register daddr_t nb, *bap;
	register daddr_t *db;

	ip = &io->i_ino;
	db = ip->i_db;

	/*
	 * blocks 0..NDADDR are direct blocks
	 */
	if(bn < NDADDR) {
		nb = db[bn];
		return(nb);
	}

	/*
	 * addresses NIADDR have single and double indirect blocks.
	 * the first step is to determine how many levels of indirection.
	 */
	sh = 1;
	bn -= NDADDR;
	for (j = NIADDR; j > 0; j--) {
		sh *= NINDIR(&io->iob_fs);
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
		return((daddr_t)0);
	}

	/*
	 * fetch through the indirect blocks
	 */
	for (; j <= NIADDR; j++) {
		if (blknos[j] != nb) {
			io->i_bn = fsbtodb(&io->iob_fs, nb);
			io->i_ma = b.b[j];
			io->i_cc = io->iob_fs.fs_bsize;
			if (devread(&io->i_si) != io->i_cc)
				return((daddr_t)0);
			blknos[j] = nb;
		}
		bap = (daddr_t *)b.b[j];
		sh /= NINDIR(&io->iob_fs);
		i = (bn / sh) % NINDIR(&io->iob_fs);
		nb = bap[i];
		if(nb == 0) {
			return((daddr_t)0);
		}
	}
	return(nb);
}

static ino_t
dlook(char *s, register struct iob *io)
{
	register struct direct *dp;
	register struct inode *ip;
	struct dirstuff dirp;
	register int len;

	ip = &io->i_ino;
	if (s == NULL || *s == '\0')
		return(0);
	if ((ip->i_smode&IFMT) != IFDIR) {
		return(0);
	}
	if (ip->i_size == 0) {
		return(0);
	}
	len = strlen(s);
	dirp.loc = 0;
	dirp.io = io;
	for (dp = readdir(&dirp); dp != NULL; dp = readdir(&dirp)) {
		if(dp->d_ino == 0)
			continue;
		if (dp->d_namlen == len && !strcmp(s, dp->d_name))
			return(dp->d_ino);
	}
	return(0);
}

/*
 * get next entry in a directory.
 */
static struct direct *
readdir(register struct dirstuff *dirp)
{
	register struct direct *dp;
	register struct iob *io;
	register daddr_t lbn, d;
	register int off;

	io = dirp->io;
	for(;;) {
		if (dirp->loc >= io->i_ino.i_size){
			return NULL;
		}
		off = blkoff(&io->iob_fs, dirp->loc);
		if (off == 0) {
			lbn = lblkno(&io->iob_fs, dirp->loc);
			d = sbmap(io, lbn);
			if(d == 0){
				return NULL;
			}
			io->i_bn = fsbtodb(&io->iob_fs, d);
			io->i_ma = io->i_buf;
			io->i_cc = blksize(&io->iob_fs, &io->i_ino, lbn);
			if (devread(&io->i_si) != io->i_cc) {
				return NULL;
			}
		}
		dp = (struct direct *)(io->i_buf + off);
		dirp->loc += dp->d_reclen;
		if (dp->d_ino == 0)
			continue;
		return (dp);
	}
}

static int
getblock(register struct iob *io)
{
	register struct fs *fs;
	register int off, size, diff;
	register daddr_t lbn;

	diff = io->i_ino.i_size - io->i_offset;
	if (diff <= 0)
		return (-1);
	fs = &io->iob_fs;
	lbn = lblkno(fs, io->i_offset);
	io->i_bn = fsbtodb(fs, sbmap(io, lbn));
	off = blkoff(fs, io->i_offset);
	size = blksize(fs, &io->i_ino, lbn);
	io->i_ma = io->i_buf;
	io->i_cc = size;
	if (devread(&io->i_si) != io->i_cc)	/* Trap errors */
		return(-1);
	if (io->i_offset - off + size >= io->i_ino.i_size)
		io->i_cc = diff + off;
	io->i_cc -= off;

	io->i_ma = &io->i_buf[off];
	return(0);
}

int
read(int fdesc, register char *buf, int count)
{
	register i,j;
	register struct iob *file;

	file = &iob[fdesc];
	if (file->i_offset + count > file->i_ino.i_size)
		count = file->i_ino.i_size - file->i_offset;
	if ((i = count) <= 0)
		return(0);
	while (i > 0) {
		if (file->i_cc <= 0) {
			if (getblock(file) == -1)
				return (0);
		} 
		j = (i < file->i_cc) ? i : file->i_cc;
		bcopy(file->i_ma, buf, (unsigned)j);
		buf += j;
		file->i_ma += j;
		file->i_offset += j;
		file->i_cc -= j;
		i -= j;
	}
	return(count);
}

/*
 * Open a file. For the bootblock, we assume one file can be opened
 * on a ufs filesystem. The underlying device is the one we rode in on.
 */
int
open(char *str)
{
	register struct iob *file;
	register struct bootparam *bp;
	ino_t ino;
	extern int prom_type;

	if (prom_type == OBP_V0_ROMVEC_VERSION)
		bp = *(romp->obp.v_bootparam);
	else
		bp = *(romp->sunmon.v_bootparam);

	file = iob;
	file->i_boottab = bp->bp_boottab;
	file->i_ino.i_dev = 0;
	file->i_ctlr = bp->bp_ctlr;
	file->i_unit = bp->bp_unit;
	file->i_boff = bp->bp_part;

	if (devopen(&file->i_si))
		return(-1);	/* if devopen fails, open fails */

	/* Opening a file system; read the superblock. */
	file->i_ma = (char *)(&file->iob_fs);
	file->i_cc = SBSIZE;
	file->i_bn = SBLOCK;
	file->i_offset = 0;
	if (devread(&file->i_si) != SBSIZE)
		return(-1);

	if (file->iob_fs.fs_magic != FS_MAGIC) {
		static char *msg = "Not a UFS file system.\n";
		if (prom_type == OBP_V0_ROMVEC_VERSION)
			(*romp->obp.v_printf)(msg);
		else
			(*romp->sunmon.v_printf)(msg);

		return (-1);
	}
	if ((ino = find(str, file)) == 0)
		return(-1);

	if (openi(ino, file) == 0)
		return (-1);
	file->i_offset = 0;
	file->i_cc = 0;
	return(0);
}

int
close(int fd)
{
	register struct iob *file;

	file = &iob[fd];
	return (devclose(&file->i_si));
}

/*
 * This version of seek() only performs absolute seeks (whence == 0).
 */
void
seek(int fdesc, register off_t addr)
{
	register struct iob *io;

	io = &iob[fdesc];
	io->i_offset = addr;
	io->i_bn = addr >> DEV_BSHIFT;
	io->i_cc = 0;
}
