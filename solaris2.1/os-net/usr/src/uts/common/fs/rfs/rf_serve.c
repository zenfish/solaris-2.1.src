/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*	  All Rights Reserved   */

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)rf_serve.c	1.14"

#include <sys/types.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/errno.h>
#include <sys/stream.h>
#include <sys/vnode.h>
#include <sys/nserve.h>
#include <sys/rf_cirmgr.h>
#include <sys/list.h>
#include "rf_admin.h"
#include <sys/rf_messg.h>
#include <sys/rf_comm.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/rf_adv.h>
#include "rf_serve.h"
#include <sys/acct.h>
#include <sys/kmem.h>
#include <sys/idtab.h>
#include "rf_auth.h"
#include <sys/fs/rf_vfs.h>

/* imports */
extern void	setsigact();

extern rcvd_t	*mountrd;
extern rcvd_t	*sigrd;

#define	RF_MAX_OPCODE	DUIUPDATE

#define	ULIMSHIFT	9	/* old servers express write limit in blocks; */
				/* we use bytes */

rcvd_t	*rfsr_msgs;		/* list of rds waiting to be serviced */
rfsr_link_t *rfsr_idle;
rfsr_link_t *rfsr_active;	/* pointer to active servers */
int	rfsr_nactive;

STATIC void	rfsr_ret();

/*
 * kernel daemon process that handles requests for file activity
 * from remote unix systems.
 */
