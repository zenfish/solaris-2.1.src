/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*	  All Rights Reserved   */

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)rf_cirmgr.c	1.16"

#include <sys/list.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/vnode.h>
#include "rf_admin.h"
#include <sys/rf_messg.h>
#include <sys/rf_comm.h>
#include <sys/debug.h>
#include <sys/nserve.h>
#include <sys/rf_cirmgr.h>
#include <sys/tihdr.h>
#include <sys/hetero.h>
#include <sys/systm.h>
#include "rf_auth.h"
#include <sys/cmn_err.h>
#include "rf_canon.h"
#include <sys/strmdep.h>
#include <sys/fs/rf_vfs.h>


/*
 * Streamhead/virtual circuit manager for RFS.
 */

#ifndef MIN
#define	MIN(a, b)	((a) <= (b) ? (a) : (b))
#endif

#ifndef MAX
#define	MAX(a, b)	((a) >= (b) ? (a) : (b))
#endif

#ifdef DEBUG
#define	MSGORDER
#define	GETQ(qp, bp)		(ASSERT(!(bp)), (bp) = getq(qp))
#define	PUTQ(qp, bp)		((void)(putq((qp), (bp)), (bp) = NULL))
#define	PUTBQ(qp, bp)		((void)(putbq((qp), (bp)), (bp) = NULL))
#define	PUTNEXT(qp, bp)		((void)(putnext((qp), (bp)), (bp) = NULL))
#define	RF_DELIVER(bp, mybp) \
	((void)(ASSERT((bp) && (bp) == (mybp)), \
		rf_deliver(bp), (bp) = NULL, (mybp) = NULL))
#define	FREEB(bp)		((void)(freeb(bp), (bp) = NULL))
#define	FREEMSG(bp)		((void)(freemsg(bp), (bp) = NULL))
#else
#define	GETQ(qp, bp)		((bp) = getq(qp))
#define	PUTQ(qp, bp)		putq((qp), (bp))
#define	PUTBQ(qp, bp)		putbq((qp), (bp))
#define	PUTNEXT(qp, bp)		putnext((qp), (bp))
#define	RF_DELIVER(bp, mybp)	rf_deliver(bp)
#define	FREEB(bp)		freeb(bp)
#define	FREEMSG(bp)		freemsg(bp)
#endif

/*
 * Yield the size of the request or response header following *cop.
 * (Note that version 1 request and response headers are the same size,
 * as are version 1 responses and nacks and,  version 2 responses and nacks.)
 */
#define	GDP_RHSZ(gp, cop)	((gp)->version < RFS2DOT0 ? \
	sizeof (rf_request_t) - sizeof (struct rqv2) : \
	(cop)->co_type == RF_REQ_MSG ? sizeof (rf_request_t) : \
	sizeof (rf_response_t))

/*
 * Check to see if the message already has enough bytes pulled up and
 * aligned.  Yields 1 on success, 0 on failure.
 */
#define	GDP_PULLED_UP(bp, len) \
	((len) != -1 && (bp)->b_wptr - (bp)->b_rptr >= (len) && \
	str_aligned((bp)->b_rptr))

/* imports */
extern int	nulldev();

#define	RFSTIMEOUT	20

STATIC void	gdp_rput();
STATIC void	gdp_rsrv();
STATIC void	gdp_wsrv();
STATIC void	gdp_dodiscon();
STATIC void	gdp_cleanhdr();
STATIC mblk_t	*gdp_splitmsg();
STATIC int	gdp_process();
STATIC int	gdp_init_circuit();
STATIC void	gdp_tokclear();
STATIC void	gdp_clean_circuit();
STATIC int	gdp_tokcmp();
STATIC void	gdp_setdsz();
STATIC size_t	gdp_msgsize();

static struct module_info gdp_info = { 0, NULL, 0, INFPSZ, 4*1024, 1024 };

static struct qinit gdprdata = {
	(int (*)())gdp_rput, (int (*)())gdp_rsrv, nulldev,
	nulldev, nulldev, &gdp_info, NULL
};

static struct qinit gdpwdata = {
	nulldev, (int (*)())gdp_wsrv, nulldev, nulldev, nulldev, &gdp_info, NULL
};

/*
 * Get the queue pointer representing a remote machine.  Normally,
 * take the queue associated with fd (it had better be streams-based),
 * and associate with it the token, for future reference.  If the
 * fd is -1, then return the queue pointer previously associated
 * with the token.  gmp can be NULL iff fd is -1.
 */
int
gdp_get_circuit(fd, tokenp, qpp, gmp)
	int			fd;
	register rf_token_t	*tokenp;
	register queue_t	**qpp;
	register gdpmisc_t	*gmp;
{
	register gdp_t		*gp;
	register gdp_t		*endgp;
	int error;

	mutex_enter(&rf_comm_lock);
	endgp = gdp + maxgdp;
	for (gp = gdp; gp < endgp; gp++) {
		mutex_enter(&rf_disp_lock);
		if (fd >= 0) {
			if (gp->constate == GDPFREE) {
				mutex_exit(&rf_disp_lock);
				error = gdp_init_circuit(fd, gp, tokenp, qpp,
				    gmp);
				mutex_exit(&rf_comm_lock);
				return (error);
			} else {
				mutex_exit(&rf_disp_lock);
			}
		} else {
			if (gp->constate == GDPCONNECT) {
				mutex_exit(&rf_disp_lock);
				if (gdp_tokcmp(&(gp->token), tokenp)) {
					*qpp = gp->queue;
					mutex_exit(&rf_comm_lock);
					return (0);
				}
			} else {
				mutex_exit(&rf_disp_lock);
			}
		}
	}
	mutex_exit(&rf_comm_lock);
	*qpp = NULL;
	return (ENOLINK);
}

