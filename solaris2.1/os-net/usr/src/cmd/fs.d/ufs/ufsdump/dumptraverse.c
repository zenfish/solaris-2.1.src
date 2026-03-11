/*
 * Copyright (c) 1980 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#ident	"@(#)dumptraverse.c	1.15	92/07/14 SMI" /* from UCB 5.3 1/9/86 */

#include "dump.h"
#include <sys/file.h>

extern offset_t llseek();

pass(fn, map)
	register int (*fn)();
	register char *map;
{
	register int bits;
	ino_t maxino;

	maxino = sblock->fs_ipg * sblock->fs_ncg - 1;
	for (ino = 0; ino < maxino; ) {
		if ((ino % NBBY) == 0) {
			bits = ~0;
			if (map != NULL)
				bits = *map++;
		}
		ino++;
		/*
		 * Second part of following test is optimization
		 * for common case where "add" will just return.
		 */
		if ((bits & 1) && !(fn == add && BIT(ino, nodmap)))
			(*fn)(getino(ino));
		bits >>= 1;
	}
}

mark(ip)
	struct dinode *ip;
{
	register int f;

	f = ip->di_mode & IFMT;
	if (f == 0 || ip->di_nlink <= 0) {
		BIC(ino, clrmap);
		return;
	}
	BIS(ino, clrmap);
	if (f == IFDIR)
		BIS(ino, dirmap);
	if (ip->di_ctime >= spcl.c_ddate) {
		BIS(ino, nodmap);
		if (f != IFREG && f != IFDIR && f != IFLNK) {
			esize += 1;
			return;
		}
		est(ip);
	}
}

add(ip)
	register struct	dinode	*ip;
{
	register int i;
	long filesize;

	if(BIT(ino, nodmap))
		return;
	if ((ip->di_mode & IFMT) != IFDIR) {
		msg("directory ino %d vanished!\n", ino);
		BIC(ino, dirmap);
		return;
	}
	nsubdir = 0;
	dadded = 0;
	filesize = ip->di_size;
	for (i = 0; i < NDADDR; i++) {
		if (ip->di_db[i] != 0)
			dsrch(ip->di_db[i], dblksize(sblock, ip, i), filesize);
		filesize -= sblock->fs_bsize;
	}
	for (i = 0; i < NIADDR; i++) {
		if (ip->di_ib[i] != 0)
			indir(ip->di_ib[i], i, &filesize);
	}
	if(dadded) {
		nadded++;
		if (!BIT(ino, nodmap)) {
			BIS(ino, nodmap);
			est(ip);
		}
	}
	if(nsubdir == 0)
		if(!BIT(ino, nodmap))
			BIC(ino, dirmap);
}

indir(d, n, filesize)
	daddr_t d;
	int n; 
	long *filesize;
{
	register i;
	daddr_t	idblk[MAXNINDIR];

	if (dadded || *filesize <= 0)
		return;
	bread(fsbtodb(sblock, d), (char *)idblk, sblock->fs_bsize);
	if(n <= 0) {
		for(i=0; i < NINDIR(sblock); i++) {
			d = idblk[i];
			if(d != 0)
				dsrch(d, sblock->fs_bsize, *filesize);
			*filesize -= sblock->fs_bsize;
		}
	} else {
		n--;
		for(i=0; i < NINDIR(sblock); i++) {
			d = idblk[i];
			if(d != 0)
				indir(d, n, filesize);
		}
	}
}

dirdump(ip)
	struct dinode *ip;
{
	if (!BIT(ino, nodmap))
		return;
	/* watchout for dir inodes deleted and maybe reallocated */
	if ((ip->di_mode & IFMT) != IFDIR || ip->di_nlink < 2) {
		msg("directory (ino %d) vanished!\n", ino);
		return;
	}
	dump(ip);
}

dump(ip)
	struct dinode *ip;
{
	register int i;
	long size;

	if(newtape) {
		newtape = 0;
		bitmap(nodmap, TS_BITS);
	}
	BIC(ino, nodmap);
	spcl.c_dinode = *ip;
	spcl.c_type = TS_INODE;
	spcl.c_count = 0;
	i = ip->di_mode & IFMT;
	if (i == 0 || ip->di_nlink <= 0) /* free inode */
		return;
	if ((i != IFDIR && i != IFREG && i != IFLNK) || ip->di_size == 0) {
		spclrec();
		return;
	}
	size = NDADDR * sblock->fs_bsize;
	if (size > ip->di_size)
		size = ip->di_size;
	blksout(&ip->di_db[0], size);
	size = ip->di_size - size;
	if (size <= 0)
		return;
	for (i = 0; i < NIADDR; i++) {
		dmpindir(ip->di_ib[i], i, &size);
		if (size <= 0)
			return;
	}
}

dmpindir(blk, lvl, size)
	daddr_t blk;
	int lvl;
	long *size;
{
	int i;
	long cnt;
	daddr_t idblk[MAXNINDIR];

	if (blk != 0)
		bread(fsbtodb(sblock, blk), (char *)idblk, sblock->fs_bsize);
	else
		bzero((char *)idblk, (int)sblock->fs_bsize);
	if (lvl <= 0) {
		cnt = NINDIR(sblock) * sblock->fs_bsize;
		if (cnt > *size)
			cnt = *size;
		*size -= cnt;
		blksout(&idblk[0], cnt);
		return;
	}
	lvl--;
	for (i = 0; i < NINDIR(sblock); i++) {
		dmpindir(idblk[i], lvl, size);
		if (*size <= 0)
			return;
	}
}

