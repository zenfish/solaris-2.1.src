/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)kma.c	1.20	92/07/14 SMI"	/* from SVr4.0 1.50 */

/*
 *	kernel memory allocator
 *
 *	public routines:
 *		kmem_init()		initialization
 *		kmem_alloc()		allocate memory
 *		kmem_zalloc()		allocate and zero-out memory
 *		kmem_fast_alloc()	quick allocation
 *		kmem_fast_zalloc()	quick zero'd-out allocation
 *		kmem_free()		free memory
 *		kmem_fast_free()	free memory from kmem_fast_[z]alloc
 *
 *	internal routines:
 *		kmem_allocpool()	allocate memory ("buffer") pool
 *		kmem_freepool()		free memory pool
 *		kmem_coalesce()		coalesce freed memory with "buddy"
 *
 *	STREAMS-only routines:	(for bufcall() compatibility)
 *		kmem_avail()		returns estimate of avail mem
 *
 * 	Locking Notes:
 *		The mutex kma_lock protects the kma data structures.
 *		This lock is not held during calls to kmem_getpages since
 *		it may block which would lead to deadlock (kmem_free could
 *		not be entered if kmem_alloc is still holding kma_lock).
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/kmem.h>
#include <sys/tuneable.h>
#include <sys/sysinfo.h>
#include <sys/systm.h>
#include <sys/kma.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/kmacct.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/vtrace.h>

#ifndef TRUE
#define	TRUE	1
#define	FALSE	0
#endif /* !TRUE */

#ifndef SUCCESS
#define	SUCCESS	0
#define	TRYAGAIN	1
#define	FAILURE	-1
#endif /* !SUCCESS */

/*
 *	The Km_FreeLists array heads the list of free buffers.  It has
 *	one structure element for each size of memory we can allocate,
 *	from MINSMALL to MAXBIG, in power of 2.  The layout is:
 *	    <first free><last free><#slack><mask><nmaskbits>
 *	The free buffers are in a doubly-linked list, initially
 *	empty (hence first and last both point to the head of the list).
 */
freelist Km_FreeLists[] = {

	{
		(freebuf *)&Km_FreeLists[0],	/* MINSMALL	*/
		(freebuf *)&Km_FreeLists[0],
		0, BITMASK1, 1
	},
	{
		(freebuf *)&Km_FreeLists[1],	/* MINASMALL	*/
		(freebuf *)&Km_FreeLists[1],
		0, BITMASK2, 2
	},
	{
		(freebuf *)&Km_FreeLists[2],
		(freebuf *)&Km_FreeLists[2],
		0, BITMASK4, 4
	},
	{
		(freebuf *)&Km_FreeLists[3],
		(freebuf *)&Km_FreeLists[3],
		0, BITMASK8, 8
	},
	{
		(freebuf *)&Km_FreeLists[4],
		(freebuf *)&Km_FreeLists[4],
		0, BITMASK16, 16
	},
	{
		(freebuf *)&Km_FreeLists[5],	/* MAXSMALL, MAXASMALL	*/
		(freebuf *)&Km_FreeLists[5],
		0, BITMASK32, 32
	},
	{
		(freebuf *)&Km_FreeLists[6],	/* MINBIG, MINABIG	*/
		(freebuf *)&Km_FreeLists[6],
		0, BITMASK1, 1
	},
	{
		(freebuf *)&Km_FreeLists[7],
		(freebuf *)&Km_FreeLists[7],
		0, BITMASK2, 2
	},
	{
		(freebuf *)&Km_FreeLists[8],
		(freebuf *)&Km_FreeLists[8],
		0, BITMASK4, 4
	},
	{
		(freebuf *)&Km_FreeLists[9],	/* MAXABIG	*/
		(freebuf *)&Km_FreeLists[9],
		0, BITMASK8, 8
	},
	{
		(freebuf *)&Km_FreeLists[10],
		(freebuf *)&Km_FreeLists[10],
		0, BITMASK16, 16
	},
	{
		(freebuf *)&Km_FreeLists[11],	/* MAXBIG	*/
		(freebuf *)&Km_FreeLists[11],
		0, BITMASK32, 32
	}
};



/*
 * Array of hash buckets; the pools that hash to bucket i are
 * doubly linked under Km_HashLists[i]
 */
static hashpool	*Km_HashLists[NHASH];
static hashpool	*Km_Hp;		/* hash ptr used in LOOKUP macro	*/
static bufpool	*Km_NewSmall;	/* most recently allocated small pool	*/
static bufpool	*Km_NewBig;	/* most recently allocated big pool	*/
static bufpool	*Km_Idlep[NIDLEP]; /* pools to be freed			*/
static kcondvar_t Km_Idlep_cv;
static bufpool	*Km_Idle2p[NIDLEP]; /* dup Km_Idle - see kmem_freepool	*/
static int	Km_IdleI;	/* index into Km_Idlep			*/
static int	Km_IdleJ;	/* index into Km_Idle2p			*/
static int	Km_SmallWanted;	/* min small request slept for		*/
static kcondvar_t Km_SmallWanted_cv;
static int	Km_BigWanted;	/* min big request slept for		*/
static kcondvar_t Km_BigWanted_cv;
static int	Km_OsizeWanted;	/* min outsize request slept for	*/
static kcondvar_t Km_OsizeWanted_cv;

/*
 * 	use flags to keep track of pool allocation/freeing.
 */
static int	Km_SmAllocOn;	/* TRUE -> are in the middle of		*/
				/*	allocating a small pool		*/
static kcondvar_t Km_SmAllocOn_cv;
static int	Km_BgAllocOn;	/* TRUE -> are in the middle of		*/
				/*	allocating a big pool		*/
static kcondvar_t Km_BgAllocOn_cv;

int	Km_pools[KMEM_NCLASS];	/* # of pools in each class	*/
int	Km_allocspool;		/* # of calls to kmem_allocspool */
int	Km_allocbpool;		/* # of calls to kmem_allocbpool */
int	Km_freepool;		/* # of calls to kmem_freepool */

/*
 * Flag indicating if the kmem pools are ready for use.
 */
int Km_ready = 0;

/*
 *	To prevent thrashing under light traffic, we allocate "golden"
 *	buffers, one from the most recently allocated pool in each class.
 *	Since these are the first buffers allocated, they are at the
 *	high end of each pool and thus cause minimal fragmentation.
 */
unchar	*Km_Golden[2];

/*
 * Mutex used to protect kma data structures and provide synchronization
 * for callers when resources are depleted.
 */
kmutex_t	kma_lock;

/*
 * stuff to help debug panics caused by drivers/modules using memory
 * after it's freed, or writing past the end of allocated memory.
 *
 * if Km_Paranoid is set, we'll call kmem_worry() to check freelist headers
 * on entering and leaving kmem_alloc(), kmem_free(), and kmem_coalesce().
 * if Km_CheckAll is also set, will check entire freelist, instead of just
 * headers
 *
 * if kmacctflag is set, the KMACCT driver will collect counts of memory
 * usage to detect memory allocated but never freed. You can set this
 * flag when the kernel starts running to turn on accounting early in the
 * boot process (it will come on right after mod_setup() in startup()).
 *
 * if Km_TraceAddr is set, kmem_worry() will calldebug when allocating or
 * freein that addr.
 */
int	Km_Paranoid = FALSE;
int	Km_CheckAll = FALSE;
int	kmacctflag = FALSE;
int 	kmacctboot;
unchar	*Km_TraceAddr = (unchar *)NULL;
extern void	kmem_worry();


