/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*	  All Rights Reserved   */

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#pragma ident "@(#)rf_admin.c	1.2"

/*
 * RFS administrative daemon and associated functions.
 */
#include <sys/list.h>
#include <sys/types.h>
#include <sys/fs/rf_acct.h>
#include <sys/systm.h>
#include <sys/stream.h>
#include <sys/vnode.h>
#include <sys/cred.h>
#include "rf_admin.h"
#include <sys/rf_messg.h>
#include <sys/rf_comm.h>
#include <sys/user.h>
#include <sys/uio.h>
#include <sys/errno.h>
#include <sys/wait.h>
#include <sys/nserve.h>
#include <sys/rf_cirmgr.h>
#include <sys/rf_debug.h>
#include <sys/rf_sys.h>
#include <sys/rf_adv.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/vfs.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include <sys/fs/rf_vfs.h>
#include "rf_serve.h"
#include "sys/buf.h"
#include "rf_cache.h"
#include "rfcl_subr.h"
#include <sys/buf.h>
#include <vm/page.h>
#include "rf_cache.h"
#include <sys/file.h>

typedef struct clean_GRDa {
	long	srm_mntid;
	cred_t	cred;
	int	cleanedlocks;
	rcvd_t	*rdp;
	queue_t	*badq;
	rf_resource_t **rsrcpp;
	sr_mount_t **srmpp;
} clean_GRDa_t;

/* imports */
extern int	cleanlocks();
extern void	dst_clean();
extern int	nsrmount;
extern int	rf_state;
extern int	waitid();
extern id_t	syscid;
extern short	minclsyspri;
extern kmutex_t	*QLOCK(queue_t *);

int		rf_daemon_flag;		/* reason for wakeup */
int		rf_recovery_flag;	/* set to KILL when it's time to exit */
int		rf_run_clock;
rcvd_t		*rf_daemon_rd;

/* queue for user-level daemon */
ls_elt_t	rf_umsgq = { &rf_umsgq, &rf_umsgq };

/* queue for recovery daemon */
ls_elt_t	rf_recoveryq = { &rf_recoveryq, &rf_recoveryq };


/* rf_daemon stray message queue */
STATIC ls_elt_t	rfd_strayq = { &rfd_strayq, &rfd_strayq };

/* queue of asynchronous work to do */
STATIC ls_elt_t	rfa_workq = { &rfa_workq, &rfa_workq };

STATIC void	rf_recovery();
STATIC void	rf_tmo();
STATIC void	rf_clock();
STATIC void	rfadmin_reply();
STATIC void	rf_disable_cache();
STATIC void	rf_check_mount();
STATIC void	clean_SRD();
STATIC void	rf_srmntck();
STATIC void	clean_sndd();
STATIC void	dec_srmcnt();
STATIC void	rf_rec_cleanup();
STATIC void	rf_rec_fumount();
STATIC void	rf_user_msg();
STATIC void	rf_cl_fumount();
STATIC void	clean_GRD();
STATIC void	rf_tmo_wakeup();

STATIC void	rfd_reapstrays();
STATIC void	rf_rec_discon();
STATIC void	rfd_async();
STATIC void	rfd_serve();
STATIC void	rfd_recoveryenq();
STATIC void	rfd_rec_msg();
STATIC void	rfd_synctime();
STATIC void	rfd_tmo();
STATIC void	rfd_cachedis();

/*
 * RFS administrative daemon, started when file sharing starts.  Forks
 * additional daemons, dispatches recovery requests to the recovery daemon.
 */
