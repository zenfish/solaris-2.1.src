/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*	  All Rights Reserved   */

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident "@(#)rf_comm.c	1.31"
#ident	"@(#)rf_comm.c	1.1"

/*
 * Communications routines (and some other subroutines) for RFS.
 */

#include <sys/list.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/user.h>
#include <sys/vnode.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/rf_messg.h>
#include <sys/map.h>
#include "rf_admin.h"
#include <sys/rf_comm.h>
#include <sys/nserve.h>
#include <sys/rf_cirmgr.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/rf_debug.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/cred.h>
#include <sys/hetero.h>
#include "rf_canon.h"
#include <sys/rf_adv.h>
#include "rf_serve.h"
#include <sys/uio.h>
#include <sys/fs/rf_acct.h>
#include <sys/fs/rf_vfs.h>
#include <sys/file.h>
#include <sys/buf.h>
#include <sys/kmem.h>
#include <sys/fbuf.h>
#include <sys/vmmac.h>
#include <vm/page.h>
#include "rf_cache.h"
#include "rfcl_subr.h"
#include <vm/seg_kmem.h>
#include <vm/as.h>

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/systm.h>
#include <sys/modctl.h>
#include <sys/syscall.h>

extern struct vfsops rfs_vfsops;
extern rfsys();		/* rfs syscall */
extern rf_init();

