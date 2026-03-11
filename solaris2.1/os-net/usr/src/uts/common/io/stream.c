/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)stream.c	1.38	92/07/28 SMI"
/*	From:	SVr4.0	"kernel:io/stream.c	1.47"		*/

#include <sys/types.h>
#include <sys/param.h>
#include <sys/thread.h>
#include <sys/sysmacros.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/strstat.h>
#include <sys/conf.h>
#include <sys/var.h>
#include <sys/debug.h>
#include <sys/inline.h>
#include <sys/immu.h>
#include <sys/tuneable.h>
#include <sys/map.h>
#include <sys/cmn_err.h>
#include <sys/kmem.h>
#include <sys/errno.h>
#include <sys/vtrace.h>

/*
 * This file contains all the STREAMS utility routines that may
 * be used by modules and drivers.
 */

extern kmutex_t		strresources;
extern kmutex_t		strmsglock;
extern struct strinfo	Strinfo[];	/* dynamic resource info */
extern long		Strcount;


extern queue_t *qhead;
extern kcondvar_t services_to_run;
extern queue_t *qtail;
extern char qrunflag;
extern char strbcwait;
extern struct bclist strbcalls;
extern kmutex_t bcall_lock;
extern kcondvar_t free_external_buf;
extern kmutex_t callback_frees;
extern struct free_rtn	*frees;
#ifdef TRACE
extern int enqueued;
#endif /* TRACE */

/*
 * This STREAMS msg allocator inspired by code from Mentat Inc.
 *
 * Cache several sizes of mh (mblk/dblk/buffer triplets).
 * For allocb, if the proper stack is not empty just pop one off,
 * else kmem_alloc one.  For freeb(), if the stack is not full
 * just push it, otherwise kmem_free it.
 * Allow the stack sizes to grow at will up to a fixed max.
 * Every few minutes a timeout routine steals some of the buffers
 * and kmem_free's them back to the system.
 */

#define	A_END(a)	&a[sizeof (a)/sizeof (a[0])]
#define	BIG_ENDIAN	1
#define	DEF_ALLOCB_SIZE	2048
#define	offset(t, field)	((char *)&((t *)0)->field - (char *)((t *)0))

/*
 * Important that sizeof (MH) be a multiple of sizeof(double)
 * so that the buffer which follows is doubleword aligned.
 */
typedef struct mh_s {
	mblk_t	mh_mblk;
	dblk_t	mh_dblk;
} MH, *MHP;

int	mhsize = sizeof (MH);

#define	MH_SMALL_SIZE	(128 - sizeof (MH))	/* # bytes of buffer portion */
#define	MH_MAXSMALL_COUNT	2048		/* max small stack size */

#define	MH_MED2_SIZE	(256 - sizeof (MH))	/* # bytes of buffer portion */
#define	MH_MAXMED2_COUNT	512		/* max med stack size */

#define	MH_MED3_SIZE	(512 - sizeof (MH))	/* # bytes of buffer portion */
#define	MH_MAXMED3_COUNT	256		/* max med stack size */

#define	MH_MED_SIZE	(2048 - sizeof (MH))	/* # bytes of buffer portion */
#define	MH_MAXMED_COUNT	256			/* max med stack size */

#define	MH_LARGE_SIZE	(9 * 1024)		/* # bytes of buffer portion */
#define	MH_MAXLARGE_COUNT	12		/* max large stack size */

/*
 * The first entry of each stack is always NULL.
 */
static	MHP	mh_small_slots[MH_MAXSMALL_COUNT + 1];
static	MHP	*cur_small_slot = &mh_small_slots[1];
static	MHP	mh_med2_slots[MH_MAXMED2_COUNT + 1];
static	MHP	*cur_med2_slot = &mh_med2_slots[1];
static	MHP	mh_med3_slots[MH_MAXMED3_COUNT + 1];
static	MHP	*cur_med3_slot = &mh_med3_slots[1];
static	MHP	mh_med_slots[MH_MAXMED_COUNT + 1];
static	MHP	*cur_med_slot = &mh_med_slots[1];
static	MHP	mh_large_slots[MH_MAXLARGE_COUNT + 1];
static	MHP	*cur_large_slot = &mh_large_slots[1];


/*
 * Exchange and increment statistics.
 */
#define	xchg_add(mh0, mh1, mhp, size) { \
		MHP _mh; \
		mutex_enter(&strmsglock); \
		_mh = mh1; \
		mh0 = mhp[0]; \
		mhp[0] = _mh; \
		if (mh0) { \
			BUMPUP(strst.msgblock); \
			Strcount += size; \
		} \
		mutex_exit(&strmsglock); \
	}

/*
 * Exchange and decrement statistics.
 */
#define	xchg_sub(mh0, mh1, mhp, size) { \
		MHP _mh; \
		mutex_enter(&strmsglock); \
		_mh = mh1; \
		mh0 = mhp[0]; \
		mhp[0] = _mh; \
		if (!mh0) { \
			strst.msgblock.use--; \
			Strcount -= size; \
		} \
		mutex_exit(&strmsglock); \
	}

/*
 * Pass off the free routine to an async free callback thread
 * to avoid single-party deadlock on callback.
 */
static
freecallback(bp)
mblk_t	*bp;
{
	struct	free_rtn	*freep;
	dblk_t	*dbp;

	dbp = bp->b_datap;
	freep = dbp->db_frtnp;
	dbp->db_frtnp = NULL;

	mutex_enter(&callback_frees);
	freep->free_next = frees;
	frees = freep;
	cv_broadcast(&free_external_buf);
	mutex_exit(&callback_frees);
}

void
freeb(bp)
mblk_t	*bp;
{
	register	MHP	mh;
	register	MHP	*mhp;
	register	MHP **cur_slot;
	register	MHP	*end;
	int	size;

	ASSERT(bp);
	ASSERT(bp->b_datap->db_ref > 0);

	mh = (MHP)&((mblk_t *)((MHP)bp)->mh_mblk.b_datap)[-1];
	if (mh == (MHP)bp) {
		if (mh->mh_dblk.db_ref != 1 &&
		    mh->mh_dblk.db_ref != mh->mh_dblk.db_refmin) {
			mutex_enter(&strmsglock);
			if (--mh->mh_dblk.db_ref >= mh->mh_dblk.db_refmin) {
				mutex_exit(&strmsglock);
				return;
			}
			mutex_exit(&strmsglock);
		}
		goto reclaim;
	}
	bp->b_datap = &((MHP)bp)->mh_dblk;
	if (mh->mh_dblk.db_ref != 1 &&
	    mh->mh_dblk.db_ref != mh->mh_dblk.db_refmin) {
		mutex_enter(&strmsglock);
		if (--mh->mh_dblk.db_ref >= mh->mh_dblk.db_refmin) {
			mutex_exit(&strmsglock);
			goto next_one;
		}
		mutex_exit(&strmsglock);
	}

	if (mh->mh_mblk.b_datap != &mh->mh_dblk) {
		/*
		 * We have the case of dup combined with a pullupmsg
		 * thus we cannot free the original mblk/dblk pair since
		 * that mblk has been pulled up (hance referes to another dblk)
		 * and the mblk has not yet been freed. (If it had been freed
		 * then b_datap would point to the attached dblk.)
		 */
		goto next_one;
	}

	size = mh->mh_dblk.db_size;
	if (mh->mh_dblk.db_frtnp) {
		freecallback(&mh->mh_mblk);
		mh->mh_dblk.db_base = (unsigned char *)&mh[1];
		mh->mh_dblk.db_lim = ((unsigned char *)&mh[1]) + size;
	}

	switch (size) {
	case MH_SMALL_SIZE:
		mhp = cur_small_slot;
		cur_slot = &cur_small_slot;
		end = A_END(mh_small_slots);
		break;

	case MH_MED2_SIZE:
		mhp = cur_med2_slot;
		cur_slot = &cur_med2_slot;
		end = A_END(mh_med2_slots);
		break;

	case MH_MED3_SIZE:
		mhp = cur_med3_slot;
		cur_slot = &cur_med3_slot;
		end = A_END(mh_med3_slots);
		break;

	case MH_MED_SIZE:
		mhp = cur_med_slot;
		cur_slot = &cur_med_slot;
		end = A_END(mh_med_slots);
		break;

	case MH_LARGE_SIZE:
		mhp = cur_large_slot;
		cur_slot = &cur_large_slot;
		end = A_END(mh_large_slots);
		break;

	default:
		goto miss;
	}

	if (mhp < end) {
		xchg_sub(mh, mh, mhp, size);
		*cur_slot = mhp + 1;
		if (!mh)
			goto next_one;
	}

miss:
	mutex_enter(&strmsglock);
	strst.msgblock.use--;
	Strcount -= size;
	mutex_exit(&strmsglock);

	kmem_free((char *)mh, sizeof (MH) + size);

next_one:
	mh = (MHP)bp;
	if (mh->mh_dblk.db_ref != 0 &&
	    mh->mh_dblk.db_ref != mh->mh_dblk.db_refmin - 1) {
		/*
		 * Case when dup and pullupmsg has been used and we are
		 * freeing the pulled up message. We have to keep this
		 * mblk/dblk since the dblk is referenced by some other mblk.
		 */
		return;
	}

reclaim:
	size = mh->mh_dblk.db_size;
	if (mh->mh_dblk.db_frtnp) {
		freecallback(&mh->mh_mblk);
		mh->mh_dblk.db_base = (unsigned char *)&mh[1];
		mh->mh_dblk.db_lim = ((unsigned char *)&mh[1]) + size;
	}

	switch (size) {
	case MH_SMALL_SIZE:
		mhp = cur_small_slot;
		cur_slot = &cur_small_slot;
		end = A_END(mh_small_slots);
		break;

	case MH_MED2_SIZE:
		mhp = cur_med2_slot;
		cur_slot = &cur_med2_slot;
		end = A_END(mh_med2_slots);
		break;

	case MH_MED3_SIZE:
		mhp = cur_med3_slot;
		cur_slot = &cur_med3_slot;
		end = A_END(mh_med3_slots);
		break;

	case MH_MED_SIZE:
		mhp = cur_med_slot;
		cur_slot = &cur_med_slot;
		end = A_END(mh_med_slots);
		break;

	case MH_LARGE_SIZE:
		mhp = cur_large_slot;
		cur_slot = &cur_large_slot;
		end = A_END(mh_large_slots);
		break;

	default:
		goto miss2;
	}

	if (mhp < end) {
		xchg_sub(mh, mh, mhp, size);
		*cur_slot = mhp + 1;
		if (!mh)
			return;
	}

miss2:
	mutex_enter(&strmsglock);
	strst.msgblock.use--;
	Strcount -= size;
	mutex_exit(&strmsglock);

	kmem_free((char *) mh, sizeof (MH) + size);
}

