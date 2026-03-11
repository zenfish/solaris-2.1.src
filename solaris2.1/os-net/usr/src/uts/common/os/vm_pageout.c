/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1986,1987,1988,1989,1990  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)vm_pageout.c	1.55	92/09/23 SMI"
/*	From:	SVr4.0	"kernel:os/vm_pageout.c	1.19"		*/

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/buf.h>
#include <sys/uio.h>
#include <sys/proc.h>
#include <sys/systm.h>
#include <sys/inline.h>
#include <sys/mman.h>
#include <sys/cred.h>
#include <sys/vnode.h>
#include <sys/vm.h>
#include <sys/vmparam.h>
#include <sys/vtrace.h>
#include <sys/cmn_err.h>
#include <sys/cpuvar.h>
#include <sys/user.h>
#include <sys/kmem.h>
#include <sys/debug.h>

#include <sys/immu.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/page.h>
#include <vm/pvn.h>
#include <vm/seg_kmem.h>

static int checkpage(page_t *, int);
void pageout_doio(page_t *);

extern void	bp_mapout();
extern void	cleanup();

/*
 * The following parameters control operation of the page replacement
 * algorithm.  They are initialized to 0, and then computed at boot time
 * based on the size of the system.  If they are patched non-zero in
 * a loaded vmunix they are left alone and may thus be changed per system
 * using adb on the loaded system.
 */

static int	slowscan = 0;
static int	fastscan = 0;
static int	handspread = 0;
static int	loopfraction = 2;
static u_int	looppages;

int	maxpgio = 0;
int	minfree = 0;
int	desfree = 0;
int	lotsfree = 0;
int	needfree = 0;

/*
 * The size of the clock loop.
 */
#define	LOOPPAGES	(epages - pages)

/* insure non-zero */
#define	nz(x)	((x) != 0 ? (x) : 1)

extern u_int kvp_pages;

/*
 * Set up the paging constants for the clock algorithm.
 * Called after the system is initialized and the amount of memory
 * and number of paging devices is known.
 *
 * Threshold constants are defined in vm_machparam.h.
 */

void
setupclock()
{
	/*
	 * Set up thresholds for paging:
	 */
	looppages = LOOPPAGES - kvp_pages;

	/*
	 * Lotsfree is threshold where paging daemon turns on.
	 *
	 * Default:  1/16 of memory.
	 */
	if (lotsfree == 0)
		lotsfree = looppages / (2 * LOTSFREEFRACT);
	if (lotsfree > looppages / LOTSFREEFRACT)
		lotsfree = looppages / LOTSFREEFRACT;

	/*
	 * Desfree is amount of memory desired free.
	 * If less than this for extended period, do swapping.
	 *
	 * Default:  1/32 of memory.
	 */
	if (desfree == 0)
		desfree = looppages / (2 * DESFREEFRACT);
	if (desfree > looppages / DESFREEFRACT)
		desfree = looppages / DESFREEFRACT;

	/*
	 * Minfree is minimal amount of free memory which is tolerable.
	 *
	 * Default:  1/64 of memory.
	 */
	if (minfree == 0)
		minfree = desfree / MINFREEFRACT;
	if (minfree > desfree / MINFREEFRACT)
		minfree = desfree / MINFREEFRACT;

	/*
	 * Maxpgio thresholds how much paging is acceptable.
	 * This figures that 2/3 busy on an arm is all that is
	 * tolerable for paging.  We assume one operation per disk rev.
	 */
	if (maxpgio == 0)
		maxpgio = (DISKRPM * 2) / 3;

	/*
	 * Handspread is distance (in bytes) between front and back
	 * pageout daemon hands.  It must be < the amount of pageable
	 * memory.
	 */
	if (handspread == 0)
		handspread = max(HANDSPREAD, (ctob((u_int)physmem)) / 4);
	if (handspread >= looppages * PAGESIZE)
		handspread = (looppages - 1) * PAGESIZE;

	/*
	 * Clock to scan using max of ~~10% of processor time for sampling,
	 *  this estimated to allow maximum of 200 samples per second.
	 * This yields a ``fastscan'' of roughly (with CLSIZE == 2):
	 *	<=1m	2m	3m	4m	8m
	 * 	5s	10s	15s	20s	40s
	 * The *scan variables are in units of pages scanned per second.
	 */
	if (fastscan == 0)
		fastscan = looppages / loopfraction;
	if (fastscan > looppages / loopfraction)
		fastscan = looppages / loopfraction;

	/*
	 * Set slow scan time to 1/10 the fast scan time.
	 */
	if (slowscan == 0)
		slowscan = fastscan / 10;
	if (slowscan > fastscan / 2)
		slowscan = fastscan / 2;

	/*
	 * Make sure that back hand follows front hand by at least
	 * 1/RATETOSCHEDPAGING seconds.  Without this test, it is possible
	 * for the back hand to look at a page during the same wakeup of
	 * the pageout daemon in which the front hand cleared its ref bit.
	 *
	 * XXX - Set handspread to be 90 degrees apart if physmem is
	 *	 greater than some amount (e.g., 32 Mbytes).
	 */
	if (handspread < fastscan * PAGESIZE)
		handspread = fastscan * PAGESIZE;
}