/*	kmem routines	*/
void		kmem_init();
_VOID		*kmem_alloc();
_VOID		*kmem_zalloc();
_VOID		*kmem_fast_alloc();
_VOID		*kmem_fast_zalloc();
void		kmem_free();
void		kmem_fast_free();
void		kmem_freepool(); /* called from main, so not static */
ulong		kmem_avail();	 /* only for STREAMS bufcall support */
static int	kmem_allocspool();
static int	kmem_allocbpool();
static void	kmem_coalesce();



/*	external variables	*/
extern int	availrmem;
extern int	availsmem;
extern u_int 	pages_pp_kernel;
extern kmutex_t  freemem_lock;
extern char	qrunflag;

/*
 * kmem_init	initialize memory manager
 *		run from main at boot time
 *
 *		call kmem_alloc[sb]pool to allocate 1 pool of each size
 *		small pool *MUST* be allocated before big, because
 *		will call kmem_alloc() to get memory for structs and
 *		bitmap for big pool.
 *		allocate a "golden" buffer from each pool to prevent
 *		thrashing under light load.
 */
void
kmem_init()
{
	mutex_enter(&kma_lock);
	if (kmem_allocspool(KM_NOSLEEP) != SUCCESS) {
		cmn_err(CE_PANIC,
		"kmem_init: failed to allocate small pool\n");
	}
	mutex_exit(&kma_lock);
	Km_Golden[0] = (unchar *)kmem_alloc(MINASMALL, KM_NOSLEEP);
	mutex_enter(&kma_lock);
	if (kmem_allocbpool(KM_NOSLEEP) != SUCCESS) {
		cmn_err(CE_PANIC,
		"kmem_init: failed to allocate big pool\n");
	}
	mutex_exit(&kma_lock);
	Km_Golden[1] = (unchar *)kmem_alloc(MINABIG, KM_NOSLEEP);
	Km_ready = 1;
	return;
}


/*
 * kmem_allocspool		allocate small buffer pool
 *
 * input:
 *	flags		flags (see below)
 * return codes:
 *	SUCCESS		ok
 *	TRYAGAIN	in the middle of allocating a pool -- try again later
 *	FAILURE		fall on sword
 *
 * Get a chunk of memory from system page allocator, align both ends,
 * set up bufpool & hashpools structure, link onto the hash chain.
 * Walk thru the memory, breaking it into MAXA* pieces (largest allocable size),
 * and putting these pieces on the MAXA* free list.
 *
 * flags:
 *	KM_NOSLEEP		do not sleep
 *
 * Note:
 *	Much of the code is 3B2-dependent.
 *	Aligning the start and end of the buffer pool causes the pool
 *	to be slightly smaller than SMALLBYTES.
 */

static int
kmem_allocspool(flags)
int	flags;		/* flags	*/
{

	register freelist	*listp;	/* ptr to corres. free list	*/
	register bufpool	*poolp;	/* ptr to corres. pool		*/
	register hashpool	*hashp;	/* ptr to hash chain		*/
	register unchar		*memp;	/* ptr to current buffer	*/
	register unchar		*startp; /* save unaligned start  	*/
	register unchar		*endp;	/* ptr to end of buffer space	*/
	ulong			*wordp;	/* bitmap ptr for current buf	*/
	int			 hashi;	/* hash index			*/
	int			 hashj;	/* hash index			*/

	TRACE_2(TR_FAC_KMEM, TR_KMEM_ALLOCSPOOL_START,
		"kmem_allocspool_start:caller %K flags %x", caller(), flags);

	ASSERT(MUTEX_HELD(&kma_lock));
	++Km_allocspool;	/* count calls to kmem_allocspool */
	/*
	 * If already allocating a pool -- don't start a new one.
	 * The exception is when KM_NOSLEEP is passed. We don't
	 * want to return a TRYAGAIN (results in NULL being
	 * returned from kmem_alloc) just because another page
	 * is being allocated.
	 */
	if (Km_SmAllocOn == TRUE && !(flags & KM_NOSLEEP)) {
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCSPOOL_END,
			"kmem_allocspool_end:error %d", TRYAGAIN);
		return (TRYAGAIN);
	}
	Km_SmAllocOn = TRUE;

	/*
	 *	Set up the buffer pool and "free" the memory
	 */
	mutex_enter(&freemem_lock);
	if (((availrmem - SMALLCLICKS) < tune.t_minarmem) ||
	    ((availsmem - SMALLCLICKS) < tune.t_minasmem)) {
		Km_SmAllocOn = FALSE;
		mutex_exit(&freemem_lock);
		cv_broadcast(&Km_SmAllocOn_cv);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCSPOOL_END,
			"kmem_allocspool_end:error %d", FAILURE);
		return (FAILURE);
	}

	/* assume success */
	availrmem -= SMALLCLICKS;
	availsmem -= SMALLCLICKS;
	pages_pp_kernel += SMALLCLICKS;
	mutex_exit(&freemem_lock);

	mutex_exit(&kma_lock);
	if (!(memp = (unchar *)kmem_getpages((int)SMALLCLICKS,
	    flags))) {

		mutex_enter(&kma_lock);
		mutex_enter(&freemem_lock);
		/* back off */
		availrmem += SMALLCLICKS;
		availsmem += SMALLCLICKS;
		pages_pp_kernel -= SMALLCLICKS;
		mutex_exit(&freemem_lock);

		Km_SmAllocOn = FALSE;
		cv_broadcast(&Km_SmAllocOn_cv);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCSPOOL_END,
			"kmem_allocspool_end:error %d", FAILURE);
		return (FAILURE);
	}
	mutex_enter(&kma_lock);
	startp = memp;

	/* set list ptr to free list for MAXASMALL bufs	*/
	listp = Km_FreeLists + SMAXOFFSET;

	/*	Truncate any odd-aligned ending to the pool */
	endp = (unchar *) (((ulong)memp + SMALLBYTES) &
					(~(MAXASMALL - 1)));

	/*	Align the start of the pool */
	memp = (unchar *) (((ulong)memp + MAXASMALL - 1) &
					(~(MAXASMALL - 1)));

	/*
	 * Take 2 buffers off the top: one to use as bufpool
	 * and hashpool structs, the other as bitmap.
	 * This will work so long as
	 *	(sizeof (bufpool) +
	 *	2*sizeof (hashpool)) <= MAXASMALL
	 * and
	 *	SMALLBYTES/(MINSMALL*8) <= MAXASMALL
	 *
	 * (need one bit in bitmap for each min-size buffer
	 * in pool, so to get bitmap size in bytes we divide
	 * pool size by (min buffer size * 8).)
	 *
	 * In other words, dependencies lurk.
	 *
	 */
	poolp = (bufpool *)memp;
	wordp = poolp->bp_bitmapp = (ulong *)((ulong)memp + MAXASMALL);
	poolp->bp_startp = startp;
	poolp->bp_alignp = memp;
	poolp->bp_inuse = 0;
	poolp->bp_status = 0;
	poolp->bp_expmin = MINSIDX;
	poolp->bp_expmax = MAXSIDX;

	/*
	 * Every pool is hashed into at least 1 list.
	 * If the hash function of the end address is different
	 * than that of the start, create another hash structure
	 * and add it under the second hash chain.
	 * This double-hashing at init avoids having to
	 * look thru 2 hashchains in LOOKUP during
	 * alloc's & free's.
	 */
	hashi = HASH(startp);
	hashj = HASH(startp + SMALLBYTES - 1); /* hash unaligned end */
	hashp = (hashpool *)((ulong)memp + sizeof (bufpool));
	hashp->hp_poolp = poolp;
	hashp->hp_alignp = memp;
	hashp->hp_endp = endp;
	ADDHASH(hashp, hashi);
	if (hashi != hashj) {
		hashp = (hashpool *)((ulong)hashp + sizeof (hashpool));
		hashp->hp_poolp = poolp;
		hashp->hp_alignp = memp;
		hashp->hp_endp = endp;
		ADDHASH(hashp, hashj);
	}

	/*
	 * Skip memp over the 2 buffers we've used
	 */
	memp += (2 * MAXASMALL);

	/*
	 * "Free" the new memory.
	 * Since the buffer are max size and cannot be coalesced,
	 * their state is assumed to be DELAYED and fb_union
	 * is used to cache pool pointer.
	 */
	while (memp < endp) {
		HEADFREE(listp, (freebuf *)memp);
		((freebuf *)memp)->fb_union.fb_poolp = poolp;
		memp += MAXASMALL;
	}
	/*
	 * All maxsize bufs are DELAYED, so mark busy in bitmap
	 */
	memp = (unchar *)(wordp + (SMALLBYTES/MAXSMALL));
	do {
		*wordp = BITMASK32;
	} while (++wordp < (ulong *)memp);

	/*
	 * init counters, remembering that we've stolen 2 buffers
	 */
	kmeminfo.km_mem[KMEM_SMALL] +=
		(ulong)endp - (ulong)poolp->bp_alignp - (2*MAXASMALL);
	++Km_pools[KMEM_SMALL];
	Km_NewSmall = poolp;

	Km_SmAllocOn = FALSE;
	cv_broadcast(&Km_SmAllocOn_cv);
	TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCSPOOL_END,
		"kmem_allocspool_end:error %d", SUCCESS);
	return (SUCCESS);
}