mblk_t *
allocb(int size, ...)
{
	register	MHP	mh;
	register	MHP	*mhp;
	register	MHP **cur_slot;
	register	MHP	*slots;

	if (size <= MH_SMALL_SIZE) {
		mhp = &cur_small_slot[-1];
		cur_slot = &cur_small_slot;
		slots = mh_small_slots;
		size = MH_SMALL_SIZE;
	} else if (size <= MH_MED2_SIZE) {
		mhp = &cur_med2_slot[-1];
		cur_slot = &cur_med2_slot;
		slots = mh_med2_slots;
		size = MH_MED2_SIZE;
	} else if (size <= MH_MED3_SIZE) {
		mhp = &cur_med3_slot[-1];
		cur_slot = &cur_med3_slot;
		slots = mh_med3_slots;
		size = MH_MED3_SIZE;
	} else if (size <= MH_MED_SIZE) {
		mhp = &cur_med_slot[-1];
		cur_slot = &cur_med_slot;
		slots = mh_med_slots;
		size = MH_MED_SIZE;
	} else if (size <= MH_LARGE_SIZE) {
		mhp = &cur_large_slot[-1];
		cur_slot = &cur_large_slot;
		slots = mh_large_slots;
		size = MH_LARGE_SIZE;
	} else
		goto miss;

	mh = NULL;
	xchg_add(mh, mh, mhp, size);
	if (mh) {
		*cur_slot = mhp;
		goto got_it;
	}
	if (mhp != slots)
		*cur_slot = mhp;

miss:
	mutex_enter(&strmsglock);
	strst.msgblock.use++;
	Strcount += size;
	mutex_exit(&strmsglock);

	mh = (MHP) kmem_alloc(sizeof (MH) + size, KM_NOSLEEP);
	if (mh == NULL) {
		mutex_enter(&strmsglock);
		strst.msgblock.fail++;
		strst.msgblock.use--;
		Strcount -= size;
		mutex_exit(&strmsglock);
		return (NULL);
	}

	mh->mh_dblk.db_size = size;
	mh->mh_dblk.db_base = (unsigned char *)&mh[1];
	mh->mh_dblk.db_lim = ((unsigned char *)&mh[1]) + size;
	mh->mh_mblk.b_datap = &mh->mh_dblk;
	mh->mh_dblk.db_frtnp = NULL;

got_it:
	mh->mh_mblk.b_next = NULL;
	mh->mh_mblk.b_prev = NULL;
	mh->mh_mblk.b_cont = NULL;
	mh->mh_mblk.b_rptr = (unsigned char *)&mh[1];
	mh->mh_mblk.b_wptr = (unsigned char *)&mh[1];
	mh->mh_mblk.b_flag = 0;
	mh->mh_mblk.b_band = 0;
	if ((offset(MH, mh_dblk.db_ref) + 1) == offset(MH, mh_dblk.db_type) &&
	    (offset(MH, mh_dblk.db_ref) & 0x1) == 0) {
#ifdef	BIG_ENDIAN
		*(unsigned short *)&mh->mh_dblk.db_ref = (1 << 8) | M_DATA;
#else
		*(unsigned short *)&mh->mh_dblk.db_ref = (M_DATA << 8) | 1;
#endif
	} else {
		mh->mh_dblk.db_ref = 1;
		mh->mh_dblk.db_type = M_DATA;
	}
	mh->mh_dblk.db_refmin = 1;
	return (&mh->mh_mblk);
}

void
mhstealsome(size, n)
int	size;
int	n;
{
	mblk_t	*bp;

	while (n-- > 0)
		if (bp = allocb(size, BPRI_LO)) {
			kmem_free((caddr_t)bp, sizeof (MH) + size);

			mutex_enter(&strmsglock);
			strst.msgblock.use--;
			Strcount -= size;
			mutex_exit(&strmsglock);
		}
}

/*
 * Called from timeout, give some cached buffers back to the system.
 */
void
mhsteal()
{
	int	n;

	mhstealsome(MH_SMALL_SIZE, (cur_small_slot - mh_small_slots) >> 3);
	mhstealsome(MH_MED2_SIZE, (cur_med2_slot - mh_med2_slots) >> 3);
	mhstealsome(MH_MED3_SIZE, (cur_med3_slot - mh_med3_slots) >> 3);
	mhstealsome(MH_MED_SIZE, (cur_med_slot - mh_med_slots) >> 3);
	mhstealsome(MH_LARGE_SIZE, (cur_large_slot - mh_large_slots) >> 3);

	timeout(mhsteal, 0, 60 * HZ);
}

mblk_t*
dupb(bp)
register	mblk_t	* bp;
{
	register	mblk_t	*new_bp;
	register	dblk_t	*dbp;

	dbp = bp->b_datap;

	ASSERT(dbp->db_ref > 0);
	ASSERT(dbp->db_ref < 255);

	if ((new_bp = allocb(0, BPRI_MED)) == NULL)
		return (NULL);

	mutex_enter(&strmsglock);
	dbp->db_ref++;
	mutex_exit(&strmsglock);

	new_bp->b_datap->db_ref = 0;
	new_bp->b_rptr = bp->b_rptr;
	new_bp->b_wptr = bp->b_wptr;
	new_bp->b_datap = dbp;
	new_bp->b_flag = bp->b_flag;
	new_bp->b_band = bp->b_band;

	return (new_bp);
}

mblk_t*
esballoc(base, size, pri, fr_rtn)
unsigned char	* base;
int	size;
int	pri;
frtn_t	*fr_rtn;
{
	register	MHP	mh;

	if (!base || !fr_rtn)
		return (NULL);

	mh = (MHP)allocb(0, pri);
	if (!mh)
		return (NULL);

	mh->mh_mblk.b_rptr = base;
	mh->mh_mblk.b_wptr = base;
	mh->mh_dblk.db_base = base;
	mh->mh_dblk.db_lim = base + size;
	fr_rtn->free_unsafe = UNSAFE_DRIVER_LOCK_HELD();
	mh->mh_dblk.db_frtnp = fr_rtn;
	return (&mh->mh_mblk);
}

mblk_t*
esballoca(base, size, pri, fr_rtn)
unsigned char	* base;
int	size;
int	pri;
frtn_t	*fr_rtn;
{
	register	MHP	mh;

	if (!base || !fr_rtn)
		return (NULL);

	mh = (MHP)allocb(0, pri);
	if (!mh)
		return (NULL);

	mh->mh_mblk.b_rptr = base;
	mh->mh_mblk.b_wptr = base;
	mh->mh_dblk.db_base = base;
	mh->mh_dblk.db_lim = base + size;
	fr_rtn->free_unsafe = UNSAFE_DRIVER_LOCK_HELD();
	mh->mh_dblk.db_frtnp = fr_rtn;
	mh->mh_dblk.db_ref = 2;
	mh->mh_dblk.db_refmin = 2;
	return (&mh->mh_mblk);
}

/*
 * Call function 'func' with 'arg' when a class zero block can
 * be allocated with priority 'pri'.
 */
/* ARGSUSED */
int
esbbcall(pri, func, arg)
int	pri;
void	(*func)();
long	arg;
{
	return (bufcall(1, pri, func, arg));
}

/*
 * test if block of given size can be allocated with a request of
 * the given priority.
 * 'pri' is no longer used, but is retained for compatibility.
 */
/* ARGSUSED */
int
testb(size, pri)
	register size;
	uint pri;
{
	extern ulong	kmem_avail();
	return (size <= (int)kmem_avail());
}