static struct sysent rfsysent = {
	6,
	SETJUMP,
	rfsys
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_syscallops;

static struct modlsys modlsys = {
	&mod_syscallops, "rfsyscall", &rfsysent
};

static struct vfssw vfw = {
	"rfs",
	rf_init,
	&rf_vfsops,
	0
};
extern struct mod_ops mod_fsops;

static struct modlfs modlfs = {
	&mod_fsops, "RFS filesystem", &vfw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlsys, (void *)&modlfs, NULL
};

int module_keepcnt = 1;		/* can't unload for now */

_init()
{
	return (mod_install(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC

/*
 * rfs tuneable parameters from master.d. Use /etc/system for
 * runtime tuneing. Change them here for compile time tuneing.
 */

int nsrmount = 20;
int nrcvd = 1500;
int nsndd = 1500;
int maxgdp = 240;
int nrduser = 2500;
#ifdef RFS_CACHING
int rc_time = 10;
#else
int rc_time = -1;
#endif
int rf_maxkmem = 0;
int minserve = 3;	/* DU tunable: server low water mark */
int maxserve = 25;	/* DU tunable: server high water mark */

/*
 * Provoke timeouts and recovery over transports that do not themselves
 * provide an adequate facility (e.g., TCP and it's ~10 minute timeout).
 * For now, we use a sixty second timeout, but this should be specifiable
 * for each virtual circuit, e.g., as a mount option.
 */
#define	RFTMO_TIME (60 * HZ)
int rftmo_time = RFTMO_TIME;

#ifndef RFS_CACHING
/*
 * Do NFS-style cache validation heuristics instead of the real thing.
 */
#define	RF_CHECKMTIME	60
int rf_checkmtime = RF_CHECKMTIME;
#endif

/*
 * These variables and declarations used to be hidden in the
 * #ifdef BUILD_STATIC stuff above. How odd.
 */

extern sigqueue_t *sigappend();
extern sigqueue_t *sigprepend();

/*
 * Structure passed into esballoc to have freeb queue up work for rf_daemon.
 *
 * These are allocated and freed by rffr_alloc() and RFFR_FREE(), respectively.
 *
 *	frtn.free_func == rfa_workenq
 *	frtn.free_arg == &work.rfaw_elt
 *	work.rfaw_func == func passed into rffr_alloc
 *	work.rfaw_farg == pointer passed into rffr_alloc
 *
 *	freeb will call rfa_workenq(&work.rfaw_elt)
 *	rf_daemon will call rfaw_func(&work)
 */
typedef struct rf_frtn {
	frtn_t		frtn;
	rfa_work_t	work;
} rf_frtn_t;

/* Convert address of rffr_work to address of enclosing structure */
#define	WTOFR(wp)	\
	((rf_frtn_t *)((caddr_t)(wp) - (caddr_t)&((rf_frtn_t *)NULL)->work))

#define	RFFR_FREE(rffrp)	kmem_free((rffrp), sizeof (rf_frtn_t))

/*
 * Arg structure passed by rfesb_fbread into rffr_alloc for rfesb_fbrelse,
 * which we use with esballoc().  We go to this trouble because we don't
 * want the transport provider to sleep in fbrelse.
 *
 *	fbp == &fbuf returned by fbread, to be passed to fbrelse
 *	rw == seg arg for fbrelse
 */
typedef struct rf_fba {
	struct fbuf	*fbp;
	enum seg_rw	rw;
} rf_fba_t;

STATIC void		rdu_del();
STATIC void		rdu_free();
STATIC void		rfesb_fbrelse();
STATIC rf_frtn_t	*rffr_alloc();
STATIC void		rfesb_pvn_write_done();
STATIC void		rf_savesigs();

#ifdef DEBUG
void			sndd_print();
#endif

/* imports */
extern void	dst_clean();
extern void	delay();

/* Gift templates. */
rf_gift_t	rf_daemon_gift	= {DAEMON_RD, 0};
rf_gift_t	rf_null_gift;

rcvd_t		*mountrd;		/* rd for mounts */
rcvd_t		*sigrd;			/* rd for signals */
STATIC rcvd_t  	*reserved_rd;		/* For critical allocations */
STATIC sndd_t  	*reserved_sd;		/* For critical allocations */

STATIC int		sd_nfree;	/* free send descriptor count */
STATIC ls_elt_t 	sd_freelist;	/* list of free sndds */
STATIC int		rd_nfree;	/* number of free receive descriptors */
STATIC rd_user_t	*rdu_freelist;	/* free rd_user structures */
STATIC rcvd_t  		*rd_freelist;	/* free recv desc link list */

/*
 * Create a send descriptor.  Only if canfail, returns ENOMEM for failure,
 * NULLING *sdpp.
 * Returns 0 for success, updating *sdpp with pointer to initialized sd.
 * NOTE:  sndd_create creates reserved_sd, that call must use canfail.
 *
 * Call with rf_comm_lock held.  Can drop and reaquire them.
 */
int
sndd_create(canfail, sdpp)
	int	canfail;
	sndd_t	**sdpp;
{
	register sndd_t		*retsndd;
	register ls_elt_t	*free_el = NULL;
#ifdef DEBUG
	extern caddr_t caller(), caller2();
#endif

try_again:
	ASSERT(MUTEX_HELD(&rf_comm_lock));
	/*
	 * When canfail, client requests don't take sndd that servers may
	 * need.  Servers only fail when there are no free sndds.
	 */
	if (canfail && (!sd_nfree || !RF_SERVER() &&
	    sd_nfree <= maxserve - rfsr_nservers)) {
		cmn_err(CE_NOTE, "sndd_create: not enough sndds\n");
		*sdpp = NULL;
		return (ENOMEM);
	}
	mutex_enter(&rf_disp_lock);
	if ((RF_SERVER() || sd_nfree > maxserve - rfsr_nservers) &&
	    (free_el = LS_REMQUE(&sd_freelist)) != NULL) {
		mutex_exit(&rf_disp_lock);
		retsndd = FREETOSD(free_el);
		ASSERT(!(retsndd->sd_stat & SDUSED));
		sd_nfree--;
	} else {
		mutex_exit(&rf_disp_lock);
		if (reserved_sd->sd_stat & SDLOCKED) {
			reserved_sd->sd_stat |= SDWANT;
			cv_wait(&reserved_sd->sd_stat_cv, &rf_comm_lock);
			goto try_again;
		}
		retsndd = reserved_sd;
		reserved_sd->sd_stat |= SDLOCKED;
	}
	LS_INIT(&retsndd->sd_free);
	mutex_init(&retsndd->sd_rw_lock, "sd_rw_lock", MUTEX_DEFAULT,
		    DEFAULT_WT);
	if (!LS_ISEMPTY(&retsndd->sd_hash)) {
		vnode_t	*vp;
		mutex_exit(&rf_comm_lock);
		mutex_enter(&rf_vfs_lock);
		mutex_enter(&rf_comm_lock);

		/*
		 * No possibility of blocking here, because the sndd is newly
		 * off the free list.  Therefore we don't have to retry.  We
		 * enter the lock to take care of ASSERTions.
		 */
		LS_REMOVE(&retsndd->sd_hash);
		mutex_exit(&rf_vfs_lock);
		mutex_enter(&retsndd->sd_rw_lock);
		vp = SDTOV(retsndd);
		if (vp->v_pages != NULL) {
			mutex_enter(&vp->v_lock);
			vp->v_count = 1;	/* paranoia */
			mutex_exit(&vp->v_lock);
			rfc_pageabort(retsndd, (off_t)0, (off_t)0);
			mutex_enter(&vp->v_lock);
			vp->v_count = 0;
			mutex_exit(&vp->v_lock);
		}
		mutex_exit(&retsndd->sd_rw_lock);
	}
	retsndd->sd_size = -1;
	retsndd->sd_stat = SDUSED;
	retsndd->sd_gift.gift_id = 0;
	retsndd->sd_gift.gift_gen = 0;
	retsndd->sd_mntid = -1;
#ifdef DEBUG
	retsndd->sd_caller = caller();
	retsndd->sd_caller2 = caller2();
#endif
	bzero((caddr_t)SDTOV(retsndd), sizeof (vnode_t));
	SDTOV(retsndd)->v_type = VNON;
	*sdpp = retsndd;
	return (0);
}

/*
 * Hash the denoted send descriptor to the associated rf_vfs for sndd caching.
 * Put on head of hash list, tail of free list.
 */
void
sndd_hash(sdp)
	sndd_t	*sdp;
{
	vnode_t	*vp = SDTOV(sdp);

	ASSERT(MUTEX_HELD(&rf_vfs_lock));
	ASSERT(MUTEX_HELD(&rf_comm_lock));
	ASSERT(sdp->sd_stat & SDUSED);
	ASSERT(LS_ISEMPTY(&sdp->sd_hash));
	ASSERT(LS_ISEMPTY(&sdp->sd_free));
	sdp->sd_stat &= ~SDUSED;
	sdp->sd_gift = rf_null_gift;
	dst_clean(sdp);
	LS_INS_AFTER(&VFTORF(vp->v_vfsp)->rfvfs_sdhash, &sdp->sd_hash);
	LS_INSQUE(&sd_freelist, &sdp->sd_free);
	sd_nfree++;
	if (dudebug & DB_SDHASH) {
		cmn_err(CE_CONT, "sndd_hash\n");
#ifdef DEBUG
		sndd_print(sdp, 1);
#endif
	}
}

/*
 * Remove the denoted send descriptor from hash and free lists.
 */
void
sndd_unhash(sdp)
	sndd_t	*sdp;
{
	ASSERT(MUTEX_HELD(&rf_vfs_lock));
	ASSERT(MUTEX_HELD(&rf_comm_lock));
#ifdef DEBUG
	mutex_enter(&SDTOV(sdp)->v_lock);
	ASSERT(SDTOV(sdp)->v_count == 0);
	mutex_exit(&SDTOV(sdp)->v_lock);
#endif
	ASSERT(!(sdp->sd_stat & SDUSED));
	ASSERT(!LS_ISEMPTY(&sdp->sd_hash));
	ASSERT(!LS_ISEMPTY(&sdp->sd_free));
	LS_REMOVE(&sdp->sd_hash);
	LS_REMOVE(&sdp->sd_free);
	sdp->sd_stat |= SDUSED;
	--sd_nfree;
	if (dudebug & DB_SDHASH) {
		cmn_err(CE_CONT, "sndd_unhash\n");
#ifdef DEBUG
		sndd_print(sdp, 1);
#endif
	}
}

/*
 * Return send descriptor to the (head of the) freelist, mark it unused.
 * Set *sdpp NULL.
 */
void
sndd_free(sdpp)
	sndd_t		**sdpp;
{
	register sndd_t	*sdp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	sdp = *sdpp;
	if (sdp) {
		ASSERT(sdp->sd_stat & SDUSED);
		ASSERT(LS_ISEMPTY(&sdp->sd_hash));
		ASSERT(LS_ISEMPTY(&sdp->sd_free));
		if (sdp->sd_stat & SDWANT) {
			cv_broadcast(&sdp->sd_stat_cv);
		}
		sdp->sd_stat = SDUNUSED;
		sdp->sd_gift = rf_null_gift;
		*sdpp = NULL;
		if (sdp != reserved_sd) {
			if (SDTOV(sdp)->v_pages != NULL) {
				mutex_enter(&sdp->sd_rw_lock);
				rfc_pageabort(sdp, (off_t)0, (off_t)0);
				mutex_exit(&sdp->sd_rw_lock);
			}
			dst_clean(sdp);
			LS_INS_AFTER(&sd_freelist, &sdp->sd_free);
			sd_nfree++;
		}
	}
}

ulong	rf_cantput;
ulong	rf_retrans;
int	rf_snd_delay = 1;

/*
 * Send a message.  Fill in the gift field in the message if there is a gift.
 *
 * Returns 0 for success, ENOLINK for failure.  bp is a dangling reference
 * after call to this function; message goes downstream if succesful, is
 * freed in failure cases.  retrans should be TRUE iff caller had duped
 * message, is now resending.
 */
int
rf_sndmsg(sd, bp, bytes, gift, retrans)
	register sndd_t		*sd;
	register mblk_t		*bp;
	size_t			bytes;
	rcvd_t			*gift;
	int			retrans;
{
	register rf_message_t	*msg;
	register rf_common_t	*cop;
	register gdp_t		*tgdp;
	queue_t			*rq;
	queue_t			*wq;
	proc_t			*p = ttoproc(curthread);

	rfc_info.rfci_snd_msg++;

	rq = sd->sd_queue;
	ASSERT(rq);
	tgdp = QPTOGP(rq);
	wq = WR(rq);
	if (retrans) {
		rf_retrans++;
		if (tgdp->hetero == ALL_CONV) {

			/*
			 * Need to decanonize headers to update time, etc. below
			 */

#ifdef DEBUG
			ASSERT(rf_mcfcanon(bp));
			ASSERT(rf_rhfcanon(bp, tgdp));
#else
			(void) rf_mcfcanon(bp);
			(void) rf_rhfcanon(bp, tgdp);
#endif
		}
	}

	/*
	 * Message allocation earlier set up header block write
	 * pointers.  Here we set up other write pointers as a service
	 * to callers.  Note that, as we set up messages on the send
	 * end, if any data is not piggybacked with headers, none will
	 * be.  On the receive end, however, no such assumption can be
	 * made, because transport providers may munge the message
	 * arbitrarily.
	 */

	if (!bp->b_cont) {

		/* Data is piggybacked in header block */

		ASSERT(bp->b_datap->db_lim - bp->b_datap->db_base >= bytes);

		bp->b_wptr = bp->b_rptr + bytes;
	} else {
		register mblk_t		*databp;
		register mblk_t		*predatabp;
		register size_t		sz;
		size_t			bpsz;
		dblk_t			*dp;

		predatabp = bp;
		databp = bp->b_cont;
		/* LINTED - stupid lint says bpsz is uninitialized */
		for (sz = bytes - (bp->b_wptr - bp->b_rptr);
		    sz; sz -= bpsz) {

			ASSERT(databp);	/* but may have extra mblks */
			dp = databp->b_datap;
			bpsz = MIN(sz, dp->db_lim - dp->db_base);
			databp->b_wptr = databp->b_rptr + bpsz;
			predatabp = databp;
			databp = predatabp->b_cont;
		}

		if (databp) {
			ASSERT(predatabp->b_cont == databp);
			freemsg(databp);
			predatabp->b_cont = NULL;
		}
	}

	cop = RF_COM(bp);
	if (tgdp->version >= RFS2DOT0 && cop->co_type == RF_REQ_MSG) {

		/* If 4.0 server, send time in every request. */

		rf_request_t *req = RF_REQ(bp);

		req->rq_sec = hrestime.tv_sec;
		req->rq_nsec = hrestime.tv_nsec;
	}

	/*
	 * Each message contains the sending process's pid, though
	 * it is unused in response messages.
	 */

	cop->co_pid = p->p_pid;

	msg = RF_MSG(bp);
	msg->m_dest = sd->sd_gift;
	msg->m_stat |= RF_VER1;
	msg->m_size = bytes;
	if (gift) {
		/* Well-defined ==> no lock */
#ifdef DEBUG
		mutex_enter(&rf_disp_lock);
		ASSERT(gift->rd_stat != RDUNUSED);
		mutex_exit(&rf_disp_lock);
#endif
		ASSERT(gift->rd_qtype == RDSPECIFIC ||
		    gift == mountrd || gift == sigrd ||
		    gift->rd_vp);

		msg->m_stat |= RF_GIFT;
		msg->m_gift.gift_id = gift - rcvd;
		mutex_enter(&rf_disp_lock);
		msg->m_gift.gift_gen = gift->rd_gen;
		mutex_exit(&rf_disp_lock);
	}

	/*
	 * Invalidate the rfcl_lookup_cache for all non-RFINACTIVE requests
	 * and for RFINACTIVE request messages for other vnodes.
	 */
	mutex_enter(&rf_comm_lock);
	if (cop->co_type == RF_REQ_MSG) {
		if ((cop->co_opcode != RFINACTIVE ||
		    SDTOV(sd) == rfcl_lookup_cache.lkc_vp) &&
		    rfcl_lookup_cache.lkc_crp) {
			crfree(rfcl_lookup_cache.lkc_crp);
			rfcl_lookup_cache.lkc_crp =  NULL;
		}
	}
	if (tgdp->hetero == ALL_CONV) {
		rf_hdrtcanon(bp, tgdp->version);
	}

	/*
	 * XXX - groan.  We should have a stream head here, but we don't.
	 * The delay-based solution is less incestuous with the streams
	 * framework, but the QWANTW one should be more efficient.
	 */
	if (rf_snd_delay) {
		while (!canput(wq)) {
			rf_cantput++;
			mutex_exit(&rf_comm_lock);
			delay(rf_snd_delay);
			mutex_enter(&rf_comm_lock);
		}
	} else {
		mutex_enter(QLOCK(wq));
		while (wq->q_flag & QFULL) {
			rf_cantput++;
			wq->q_flag |= QWANTW;
			mutex_exit(&rf_comm_lock);
			cv_wait(&wq->q_wait, QLOCK(wq));
			mutex_exit(QLOCK(wq));
			mutex_enter(&rf_comm_lock);
			mutex_enter(QLOCK(wq));
		}
		mutex_exit(QLOCK(wq));
	}

	mutex_enter(&rf_disp_lock);
	if (tgdp->constate != GDPCONNECT || sd->sd_stat & SDLINKDOWN) {
		mutex_exit(&rf_disp_lock);
		mutex_exit(&rf_comm_lock);
		rf_freemsg(bp);
		return (ENOLINK);
	}
	mutex_exit(&rf_disp_lock);

#ifdef DEBUG
	msg->filler0 = tgdp->outseq++;
#else
	tgdp->outseq++;
#endif
	putq(wq, bp);
	mutex_exit(&rf_comm_lock);
	return (0);
}

/*
 * Rcvmsg is called to wait for a response on the denoted rd.  It is
 * used by clients waiting after sending remote requests, and by servers
 * doing intermediate data movement.
 *
 * Returns 0, updating mblk out parameter for success.
 * For failure, returns ECOMM, setting out param to NULL.
 */
int
rf_rcvmsg(rcvdp, bufpp)
	rcvd_t		*rcvdp;
	mblk_t		**bufpp;
{
	klwp_id_t	lwp = ttolwp(curthread);
	k_sigset_t	sig;
	sigqueue_t	*sigqueue = NULL;
	char		cursig = 0;
	sigqueue_t	*curinfo = NULL;
	int		sigsent = FALSE;
	proc_t		*p = lwp->lwp_procp;
	int		error = 0;

	mutex_enter(&rf_comm_lock);
	mutex_enter(&rf_disp_lock);
	ASSERT(rcvdp->rd_qtype == RDSPECIFIC && RDTOSD(rcvdp));
	sigemptyset(&sig);
	*bufpp = NULL;

	/*
	 * We may be retrying an operation because of a NACK message.
	 * If so, we want to be able to signal the server during the retry,
	 * so turn off the bit that inhibits repeat sending of remote signals.
	 */

	for (;;) {

		/*
		 * Break out only when a message has arrived or we detect that
		 * our link is down.  Check both of these conditions after
		 * each return from sleep.
		 */
		if (!RCVDEMP(rcvdp)) {

			/*
			 * Found something on the rd.  Even if link is down,
			 * do this first to strip copyin responses, e.g.
			 */

			rfc_info.rfci_rcv_msg++;
			break;
		}
		if (rcvdp->rd_stat & RDLINKDOWN) {
			error = ECOMM;
			break;
		}

		mutex_exit(&rf_comm_lock);
		if (!cv_wait_sig(&rcvdp->rd_qslp_cv, &rf_disp_lock)) {

			/*
			 * We've got a signal. Hide it in preparation for
			 * going back to sleep.
			 *
			 * We send the signal to the server to let the
			 * remote side decide what is interruptible
			 * and what isn't.
			 */

			mutex_exit(&rf_disp_lock);
			rf_savesigs(&cursig, &curinfo, &sigqueue, &sig);

			if (!RF_SERVER() && !sigsent) {

				/*
				 * We haven't signalled the server yet, so send
				 * the signal.  If the signal message is not
				 * sent because the link is down, our rcvd will
				 * be marked LINKDOWN.  The above check on
				 * RDTOSD(rcvdp)  prevents calls to
				 * rfcl_signal()  for fumount and cache disable
				 * messages.
				 */

				rfcl_signal(RDTOSD(rcvdp));
				sigsent = TRUE;
			}
		} else {
			mutex_exit(&rf_disp_lock);
		}
		mutex_enter(&rf_comm_lock);
		mutex_enter(&rf_disp_lock);
	}

	mutex_exit(&rf_comm_lock);
	if (!error) {
		*bufpp = rf_dequeue(rcvdp);
		ASSERT(*bufpp);
	}
	mutex_exit(&rf_disp_lock);

	if (lwp->lwp_cursig) {
		rf_savesigs(&cursig, &curinfo, &sigqueue, &sig);
	}

	if (cursig) {

		/*
		 * Restore current signal context to be handled in return from
		 * trap.
		 */

		mutex_enter(&p->p_lock);
		lwp->lwp_cursig = cursig;
		lwp->lwp_curinfo = curinfo;
		mutex_exit(&p->p_lock);
	}

	if (!sigisempty(&sig)) {

		/*
		 * Preserve time-ordering by prepending saved pending context
		 * to new.
		 */

		p->p_sigqueue =
		    sigprepend(&p->p_sig, p->p_sigqueue, &sig, sigqueue);
	}

	return (error);
}

STATIC void
rf_savesigs(cursigp, curinfop, sigqp, ksigp)
	char		*cursigp;
	sigqueue_t	**curinfop;
	sigqueue_t	**sigqp;
	k_sigset_t	*ksigp;
{
	klwp_id_t	lwp = ttolwp(curthread);
	char		cursig = *cursigp;
	sigqueue_t	*curinfo = *curinfop;
	sigqueue_t	*sigqueue = *sigqp;
	proc_t		*p = lwp->lwp_procp;

	if (!cursig) {

		/*
		 * Remember the first current signal context
		 * to restore later.
		 */

		cursig = lwp->lwp_cursig;
		curinfo = lwp->lwp_curinfo;
	} else {

		/*
		 * Put subsequent current signal contexts into
		 * pending signal context.
		 */

		sigaddset(&p->p_sig, cursig);
		if (lwp->lwp_curinfo) {
			lwp->lwp_curinfo->sq_next = p->p_sigqueue;
			p->p_sigqueue = lwp->lwp_curinfo;
		}
	}

	/*
	 * Clear current signal context.  Save and clear
	 * pending signal context.
	 */

	lwp->lwp_cursig = 0;
	lwp->lwp_curinfo = NULL;
	if (!sigisempty(&p->p_sig)) {

		/*
		 * Preserve time-ordering by appending new
		 * pending context to that already saved.
		 */

		sigqueue = sigappend(ksigp, sigqueue,
		    &p->p_sig, p->p_sigqueue);
		sigemptyset(&p->p_sig);
		p->p_sigqueue = NULL;
	}

	*cursigp = cursig;
	*curinfop = curinfo;
	*sigqp = sigqueue;
}

int rfpull1;
int rfpull2;

/*
 * Make datasz bytes contiguous in message denoted by bp.  Message
 * must contain hdrsz bytes of headers.  Returns errno.
 * NOTE: can sleep.
 */
int
rf_pullupmsg(bp, hdrsz, datasz)
	register mblk_t		*bp;
	register size_t		hdrsz;
	register size_t		datasz;
{
	register mblk_t		*pullupbp;
	register mblk_t		*dup = NULL;
	register rf_message_t	*msg = RF_MSG(bp);
	register mblk_t		*pu_mp = NULL;

rfpull1++;
	if (msg->m_size != hdrsz + datasz) {

		/*
		 * Circuit manager guarantees that m_size == gdp_msgsize(bp).
		 */
		return (EPROTO);
	}
	if (!bp->b_cont) {

		/*
		 * Circuit manager checks and above check guarantee all
		 * data follows headers
		 */
		ASSERT(bp->b_wptr - bp->b_rptr == msg->m_size);
		return (0);
	}
	if (bp->b_wptr - bp->b_rptr == hdrsz) {

		/*
		 * All data is in continuation block(s).
		 */
		pullupbp = bp->b_cont;
	} else {

		/*
		 * Some data is in first block.
		 */
		ASSERT(bp->b_wptr - bp->b_rptr > hdrsz);

		while ((dup = dupb(bp)) == NULL) {
			delay(10);
		}
		/*
		 * Drop the data out of bp and put it into dup.  Then
		 * interpose dup between bp and b_cont.
		 */
		dup->b_rptr += hdrsz;
		bp->b_wptr = dup->b_rptr;
		dup->b_cont = bp->b_cont;
		bp->b_cont = dup;

		pullupbp = dup;
	}

	while ((pu_mp = msgpullup(pullupbp, (int)datasz)) == NULL &&
	    strwaitbuf((int)datasz, BPRI_MED)) {
			delay(100);
	}
	freemsg(pullupbp);	/* free the dup (not pulled up version	*/
	bp->b_cont = pu_mp;	/* point to pulled up version		*/
	return (0);
}

/*
 * Allocate message blocks with hdrsz bytes for RFS headers, datasz
 * bytes for data.  (Either hdrsz or datasz can be 0).  Headers are
 * guaranteed to be contiguous.  If base is non-NULL, then frtnp must
 * also be non-NULL, and datasz nonzero, and we will esballoc a message
 * block to cover the denoted space, passing in frtnp.  If data space
 * is not externally supplied, it will either piggybacked in header
 * buffer (if any) after headers, or reachable through b_cont.  If data
 * space is externally supplied, it will be reachable through header
 * buffer (if any) b_cont.
 *
 * Returns errno for failure.
 */
#define	PIGGYBACKSZ	PAGESIZE
int
rf_allocmsg(hdrsz, datasz, bpri, canfail, base, frp, bpp)
	size_t	hdrsz;
	size_t	datasz;
	uint	bpri;
	int	canfail;
	caddr_t	base;
	frtn_t	*frp;
	mblk_t	**bpp;
{
	mblk_t	*hmp = NULL;
	mblk_t	*dmp;
	size_t	totalsz;
	int	error = 0;

	ASSERT(hdrsz || datasz);
	ASSERT(!base == !frp);
	ASSERT(!base || base && datasz);

	*bpp = NULL;
	totalsz = hdrsz + datasz;

	if (!base && totalsz <= PIGGYBACKSZ) {
		if ((error = rf_allocb(totalsz, bpri, canfail, NULLCADDR,
		    NULLFRP, &hmp)) != 0)	{
			return (error);
		}
		*bpp = hmp;
		if (hdrsz) {
			hmp->b_wptr = hmp->b_rptr + hdrsz;
			bzero((caddr_t)hmp->b_rptr, hdrsz);
		}
		return (0);
	}

	if (hdrsz) {
		if ((error = rf_allocb(hdrsz, bpri, canfail, NULLCADDR,
		    NULLFRP, &hmp)) != 0)	{
			return (error);
		}
		*bpp = hmp;
		hmp->b_wptr = hmp->b_rptr + hdrsz;
		bzero((caddr_t)hmp->b_rptr, hdrsz);
	}

	if (datasz) {
		if ((error = rf_allocb(datasz, bpri, canfail, base, frp, &dmp))
		    != 0) {
			if (hmp) {
				*bpp = NULL;
				rf_freeb(hmp);
			}
			return (error);
		}
		if (hmp) {
			hmp->b_cont = dmp;
		} else {
			*bpp = dmp;
		}
	}
	return (0);
}

void
rf_freemsg(bp)
	mblk_t	*bp;
{
	if (bp) {
		ASSERT(bp->b_next == bp->b_prev);
		ASSERT(bp->b_next == bp || bp->b_next == NULL);
		bp->b_next = bp->b_prev = NULL;
		freemsg(bp);
	}
}

/*
 * Data is either piggybacked with headers or begins in the next message
 * block.  Yields NULL if no data part.
 */
caddr_t
rf_msgdata(bp, hdrsz)
	register mblk_t	*bp;
	register size_t	hdrsz;
{
	register unchar	*endhdr;
	register unchar	*wptr;

	/* The write pointer may or may not have been updated to cover data. */

	endhdr = bp->b_rptr + hdrsz;
	wptr = bp->b_wptr;

	if (endhdr == wptr) {
		register mblk_t	*contbp;

		/*
		 * Write pointer covers only headers; try continuation message.
		 */
		if ((contbp = bp->b_cont) != NULL)
			return ((caddr_t)contbp->b_rptr);
		if ((bp->b_datap->db_lim - wptr) > 0)
			return ((caddr_t) wptr);
		return (NULL);

	} else {
		/*
		 * Write pointer covers headers and data.
		 */
		ASSERT(endhdr < wptr);
		return ((caddr_t)endhdr);
	}
}

/*
 * Convert *giftp to denoted rd, or NULL if *giftp is invalid.  vcver
 * is the RFS version number of the virtual circuit over which the
 * gift was given.
 */
rcvd_t	*
rf_gifttord(giftp, vcver)
	rf_gift_t	*giftp;
	int		vcver;
{
	long		id;
	long		gen;
	rcvd_t		*rd;

	id = giftp->gift_id;
	gen = giftp->gift_gen;

	ASSERT(MUTEX_HELD(&rf_disp_lock));
	if (id < 0 || id >= nrcvd) {
		return (NULL);
	}
	/*
	 * It is tempting to depend on the implementation of the old
	 * protocol, where gens (connids in those days) are set
	 * but unused, but we really have to trust old hosts more
	 * than we would like.
	 */
	rd = rcvd + id;
	if (vcver >= RFS2DOT0 && rd->rd_gen != gen || rd->rd_stat == RDUNUSED) {
		rd = NULL;
	}
	return (rd);
}

/*
 * Convert *giftp to a vp, or NULL if *giftp does not denote a receive
 * descriptor with a vp.  vcver is the RFS version number of the virtual
 * circuit over which the gift was given.
 */
vnode_t	*
rf_gifttovp(giftp, vcver)
	rf_gift_t	*giftp;
	int		vcver;
{
	rcvd_t		*rd;
	vnode_t		*res;

	/*
	 * We don't worry about distinguished rds (e.g. DAEMON_RD) and their
	 * vps, because those vps are always NULL.
	 */

	mutex_enter(&rf_disp_lock);
	res = ((rd = rf_gifttord(giftp, vcver)) == NULL ? NULL : rd->rd_vp);
	mutex_exit(&rf_disp_lock);
	return (res);
}

/*
 * Allocate and intialize iovecs and uio_iovcnt, uio_iov, and uio_resid
 * describing data in message starting in bp.  Assumes bp contains only
 * data, no headers.  rf_maxkmem isn't checked because the allocation here
 * is transitory.
 *
 * Caller must remember uio_iovec and uio_iovcnt, and RF_IOV_FREE the iovec.
 */
void
rf_iov_alloc(uiop, bp)
	register uio_t		*uiop;
	register mblk_t		*bp;
{
	register iovec_t	*iovp;
	register int		niov;
	register mblk_t		*databp;

	uiop->uio_resid = 0;

	niov = 0;
	for (databp = bp; databp; databp = databp->b_cont) {
		niov++;
	}

	iovp = (iovec_t *)kmem_alloc(niov * sizeof (iovec_t), KM_SLEEP);
	uiop->uio_iov = iovp;
	uiop->uio_iovcnt = niov;

	for (databp = bp; databp; databp = databp->b_cont, iovp++) {
		iovp->iov_base = (caddr_t)databp->b_rptr;
		uiop->uio_resid +=
		    (iovp->iov_len = databp->b_wptr - databp->b_rptr);
		ASSERT(iovp <= uiop->uio_iov + (niov - 1) * sizeof (iovec_t));
	}
	return;
}

/*
 * Drop nbytes out of bp.  Return balance or NULL if nbytes >= content of bp.
 */
mblk_t *
rf_dropbytes(bp, nbytes)
	register mblk_t	*bp;
	register size_t	nbytes;
{
	register size_t	bsize;
	register mblk_t	*contbp;

	while (nbytes && bp) {
		bsize =	bp->b_wptr - bp->b_rptr;
		if (bsize > nbytes) {
			bp->b_rptr += nbytes;
			break;
		} else {
			contbp = bp->b_cont;
			bp->b_cont = NULL;
			rf_freeb(bp);
			bp = contbp;
			nbytes -= bsize;
		}
	}
	return (bp);
}

/*
 * Return reference to an initialized rf_frtn structure. Can sleep.
 *	work.rfaw_func	== func
 *	work.rfaw_farg	== farg
 * rf_maxkmem isn't checked because the allocation here is transitory.
 */
rf_frtn_t *
rffr_alloc(func, farg)
	void			(*func)();
	caddr_t			farg;
{
	register rf_frtn_t	*frp;

	frp = (rf_frtn_t *)kmem_alloc(sizeof (rf_frtn_t), KM_SLEEP);
	LS_INIT(&frp->work.rfaw_elt);
	frp->work.rfaw_func = func;
	frp->work.rfaw_farg = farg;
	frp->frtn.free_func = (void (*)())rfa_workenq;
	frp->frtn.free_arg = (caddr_t)&frp->work.rfaw_elt;
	return (frp);
}

/*
 * Return a pointer to an esballoc-ed streams message block holding
 * a reference to len bytes of locked kernel virtual addresses
 * for file offset off.  The message is set up to free the pages
 * when it is freed.  If hdrsz is 0, no header part will be allocated.
 *
 * off + len is not allowed to cross a MAXBSIZE boundary.  Can sleep.
 */
int
rfesb_fbread(vp, off, len, rw, hdrsz, pri, canfail, bpp)
	vnode_t		*vp;
	off_t		off;
	size_t		len;
	enum seg_rw	rw;
	size_t		hdrsz;
	uint		pri;
	int		canfail;
	mblk_t		**bpp;
{
	/* We optimize for the single-page case, avoiding fbread overhead. */

	struct fbuf	*fbp = (struct fbuf *)NULL;
	rf_frtn_t	*rfrp;
	int		error;
	rf_fba_t	*rfbap;

	*bpp = NULL;
	if ((error = fbread(vp, off, len, rw, &fbp)) != 0) {
		ASSERT(!fbp);
		return (error);
	}
	rfrp = rffr_alloc(rfesb_fbrelse, kmem_alloc(sizeof (rf_fba_t),
			    KM_SLEEP));
	rfbap = (rf_fba_t *)rfrp->work.rfaw_farg;
	rfbap->fbp = fbp;
	rfbap->rw = rw;
	error = rf_allocmsg(hdrsz, len, pri, canfail, fbp->fb_addr,
			    &rfrp->frtn, bpp);
	ASSERT(!error != !*bpp);
	if (error) {
		rfesb_fbrelse(&rfrp->work);
	}
	return (error);
}

/* Destroys *wp. */
STATIC void
rfesb_fbrelse(wp)
	rfa_work_t 		*wp;
{
	register rf_fba_t	*rfbap = (rf_fba_t *)wp->rfaw_farg;

	fbrelse(rfbap->fbp, rfbap->rw);
	kmem_free((caddr_t)rfbap, sizeof (rf_fba_t));
	RFFR_FREE(WTOFR(wp));
}

/*
 * Return a pointer to an esballoc-ed streams message block covering
 * the addresses [bufp->b_un.b_addr + off .. bufp->b_un.b_addr + off + len).
 * The message is set up to free the pages when it is freed.  If hdrsz is
 * 0, no header part will be allocated.
 */

int
rfesb_pageio_setup(bufp, hdrsz, off, len, pri, canfail, bpp)
	buf_t	*bufp;
	size_t	hdrsz;
	off_t	off;
	size_t	len;
	uint	pri;
	int	canfail;
	mblk_t	**bpp;
{
	rf_frtn_t	*rfrp;
	int		error;

	ASSERT(bufp->b_flags & (B_ASYNC | B_REMAPPED | B_WRITE));
	rfrp = rffr_alloc(rfesb_pvn_write_done, (caddr_t)bufp);
	error = rf_allocmsg(hdrsz, len, pri, canfail, bufp->b_un.b_addr + off,
	    &rfrp->frtn, bpp);
	ASSERT(!error != !*bpp);
	if (error) {
		RFFR_FREE(rfrp);
	}
	return (error);
}

STATIC void
rfesb_pvn_write_done(wp)
	rfa_work_t	*wp;
{
	ASSERT(((buf_t *)wp->rfaw_farg)->b_flags &
	    (B_ASYNC | B_REMAPPED | B_WRITE));
	pvn_write_done(((buf_t *)wp->rfaw_farg)->b_pages,
	    ((buf_t *)wp->rfaw_farg)->b_flags);
	pageio_done((buf_t *)wp->rfaw_farg);
	RFFR_FREE(WTOFR(wp));
}

/*
 * Allocate a message block of size bytes.  If base is non-NULL, so
 * must be frp, and we then use esballoc to cover the denoted storage.
 * Returns errno for failure.
 */
int
rf_allocb(size, bpri, canfail, base, frp, bpp)
	size_t	size;
	uint	bpri;
	int	canfail;
	caddr_t	base;
	frtn_t	*frp;
	mblk_t	**bpp;
{
	mblk_t	*bp = NULL;
	int	error = 0;
	int	waitsize;

	ASSERT(!base == !frp);

	for (;;) {
		if (!base) {
			if ((bp = allocb((int)size, bpri)) != NULL) {
				break;
			}
			waitsize = size;
		} else {
			if ((bp = esballoca((unchar *)base, size, bpri, frp))
			    != NULL) {
				break;
			}
			waitsize = 0;
		}
		if (strwaitbuf(waitsize, (int)bpri)) {
			if (canfail) {
				error = ENOMEM;
				break;
			}
			delay(100);
		}
	}
	*bpp = bp;
	return (error);
}

void
rf_freeb(bp)
	mblk_t	*bp;
{
	if (bp) {
		ASSERT(bp->b_next == bp->b_prev);
		ASSERT(bp->b_next == bp || bp->b_next == NULL);
		bp->b_next = bp->b_prev = NULL;
		freeb(bp);
	}
}

/* Create a receive descriptor, putting value in *rdpp.
 * Usually returns 0.  Only if canfail and no more rcvds, returns ENOMEM,
 * NULLing *rdpp.
 * NOTE:  rcvd_create creates reserved_rd.  That call must use canfail.
 * Must be called with rf_comm_lock held, can release and reacquire.
 */
int
rcvd_create(canfail, type, rdpp)
	register int canfail;
	register int type;
	register rcvd_t **rdpp;
{
	register rcvd_t *rdp;	/*  return value of the function  */

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	mutex_enter(&rf_disp_lock);
	while (!(rdp = rd_freelist)) {
		if (canfail) {
			mutex_exit(&rf_disp_lock);
			*rdpp = NULL;
			cmn_err(CE_CONT, "rcvd_create: not enough rcvds\n");
			return (ENOMEM);
		} else if (!(reserved_rd->rd_stat & RDLOCKED)) {
			rdp = reserved_rd;
			rdp->rd_stat |= RDLOCKED;
			break;
		}
		cv_wait(&reserved_rd_cv, &rf_disp_lock);
	}
	rdp->rd_stat = RDUSED;
	mutex_exit(&rf_disp_lock);
	if (rdp != reserved_rd) {
		mutex_enter(&rf_disp_lock);
		rd_freelist = rdp->rd_next;
		rdp->rd_next = NULL;
		mutex_exit(&rf_disp_lock);
		rd_nfree--;
	}
	/* No lock needed for dispatch stuff. */
	rdp->rd_qcnt = 0;
	rdp->rd_vp = NULL;
	rdp->rd_refcnt = 1;
	rdp->rd_qtype = type;
	rdp->rd_user_list = NULL;
	LS_INIT(&rdp->rd_rcvdq);
	rdp->rd_mtime = 0;
	if (type == RDSPECIFIC) {
		rdp->rd_un.rdun_sdp = NULL;
	} else {
		rdp->rd_un.rdun_vp = NULL;
	}
	*rdpp = rdp;
	return (0);
}

/*
 * Give up nrefs references to the denoted receive descriptor, freeing it and
 * NULLing *rdpp when it becomes unused.  rdupp is non-NULL iff there is an
 * rd_user structure associated with the references, in which case the
 * references are also removed from the rd_user structure, Which can be freed,
 * NULLING *rdupp.
 *
 * NOTE:  callers giving up references to the attached vnode should
 * do so AFTER the call here.
 */
void
rcvd_delete(rdpp, rdupp, nrefs, crp)
	rcvd_t		**rdpp;
	rd_user_t	**rdupp;
	unsigned	nrefs;
	register cred_t	*crp;
{
	register rcvd_t	*rdp = *rdpp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	ASSERT(rdp);
#ifdef DEBUG
	mutex_enter(&rf_disp_lock);
	ASSERT(rdp->rd_stat != RDUNUSED);
	mutex_exit(&rf_disp_lock);
#endif
	if (rdupp) {
		/*
		 * Otherwise no rduser structure associated with
		 * the reference.
		 */
		rdu_del(rdp, rdupp, nrefs, crp);
	}
	if (!(rdp->rd_refcnt -= nrefs)) {
		rcvd_free(rdpp);
	}
}

/*
 * Return receive descriptor to the freelist.
 * NULL *rdpp;
 */
void
rcvd_free(rdpp)
	rcvd_t		**rdpp;
{
	register rcvd_t	*rdp = *rdpp;
	mblk_t		*straybp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (rdp) {
		mutex_enter(&rf_disp_lock);
		ASSERT(rdp->rd_stat != RDUNUSED);
		rdp->rd_gen++;
		mutex_exit(&rf_disp_lock);

		/* Take care of races with rf_deliver */

		mutex_enter(&rf_disp_lock);
		while ((straybp = rf_dequeue(rdp)) != NULL) {
			rfd_stray(straybp);
		}
		if (rdp->rd_qtype == RDGENERAL && rdp->rd_vp) {
			VN_RELE(rdp->rd_vp);
			rdp->rd_vp = NULL;
		}
		rdp->rd_stat = RDUNUSED;
		rdp->rd_user_list = NULL;
		if (rdp == reserved_rd) {
			cv_broadcast(&reserved_rd_cv);
		} else {
			rd_nfree++;
			rdp->rd_next = rd_freelist;
			rd_freelist = rdp;
		}
		*rdpp = NULL;
		mutex_exit(&rf_disp_lock);
	}
}

/*
 * Post signals in rp received on virtual circuit version vcver against p.
 */
void
rf_postrpsigs(rp, vcver, p)
	register rf_response_t	*rp;
	int			vcver;
	register proc_t		*p;
{
	k_sigset_t		ksig;
	register int		sig;

	rf_getrpsigs(rp, vcver, &ksig);
	for (sig = 1; sigismember(&fillset, sig); sig++) {
		if (sigismember(&ksig, sig)) {
			psignal(p, sig);
			sigdelset(&ksig, sig);
		}
	}
}

/*
 * Delete sig and associated data structures from context of p.
 */
void
rf_delsig(p, sig)
	struct proc	*p;
	int		sig;
{
	klwp_id_t	lwp = proctolwp(p);

	if (lwp->lwp_cursig == sig) {
		lwp->lwp_cursig = 0;
		if (lwp->lwp_curinfo) {
			ASSERT(lwp->lwp_curinfo->sq_info.si_signo == sig);
			kmem_free((caddr_t)lwp->lwp_curinfo,
				sizeof (*lwp->lwp_curinfo));
			lwp->lwp_curinfo = NULL;
		}
	}
	mutex_enter(&p->p_lock);
	sigdelset(&p->p_sig, sig);
	sigdelq(p, NULL, sig);	/* use NULL as 2nd arg instead of p */
	mutex_exit(&p->p_lock);
}

#ifdef DEBUG
int
rdu_match(rdup, sysid, mntid)
	register rd_user_t	*rdup;
	sysid_t			sysid;
	long			mntid;
{
	sysid_t			rusysid;
	long			rumntid;
	queue_t			*ruqp;
	gdp_t			*rugdpp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	ASSERT(rdup);
	ruqp = rdup->ru_queue;
	rugdpp = QPTOGP(ruqp);
	rusysid = rugdpp->sysid;
	rumntid = rdup->ru_srmntid;
	return (rusysid == sysid && rumntid == mntid);
}
#endif

/* rd denotes a gift of the resource in the srmount structure identified
 * by the sysid and mntid.
 * Return an rd_user structure to keep track of it, or NULL if unable to
 * allocate an rd_user structure.
 */
rd_user_t *
rdu_get(rd, sysid, mntid, qp)
	register rcvd_t *rd;
	sysid_t sysid;
	register long mntid;
	register queue_t *qp;
{
	register rd_user_t *rduptr;


	ASSERT(MUTEX_HELD(&rf_comm_lock));
	/*
	 * If we've already given this rd to the same client, use the
	 * same rd_user structure, incrementing the reference count.
	 * Otherwise point rd at new structure and initialize it.
	 */
	if ((rduptr = rdu_find(rd, sysid, mntid, (rd_user_t **)NULL))
	    != NULL) {
		/* got one in use */
		rduptr->ru_vcount++;
		ASSERT(rduptr->ru_queue == qp);
		return (rduptr);
	} else {
		if ((rduptr = rdu_freelist) == NULL) {
			cmn_err(CE_CONT, "rdu_get:  Out of rd_user space\n");
			return (NULL);
		} else {
			rduptr->ru_srmntid = mntid;
			rduptr->ru_vcount = 1;
			rduptr->ru_queue = qp;
			rduptr->ru_frwcnt = 0;
			rduptr->ru_frcnt = 0;
			rduptr->ru_fwcnt = 0;
			rduptr->ru_flag = 0;
			rdu_freelist = rdu_freelist->ru_next;
			rduptr->ru_next = NULL;
			if (!rd->rd_user_list) {
				rd->rd_user_list = rduptr;
			} else {
				rd_user_t *pred;

				for (pred = rd->rd_user_list;
				    pred->ru_next;
				    pred = pred->ru_next) {
					;
				}
				pred->ru_next = rduptr;
			}
		}
	}
	return (rduptr);
}

/*
 * Free  rd_user structure, NULL *rdupp.
 */
STATIC void
rdu_free(rdupp)
	rd_user_t		**rdupp;
{
	register rd_user_t	*rdup = *rdupp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	rdup->ru_gen++;
	rdup->ru_next = rdu_freelist;
	rdu_freelist = rdup;
	*rdupp = NULL;
}

/*
 * rdu_find() returns a pointer to the rduser structure corresponding
 * to the given rd, sysid and mntid, or NULL if no such structure
 * was found. If prev_rdupp is not NULL, the previous rduser structure
 * (in the list) is returned in that parameter.
 */
rd_user_t *
rdu_find(rd, sysid, mntid, prev_rdupp)
	register rcvd_t	*rd;
	register sysid_t sysid;
	register long mntid;
	rd_user_t **prev_rdupp;
{
	rd_user_t *match_rdup;
	rd_user_t *pred_rdup = NULL;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	match_rdup = rd->rd_user_list;
	while (match_rdup) {
		if (rdu_match(match_rdup, sysid, mntid)) {
			break;
		}
		pred_rdup = match_rdup;
		match_rdup = match_rdup->ru_next;
	}
	if (match_rdup && prev_rdupp) {
		*prev_rdupp = pred_rdup;
	}
	return (match_rdup);
}

/*
 * rdu_open() increments file, read and write counts for the given rd,
 * sysid, mntid, and fmode.
 */
void
rdu_open(rd, sysid, mntid, fmode)
	register rcvd_t		*rd;
	register sysid_t	sysid;
	register long		mntid;
	register int		fmode;
{
	rd_user_t		*rdup;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (!(rdup = rdu_find(rd, sysid, mntid, (rd_user_t **)NULL))) {
		return;	/* error? */
	}
	if ((fmode & (FREAD | FWRITE)) == (FREAD | FWRITE)) {
		rdup->ru_frwcnt++;
	} else if (fmode & FREAD) {
		rdup->ru_frcnt++;
	} else {
		rdup->ru_fwcnt++;
	}
}

/*
 * A client is giving up nrefs references to this RD through rdup.  If
 * rdup->ru_vcount goes to zero, free the structure.
 */
void
rdu_del(rdp, rdupp, nrefs, crp)
	register rcvd_t		*rdp;
	rd_user_t		**rdupp;
	register unsigned	nrefs;
	register cred_t		*crp;
{
	register rd_user_t	*rdup = *rdupp;
	rd_user_t		*current, **prev;
	vnode_t			*vp = rdp->rd_vp;
	char			node[MAXDNAME];

	ASSERT(MUTEX_HELD(&rf_comm_lock));

	if ((rdup->ru_vcount -= nrefs) > 0) {
		return;
	}

	/*
	 * Undo any outstanding opens.
	 * XXX This is one of the places where we are likely to block
	 * holding rf_comm_lock, requiring it not be a pure spin lock.
	 * To fix this would be a fair amount of work, comparable to
	 * making the communications data structures more reasonable
	 * in general for multithreading.
	 */

	(void) strcpy(node, QPTOGP(rdup->ru_queue)->token.t_uname);

	while (rdup->ru_frwcnt) {
		rdup->ru_frwcnt--;
		VOP_CLOSE(vp, FWRITE | FREAD, 1, (offset_t)0, crp);
	}
	while (rdup->ru_frcnt) {
		rdup->ru_frcnt--;
		VOP_CLOSE(vp, FREAD, 1, (offset_t)0, crp);
	}
	while (rdup->ru_fwcnt) {
		rdup->ru_fwcnt--;
		VOP_CLOSE(vp, FWRITE, 1, (offset_t)0, crp);
	}

	/* Remove any remaining mappings. */

	if (!LS_ISEMPTY(&rdup->ru_mapdlist)) {
		rfm_empty(rdup, vp, node);
	}
	for (prev = &rdp->rd_user_list, current = rdp->rd_user_list;
	    current; prev = &current->ru_next, current = current->ru_next) {
		if (current == rdup) {
			break;
		}
	}
	ASSERT(current == rdup);
	*prev = current->ru_next;
	rdu_free(rdupp);
}

/* Returns 1 if modes are allowed, 0 otherwise. */
int
rdu_modecheck(rdup, mode)
	register rd_user_t	*rdup;
	register int		mode;
{
	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (!rdup->ru_frcnt && !rdup->ru_fwcnt && !rdup->ru_frwcnt) {
		return (0);
	}
	if (mode & FREAD && !rdup->ru_frcnt && !rdup->ru_frwcnt) {
		return (0);
	}
	if (mode & FWRITE && !rdup->ru_fwcnt && !rdup->ru_frwcnt) {
		return (0);
	}
	return (1);
}

/*
 * For all rd_user structures on vrdp->rdu_list, call func(rdup, arg)
 * holding rf_comm_lock.  func may drop and reacquire the lock.  This
 * routine works hard to keep walking the list even though it may
 * shift.  Call with rf_comm_lock held.
 */
void
rdu_walk(vrdp, func, arg)
	rcvd_t	*vrdp;
	void	(*func)();
	caddr_t	arg;
{
	rd_user_t	*rdup;
	rd_user_t	*rdup_next;
	int		rdgen;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	mutex_enter(&rf_disp_lock);
	rdgen = vrdp->rd_gen;
	mutex_exit(&rf_disp_lock);

	/*
	 * rdgen tells us if rd has been deallocated, wouldn't work if
	 * rcvds were kmem_allocked.
	 */
restart:
	mutex_enter(&rf_disp_lock);
	if (vrdp->rd_gen == rdgen && vrdp->rd_vp) {

		mutex_exit(&rf_disp_lock);

		/*
		 * We allow the list to change under us.  rugen tells
		 * us if rdup_next was deallocated, wouldn't work if
		 * rd_users were kmem_allocked.
		 */

		/* Skip rd_users already processed. */

		rdup = vrdp->rd_user_list;
		while (rdup && rdup->ru_flag & RU_DONE) {
			rdup = rdup->ru_next;
		}

		/* Send messages on unprocessed rd_users. */

		while (rdup) {
			int	rugen;

			rdup_next = rdup->ru_next;
			if (rdup_next) {
				rugen = rdup_next->ru_gen;
			}
			rdup->ru_flag |= RU_DONE;
			(*func)(rdup, arg);
			ASSERT(MUTEX_HELD(&rf_comm_lock));
			if (rdup_next && rdup_next->ru_gen != rugen) {
				/* rdup_next was deallocated. */
				goto restart;
			}
			rdup = rdup_next;
		}

		/* Entire list was processed.  Now clean up. */

		mutex_enter(&rf_disp_lock);
		if (vrdp->rd_gen == rdgen) {
			mutex_exit(&rf_disp_lock);
			for (rdup = vrdp->rd_user_list; rdup;
			    rdup = rdup->ru_next) {
				rdup->ru_flag &= ~RU_DONE;
			}
		} else {
			mutex_exit(&rf_disp_lock);
		}
	} else {
		mutex_exit(&rf_disp_lock);
	}
}

/*
 * In SVR4.0, vattr and rfattr have the same members though (for how long?) the,
 * rfattr is all longs.
 */
void
vtorf_attr(rap, vap)
	rf_attr_t	*rap;
	vattr_t		*vap;
{
	rap->rfa_mask = vap->va_mask;
	rap->rfa_type = vap->va_type;
	rap->rfa_mode = vap->va_mode;
	rap->rfa_uid = vap->va_uid;
	rap->rfa_gid = vap->va_gid;
	rap->rfa_fsid = vap->va_fsid;
	rap->rfa_nodeid = vap->va_nodeid;
	rap->rfa_nlink = vap->va_nlink;
	rap->rfa_size = vap->va_size;
	rap->rfa_atime = vap->va_atime;
	rap->rfa_mtime = vap->va_mtime;
	rap->rfa_ctime = vap->va_ctime;
	rap->rfa_rdev = vap->va_rdev;
	rap->rfa_blksize = vap->va_blksize;
	rap->rfa_nblocks = vap->va_nblocks;
}

void
rftov_attr(vap, rap)
	vattr_t		*vap;
	rf_attr_t	*rap;
{
	vap->va_mask = rap->rfa_mask;
	vap->va_type = rap->rfa_type;
	vap->va_mode = rap->rfa_mode;
	vap->va_uid = rap->rfa_uid;
	vap->va_gid = rap->rfa_gid;
	vap->va_fsid = rap->rfa_fsid;
	vap->va_nodeid = rap->rfa_nodeid;
	vap->va_nlink = rap->rfa_nlink;
	vap->va_size = rap->rfa_size;
	vap->va_atime = rap->rfa_atime;
	vap->va_mtime = rap->rfa_mtime;
	vap->va_ctime = rap->rfa_ctime;
	vap->va_rdev = rap->rfa_rdev;
	vap->va_blksize = rap->rfa_blksize;
	vap->va_nblocks = rap->rfa_nblocks;
	vap->va_vcode = 0;
}

/*
 * Given a vnode pointer, yield a pointer to a receive descriptor representing
 * a remote reference to that vnode, or NULL if there is no such rd.
 */
rcvd_t *
vtord(vp)
	register vnode_t	*vp;
{
	/*
	 * TO DO:  We MUST sort rcvds and avoid the linear search.
	 */
	register rcvd_t		*rdp;
	register rcvd_t		*endrdp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	rdp = rcvd;
	endrdp = rcvd + nrcvd;
	mutex_enter(&rf_disp_lock);
	while (rdp < endrdp) {
		if (rdp->rd_stat & RDUSED && rdp->rd_qtype & RDGENERAL &&
		    rdp->rd_vp == vp) {
			mutex_exit(&rf_disp_lock);
			return (rdp);
		}
		rdp++;
	}
	mutex_exit(&rf_disp_lock);
	return (NULL);
}

/*
 * Dequeue an mblk from the denoted rcvd.  If the rcvd is RDGENERAL and is then
 * empty, remove it from the server work list.
 * Runs at streams priority.
 * Returns the mblk from the queue, possibly NULL.
 * Must be called with rf_comm_lock held, can drop and reacquire.
 */
mblk_t *
rf_dequeue(rd)
	register rcvd_t	*rd;
{
	mblk_t		*result;

	ASSERT(MUTEX_HELD(&rf_disp_lock));
	result = (mblk_t *)LS_REMQUE(&rd->rd_rcvdq);
	if (result) {
		rd->rd_qcnt--;
	}
	if (RCVDEMP(rd) && rd->rd_qtype & RDGENERAL) {
		/*
		 * If general rcvd is empty, remove it from servers' work list.
		 */
		rfsr_rmmsg(rd);
	}
	return (result);
}

/* Initialize the communications data structures;
 * mostly list setup, also some well-known RD & SD setup
 */
int
rf_comminit()
{
	register sndd_t *tmp;
	register rcvd_t *rd;
	rcvd_t		*tmprdp;
	register int	nrd;

	if (!sndd || !rcvd || !gdp || !rd_user)
		return (ENOMEM);
	if (nsndd <= maxserve) {
		maxserve = nsndd - 1;
		cmn_err(CE_WARN,
		    "maxserve changed to %d - not enough send descriptors\n",
		    maxserve);
	}
	for (nrd = 0; nrd < nrduser - 1; nrd++) {
		LS_INIT(&rd_user[nrd].ru_mapdlist);
		rd_user[nrd].ru_next = &rd_user[nrd+1];
	}
	if (nrduser >= 1) {
		rd_user[nrduser - 1].ru_next = NULL;
		rdu_freelist = rd_user;
	} else {
		rdu_freelist = NULL;
	}
	if (maxserve < minserve) {
		minserve = maxserve;
		cmn_err(CE_WARN,
		    "minserve changed to %d  (maxserve)\n", minserve);
	}

	LS_INIT(&sd_freelist);
	{
		register sndd_t *endsndd = sndd + nsndd;

		for (tmp = sndd; tmp  < endsndd; tmp++) {
			tmp->sd_stat = SDUNUSED;
			LS_INIT(&tmp->sd_free);
			LS_INIT(&tmp->sd_hash);
			LS_INS_AFTER(&sd_freelist, &tmp->sd_free);
		}
	}
	sd_nfree = nsndd;
	{
		register rcvd_t *endrcvd = rcvd + nrcvd;

		for (rd = rcvd; rd < endrcvd; rd++) {
			rd->rd_stat = RDUNUSED;
			rd->rd_gen = 0;
			rd->rd_next = rd + 1;
		}
	}
	rcvd[nrcvd - 1].rd_next = NULL;
	rd_freelist = rcvd;
	rd_nfree = nrcvd;

	/*
	 * Create well-known RDs & SDs.  Since we are called out rfsys_start,
	 * we lock only to satisfy assertions.
	 */
	mutex_enter(&rf_comm_lock);
	(void) rcvd_create(TRUE, RDGENERAL, &mountrd);
	(void) rcvd_create(TRUE, RDGENERAL, &sigrd); /* signals */
	(void) rcvd_create(TRUE, RDSPECIFIC, &rf_daemon_rd);  /* rf_daemon */

	/*
	 * Use a tmp so that rcvd_create correctly updates rd_freelist and
	 * rd_nfree.
	 */
	(void) rcvd_create(TRUE, RDSPECIFIC, &tmprdp);
	reserved_rd = tmprdp;
	(void) sndd_create(TRUE, &reserved_sd);
	mutex_exit(&rf_comm_lock);

	return (0);
}

/* De-initialize communications data structures. */
void
rf_commdinit()
{
	/*
	 * the following are used so that the reserved descriptors can be
	 * entirely freed.
	 */
	rcvd_t *tmp_res_rd = reserved_rd;
	sndd_t *tmp_res_sd = reserved_sd;

	/*
	 * Locking needed only to satisfy assertions, since RFS is quiescent.
	 */
	DUPRINT1(DB_RFSTART, "rf_commdinit \n");
	mutex_enter(&rf_comm_lock);	/* satisfy assertions */
	rcvd_free(&mountrd);
	rcvd_free(&sigrd);
	rcvd_free(&rf_daemon_rd);
	reserved_rd->rd_stat = RDUSED;
	reserved_rd = NULL;
	rcvd_free(&tmp_res_rd);
	reserved_sd->sd_stat = SDUSED;
	reserved_sd = NULL;
	sndd_free(&tmp_res_sd);

	if (rfcl_lookup_cache.lkc_crp) {
		crfree(rfcl_lookup_cache.lkc_crp);
		rfcl_lookup_cache.lkc_crp = NULL;
	}
	mutex_exit(&rf_comm_lock);
}

/*
 * Put arriving message in right rcvd queue.
 */
void
rf_deliver(bp)
	register mblk_t		*bp;
{
	register rf_message_t	*msgp = RF_MSG(bp);
	register rcvd_t		*rd;

	extern int		rf_daemon_flag;

	mutex_enter(&rf_disp_lock);
	if ((rd = rf_gifttord(&msgp->m_dest, QPTOGP(msgp->m_queue)->version))
		== NULL || rd->rd_stat == RDUNUSED) {
		rfd_stray(bp);
		mutex_exit(&rf_disp_lock);
		return;
	}
	if (msgp->m_stat & RF_SIGNAL) {
		rd = sigrd;
		ASSERT(rd->rd_stat != RDUNUSED);
	}

	LS_INIT(bp);
	LS_INSQUE(&rd->rd_rcvdq, bp);
	rd->rd_qcnt++;
	if (rd->rd_qtype & RDSPECIFIC) {
		cv_broadcast(&rd->rd_qslp_cv);
	} else {
		/*
		 * put message where it can be found and dispatch server
		 */
		rfsr_link_t	*found;

		found = rfsr_idle;
		ASSERT(rfsr_nidle == rfsr_listcount(rfsr_idle));
		rfsr_addmsg(rd);
		if (found) {
			/*
			 * Remove the server from the idle list here to
			 * avoid overestimating the number of idle
			 * servers due to rapidly arriving messages.
			 * Server will put itself on the active list
			 * when it starts work.
			 *
			 * Servers neither on the active or idle lists are
			 * those looking for work, but not sleeping.
			 */
			rfsr_rmidle((proc_t *)NULL);
			cv_signal(&rfsr_disp_cv);
		} else if (rfsr_nservers < maxserve) {
			rf_daemon_flag |= RFDSERVE;
			cv_signal(&rf_daemon_rd->rd_qslp_cv);
		}
	}
	mutex_exit(&rf_disp_lock);
}

#ifndef RFS_CACHING

int	rf_nvalidates;
int	rf_nvalgetattrs;

/* Pretend we're NFS to bound page staleness. */
void
rf_validate(sdp, crp, flags)
	sndd_t	*sdp;
	cred_t	*crp;
	int	flags;
{
	int	putflags = B_ASYNC;
	vnode_t	*vp = SDTOV(sdp);
	vattr_t	va;

	mutex_enter(&rf_comm_lock);
	rf_nvalidates++;
	if (flags & RFVCACHE) {
		if (rfcl_lookup_cache.lkc_attr.rfa_mtime.tv_sec !=
		    sdp->sd_mtime) {
			flags |= RFVSYNC;
			putflags |= B_INVAL;
			sdp->sd_mtime =
				rfcl_lookup_cache.lkc_attr.rfa_mtime.tv_sec;
		}
	} else if (sdp->sd_checkmtime < lbolt) {
		va.va_mask = AT_MTIME;
		rf_nvalgetattrs++;
		mutex_exit(&rf_comm_lock);
		if (VOP_GETATTR(vp, &va, 0, crp)) {
			flags |= RFVSYNC;
			putflags |= B_INVAL;
			mutex_enter(&rf_comm_lock);
		} else  {
			mutex_enter(&rf_comm_lock);
			if (va.va_mtime.tv_sec != sdp->sd_mtime) {
				putflags |= B_INVAL;
				flags |= RFVSYNC;
				sdp->sd_mtime = va.va_mtime.tv_sec;
			}
		}
	}
	sdp->sd_checkmtime = lbolt + rf_checkmtime;
	mutex_exit(&rf_comm_lock);
	if (flags & RFVSYNC) {
		(void) VOP_PUTPAGE(vp, (offset_t)0, (u_int)0, putflags, crp);
	}
}

#endif

#ifdef DEBUG
/* Starting at sdp, print n sndds */
void
sndd_print(sdp, n)
	register sndd_t	*sdp;
	unsigned	n;
{
	register sndd_t	*end = sdp + n;

	for (; sdp < end; sdp++) {
		cmn_err(CE_CONT, "hash\t\t\t\tfree\n");
		cmn_err(CE_CONT, "0x%x\t0x%x\t0x%x\t0x%x\n",
		    sdp->sd_hash.ls_next, sdp->sd_hash.ls_prev,
		    sdp->sd_free.ls_next, sdp->sd_free.ls_prev);
		cmn_err(CE_CONT, "size\t\tstat\t\tgift\n");
		cmn_err(CE_CONT, "0x%x\t\t0x%x\t\t0x%x\t0x%x\n",
		    sdp->sd_size, sdp->sd_stat,
		    sdp->sd_gift.gift_id, sdp->sd_gift.gift_gen);
		cmn_err(CE_CONT, "mntid\t\tsrvproc\t\tqueue\t\tfhandle\n");
		cmn_err(CE_CONT, "0x%x\t\t0x%x\t0x%x\t0x%x\n",
		    sdp->sd_mntid, sdp->sd_srvproc,
		    sdp->sd_queue, sdp->sd_fhandle);
		cmn_err(CE_CONT, "vcode\t\tnextr\t\tstashp\n");
		cmn_err(CE_CONT, "0x%x\t\t0x%x\t0x%x\n",
		    sdp->sd_vcode, sdp->sd_nextr, sdp->sd_stashp);
		cmn_err(CE_CONT, "remcnt\tv_count\n");
		cmn_err(CE_CONT, "0x%x\t0x%x\n",
		    sdp->sd_remcnt, sdp->sd_vn.v_count);
	}
}
#endif
