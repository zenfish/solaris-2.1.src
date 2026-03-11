/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_BUF_H
#define	_SYS_BUF_H

#pragma ident	"@(#)buf.h	1.22	92/08/25 SMI"	/* SVr4.0 11.21	*/

#include <sys/t_lock.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 *	Each buffer in the pool is usually doubly linked into 2 lists:
 *	the device with which it is currently associated (always)
 *	and also on a list of blocks available for allocation
 *	for other use (usually).
 *	The latter list is kept in last-used order, and the two
 *	lists are doubly linked to make it easy to remove
 *	a buffer from one list when it was found by
 *	looking through the other.
 *	A buffer is on the available list, and is liable
 *	to be reassigned to another disk block, if and only
 *	if it is not marked BUSY.  When a buffer is busy, the
 *	available-list pointers can be used for other purposes.
 *	Most drivers use the forward ptr as a link in their I/O active queue.
 *	A buffer header contains all the information required to perform I/O.
 *	Most of the routines which manipulate these things are in bio.c.
 *
 *	There are a number of locks associated with the buffer management
 *	system.
 *	buf_cache_lock:
 *		    protects buffer cache hash table and b_blkno/b_edev
 *		    fields in each buffer. The buf_cache_lock AND b_sem
 *		    locks are required to modify these fields.
 *	bhdr_lock:  protects the list of free buffer headers
 *	bfree_lock: protects the freelist of buffers than may be reclaimed
 *		    or reused.
 *	blist_lock: protects b_list fields
 *	buf.b_sem:  protects all remaining members in the buf struct
 *	buf.b_io:   I/O synchronization variable
 */
typedef struct	buf {
	int	b_flags;		/* see defines below */
	struct buf *b_forw;		/* headed by d_tab of conf.c */
	struct buf *b_back;		/*  "  */
	struct buf *av_forw;		/* position on free list, */
	struct buf *av_back;		/* if not BUSY */
	o_dev_t	b_dev;			/* major+minor device name */
	unsigned b_bcount;		/* transfer count */
	union {
		caddr_t b_addr;		/* low order core address */
		int	*b_words;	/* words for clearing */
		struct fs *b_fs;	/* superblocks */
		struct csum *b_cs;	/* superblock summary information */
		struct cg *b_cg;	/* cylinder group block */
		struct dinode *b_dino;	/* ilist */
		daddr_t *b_daddr;	/* disk blocks */
	} b_un;

#define	paddr(X)	(paddr_t)(X->b_un.b_addr)

	lldaddr_t	_b_blkno;	/* block # on device (union) */
#define	b_lblkno	_b_blkno._f
#define	b_blkno		_b_blkno._p._l
	char	b_oerror;		/* OLD error field returned after I/O */
	unsigned int b_resid;		/* words not transferred after error */
	clock_t	b_start;		/* request start time */
	struct  proc  *b_proc;		/* process doing physical or swap I/O */
	struct	page  *b_pages;		/* page list for PAGEIO */
	clock_t b_reltime;		/* previous release time */
	/* Begin new stuff */
#define	b_actf	av_forw
#define	b_actl	av_back
#define	b_active b_bcount
#define	b_errcnt b_resid
	long	b_bufsize;		/* size of allocated buffer */
	int	(*b_iodone)();		/* function called by iodone */
	struct	vnode *b_vp;		/* vnode associated with block */
	struct 	buf *b_chain;		/* chain together all buffers here */
	int	b_reqcnt;		/* number of I/O request generated */
	int	b_error;		/* expanded error field */
	int	b_mbinfo;		/* mb resources from mbpresetup() */
	dev_t	b_edev;			/* expanded dev field */
	ksema_t	b_sem;			/* Exclusive access to buf */
	ksema_t	b_io;			/* I/O Synchronization */
	struct buf *b_list;		/* List of potential B_DELWRI bufs */
} buf_t;

/*
 * Bufhd structures used at the head of the hashed buffer queues.
 * We only need three words for these, so this abbreviated
 * definition saves some space.
 */
struct bufhd {
	long	b_flags;		/* see defines below */
	struct buf *b_forw, *b_back;	/* fwd/bkwd pointer in chain */
};
struct diskhd {
	long	b_flags;		/* not used, needed for consistency */
	struct buf *b_forw, *b_back;	/* queue of unit queues */
	struct buf *av_forw, *av_back;	/* queue of bufs for this unit */
	long	b_bcount;		/* active flag */
};

extern	struct	buf	*buf;		/* The buffer pool itself */
extern	struct	buf	bfreelist;	/* head of available list */
extern	char		*buffers[];

void	minphys();

/*
 * These flags are kept in b_flags.
 * The first group is part of the DDI
 */