void
gdp_put_circuit(qp)
	queue_t *qp;
{
	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (qp) {
		register gdp_t *gdpp = QPTOGP(qp);

		if (!gdpp->mntcnt) {
			gdp_clean_circuit(qp);
		}
	}
}

int
gdp_init()
{
	register gdp_t *gp;
	register int	i;

	/* No locking needed because we're called only out of rfsys_start. */

	for (gp = gdp, i = 0; i < maxgdp; gp++) {

		/*
		 * set the local half of sysid -- the remote half is set
		 * when the first message arrives
		 */

		gp->queue = NULL;
		gp->sysid = ++i;
		gp->constate = GDPFREE;
		gp->token.t_id = 0;
		gp->token.t_uname[0] = '\0';
		gp->idmap[0] = 0;
		gp->idmap[1] = 0;
		gp->input.oneshot = 0;
		gp->timeout = 0;
		gdp_cleanhdr(gp);
		gp->inseq = gp->outseq = 0;
	}
	return (0);
}

/* Return the stream queue to remote with sysid. */
queue_t *
gdp_sysidtoq(sysid)
	sysid_t sysid;
{
	struct gdp	*gdpp = sysidtogdp(sysid);

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (!gdpp) {
		return (NULL);
	}
	mutex_enter(&rf_disp_lock);
	if (gdpp->constate != GDPFREE) {
		mutex_exit(&rf_disp_lock);
		return (gdpp->queue);
	}
	mutex_exit(&rf_disp_lock);
	return (NULL);
}

void
gdp_discon(message, gp)
	char	*message;
	gdp_t	*gp;
{
	gdp_j_accuse(message, gp);
	gdp_dodiscon(gp);
}

void
gdp_j_accuse(message, gp)
	char	*message;
	gdp_t	*gp;
{
	cmn_err(CE_NOTE, "%s: gdp %x, remote %s",
	    message, (int)gp, gp->token.t_uname);
}

void
gdp_kill()
{
	register gdp_t *tmp;
	register gdp_t *endgdp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	endgdp = gdp + maxgdp;
	for (tmp = gdp; tmp < endgdp; tmp++) {
		mutex_enter(&rf_disp_lock);
		if (tmp->constate == GDPCONNECT) {
			mutex_exit(&rf_disp_lock);
			gdp_clean_circuit(tmp->queue);
		} else {
			mutex_exit(&rf_disp_lock);
		}
	}
}

STATIC size_t
gdp_msgsize(mp)
	register mblk_t	*mp;
{
	register size_t	n;

	for (n = 0; mp; mp = mp->b_cont) {
		n += mp->b_wptr - mp->b_rptr;
	}
	return (n);
}


STATIC void
gdp_rput(q, bp)
	register queue_t	*q;
	register mblk_t		*bp;
{
	register union T_primitives *Tp;
	register mblk_t		*contbp;
	register gdp_t		*gp;
#if defined(MSGORDER)
	mblk_t	*rputbp;

	rputbp = bp;
#endif
	gp = QPTOGP(q);
	switch (bp->b_datap->db_type) {
	case M_PROTO:
	case M_PCPROTO:

		/* Assume the 1st block M_PROTO/M_PCPROTO is not fragmented. */

		Tp = (union T_primitives *)bp->b_rptr;
		switch ((int)Tp->type) {
		case T_DATA_IND:
			ASSERT((bp->b_wptr - bp->b_rptr) ==
			    sizeof (struct T_data_ind));
			if (((struct T_data_ind *)Tp)->MORE_flag) {
				gp->input.oneshot = 0;
			}
			contbp = bp->b_cont;
			FREEB(bp);
			bp = contbp;
#if defined(MSGORDER)
			rputbp = bp;
#endif
			if (bp->b_datap->db_type != M_DATA) {
				freemsg(bp);
				return;
			}
#if defined(MSGORDER)
			ASSERT(rputbp == bp);
#endif
			PUTQ(q, bp);
			break;

		case T_DISCON_IND:
		case T_ORDREL_IND:
			gdp_dodiscon(gp);
			goto free;
		case T_INFO_ACK:
			{
				long	tsdusz =
				    ((struct T_info_ack *)Tp)->TSDU_size;
				size_t	maxmsg;

				gp->maxpsz =
				    ((struct T_info_ack *)Tp)->TIDU_size;
				gdp_setdsz(gp);
				maxmsg = RF_MAXHEAD(gp->version) + gp->datasz;
				if (tsdusz != -2 && (size_t)tsdusz >= maxmsg &&
				    gp->maxpsz >= maxmsg) {

					/*
					 * Provider supports data messages,
					 * appears able to accomodate any RFS
					 * message in a single protocol
					 * transmission.
					 */

					gp->input.oneshot = 1;
				}
				goto free;
			}

		default:
			goto free;
		} /* end switch */
		break;

	case M_DATA:
#if defined(MSGORDER)
		ASSERT(rputbp == bp);
#endif
		PUTQ(q, bp);
		break;

	case M_FLUSH:
		if (*bp->b_rptr & FLUSHR) {
			flushq(q, FLUSHALL);
		}
		if (*bp->b_rptr & FLUSHW) {
			*bp->b_rptr &= ~FLUSHR;
#if defined(MSGORDER)
			ASSERT(rputbp == bp);
#endif
			PUTNEXT(WR(q), bp);
			break;
		}
		goto free;

	case M_ERROR:
	case M_HANGUP:
		gdp_dodiscon(gp);
		goto free;

	default:
free:
		FREEMSG(bp);
		break;
	}
}