void
rf_serve()
{
	klwp_id_t	lwp = ttolwp(curthread);
	proc_t		*p = lwp->lwp_procp;
	int		sig;
	rfsr_state_t	state;
	sndd_t		*srchan;

	bcopy("rf_server", u.u_comm, sizeof ("rf_server"));

	mutex_enter(&p->p_lock);
	p->p_cstime = p->p_stime = p->p_cutime = p->p_utime = 0;
	u.u_start = hrestime.tv_sec;
	u.u_ticks = lbolt;
	u.u_acflag = AFORK;

	/*
	 * NOTE:  we update p_cred *ONLY* because parts of the kernel
	 * continue to look there for credentials, even though they
	 * should not.
	 */
	state.sr_cred = crdup(p->p_cred);
	crfree(p->p_cred);
	p->p_cred = state.sr_cred;
	crhold(p->p_cred);

	/*
	 * SIGKILL is posted against servers by rf_daemon iff RFS is shutting
	 * down;  this happens only after all links are down, so that a
	 * SIGKILL won't slip through to a client.
	 *
	 * SIGTERM is posted by rf_rec_cleanup from fumount/rf_recovery, to wake
	 * servers in the resource that is going away.  It is also
	 * overloaded as the server side instance of any signal posted
	 * by a client.
	 *
	 * When various pieces of RFS detect impending resource
	 * exhaustion, SIGUSR1 is posted against a server to make it die
	 * and surrender scarce resources.  Note that this implicitly
	 * assumes that it is okay to break a system call when resources
	 * are low.  The SIGUSR1/EINTR combination is later turned into
	 * a NACK message with an ENOMEM error (historical).
	 *
	 * (All other signals are ignored; this is inherited from rf_daemon.)
	 */
	setsigact(SIGTERM, SIG_DFL, nullsmask, 0);
	setsigact(SIGKILL, SIG_DFL, nullsmask, 0);
	setsigact(SIGUSR1, SIG_DFL, nullsmask, 0);
	mutex_exit(&p->p_lock);

	/*
	 * rf_daemon may have issued a SIGKILL, but that would be discarded
	 * by any server still in newproc() since the parent (rf_daemon)
	 * ignores all signals.	 Exit if RFS is stopping.
	 */
	mutex_enter(&rf_comm_lock);
	mutex_enter(&rf_disp_lock);
	++rfsr_nservers;
	u.u_srchan = NULL;
	if (rf_daemon_flag & RFDKILL) {
		mutex_exit(&rf_disp_lock);
		mutex_exit(&rf_comm_lock);
		rfsr_exit(&state);
	}
	mutex_exit(&rf_disp_lock);
	if (sndd_create(TRUE, &u.u_srchan) != 0) {
		mutex_enter(&rf_disp_lock);
		if (rfsr_active) {
			/*
			 * make sure the last server fails to sleep
			 */
			cmn_err(CE_NOTE,
			    "rf_server: send descrip pre-allocation failed\n");
			psignal(rfsr_active->rfsrl_p, SIGUSR1);
		} else {
			cmn_err(CE_WARN,
			    "1ST rf_server: send descrip pre-alloc failed\n");
		}
		mutex_exit(&rf_disp_lock);
		mutex_exit(&rf_comm_lock);
		rfsr_exit(&state);
	}
	mutex_exit(&rf_comm_lock);

	srchan = u.u_srchan;
	state.sr_in_bp = NULL;
	lwp->lwp_syscall = 0;

	for (;;) {
		int		error;
		rfsr_ctrl_t	rfsr_ctrl;
		rf_message_t	*msg;
		rf_request_t	*req;
		rf_common_t	*cop;

		bcopy("rf_server", u.u_psargs, sizeof ("rf_server"));

		mutex_enter(&rf_resource_lock);	/* protect sr_mount */
		mutex_enter(&rf_comm_lock);
		srchan->sd_queue = NULL;
		srchan->sd_stat = (SDUSED | SDSERVE);
		srchan->sd_srvproc =  NULL;

		/*
		 * Before trying to pick up more work, make sure to turn off
		 * signals except for SIGKILL, which could have been sent by the
		 * rf_daemon.
		 */
		mutex_enter(&p->p_lock);
		sig = 0;
		if (sigismember(&p->p_sig, SIGKILL)) {
			sig = SIGKILL;
		}
		sigemptyset(&p->p_sig);
		sigdelq(p, NULL, 0);
		if (sig) {
			sigaddset(&p->p_sig, SIGKILL);
		}
		mutex_exit(&p->p_lock);

		if (lwp->lwp_cursig && lwp->lwp_cursig != SIGKILL) {
			lwp->lwp_cursig = 0;
			if (lwp->lwp_curinfo) {
				kmem_free((caddr_t)lwp->lwp_curinfo,
				    sizeof (*lwp->lwp_curinfo));
			}
		}

		ASSERT(!state.sr_in_bp);

		/*
		 * rfsr_rcvmsg won't return if too many servers, or no
		 * messages, or signal.
		 */
		mutex_enter(&rf_disp_lock);
		rfsr_rcvmsg(&state.sr_in_bp, srchan, &state);
		mutex_exit(&rf_disp_lock);
		state.sr_rdup = NULL;
newmblk:
		ASSERT(state.sr_rdup == NULL);
		msg = RF_MSG(state.sr_in_bp);
		req = RF_REQ(state.sr_in_bp);
		cop = RF_COM(state.sr_in_bp);
		req->rq_ulimit <<= ULIMSHIFT;
		state.sr_srmp = NULL;
		state.sr_gift = NULL;
		state.sr_opcode = cop->co_opcode;
		state.sr_ret_val = 0;
		state.sr_out_bp = NULL;
		state.sr_qp = (queue_t *)msg->m_queue;
		state.sr_gdpp = QPTOGP(state.sr_qp);
		state.sr_vcver = state.sr_gdpp->version;
		strcpy(state.sr_client, state.sr_gdpp->token.t_uname);

		mutex_enter(&rf_disp_lock);
		if (!(state.sr_rdp = rf_gifttord(&msg->m_dest,
		    state.sr_vcver))) {
			rfsr_rmactive(p);
			mutex_exit(&rf_disp_lock);
			mutex_exit(&rf_comm_lock);
			mutex_exit(&rf_resource_lock);
			(void) rfsr_discon("rf_serve: rcvd not found", &state);
			continue;
		}
		ASSERT(state.sr_rdp == mountrd || state.sr_rdp == sigrd ||
		    state.sr_rdp->rd_vp);

		/*
		 * In case of mount, gdp sysid won't be valid until
		 * rfsr_mount().
		 */
		p->p_sysid = state.sr_gdpp->sysid;
		p->p_epid = cop->co_pid;

		if (state.sr_opcode != RFMOUNT && state.sr_opcode != RFUSTAT &&
		    (state.sr_rdup = rdu_find(state.sr_rdp, p->p_sysid,
		    srchan->sd_mntid, (rd_user_t **)NULL)) == NULL) {
			rfsr_rmactive(p);
			mutex_exit(&rf_disp_lock);
			mutex_exit(&rf_comm_lock);
			mutex_exit(&rf_resource_lock);
			(void) rfsr_discon("rf_serve: rd_user not found",
					    &state);
			continue;
		}

		/* keep number of servers w/in bounds */
		if (rfsr_nactive >= maxserve - 1) {
			psignal(p, SIGUSR1);
		} else if (rfsr_nidle == 0 && rfsr_nservers < maxserve) {
			rf_daemon_flag |= RFDSERVE;
			cv_broadcast(&rf_daemon_rd->rd_qslp_cv);
		}
		mutex_exit(&rf_disp_lock);

		bcopy ("RF_SERVER", u.u_psargs, sizeof ("RF_SERVER"));
		error = 0;
		rfsr_ctrl = SR_NORMAL;

		/*
		 * gag - still needed, but only for sanity check in
		 * rcopyin/rcopyout
		 */
		lwp->lwp_syscall = state.sr_opcode;

		state.sr_cred->cr_uid = state.sr_cred->cr_ruid =
			gluid(state.sr_gdpp, cop->co_uid);
		state.sr_cred->cr_gid = state.sr_cred->cr_rgid =
			glgid(state.sr_gdpp, cop->co_gid);
		if (state.sr_vcver > RFS1DOT0) {
			ushort gn;

			for (gn = 0; gn < state.sr_cred->cr_ngroups; gn++) {
				state.sr_cred->cr_groups[gn] =
				    glgid(state.sr_gdpp, req->rq_groups[gn]);
			}
			rfsr_adj_timeskew(state.sr_gdpp,
			    req->rq_sec, req->rq_nsec);
			state.sr_cred->cr_ngroups =
			    (ushort)MIN(state.sr_gdpp->ngroups_max,
			    req->rq_ngroups);
		} else {
			state.sr_cred->cr_ngroups = 0;
		}
		if (msg->m_stat & RF_SIGNAL) {
			/*
			 * Let remote signals occur in context to preserve
			 * semantics.
			 */
			psignal(p, SIGTERM);
		}
		if (state.sr_opcode < 0 || state.sr_opcode > RF_MAX_OPCODE) {
			mutex_exit(&rf_comm_lock);
			mutex_exit(&rf_resource_lock);
			(void) rfsr_undef_op(&state, &rfsr_ctrl);
			mutex_enter(&rf_disp_lock);
			rfsr_rmactive(p);
			mutex_exit(&rf_disp_lock);
			continue;
		}

		/*
		 * Fail if resource is in funny state - e.g., in fumount.
		 */
		if (state.sr_opcode != RFMOUNT && state.sr_opcode != RFUSTAT &&
		    ((state.sr_rsrcp = ind_to_rsc(srchan->sd_mntid)) == NULL ||
		    state.sr_rsrcp->r_flags & R_FUMOUNT ||
		    (state.sr_srmp = id_to_srm(state.sr_rsrcp,
			    state.sr_gdpp->sysid)) == NULL ||
		    state.sr_srmp->srm_flags & (SRM_FUMOUNT | SRM_LINKDOWN))) {
			SR_FREEMSG(&state);
			if (state.sr_opcode != RFCLOSE) {
				error = EACCES;
			}
			mutex_exit(&rf_comm_lock);
			mutex_exit(&rf_resource_lock);
			mutex_enter(&rf_disp_lock);
			rfsr_rmactive(p);
			mutex_exit(&rf_disp_lock);
			if (state.sr_opcode != RFRSIGNAL &&
			    (state.sr_vcver < RFS2DOT0 ||
			    state.sr_opcode != RFINACTIVE)) {
				rfsr_ret(&state, SR_NORMAL, error);
			}
			continue;
		}
		/* Set up to be findable for signals. */
		srchan->sd_srvproc = p;
		mutex_exit(&rf_comm_lock);
		if (state.sr_srmp) {
			++state.sr_srmp->srm_ncurrent;
		}
		mutex_exit(&rf_resource_lock);

		error = (*rfsr_ops[state.sr_opcode])(&state, &rfsr_ctrl);
		switch (rfsr_ctrl) {
		case SR_NORMAL:
			if (!error) {
				if (!state.sr_out_bp) {
					state.sr_out_bp =
					    rfsr_rpalloc((size_t)0,
					    state.sr_vcver);
				}
				if (!state.sr_gift && state.sr_out_bp) {
					error = rfsr_cacheck(&state,
					    srchan->sd_mntid);
				}
			}
			/* FALLTHROUGH */
		case SR_PATH_RESP:
		case SR_NACK_RESP:
			error = rfsr_sigck(&rfsr_ctrl, error);
			mutex_enter(&rf_disp_lock);
			rfsr_rmactive(p);
			mutex_exit(&rf_disp_lock);
			rfsr_ret(&state, rfsr_ctrl, error);
			if (state.sr_srmp) {
				mutex_enter(&rf_resource_lock);
				state.sr_srmp->srm_ncurrent--;
				mutex_exit(&rf_resource_lock);
			}
			continue;
		case SR_NO_RESP:
			mutex_enter(&rf_disp_lock);
			rfsr_rmactive(p);
			mutex_exit(&rf_disp_lock);
			if (state.sr_out_bp) {
				rf_freemsg(state.sr_out_bp);
				state.sr_out_bp = NULL;
			}
			if (state.sr_srmp) {
				mutex_enter(&rf_resource_lock);
				state.sr_srmp->srm_ncurrent--;
				mutex_exit(&rf_resource_lock);
			}
			continue;
		case SR_OUT_OF_BAND:
			mutex_enter(&rf_resource_lock);
			if (state.sr_srmp) {
				state.sr_srmp->srm_ncurrent--;
			}
			mutex_enter(&rf_comm_lock);
			goto newmblk;
		default:
			cmn_err(CE_PANIC,
			    "Undefined rfsr_ops return value\n");
		}
	}
}