#define	B_BUSY		0x0001	/* not on av_forw/back list */
#define	B_DONE		0x0002	/* transaction finished */
#define	B_ERROR		0x0004	/* transaction aborted */
#define	B_KERNBUF	0x0008	/* buffer is a kernel buffer */
#define	B_PAGEIO	0x0010	/* do I/O to pages on bp->p_pages */
#define	B_PHYS		0x0020	/* Physical IO potentially using UNIBUS map */
#define	B_READ		0x0040	/* read when I/O occurs */
#define	B_WANTED	0x0080	/* issue wakeup when BUSY goes off */
#define	B_WRITE		0x0100	/* non-read pseudo-flag */

/* Not part of the DDI */
#define	B_AGE		0x000200	/* delayed write for correct aging */
#define	B_ASYNC	0x000400	/* don't wait for I/O completion */
#define	B_DELWRI	0x000800	/* delayed write-wait til buf needed */
#define	B_STALE	0x001000
#define	B_DONTNEED	0x002000	/* after write, need not be cached */
#define	B_REMAPPED	0x004000	/* buffer is kernel addressable */
#define	B_FREE		0x008000	/* free page when done */
#define	B_INVAL		0x010000	/* does not contain valid info  */
#define	B_FORCE		0x020000	/* semi-permanent removal from cache */
#define	B_HEAD		0x040000	/* a buffer header, not a buffer */
#define	B_NOCACHE	0x080000 	/* don't cache block when released */
#define	B_TRUNC		0x100000	/* truncate page without I/O */

/*
 * Insq/Remq for the buffer hash lists (used by pageio).
 */
#define	bremhash(bp) { \
	(bp)->b_back->b_forw = (bp)->b_forw; \
	(bp)->b_forw->b_back = (bp)->b_back; \
}
#define	binshash(bp, dp) { \
	(bp)->b_forw = (dp)->b_forw; \
	(bp)->b_back = (dp); \
	(dp)->b_forw->b_back = (bp); \
	(dp)->b_forw = (bp); \
}

/*
 * Insq/Remq for the buffer free lists.
 */
#define	bremfree(bp) { \
	(bp)->av_back->av_forw = (bp)->av_forw; \
	(bp)->av_forw->av_back = (bp)->av_back; \
}
#define	binsheadfree(bp, dp) { \
	(dp)->av_forw->av_back = (bp); \
	(bp)->av_forw = (dp)->av_forw; \
	(dp)->av_forw = (bp); \
	(bp)->av_back = (dp); \
}
#define	binstailfree(bp, dp) { \
	(dp)->av_back->av_forw = (bp); \
	(bp)->av_back = (dp)->av_back; \
	(dp)->av_back = (bp); \
	(bp)->av_forw = (dp); \
}

/*
 *	Fast access to buffers in cache by hashing.
 */


#define	bhash(d, b)	\
	((struct buf *)&hbuf[hash2ints((int)d, (int)b) & v.v_hmask])

struct	hbuf {
	int	b_flags;
	struct	buf	*b_forw;
	struct	buf	*b_back;
	int	b_pad;			/* round size to 2^n */
};

extern	struct	hbuf	*hbuf;

/*
 * Unlink a buffer from the available list and mark it busy.
 * (internal interface)
 */
#define	notavail(bp) \
{\
	ASSERT(MUTEX_HELD(&bfree_lock)); \
	(bp)->av_back->av_forw = (bp)->av_forw; \
	(bp)->av_forw->av_back = (bp)->av_back; \
	(bp)->b_flags |= B_BUSY; \
	bfreelist.b_bcount--; \
}

struct buf	*bread();
struct buf	*breada();
void		bwrite();
void		bwrite2();
void		bdwrite();
void		bawrite();
int		bcheck();
void		brelse();
int		incore();
struct buf	*getfreeblk();
struct buf	*getblk();
struct buf	*ngeteblk();
struct buf	*geteblk();
int		iowait();
void		iodone();
void		clrbuf();
void		bflush();
void		blkflush();
void		bdflush();
void		binval();
void		binit();
int		biowait();
int		get_error();
struct buf	*pageio_setup();
void		pageio_done();
void		dkstrategy();
void		biodone();
int		dksize();
void		printbuf();
#if defined(__STDC__)
void	old_biodone(struct buf *);
extern void dma_breakup(void (*)(), struct buf *);
extern void dma_pageio(void (*)(), struct buf *);
extern void dma_access(u_char, u_int, u_int, u_char, u_char);
int	hash2ints(int, int);
#else
void	old_biodone();
extern void dma_breakup();
extern void dma_pageio();
extern void dma_access();
int	hash2ints();
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_BUF_H */