/*
 * Call function 'func' with argument 'arg' when there is a reasonably
 * good chance that a block of size 'size' can be allocated.
 * 'pri' is no longer used, but is retained for compatibility.
 */
/* ARGSUSED */
int
bufcall(size, pri, func, arg)
	uint size;
	int pri;
	void (*func)();
	long arg;
{
	struct strevent *sep;

	ASSERT(size >= 0);

	if (!(sep = sealloc(SE_NOSLP))) {
		cmn_err(CE_WARN, "bufcall: could not allocate stream event\n");
		return (0);
	}

	sep->se_next = NULL;
	sep->se_func = func;
	sep->se_arg = arg;
	sep->se_size = size;
	sep->se_unsafe = UNSAFE_DRIVER_LOCK_HELD();

	mutex_enter(&bcall_lock);
	/*
	 * add newly allocated stream event to existing
	 * linked list of events.
	 */
	if (strbcalls.bc_head == NULL) {
		strbcalls.bc_head = strbcalls.bc_tail = sep;
	} else {
		strbcalls.bc_tail->se_next = sep;
		strbcalls.bc_tail = sep;
	}

	strbcwait = 1;	/* so kmem_free() will know to call setqsched() */
	mutex_exit(&bcall_lock);
	return ((int)sep);
}

/*
 * Cancel a bufcall request.
 */

void
unbufcall(id)
	register int id;
{
	register struct strevent *sep;
	register struct strevent *psep;

	mutex_enter(&bcall_lock);
	psep = NULL;
	for (sep = strbcalls.bc_head; sep; sep = sep->se_next) {
		if (id == (int)sep)
			break;
		psep = sep;
	}
	if (sep) {
		if (psep)
			psep->se_next = sep->se_next;
		else
			strbcalls.bc_head = sep->se_next;
		if (sep == strbcalls.bc_tail)
			strbcalls.bc_tail = psep;
		sefree(sep);
	}
	mutex_exit(&bcall_lock);
}


/*
 * Free all message blocks in a message using freeb().
 * The message may be NULL.
 */
void
freemsg(bp)
	register mblk_t *bp;
{
	register mblk_t *tp;

	while (bp) {
		tp = bp->b_cont;
		freeb(bp);
		bp = tp;
	}
}

/*
 * Duplicate a message block by block (uses dupb), returning
 * a pointer to the duplicate message.
 * Returns a non-NULL value only if the entire message
 * was dup'd.
 */
mblk_t *
dupmsg(bp)
	register mblk_t *bp;
{
	register mblk_t *head, *nbp;

	if (!bp || !(nbp = head = dupb(bp)))
		return (NULL);

	while (bp->b_cont) {
		if (!(nbp->b_cont = dupb(bp->b_cont))) {
			freemsg(head);
			return (NULL);
		}
		nbp = nbp->b_cont;
		bp = bp->b_cont;
	}
	return (head);
}

/*
 * Copy data from message block to newly allocated message block and
 * data block.  The copy is rounded out to full word boundaries so that
 * the (usually) more efficient word copy can be done.
 * Returns new message block pointer, or NULL if error.
 * The allignment of rptr (w.r.t. word allignment) will be the same in the copy
 * as in the original even when db_base is not word alligned. (bug 1052877)
 */
mblk_t *
copyb(bp)
	register mblk_t *bp;
{
	register mblk_t *nbp;
	register dblk_t *dp, *ndp;
	caddr_t base;
	int	unalligned;

	ASSERT(bp);
	ASSERT(bp->b_wptr >= bp->b_rptr);

	dp = bp->b_datap;
	unalligned = (int)dp->db_base & (sizeof (int) - 1);
	if (!(nbp = allocb(dp->db_lim - dp->db_base + unalligned, BPRI_MED)))
		return (NULL);
	nbp->b_flag = bp->b_flag;
	nbp->b_band = bp->b_band;
	ndp = nbp->b_datap;
	ndp->db_type = dp->db_type;
	nbp->b_rptr = ndp->db_base + (bp->b_rptr - dp->db_base) + unalligned;
	nbp->b_wptr = nbp->b_rptr + (bp->b_wptr - bp->b_rptr);
	base = straln(nbp->b_rptr);
	strbcpy(straln(bp->b_rptr), base, straln(nbp->b_wptr + (sizeof (int)-1))
	    - base);
	return (nbp);
}


/*
 * Copy data from message to newly allocated message using new
 * data blocks.  Returns a pointer to the new message, or NULL if error.
 */
mblk_t *
copymsg(bp)
	register mblk_t *bp;
{
	register mblk_t *head, *nbp;

	if (!bp || !(nbp = head = copyb(bp)))
		return (NULL);

	while (bp->b_cont) {
		if (!(nbp->b_cont = copyb(bp->b_cont))) {
			freemsg(head);
			return (NULL);
		}
		nbp = nbp->b_cont;
		bp = bp->b_cont;
	}
	return (head);
}

/*
 * link a message block to tail of message
 */
void
linkb(mp, bp)
	register mblk_t *mp;
	register mblk_t *bp;
{
	ASSERT(mp && bp);

	for (; mp->b_cont; mp = mp->b_cont)
		;
	mp->b_cont = bp;
}

/*
 * unlink a message block from head of message
 * return pointer to new message.
 * NULL if message becomes empty.
 */
mblk_t *
unlinkb(bp)
	register mblk_t *bp;
{
	register mblk_t *bp1;

	ASSERT(bp);

	bp1 = bp->b_cont;
	bp->b_cont = NULL;
	return (bp1);
}

/*
 * remove a message block "bp" from message "mp"
 *
 * Return pointer to new message or NULL if no message remains.
 * Return -1 if bp is not found in message.
 */
mblk_t *
rmvb(mp, bp)
	register mblk_t *mp;
	register mblk_t *bp;
{
	register mblk_t *tmp;
	register mblk_t *lastp = NULL;

	ASSERT(mp && bp);
	for (tmp = mp; tmp; tmp = tmp->b_cont) {
		if (tmp == bp) {
			if (lastp)
				lastp->b_cont = tmp->b_cont;
			else
				mp = tmp->b_cont;
			tmp->b_cont = NULL;
			return (mp);
		}
		lastp = tmp;
	}
	return ((mblk_t *)-1);
}

/*
 * Concatenate and align first len bytes of common
 * message type.  Len == -1, means concat everything.
 * Returns 1 on success, 0 on failure
 * After the pullup, mp points to the pulled up data.
 * This is convenient but messy to implement.
 */
int
pullupmsg(mp, len)
	mblk_t *mp;
	register int len;
{
	register mblk_t *bp;
	register mblk_t *new_bp;
	register n;

	ASSERT(mp != NULL);

	/*
	 * Quick checks for success or failure:
	 */
	if (len == -1) {
		if (mp->b_cont == NULL && str_aligned(mp->b_rptr))
			return (1);
		len = xmsgsize(mp);
	} else {
		ASSERT(mp->b_wptr >= mp->b_rptr);
		if (mp->b_wptr - mp->b_rptr >= len && str_aligned(mp->b_rptr))
			return (1);
		if (xmsgsize(mp) < len)
			return (0);
	}

	/*
	 * Allocate the new mblk.  We might be able to use the existing
	 * mblk, but we don't want to modify it in case its shared.
	 * The new dblk takes on the type of the old dblk
	 */
	if (len < (mp->b_wptr - mp->b_rptr))
		len = mp->b_wptr - mp->b_rptr;
	if ((new_bp = allocb(len, BPRI_MED)) == NULL)
		return (0);
	new_bp->b_datap->db_type = mp->b_datap->db_type;

	/*
	 * Scan mblks and copy over data into the new mblk.
	 * Two ways to fall out: exact count match: while (len)
	 * Bp points to the next mblk containing data or is null.
	 * Inexact match: if (bp->b_rptr != ...)  In this case,
	 * bp points to an mblk that still has data in it.
	 */
	bp = mp;
	while (len && bp) {
		mblk_t *b_cont;

		ASSERT(bp->b_datap->db_ref > 0);
		ASSERT(bp->b_wptr >= bp->b_rptr);
		n = MIN(bp->b_wptr - bp->b_rptr, len);
		bcopy((caddr_t)bp->b_rptr, (caddr_t)new_bp->b_wptr, (u_int)n);
		new_bp->b_wptr += n;
		bp->b_rptr += n;
		len -= n;
		if (bp->b_rptr != bp->b_wptr)
			break;
		b_cont = bp->b_cont;
		if (bp != mp)	/* don't free the head mblk */
			freeb(bp);
		bp = b_cont;
	}

	new_bp->b_flag = mp->b_flag;
	new_bp->b_band = mp->b_band;

	/*
	 * At this point:  new_bp points to a dblk that
	 * contains the pulled up data.  The head mblk, mp, is
	 * preserved but does not have any data in it.  The
	 * intermediate mblks are freed, and bp points to the
	 * last mblk that was pulled-up or is null.
	 *
	 * Now the tricky bit.  After this, mp points to the new dblk
	 * and tmp points to the old dblk.  New_bp points nowhere
	 */

	mutex_enter(&strmsglock);
	mp->b_datap->db_ref--;
	mutex_exit(&strmsglock);

	*mp = *new_bp;
	mp->b_cont = bp;

	return (1);
}