/*
 * Pageout scheduling.
 *
 * Schedpaging controls the rate at which the page out daemon runs by
 * setting the global variables nscan and desscan RATETOSCHEDPAGING
 * times a second.  Nscan records the number of pages pageout has examined
 * in its current pass; schedpaging resets this value to zero each time
 * it runs.  Desscan records the number of pages pageout should examine
 * in its next pass; schedpaging sets this value based on the amount of
 * currently available memory.
 */

#define	RATETOSCHEDPAGING	4		/* HZ that is */

static kmutex_t	pageout_mutex;	/* held while pageout or schedpagin running */

/*
 * Pool of available async pageout putpage requests (configured based on
 * value of desfree).
 */
static struct async_reqs *push_req;
static struct async_reqs *req_freelist;	/* available req structs */
static struct async_reqs *push_list;		/* pending reqs */
static kmutex_t push_lock;		/* protects req pool */
static kcondvar_t push_cv;
void pageout_scanner();
void cv_signal_pageout();

/*
 * Schedule rate for paging.
 * Rate is linear interpolation between
 * slowscan with lotsfree and fastscan when out of memory.
 */
void
schedpaging()
{
	register int vavail;

	if (mutex_tryenter(&pageout_mutex)) {
		/* pageout() not running */
		nscan = 0;
		vavail = freemem - deficit;
		if (vavail < 0)
			vavail = 0;
		if (vavail > lotsfree)
			vavail = lotsfree;
		desscan = needfree ? fastscan / RATETOSCHEDPAGING :
			(slowscan * vavail + fastscan * (lotsfree - vavail)) /
			nz(lotsfree) / RATETOSCHEDPAGING;
		if (freemem < lotsfree + needfree) {
			TRACE_1 (TR_FAC_VM, TR_PAGEOUT_CV_SIGNAL,
				"pageout_cv_signal:freemem %d", freemem);
			cv_signal(&proc_pageout->p_cv);
		} else {
			cv_signal_pageout();
		}
		mutex_exit(&pageout_mutex);
	}
	timeout(schedpaging, (caddr_t)0, HZ / RATETOSCHEDPAGING);
}

static int	pushes;
extern kcondvar_t cleanup_cv;
extern struct buf *bclnlist;

#define	FRONT	1
#define	BACK	2

int dopageout = 1;	/* must be non-zero to turn page stealing on */

/*
 * The page out daemon, which runs as process 2.
 *
 * As long as there are at least lotsfree pages,
 * this process is not run.  When the number of free
 * pages stays in the range desfree to lotsfree,
 * this daemon runs through the pages in the loop
 * at a rate determined in schedpaging().  Pageout manages
 * two hands on the clock.  The front hand moves through
 * memory, clearing the reference bit,
 * and stealing pages from procs that are over maxrss.
 * The back hand travels a distance behind the front hand,
 * freeing the pages that have not been referenced in the time
 * since the front hand passed.  If modified, they are pushed to
 * swap before being freed.
 *
 * There are 2 threads that act on behalf of the pageout process.
 * One thread scans pages (pageout_scanner) and frees them up if
 * they don't require any VOP_PUTPAGE operation. If a page must be
 * written back to its backing store, the request is put on a list
 * and the other (pageout) thread is signaled. The pageout thread
 * grabs VOP_PUTPAGE requests from the list, and processes them.
 * Some filesystems may require resources for the VOP_PUTPAGE
 * operations (like memory) and hence can block the pageout
 * thread, but the scanner thread can still operate. There is still
 * no gaurentee that memory deadlocks cannot occur.
 *
 * For now, this thing is in very rough form.
 */