STATIC void
gdp_rsrv(qp)
	register queue_t	*qp;
{
	register mblk_t		*bp = NULL;
	register mblk_t		*splitbp;
	register gdp_t		*gp;
	register mblk_t		*pu_mp;
#if defined(MSGORDER)
	mblk_t *rsrvbp;
#endif


	gp = QPTOGP(qp);

	mutex_enter(&rf_disp_lock);
	gp->timeout = 0;
	if (gp->constate != GDPCONNECT) {
		mutex_exit(&rf_disp_lock);
		while (GETQ(qp, bp)) {
			FREEB(bp);
		}
		return;
	}
	mutex_exit(&rf_disp_lock);

#ifdef TAKEOUT
	if (gp->input.oneshot) {
		while (GETQ(qp, bp)) {
#if defined(MSGORDER)
			rsrvbp = bp;
#endif
			if (!gdp_process(qp, bp)) {
				goto loop;
			}
#if defined(MSGORDER)
			bp = NULL;
#endif
		}
		return;
	}
#endif TAKEOUT

	/*
	 * If getq fails while we are gathering messages, we want just to
	 * return and wait until more arrive.  We never call getq when we
	 * already have a meaningful bp in hand.  If we are in either
	 * GDPSTPMC or GDPSTPR, and we call getq, it is because we previously
	 * did a putbq.
	 */

	while (GETQ(qp, bp) != NULL ||
	    gp->input.istate == GDPSTPMC ||
	    gp->input.istate == GDPSTPR) {
		rf_common_t	*cop;
		int		type;

loop:
		splitbp = NULL;
		switch (gp->input.istate) {

		case GDPSTGMC:

			/* gathering rf_message_t and rf_common_t headers */

			ASSERT(bp && bp != (mblk_t *)1 && gp->hlen > 0);

			splitbp = gdp_splitmsg(bp, (long)gp->hlen);
			if (splitbp == (mblk_t *)-1) {
				PUTBQ(qp, bp);
				timeout(qenable, (char *)qp, RFSTIMEOUT * HZ);
				return;
			}
			if (gp->hdr) {
				linkb(gp->hdr, bp);
			} else {
				gp->hdr = bp;
			}
			if (!splitbp) {

				/* not enough data for header */

				gp->hlen -= gdp_msgsize(bp);
#if defined(MSGORDER)
				bp = NULL;
#endif
				continue;
			}
			gp->input.istate = GDPSTPMC;
			bp = splitbp;
#if defined(MSGORDER)
			rsrvbp = bp;
#endif

			/* FALLTHROUGH */

		case GDPSTPMC:

			/* pulling up rf_message_t and rf_common_t headers */

			ASSERT(gp->hdr);

			if (!GDP_PULLED_UP(gp->hdr, RF_MCSZ)){
				pu_mp = msgpullup(gp->hdr, RF_MCSZ);
				if (!pu_mp) {

					/*
					 * Headers not all aligned in first
					 * block  and can't pull them up.
					 */

					if (bp && bp != (mblk_t *)1) {
					/*
					 * Message and common headers are in
					 * gp->hdr, but unaligned, and we're
					 * short on resources.  Put this back
					 * for later.
					 */

						PUTBQ(qp, bp);
					}
					if (!bufcall(RF_MCSZ, BPRI_MED, qenable,
					    (long)qp)) {
						timeout(qenable, (char *)qp,
						    RFSTIMEOUT * HZ);
					}
					return;
				}
				freemsg(gp->hdr); /* free old message */
				gp->hdr = pu_mp; /* point to pulled up msg */
			}
			if (gp->hetero == ALL_CONV && !gp->input.mcdecan) {
				if (!rf_mcfcanon(gp->hdr)) {
					PUTBQ(qp, gp->hdr);
					gp->hdr = NULL;
					gp->idata = NULL;
					gdp_cleanhdr(gp);
					gdp_discon("gdp_rsrv: bad header data",
					    gp);
					return;
				}
				gp->input.mcdecan = 1;
			}
			cop = RF_COM(gp->hdr);

			/*
			 * The following check could fail if the remote
			 * implementation is defective.  E.g., the length of
			 * the preceeding message could have been incorrectly
			 * encoded.  (For providers that don't preserve message
			 * boundaries, this check is about as good as we can
			 * do.)
			*/

			if ((type = cop->co_type) != RF_REQ_MSG &&
			    type != RF_RESP_MSG && type != RF_NACK_MSG) {
				PUTBQ(qp, gp->hdr);
				if (bp && bp != (mblk_t *)1) {
					PUTBQ(qp, bp);
				}
				gp->hdr = NULL;
				gp->idata = NULL;
				gdp_cleanhdr(gp);
				gdp_discon("gdp_rsrv bad RFS header type", gp);
				return;
			}

			gp->rhlen = gp->hlen = GDP_RHSZ(gp, cop);
			gp->input.istate = GDPSTGR;
#ifdef DEBUG
			{
				rf_message_t	*msg;

				/*
				 * By checking filler0 for a nonzero value, we
				 * let non-participants slip by.
				 */

				msg = RF_MSG(gp->hdr);
				if (gp->version > RFS1DOT0 &&
				    msg->filler0 && msg->filler0 != gp->inseq) {
					cmn_err(CE_NOTE,
			"gdp_rsrv GDPSTGMC, msg sequence %d gdp sequence %d\n",
					msg->filler0, gp->inseq);
				}
			}
#endif
			if (!bp || bp == (mblk_t *)1) {
#if defined(MSGORDER)
				bp = NULL;
#endif
				continue;
			}

			/* FALLTHROUGH */

		case GDPSTGR:

			/* gathering rf_request_t or rf_response_t header */

			ASSERT(bp && bp != (mblk_t *)1 && gp->hlen > 0);
			ASSERT(gp->hdr);

			splitbp = gdp_splitmsg(bp, (long)gp->hlen);
			if (splitbp == (mblk_t *)-1) {
				PUTBQ(qp, bp);
				timeout(qenable, (char *)qp, RFSTIMEOUT * HZ);
				return;
			}
			linkb(gp->hdr, bp);
			if (!splitbp) {

				/* need more data for header */

				gp->hlen -= gdp_msgsize(bp);
#if defined(MSGORDER)
				bp = NULL;
#endif
				continue;
			}
			gp->hlen = 0;
			bp = splitbp;
#if defined(MSGORDER)
			rsrvbp = bp;
#endif
			splitbp = NULL;
			gp->input.istate = GDPSTPR;

			/* FALLTHROUGH */

		case GDPSTPR:

			/*
			 * Pulling up rf_request_t or rf_response_t header
			 * with rf_message_t and rf_common_t header
			 */

			ASSERT(gp->hdr);

			if (!GDP_PULLED_UP(gp->hdr, RF_MCSZ+gp->rhlen)){
				pu_mp = msgpullup(gp->hdr, RF_MCSZ+gp->rhlen);
				if (!pu_mp) {
					if (bp && bp != (mblk_t *)1) {
					/*
					 * All headers are in gp->hdr, but
					 * unaligned, and we're short on
					 * resources.  Put this back for later.
					 */

						PUTBQ(qp, bp);
					}
					if (!bufcall(RF_MCSZ+gp->rhlen,
					    BPRI_MED,
					    qenable, (long)qp)) {
						timeout(qenable, (char *)qp,
						    RFSTIMEOUT * HZ);
					}
					return;
				}
				freemsg(gp->hdr); /* free old message */
				gp->hdr = pu_mp; /* point to pulled up msg */
			}
			if (gp->hetero == ALL_CONV && !gp->input.rhdecan) {
				if (!rf_rhfcanon(gp->hdr, gp)) {
					if (bp && bp != (mblk_t *)1) {
						PUTBQ(qp, bp);
					}
					gdp_discon("gdp_rsrv bad header data",
					    gp);
					return;
				}
				gp->input.rhdecan = 1;
			}
			gp->input.istate = GDPSTGD;
			gp->dlen =
			    RF_MSG(gp->hdr)->m_size - (RF_MCSZ + gp->rhlen);
			if (!gp->dlen) {

				/* no data part in this RFS message */

				if (bp && bp != (mblk_t *)1) {

					/* Data left in streams message. */

					PUTBQ(qp, bp);
				}
				goto eom;
			}
			if (!bp || bp == (mblk_t *)1) {
#if defined(MSGORDER)
				bp = NULL;
#endif
				continue;
			}

			/* FALLTHROUGH */

		case GDPSTGD:

			/* Gathering data portion of RFS message. */

			ASSERT(bp && bp != (mblk_t *)1 && gp->dlen >= 0);
			ASSERT(!splitbp);

			splitbp = gdp_splitmsg(bp, (long)gp->dlen);
			if (splitbp == (mblk_t *)-1) {
				PUTBQ(qp, bp);
				timeout(qenable, (char *)qp, RFSTIMEOUT * HZ);
				return;
			}
			if (gp->idata) {
				linkb(gp->idata, bp);
			} else {
				gp->idata = bp;
			}
			if (!splitbp) {

				/* data is not yet complete */

				gp->dlen -= gdp_msgsize(bp);
#if defined(MSGORDER)
				bp = NULL;
#endif
				continue;
			}
		eom:
			/* Data portion gathered. */

			(bp = gp->hdr)->b_cont = gp->idata;
#if defined(MSGORDER)
			rsrvbp = bp;
#endif

			/* bp now points to a well-formed RFS message */

			gp->hdr = NULL;
			gp->idata = NULL;
			gdp_cleanhdr(gp);

			RF_MSG(bp)->m_queue = (long)qp;
#ifdef DEBUG
			{
				rf_message_t	*msg;

				/*
				 * By checking filler0 for a nonzero value, we
				 * let non-participants slip by.
				 */

				msg = RF_MSG(bp);
				if (gp->version > RFS1DOT0 &&
				    msg->filler0 && msg->filler0 != gp->inseq) {
					cmn_err(CE_NOTE,
			"gdp_rsrv eom, msg sequence %d gdp sequence %d\n",
					msg->filler0, gp->inseq);
				}
				gp->inseq = msg->filler0 + 1;
			}
#else
			gp->inseq++;
#endif

			ASSERT(bp->b_wptr - bp->b_rptr >=
			    RF_MCSZ + GDP_RHSZ(gp, RF_COM(bp)));
#if defined(MSGORDER)
			RF_DELIVER(bp, rsrvbp);
#else
			rf_deliver(bp);
#endif
			if (!splitbp || (bp = splitbp) == (mblk_t *)1) {
#if defined(MSGORDER)
				bp = NULL;
#endif
				continue;
			}
#if defined(MSGORDER)
			rsrvbp = bp;
#endif
			goto loop;

		default:
			cmn_err(CE_PANIC, "gdp_rsrv: bad istate %x\n",
				gp->input.istate);
			break;
		}
	} /* while */
}