/*
 * Concatenate and align first len byte of common
 * message type.  Len == -1 means concat everything.
 * The original message is unaltered.
 * Returns a pointer to a new message on success,
 * otherwise returns NULL.
 */
mblk_t*
msgpullup(mp, len)
mblk_t	*mp;
int	len;
{
	mblk_t	*new_bp;
	int	n;

	ASSERT(mp != NULL);

	if (len == -1)
		len = xmsgsize(mp);
	else if (xmsgsize(mp) < len)
		return (NULL);

	if ((new_bp = allocb(len, BPRI_LO)) == NULL)
		return (NULL);

	new_bp->b_datap->db_type = mp->b_datap->db_type;
	new_bp->b_flag = mp->b_flag;
	new_bp->b_band = mp->b_band;

	for (; len > 0; mp = mp->b_cont) {
		n = MIN(mp->b_wptr - mp->b_rptr, len);
		bcopy((caddr_t) mp->b_rptr, (caddr_t) new_bp->b_wptr, n);
		new_bp->b_wptr += n;
		len -= n;
	}

	return (new_bp);
}

/*
 * Trim bytes from message
 *  len > 0, trim from head
 *  len < 0, trim from tail
 * Returns 1 on success, 0 on failure.
 */
int
adjmsg(mp, len)
	mblk_t *mp;
	register int len;
{
	register mblk_t *bp;
	register n;
	int fromhead;

	ASSERT(mp != NULL);

	fromhead = 1;
	if (len < 0) {
		fromhead = 0;
		len = -len;
	}
	if (xmsgsize(mp) < len)
		return (0);

	if (fromhead) {
		bp = mp;
		while (len) {
			ASSERT(bp->b_wptr >= bp->b_rptr);
			n = min(bp->b_wptr - bp->b_rptr, len);
			bp->b_rptr += n;
			len -= n;
			bp = bp->b_cont;
		}
	} else {
		register mblk_t *save_bp;
		register unsigned char type;

		type = mp->b_datap->db_type;
		while (len) {
			bp = mp;
			save_bp = NULL;
			while (bp && bp->b_datap->db_type == type) {
				ASSERT(bp->b_wptr >= bp->b_rptr);
				if (bp->b_wptr - bp->b_rptr > 0)
					save_bp = bp;
				bp = bp->b_cont;
			}
			if (!save_bp)
				break;
			n = min(save_bp->b_wptr - save_bp->b_rptr, len);
			save_bp->b_wptr -= n;
			len -= n;
		}
	}
	return (1);
}

/*
 * get number of data bytes in message
 */
int
msgdsize(bp)
	register mblk_t *bp;
{
	register int count = 0;

	for (; bp; bp = bp->b_cont)
		if (bp->b_datap->db_type == M_DATA) {
			ASSERT(bp->b_wptr >= bp->b_rptr);
			count += bp->b_wptr - bp->b_rptr;
		}
	return (count);
}

/*
 * Get a message off head of queue
 *
 * If queue has no buffers then mark queue
 * with QWANTR. (queue wants to be read by
 * someone when data becomes available)
 *
 * If there is something to take off then do so.
 * If queue falls below hi water mark turn off QFULL
 * flag.  Decrement weighted count of queue.
 * Also turn off QWANTR because queue is being read.
 *
 * The queue count is maintained on a per-band basis.
 * Priority band 0 (normal messages) uses q_count,
 * q_lowat, etc.  Non-zero priority bands use the
 * fields in their respective qband structures
 * (qb_count, qb_lowat, etc.)  All messages appear
 * on the same list, linked via their b_next pointers.
 * q_first is the head of the list.  q_count does
 * not reflect the size of all the messages on the
 * queue.  It only reflects those messages in the
 * normal band of flow.  The one exception to this
 * deals with high priority messages.  They are in
 * their own conceptual "band", but are accounted
 * against q_count.
 *
 * If queue count is below the lo water mark and QWANTW
 * is set, enable the closest backq which has a service
 * procedure and turn off the QWANTW flag.
 *
 * getq could be built on top of rmvq, but isn't because
 * of performance considerations.
 */
mblk_t *
getq(q)
	register queue_t *q;
{
	register mblk_t *bp;
	register mblk_t *tmp;
	register qband_t *qbp;
	int backenab = 0;
	int wantw = 0;

	ASSERT(q);
#ifdef notdef
	/* Too stringent - see bug #1082058 */
	ASSERT(qclaimed(q) || MUTEX_HELD(&unsafe_driver));
#endif notdef
	mutex_enter(QLOCK(q));
	if (!(bp = q->q_first)) {
		q->q_flag |= QWANTR;
		if (q->q_count < q->q_lowat || q->q_lowat == 0) {
			backenab = 1;		/* we might backenable */
		}
		wantw = q->q_flag & QWANTW;
	} else {
		if (bp->b_flag & MSGNOGET) {	/* hack hack hack */
			while (bp && (bp->b_flag & MSGNOGET))
				bp = bp->b_next;
			if (bp)
				rmvq(q, bp);
			mutex_exit(QLOCK(q));
			return (bp);
		}
		if (!(q->q_first = bp->b_next))
			q->q_last = NULL;
		else
			q->q_first->b_prev = NULL;

		if (bp->b_band == 0) {
			wantw = q->q_flag & QWANTW;
			if (q->q_count >= q->q_lowat)
				backenab = 1;	/* we might backenable */
			for (tmp = bp; tmp; tmp = tmp->b_cont)
				q->q_count -= (tmp->b_wptr - tmp->b_rptr);
			if (q->q_count < q->q_hiwat)
				q->q_flag &= ~QFULL;
			if (backenab &&
			    (q->q_lowat && q->q_count >= q->q_lowat))
				backenab = 0;
		} else {
			register int i;

			ASSERT(bp->b_band <= q->q_nband);
			ASSERT(q->q_bandp != NULL);
			ASSERT(MUTEX_HELD(QLOCK(q)));
			qbp = q->q_bandp;
			i = bp->b_band;
			while (--i > 0)
				qbp = qbp->qb_next;
			if (qbp->qb_first == qbp->qb_last) {
				qbp->qb_first = NULL;
				qbp->qb_last = NULL;
			} else {
				qbp->qb_first = bp->b_next;
			}
			wantw = qbp->qb_flag & QB_WANTW;
			if (qbp->qb_count >= qbp->qb_lowat)
				backenab = 1;	/* we might backenable */
			for (tmp = bp; tmp; tmp = tmp->b_cont)
				qbp->qb_count -= (tmp->b_wptr - tmp->b_rptr);
			if (qbp->qb_count < qbp->qb_hiwat)
				qbp->qb_flag &= ~QB_FULL;
			if (backenab &&
			    (qbp->qb_lowat && qbp->qb_count >= qbp->qb_lowat))
				backenab = 0;
		}
		q->q_flag &= ~QWANTR;
		bp->b_next = NULL;
		bp->b_prev = NULL;
	}
	if (backenab && wantw) {
		if (bp && bp->b_band != 0)
			qbp->qb_flag &= ~QB_WANTW;
		else {
			q->q_flag &= ~QWANTW;
		}
		mutex_exit(QLOCK(q));
		backenable(q, (int)(bp ? bp->b_band : 0));
	} else
		mutex_exit(QLOCK(q));
	return (bp);
}


/*
 * Remove a message from a queue.  The queue count and other
 * flow control parameters are adjusted and the back queue
 * enabled if necessary.
 */