pageout()
{
	struct async_reqs *arg;
	pri_t pageout_pri;
	int i;
	u_int max_pushes;

	proc_pageout = ttoproc(curthread);
	proc_pageout->p_cstime = 0;
	proc_pageout->p_stime =  0;
	proc_pageout->p_cutime =  0;
	proc_pageout->p_utime = 0;
	bcopy("pageout", u.u_psargs, 8);
	bcopy("pageout", u.u_comm, 7);

	/*
	 * Create pageout scanner thread
	 */
	mutex_init(&pageout_mutex, "pageout", MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&push_lock, "pageout req", MUTEX_DEFAULT, DEFAULT_WT);

	/*
	 * Allocate and initialize the async request structures for
	 * pageout based on "desfree".
	 */
	push_req = (struct async_reqs *)
	    kmem_zalloc(desfree * sizeof (struct async_reqs), KM_SLEEP);

	req_freelist = push_req;
	for (i = 0; i < desfree - 1; i++)
		push_req[i].a_next = &push_req[i + 1];

	pageout_pri = curthread->t_pri;
	if (thread_create(NULL, PAGESIZE, pageout_scanner, 0, 0,
	    proc_pageout, TS_RUN, pageout_pri - 2) == NULL)
		cmn_err(CE_PANIC, "Can't create pageout thread");

	/*
	 * Limit pushes to avoid saturating pageout devices.
	 */
	max_pushes = maxpgio / RATETOSCHEDPAGING;

	for (;;) {
		mutex_enter(&push_lock);
		while ((arg = push_list) == NULL || pushes > max_pushes) {
			cv_wait(&push_cv, &push_lock);
			pushes = 0;
		}
		push_list = arg->a_next;
		arg->a_next = NULL;
		mutex_exit(&push_lock);

		if (VOP_PUTPAGE(arg->a_vp, arg->a_off, arg->a_len, arg->a_flags,
			    arg->a_cred) == 0) {
			pushes++;
		}

		/* vp held by check_page */
		VN_RELE(arg->a_vp);

		mutex_enter(&push_lock);
		arg->a_next = req_freelist;	/* back on freelist */
		req_freelist = arg;
		mutex_exit(&push_lock);
	}
}

/*
 * Kernel thread that scans pages looking for ones to free
 */
void
pageout_scanner()
{
	register struct page *fronthand, *backhand;
	register int count;

	mutex_enter(&pageout_mutex);
	/*
	 * Set the two clock hands to be separated by a reasonable amount,
	 * but no more than 360 degrees apart.
	 *
	 * N.B.: assumes pages are all contiguous.
	 */
	backhand = pages;
	fronthand = pages + handspread / PAGESIZE;
	if (fronthand >= epages)
		fronthand = epages - 1;

loop:
	cv_signal_pageout();

	cv_wait(&proc_pageout->p_cv, &pageout_mutex);
	if (!dopageout)
		goto loop;
	count = 0;

	TRACE_4 (TR_FAC_VM, TR_PAGEOUT_START,
		"pageout_start:freemem %d lotsfree %d nscan %d desscan %d",
		freemem, lotsfree, nscan, desscan);

	while (nscan < desscan && freemem < lotsfree + needfree) {
		register int rvfront, rvback;

		/*
		 * If checkpage manages to add a page to the free list,
		 * we give ourselves another couple of trips around the loop.
		 */
		if ((rvfront = checkpage(fronthand, FRONT)) == 1)
			count = 0;
		if ((rvback = checkpage(backhand, BACK)) == 1)
			count = 0;
		/*
		 * protected by pageout_mutex instead of cpu_stat_lock
		 */
		CPU_STAT_ADDQ(CPU, cpu_vminfo.scan, 1);

		/*
		 * Don't include ineligible pages in the number scanned.
		 */
		if (rvfront != -1 || rvback != -1)
			nscan++;
		if (++backhand >= epages) {
			TRACE_2 (TR_FAC_VM, TR_PAGEOUT_HAND_WRAP,
				"pageout_hand_wrap:freemem %d whichhand %d",
				freemem, BACK);
			backhand = pages;
		}
		if (++fronthand >= epages) {
			TRACE_2 (TR_FAC_VM, TR_PAGEOUT_HAND_WRAP,
				"pageout_hand_wrap:freemem %d whichhand %d",
				freemem, FRONT);
			fronthand = pages;
			/*
			 * protected by pageout_mutex instead of cpu_stat_lock
			 */
			CPU_STAT_ADDQ(CPU, cpu_vminfo.rev, 1);
			if (count > 2) {
				/*
				 * Extremely unlikely, but we went around
				 * the loop twice and didn't get anywhere.
				 * Don't cycle, stop till the next clock tick.
				 */
				goto loop;
			}
			count++;
		}
	}

	TRACE_4 (TR_FAC_VM, TR_PAGEOUT_END,
		"pageout_end:freemem %d lotsfree %d nscan %d desscan %d",
		freemem, lotsfree, nscan, desscan);

	goto loop;
}