/*
 * If canputnext(), send msg along and fragment it if needed.
 * Assumes that the msg has been canonized if necessary.
 */
STATIC void
gdp_wsrv(qp)
	register queue_t *qp;
{
	register mblk_t *bp = NULL;
	register gdp_t *gp;
	register union T_primitives *Tp;
	register int dbtype;
#if defined(MSGORDER)
	mblk_t *wsrvbp;
#endif


	gp = QPTOGP(qp);

	while (GETQ(qp, bp)) {

#if defined(MSGORDER)
		wsrvbp = bp;
#endif

		dbtype = bp->b_datap->db_type;

		switch (dbtype) {
		case M_DATA:
frag:
			if (!canputnext(qp)) {
				PUTBQ(qp, bp);
				goto endwhile;
			}
			if (gdp_msgsize(bp) > gp->maxpsz) {
				register mblk_t *bp1;

				bp1 = gdp_splitmsg(bp, (long)gp->maxpsz);
				if (bp1 == (mblk_t *)-1) {
					PUTBQ(qp, bp);
					goto endwhile;
				}
#if defined(MSGORDER)
				ASSERT(wsrvbp == bp);
#endif
				PUTNEXT(qp, bp);
				bp = bp1;
#if defined(MSGORDER)
				wsrvbp = bp;
#endif
				goto frag;
			} else {
#if defined(MSGORDER)
				ASSERT(wsrvbp == bp);
#endif
				PUTNEXT(qp, bp);
			}
			continue;
		case M_PROTO:
		case M_PCPROTO:
			Tp = (union T_primitives *)bp->b_rptr;
			if (Tp->type == T_DISCON_REQ) {
#if defined(MSGORDER)
				ASSERT(wsrvbp == bp);
#endif
				PUTNEXT(qp, bp);
				flushq(qp, FLUSHALL);
				flushq(RD(qp), FLUSHALL);
				return;
			}
			/* FALL THROUGH */
		default:
#if defined(MSGORDER)
			ASSERT(wsrvbp == bp);
#endif
			PUTNEXT(qp, bp);
		}
#if defined(MSGORDER)
		ASSERT(!bp);
#endif
	}

endwhile:
	if (canput(qp)) {
		mutex_enter(QLOCK(qp));
		cv_broadcast(&qp->q_wait);
		mutex_exit(QLOCK(qp));
	}
}