void
rmvq(q, mp)
	register queue_t *q;
	register mblk_t *mp;
{
	register mblk_t *tmp;
	register int i;
	register qband_t *qbp = NULL;
	int backenab = 0;
	int wantw = 0;

	ASSERT(q);
	ASSERT(mp);
	ASSERT(MUTEX_HELD(QLOCK(q)));
	ASSERT(mp->b_band <= q->q_nband);
	if (mp->b_band != 0) {		/* Adjust band pointers */
		ASSERT(q->q_bandp != NULL);
		qbp = q->q_bandp;
		i = mp->b_band;
		while (--i > 0)
			qbp = qbp->qb_next;
		if (mp == qbp->qb_first) {
			if (mp->b_next && mp->b_band == mp->b_next->b_band)
				qbp->qb_first = mp->b_next;
			else
				qbp->qb_first = NULL;
		}
		if (mp == qbp->qb_last) {
			if (mp->b_prev && mp->b_band == mp->b_prev->b_band)
				qbp->qb_last = mp->b_prev;
			else
				qbp->qb_last = NULL;
		}
	}

	/*
	 * Remove the message from the list.
	 */
	if (mp->b_prev)
		mp->b_prev->b_next = mp->b_next;
	else
		q->q_first = mp->b_next;
	if (mp->b_next)
		mp->b_next->b_prev = mp->b_prev;
	else
		q->q_last = mp->b_prev;
	mp->b_next = NULL;
	mp->b_prev = NULL;

	if (mp->b_band == 0) {		/* Perform q_count accounting */
		wantw = q->q_flag & QWANTW;
		if (q->q_count >= q->q_lowat)
			backenab = 1;
		for (tmp = mp; tmp; tmp = tmp->b_cont)
			q->q_count -= (tmp->b_wptr - tmp->b_rptr);
		if (q->q_count < q->q_hiwat)
			q->q_flag &= ~QFULL;
		if (backenab && (q->q_lowat && q->q_count >= q->q_lowat))
			backenab = 0;
	} else {			/* Perform qb_count accounting */
		wantw = qbp->qb_flag & QB_WANTW;
		if (qbp->qb_count >= qbp->qb_lowat)
			backenab = 1;
		for (tmp = mp; tmp; tmp = tmp->b_cont)
			qbp->qb_count -= (tmp->b_wptr - tmp->b_rptr);
		if (qbp->qb_count < qbp->qb_hiwat)
			qbp->qb_flag &= ~QB_FULL;
		if (backenab &&
		    (qbp->qb_lowat && qbp->qb_count >= qbp->qb_lowat))
			backenab = 0;
	}

	if (backenab && wantw) {
		queue_t	*nq;
		queue_t	*mate = NULL;

		if (mp->b_band != 0)
			qbp->qb_flag &= ~QB_WANTW;
		else {
			q->q_flag &= ~QWANTW;
		}
		mutex_exit(QLOCK(q));
		backenable(q, (int)mp->b_band);
		mutex_enter(QLOCK(q));
	}
	ASSERT(MUTEX_HELD(QLOCK(q)));
}

/*
 * Empty a queue.
 * If flag is set, remove all messages.  Otherwise, remove
 * only non-control messages.  If queue falls below its low
 * water mark, and QWANTW is set, enable the nearest upstream
 * service procedure.
 *
 * Historical note: when merging the M_FLUSH code in strrput with this
 * code one difference was discovered. flushq did not have a check
 * for q_lowat == 0 in the backenabling test.
 */
void
flushq(q, flag)
	register queue_t *q;
	int flag;
{
	register mblk_t *mp, *nmp;
	register qband_t *qbp;
	int backenab = 0;
	unsigned char bpri;
	unsigned char	qbf[NBAND];	/* band flushing backenable flags */

	ASSERT(q);
	mutex_enter(QLOCK(q));
	mp = q->q_first;
	q->q_first = NULL;
	q->q_last = NULL;
	q->q_count = 0;
	for (qbp = q->q_bandp; qbp; qbp = qbp->qb_next) {
		qbp->qb_first = NULL;
		qbp->qb_last = NULL;
		qbp->qb_count = 0;
		qbp->qb_flag &= ~QB_FULL;
	}
	q->q_flag &= ~QFULL;
	mutex_exit(QLOCK(q));
	while (mp) {
		nmp = mp->b_next;
		if (flag || datamsg(mp->b_datap->db_type))
			freemsg_flush(mp);
		else
			putq(q, mp);
		mp = nmp;
	}
	bzero((caddr_t)qbf, NBAND);
	bpri = 1;
	mutex_enter(QLOCK(q));
	for (qbp = q->q_bandp; qbp; qbp = qbp->qb_next) {
		if ((qbp->qb_flag & QB_WANTW) &&
		    (qbp->qb_count < qbp->qb_lowat)) {
			qbp->qb_flag &= ~QB_WANTW;
			backenab = 1;
			qbf[bpri] = 1;
		}
		bpri++;
	}
	if ((q->q_flag & QWANTW) &&
	    (q->q_lowat == 0 || q->q_count < q->q_lowat)) {
		q->q_flag &= ~QWANTW;
		backenab = 1;
		qbf[0] = 1;
	}

	/*
	 * If any band can now be written to, and there is a writer
	 * for that band, then backenable the closest service procedure.
	 */
	if (backenab) {
		mutex_exit(QLOCK(q));
		for (bpri = q->q_nband; bpri != 0; bpri--)
			if (qbf[bpri])
				backenable(q, (int)bpri);
		if (qbf[0])
			backenable(q, 0);
	} else
		mutex_exit(QLOCK(q));
}

/*
 * Flush the queue of messages of the given priority band.
 * There is some duplication of code between flushq and flushband.
 * This is because we want to optimize the code as much as possible.
 * The assumption is that there will be more messages in the normal
 * (priority 0) band than in any other.
 *
 * Historical note: when merging the M_FLUSH code in strrput with this
 * code one difference was discovered. flushband had an extra check for
 * did not have a check for (mp->b_datap->db_type < QPCTL) in the band 0
 * case. That check does not match the man page for flushband and was not
 * in the strrput flush code hence it was removed.
 */
void
flushband(queue_t *q, unsigned char pri, int flag)
{
	register mblk_t *mp;
	register mblk_t *nmp;
	register mblk_t *last;
	register qband_t *qbp;
	int band;

	ASSERT(q);
	if (pri > q->q_nband) {
		return;
	}
	mutex_enter(QLOCK(q));
	if (pri == 0) {
		mp = q->q_first;
		q->q_first = NULL;
		q->q_last = NULL;
		q->q_count = 0;
		for (qbp = q->q_bandp; qbp; qbp = qbp->qb_next) {
			qbp->qb_first = NULL;
			qbp->qb_last = NULL;
			qbp->qb_count = 0;
			qbp->qb_flag &= ~QB_FULL;
		}
		q->q_flag &= ~QFULL;
		mutex_exit(QLOCK(q));
		while (mp) {
			nmp = mp->b_next;
			if ((mp->b_band == 0) &&
			    (flag || datamsg(mp->b_datap->db_type)))
				freemsg_flush(mp);
			else
				putq(q, mp);
			mp = nmp;
		}
		mutex_enter(QLOCK(q));
		if ((q->q_flag & QWANTW) && (!q->q_lowat ||
		    q->q_count < q->q_lowat)) {
			q->q_flag &= ~QWANTW;
			mutex_exit(QLOCK(q));

			backenable(q, (int)pri);
		} else
			mutex_exit(QLOCK(q));
	} else {	/* pri != 0 */
		ASSERT(q->q_bandp != NULL);
		band = pri;
		ASSERT(MUTEX_HELD(QLOCK(q)));
		qbp = q->q_bandp;
		while (--band > 0)
			qbp = qbp->qb_next;
		mp = qbp->qb_first;
		if (mp == NULL) {
			mutex_exit(QLOCK(q));
			return;
		}
		last = qbp->qb_last;
		if (mp == last)		/* only message in band */
			last = mp->b_next;
		while (mp != last) {
			nmp = mp->b_next;
			if (mp->b_band == pri) {
				if (flag || datamsg(mp->b_datap->db_type)) {
					rmvq(q, mp);
					freemsg_flush(mp);
				}
			}
			mp = nmp;
		}
		if (mp && mp->b_band == pri) {
			if (flag || datamsg(mp->b_datap->db_type)) {
				rmvq(q, mp);
				freemsg_flush(mp);
			}
		}
		mutex_exit(QLOCK(q));
	}
}

/*
 * Return 1 if the queue is not full.  If the queue is full, return
 * 0 (may not put message) and set QWANTW flag (caller wants to write
 * to the queue).
 */
int
canput(q)
	register queue_t *q;
{
	queue_t	*mate = NULL;

	TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_IN,
	    "canput?:%s(%X)\n", QNAME(q), q);

	if (!q)
		return (0);
	while (q->q_next && !q->q_qinfo->qi_srvp) {
		if (mate == NULL && q->q_next &&
		    STREAM(q) != STREAM(q->q_next)) {
			claimq(q->q_next);
			mate = q->q_next;
		}
		q = q->q_next;
	}
	if (!(q->q_flag & QFULL)) {
		if (mate)
			releaseq(mate);
		TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_OUT, "canput:%X %d", q, 1);
		return (1);
	}
	mutex_enter(QLOCK(q));
	if (q->q_flag & QFULL) {
		q->q_flag |= QWANTW;
		mutex_exit(QLOCK(q));
		TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_OUT, "canput:%X %d", q, 0);
		if (mate)
			releaseq(mate);
		return (0);
	}
	mutex_exit(QLOCK(q));
	TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_OUT, "canput:%X %d", q, 1);
	if (mate)
		releaseq(mate);
	return (1);
}

/*
 * This is the new canput for use with priority bands.  Return 1 if the
 * band is not full.  If the band is full, return 0 (may not put message)
 * and set QWANTW(QB_WANTW) flag for zero(non-zero) band (caller wants to
 * write to the queue).
 */