/*
 * An iteration of the clock pointer (hand) around the loop.
 * Look at the page at hand.  If it is locked (e.g., for physical i/o),
 * system (u., page table) or free, then leave it alone.  Otherwise,
 * if we are running the front hand, turn off the page's reference bit.
 * If the proc is over maxrss, we take it.  If running the back hand,
 * check whether the page has been reclaimed.  If not, free the page,
 * pushing it to disk first if necessary.
 *
 * Return values:
 *	-1 if the page was locked and therefore not a candidate at all,
 *	 0 if not freed, or
 *	 1 if we freed it.
 */
static int
checkpage(pp, whichhand)
	register struct page *pp;
	int whichhand;
{
	/*
	 * Skip pages associated with the kernel vnode since
	 * they are always "exclusively" locked.
	 *
	 * NOTE:  These optimizations assume that reads are atomic.
	 */
	if (pp->p_vnode == &kvp || pp->p_free || !se_nolock(&pp->p_selock))
		return (-1);

	/*
	 * Acquire the "page_freelock" before examining the page struct.
	 */
	page_freelock_enter();

	/*
	 * Skip the page if it is free or we can't acquire
	 * the "exclusive" lock.
	 */
	if (pp->p_free || !page_trylock(pp, SE_EXCL)) {
		page_freelock_exit();
		return (-1);
	}
	page_freelock_exit();

	/*
	 * Reject pages that cannot be freed. The page_struct_lock
	 * need not be acquired to examine these
	 * fields since the page has an "exclusive" lock.
	 */
	if (pp->p_lckcnt != 0 || pp->p_cowcnt != 0) {
		page_unlock(pp);
		return (-1);
	}

	/*
	 * XXX - Where do we simulate reference bits for
	 * stupid machines (like the vax) that don't have them?
	 *
	 * hat_pagesync will turn off ref and mod bits loaded
	 * into the hardware.
	 */
	hat_pagesync(pp, HAT_ZERORM);

recheck:
	/*
	 * If page is referenced; make unreferenced but reclaimable.
	 * If this page is not referenced, then it must be reclaimable
	 * and we can add it to the free list.
	 */
	if (PP_ISREF(pp)) {
		TRACE_4 (TR_FAC_VM, TR_PAGEOUT_ISREF,
			"pageout_isref:pp %x vp %x offset %x whichhand %d",
			pp, pp->p_vnode, pp->p_offset, whichhand);
		if (whichhand == FRONT) {
			/*
			 * Checking of rss or madvise flags needed here...
			 *
			 * If not "well-behaved", fall through into the code
			 * for not referenced.
			 */
			hat_clrref(pp);
		}
		/*
		 * Somebody referenced the page since the front
		 * hand went by, so it's not a candidate for
		 * freeing up.
		 */
		page_unlock(pp);
		return (0);
	}

	/*
	 * If the page is currently dirty, we have to arrange
	 * to have it cleaned before it can be freed.
	 *
	 * XXX - ASSERT(pp->p_vnode != NULL);
	 */
	if (PP_ISMOD(pp) && pp->p_vnode) {
		struct vnode *vp = pp->p_vnode;
		u_int offset = pp->p_offset;

		/*
		 * XXX - Test for process being swapped out or about to exit?
		 * [Can't get back to process(es) using the page.]
		 */

		/*
		 * Hold the vnode before releasing the page lock to
		 * prevent it from being freed and re-used by some
		 * other thread.
		 */
		VN_HOLD(vp);
		page_unlock(pp);

		/*
		 * Queue i/o request for the pageout thread.
		 */
		if (!queue_io_request(vp, offset)) {
			VN_RELE(vp);
			return (0);
		}
		return (1);
	}

	/*
	 * Now we unload all the translations,
	 * and put the page back on to the free list.
	 * If the page was used (referenced or modified) after
	 * the pagesync but before it was unloaded we catch it
	 * and handle the page properly.
	 */
	TRACE_5 (TR_FAC_VM, TR_PAGEOUT_FREE,
		"pageout_free:pp %x vp %x offset %x whichhand %d freemem %d",
		pp, pp->p_vnode, pp->p_offset, whichhand, freemem);
	hat_pageunload(pp);
	if (PP_ISREF(pp) || (PP_ISMOD(pp) && pp->p_vnode))
		goto recheck;

	page_free(pp, 0);
	CPU_STAT_ADD_K(CPU, cpu_vminfo.dfree, 1);
	return (1);		/* freed a page! */
}