/*
 * Gather all RFS headers into one aligned streams message.  Make sure
 * that balance of message is present, too.  For failure, timeout
 * and try again later.  If message is not all present, also reset oneshot.
 *
 * Pulled-up headers are decanonized if necessary, and mcdecan and
 * rhdecan updated to reflect this.
 *
 * If succesful, calls rf_deliver, and returns 1.
 * Otherwise, returns 0; the  caller decides whether to put bp back
 * on the queue.
 */
STATIC int
gdp_process(qp, bp)
	queue_t			*qp;
	register mblk_t		*bp;
{
	register gdp_t		*gp = QPTOGP(qp);
	register size_t		msgsize = gdp_msgsize(bp);
	register rf_message_t	*msg = RF_MSG(bp);
	rf_common_t		*cop = RF_COM(bp);
	mblk_t 			*pu_mp;
#if defined(MSGORDER)
	mblk_t *processbp = bp;
#endif

	if (!GDP_PULLED_UP(bp, RF_MCSZ)){
		pu_mp = msgpullup(bp, RF_MCSZ);
		if (!pu_mp) {
			timeout(qenable, (caddr_t)qp, RFSTIMEOUT * HZ);
			return (0);
		}
		freemsg(bp); /* free old message */
		bp = pu_mp; /* point to pulled up message */
	}

	/* rf_message_t and rf_common_t headers pulled up. */

	if (gp->hetero == ALL_CONV && !gp->input.mcdecan) {
		if (!rf_mcfcanon(bp)) {
			gdp_discon("gdp_process bad header data", gp);
			FREEB(bp);
			return (1);
		}
		gp->input.mcdecan = 1;
	}

	/* If we don't have enough or it is not aligned try a pullup */

	if (!GDP_PULLED_UP(bp, (RF_MCSZ + GDP_RHSZ(gp, cop)))){
		pu_mp = msgpullup(bp, RF_MCSZ+GDP_RHSZ(gp, cop));
		if (!pu_mp) {
			if (RF_MSG(bp)->m_size != msgsize) {
				/* More than one RFS message is present. */
				gp->input.oneshot = 0;
				return (0);
			}
		}
		freemsg(bp);	/* free old message */
		bp = pu_mp;	/* point to pulled up message */
	}

	/* rf_request_t or rf_response_t header pulled up. */

	if (gp->hetero == ALL_CONV && !gp->input.rhdecan) {
		if (!rf_rhfcanon(bp, gp)) {
			gdp_discon(
			    "gdp_process bad header type", gp);
			FREEB(bp);
			return (1);
		}
		gp->input.rhdecan = 1;
	}
	if (msg->m_size == msgsize) {
		/* All headers and data present. */
#ifdef DEBUG
		rf_message_t	*msg;

		/*
		 * By checking filler0 for a nonzero value, we
		 * let non-participants slip by.
		 */

		msg = RF_MSG(bp);
		if (gp->version > RFS1DOT0 &&
		    msg->filler0 && msg->filler0 != gp->inseq) {
			cmn_err(CE_NOTE,
			    "gdp_process msg sequence %d gdp sequence %d\n",
			    msg->filler0, gp->inseq);
		}
		gp->inseq = msg->filler0 + 1;
#else
		gp->inseq++;
#endif
		ASSERT(bp->b_wptr - bp->b_rptr >=
		    RF_MCSZ + GDP_RHSZ(gp, cop));
		RF_MSG(bp)->m_queue = (long)qp;
#if defined(MSGORDER)
		RF_DELIVER(bp, processbp);
#else
		rf_deliver(bp);
#endif
		return (1);
	}
	if (msg->m_size < msgsize) {
		/* Message boundary not preserved */

		gp->input.oneshot = 0;
		return (0);
	}
	if (RF_MSG(bp)->m_size != msgsize) {

		/* More than one RFS message is present. */

		gp->input.oneshot = 0;
		return (0);
	}

	/* Pullup failed for lack of memory or data not present. */

	timeout(qenable, (caddr_t)qp, RFSTIMEOUT * HZ);
	return (0);
}