void
rf_daemon()
{
	int		i;
	sndd_t		reply_port;
	mblk_t		*bp;
	queue_t		*qp;
	rf_common_t	*cop;
	int		nd;		/* n daemons */
	rfa_work_t	*wp;
	file_t		*fp;
	k_siginfo_t	sink;
	proc_t		*procp = ttoproc(curthread);

	/* disassociate this process from terminal */
	sess_create();

	mutex_enter(&procp->p_lock);
	procp->p_flag |= SNOWAIT;
	procp->p_cstime = procp->p_stime = procp->p_cutime = procp->p_utime = 0;
	mutex_exit(&procp->p_lock);

	bcopy("rf_daemon", u.u_comm, sizeof ("rf_daemon"));
	bcopy("rf_daemon", u.u_psargs, sizeof ("rf_daemon"));

	VN_RELE(u.u_cdir);
	u.u_cdir = rootdir;
	VN_HOLD(u.u_cdir);
	if (u.u_rdir) {
		VN_RELE(u.u_rdir);
	}
	u.u_rdir = NULL;
	for (i = 0; i < u.u_nofiles; i++) {
		if (getf(i, &fp) == 0) {
			releasef(fp);
			setf(i, NULLFP);
		}
	}

	mutex_enter(&rf_admin_lock);	/* protect rf_state */

	if (newproc((void(*)())rf_recovery, syscid, minclsyspri)) {
		cmn_err(CE_WARN, "rf_recovery newproc failed");
		mutex_exit(&rf_admin_lock);
		goto out;
	}
	if (newproc((void(*)())rf_tmo, syscid, minclsyspri)) {
		cmn_err(CE_WARN, "rf_tmo newproc failed");
		mutex_exit(&rf_admin_lock);
		goto out;
	}
	for (nd = 0; nd < minserve; nd++) {
		if (newproc((void(*)())rf_serve, syscid, minclsyspri)) {
			/* Post signal to the last server so it won't sleep */
			mutex_enter(&rf_disp_lock);
			if (rfsr_active != NULL) {
				psignal(rfsr_active->rfsrl_p, SIGUSR1);
			}
			mutex_exit(&rf_disp_lock);
			break;
		}
	}
	if (nd != minserve) {
		minserve = nd;
		cmn_err(CE_WARN, "rf_daemon:  minserve reset to %d\n", nd);
	}

	reply_port.sd_stat = SDUSED;
	SDTOV(&reply_port)->v_count = 1; /* on stack, no locking needed */
	SDTOV(&reply_port)->v_type = VNON;

	mutex_enter(&rf_disp_lock);

	rf_run_clock = 1;
	(void) timeout(rf_clock, (caddr_t)NULL, HZ);

	/* Discard old user daemon messages. */
	while ((bp = (mblk_t *)LS_REMQUE(&rf_umsgq)) != NULL) {
		rf_freemsg(bp);
	}

	/* Discard old async work items */
	while ((wp = (rfa_work_t *)LS_REMQUE(&rfa_workq)) != NULL) {
		mutex_exit(&rf_disp_lock);
		(*wp->rfaw_func)(wp);
		mutex_enter(&rf_disp_lock);
	}

	/* Discard old recovery messages. */
	while ((bp = (mblk_t *)LS_REMQUE(&rf_recoveryq)) != NULL) {
		rf_freemsg(bp);
	}

	/* Discard old stray messages. */
	while ((bp = (mblk_t *)LS_REMQUE(&rfd_strayq)) != NULL) {
		rf_freemsg(bp);
	}

	rf_state = RF_UP;

	/* end of critical section begun in rfsys_start */

	cv_broadcast(&rf_state_cv);
	mutex_exit(&rf_admin_lock);

	for (;;) {
		register rf_message_t *msg;

		/* XXX - this mess needs a semaphore. */

		bp = rf_dequeue(rf_daemon_rd);

		if (!bp) {
			/*
			 * Get through here quickly because some request
			 * messages have deadlines.
			 */
			rfd_reapstrays();
			if (rf_daemon_flag & RFDASYNC) {
				rfd_async();
			} else if (rf_daemon_flag & RFDSERVE) {
				rfd_serve();
			} else if (rf_daemon_flag & RFDKILL) {
				goto outlocked;
			}
			if ((bp = rf_dequeue(rf_daemon_rd)) == NULL) {
				cv_wait(&rf_daemon_rd->rd_qslp_cv,
					&rf_disp_lock);
				continue;
			}
		}
		msg = RF_MSG(bp);
		qp = (queue_t *)msg->m_queue;
		cop = RF_COM(bp);
		if (cop->co_type == RF_REQ_MSG) {

			mutex_exit(&rf_disp_lock);
			mutex_enter(&rf_comm_lock);
			sndd_set(&reply_port, qp, &msg->m_gift);
			reply_port.sd_mntid = cop->co_mntid;
			mutex_exit(&rf_comm_lock);

			switch ((int)cop->co_opcode) {
			default:	/* XXX - error? */
				rf_freemsg(bp);
				bp = NULL;
				break;
			case REC_FUMOUNT:
				rfd_recoveryenq(bp);
				break;
			case REC_MSG:
				rfd_rec_msg(&reply_port, bp);
				break;
			case RFSYNCTIME:
				rfd_synctime(&reply_port, bp);
				break;
			case RFTMO:
				rfd_tmo(&reply_port, bp);
				break;
			case RFCACHEDIS:
				rfd_cachedis(&reply_port, bp);
				break;
			}
			mutex_enter(&rf_disp_lock);
			continue;
		}
		switch ((int)cop->co_opcode) {
		default:	/* XXX - error? */
		case RFTMO:	/* Request originated by rf_tmo */
		case RFSYNCTIME:
			rf_freemsg(bp);
			bp = NULL;
			break;
		}
	}
out:
	/*
	 * Wait for children to die.  Set flag bit in case we got
	 * here other than via rfsys_stop, and in case kids are not
	 * yet accepting SIGKILL.
	 */
	mutex_enter(&rf_disp_lock);
outlocked:
	rf_daemon_flag |= RFDKILL;
	mutex_exit(&rf_disp_lock);
	signal(procp->p_pgrp, SIGKILL);
	(void) waitid(P_ALL, 0, &sink, WEXITED);
	rf_run_clock = 0;
	mutex_enter(&rf_disp_lock);
	rf_daemon_flag = 0;
	mutex_exit(&rf_disp_lock);
	rf_commdinit();

	/* end of critical section begun in rfsys_start */

	mutex_enter(&rf_admin_lock);
	rf_state = RF_DOWN;
	cv_broadcast(&rf_state_cv);
	mutex_exit(&rf_admin_lock);
	exit(CLD_EXITED, 0);
	/* NOTREACHED */
}