int
bcanput(queue_t *q, unsigned char pri)
{
	register qband_t *qbp;

	TRACE_2(TR_FAC_STREAMS_FR, TR_BCANPUT_IN, "bcanput?:%X %X", q, pri);
	if (!q)
		return (0);
	while (q->q_next && !q->q_qinfo->qi_srvp) {
		q = q->q_next;
	}
	mutex_enter(QLOCK(q));
	if (pri == 0) {
		if (q->q_flag & QFULL) {
			q->q_flag |= QWANTW;
			mutex_exit(QLOCK(q));
			TRACE_3(TR_FAC_STREAMS_FR, TR_BCANPUT_OUT,
				"bcanput:%X %X %d", q, pri, 0);
			return (0);
		}
	} else {	/* pri != 0 */
		if (pri > q->q_nband) {
			/*
			 * No band exists yet, so return success.
			 */
			mutex_exit(QLOCK(q));
			TRACE_3(TR_FAC_STREAMS_FR, TR_BCANPUT_OUT,
				"bcanput:%X %X %d", q, pri, 1);
			return (1);
		}
		qbp = q->q_bandp;
		while (--pri)
			qbp = qbp->qb_next;
		if (qbp->qb_flag & QB_FULL) {
			qbp->qb_flag |= QB_WANTW;
			mutex_exit(QLOCK(q));
			TRACE_3(TR_FAC_STREAMS_FR, TR_BCANPUT_OUT,
				"bcanput:%X %X %d", q, pri, 0);
			return (0);
		}
	}
	mutex_exit(QLOCK(q));
	TRACE_3(TR_FAC_STREAMS_FR, TR_BCANPUT_OUT,
		"bcanput:%X %X %d", q, pri, 1);
	return (1);
}

/*
 * Put a message on a queue.
 *
 * Messages are enqueued on a priority basis.  The priority classes
 * are HIGH PRIORITY (type >= QPCTL), PRIORITY (type < QPCTL && band > 0),
 * and B_NORMAL (type < QPCTL && band == 0).
 *
 * Add appropriate weighted data block sizes to queue count.
 * If queue hits high water mark then set QFULL flag.
 *
 * If QNOENAB is not set (putq is allowed to enable the queue),
 * enable the queue only if the message is PRIORITY,
 * or the QWANTR flag is set (indicating that the service procedure
 * is ready to read the queue.  This implies that a service
 * procedure must NEVER put a high priority message back on its own
 * queue, as this would result in an infinite loop (!).
 */
int
putq(q, bp)
	register queue_t *q;
	register mblk_t *bp;
{
	register mblk_t *tmp;
	register qband_t *qbp = NULL;
	int mcls = (int)queclass(bp);

	ASSERT(q && bp);
	mutex_enter(QLOCK(q));

	/*
	 * Make sanity checks and if qband structure is not yet
	 * allocated, do so.
	 */
	if (mcls == QPCTL) {
		if (bp->b_band != 0)
			bp->b_band = 0;		/* force to be correct */
	} else if (bp->b_band != 0) {
		register int i;
		qband_t **qbpp;

		if (bp->b_band > q->q_nband) {

			/*
			 * The qband structure for this priority band is
			 * not on the queue yet, so we have to allocate
			 * one on the fly.  It would be wasteful to
			 * associate the qband structures with every
			 * queue when the queues are allocated.  This is
			 * because most queues will only need the normal
			 * band of flow which can be described entirely
			 * by the queue itself.
			 */
			qbpp = &q->q_bandp;
			while (*qbpp)
				qbpp = &(*qbpp)->qb_next;
			while (bp->b_band > q->q_nband) {
				if ((*qbpp = allocband()) == NULL) {
					mutex_exit(QLOCK(q));
					return (0);
				}
				(*qbpp)->qb_hiwat = q->q_hiwat;
				(*qbpp)->qb_lowat = q->q_lowat;
				q->q_nband++;
				qbpp = &(*qbpp)->qb_next;
			}
		}
		ASSERT(MUTEX_HELD(QLOCK(q)));
		qbp = q->q_bandp;
		i = bp->b_band;
		while (--i)
			qbp = qbp->qb_next;
	}

	/*
	 * If queue is empty, add the message and initialize the pointers.
	 * Otherwise, adjust message pointers and queue pointers based on
	 * the type of the message and where it belongs on the queue.  Some
	 * code is duplicated to minimize the number of conditionals and
	 * hopefully minimize the amount of time this routine takes.
	 */
	if (!q->q_first) {
		bp->b_next = NULL;
		bp->b_prev = NULL;
		q->q_first = bp;
		q->q_last = bp;
		if (qbp) {
			qbp->qb_first = bp;
			qbp->qb_last = bp;
		}
	} else if (!qbp) {	/* bp->b_band == 0 */

		/*
		 * If queue class of message is less than or equal to
		 * that of the last one on the queue, tack on to the end.
		 */
		tmp = q->q_last;
		if (mcls <= (int)queclass(tmp)) {
			bp->b_next = NULL;
			bp->b_prev = tmp;
			tmp->b_next = bp;
			q->q_last = bp;
		} else {
			tmp = q->q_first;
			while ((int)queclass(tmp) >= mcls)
				tmp = tmp->b_next;
			ASSERT(tmp != NULL);

			/*
			 * Insert bp before tmp.
			 */
			bp->b_next = tmp;
			bp->b_prev = tmp->b_prev;
			if (tmp->b_prev)
				tmp->b_prev->b_next = bp;
			else
				q->q_first = bp;
			tmp->b_prev = bp;
		}
	} else {		/* bp->b_band != 0 */
		if (qbp->qb_first) {
			ASSERT(qbp->qb_last != NULL);
			tmp = qbp->qb_last;

			/*
			 * Insert bp after the last message in this band.
			 */
			bp->b_next = tmp->b_next;
			if (tmp->b_next)
				tmp->b_next->b_prev = bp;
			else
				q->q_last = bp;
			bp->b_prev = tmp;
			tmp->b_next = bp;
		} else {
			tmp = q->q_last;
			if ((mcls < (int)queclass(tmp)) ||
			    (bp->b_band <= tmp->b_band)) {

				/*
				 * Tack bp on end of queue.
				 */
				bp->b_next = NULL;
				bp->b_prev = tmp;
				tmp->b_next = bp;
				q->q_last = bp;
			} else {
				tmp = q->q_first;
				while (tmp->b_datap->db_type >= QPCTL)
					tmp = tmp->b_next;
				while (tmp->b_band >= bp->b_band)
					tmp = tmp->b_next;
				ASSERT(tmp != NULL);

				/*
				 * Insert bp before tmp.
				 */
				bp->b_next = tmp;
				bp->b_prev = tmp->b_prev;
				if (tmp->b_prev)
					tmp->b_prev->b_next = bp;
				else
					q->q_first = bp;
				tmp->b_prev = bp;
			}
			qbp->qb_first = bp;
		}
		qbp->qb_last = bp;
	}

	if (qbp) {
		for (tmp = bp; tmp; tmp = tmp->b_cont)
			qbp->qb_count += (tmp->b_wptr - tmp->b_rptr);
		if (qbp->qb_count >= qbp->qb_hiwat)
			qbp->qb_flag |= QB_FULL;
	} else {
		for (tmp = bp; tmp; tmp = tmp->b_cont)
			q->q_count += (tmp->b_wptr - tmp->b_rptr);
		if (q->q_count >= q->q_hiwat)
			q->q_flag |= QFULL;
	}
	if ((mcls > QNORM) ||
	    (canenable(q) && (q->q_flag & QWANTR || bp->b_band))) {
		mutex_exit(QLOCK(q));
		qenable(q);
	} else
		mutex_exit(QLOCK(q));
	return (1);
}

/*
 * Put stuff back at beginning of Q according to priority order.
 * See comment on putq above for details.
 */