/* attaches the stream described by fd to gdp struct pointed at by gdpp */
STATIC int
gdp_init_circuit(fd, gdpp, tokenp, qpp, gmp)
	register int		fd;
	register gdp_t		*gdpp;
	register rf_token_t	*tokenp;
	queue_t			**qpp;
	register gdpmisc_t	*gmp;
{
	register queue_t *qp;
	register struct stdata *stp;
	file_t *fp;
	register mblk_t *bp, *mp;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (fd < 0 || fd >= u.u_nofiles || getf(fd, &fp)) {
		*qpp = NULL;
		return (EBADF);
	}
	mutex_enter(&fp->f_vnode->v_lock);
	if (fp->f_vnode->v_count != 1 || !(stp = fp->f_vnode->v_stream)) {
		*qpp = NULL;
		mutex_exit(&fp->f_vnode->v_lock);
		releasef(fp);
		return (EBADF);
	}
	mutex_exit(&fp->f_vnode->v_lock);
	if ((bp = allocb(sizeof (struct T_info_req), BPRI_HI)) == NULL) {
		*qpp = NULL;
		releasef(fp);
		return (ENOMEM);
	}
	qp = RD(stp->sd_wrq); 		/* steal the stream head's queues */
	mutex_enter(&stp->sd_lock);
	stp->sd_flag |= STPLEX;
	mutex_exit(&stp->sd_lock);
	mutex_enter(&fp->f_tlock);
	fp->f_count++;			/* for consistency */
	mutex_exit(&fp->f_tlock);

	gdpp->queue = qp;
	gdpp->mntcnt = 0;
	gdpp->timeskew_sec = 0;
	gdpp->inseq = gdpp->outseq = 0;

	/* point q at gdp structure and intialize q */

	freezestr(qp);
	qp->q_ptr = WR(qp)->q_ptr = (caddr_t)gdpp;
	qp->q_flag |= QWANTR;
	WR(qp)->q_flag |= QWANTR;
	setq(qp, &gdprdata, &gdpwdata);
	gdpp->file = fp;

	/*
	 * strip M_PROTO:T_GR_IND
	 */

	mp = qp->q_first;
	while (mp) {
		mblk_t *emp, *tmp;

		switch (mp->b_datap->db_type) {
		case M_PROTO:
			if (((union T_primitives *)mp->b_rptr)->type !=
			    T_DATA_IND)
				goto stripbad;
			emp = mp->b_next;
			rmvq(qp, mp);
			tmp = (mblk_t *)unlinkb(mp);
			freeb(mp);
			insq(qp, emp, tmp);
			mp = emp;
			break;

		case M_DATA:
			mp = mp->b_next;
			break;

		default:
stripbad:
			freeb(bp);
			*qpp = NULL;
			unfreezestr(qp);
			releasef(fp);
			return (EPROTO);
		}
	}

	unfreezestr(qp);
	if (qp->q_first)
		qenable(qp);

	/* request TSDU_size from the provider */
	gdpp->input.oneshot = 0;
	gdpp->input.mcdecan = 0;
	gdpp->input.rhdecan = 0;
	gdpp->token = *tokenp;
	gdpp->ngroups_max = gmp->ngroups_max;
	gdpp->idmap[0] = 0;
	gdpp->idmap[1] = 0;
	gdpp->hetero = gmp->hetero;
	gdpp->version = gmp->version;
	gdpp->constate = GDPCONNECT;
	bp->b_datap->db_type = M_PCPROTO;
	((struct T_info_req *)(bp->b_wptr))->PRIM_type = T_INFO_REQ;
	bp->b_wptr += sizeof (struct T_info_req);
	putnext(WR(qp), bp);
	*qpp = qp;
	leavestr(stp->sd_wrq);
	return (0);
}