/*
 * kmem_allocbpool		allocate big buffer pool
 *
 * input:
 *	flags		flags (see below)
 * return codes:
 *	SUCCESS		ok
 *	TRYAGAIN	in the middle of allocating a pool -- try again later
 *	FAILURE		fall on sword
 *
 * Get a chunk of memory from system page allocator, align both ends,
 * set up bufpool & hashpools structure, link onto the hash chain.
 * Walk thru the memory, breaking it into MAXA* pieces (largest allocable size),
 * and putting these pieces on the MAXA* free list.
 *
 * flags:
 *	KM_NOSLEEP		do not sleep
 *
 * Note:
 *	Much of the code is 3B2-dependent.
 *	Aligning the start and end of the buffer pool causes the pool
 *	to be slightly smaller than BIGBYTES.
 */

static int
kmem_allocbpool(flags)
int	flags;		/* flags	*/
{
	register freelist	*listp;	/* ptr to corres. free list	*/
	register bufpool	*poolp;	/* ptr to corres. pool		*/
	register hashpool	*hashp;	/* ptr to hash chain		*/
	register unchar		*memp;	/* ptr to current buffer	*/
	register unchar		*startp; /* save unaligned start  	*/
	register unchar		*endp;	/* ptr to end of buffer space	*/
	ulong			*wordp;	/* bitmap ptr for current buf	*/
	int			 hashi;	/* hash index			*/
	int			 hashj;	/* hash index			*/

	TRACE_2(TR_FAC_KMEM, TR_KMEM_ALLOCBPOOL_START,
		"kmem_allocbpool_start:caller %K flags %x", caller(), flags);

	ASSERT(MUTEX_HELD(&kma_lock));
	++Km_allocbpool;	/* count calls to kmem_allocbpool */
	/*
	 * if are already allocating a pool -- don't start a new one
	 */
	if (Km_BgAllocOn == TRUE && !(flags & KM_NOSLEEP)) {
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCBPOOL_END,
			"kmem_allocbpool_end:error %d", TRYAGAIN);
		return (TRYAGAIN);
	}
	Km_BgAllocOn = TRUE;

	/*
	 *	Set up the buffer pool and "free" the memory
	 */

	mutex_enter(&freemem_lock); /* for availsmem and availrmem */
	if (((availrmem - BIGCLICKS) < tune.t_minarmem) ||
	    ((availsmem - BIGCLICKS) < tune.t_minasmem)) {
		Km_BgAllocOn = FALSE;
		cv_broadcast(&Km_BgAllocOn_cv);
		mutex_exit(&freemem_lock);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCBPOOL_END,
			"kmem_allocbpool_end:error %d", FAILURE);
		return (FAILURE);
	}
	availrmem -= BIGCLICKS;
	availsmem -= BIGCLICKS;
	pages_pp_kernel += BIGCLICKS;
	mutex_exit(&freemem_lock);
	mutex_exit(&kma_lock);

	if (!(memp = (unchar *)kmem_getpages((int)BIGCLICKS,
	    flags))) {
		mutex_enter(&freemem_lock);
		availrmem += BIGCLICKS;
		availsmem += BIGCLICKS;
		pages_pp_kernel -= BIGCLICKS;
		mutex_exit(&freemem_lock);

		mutex_enter(&kma_lock);
		Km_BgAllocOn = FALSE;
		cv_broadcast(&Km_BgAllocOn_cv);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCBPOOL_END,
			"kmem_allocbpool_end:error %d", FAILURE);
		return (FAILURE);
	}
	startp = memp;

	/* set list ptr to free list for MAXABIG bufs	*/
	listp = Km_FreeLists + BMAXOFFSET;

	/*	Truncate any odd-aligned ending to the pool */
	endp = (unchar *) (((ulong)memp + BIGBYTES) &
					(~(MAXABIG - 1)));

	/*	Align the start of the pool */
	memp = (unchar *) (((ulong)memp + MAXABIG - 1) &
					(~(MAXABIG - 1)));

	/*
	 * Get space for bufpool struct and bitmap from kmem_alloc().
	 */
	if ((poolp = (bufpool *)kmem_alloc((sizeof (bufpool) +
	    (2 * sizeof (hashpool)) + (BIGBYTES/(MINBIG*8))), flags)) ==
		(bufpool *)NULL) {

		mutex_enter(&kma_lock);
		kmem_freepages((caddr_t)memp, BIGCLICKS);
		mutex_enter(&freemem_lock);
		availrmem += BIGCLICKS;
		availsmem += BIGCLICKS;
		pages_pp_kernel -= BIGCLICKS;
		mutex_exit(&freemem_lock);

		Km_BgAllocOn = FALSE;
		cv_broadcast(&Km_BgAllocOn_cv);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCBPOOL_END,
			"kmem_allocbpool_end:error %d", FAILURE);
		return (FAILURE);
	}
	mutex_enter(&kma_lock);
	hashp = (hashpool *)((ulong)poolp + sizeof (bufpool));
	wordp = poolp->bp_bitmapp =
		(ulong *)((ulong)hashp + (2 * sizeof (hashpool)));
	poolp->bp_startp = startp;
	poolp->bp_alignp = memp;
	poolp->bp_inuse = 0;
	poolp->bp_status = 0;
	poolp->bp_expmin = MINBIDX;
	poolp->bp_expmax = MAXBIDX;

	/*
	 * Every pool is hashed into at least 1 list.
	 * If the hash function of the end address is different
	 * than that of the start, create another hash structure
	 * and add it under the second hash chain.
	 * This double-hashing at init avoids having to
	 * look thru 2 hashchains in LOOKUP during
	 * alloc's & free's.
	 */
	hashi = HASH(startp);
	hashj = HASH(startp + BIGBYTES - 1); /* hash unaligned end */
	hashp->hp_poolp = poolp;
	hashp->hp_alignp = memp;
	hashp->hp_endp = endp;
	ADDHASH(hashp, hashi);
	if (hashi != hashj) {
		hashp = (hashpool *)((ulong)hashp + sizeof (hashpool));
		hashp->hp_poolp = poolp;
		hashp->hp_alignp = memp;
		hashp->hp_endp = endp;
		ADDHASH(hashp, hashj);
	}

	/*
	 * "Free" the new memory.
	 * Since the buffer are max size and cannot be coalesced,
	 * their state is assumed to be DELAYED and fb_union
	 * is used to cache pool pointer.
	 */
	while (memp < endp) {
		HEADFREE(listp, (freebuf *)memp);
		((freebuf *)memp)->fb_union.fb_poolp = poolp;
		memp += MAXABIG;
	}
	/*
	 * All maxsize bufs are DELAYED, so mark busy in bitmap
	 */
	memp = (unchar *)(wordp + (BIGBYTES/MAXBIG));
	do {
		*wordp = BITMASK32;
	} while (++wordp < (ulong *)memp);

	/*
	 * init counters
	 */
	kmeminfo.km_mem[KMEM_LARGE] +=
		(ulong)endp - (ulong)poolp->bp_alignp;
	++Km_pools[KMEM_LARGE];
	Km_NewBig = poolp;

	Km_BgAllocOn = FALSE;
	cv_broadcast(&Km_BgAllocOn_cv);
	TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOCBPOOL_END,
		"kmem_allocbpool_end:error %d", SUCCESS);
	return (SUCCESS);
}