STATIC void
rf_recovery()
{
	int		slpret = 0;
	klwp_id_t	lwp = ttolwp(curthread);
	proc_t		*procp = lwp->lwp_procp;
	sndd_t		reply_port;

	bcopy("rf_recovery", u.u_comm, sizeof ("rf_recovery"));
	bcopy("rf_recovery", u.u_psargs, sizeof ("rf_recovery"));

	/*
	 * rf_daemon may have issued a SIGKILL, but that would be discarded
	 * if this process was still in newproc() since the parent (rf_daemon)
	 * ignores all signals.	 Exit if RFS is stopping.
	 */
	mutex_enter(&procp->p_lock);
	setsigact(SIGKILL, SIG_DFL, nullsmask, 0);
	lwp->lwp_procp->p_cstime = lwp->lwp_procp->p_stime =
		lwp->lwp_procp->p_cutime = lwp->lwp_procp->p_utime = 0;
	mutex_exit(&procp->p_lock);

	reply_port.sd_stat = SDUSED;
	SDTOV(&reply_port)->v_count = 1; /* on stack, no locking needed */
	SDTOV(&reply_port)->v_type = VNON;

	mutex_enter(&rf_disp_lock);
	if (rf_daemon_flag & RFDKILL) {
		goto out;
	}

	for (;;) {
		mblk_t		*bp;
		queue_t		*qp;
		rf_message_t	*msg;
		rf_common_t	*cop;

		/* XXX - this mess needs a semaphore. */

		bp = (mblk_t *)LS_REMQUE(&rf_recoveryq);
		if (bp) {
			msg = RF_MSG(bp);
			qp = (queue_t *)msg->m_queue;
			cop = RF_COM(bp);
			ASSERT(cop->co_type == RF_REQ_MSG);

			mutex_exit(&rf_disp_lock);
			mutex_enter(&rf_comm_lock);
			sndd_set(&reply_port, qp, &msg->m_gift);
			reply_port.sd_mntid = cop->co_mntid;
			mutex_exit(&rf_comm_lock);

			switch ((int)cop->co_opcode) {
			default:	/* XXX - error? */
				rf_freemsg(bp);
				bp = NULL;
				break;
			case REC_FUMOUNT:
				rf_rec_fumount(&reply_port, bp);
				break;
			}
			mutex_enter(&rf_disp_lock);
		}
		while (rf_recovery_flag) {
			if (rf_recovery_flag & RFRECDISCON) {
				register gdp_t *endgdp;
				register gdp_t *gdpp;

				rf_recovery_flag &= ~RFRECDISCON;
				mutex_exit(&rf_disp_lock);
				rf_rec_discon();
				mutex_enter(&rf_disp_lock);
				endgdp = gdp + maxgdp;
				for (gdpp = gdp; gdpp < endgdp; gdpp++) {
					if (gdpp->constate == GDPRECOVER &&
					    gdpp->queue)  {
						mutex_exit(&rf_disp_lock);
						mutex_enter(&rf_admin_lock);
						rf_check_mount(gdpp->queue);
						rf_srmntck();
						mutex_exit(&rf_admin_lock);
						mutex_enter(&rf_disp_lock);
					}
				}
			}
			if (rf_recovery_flag & RFRECFUMOUNT) {
				rf_recovery_flag &= ~RFRECFUMOUNT;
				mutex_exit(&rf_disp_lock);
				mutex_enter(&rf_admin_lock);
				rf_srmntck();
				mutex_exit(&rf_admin_lock);
				mutex_enter(&rf_disp_lock);
			}
		}
		if (LS_ISEMPTY(&rf_recoveryq)) {
			slpret = cv_wait_sig(&rf_recovery_cv, &rf_disp_lock);
			if (slpret) {
				continue;
			}
			while ((bp = (mblk_t *)LS_REMQUE(&rf_recoveryq))
				!= NULL) {
				freemsg(bp);
			}
			break;
		}
	}
out:
	rf_recovery_flag = 0;
	mutex_exit(&rf_disp_lock);

	if (lwp->lwp_curinfo) {
		kmem_free((caddr_t)lwp->lwp_curinfo,
		    sizeof (*lwp->lwp_curinfo));
		lwp->lwp_curinfo = NULL;
	}
	lwp->lwp_cursig = 0;
	exit(CLD_EXITED, 0);
}

STATIC void
rf_tmo()
{
	register gdp_t		*endgdp;
	register gdp_t		*gp;
	register queue_t	*qp;
	mblk_t			*bp;
	int			tid;
	int			opcode;
	int			slpret = 0;
	size_t			hdrsz;
	union rq_arg		rqarg;
	sndd_t			out_port;
	vnode_t			*vp;
	register struct proc	*p;
	klwp_id_t		lwp = ttolwp(curthread);

	bcopy("rf_tmo", u.u_comm, sizeof ("rf_tmo"));
	bcopy("rf_tmo", u.u_psargs, sizeof ("rf_tmo"));

	/*
	 * rf_daemon may have issued a SIGKILL, but that would be discarded
	 * if this process was still in newproc() since the parent (rf_daemon)
	 * ignores all signals.	 Exit if RFS is stopping.
	 */
	p = lwp->lwp_procp;
	mutex_enter(&p->p_lock);
	setsigact(SIGKILL, SIG_DFL, nullsmask, 0);
	lwp->lwp_procp->p_cstime = lwp->lwp_procp->p_stime =
		lwp->lwp_procp->p_cutime = lwp->lwp_procp->p_utime = 0;
	mutex_exit(&p->p_lock);

	mutex_enter(&rf_disp_lock);
	if (rf_daemon_flag & RFDKILL) {
		mutex_exit(&rf_disp_lock);
		goto out;
	}
	mutex_exit(&rf_disp_lock);

	out_port.sd_stat = SDUSED;
	vp = SDTOV(&out_port);
	vp->v_count = 1;	/* Gag.  On stack, no locking needed */
	vp->v_type = VNON;

	for (;;) {
		if (!(dudebug & NO_RECOVER)) {
			endgdp = gdp + maxgdp;
			for (gp = gdp; gp < endgdp; gp++) {

				mutex_enter(&rf_disp_lock);
				if (gp->constate != GDPCONNECT ||
				    (qp = gp->queue) == NULL) {
					mutex_exit(&rf_disp_lock);
					continue;
				}

				/*
				 * timeout is cleared by any arriving message.
				 */
				if (gp->timeout) {
					mutex_exit(&rf_disp_lock);
					gdp_discon("rfs circuit timeout", gp);
					continue;
				}
				gp->timeout = 1;
				mutex_exit(&rf_disp_lock);

				/*
				 * We send new peers an RFTMO request, old ones
				 * an RFSYNCTIME.  The former is not in the old
				 * protocol, the latter is preserved only for
				 * compatability outside this context.  In
				 * either case, we arrange for the response to
				 * go to the rf_daemon_rd, so we don't have to
				 * wait.  The rf_daemon knows to toss such
				 * responses.
				 */
				rqarg = init_rq_arg;
				mutex_enter(&rf_comm_lock);
				sndd_set(&out_port, qp, &rf_daemon_gift);
				mutex_exit(&rf_comm_lock);

				if (gp->version < RFS2DOT0) {
					rqarg.rqsynctime.time = hrestime.tv_sec;
					opcode = RFSYNCTIME;
					hdrsz = RFV1_MINREQ;
				} else {
					opcode = RFTMO;
					hdrsz = RF_MIN_REQ(gp->version);
				}
				(void) rf_allocmsg(hdrsz, (size_t)0, BPRI_MED,
				    FALSE, NULLCADDR, NULLFRP, &bp);
				rfcl_reqsetup(bp, &out_port, CRED(), opcode,
				    ULIMIT);
				RF_REQ(bp)->rq_arg = rqarg;
				(void) rf_sndmsg(&out_port, bp, hdrsz,
						rf_daemon_rd, FALSE);
			}
		}
		mutex_enter(&rf_disp_lock);
		tid = timeout(rf_tmo_wakeup, (caddr_t)NULL, rftmo_time);
		slpret = cv_wait_sig(&rf_tmo_cv, &rf_disp_lock);
		mutex_exit(&rf_disp_lock);
		if (!slpret) {
			untimeout(tid);
			break;
		}
	}
out:
	if (lwp->lwp_curinfo) {
		kmem_free((caddr_t)lwp->lwp_curinfo,
		    sizeof (*lwp->lwp_curinfo));
		lwp->lwp_curinfo = NULL;
	}
	lwp->lwp_cursig = 0;
	exit(CLD_EXITED, 0);
}