STATIC void
gdp_clean_circuit(qp)
	register queue_t *qp;
{
	extern struct qinit strdata, stwdata;
	register struct stdata *stp;
	register gdp_t *gdpp = QPTOGP(qp);

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	mutex_enter(&rf_disp_lock);
	if (gdpp->constate == GDPFREE) {
		mutex_exit(&rf_disp_lock);
		return;
	}
	mutex_exit(&rf_disp_lock);

	/* restore queues to their rightful owner, the stream head */

	ASSERT(gdpp->file->f_vnode->v_stream);
	stp = gdpp->file->f_vnode->v_stream;
	mutex_enter(&stp->sd_lock);
	stp->sd_flag &= ~STPLEX;
	mutex_exit(&stp->sd_lock);
	mutex_enter(&gdpp->file->f_tlock);
	mutex_exit(&gdpp->file->f_tlock);
	disable_svc(qp);
	remove_runlist(qp);
	flush_syncq(qp->q_syncq, qp);
	flush_syncq(WR(qp)->q_syncq, WR(qp));
	freezestr(qp);
ASSERT(stp != NULL);
	qp->q_ptr = WR(qp)->q_ptr = (char *)stp;
	setq(qp, &strdata, &stwdata);
	unfreezestr(qp);
	/*
	 * wait for any pending service processing to complete
	 */
	wait_svc(qp);

	closef(gdpp->file);

	gdpp->file = NULL;
	gdpp->queue = NULL;
	gdpp->timeskew_sec = 0;
	gdpp->timeout = 0;
	gdpp->constate = GDPFREE;

	gdpp->sysid = gdpp - gdp + 1;
	gdpp->hetero = 0;
	gdpp->version = 0;
	gdpp->mntcnt = 0;
	gdpp->input.oneshot = 0;
	gdpp->inseq = gdpp->outseq = 0;
	gdp_tokclear (gdpp);
	gdp_cleanhdr(gdpp);
	if (gdpp->idmap[0]) {
		rf_freeidmap(gdpp->idmap[0]);
	}
	if (gdpp->idmap[1]) {
		rf_freeidmap(gdpp->idmap[1]);
	}
	gdpp->idmap[0] = 0;
	gdpp->idmap[1] = 0;
}

STATIC void
gdp_tokclear(gp)
	register gdp_t *gp;
{
	gp->token.t_id = 0;
	gp->token.t_uname[0] = '\0';
}

STATIC int
gdp_tokcmp(n1, n2)
	rf_token_t *n1, *n2;
{
	register char	*p1 = n1->t_uname, *p2 = n2->t_uname;

	if (n1->t_id != n2->t_id) {
		return (0);
	}
	if (strncmp(p1, p2, MAXDNAME) == 0) {
		return (1);
	}
	return (0);
}

#define	NBS	(sizeof (size_t) * NBBY)	/* n bits in a size_t */

STATIC void
gdp_setdsz(gp)
	register gdp_t	*gp;
{
	if (gp->version < RFS2DOT0) {
		gp->datasz = DU_DATASIZE;
	} else {

		/*
		 * This implementation picks
		 * MAX(PAGESIZE, greatest power of two <= transport->hiwat).
		 * We assume hiwat approximates the transport windowsize,
		 * and that, by not exceeding that value, we will be less
		 * likely to block on flow control and handshaking.
		 */

		register int	shift;
		register size_t	pow2;
		register size_t	hiwat;

		hiwat =
		    WR(gp->queue)->q_next->q_qinfo->qi_minfo->mi_hiwat;
		for (shift = 1; shift < NBS; shift++) {
			if (hiwat <= (pow2 = 1 << shift)) {
				break;
			}
		}
		if (shift == NBS || pow2 > hiwat) {
			pow2 = 1 << --shift;
		}
		gp->datasz = MAX(PAGESIZE, pow2);
	}
}

STATIC void
gdp_dodiscon(gp)
	gdp_t	*gp;
{
	mutex_enter(&rf_disp_lock);
	if (gp->constate == GDPCONNECT) {
		gp->constate = GDPDISCONN;
		rf_recovery_flag |= RFRECDISCON;
		cv_broadcast(&rf_recovery_cv);
	}
	mutex_exit(&rf_disp_lock);
}