/*
 * kmem_alloc		allocate memory
 *
 * input:
 *	size		request size in bytes
 *	flags		flags (see below)
 * returns:
 *	memory address
 *	NULL on failure
 *
 * If requested buffer size is bigger than MAXABIG, allocate it directly
 * and return it.
 * Else, search the freelist for a buffer of the requested size.
 * If found, return it.
 * Else search thru freelist for a bigger buffer.  Split larger buffer
 * into "buddies" until get one of the desired size.  Return it.
 * If there are no larger buffers in pool, allocate a new pool.
 * If new pool alloc fails, return NULL.  Otherwise, repeat above with
 * new pool.
 *
 * flags:
 *	KM_NOSLEEP		do not sleep
 */

_VOID *
kmem_alloc(size, flags)
size_t	size;		/* request size in bytes		*/
int	flags;		/* flags				*/
{
	register freelist	*listp;		/* free list ptr	*/
	register freebuf	*bufp;		/* freebuf to return 	*/
	register size_t		tmpsiz;		/* size of current list	*/
	register size_t		newsiz;		/* stop-splitting size	*/
	ulong			max;		/* max pool buf size	*/
	int			poolrtn;	/* result of pool alloc	*/

	TRACE_3(TR_FAC_KMEM, TR_KMEM_ALLOC_START,
		"kmem_alloc_start:caller %K size %d flags %x",
		caller(), size, flags);

	if (size == 0) {
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
			"kmem_alloc_end:kmem addr %x", NULL);
		return ((_VOID *)NULL);
	}

	if (size <= MAXASMALL) {
		listp = Km_FreeLists + SMINOFFSET;
		tmpsiz = MINASMALL;
		max = MAXASMALL;
	} else if (size <= MAXABIG) {
		listp = Km_FreeLists + BMINOFFSET;
		tmpsiz = MINABIG;
		max = MAXABIG;
	} else {
		/*
		 *	outside big pool limit - allocate directly
		 */

		ulong	 clicks;
		clicks = btoc(size); /*	convert size to pages */
		mutex_enter(&kma_lock);
		PARANOID("entering kmem_alloc", KMACCT_ALLOC, (_VOID *)NULL,
			size);

osizeagain:
		if (((availrmem - clicks) < tune.t_minarmem) ||
		    ((availsmem - clicks) < tune.t_minasmem)) {
			if (!(flags & KM_NOSLEEP)) {
				/* out of memory -- sleep for it */
				if (size < Km_OsizeWanted ||
						Km_OsizeWanted == 0)
					Km_OsizeWanted = size;
				cv_wait(&Km_OsizeWanted_cv, &kma_lock);
				goto osizeagain;
			}
			PARANOID("leaving kmem_alloc", KMACCT_ALLOC,
							(_VOID *)NULL, size);
			mutex_exit(&kma_lock);
			TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
				"kmem_alloc_end:kmem addr %x", NULL);
			return ((_VOID *)NULL);
		}

		mutex_enter(&freemem_lock);
		availrmem -= clicks;
		availsmem -= clicks;
		pages_pp_kernel += clicks;
		mutex_exit(&freemem_lock);

		/* assume success */
		kmeminfo.km_alloc[KMEM_OSIZE] += (ulong)ctob(clicks);
		mutex_exit(&kma_lock);
		if (!(bufp = (freebuf *)kmem_getpages((int)clicks,
		    flags))) {
			mutex_enter(&freemem_lock);
			/* back off */
			availrmem += clicks;
			availsmem += clicks;
			pages_pp_kernel -= clicks;
			mutex_exit(&freemem_lock);

			mutex_enter(&kma_lock);
			kmeminfo.km_alloc[KMEM_OSIZE] -= (ulong)ctob(clicks);
			if (!(flags & KM_NOSLEEP)) {
				/* out of memory -- sleep for it */
				if (size < Km_OsizeWanted ||
				Km_OsizeWanted == 0)
					Km_OsizeWanted = size;
				cv_wait(&Km_OsizeWanted_cv, &kma_lock);
				goto osizeagain;
			}
			++kmeminfo.km_fail[KMEM_OSIZE];
			PARANOID("leaving kmem_alloc", KMACCT_ALLOC,
							(_VOID *)NULL, 0);
			mutex_exit(&kma_lock);
			TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
				"kmem_alloc_end:kmem addr %x", NULL);
			return ((_VOID *)NULL);
		}
		PARANOID("leaving kmem_alloc", KMACCT_ALLOC,
						(_VOID *)bufp, size);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
			"kmem_alloc_end:kmem addr %x", bufp);
		return ((_VOID *)bufp);
	}

	mutex_enter(&kma_lock);
allocTop:
	while (tmpsiz < size) {	/* find correct freelist	*/
		tmpsiz <<= 1;
		++listp;
	}