int
putbq(q, bp)
	register queue_t *q;
	register mblk_t *bp;
{
	register mblk_t *tmp;
	register qband_t *qbp = NULL;
	int mcls = (int)queclass(bp);

	ASSERT(q && bp);
	ASSERT(bp->b_next == NULL);
	mutex_enter(QLOCK(q));

	/*
	 * Make sanity checks and if qband structure is not yet
	 * allocated, do so.
	 */
	if (mcls == QPCTL) {
		if (bp->b_band != 0)
			bp->b_band = 0;		/* force to be correct */
	} else if (bp->b_band != 0) {
		register int i;
		qband_t **qbpp;

		if (bp->b_band > q->q_nband) {
			qbpp = &q->q_bandp;
			while (*qbpp)
				qbpp = &(*qbpp)->qb_next;
			while (bp->b_band > q->q_nband) {
				if ((*qbpp = allocband()) == NULL) {
					mutex_exit(QLOCK(q));
					return (0);
				}
				(*qbpp)->qb_hiwat = q->q_hiwat;
				(*qbpp)->qb_lowat = q->q_lowat;
				q->q_nband++;
				qbpp = &(*qbpp)->qb_next;
			}
		}
		qbp = q->q_bandp;
		i = bp->b_band;
		while (--i)
			qbp = qbp->qb_next;
	}

	/*
	 * If queue is empty or if message is high priority,
	 * place on the front of the queue.
	 */
	tmp = q->q_first;
	if ((!tmp) || (mcls == QPCTL)) {
		bp->b_next = tmp;
		if (tmp)
			tmp->b_prev = bp;
		else
			q->q_last = bp;
		q->q_first = bp;
		bp->b_prev = NULL;
		if (qbp) {
			qbp->qb_first = bp;
			qbp->qb_last = bp;
		}
	} else if (qbp) {	/* bp->b_band != 0 */
		tmp = qbp->qb_first;
		if (tmp) {

			/*
			 * Insert bp before the first message in this band.
			 */
			bp->b_next = tmp;
			bp->b_prev = tmp->b_prev;
			if (tmp->b_prev)
				tmp->b_prev->b_next = bp;
			else
				q->q_first = bp;
			tmp->b_prev = bp;
		} else {
			tmp = q->q_last;
			if ((mcls < (int)queclass(tmp)) ||
			    (bp->b_band < tmp->b_band)) {

				/*
				 * Tack bp on end of queue.
				 */
				bp->b_next = NULL;
				bp->b_prev = tmp;
				tmp->b_next = bp;
				q->q_last = bp;
			} else {
				tmp = q->q_first;
				while (tmp->b_datap->db_type >= QPCTL)
					tmp = tmp->b_next;
				while (tmp->b_band > bp->b_band)
					tmp = tmp->b_next;
				ASSERT(tmp != NULL);

				/*
				 * Insert bp before tmp.
				 */
				bp->b_next = tmp;
				bp->b_prev = tmp->b_prev;
				if (tmp->b_prev)
					tmp->b_prev->b_next = bp;
				else
					q->q_first = bp;
				tmp->b_prev = bp;
			}
			qbp->qb_last = bp;
		}
		qbp->qb_first = bp;
	} else {		/* bp->b_band == 0 && !QPCTL */

		/*
		 * If the queue class or band is less than that of the last
		 * message on the queue, tack bp on the end of the queue.
		 */
		tmp = q->q_last;
		if ((mcls < (int)queclass(tmp)) || (bp->b_band < tmp->b_band)) {
			bp->b_next = NULL;
			bp->b_prev = tmp;
			tmp->b_next = bp;
			q->q_last = bp;
		} else {
			tmp = q->q_first;
			while (tmp->b_datap->db_type >= QPCTL)
				tmp = tmp->b_next;
			while (tmp->b_band > bp->b_band)
				tmp = tmp->b_next;
			ASSERT(tmp != NULL);

			/*
			 * Insert bp before tmp.
			 */
			bp->b_next = tmp;
			bp->b_prev = tmp->b_prev;
			if (tmp->b_prev)
				tmp->b_prev->b_next = bp;
			else
				q->q_first = bp;
			tmp->b_prev = bp;
		}
	}

	if (qbp) {
		for (tmp = bp; tmp; tmp = tmp->b_cont)
			qbp->qb_count += (tmp->b_wptr - tmp->b_rptr);
		if (qbp->qb_count >= qbp->qb_hiwat)
			qbp->qb_flag |= QB_FULL;
	} else {
		for (tmp = bp; tmp; tmp = tmp->b_cont)
			q->q_count += (tmp->b_wptr - tmp->b_rptr);
		if (q->q_count >= q->q_hiwat)
			q->q_flag |= QFULL;
	}
	if ((mcls > QNORM) || (canenable(q) && (q->q_flag & QWANTR))) {
		mutex_exit(QLOCK(q));
		qenable(q);
	} else
		mutex_exit(QLOCK(q));
	return (1);
}

/*
 * Insert a message before an existing message on the queue.  If the
 * existing message is NULL, the new messages is placed on the end of
 * the queue.  The queue class of the new message is ignored.  However,
 * the priority band of the new message must adhere to the following
 * ordering:
 *
 *	emp->b_prev->b_band >= mp->b_band >= emp->b_band.
 *
 * All flow control parameters are updated.
 */
int
insq(q, emp, mp)
	register queue_t *q;
	register mblk_t *emp;
	register mblk_t *mp;
{
	register mblk_t *tmp;
	register qband_t *qbp = NULL;
	int mcls = (int)queclass(mp);

	ASSERT(MUTEX_HELD(QLOCK(q)));
	if (mcls == QPCTL) {
		if (mp->b_band != 0)
			mp->b_band = 0;		/* force to be correct */
		if (emp && emp->b_prev &&
		    (emp->b_prev->b_datap->db_type < QPCTL))
			goto badord;
	}
	if (emp) {
		if (((mcls == QNORM) && (mp->b_band < emp->b_band)) ||
		    (emp->b_prev && (emp->b_prev->b_datap->db_type < QPCTL) &&
		    (emp->b_prev->b_band < mp->b_band))) {
			goto badord;
		}
	} else {
		tmp = q->q_last;
		if (tmp && (mcls == QNORM) && (mp->b_band > tmp->b_band)) {
badord:
			cmn_err(CE_WARN,
		"insq: attempt to insert message out of order on q %x\n", q);
			return (0);
		}
	}

	if (mp->b_band != 0) {
		register int i;
		qband_t **qbpp;

		if (mp->b_band > q->q_nband) {
			qbpp = &q->q_bandp;
			while (*qbpp)
				qbpp = &(*qbpp)->qb_next;
			while (mp->b_band > q->q_nband) {
				if ((*qbpp = allocband()) == NULL) {
					return (0);
				}
				(*qbpp)->qb_hiwat = q->q_hiwat;
				(*qbpp)->qb_lowat = q->q_lowat;
				q->q_nband++;
				qbpp = &(*qbpp)->qb_next;
			}
		}
		qbp = q->q_bandp;
		i = mp->b_band;
		while (--i)
			qbp = qbp->qb_next;
	}

	if (mp->b_next = emp) {
		if (mp->b_prev = emp->b_prev)
			emp->b_prev->b_next = mp;
		else
			q->q_first = mp;
		emp->b_prev = mp;
	} else {
		if (mp->b_prev = q->q_last)
			q->q_last->b_next = mp;
		else
			q->q_first = mp;
		q->q_last = mp;
	}

	if (qbp) {	/* adjust qband pointers and count */
		if (!qbp->qb_first) {
			qbp->qb_first = mp;
			qbp->qb_last = mp;
		} else {
			if (qbp->qb_first == emp)
				qbp->qb_first = mp;
			else if (mp->b_next && (mp->b_next->b_band !=
			    mp->b_band))
				qbp->qb_last = mp;
		}
		for (tmp = mp; tmp; tmp = tmp->b_cont)
			qbp->qb_count += (tmp->b_wptr - tmp->b_rptr);
		if (qbp->qb_count >= qbp->qb_hiwat)
			qbp->qb_flag |= QB_FULL;
	} else {
		for (tmp = mp; tmp; tmp = tmp->b_cont)
			q->q_count += (tmp->b_wptr - tmp->b_rptr);
		if (q->q_count >= q->q_hiwat)
			q->q_flag |= QFULL;
	}
	if (canenable(q) && (q->q_flag & QWANTR)) {
		mutex_exit(QLOCK(q));
		qenable(q);
		mutex_enter(QLOCK(q));
	}
	ASSERT(MUTEX_HELD(QLOCK(q)));
	return (1);
}

/*
 * Create and put a control message on queue.
 */
int
putctl(q, type)
	queue_t *q;
{
	register mblk_t *bp;

	if ((datamsg(type) && (type != M_DELAY)) || !(bp = allocb(0, BPRI_HI)))
		return (0);
	bp->b_datap->db_type = type;
	put(q, bp);
	return (1);
}

/*
 * Control message with a single-byte parameter
 */
int
putctl1(q, type, param)
	queue_t *q;
{
	register mblk_t *bp;

	if ((datamsg(type) && (type != M_DELAY)) || !(bp = allocb(1, BPRI_HI)))
		return (0);
	bp->b_datap->db_type = type;
	*bp->b_wptr++ = param;
	put(q, bp);
	return (1);
}

/*
 * Return the queue upstream from this one
 */
queue_t *
backq(q)
	register queue_t *q;
{
	ASSERT(q);
	q = OTHERQ(q);
	if (q->q_next) {
		q = q->q_next;
		return (OTHERQ(q));
	}
	return (NULL);
}



/*
 * Send a block back up the queue in reverse from this
 * one (e.g. to respond to ioctls)
 */
void
qreply(q, bp)
	register queue_t *q;
	mblk_t *bp;
{
	ASSERT(q && bp);

	putnext(OTHERQ(q), bp);
}

/*
 * Streams Queue Scheduling
 *
 * Queues are enabled through qenable() when they have messages to
 * process.  They are serviced by queuerun(), which runs each enabled
 * queue's service procedure.  The call to queuerun() is processor
 * dependent - the general principle is that it be run whenever a queue
 * is enabled but before returning to user level.  For system calls,
 * the function runqueues() is called if their action causes a queue
 * to be enabled.  For device interrupts, queuerun() should be
 * called before returning from the last level of interrupt.  Beyond
 * this, no timing assumptions should be made about queue scheduling.
 */

/*
 * Enable a queue: put it on list of those whose service procedures are
 * ready to run and set up the scheduling mechanism.
 */