STATIC void
gdp_cleanhdr(gdpp)
	register gdp_t *gdpp;
{
	freemsg(gdpp->hdr);
	gdpp->hdr = NULL;
	freemsg(gdpp->idata);
	gdpp->idata = NULL;
	gdpp->hlen = RF_MCSZ;
	gdpp->rhlen = 0;
	gdpp->dlen = 0;
	gdpp->input.mcdecan = 0;
	gdpp->input.rhdecan = 0;
	gdpp->input.istate = GDPSTGMC;
}

/*
 * Leave the 1st len bytes in mp and return the remaining message.
 * case (len == gdp_msgsize(mp)): mp unchanged, return 1;
 * case (len > gdp_msgsize(mp)):  mp unchanged, return NULL;
 * case (len < gdp_msgsize(mp)):  reduce mp to len bytes, return remainder
 * in result.
 * failure:  return (mblk_t *)-1.
 *
 * TO DO:  replace this rotten overloading with substates in gdp_rsrv.
 */
STATIC mblk_t *
gdp_splitmsg(mp, len)
	mblk_t		*mp;
	register long	len;
{
	register mblk_t	*bp;
	register mblk_t	*bp2;

	for (bp = mp; bp; bp = bp->b_cont) {
		len -= bp->b_wptr - bp->b_rptr;
		if (len <= 0) {
			break;
		}
	}
	if (!len) {
		if (!bp->b_cont) {
			return ((mblk_t *)1);
		} else {
			bp2 = bp->b_cont;
			bp->b_cont = NULL;
			return (bp2);
		}
	}
	if (len > 0) {
		return (NULL);
	}
	if ((bp2 = dupb(bp)) == NULL) {
		return ((mblk_t *)-1);
	}
	/* len < 0 */
	bp2->b_rptr = (bp->b_wptr += len);
	if (bp->b_cont) {
		bp2->b_cont = bp->b_cont;
		bp->b_cont = NULL;
	}
	return (bp2);
}

void
gdp_put_discon(wq)
	queue_t	*wq;
{
	struct T_discon_req	*drp;
	mblk_t			*dbp;

	(void) rf_allocb(sizeof (char), BPRI_HI, FALSE,
	    NULLCADDR, NULLFRP, &dbp);
	dbp->b_datap->db_type = M_FLUSH;
	*dbp->b_rptr = FLUSHRW;
	dbp->b_wptr = dbp->b_rptr + sizeof (char);
	putq(wq, dbp);
	(void) rf_allocb(sizeof (struct T_discon_req), BPRI_HI,
	    FALSE, NULLCADDR, NULLFRP, &dbp);
	drp = (struct T_discon_req *)dbp->b_rptr;
	drp->PRIM_type = T_DISCON_REQ;
	drp->SEQ_number = -1;
	dbp->b_datap->db_type = M_PCPROTO;
	dbp->b_wptr = dbp->b_rptr + sizeof (struct T_discon_req);
	putq(wq, dbp);
}

void
gdp_print(gp)
	gdp_t	*gp;
{
	cmn_err(CE_CONT, "gp\t%x\tqueue\t%x\tfile\t%x\tmntcnt\t%x\n",
		gp, gp->queue, gp->file, gp->mntcnt);
	cmn_err(CE_CONT, "sysid\t%x\tconstate\t%x\tistate\t%x\toneshot\t%x\n",
		gp->sysid, gp->constate, gp->input.istate, gp->input.oneshot);
	cmn_err(CE_CONT, "mcdecan\t%x\trhdecan\t%x\thetero\t%x\tversion\n",
		gp->input.mcdecan, gp->input.rhdecan, gp->hetero, gp->version);
	cmn_err(CE_CONT,
	    "timeskew_sec\t%x\ttoken.t_id\t%x\ttoken.t_uname\t%s\n",
		gp->timeskew_sec, gp->token.t_id, gp->token.t_uname);
	cmn_err(CE_CONT, "idmaps\t%x\ttimeout\t%x\n",
		gp->idmap[0], gp->idmap[1], gp->timeout);
	cmn_err(CE_CONT, "hdr\t%x\tidata\t%x\thlen\t%x\trhlen\t%x\tdlen\t%x\n",
		gp->hdr, gp->idata, gp->hlen, gp->rhlen, gp->dlen);
	cmn_err(CE_CONT, "maxpsz\t%x\tngroups_max\t%x\tdatasz\t%x\n",
		gp->maxpsz, gp->ngroups_max, gp->datasz);
	cmn_err(CE_CONT, "outseq\t%x\tinseq\t%x\n",
		gp->outseq, gp->inseq);
}

gdp_t	*
sysidtogdp(sysid)
	sysid_t	sysid;
{
	int	inx = lobyte(sysid) - 1;

	ASSERT(MUTEX_HELD(&rf_comm_lock));
	if (inx < 0 || inx >= maxgdp) {
		cmn_err(CE_WARN, "sysidtogdp: bad sysid %d", sysid);
		return (NULL);
	}
	return (gdp + inx);
}