STATIC void
rf_tmo_wakeup()
{
	mutex_enter(&rf_disp_lock);
	cv_broadcast(&rf_tmo_cv);
	mutex_exit(&rf_disp_lock);
}

STATIC void
rf_rec_cleanup(bad_q)
	queue_t	*bad_q;		/* stream that has gone away */
{
	register rf_resource_t *rsrcp;
	sr_mount_t *srmp;
	sysid_t bad_sysid;
	register gdp_t *gdpp = QPTOGP(bad_q);

	clean_sndd(bad_q);
	clean_SRD(bad_q);

	/* Wake up procs sleeping on stream head */
	mutex_enter(QLOCK(bad_q));
	cv_broadcast(&bad_q->q_wait);
	mutex_exit(QLOCK(bad_q));

	bad_sysid = gdpp->sysid;

	/*
	 * Mark bad sr_mount entries on the resource that has mount from bad
	 * system and fumount is not in progress on that mount
	 */
	mutex_enter(&rf_admin_lock);
	mutex_enter(&rf_resource_lock);
	rsrcp = rf_resource_head.rh_nextp;
	while (rsrcp != (rf_resource_t *)&rf_resource_head) {
		if ((srmp = id_to_srm(rsrcp, bad_sysid)) != NULL &&
		    !(srmp->srm_flags & SRM_FUMOUNT)) {
			rf_signal_serve(rsrcp->r_mntid, srmp);
			srmp->srm_flags |= SRM_LINKDOWN;
		}
		rsrcp = rsrcp->r_nextp;
	}
	mutex_exit(&rf_resource_lock);
	mutex_exit(&rf_admin_lock);
}


/*
 * Go through vfs list looking for remote mounts over bad stream.
 * Send message to user-level daemon for every mount with bad link.
 * (Kernel recovery works without this routine.)
 */
STATIC void
rf_check_mount(bad_q)
	queue_t	*bad_q;
{
	register rf_vfs_t *rfvfsp;

	mutex_enter(&rf_vfs_lock);
	gdp_put_discon(WR(bad_q));
	rfvfsp = rf_head.rfh_next;
	while (rfvfsp != (rf_vfs_t *)&rf_head) {
		if (rfvfsp->rfvfs_rootvp &&
		    VTOSD(rfvfsp->rfvfs_rootvp)->sd_queue == bad_q) {
			rfc_mountinval(rfvfsp);
			rf_user_msg(RFUD_DISCONN, rfvfsp->rfvfs_name,
			    (size_t)RFS_NMSZ);
		}
		rfvfsp = rfvfsp->rfvfs_next;
	}
	mutex_exit(&rf_vfs_lock);
}


/*
 *	Cleanup RDSPECIFIC RDs:
 *	Wakeup procs waiting for reply over stream that went bad.
 */

STATIC void
clean_SRD(bad_q)
	queue_t	*bad_q;		/* stream that has gone away */
{
	register rcvd_t		*rd;
	register rcvd_t		*endrcvd;
	sndd_t			*sd;

	mutex_enter(&rf_comm_lock);
	mutex_enter(&rf_disp_lock);
	endrcvd = rcvd + nrcvd;
	for (rd = rcvd; rd < endrcvd; rd++)  {
		if (ACTIVE_SRD(rd) && (sd = rd->rd_sdp) != NULL &&
		    sd->sd_queue == bad_q) {
			rf_checkq(rd, rd->rd_sdp->sd_mntid);
			rd->rd_stat |= RDLINKDOWN;
			cv_broadcast(&rd->rd_qslp_cv);
		}
	}
	mutex_exit(&rf_disp_lock);
	mutex_exit(&rf_comm_lock);
}


/*
 * Check server mounts.  Wake server procs sleeping
 * in resource that went bad.  Pretend client gave up
 * references to rf_rsrc.
 */

