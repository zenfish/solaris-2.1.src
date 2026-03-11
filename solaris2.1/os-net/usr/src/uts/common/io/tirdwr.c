/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)tirdwr.c	1.17	92/08/06 SMI" /* from S5R4 1.4 */

/*
 * Transport Interface Library read/write module - issue 1
 */

#include	<sys/types.h>
#include	<sys/param.h>
#include	<sys/stream.h>
#include	<sys/stropts.h>
#include	<sys/tihdr.h>
#include	<sys/psw.h>
#include	<sys/pcb.h>
#include	<sys/signal.h>
#include	<sys/user.h>
#include	<sys/debug.h>
#include	<sys/errno.h>
#include	<sys/kmem.h>
#include	<sys/tirdwr.h>
#include	<sys/conf.h>
#include	<sys/modctl.h>

#define	ORDREL		002
#define	DISCON		004
#define	FATAL		010
#define	WAITACK		020
#define	TIRDWR_ID	4

extern nulldev();

/*
 * Per-Stream private data structure.
 */
struct trw_trw {
	struct	trw_trw	*trw_next;
	long	trw_flags;
	queue_t	*trw_rdq;
};

/*
 * Linked list of open Streams.
 */
static	struct	trw_trw	*trwop = NULL;

/*
 * stream data structure definitions
 */
static	int tirdwropen(), tirdwrclose(), tirdwrrput(), tirdwrwput();
static	int	check_strhead();


static struct module_info tirdwr_info = {
	TIRDWR_ID,
	"tirdwr",
	0,
	INFPSZ,
	4096,
	1024
};
static struct qinit tirdwrrinit = {
	tirdwrrput,
	NULL,
	tirdwropen,
	tirdwrclose,
	nulldev,
	&tirdwr_info,
	NULL
};
static struct qinit tirdwrwinit = {
	tirdwrwput,
	NULL,
	tirdwropen,
	tirdwrclose,
	nulldev,
	&tirdwr_info,
	NULL
};
struct streamtab trwinfo = {
	&tirdwrrinit,
	&tirdwrwinit,
	NULL,
	NULL
};