allocMaxagain:
	/*
	 *	If there is a buffer on the correct-size free list, take it.
	 *	If it is not DELAYED (max size buffers are by definition
	 *	DELAYED), mark it allocated in bitmap.
	 *	fb_poolp will have been init'd in kmem_allocpool() or
	 *	kmem_coalesce().  fb_mapp, fb_mask will have been init'd
	 *	in kmem_coalesce().
	 */
	PARANOID("kmem_alloc @allocMaxagain", KMACCT_ALLOC, (_VOID *)NULL, 0);
	if ((bufp = listp->fl_nextp) != (freebuf *)listp) {
		ASSERT(((int)bufp & 3) == 0);	/* catch alignment traps here */
		if (tmpsiz < max && bufp->fb_union.fb_state != DELAYED) {
			ASSERT(((int)(bufp->fb_union.fb_mapp) & 3) == 0);
			*bufp->fb_union.fb_mapp |= bufp->fb_mask;
			++listp->fl_slack;
		} else {
			listp->fl_slack += 2;
			/*
			 * If is in largest class for this pool,
			 * bump inuse counter.
			 */
			if (tmpsiz == max)
				++(bufp->fb_union.fb_poolp->bp_inuse);
		}

		UNLINKHEAD(listp, bufp);

		if (max == MAXASMALL)
			kmeminfo.km_alloc[KMEM_SMALL] += (ulong)tmpsiz;
		else
			kmeminfo.km_alloc[KMEM_LARGE] += (ulong)tmpsiz;

		PARANOID("leaving kmem_alloc", KMACCT_ALLOC,
						(_VOID *)bufp, size);
		mutex_exit(&kma_lock);
		TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
			"kmem_alloc_end:kmem addr %x", bufp);
		return ((_VOID *)bufp);
	}

	/*
	 *	Otherwise, we have to look in the free lists of larger
	 *	buffers for one to split into appropriately sized pieces.
	 *	Search until we find a free buffer or until we run
	 *	out of lists.
	 */
	newsiz = tmpsiz;
	while (tmpsiz != max) {

		tmpsiz <<= 1;
		++listp;

allocagain:
		PARANOID("kmem_alloc @allocagain", KMACCT_ALLOC,
						(_VOID *)NULL, 0);
		if ((bufp = listp->fl_nextp) != (freebuf *)listp) {
			ASSERT(((int)bufp & 3) == 0);	/* check alignment */
			/*
			 * We found a buffer.  Take it from the list.
			 * If it's not delayed, mark it allocated in bitmap.
			 */
			UNLINKHEAD(listp, bufp);
			if (tmpsiz < max &&
			    bufp->fb_union.fb_state != DELAYED) {
				*bufp->fb_union.fb_mapp |= bufp->fb_mask;
				++listp->fl_slack;
			} else {
				listp->fl_slack += 2;
				if (tmpsiz == max)
					++(bufp->fb_union.fb_poolp->bp_inuse);
			}


			/*
			 * Split it until the buddies are the correct size,
			 * putting one buddy back on free list and continuing
			 * to split the other.
			 */
			do {
				--listp;
				tmpsiz >>= 1;
				HEADFREE(listp, bufp);
				bufp->fb_union.fb_state = DELAYED;
				bufp = (freebuf *) ((ulong)bufp + tmpsiz);
			} while (tmpsiz != newsiz);

			if (max == MAXASMALL)
				kmeminfo.km_alloc[KMEM_SMALL] += (ulong)newsiz;
			else
				kmeminfo.km_alloc[KMEM_LARGE] += (ulong)newsiz;
			PARANOID("leaving kmem_alloc", KMACCT_ALLOC,
						(_VOID *)bufp, size);
			mutex_exit(&kma_lock);
			TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
				"kmem_alloc_end:kmem addr %x", bufp);
			return ((_VOID *)bufp);

		}
	}

	/*
	 *	We've run out of buffers.
	 *	Allocate new pool and try again.
	 */
	if (size <= MAXASMALL) {
newspool:
		if ((poolrtn = kmem_allocspool(flags)) == TRYAGAIN &&
		    !(flags & KM_NOSLEEP)) {
			/*
			 * were in the middle of allocating a pool -- hang out
			 * for a bit, then try again
			 */
			cv_wait(&Km_SmAllocOn_cv, &kma_lock);
			goto newspool;
		}
		if (poolrtn == SUCCESS) {
			/*
			 * we know that all buffers (big enough to
			 * satisfy the outstanding request) are on
			 * the MAXASMALL freelist.  tmpsiz and listp
			 * will already have correct values, so just
			 * jump back in the middle of it.
			 */
			if (newsiz < MAXASMALL)
				goto allocagain;
			goto allocMaxagain;
		}
		if (!(flags & KM_NOSLEEP)) {
			/*
			 * we're out of memory, but we can sleep until it's
			 * freed up.   Km_SmallWanted is the minimum for which
			 * small-request proceesses should be awakened.
			 * We may be awakened by kmem_free() (i.e., new
			 * memory may be on a list we've already looked at)
			 * so we have to go back to the beginning.
			 */
			if (size < Km_SmallWanted || Km_SmallWanted == 0)
				Km_SmallWanted = size;
			cv_wait(&Km_SmallWanted_cv, &kma_lock);
			tmpsiz = MINASMALL;
			listp = Km_FreeLists + SMINOFFSET;
			goto allocTop;
		}
		++kmeminfo.km_fail[KMEM_SMALL];
	} else {
newbpool:
		if ((poolrtn = kmem_allocbpool(flags)) == TRYAGAIN &&
		    !(flags & KM_NOSLEEP)) {
			/*
			 * were in the middle of allocating a pool -- hang out
			 * for a bit, then try again
			 */
			cv_wait(&Km_BgAllocOn_cv, &kma_lock);
			goto newbpool;
		}
		if (poolrtn == SUCCESS) {
			/*
			 * we know that all buffers (big enough to
			 * satisfy the outstanding request) are on
			 * the MAXABIG freelist.  tmpsiz and listp
			 * will already have correct values, so just
			 * jump back in the middle of it.
			 */
			if (newsiz < MAXABIG)
				goto allocagain;
			goto allocMaxagain;
		}
		if (!(flags & KM_NOSLEEP)) {
			/*
			 * we're out of memory, but we can sleep until it's
			 * freed up.   Km_BigWanted is the minimum for which
			 * big-request proceesses should be awakened.
			 * We may be awakened by kmem_free() (i.e., new
			 * memory may be on a list we've already looked at)
			 * so we have to go back to the beginning.
			 */
			if (size < Km_BigWanted || Km_BigWanted == 0)
				Km_BigWanted = size;
			cv_wait(&Km_BigWanted_cv, &kma_lock);
			tmpsiz = MINABIG;
			listp = Km_FreeLists + BMINOFFSET;
			goto allocTop;
		}
		++kmeminfo.km_fail[KMEM_LARGE];
	}

	/*
	 *	We can't get another buffer pool, and we can't sleep
	 *	until memory is freed up.
	 */
	PARANOID("leaving kmem_alloc", KMACCT_ALLOC, (_VOID *)NULL, 0);
	mutex_exit(&kma_lock);
	TRACE_1(TR_FAC_KMEM, TR_KMEM_ALLOC_END,
		"kmem_alloc_end:kmem addr %x", bufp);
	return ((_VOID *)NULL);
}

/*
 * kmem_zalloc		allocate and zero-out memory
 *
 * input:
 *	size		request size in bytes
 *	flags		flags (see below)
 * returns:
 *	memory address
 * flags:
 *	KM_NOSLEEP		do not sleep
 */
_VOID *
kmem_zalloc(size, flags)
size_t	size;		/* request size in bytes		*/
int	flags;		/* flags				*/
{
	caddr_t res;

	TRACE_3(TR_FAC_KMEM, TR_KMEM_ZALLOC_START,
		"kmem_zalloc_start:caller %K size %d flags %x",
		caller(), size, flags);

	if ((res = (caddr_t)kmem_alloc(size, flags)) != (caddr_t)NULL)
		bzero(res, size);

	TRACE_1(TR_FAC_KMEM, TR_KMEM_ZALLOC_END,
		"kmem_zalloc_end:kmem addr %x", res);

	return ((_VOID *)res);
}

/*
 * The kmem_fast_* routines are for quickly allocating and freeing memory in
 * some commonly used size.  The chunks argument is used to reduce the
 * number of calls to kmem_alloc, and to reduce memory fragmentation.
 * The base argument is a caller allocated caddr_t * which is the base
 * of the free list of pieces of memory.  None of this memory is ever
 * freed, so these routines should be used only for structures that
 * will be reused often.
 */
_VOID *
kmem_fast_alloc(base, size, chunks, flags)
caddr_t	*base;	/* holds linked list of freed items */
size_t	size;	/* size of each item - constant for given base */
int	chunks;	/* number of items to alloc when needed */
int	flags;	/* flags (KM_SLEEP or KM_NOSLEEP) */
{
	caddr_t	p;

	TRACE_5(TR_FAC_KMEM, TR_KMEM_FAST_ALLOC_START,
		"kmem_fast_alloc_start:"
		"caller %K base %x size %d chunks %d flags %x",
		caller(), base, size, chunks, flags);

	if (*base == 0) {	/* no free chunks */
		if ((p = (caddr_t)kmem_alloc((size_t)(size * chunks), flags))
		== (caddr_t)NULL) {
			return ((_VOID *)NULL);
		}
		for (; --chunks >= 0; p += size) {
			/*
			 * Inline kmem_fast_free to avoid multiple mutex ops.
			 */
			*(caddr_t *)p = *base;
			*base = p;
		}
	}
	p = *base;
	*base = *(caddr_t *)p;

	TRACE_1(TR_FAC_KMEM, TR_KMEM_FAST_ALLOC_END,
		"kmem_fast_alloc_end:kmem addr %x", p)

	return ((_VOID *)p);
}