STATIC void
rf_srmntck()
{
	rf_resource_t	*rsrcp;
	register rcvd_t	*rd;

	ASSERT(MUTEX_HELD(&rf_admin_lock));
	mutex_enter(&rf_resource_lock);
	rsrcp = rf_resource_head.rh_nextp;
	while (rsrcp != (rf_resource_t *)&rf_resource_head) {
		sr_mount_t	*srmp = rsrcp->r_mountp;
		rf_resource_t	*rsrcnextp = rsrcp->r_nextp;
		long		mntid = rsrcp->r_mntid;
		clean_GRDa_t	arg;

		arg.rsrcpp = &rsrcp;
		while (srmp) {
			register sr_mount_t *srmnextp;

			srmnextp = srmp->srm_nextp;
			arg.srmpp = &srmp;
			if (srmp->srm_flags & (SRM_LINKDOWN | SRM_FUMOUNT)) {
				register rcvd_t *endrcvd;

				/* Wait for servers to wake, leave resource. */
				while (srmp->srm_slpcnt) {
					cv_wait(&srmck_cv, &rf_resource_lock);
				}

				mutex_enter(&rf_comm_lock);
				arg.badq = gdp_sysidtoq(srmp->srm_sysid);
#ifdef DEBUG
				if ((dudebug & DB_RECOVER) && !arg.badq) {
					gdp_t	*gp;

					srm_print(srmp);
					gp = sysidtogdp(srmp->srm_sysid);
					gdp_print(gp);
					debug_enter("rf_srmntck");
				}
				ASSERT(arg.badq);
#endif
				/*
				 * Now clean up RDGENERAL RDs
				 */
				endrcvd = rcvd + nrcvd;
				for (rd = rcvd; rd < endrcvd; rd++) {
					mutex_enter(&rf_disp_lock);
					if (!ACTIVE_GRD(rd)) {
						mutex_exit(&rf_disp_lock);
						continue;
					}
					rf_checkq(rd, mntid);
					mutex_exit(&rf_disp_lock);
					arg.srm_mntid = mntid;
					bzero((caddr_t)&arg.cred,
						sizeof (cred_t));
					crhold(&arg.cred);
					arg.cleanedlocks = 0;
					arg.rdp = rd;
					rdu_walk(rd, clean_GRD, (caddr_t)&arg);
				}
				mutex_exit(&rf_comm_lock);
			}
			srmp = srmnextp;
		}
		/* free this resource if unadvertised and not mounted */
		if (rsrcp && !rsrcp->r_mountp && (rsrcp->r_flags & R_UNADV)) {
			vnode_t	*rvp = rsrcp->r_rootvp;

			freersc(&rsrcp);
			VN_RELE(rvp);
		}
		rsrcp = rsrcnextp;
	}
	mutex_exit(&rf_resource_lock);
}

/*
 * On the server side, signal any server process sleeping
 * in this sr_mount. Count the servers we signal - we must
 * wait for them to finish.
 */
void
rf_signal_serve(srmntid, srmp)
	register long srmntid;
	register sr_mount_t *srmp;
{
	register sndd_t *sd;
	register sndd_t *endsndd;
	register sysid_t sysid = srmp->srm_sysid;

	ASSERT(MUTEX_HELD(&rf_resource_lock));
	endsndd = sndd + nsndd;
	mutex_enter(&rf_comm_lock);
	for (sd = sndd; sd < endsndd; sd++) {
		/*
		 * TO DO:  make sure there is no race with srmount
		 */
		if ((sd->sd_stat & SDUSED) &&
		    (sd->sd_stat & SDSERVE) &&
		    sd->sd_srvproc &&
		    (sd->sd_mntid == srmntid) &&
		    (QPTOGP(sd->sd_queue)->sysid == sysid)) {
			sd->sd_stat |= SDLINKDOWN;
			psignal(sd->sd_srvproc, SIGTERM);
			srmp->srm_slpcnt++;
		}
	}
	mutex_exit(&rf_comm_lock);
}

/*
 * Link is down.  Trash send-descriptors that use it.
 */
STATIC void
clean_sndd(bad_q)
	queue_t	*bad_q;
{
	register sndd_t *sd;
	register sndd_t *endsndd;

	endsndd = sndd + nsndd;
	mutex_enter(&rf_vfs_lock);
	mutex_enter(&rf_comm_lock);
	for (sd = sndd; sd < endsndd; sd++) {
		if ((sd->sd_stat & SDUSED) && !(sd->sd_stat & SDSERVE) &&
		    (sd->sd_queue == bad_q)) {
			vnode_t	*vp = SDTOV(sd);

			/* CONSTCOND */
			rfc_disable(sd, (ulong)0);
			sd->sd_stat |= SDLINKDOWN;
			if (vp->v_type != VNON && vp->v_flag & VROOT) {
				rfc_sdabort(VFTORF(vp->v_vfsp));
			}
		}
	}
	mutex_exit(&rf_comm_lock);
	mutex_exit(&rf_vfs_lock);
}


STATIC void
clean_GRD(rduptr, argp)
	rd_user_t	*rduptr;
	clean_GRDa_t	*argp;
{
	sysid_t		badsysid = QPTOGP(argp->badq)->sysid;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (rduptr->ru_srmntid != argp->srm_mntid ||
	    QPTOGP(rduptr->ru_queue)->sysid != badsysid) {
		return;
	}

	/*
	 * Mimic what a server would do to give up references on
	 * behalf of client.
	 */

	mutex_exit(&rf_comm_lock);
	if (!argp->cleanedlocks) {
		(void) cleanlocks(RDTOV(argp->rdp), IGN_PID, badsysid);
		argp->cleanedlocks = 1;
	}
	mutex_enter(&rf_comm_lock);
	if (*argp->srmpp) {
		ASSERT(argp->rsrcpp && *argp->rsrcpp);
		dec_srmcnt(argp->rsrcpp, argp->srmpp, argp->badq,
			    rduptr->ru_vcount);
	}
	rcvd_delete(&argp->rdp, &rduptr, rduptr->ru_vcount, CRED());
}


/*
 * Decrement the reference count in the sr_mount structure by count.
 * If it goes to zero, do the unmount.
 */
STATIC void
dec_srmcnt(rsrcpp, srmpp, bad_q, count)
	rf_resource_t **rsrcpp;
	sr_mount_t **srmpp;
	queue_t *bad_q;
	unsigned	count;
{
	gdp_t *gdpp;

	ASSERT(MUTEX_HELD(&rf_resource_lock));
	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (((*srmpp)->srm_refcnt -= count) > 1) {
		return;
	}

	/*
	 * Giving up last ref for this sr_mount entry - free it.
	 */
	(void) srm_remove(rsrcpp, srmpp);

	/* Client usually cleans up circuit, but client is gone. */
	gdpp = QPTOGP(bad_q);
	if (gdpp) {
		--gdpp->mntcnt;
		gdp_put_circuit(gdpp->queue);
	}
}

