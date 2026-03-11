/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_KMA_H
#define	_SYS_KMA_H

#pragma ident	"@(#)kma.h	1.7	92/07/14 SMI"	/* SVr4.0 1.1	*/

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * This file is composed of the common definitions factored out of os/kma.c
 * and io/kmacct.c
 */

#define	SMALLBYTES	4096	/* small pool size in bytes		*/
#define	SMALLCLICKS	btoc(SMALLBYTES)	/* ... in pages		*/
#define	BIGBYTES	16384	/* big pool size in bytes		*/
#define	BIGCLICKS	btoc(BIGBYTES)		/* ... in pages		*/

#define	NIDLEP		128	/* size of list of free pools		*/

#ifndef _KERNEL
#define	MAXPOOLS	256	/* # pools for user-level debug trace	*/
#endif /* !_KERNEL */

#ifndef KM_NOSLEEP
#define	KM_NOSLEEP	1	/* must agree with NOSLEEP in sys/immu.h */
#endif /* !KM_NOSLEEP */

/*
 *	A buffer's freestate is DELAYED if it is in the free list, but
 *	is still marked as allocated in that buffer pool's bitmap.
 */
#define	DELAYED	1

/*
 *	Have different classes of pools to handle different size buffer
 *	requests.  Use 2 classes: "small" and "big".
 *	Within the small pool, buffers vary in size from MINSMALL
 *	to MAXSMALL; in the big pool, they vary from MINBIG to MAXBIG.
 *	MINSMALL TO MAXBIG must be a continuum (no missing size in a power
 *	of 2).  However, we also define the allocable sizes from
 *	each pool class (infix 'A' in all parameter names).  Thus MINASMALL
 *	is the smallest allocable buffer, and MAXABIG is the largest
 *	allocable buffer.  We assume MAXASMALL == MAXSMALL and
 *	MINABIG == MINBIG (no internal holes).
 *
 *	Since freebuf structure (see below) is overlaid on buffers in
 *	free list, the smallest we're able to allocate is 16 bytes.
 *	However, keep MINSMALL set to 8 because the bitmap computations
 *	go more easily when 1 word in the bitmap corresponds to 1 MAX-size
 *	buffer, and 1 bit to 1 MIN-size buffer.  Since we want MAXSMALL
 *	to be 256, MINSMALL must be 8.
 *
 *	The *IDX paramters are used to find the free list corresponding
 *	to buffers of particular size (*IDX = log2(size)).  Freelist[0]
 *	corresponds to MINSMALL buffers;  since there is a continuum, use
 *	the exponents as a convenient way to reference the list.
 *
 *	DO NOT CHANGE THESE LIGHTLY!! HIDDEN DEPENDENCIES LURK!!
 */

#define	MINSMALL	8	/* smallest buffer in small pool	*/
#define	MAXSMALL	256	/* largest buffer in small pool		*/
#define	MINBIG		512	/* smallest buffer in big pool		*/
#define	MAXBIG		16384	/* largest buffer in big pool		*/

#define	MINSIDX		3	/* exp of smallest class in small pool	*/
#define	MAXSIDX		8	/* exp of largest class in small pool	*/
#define	MINBIDX		9	/* exp of smallest class in big pool	*/
#define	MAXBIDX		14	/* exp of largest class in big pool	*/

#define	MINASMALL	16	/* smallest allocable in small pool	*/
#define	MAXASMALL	MAXSMALL /* largest allocable in small pool	*/
#define	MINABIG		MINBIG	/* smallest allocable in big pool	*/
#define	MAXABIG		4096	/* largest allocable in big pool	*/

#define	MINASIDX	4	/* exp of smallest allocable in small	*/
#define	MAXASIDX	MAXSIDX	/* exp of largest allocable in small	*/
#define	MINABIDX	MINBIDX	/* exp of smallest allocable in big	*/
#define	MAXABIDX	12	/* exp of largest allocable in big	*/

/*	Index of list for smallest allocable buffer in small pool	*/
#define	SMINOFFSET	(MINASIDX - MINSIDX)
/*	Index of list for largest allocable buffer in small pool	*/
#define	SMAXOFFSET	(MAXASIDX - MINSIDX)