void
kmem_fast_free(base, p)
caddr_t *base, p;
{
	TRACE_3(TR_FAC_KMEM, TR_KMEM_FAST_FREE_START,
		"kmem_fast_free_start:caller %K base %x p %x",
		caller(), base, p);

	*(caddr_t *)p = *base;
	*base = p;

	TRACE_0(TR_FAC_KMEM, TR_KMEM_FAST_FREE_END, "kmem_fast_free_end");
}

/*
 * Like kmem_fast_alloc, but bzero the memory upon allocation.
 */
_VOID *
kmem_fast_zalloc(base, size, chunks, flags)
caddr_t *base;	/* holds linked list of freed items */
size_t	size;	/* size of each item - constant for given base */
int	chunks;	/* number of items to alloc when needed */
int	flags;	/* flags (KM_SLEEP or KM_NOSLEEP) */
{
	caddr_t res;

	TRACE_5(TR_FAC_KMEM, TR_KMEM_FAST_ZALLOC_START,
		"kmem_fast_zalloc_start:"
		"caller %K base %x size %d chunks %d flags %x",
		caller(), base, size, chunks, flags);

	if ((res = (caddr_t)kmem_fast_alloc(base, size, chunks, flags))
	!= (caddr_t)NULL)
		bzero(res, size);

	TRACE_1(TR_FAC_KMEM, TR_KMEM_FAST_ZALLOC_END,
		"kmem_fast_zalloc_end:kmem addr %x", res)

	return ((_VOID *)res);
}

/*
 * kmem_free		release memory allocated via kmem_alloc()
 *
 * input:
 *	addr		address to be freed
 *	size		size (in bytes)
 * return:
 *	none
 *
 * if addr is outsize buffer, free it directly and return.
 * else, find freelist for this buffer.
 * if is in lazy state, free "locally": return to freelist, set state
 * to DELAYED, don't update bitmap.
 * if in reclaiming or accelerated state, call kmem_coalesce to merge
 * with its buddy.
 * if in accelerated state and if there's another DELAYED buffer on the
 * freelist, call kmem_coalesce to coalesce that one, too.
 * return.
 */
void
kmem_free(addr, size)
_VOID	*addr;	/* address to be freed	*/
size_t	size;	/* size (in bytes)	*/
{

	register freebuf	*bufp;	/* overlay freebuf on addr */
	register freebuf	*buf2p;	/* freebuf for accelerated */
					/* mem. coalescing */
	register freelist	*listp;	/* corresponding freelist  */
	register size_t		tmpsiz;	/* size for list	   */
	ulong			max;	/* max size for list	   */
	/*
	 *	for STREAMS bufcall support
	 */
	extern char	strbcflag; /* bufcall functions ready to go */
	extern char	strbcwait; /* bufcall functions waiting */

	TRACE_3(TR_FAC_KMEM, TR_KMEM_FREE_START,
		"kmem_free_start:caller %K addr %x size %d",
		caller(), addr, size);

	if (addr == (_VOID *)NULL || size == 0) {
		TRACE_0(TR_FAC_KMEM, TR_KMEM_FREE_END, "kmem_free_end");
		return;
	}

	bufp = (freebuf *)addr;

	if (size > MAXABIG) {
		/*
		 *	was allocated directly -- free the same way
		 */
		ulong	clicks;

		/*
		 * address must be aligned on page boundary
		 */
		ASSERT (((ulong)bufp & (ulong)(PAGESIZE-1)) == 0);

		clicks = btoc(size);
		kmem_freepages((caddr_t)addr, (int)clicks);

		mutex_enter(&freemem_lock);
		availrmem += clicks;
		availsmem += clicks;
		pages_pp_kernel -= clicks;
		mutex_exit(&freemem_lock);

		mutex_enter(&kma_lock);
		PARANOID("entering kmem_free", KMACCT_FREE, addr, size);
		kmeminfo.km_alloc[KMEM_OSIZE] -= (ulong)ctob(clicks);
		/*
		 *	we released memory, so wake up anyone who's
		 *	waiting on it (including STREAMS bufcall functions)
		 */
		if (Km_OsizeWanted > 0 && Km_OsizeWanted <= size) {
			Km_OsizeWanted = 0;
			cv_broadcast(&Km_OsizeWanted_cv);
		}
		if (strbcwait && !strbcflag) {
			setqsched();
			strbcflag = TRUE;
		}
		PARANOID("leaving kmem_free", KMACCT_FREE, (_VOID *)NULL, 0);
		mutex_exit(&kma_lock);
		TRACE_0(TR_FAC_KMEM, TR_KMEM_FREE_END, "kmem_free_end");
		return;
	}

	if (size <= MAXASMALL) {
		listp = Km_FreeLists + SMINOFFSET;
		tmpsiz = MINASMALL;
		max = MAXASMALL;
	} else {
		listp = Km_FreeLists + BMINOFFSET;
		tmpsiz = MINABIG;
		max = MAXABIG;
	}

	while (tmpsiz < size) {	/* find correct free list	*/
		tmpsiz <<= 1;
		++listp;
	}

	/*
	 * address to be freed must be properly aligned.
	 */
	ASSERT(((ulong)bufp & (ulong)(tmpsiz-1)) == 0);

	mutex_enter(&kma_lock);
	PARANOID("entering kmem_free", KMACCT_FREE, addr, size);
	if (size <= MAXASMALL)
		kmeminfo.km_alloc[KMEM_SMALL] -= (ulong)tmpsiz;
	else
		kmeminfo.km_alloc[KMEM_LARGE] -= (ulong)tmpsiz;

	/*
	 *	Buffer state is set to DELAYED if the class is in "lazy" mode.
	 *	Since they can't be coalesced, buffers from the largest class
	 *	are always DELAYED.
	 */
	if ((listp->fl_slack >= 2) || (tmpsiz == max)) {
		listp->fl_slack -= 2;
		HEADFREE(listp, bufp);
		if (tmpsiz < max)
			bufp->fb_union.fb_state = DELAYED;
		else {
			/*
			 * if all MAXA* buffers have been freed, and if
			 * this isn't the most recently allocated pool in
			 * this class, free the pool
			 */
			LOOKUP(addr, bufp->fb_union.fb_poolp);
			if (bufp->fb_union.fb_poolp == (bufpool *)NULL)
				cmn_err(CE_PANIC, "kmem_free %d: "
				    "lookup failed addr 0x%x size %u\n",
				    __LINE__, addr, size);
			if (--(bufp->fb_union.fb_poolp->bp_inuse) == 0 &&
			    bufp->fb_union.fb_poolp != Km_NewSmall &&
			    bufp->fb_union.fb_poolp != Km_NewBig) {

			    if (Km_IdleI < NIDLEP) {
				if ((bufp->fb_union.fb_poolp->bp_status &
				    BP_IDLE) == 0) {
					Km_Idlep[Km_IdleI++] =
					    bufp->fb_union.fb_poolp;
					bufp->fb_union.fb_poolp->bp_status |=
					    BP_IDLE;
				    }
			    }
#ifdef KMADEBUG
			    else
				cmn_err(CE_WARN, "kmem_free: idle list full\n");
#endif /* KMADEBUG */
			    cv_signal(&Km_Idlep_cv);
			}
		}
	} else {
		/*
		 * not in lazy mode, not maxsize buffer.
		 * Coalesce this buffer with its buddy.
		 * If after that we're in "accelerated" mode and there's
		 * a DELAYED buffer on this freelist, coalesce that one, too.
		 */
		kmem_coalesce(bufp, listp, (ulong)tmpsiz, max);

		if (listp->fl_slack == 0 &&
		    (buf2p = listp->fl_nextp) != (freebuf *)listp &&
		    buf2p->fb_union.fb_state == DELAYED) {
				UNLINKHEAD(listp, buf2p);
				kmem_coalesce(buf2p, listp, (ulong)tmpsiz, max);
		} else
			listp->fl_slack = 0;

	}

	/*
	 *	we released memory, so wake up anyone who's waiting on it
	 *	and arrange for STREAMS to wake up bufcall functions.
	 */
	if (size <= MAXASMALL) {
		if (Km_SmallWanted > 0 && Km_SmallWanted <= size) {
			Km_SmallWanted = 0;
			cv_broadcast(&Km_SmallWanted_cv);
		}
	} else if (Km_BigWanted > 0 && Km_BigWanted <= size) {
		Km_BigWanted = 0;
		cv_broadcast(&Km_BigWanted_cv);
	}
	if (strbcwait && !strbcflag) {
		setqsched();
		strbcflag = TRUE;
	}
	PARANOID("leaving kmem_free", KMACCT_FREE, (_VOID *)NULL, 0);
	mutex_exit(&kma_lock);
	TRACE_0(TR_FAC_KMEM, TR_KMEM_FREE_END, "kmem_free_end");
	return;
}