/*
 *  An sr_mount entry went bad (disconnect or fumount),
 *  and rf_recovery is cleaning it up.  Throw away any old
 *  messages that are on this rd for the bad entry.
 */
void
rf_checkq(rd, srmid)
	rcvd_t	*rd;
	long srmid;
{
	register int cnt, qcnt;
	mblk_t  * bp;
	long msg_srmid;

	ASSERT(MUTEX_HELD(&rf_disp_lock));
	qcnt = rd->rd_qcnt;
	for (cnt = 0; cnt < qcnt; cnt++) {
		bp = (mblk_t *)LS_REMQUE(&rd->rd_rcvdq);
		ASSERT(bp);
		msg_srmid = RF_COM(bp)->co_mntid;
		if (msg_srmid == srmid) {
			/* don't service this message - toss it */
			rf_freemsg(bp);
			bp = NULL;
			rd->rd_qcnt--;
			if (RCVDEMP(rd)) {
				rfsr_rmmsg(rd);
				break;
			}
		} else {
			/* message OK - put it back */
			LS_INSQUE(&rd->rd_rcvdq, bp);
		}
	}
}

/*
 * Create message for local user-level daemon, and enque it.
 */
STATIC void
rf_user_msg(opcode, name, size)
	int		opcode;
	char		*name;
	size_t		size;
{
	mblk_t		*bp;
	struct 	u_d_msg	*request;

	if ((bp = allocb(sizeof (struct u_d_msg), BPRI_MED)) == NULL) {
		cmn_err(CE_NOTE, "rf_user_msg allocb fails: ");
		cmn_err(CE_CONT, "resource %s disconnected", name);
		return;
	}
	request = (struct u_d_msg *)bp->b_wptr;
	request->opcode = opcode;
	strcpy(request->res_name, name);
	request->count = size;
	LS_INIT(bp);
	mutex_enter(&rf_disp_lock);
	LS_INSQUE(&rf_umsgq, bp);
	cv_broadcast(&rf_udaemon_cv);
	mutex_exit(&rf_disp_lock);
}

/*
 * Send reply with opcode over destination SD.
 */
STATIC void
rfadmin_reply(dest, opcode)
	sndd_t		*dest;		/* reply path */
	int		opcode;		/* what we did */
{
	mblk_t		*resp_bp;
	rf_response_t	*response;
	rf_common_t	*cop;
	gdp_t		*gp = QPTOGP(dest->sd_queue);
	size_t		respsize = RF_MIN_RESP(gp->version);

	(void) rf_allocmsg(respsize, (size_t)0, BPRI_MED, FALSE,
	    NULLCADDR, NULLFRP, &resp_bp);
	ASSERT(resp_bp);
	response = RF_RESP(resp_bp);
	cop = RF_COM(resp_bp);
	response->rp_errno = 0;
	cop->co_type = RF_RESP_MSG;
	cop->co_opcode = opcode;
	(void) rf_sndmsg(dest, resp_bp, respsize, (rcvd_t *)NULL, FALSE);
}

/*
 * vcode should be 0 if unknown
 */
STATIC void
rf_disable_cache(qp, fhandle, vcode)
	register queue_t *qp;
	register long	fhandle;
	register ulong	vcode;
{
	register sndd_t *sdp;
	register sndd_t	*endsdp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	endsdp = sndd + nsndd;
	for (sdp = sndd; sdp < endsdp; sdp ++) {
		if (((sdp->sd_stat & SDUSED) || !LS_ISEMPTY(&sdp->sd_hash)) &&
		    (sdp->sd_queue == qp) &&
		    (sdp->sd_fhandle == fhandle)) {
			rfc_disable(sdp, vcode);
			break;
		}
	}
}

/*
 * Client side of forced unmount.
 * Set MFUMOUNT flag in rf_vfs, in case fumount message preceeded completion
 * of another message defining a gift.  Code setting up gift sndds is
 * responsible for checking this flag.
 *
 * Mark SDs that point into resource being force-unmounted.  Wake up
 * processes waiting for reply over this mount point.
 *
 */
STATIC void
rf_cl_fumount(rf_vfsp)
	register rf_vfs_t *rf_vfsp;
{
	register sndd_t *sd;
	register sndd_t *endsndd;
	register rcvd_t *rd;
	register rcvd_t *endrcvd;
	register vfs_t *vfsp = RFTOVF(rf_vfsp);	/* upper level */

	ASSERT(MUTEX_HELD(&rf_vfs_lock));
	rf_vfsp->rfvfs_flags |= MFUMOUNT;
	DUPRINT2(DB_MNT_ADV, "rf_cl_fumount: rf_vfsp %x\n", rf_vfsp);
	endsndd = sndd + nsndd;
	mutex_enter(&rf_comm_lock);
	for (sd = sndd; sd < endsndd; sd++) {
		if (sd->sd_stat & SDUSED && SDTOV(sd)->v_type != VNON &&
		    SDTOV(sd)->v_vfsp == vfsp) {
			DUPRINT2(DB_MNT_ADV, "sd %x fumounted\n", sd);
			sd->sd_stat |= SDLINKDOWN;
		}
	}
	endrcvd = rcvd + nrcvd;
	mutex_enter(&rf_disp_lock);
	for (rd = rcvd; rd < endrcvd; rd++)  {
		sd = rd->rd_sdp;
		if (ACTIVE_SRD(rd) && sd && SDTOV(sd)->v_type != VNON &&
		    SDTOV(sd)->v_vfsp == vfsp) {
			DUPRINT2(DB_MNT_ADV,
			    "fumount: waking SRD for rf_vfsp %x\n", rf_vfsp);
			rd->rd_stat |= RDLINKDOWN;
			cv_broadcast(&rd->rd_qslp_cv);
		}
	}
	mutex_exit(&rf_disp_lock);
	mutex_exit(&rf_comm_lock);
	rfc_mountinval(rf_vfsp);
}