/*	Index of list for smallest allocable buffer in big pool	*/
#define	BMINOFFSET	(MINABIDX - MINSIDX)
/*	Index of list for largest allocable buffer in big pool	*/
#define	BMAXOFFSET	(MAXABIDX - MINSIDX)

/*
 *	Bitmaps:	BITMASK<i> masks off <i> bits
 */
#define	BITMASK1	(ulong)0x80000000
#define	BITMASK2	(ulong)0xc0000000
#define	BITMASK4	(ulong)0xf0000000
#define	BITMASK8	(ulong)0xff000000
#define	BITMASK16	(ulong)0xffff0000
#define	BITMASK32	(ulong)0xffffffff


/*
 *	Constants for hashing.  We hash on a buffer address to find
 *	which pool it's in.
 */
#define	SHIFT		14	/* log2(BIGBYTES)			*/
#define	NHASH		128	/* # hash table entries. must be power	*/
				/* of 2.				*/


extern kmutex_t	kma_lock;	/* mutex protecting all kmem data */


/* *****************************STRUCTURES***************************** */

/*
 *	The freebuf structure is overlaid on every buffer in the free
 *	list, so we don't use extra space for buffer headers.  This
 *	limits the minimum allocable buffer size to 16 bytes.
 */

typedef struct fbuf {
	struct fbuf	*fb_nextp;	  /* next free buffer		*/
	struct fbuf	*fb_prevp;	  /* previous free buffer	*/
	ulong		fb_mask;	  /* mask to apply to bitmap	*/
	union {
		struct bpool	*fb_poolp; /* corresp. pool		*/
		ulong		fb_state;  /* DELAYED or not		*/
		ulong		*fb_mapp;  /* corresp. word of bitmap	*/
	} fb_union;
} freebuf;

/*
 *	The freelist structure is the free list header for every class
 *	(size) of buffer.  Maintains pointers and state information
 *	(counters) about the class.
 */

typedef struct flist {
	freebuf		*fl_nextp;	/* first buffer in free list	*/
	freebuf		*fl_prevp;	/* last buffer in free list	*/
	ulong		fl_slack;	/* state var. for memory mgmt	*/
	ulong		fl_mask;	/* mask to apply to bitmap	*/
	ulong		fl_nbits;	/* # of bits to mask on/off	*/
} freelist;

/*
 *	Structure for buffer pools.
 *
 *	We keep count of the number of buffers from the largest class
 *	in the pool that are in use.  Whenever a MAXA* buffer is allocated
 *	(including when it is split to satisfy smaller requests), increment
 *	the counter.  When a MAXA* is freed, decrement.  When the counter
 *	goes to zero, the pool may be freed.
 *
 */

typedef struct bpool {
	unchar		*bp_startp;	/* unaligned start address	*/
	unchar		*bp_alignp;	/* aligned start address	*/
	ulong		bp_inuse;	/* # of MAXA* buffers in use	*/
	ulong		bp_status;	/* current status of pool	*/
	ulong		*bp_bitmapp;	/* pointer to bitmap		*/
	ulong		bp_expmin;	/* exponent of smallest class	*/
	ulong		bp_expmax;	/* exponent of largest class	*/
} bufpool;

/*
 *	Buffer pool status flags; bp_status.
 */
#define	BP_IDLE	0x1

/*
 *	Hash structure
 *	To make the VALID check more efficient, we duplicate the pool
 *	(aligned) start and end address in the hashpool structure.
 */

typedef struct hpool {
	bufpool		*hp_poolp;	/* pool that owns this link	*/
	unchar		*hp_alignp;	/* buffer pool start address	*/
	unchar		*hp_endp;	/* buffer pool end address	*/
	struct hpool	*hp_nextp;	/* next pool in hash chain	*/
	struct hpool	*hp_prevp;	/* prev pool in hash chain	*/
} hashpool;


/* *****************************MACROS********************************* */