blksout(blkp, bytes)
	daddr_t *blkp;
	long bytes;
{
	register int i, j, count, tbperfsb;

	tbperfsb = sblock->fs_bsize / TP_BSIZE;
	while (bytes > 0) {
		if (bytes < TP_NINDIR*TP_BSIZE)
			count = howmany(bytes, TP_BSIZE);
		else
			count = TP_NINDIR;
		for (j = 0; j < count; j++) {
			spcl.c_addr[j] = (blkp[j / tbperfsb] != 0);
			for (i = tbperfsb; --i > 0; j++)
				spcl.c_addr[j+1] = spcl.c_addr[j];
		}
		spcl.c_count = count;
		spclrec();
		for (j = 0; j < count; j += tbperfsb) {
			if (*blkp != 0)
				dmpblk(*blkp, MIN(bytes, sblock->fs_bsize));
			bytes -= sblock->fs_bsize;
			blkp++;
		}
		spcl.c_type = TS_ADDR;
	}
}

bitmap(map, typ)
	char *map;
{
	register int i;
	char *cp;

	spcl.c_type = typ;
	spcl.c_count = howmany(msiz * sizeof(map[0]), TP_BSIZE);
	spclrec();
	for (i = 0, cp = map; i < spcl.c_count; i++, cp += TP_BSIZE)
		taprec(cp);
}

dsrch(d, size, filesize)
	daddr_t d;
	long size, filesize;
{
	register struct direct *dp;
	long loc;
	char dblk[MAXBSIZE];

	if (dadded || filesize <= 0)
		return;
	if (filesize > size)
		filesize = size;
	bread(fsbtodb(sblock, d), dblk, roundup(filesize, DEV_BSIZE));
	for (loc = 0; loc < filesize; ) {
		dp = (struct direct *)(dblk + loc);
		if (dp->d_reclen == 0) {
			msg("corrupted directory, inumber %d\n", ino);
			break;
		}
		loc += dp->d_reclen;
		if(dp->d_ino == 0)
			continue;
		if(dp->d_name[0] == '.') {
			if (dp->d_name[1] == '\0') {
				if (dp->d_ino != ino)
					msg(
		"directory ino %d, \".\" points to ino %d - run fsck\n",
					    ino, dp->d_ino);
				continue;
			}
			if (dp->d_name[1] == '.' && dp->d_name[2] == '\0') {
				if (!BIT(dp->d_ino, dirmap))
					msg(
		"directory ino %d, \"..\" points to non-directory - run fsck\n",
					    ino);
				continue;
			}
		}
		if(BIT(dp->d_ino, nodmap)) {
			dadded++;
			return;
		}
		if(BIT(dp->d_ino, dirmap))
			nsubdir++;
	}
}

struct dinode *
getino(ino)
	ino_t ino;
{
	static ino_t minino, maxino;
	static struct dinode itab[MAXINOPB];

	if (ino >= minino && ino < maxino) {
		return (&itab[ino - minino]);
	}
#define INOPERDB (DEV_BSIZE / sizeof(struct dinode))
	minino = ino &~ (INOPERDB - 1);
	maxino = (itog(sblock, ino) + 1) * sblock->fs_ipg;
	if (maxino > minino + MAXINOPB)
		maxino = minino + MAXINOPB;
	bread((daddr_t)fsbtodb(sblock, itod(sblock, ino)) + itoo(sblock, ino) /
	    INOPERDB, (char *)itab,
	    (long)(maxino - minino) * sizeof(struct dinode));
	return (&itab[ino - minino]);
}

int	breaderrors = 0;		
#define	BREADEMAX 32

bread(da, ba, cnt)
	daddr_t da;
	char *ba;
	long	cnt;	
{
	if (llseek(fi, (offset_t)da * DEV_BSIZE, L_SET) < 0) {
		msg("bread: llseek fails\n");
	}
	if (read(fi, ba, (int)cnt) == (int)cnt)
		return;
	/*
	 * Zero buffer, then try to read each sector of buffer separately.
	 */
	bzero(ba, cnt);
	while (cnt > 0) {
		if (da >= fsbtodb(sblock, sblock->fs_size)) {
			msg("block %d is beyond end of %s\n", da, disk);
			break;
		}
		if (llseek(fi, (offset_t)da * DEV_BSIZE, L_SET) < 0)
			msg("bread: llseek2 fails!\n");
		if (read(fi, ba, DEV_BSIZE) != DEV_BSIZE)
			msg("read error! sector %d of %s\n", da, disk);
		da++;
		ba += DEV_BSIZE;
		cnt -= DEV_BSIZE;
	}
	if (++breaderrors > BREADEMAX){
		msg("More than %d block read errors from %s\n",
			BREADEMAX, disk);
		broadcast("DUMP IS AILING!\n");
		msg("This is an unrecoverable error.\n");
		if (!query("Do you want to attempt to continue?")){
			dumpabort();
			/*NOTREACHED*/
		} else
			breaderrors = 0;
	}
}