void
rfd_stray(bp)
	mblk_t	*bp;
{
	ASSERT(MUTEX_HELD(&rf_disp_lock));
	if (!(RF_MSG(bp)->m_stat & RF_GIFT)) {
		rf_freemsg(bp);
		return;
	}
	LS_INSQUE(&rfd_strayq, bp);
	cv_broadcast(&rf_daemon_rd->rd_qslp_cv);
}

/*
 * Post work for rf_daemon() to do, wake it up.
 */
int
rfa_workenq(wp)
	rfa_work_t	*wp;
{
	mutex_enter(&rf_disp_lock);
	LS_INSQUE(&rfa_workq, &wp->rfaw_elt);
	rf_daemon_flag |= RFDASYNC;
	cv_broadcast(&rf_daemon_rd->rd_qslp_cv);
	mutex_exit(&rf_disp_lock);
	return (0);
}

STATIC void
rfd_reapstrays()
{
	mblk_t	*bp;

	ASSERT(MUTEX_HELD(&rf_disp_lock));
	while ((bp = (mblk_t *)LS_REMQUE(&rfd_strayq)) != NULL) {
		mutex_exit(&rf_disp_lock);
		gdp_discon("rf_daemon - stray message",
		    QPTOGP(RF_MSG(bp)->m_queue));
		rf_freemsg(bp);
		mutex_enter(&rf_disp_lock);
	}
}

STATIC void
rf_rec_discon()
{
	register struct gdp *tmp;
	register struct gdp *endgdp;

	endgdp = gdp + maxgdp;
	for (tmp = gdp; tmp < endgdp; tmp++) {
		mutex_enter(&rf_disp_lock);
		if (tmp->constate == GDPDISCONN) {
			tmp->constate = GDPRECOVER;
			mutex_exit(&rf_disp_lock);
			rf_rec_cleanup(tmp->queue);
		} else {
			mutex_exit(&rf_disp_lock);
		}
	}
}

STATIC void
rfd_async()
{
	register rfa_work_t	*wp;

	ASSERT(MUTEX_HELD(&rf_disp_lock));
	rf_daemon_flag &= ~RFDASYNC;
	while ((wp = (rfa_work_t *)LS_REMQUE(&rfa_workq)) != NULL) {
		mutex_exit(&rf_disp_lock);
		(*wp->rfaw_func)(wp);
		mutex_enter(&rf_disp_lock);
	}
}

STATIC void
rfd_serve()
{
	ASSERT(MUTEX_HELD(&rf_disp_lock));
	rf_daemon_flag &= ~RFDSERVE;
	ASSERT(rfsr_nservers <= maxserve);
	if (rfsr_nservers == maxserve) {
		cmn_err(CE_NOTE, "rf_daemon: all srvs are busy");
		return;
	}
	mutex_exit(&rf_disp_lock);
	if (newproc((void(*)())rf_serve, syscid, minclsyspri)) {
		/*
		 * Post signal to the last server so it won't sleep
		 */
		mutex_enter(&rf_disp_lock);
		if (rfsr_active) {
			psignal(rfsr_active->rfsrl_p, SIGUSR1);
		}
		if (rfsr_nidle <= 1) {
			cmn_err(CE_NOTE, "rf_daemon: out of srvs");
		}
	} else {
		mutex_enter(&rf_disp_lock);
	}
}

STATIC void
rfd_recoveryenq(bp)
	mblk_t	*bp;
{
	mutex_enter(&rf_disp_lock);
	LS_INSQUE(&rf_recoveryq, bp);
	cv_broadcast(&rf_recovery_cv);
	mutex_exit(&rf_disp_lock);
}

STATIC void
rfd_rec_msg(sdp, bp)
	sndd_t		*sdp;
	mblk_t		*bp;
{
	rf_message_t	*msg = RF_MSG(bp);
	rf_request_t	*request = RF_REQ(bp);
	queue_t		*qp = (queue_t *)msg->m_queue;
	gdp_t		*gp = QPTOGP(qp);
	size_t		datasz;
	size_t		hdrsz = RF_MIN_REQ(gp->version);
	size_t		count = (size_t)request->rq_rec_msg.count;
	char		usr_msg[ULINESIZ];

	/*
	 * Got a message for user-level daemon.  Enque message and wake up
	 * daemon.  ASSERT based on circuit manager guarantees.
	 */
	ASSERT(bp->b_wptr - bp->b_rptr >= hdrsz);

	if (gp->version < RFS2DOT0) {
		/*
		 * bug-compatible:  old RFS sends DU_DATASIZE bytes, only some
		 * of which are defined.
		 */
		datasz = (size_t)msg->m_size - hdrsz;
	} else {
		datasz = count;
	}
	if (count > ULINESIZ || RF_PULLUP(bp, hdrsz, datasz)) {
		gdp_discon("rf_daemon bad REC_MSG", gp);
		rf_freemsg(bp);
	} else {
		strncpy(usr_msg, rf_msgdata(bp, hdrsz), count);
		rf_freemsg(bp);
		rf_user_msg(RFUD_GETUMSG, usr_msg, count);
		rfadmin_reply(sdp, REC_MSG);
	}
}