/*
 * The kmac driver MUST be preloaded before turning on any flags which will
 * access the driver.  OTherwise, kmem_worry won't be present and you won't
 * get to the function. Also the kmac driver must always return EBUSY from
 * it's fini routine so it doesn't get unloaded, since we don't autoload it
 * (like via a stub) and the kmem_worry_func addr would be bogus.
 * The reason it must stay resident and that it doesn't have a stub is that
 * if we start to load a module then
 * the module subsystem does a kmem_alloc which calls into kmac which tries
 * to load we've recursed into the module subsystem which is not supported.
 */
#define	PARANOID(a, b, c, d) \
	if (Km_Paranoid || kmacctflag) { \
		static int (*kmem_worry_func)(); \
		int (*func)(); \
		if ((func = kmem_worry_func) != NULL) \
			(*func)((a), (b), (c), (d)); \
		else { \
			kmem_worry_func = func = \
			    (int (*)())modgetsymvalue("kmem_worry", 0); \
			if (func != NULL) \
			(*func)((a), (b), (c), (d)); \
		} \
	}


/*	Buffer free list macros (macros rather than routines for speed)	*/

/*
 *	Free BUFHDR to the head of LIST
 */

#define	HEADFREE(list, bufhdr) \
		(bufhdr)->fb_nextp = (list)->fl_nextp; \
		(bufhdr)->fb_nextp->fb_prevp = (bufhdr); \
		(bufhdr)->fb_prevp = (freebuf *)(list); \
		(list)->fl_nextp = (bufhdr);


/*
 *	Free BUFHDR to tail of LIST.
 */

#define	TAILFREE(list, bufhdr) \
		(bufhdr)->fb_prevp = (list)->fl_prevp; \
		(bufhdr)->fb_prevp->fb_nextp = (bufhdr); \
		(bufhdr)->fb_nextp = (freebuf *)(list); \
		(list)->fl_prevp = (bufhdr);

/*
 *	Take BUFHDR from (the middle of) its list
 */

#define	UNLINK(bufhdr) \
		(bufhdr)->fb_nextp->fb_prevp = (bufhdr)->fb_prevp; \
		(bufhdr)->fb_prevp->fb_nextp = (bufhdr)->fb_nextp;

/*
 *	Take BUFHDR from the head of the list LIST
 */

#define	UNLINKHEAD(list, bufhdr) \
		(list)->fl_nextp = (bufhdr)->fb_nextp; \
		(bufhdr)->fb_nextp->fb_prevp = (freebuf *)(list);



/*	Pool hash list macros	*/

/*
 *	Calculate the hash bucket for the pool that contains
 *	buffer with address A
 */

#define	HASH(a)		((((ulong)a) >> SHIFT) & (NHASH - 1))


/*
 *	Test if address A is truly in hashpool H
 */

#define	VALID(a, h) \
	((h)->hp_alignp <= (unchar *)(a) && (unchar *)(a) < (h)->hp_endp)

/*
 *	Add hashpool P to the hash chain under hash bucket I
 *	NOTE: no check on valid i -- caller must do it.
 */

#define	ADDHASH(p, i) \
			if (Km_HashLists[i] != (hashpool *)NULL) \
				Km_HashLists[i]->hp_prevp = (p); \
			(p)->hp_nextp = Km_HashLists[i]; \
			(p)->hp_prevp = (hashpool *)NULL; \
			Km_HashLists[i] = (p);


/*
 *	Remove pool P from hash chain
 *	NOTE: no check on valid i -- caller must do it.
 */

#define	DELHASH(p, i) \
			if ((p)->hp_prevp) \
				(p)->hp_prevp->hp_nextp = (p)->hp_nextp; \
			if ((p)->hp_nextp) \
				(p)->hp_nextp->hp_prevp = (p)->hp_prevp; \
			if ((p) == Km_HashLists[(i)]) \
				Km_HashLists[(i)] = (p)->hp_nextp;



/*
 *	Find the pool P containing address A
 *	Uses extern Km_Hp as hash pointer.
 */

#define	LOOKUP(a, p) \
			for (p = (bufpool *)NULL, \
			    Km_Hp = Km_HashLists[HASH(a)]; \
			    Km_Hp != (hashpool *)NULL; \
			    Km_Hp = Km_Hp->hp_nextp) { \
				if (VALID(a, Km_Hp)) { \
					p = Km_Hp->hp_poolp; \
					break; \
				} \
			}

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_KMA_H */