static struct fmodsw fsw = {
	"tirdwr",
	&trwinfo,
	D_NEW
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_strmodops;

static struct modlstrmod modlstrmod = {
	&mod_strmodops, "xport interface rd/wr str mod", &fsw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlstrmod, NULL
};

static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	if (module_keepcnt != 0)
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

static void send_fatal(), strip_strhead();


/*
 * tirdwropen - open routine gets called when the
 *		module gets pushed onto the stream.
 */
/*ARGSUSED*/
static
tirdwropen(q, dev, flag, sflag, cr)
register queue_t *q;
dev_t			*dev;
cred_t			*cr;
{
	register struct trw_trw *trwptr;

	module_keepcnt++;

	/* check if already open */
	if (q->q_ptr) {
		module_keepcnt--;
		return (0);
	}

	/*
	 * Allocate a new trw_trw struct.
	 */
	trwptr = (struct trw_trw*) kmem_alloc(sizeof (struct trw_trw),
		KM_SLEEP);
	if (trwptr == NULL) {
		module_keepcnt--;
		return (ENOSPC);
	}

	/*
	 * Link it into list of open ones.
	 */
	trwptr->trw_next = trwop;
	trwop = trwptr;

	if (!check_strhead(q)) {
		module_keepcnt--;
		return (EPROTO);
	}

	strip_strhead(q);

	/* initialize data structure */
	trwptr->trw_flags = 0;
	trwptr->trw_rdq = q;
	q->q_ptr = (caddr_t)trwptr;
	WR(q)->q_ptr = (caddr_t)trwptr;
	WR(q)->q_maxpsz = WR(q)->q_next->q_maxpsz;
	q->q_maxpsz = q->q_next->q_maxpsz;

	return (0);
}

/*
 * tirdwrclose - This routine gets called when the module
 *		gets popped off of the stream.
 */

/*ARGSUSED1*/
static
tirdwrclose(q, flag, cr)
register queue_t *q;
int			flag;
cred_t			*cr;
{
	register struct trw_trw *trwptr;
	register mblk_t *mp;
	register union T_primitives *pptr;
	struct	trw_trw	*p, **pp;

	trwptr = (struct trw_trw *)q->q_ptr;

	ASSERT(trwptr != NULL);

	/*
	 * Send up a T_DISCON_IND if necessary.
	 */
	if ((trwptr->trw_flags & ORDREL) && !(trwptr->trw_flags & FATAL))
		if (mp = allocb(sizeof (struct T_discon_req), BPRI_LO)) {
			pptr = (union T_primitives *)mp->b_rptr;
			mp->b_wptr = mp->b_rptr + sizeof (struct T_ordrel_req);
			pptr->type = T_ORDREL_REQ;
			mp->b_datap->db_type = M_PROTO;
			putnext(WR(q), mp);
		}

	/*
	 * Unlink trw_trw struct from linked list.
	 */
	for (pp = &trwop; (p = *pp); pp = &p->trw_next)
		if (p == trwptr)
			break;
	ASSERT(p == trwptr);
	*pp = p->trw_next;

	kmem_free((char *) trwptr, sizeof (struct trw_trw));

	module_keepcnt--;

	return (0);
}

/*
 * tirdwrrput - Module read queue put procedure.
 *		This is called from the module or
 *		driver downstream.
 */

static
tirdwrrput(q, mp)
register queue_t *q;
register mblk_t *mp;
{
	register union T_primitives *pptr;
	register struct trw_trw *trwptr;
	register mblk_t *tmp;

	trwptr = (struct trw_trw *)q->q_ptr;

	ASSERT(trwptr != NULL);

	if ((trwptr->trw_flags & FATAL) && !(trwptr->trw_flags & WAITACK)) {
		freemsg(mp);
		return (0);
	}

	switch (mp->b_datap->db_type) {

	default:
		putnext(q, mp);
		return (0);

	case M_DATA:
		if (msgdsize(mp) == 0) {
			freemsg(mp);
			return (0);
		}
		putnext(q, mp);
		return (0);

	case M_PCPROTO:
	case M_PROTO:
		/* is there enough data to check type */
		ASSERT((mp->b_wptr - mp->b_rptr) >= sizeof (long));

		pptr = (union T_primitives *)mp->b_rptr;

		switch (pptr->type) {

		case T_EXDATA_IND:
			send_fatal(q, mp);
			return (0);
		case T_DATA_IND:
			if (msgdsize(mp) == 0) {
				freemsg(mp);
				return (0);
			}

			tmp = (mblk_t *)unlinkb(mp);
			freemsg(mp);
			putnext(q, tmp);
			return (0);

		case T_ORDREL_IND:
			trwptr->trw_flags |= ORDREL;
			mp->b_datap->db_type = M_DATA;
			mp->b_wptr = mp->b_rptr;
			putnext(q, mp);
			return (0);

		case T_DISCON_IND:
			trwptr->trw_flags |= DISCON;
			trwptr->trw_flags &= ~ORDREL;
			if (msgdsize(mp) != 0) {
				tmp = (mblk_t *)unlinkb(mp);
				putnext(q, tmp);
			}
			mp->b_datap->db_type = M_HANGUP;
			mp->b_wptr = mp->b_rptr;
			putnext(q, mp);
			return (0);

			/* flow thru */
		default:
			send_fatal(q, mp);
			return (0);
		}
	}
}


/*
 * tirdwrwput - Module write queue put procedure.
 *		This is called from the module or
 *		stream head upstream.
 */

static
tirdwrwput(q, mp)
register queue_t *q;
register mblk_t *mp;
{
	register struct trw_trw *trwptr;

	trwptr = (struct trw_trw *)q->q_ptr;

	ASSERT(trwptr != NULL);

	if (trwptr->trw_flags & FATAL) {
		freemsg(mp);
		return (0);
	}

	switch (mp->b_datap->db_type) {

	default:
		putnext(q, mp);
		return (0);

	case M_DATA:
		if (msgdsize(mp) == 0) {
			freemsg(mp);
			return (0);
		}
		putnext(q, mp);
		return (0);

	case M_PROTO:
	case M_PCPROTO:
		send_fatal(q, mp);
		return (0);
	}
}


static void
send_fatal(q, mp)
register queue_t *q;
register mblk_t *mp;
{
	register struct trw_trw *trwptr;

	trwptr = (struct trw_trw *)q->q_ptr;

	trwptr->trw_flags |= FATAL;
	mp->b_datap->db_type = M_ERROR;
	*mp->b_datap->db_base = EPROTO;
	mp->b_rptr = mp->b_datap->db_base;
	mp->b_wptr = mp->b_datap->db_base + sizeof (char);
	freemsg(unlinkb(mp));
	if (q->q_flag&QREADR)
		putnext(q, mp);
	else
		qreply(q, mp);
}


static
check_strhead(q)
queue_t *q;
{
	register mblk_t *mp;
	register union T_primitives *pptr;

	for (mp = q->q_next->q_first; mp != NULL; mp = mp->b_next) {

		switch (mp->b_datap->db_type) {
		case M_PROTO:
			pptr = (union T_primitives *)mp->b_rptr;
			if ((mp->b_wptr - mp->b_rptr) < sizeof (long))
				return (0);
			switch (pptr->type) {

			case T_EXDATA_IND:
				return (0);
			case T_DATA_IND:
				if (mp->b_cont &&
				    (mp->b_cont->b_datap->db_type != M_DATA))
					return (0);
				break;
			default:
				return (0);
			}
			break;

		case M_PCPROTO:
			return (0);

		case M_DATA:
		case M_SIG:
			break;
		default:
			return (0);
		}
	}
	return (1);
}



static void
strip_strhead(q)
queue_t *q;
{
	register mblk_t *mp;
	register mblk_t *emp;
	register mblk_t *tmp;
	register union T_primitives *pptr;

	q = q->q_next;
	/*CSTYLED*/
	for (mp = q->q_first; mp != NULL; ) {

		switch (mp->b_datap->db_type) {
		case M_PROTO:
			pptr = (union T_primitives *)mp->b_rptr;
			switch (pptr->type) {

				case T_DATA_IND:
					if (msgdsize(mp) == 0) {
strip0:
						tmp = mp->b_next;
						freezestr(q);
						rmvq(q, mp);
						unfreezestr(q);
						freemsg(mp);
						mp = tmp;
						break;
					}
					emp = mp->b_next;
					freezestr(q);
					rmvq(q, mp);
					tmp = (mblk_t *)unlinkb(mp);
					freeb(mp);
					insq(q, emp, tmp);
					unfreezestr(q);
					mp = emp;
					break;
			}
			break;

		case M_DATA:
			if (msgdsize(mp) == 0)
				goto strip0;
			mp = mp->b_next;
			break;

		case M_SIG:
			mp = mp->b_next;
			break;
		}
	}
	return;
}