/*
 * Queue async i/o request from pageout_scanner and segment swapout
 * routines on one common list.  This ensures that pageout devices (swap)
 * are not saturated by pageout_scanner or swapout requests.
 * The pageout thread empties this list by initiating i/o operations.
 */
int
queue_io_request(vp, off)
	struct vnode *vp;
	u_int off;
{
	struct async_reqs *arg;

	/*
	 * If we cannot allocate an async request struct,
	 * skip this page.
	 */
	mutex_enter(&push_lock);
	if ((arg = req_freelist) == NULL) {
		mutex_exit(&push_lock);
		return (0);
	}
	req_freelist = arg->a_next;		/* adjust freelist */

	arg->a_vp = vp;
	arg->a_off = off;
	arg->a_len = PAGESIZE;
	arg->a_flags = B_ASYNC | B_FREE;
	arg->a_cred = kcred;		/* always held */

	/*
	 * Add to list of pending write requests.
	 */
	arg->a_next = push_list;
	push_list = arg;
	mutex_exit(&push_lock);
	return (1);
}

/*
 * Wakeup pageout to initiate i/o if push_list is not empty.
 */
void
cv_signal_pageout()
{
	if (push_list != NULL) {
		mutex_enter(&push_lock);
		cv_signal(&push_cv);
		mutex_exit(&push_lock);
	}
}

struct buf *bclnlist;
kcondvar_t cleanup_cv;
extern kmutex_t cleanup_lock;

/*
 * Add a buffer to the ``cleaned'' list.  Called from biodone().
 */
void
swdone(bp)
	register struct buf *bp;
{
	mutex_enter(&cleanup_lock);
	bp->av_forw = bclnlist;
	bclnlist = bp;
	cv_signal(&cleanup_cv);
	mutex_exit(&cleanup_lock);
}

/*
 * General houskeeping thread.
 *
 * Process the list of ``cleaned'' pages or asynchronous I/O requests
 * that need synchronous cleanup. Also clean up any zombie threads.
 */
void
cleanup()
{
	register struct buf *bp;
	extern	int lwp_reapcnt, thread_reapcnt, reaplimit;
	extern	void thread_reaper();

	for (;;) {
		/* Wait for an I/O request or zombie threads */
		mutex_enter(&cleanup_lock);
		while ((bp = bclnlist) == NULL &&
		    (lwp_reapcnt + thread_reapcnt < reaplimit)) {
			cv_wait(&cleanup_cv, &cleanup_lock);
		}
		if (bp)
			bclnlist = bp->av_forw;
		mutex_exit(&cleanup_lock);

		if (lwp_reapcnt + thread_reapcnt >= reaplimit)
			thread_reaper();
		if (bp == NULL)
			continue;

		if ((bp->b_flags & B_ASYNC) == 0)
			cmn_err(CE_PANIC, "cleanup: not async");
		if (bp->b_flags & B_PAGEIO) {
			if (bp->b_flags & B_READ)
				pvn_read_done(bp->b_pages, bp->b_flags);
			else
				pvn_write_done(bp->b_pages,
				    B_WRITE | bp->b_flags);
			pageio_done(bp);
		} else {
			/* bp was B_ASYNC and B_REMAPPED (and not B_PAGEIO) */
			if ((bp->b_flags & B_REMAPPED) == 0)
				cmn_err(CE_PANIC, "cleanup: not remapped");
			bp_mapout(bp);
			brelse(bp);
		}
	}
}