STATIC void
rfd_synctime(sdp, bp)
	sndd_t		*sdp;
	mblk_t		*bp;
{
	rf_message_t	*msg = RF_MSG(bp);
	rf_request_t	*request = RF_REQ(bp);
	queue_t		*qp = (queue_t *)msg->m_queue;
	gdp_t		*gp = QPTOGP(qp);
	rf_common_t	*cop;
	rf_response_t	*response;

	mutex_enter(&rf_comm_lock);
	rfsr_adj_timeskew(gp, request->rq_synctime.time, 0);
	mutex_exit(&rf_comm_lock);
	rf_freemsg(bp);
	(void) rf_allocmsg(RFV1_MINRESP, (size_t)0, BPRI_MED, FALSE, NULLCADDR,
			    NULLFRP, &bp);
	cop = RF_COM(bp);
	response = RF_RESP(bp);
	response->rp_synctime.time = hrestime.tv_sec;
	response->rp_errno = 0;
	cop->co_type = RF_RESP_MSG;
	cop->co_opcode = RFSYNCTIME;
	rf_clrrpsigs(response, gp->version);
	(void) rf_sndmsg(sdp, bp, RFV1_MINRESP, (rcvd_t *)NULL, FALSE);
}

STATIC void
rfd_tmo(sdp, bp)
	sndd_t		*sdp;
	mblk_t		*bp;
{
	queue_t		*qp = (queue_t *)RF_MSG(bp)->m_queue;
	gdp_t		*gp = QPTOGP(qp);
	rf_common_t	*cop;
	rf_response_t	*response;
	int		vcver;
	size_t		respsize;

	rf_freemsg(bp);
	vcver = gp->version;
	respsize = RF_MIN_RESP(vcver);
	(void) rf_allocmsg(respsize, (size_t)0, BPRI_MED, FALSE, NULLCADDR,
			    NULLFRP, &bp);
	response = RF_RESP(bp);
	cop = RF_COM(bp);
	response->rp_errno = 0;
	cop->co_type = RF_RESP_MSG;
	cop->co_opcode = RFTMO;
	rf_clrrpsigs(response, vcver);
	(void) rf_sndmsg(sdp, bp, respsize, (rcvd_t *)NULL, FALSE);
}

STATIC void
rfd_cachedis(sdp, bp)
	sndd_t		*sdp;
	mblk_t		*bp;
{
	rf_request_t	*request = RF_REQ(bp);
	queue_t		*qp = (queue_t *)RF_MSG(bp)->m_queue;
	rf_common_t	*cop;
	rf_response_t	*response;
	int		vcver;
	size_t		respsize;
	int		vcode;

	vcver = QPTOGP(qp)->version;
	respsize = RF_MIN_RESP(vcver);

	/* vcode is defined only from newer servers */

	vcode = vcver >= RFS2DOT0 ? request->rq_cachedis.vcode : 0;

	mutex_enter(&rf_comm_lock);
	rf_disable_cache(qp, request->rq_cachedis.fhandle, (ulong)vcode);
	mutex_exit(&rf_comm_lock);
	rfc_info.rfci_rcv_dis++;
	rf_freemsg(bp);
	(void) rf_allocmsg(respsize, (size_t)0, BPRI_MED, FALSE, NULLCADDR,
			    NULLFRP, &bp);
	response = RF_RESP(bp);
	cop = RF_COM(bp);
	response->rp_errno = 0;
	cop->co_type = RF_RESP_MSG;
	cop->co_opcode = RFCACHEDIS;
	rf_clrrpsigs(response, vcver);
	(void) rf_sndmsg(sdp, bp, respsize, (rcvd_t *)NULL, FALSE);
}

STATIC void
rf_rec_fumount(sdp, bp)
	sndd_t	*sdp;
	mblk_t	*bp;
{
	rf_message_t	*msg = RF_MSG(bp);
	rf_common_t	*cop = RF_COM(bp);
	rf_request_t	*request = RF_REQ(bp);
	long		req_srmntid = request->rq_rec_fumount.srmntid;
	queue_t		*qp = (queue_t *)msg->m_queue;
	rf_vfs_t	*rf_vfsp;
	vnode_t		*rootvp;

	mutex_enter(&rf_vfs_lock);
	rf_vfsp = findrfvfs(cop->co_mntid);
	rf_freemsg(bp);
	bp = NULL;

	if (rf_vfsp) {

		/*
		 * We found an rf_vfs with the right mntid; now see if the
		 * resource is from the originating server.  Note that this is
		 * still ONLY PROBABLISTIC, even though a little more cautious
		 * than SVR3.X.  If the rf_vfs has no rootvp, it's because the
		 * fumount or recovery kicked off in the middle of the mount.
		 * It's still okay to fumount, though, because we'll mark the
		 * rf_vfs fumounted, and will fail to find sndds or rcvds
		 * linked into the rf_vfs.  Send message to user level only if
		 * mount is fully defined.  Reply to the fumount request in any
		 * case.
		 */
		rf_cl_fumount(rf_vfsp);
		rootvp = rf_vfsp->rfvfs_rootvp;
		if (rootvp && qp == VTOSD(rootvp)->sd_queue &&
		    req_srmntid == VTOSD(rootvp)->sd_mntid) {
			rf_user_msg(RFUD_FUMOUNT, rf_vfsp->rfvfs_name,
				    (size_t)strlen(rf_vfsp->rfvfs_name));
		}
	}
	mutex_exit(&rf_vfs_lock);
	rfadmin_reply(sdp, REC_FUMOUNT);
}

/* ARGSUSED */
STATIC void
rf_clock(p)
	caddr_t	p;
{
	rf_srv_info.rfsi_nservers += rfsr_nservers;
	if (rfsr_nidle) {
		rf_srv_info.rfsi_srv_que += rfsr_nidle;
		rf_srv_info.rfsi_srv_occ++;
	}
	if (rfsr_nmsg) {
		rf_srv_info.rfsi_rcv_que += rfsr_nmsg;
		rf_srv_info.rfsi_rcv_occ++;
	}
	if (rf_run_clock) {
		(void) timeout(rf_clock, (caddr_t)NULL, HZ);
	}
}