void
qenable(q)
	register queue_t *q;
{
	ASSERT(q);
	/* ASSERT(qclaimed(q)); we often qenable someone else.  ok? */

	if (!q->q_qinfo->qi_srvp)
		return;

	mutex_enter(&service_queue);
	mutex_enter(QLOCK(q));
	if (q->q_flag & QWCLOSE) {
		mutex_exit(QLOCK(q));
		mutex_exit(&service_queue);
		return;
	}
	TRACE_3(TR_FAC_STREAMS_FR, TR_QENABLE,
		"qenable:enable %s(%X) from %K",
		QNAME(q), q, _get_pc());

	/*
	 * Do not place on run queue if already enabled.
	 */
	ASSERT(!(q->q_flag&QHLIST));
	if (q->q_flag & QENAB) {
		mutex_exit(QLOCK(q));
		mutex_exit(&service_queue);
		return;
	}

	/*
	 * mark queue enabled and place on run list
	 */
	q->q_flag |= QENAB;
	ASSERT(q->q_link == NULL);
	if (!qhead) {
		ASSERT(qtail == NULL);
		qhead = q;
	} else {
		ASSERT(qtail);
		qtail->q_link = q;
	}
	qtail = q;
#ifdef TRACE
	enqueued++;
#endif /* TRACE */
	q->q_link = NULL;
	mutex_exit(QLOCK(q));
	cv_broadcast(&services_to_run);

	/*
	 * set up scheduling mechanism
	 */
	setqsched();
	mutex_exit(&service_queue);
}

/*
 * Return number of messages on queue
 */
int
qsize(qp)
	register queue_t *qp;
{
	register count = 0;
	register mblk_t *mp;

	ASSERT(qp);

	mutex_enter(QLOCK(qp));
	for (mp = qp->q_first; mp; mp = mp->b_next)
		count++;
	mutex_exit(QLOCK(qp));
	return (count);
}

/*
 * noenable - set queue so that putq() will not enable it.
 * enableok - set queue so that putq() can enable it.
 */
void
noenable(q)
	queue_t *q;
{
	mutex_enter(QLOCK(q));
	q->q_flag |= QNOENB;
	mutex_exit(QLOCK(q));
}

void
enableok(q)
	queue_t *q;
{
	mutex_enter(QLOCK(q));
	q->q_flag &= ~QNOENB;
	mutex_exit(QLOCK(q));
}

#if 0		/*
		 * Since the getmid() and getadmin() functions are not used,
		 * they have been deleted rather than make them safe for
		 * unloadable streams.
		 * findmod() should be used instead.
		 */
/*
 * Given a name, return the module id.
 * Returns 0 on error.
 */
ushort
getmid(name)
	char *name;
{
	register struct dev_ops *cdp;
	register int i = 0;
	register struct fmodsw *fmp;
	register struct module_info *mip;

	if (!name || *name == (char)0)
		return ((ushort)0);
	cdp = devopsp[i];
	for (; i < devcnt; i++, cdp = devopsp[i]) {
		if (cdp->devo_cb_ops->cb_str) {
			mip = cdp->devo_cb_ops->cb_str->st_rdinit->qi_minfo;
			if (strcmp(name, mip->mi_idname) == 0)
				return (mip->mi_idnum);
		}
	}
	for (fmp = fmodsw; fmp < &fmodsw[fmodcnt]; fmp++) {
		if (fmp->f_str != NULL && strcmp(name, fmp->f_name) == 0) {
			mip = fmp->f_str->st_rdinit->qi_minfo;
			return (mip->mi_idnum);
		}
	}
	return ((ushort)0);
}

/*
 * Given a module id, return the qadmin pointer.
 * Returns NULL on error.
 */
int
(*getadmin(mid))()
	ushort mid;
{
	register struct dev_ops *cdp;
	register int i = 0;
	register struct fmodsw *fmp;
	register struct qinit *qip;

	if (mid == 0)
		return (NULL);
	cdp = devopsp[i];
	for (; i < devcnt; i++, cdp = devopsp[i]) {
		if (cdp->devo_cb_ops->cb_str) {
			qip = cdp->devo_cb_ops->cb_str->st_rdinit;
			if (mid == qip->qi_minfo->mi_idnum)
				return (qip->qi_qadmin);
		}
	}
	for (fmp = fmodsw; fmp < &fmodsw[fmodcnt]; fmp++) {
		if (fmp->f_str != NULL) {
			qip = fmp->f_str->st_rdinit;
			if (mid == qip->qi_minfo->mi_idnum)
				return (qip->qi_qadmin);
		}
	}
	return (NULL);
}
#endif 0

/*
 * Set queue fields.
 */
int
strqset(queue_t * q, qfields_t what, unsigned char pri, long val)
{
	register qband_t *qbp = NULL;
	int error = 0;

	ASSERT(MUTEX_HELD(QLOCK(q)));
	if (what >= QBAD)
		return (EINVAL);
	if (pri != 0) {
		register int i;
		qband_t **qbpp;

		if (pri > q->q_nband) {
			qbpp = &q->q_bandp;
			while (*qbpp)
				qbpp = &(*qbpp)->qb_next;
			while (pri > q->q_nband) {
				if ((*qbpp = allocband()) == NULL) {
					return (EAGAIN);
				}
				(*qbpp)->qb_hiwat = q->q_hiwat;
				(*qbpp)->qb_lowat = q->q_lowat;
				q->q_nband++;
				qbpp = &(*qbpp)->qb_next;
			}
		}
		qbp = q->q_bandp;
		i = pri;
		while (--i)
			qbp = qbp->qb_next;
	}
	switch (what) {
	case QHIWAT:
		if (qbp)
			qbp->qb_hiwat = (ulong)val;
		else
			q->q_hiwat = (ulong)val;
		break;

	case QLOWAT:
		if (qbp)
			qbp->qb_lowat = (ulong)val;
		else
			q->q_lowat = (ulong)val;
		break;

	case QMAXPSZ:
		if (qbp)
			error = EINVAL;
		else
			q->q_maxpsz = val;

		/*
		 * Performance concern, strwrite looks at the module below
		 * the stream head for the maxpsz each time it does a write
		 * we now cache it at the stream head.  Check to see if this
		 * queue is sitting directly below the stream head.  If so,
		 * update it, protected by the "sd->wrq" lock from freezestr().
		 */
		if (WR(q) == STREAM(q)->sd_wrq->q_next)
			STREAM(q)->sd_qn_maxpsz = val;

		break;

	case QMINPSZ:
		if (qbp)
			error = EINVAL;
		else
			q->q_minpsz = val;

		/*
		 * Performance concern, strwrite looks at the module below
		 * the stream head for the minpsz each time it does a write
		 * we now cache it at the stream head.  Check to see if this
		 * queue is sitting directly below the stream head.  If so,
		 * update it, protected by the "sd->wrq" lock from freezestr().
		 */
		if (WR(q) == STREAM(q)->sd_wrq->q_next)
			STREAM(q)->sd_qn_minpsz = val;

		break;

	case QCOUNT:
	case QFIRST:
	case QLAST:
	case QFLAG:
		error = EPERM;
		break;

	default:
		error = EINVAL;
		break;
	}
	return (error);
}

/*
 * Get queue fields.
 */
int
strqget(queue_t *q, qfields_t what, unsigned char pri, long *valp)
{
	register qband_t *qbp = NULL;
	int error = 0;

	ASSERT(MUTEX_HELD(QLOCK(q)));
	if (what >= QBAD)
		return (EINVAL);
	if (pri != 0) {
		register int i;
		qband_t **qbpp;

		if (pri > q->q_nband) {
			qbpp = &q->q_bandp;
			while (*qbpp)
				qbpp = &(*qbpp)->qb_next;
			while (pri > q->q_nband) {
				if ((*qbpp = allocband()) == NULL) {
					return (EAGAIN);
				}
				(*qbpp)->qb_hiwat = q->q_hiwat;
				(*qbpp)->qb_lowat = q->q_lowat;
				q->q_nband++;
				qbpp = &(*qbpp)->qb_next;
			}
		}
		qbp = q->q_bandp;
		i = pri;
		while (--i)
			qbp = qbp->qb_next;
	}
	switch (what) {
	case QHIWAT:
		if (qbp)
			*(ulong *)valp = qbp->qb_hiwat;
		else
			*(ulong *)valp = q->q_hiwat;
		break;

	case QLOWAT:
		if (qbp)
			*(ulong *)valp = qbp->qb_lowat;
		else
			*(ulong *)valp = q->q_lowat;
		break;

	case QMAXPSZ:
		if (qbp)
			error = EINVAL;
		else
			*(long *)valp = q->q_maxpsz;
		break;

	case QMINPSZ:
		if (qbp)
			error = EINVAL;
		else
			*(long *)valp = q->q_minpsz;
		break;

	case QCOUNT:
		if (qbp)
			*(ulong *)valp = qbp->qb_count;
		else
			*(ulong *)valp = q->q_count;
		break;

	case QFIRST:
		if (qbp)
			*(mblk_t **)valp = qbp->qb_first;
		else
			*(mblk_t **)valp = q->q_first;
		break;

	case QLAST:
		if (qbp)
			*(mblk_t **)valp = qbp->qb_last;
		else
			*(mblk_t **)valp = q->q_last;
		break;

	case QFLAG:
		if (qbp)
			*(ulong *)valp = qbp->qb_flag;
		else
			*(ulong *)valp = q->q_flag;
		break;

	default:
		error = EINVAL;
		break;
	}
	return (error);
}