/*
 * kmem_coalesce	coalesce buddies into larger buffers
 *
 * input:
 *	bufp		ptr to buffer to coalesce
 *	listp		ptr to corresponding free list
 *	tmpsiz		size of list
 *	max		max allocable size in this class
 * return: none
 *
 * Given a free buffer, try to merge it with its buddy, then merge
 * that larger buffer with its buddy, and so on.  End when merge
 * into a class that's in lazy mode, or when can't merge because
 * the buddy's busy, or when merge into MAXA* class.
 *
 * If are in accelerated mode, each time we merge a buddy, we check
 * the new size freelist for another idle buffer and try to coalesce
 * that one, too.
 *
 */
static void
kmem_coalesce(bufp, listp, tmpsiz, max)
register freebuf	*bufp;	/* ptr to buffer to coalesce	  */
register freelist	*listp;	/* ptr to corresponding free list */
ulong			tmpsiz;	/* size of list			  */
ulong			max;	/* max size for class		  */
{
	register ulong		offset;	/* how far addr is into pool	*/
	register ulong		shift;	/* how much to shift list mask	*/
	register ulong		mask;	/* correctly-shifted mask	*/
	register bufpool	*poolp; /* ptr to corresp. pool		  */
	ulong			*wordp;	/* which word of pool bitmap	*/
	ulong			bshift;	/* how far to shift buddy's mask */
	ulong			bmask;	/* correctly-shifted buddy mask	*/
	freebuf			*buf2p;	/* for accelerated coalescing	*/

	TRACE_5(TR_FAC_KMEM, TR_KMEM_COALESCE_START,
		"kmem_coalesce_start:"
		"caller %K bufp %x listp %x tmpsiz %d max %d",
		caller(), bufp, listp, tmpsiz, max);

	ASSERT(MUTEX_HELD(&kma_lock));
	PARANOID("entering kmem_coalesce", KMACCT_FREE, (_VOID *)NULL, 0);
	/*
	 * find the associated pool
	 * compute the mask for this buffer
	 */
	LOOKUP(bufp, poolp);
	if (poolp == (bufpool *)NULL)
		cmn_err(CE_PANIC,
		    "kmem_coalesce %d: lookup failed addr 0x%x size %u\n",
		    __LINE__, bufp, tmpsiz);
	offset = (unchar *)bufp - poolp->bp_alignp;
	shift = (offset >> poolp->bp_expmin) & 0x1f;
	wordp = (ulong *)(poolp->bp_bitmapp + (offset >> poolp->bp_expmax));
	mask = listp->fl_mask >> shift;

freeagain:

	PARANOID("kmem_coalesce @freeagain", KMACCT_FREE, (_VOID *)NULL, 0);

	/*
	 * Compute the mask for the buddy
	 */
	bshift = shift ^ listp->fl_nbits;
	bmask = listp->fl_mask >> bshift;

	if (!(*wordp & bmask)) {
		/*
		 *	The buddy isn't allocated -- coalesce.
		 *	Take buddy off free list, get ptr to coalesced buffer,
		 *	create its mask, free it to next larger list.
		 */
		bufp = (freebuf *)((ulong)bufp ^ tmpsiz);
		UNLINK(bufp);

		mask |= bmask;
		shift &= bshift;
		bufp = (freebuf *)((ulong)bufp & (~tmpsiz));
		tmpsiz <<= 1;
		++listp;

		/*
		 *	If in "lazy" mode or if is maxsize buffer, set
		 *	state to DELAYED and mark it allocated in bitmap.
		 */
		if ((listp->fl_slack >= 2) || (tmpsiz == max)) {
			*wordp |= mask;
			HEADFREE(listp, bufp);
			if (tmpsiz < max) {
				bufp->fb_union.fb_state = DELAYED;
				listp->fl_slack -= 2;
			} else {
				/*
				 * if pool is idle, free it
				 */
				bufp->fb_union.fb_poolp = poolp;
				if (--(poolp->bp_inuse) == 0 &&
				poolp != Km_NewSmall && poolp != Km_NewBig) {
					if (Km_IdleI < NIDLEP) {
						if ((poolp->bp_status &
						    BP_IDLE) == 0) {
							Km_Idlep[Km_IdleI++] =
							    poolp;
							poolp->bp_status |=
							    BP_IDLE;
						}
					}
#ifdef KMADEBUG
					else
						cmn_err(CE_WARN,
					"kmem_coalesce: idle list full\n");
#endif /* KMADEBUG */
					cv_signal(&Km_Idlep_cv);
				}
			}
			/*
			 * if anyone's waiting on memory, wake 'em up
			 */
			if (max == MAXASMALL) {
				if (Km_SmallWanted > 0 &&
				Km_SmallWanted <= tmpsiz) {
					Km_SmallWanted = 0;
					cv_broadcast(&Km_SmallWanted_cv);
				}
			} else if (Km_BigWanted > 0 && Km_BigWanted <= tmpsiz) {
				Km_BigWanted = 0;
				cv_broadcast(&Km_BigWanted_cv);
			}
		} else {
			/*
			 * not in lazy mode, not maxsize buffer
			 * If in "accelerated" mode and there's a delayed
			 * buffer on the free list, coalesce it.
			 * At any rate, continue to coalesce the present
			 * (bufp) buffer.
			 */
			if (listp->fl_slack == 0 &&
			    (buf2p = listp->fl_nextp) != (freebuf *)listp &&
			    buf2p->fb_union.fb_state == DELAYED) {
				UNLINKHEAD(listp, buf2p);
				kmem_coalesce(buf2p, listp, tmpsiz, max);
			} else
				listp->fl_slack = 0;
			goto freeagain;
		}
		PARANOID("leaving kmem_coalesce", KMACCT_FREE,
						(_VOID *)NULL, 0);
		TRACE_0(TR_FAC_KMEM, TR_KMEM_COALESCE_END, "kmem_coalesce_end");
		return;
	}
	/*
	 *	The buddy is allocated -- can't coalesce.
	 *	Mark this one unallocated in bitmap and add to tail
	 *	of freelist (so we won't re-allocate it quickly).
	 *	Save the laboriously computed bitmap pointer
	 *	and mask so we don't have to do all that again.
	 */
	*wordp &= ~mask;
	bufp->fb_union.fb_mapp = wordp;
	bufp->fb_mask = mask;
	TAILFREE(listp, bufp);
	PARANOID("leaving kmem_coalesce", KMACCT_FREE, (_VOID *)NULL, 0);
	TRACE_0(TR_FAC_KMEM, TR_KMEM_COALESCE_END, "kmem_coalesce_end");
	return;
}