#if defined(ONETHREAD) && defined(MSGORDER)
ulong	requestno;
#endif

STATIC void
rfsr_ret(stp, rfsr_ctrl, error)
	register rfsr_state_t *stp;
	register rfsr_ctrl_t rfsr_ctrl;
	register int error;
{
	klwp_id_t lwp = ttolwp(curthread);
	register rf_response_t *rsp;
	register rf_common_t	*cop;
	register proc_t		*p = lwp->lwp_procp;
	sndd_t *srchan = u.u_srchan;

	if (stp->sr_in_bp) {
		SR_FREEMSG(stp);
	}
	/*
	 * set up a response message if that isn't already done.
	 */
	if (!stp->sr_out_bp) {
		stp->sr_out_bp = rfsr_rpalloc((size_t)0, stp->sr_vcver);
	}
	rsp = RF_RESP(stp->sr_out_bp);
	cop = RF_COM(stp->sr_out_bp);
	rsp->rp_rval = stp->sr_ret_val;
	rsp->rp_errno = error;
	cop->co_sysid = p->p_sysid;
	if (rfsr_ctrl == SR_NACK_RESP) {
		cop->co_type = RF_NACK_MSG;
	}
	if (rfsr_ctrl != SR_PATH_RESP) {
		cop->co_opcode = stp->sr_opcode;
		cop->co_mntid = srchan->sd_mntid;
	}
	/*
	 * Return signals except those used by the server internally,
	 * which have already been cleared by rmactive and rfsr_sigck.
	 * This may mask some signals intended for the client, but
	 * can't be avoided, because the server overloads signals
	 * for IPC.
	 */

	if (lwp->lwp_cursig) {
		mutex_enter(&p->p_lock);
		sigaddset(&p->p_sig, lwp->lwp_cursig);
		mutex_exit(&p->p_lock);
		lwp->lwp_cursig = 0;
		if (lwp->lwp_curinfo) {
			kmem_free((caddr_t)lwp->lwp_curinfo,
			    sizeof (*lwp->lwp_curinfo));
			lwp->lwp_curinfo = NULL;
		}
	}
	rf_setrpsigs(rsp, stp->sr_vcver, &p->p_sig);
#if defined(ONETHREAD) && defined(MSGORDER)
	if (requestno != (ulong)srchan->sd_stashp) {
		cmn_err(CE_NOTE, "responding server stashp %d requestno %d",
			srchan->sd_stashp, requestno);
	}
#endif
	if (rf_sndmsg(srchan, stp->sr_out_bp, RF_MIN_RESP(stp->sr_vcver) +
	    (int)rsp->rp_count, stp->sr_gift, FALSE) == ENOLINK) {
		/*
		 * The circuit back to the client is down.
		 * Reduce the count of servers working for the
		 * client, and wakeup rf_recovery if this is the last
		 * such server.
		 */
		if (stp->sr_srmp) {
			mutex_enter(&rf_resource_lock);
			if (stp->sr_srmp->srm_slpcnt) {
				stp->sr_srmp->srm_slpcnt--;
				if (!stp->sr_srmp->srm_slpcnt) {
					cv_broadcast(&srmck_cv);
				}
			}
			mutex_exit(&rf_resource_lock);
		}
	}
	stp->sr_out_bp = NULL;
}