/*
 * kmem_freepool		free buffer pool
 *
 * kmem_freepool sleeps, waiting to free buffer pools.
 *
 * to free pool:
 * find corrresponding freelist (MAXASMALL or MAXBIG).
 * walk thru it, checking each freebuf on the list to see whether it's
 * in the about-to-be-freed pool.  if yes, remove it from the list.
 * find the pool's hash structure(s), remove from hash chain.
 * free the pool.
 * if it's a big pool, free the structures and bitmap. (if it's a small
 * one, freeing the pool itself also frees the structs and bitmap.)
 */
void
kmem_freepool()
{
	register bufpool	*poolp;	/* free pool pointer		*/
	register freebuf	*bufp;	/* free buffer pointer		*/
	register freelist	*listp;	/* free list pointer		*/
	register hashpool	*hashp;	/* hash pool pointer		*/
	ulong			max;	/* max size for this pool	*/
	ulong			psize;	/* aligned pool size		*/
	int			i, j;	/* hash indices			*/

	mutex_enter(&kma_lock);
	for (;;) {

	    ++Km_freepool;	/* count "calls" to kmem_freepool() */

	   /*
	    * copy the pools to be freed from Km_Idlep to Km_Idle2p.
	    */
	    for (Km_IdleJ = 0; Km_IdleJ < Km_IdleI; ++Km_IdleJ)
		    Km_Idle2p[Km_IdleJ] = Km_Idlep[Km_IdleJ];
	    Km_IdleI = 0;

	    while (--Km_IdleJ >= 0) {

		poolp = Km_Idle2p[Km_IdleJ];

		ASSERT(poolp != (bufpool *)NULL);

		/*
		 *	find max-size freelist for this class pool
		 */
		switch (poolp->bp_expmin) {

		case MINSIDX:
			listp = Km_FreeLists + SMAXOFFSET;
			max = MAXASMALL;
			break;
		case MINBIDX:
			listp = Km_FreeLists + BMAXOFFSET;
			max = MAXABIG;
			break;
		default:
			cmn_err(CE_PANIC,
				"kmem_freepool: bad pool ptr 0x%x\n",
				poolp);
		}

		if (poolp->bp_inuse > 0) {
			poolp->bp_status &= ~BP_IDLE;
			continue;	/* while */
		}

		/*
		 * walk thru max-size freelist, checking each free
		 * buffer to see whether it's in the to-be-freed pool.
		 * if it is, remove it from the list.
		 */
		for (bufp = listp->fl_nextp; bufp != (freebuf *)listp;
		    bufp = bufp->fb_nextp) {
			if (bufp->fb_union.fb_poolp == poolp) {
				UNLINK(bufp);
			}
		}

		/*	find hash structure for this pool */
		i = HASH(poolp->bp_startp);
		if (max == MAXABIG)
			j = HASH(poolp->bp_startp + BIGBYTES - 1);
		else
			j = HASH(poolp->bp_startp + SMALLBYTES - 1);
		for (hashp = Km_HashLists[i];
		    hashp != (hashpool *)NULL && hashp->hp_poolp != poolp;
		    hashp = hashp->hp_nextp)
			continue;
		if (hashp == (hashpool *)NULL) {
			cmn_err(CE_PANIC,
		"kmem_freepool %d: no hashpool in HashList[%d] for pool 0x%x\n",
			__LINE__, i, poolp);
		}
		DELHASH(hashp, i);
		if (j != i) {
			for (hashp = Km_HashLists[j];
			    hashp != (hashpool *)NULL &&
			    hashp->hp_poolp != poolp;
			    hashp = hashp->hp_nextp)
				continue;
			if (hashp == (hashpool *)NULL) {
				cmn_err(CE_PANIC,
		"kmem_freepool %d: no hashpool in HashList[%d] for pool 0x%x\n",
				__LINE__, j, poolp);
			}
			DELHASH(hashp, j);
		}

		if (max == MAXABIG) {
			kmeminfo.km_mem[KMEM_LARGE] -=
				((ulong)(hashp->hp_endp) -
				(ulong)(hashp->hp_alignp));
			--Km_pools[KMEM_LARGE];
			psize = BIGCLICKS;

			kmem_freepages((caddr_t)poolp->bp_startp,
			    (int)BIGCLICKS);
			mutex_enter(&freemem_lock);
			availrmem += BIGCLICKS;
			availsmem += BIGCLICKS;
			pages_pp_kernel -= BIGCLICKS;
			mutex_exit(&freemem_lock);

			/*
			 * must free bufpool struct, hashpool structs,
			 * and bitmap that were gotten from kmem_alloc()
			 */
			mutex_exit(&kma_lock);
			kmem_free((_VOID *)poolp,
				(sizeof (bufpool) + (2*sizeof (hashpool)) +
						(BIGBYTES/(MINBIG*8))));
			mutex_enter(&kma_lock);
		} else {
			/*
			 * freeing the pool will also free associated
			 * structures and bitmap
			 */
			kmeminfo.km_mem[KMEM_SMALL] -=
				((ulong)(hashp->hp_endp) -
				(ulong)(hashp->hp_alignp) - (2*MAXASMALL));
			--Km_pools[KMEM_SMALL];
			psize = SMALLCLICKS;

			kmem_freepages((caddr_t)poolp->bp_startp,
					(int)SMALLCLICKS);
			mutex_enter(&freemem_lock);
			availrmem += SMALLCLICKS;
			availsmem += SMALLCLICKS;
			pages_pp_kernel -= SMALLCLICKS;
			mutex_exit(&freemem_lock);
		}
		if (Km_OsizeWanted > 0 && Km_OsizeWanted <= psize) {
			/*
			 * won't have any small or big requests sleeping if we
			 * have idle pools, but there could be outsize requests
			 * waiting for memory
			 */
			Km_OsizeWanted = 0;
			cv_broadcast(&Km_OsizeWanted_cv);
		}
	    }	/* end "while (--Km_IdleJ >= 0)" */
fp_sleep:
	    cv_broadcast(&Km_SmAllocOn_cv);    /* insurance against race */
	    cv_broadcast(&Km_BgAllocOn_cv);    /* insurance against race */
	    TRACE_0(TR_FAC_KMEM, TR_KMEM_FREEPOOL_SLEEP,
		"kmem_freepool_sleep");
	    cv_wait(&Km_Idlep_cv, &kma_lock);
	    TRACE_0(TR_FAC_KMEM, TR_KMEM_FREEPOOL_WAKEUP,
		"kmem_freepool_wakeup");
	}
}


/*
 * kmem_avail		return estimate of available memory
 *
 * This routine is provided only to support STREAMS bufcall() functionality.
 * Returns:	memory available in small & big pools, plus availrmem
 *		(since we'll attempt to allocate more pools if necessary).
 */
ulong
kmem_avail()
{
	ulong	mavail;

	mutex_enter(&kma_lock);
	mavail = (ulong)(ctob(availrmem - tune.t_minarmem)
	    + (kmeminfo.km_mem[KMEM_SMALL] - kmeminfo.km_alloc[KMEM_SMALL])
	    + (kmeminfo.km_mem[KMEM_LARGE] - kmeminfo.km_alloc[KMEM_LARGE]));
	mutex_exit(&kma_lock);
	return (mavail);
}
