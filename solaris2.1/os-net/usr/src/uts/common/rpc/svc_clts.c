/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)svc_clts.c	1.20	92/09/12 SMI"	/* SVr4.0 1.10	*/

/*
 *  		PROPRIETARY NOTICE (Combined)
 *
 *  This source code is unpublished proprietary information
 *  constituting, or derived under license from AT&T's Unix(r) System V.
 *  In addition, portions of such source code were derived from Berkeley
 *  4.3 BSD under license from the Regents of the University of
 *  California.
 *
 *
 *
 *  		Copyright Notice
 *
 *  Notice of copyright on this source code product does not indicate
 *  publication.
 *
 *  	(c) 1986, 1987, 1988, 1989  Sun Microsystems, Inc.
 *  	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#ifdef _KERNEL
/*
 * svc_clts.c
 * Server side for RPC in the kernel.
 *
 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <rpc/types.h>
#include <netinet/in.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <rpc/rpc_msg.h>
#include <sys/tiuser.h>
#include <sys/t_kuser.h>
#include <rpc/svc.h>
#include <sys/socket.h>
#include <sys/socketvar.h>
#include <sys/file.h>
#include <sys/user.h>
#include <sys/stream.h>
#include <sys/tihdr.h>
#include <sys/fcntl.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/systm.h>
#include <sys/kstat.h>
#include <sys/vtrace.h>

#define	rpc_buffer(xprt) ((xprt)->xp_p1)
#define	rpc_bufferlen(xprt) ((xprt)->xp_p1len)

/*
 * Routines exported through ops vector.
 */
bool_t		svc_clts_krecv();
bool_t		svc_clts_ksend();
enum xprt_stat	svc_clts_kstat();
bool_t		svc_clts_kgetargs();
bool_t		svc_clts_kfreeargs();
void		svc_clts_kdestroy();
int		svc_clts_kdup();
void		svc_clts_kdupdone();


/*
 * Server transport operations vector.
 */
struct xp_ops svc_clts_op = {
	svc_clts_krecv,		/* Get requests */
	svc_clts_kstat,		/* Return status */
	svc_clts_kgetargs,	/* Deserialize arguments */
	svc_clts_ksend,		/* Send reply */
	svc_clts_kfreeargs,	/* Free argument data space */
	svc_clts_kdestroy,	/* Destroy transport handle */
	svc_clts_kdup,		/* Check entry in dup req cache */
	svc_clts_kdupdone	/* Mark entry in dup req cache as done */
};

/*
 * Transport private data.
 * Kept in xprt->xp_p2.
 */
struct udp_data {
	int	ud_flags;			/* flag bits, see below */
	kmutex_t ud_flags_lock;			/* mutex for ud_flags */
	u_long 	ud_xid;				/* id */
	struct  t_kunitdata *ud_inudata;
	XDR	ud_xdrin;			/* input xdr stream */
	XDR	ud_xdrout;			/* output xdr stream */
	char	ud_verfbody[MAX_AUTH_BYTES];	/* verifier */
	frtn_t	ud_frtn;			/* message free routine */
	kcondvar_t ud_cv;
};

#define	UD_MAXSIZE	8800

/*
 * Flags
 */
#define	UD_BUSY		0x001		/* buffer is busy */
#define	UD_WANTED	0x002		/* buffer wanted */

/*
 * Server statistics
 * NOTE: This structure type is duplicated in the NFS fast path.
 */
struct {
	kstat_named_t	rscalls;
	kstat_named_t	rsbadcalls;
	kstat_named_t	rsnullrecv;
	kstat_named_t	rsbadlen;
	kstat_named_t	rsxdrcall;
} rsstat = {
	{ "calls",	KSTAT_DATA_ULONG },
	{ "badcalls",	KSTAT_DATA_ULONG },
	{ "nullrecv",	KSTAT_DATA_ULONG },
	{ "badlen",	KSTAT_DATA_ULONG },
	{ "xdrcall",	KSTAT_DATA_ULONG }
};

kstat_named_t *rsstat_ptr = (kstat_named_t *) &rsstat;
ulong_t rsstat_ndata = sizeof (rsstat) / sizeof (kstat_named_t);

extern kmutex_t	rsstat_lock;

/*
 * Create a transport record.
 * The transport record, output buffer, and private data structure
 * are allocated.  The output buffer is serialized into using xdrmem.
 * There is one transport record per user process which implements a
 * set of services.
 */
/* ARGSUSED */
int
svc_clts_kcreate(tiptr, sendsz, nxprt)
	register TIUSER			*tiptr;
	register u_int			sendsz;
	register SVCXPRT		**nxprt;
{
	register struct udp_data	*ud;
	int				error;
	SVCXPRT				*xprt;

	RPCLOG(4, "svc_clts_kcreate: Entered tiptr %x\n", tiptr);

	if (nxprt == NULL)
		return (EINVAL);

	if (tiptr->tp_info.tsdu > 0)
		sendsz = MIN(tiptr->tp_info.tsdu, UD_MAXSIZE);
	else
		sendsz = UD_MAXSIZE;
	RPCLOG(4, "svc_clts_kcreate: sendsz %d\n", sendsz);

	xprt = (SVCXPRT *)kmem_alloc((u_int)sizeof (SVCXPRT), KM_SLEEP);


	rpc_buffer(xprt) = (caddr_t)kmem_alloc(sendsz, KM_SLEEP);
	rpc_bufferlen(xprt) = sendsz;

	ud = (struct udp_data *)kmem_alloc((u_int)sizeof (struct udp_data),
	    KM_SLEEP);
	bzero((caddr_t)ud, sizeof (*ud));
	mutex_init(&ud->ud_flags_lock, "ud_flags", MUTEX_DEFAULT, NULL);
	cv_init(&ud->ud_cv, "ud_cv", CV_DEFAULT, NULL);

	xprt->xp_p2 = (caddr_t)ud;
	xprt->xp_p3 = NULL;
	xprt->xp_verf.oa_base = ud->ud_verfbody;
	xprt->xp_ops = &svc_clts_op;
	xprt->xp_tiptr = tiptr;

	xprt->xp_ltaddr.buf = NULL;
	xprt->xp_ltaddr.maxlen = 0;
	xprt->xp_ltaddr.len = 0;

	/*
	 *	Allocate receive address buffer.
	 */
	xprt->xp_rtaddr.buf = kmem_alloc(tiptr->tp_info.addr, KM_SLEEP);
	xprt->xp_rtaddr.maxlen = tiptr->tp_info.addr;
	xprt->xp_rtaddr.len = 0;
	RPCLOG(4, "svc_clts_kcreate: receive address size %d\n",
						tiptr->tp_info.addr);

	*nxprt = xprt;

	return (0);
}

/*
 * Destroy a transport record.
 * Frees the space allocated for a transport record.
 */
void
svc_clts_kdestroy(xprt)
	register SVCXPRT		*xprt;
{
	/* LINTED pointer alignment */
	register struct udp_data	*ud = (struct udp_data *)xprt->xp_p2;
	int				error;

	RPCLOG(4, "svc_clts_kdestroy %x\n", xprt);

	if (ud->ud_inudata)
		(void) t_kfree(xprt->xp_tiptr, (char *)ud->ud_inudata,
						    T_UNITDATA);
	if (xprt->xp_ltaddr.buf)
		kmem_free(xprt->xp_ltaddr.buf, xprt->xp_ltaddr.maxlen);

	if (xprt->xp_rtaddr.buf)
		kmem_free(xprt->xp_rtaddr.buf, xprt->xp_rtaddr.maxlen);

	t_kclose(xprt->xp_tiptr, 0);
	mutex_destroy(&ud->ud_flags_lock);
	kmem_free((caddr_t)ud, (u_int)sizeof (struct udp_data));
	kmem_free(rpc_buffer(xprt), rpc_bufferlen(xprt));
	kmem_free((caddr_t)xprt, (u_int)sizeof (SVCXPRT));
}

/*
 * Receive rpc requests.
 * Pulls a request in off the socket, checks if the packet is intact,
 * and deserializes the call packet.
 */
bool_t
svc_clts_krecv(xprt, msg)
	register SVCXPRT		*xprt;
	struct rpc_msg			*msg;
{
	/* LINTED pointer alignment */
	register struct udp_data	*ud = (struct udp_data *)xprt->xp_p2;
	register XDR			*xdrs = &(ud->ud_xdrin);
	struct t_kunitdata		*inudata;
	int				type;
	int				uderr;
	int				error;

	TRACE_0(TR_FAC_KRPC, TR_SVC_CLTS_KRECV_START,
		"svc_clts_krecv_start:");

	RPCLOG(4, "svc_clts_krecv %x\n", xprt);

	/*
	 *	get a receive buffer
	 */
	if ((error = t_kalloc(xprt->xp_tiptr, T_UNITDATA, T_ADDR|T_UDATA,
					    (char **)&inudata)) != 0) {
		RPCLOG(1, "svc_clts_krecv: t_kalloc: %d\n", error);
		goto bad;
	}

	INCR_COUNT(&rsstat.rscalls.value.ul, &rsstat_lock);
	if ((error = t_krcvudata(xprt->xp_tiptr, inudata, &type, &uderr))
								    != 0) {
		RPCLOG(1, "svc_clts_krecv: t_krcvudata: %d\n", error);
		if (error == EAGAIN) {
			INCR_COUNT(&rsstat.rsnullrecv.value.ul, &rsstat_lock);
		}
		goto bad;
	}
	if (type != T_DATA) {
		RPCLOG(1, "svc_clts_krecv: t_krcvudata: bad type %d\n", type);
		/*
		 *	Got T_UDERROR_IND
		 */
		goto bad;
	}

	RPCLOG(4, "svc_clts_krecv: t_krcvudata returned %d bytes\n",
	    inudata->udata.len);

	if (inudata->addr.len > xprt->xp_rtaddr.maxlen) {
		RPCLOG(4, "svc_clts_krecv: Bad address len %d\n",
						inudata->addr.len);
		goto bad;
	}
	bcopy(inudata->addr.buf, xprt->xp_rtaddr.buf, inudata->addr.len);
	xprt->xp_rtaddr.len = inudata->addr.len;

	if (inudata->udata.len < 4 * sizeof (u_long)) {
		RPCLOG(1, "svc_clts_krecv: bad length %d\n",
		    inudata->udata.len);

		INCR_COUNT(&rsstat.rsbadlen.value.ul, &rsstat_lock);
		goto bad;
	}
	xdrmblk_init(xdrs, inudata->udata.udata_mp, XDR_DECODE);
	TRACE_0(TR_FAC_KRPC, TR_XDR_CALLMSG_START,
		"xdr_callmsg_start:");
	if (! xdr_callmsg(xdrs, msg)) {
		TRACE_1(TR_FAC_KRPC, TR_XDR_CALLMSG_END,
			"xdr_callmsg_end:(%s)", "bad");
		RPCLOG(1, "svc_clts_krecv: bad xdr_callmsg\n", 0);
		INCR_COUNT(&rsstat.rsxdrcall.value.ul, &rsstat_lock);
		goto bad;
	}
	TRACE_1(TR_FAC_KRPC, TR_XDR_CALLMSG_END,
		"xdr_callmsg_end:(%s)", "good");
	ud->ud_xid = msg->rm_xid;
	ud->ud_inudata = inudata;

	RPCLOG(4, "svc_clts_krecv done\n", 0);

	TRACE_1(TR_FAC_KRPC, TR_SVC_CLTS_KRECV_END,
		"svc_clts_krecv_end:(%s)", "good");
	return (TRUE);
bad:
	(void) t_kfree(xprt->xp_tiptr, (char *)inudata, T_UNITDATA);
	ud->ud_inudata = NULL;

	INCR_COUNT(&rsstat.rsbadcalls.value.ul, &rsstat_lock);
	TRACE_1(TR_FAC_KRPC, TR_SVC_CLTS_KRECV_END,
		"svc_clts_krecv_end:(%s)", "bad");
	return (FALSE);
}


static void
buffree(ud)
	register struct udp_data *ud;
{
	RPCLOG(64, "buffree: (svc) entered ud %x\n", ud);
	mutex_enter(&ud->ud_flags_lock);
	ud->ud_flags &= ~UD_BUSY;
	if (ud->ud_flags & UD_WANTED) {
		ud->ud_flags &= ~UD_WANTED;
		RPCLOG(4, "buffree: (svc) waking sleeper\n", 0);
		cv_signal(&ud->ud_cv);
	}
	mutex_exit(&ud->ud_flags_lock);
}

/*
 * Send rpc reply.
 * Serialize the reply packet into the output buffer then
 * call t_ksndudata to send it.
 */
bool_t
/* ARGSUSED */
svc_clts_ksend(xprt, msg)
	register SVCXPRT		*xprt;
	struct rpc_msg			*msg;
{
	/* LINTED pointer alignment */
	register struct udp_data	*ud = (struct udp_data *)xprt->xp_p2;
	register XDR			*xdrs = &(ud->ud_xdrout);
	register int			slen;
	register int			stat = FALSE;
	struct t_kunitdata		*unitdata;
	int				error;
	mblk_t				*mp;
	extern mblk_t 			*esballoca();

	TRACE_0(TR_FAC_KRPC, TR_SVC_CLTS_KSEND_START,
		"svc_clts_ksend_start:");

	RPCLOG(4, "svc_clts_ksend %x\n", xprt);

	mutex_enter(&ud->ud_flags_lock);
	while (ud->ud_flags & UD_BUSY) {
		RPCLOG(64, "svc_clts_ksend: pid %d UD_BUSY set - sleeping\n",
		    ttoproc(curthread)->p_pid);
		ud->ud_flags |= UD_WANTED;
		cv_wait(&ud->ud_cv, &ud->ud_flags_lock);
	}
	ud->ud_flags |= UD_BUSY;
	mutex_exit(&ud->ud_flags_lock);

	ud->ud_frtn.free_func = buffree;
	ud->ud_frtn.free_arg = (char *)ud;
	mp = esballoca((unsigned char *)rpc_buffer(xprt), rpc_bufferlen(xprt),
			BPRI_LO, &ud->ud_frtn);
	if (mp == NULL) {
		buffree(ud);
		TRACE_1(TR_FAC_KRPC, TR_SVC_CLTS_KSEND_END,
			"svc_clts_ksend_end:(%s)", "mp == NULL");
		return (stat);
	}
	xdrmblk_init(xdrs, mp, XDR_ENCODE);

	msg->rm_xid = ud->ud_xid;
	TRACE_0(TR_FAC_KRPC, TR_XDR_REPLYMSG_START,
		"xdr_replymsg_start:");
	if (xdr_replymsg(xdrs, msg)) {
		TRACE_1(TR_FAC_KRPC, TR_XDR_REPLYMSG_END,
			"xdr_replymsg_end:(%s)", "good");
		slen = xmsgsize(mp);
		if ((error = t_kalloc(xprt->xp_tiptr, T_UNITDATA,
				    T_ADDR|T_UDATA, (char **)&unitdata)) != 0) {
			RPCLOG(1, "svc_clts_ksend: t_kalloc: %d\n", error);
			freemsg(mp);
		} else {
			unitdata->addr.len = xprt->xp_rtaddr.len;
			bcopy(xprt->xp_rtaddr.buf, unitdata->addr.buf,
			    unitdata->addr.len);

			unitdata->udata.udata_mp = mp;
			unitdata->udata.len = slen;

			if ((error = t_ksndudata(xprt->xp_tiptr, unitdata,
						NULL)) != 0) {
				RPCLOG(1,
				    "svc_clts_ksend: t_ksndudata: %d\n", error);
				freemsg(mp);
			} else	{
				stat = TRUE;
			}
			/*
			 *	now we have to free up the unitdata
			 */
			(void) t_kfree(xprt->xp_tiptr, (char *)unitdata,
					T_UNITDATA);
		}
	} else	{
		TRACE_1(TR_FAC_KRPC, TR_XDR_REPLYMSG_END,
			"xdr_replymsg_end:(%s)", "bad");
		RPCLOG(4, "svc_clts_ksend: xdr_replymsg failed\n", 0);
		freemsg(mp);
	}
	/*
	 * This is completely disgusting.  If public is set it is
	 * a pointer to a structure whose first field is the address
	 * of the function to free that structure and any related
	 * stuff.  (see rrokfree in nfs_xdr.c).
	 */

	if (xdrs->x_public) {
		/* LINTED pointer alignment */
		(**((int (**)())xdrs->x_public))(xdrs->x_public);
	}
	RPCLOG(4, "svc_clts_ksend done\n", 0);

	TRACE_1(TR_FAC_KRPC, TR_SVC_CLTS_KSEND_END,
		"svc_clts_ksend_end:(%s)", "done");
	return (stat);
}

/*
 * Return transport status.
 */
/*ARGSUSED*/
enum xprt_stat
svc_clts_kstat(xprt)
	SVCXPRT *xprt;
{

	return (XPRT_IDLE);
}

/*
 * Deserialize arguments.
 */
bool_t
svc_clts_kgetargs(xprt, xdr_args, args_ptr)
	SVCXPRT		*xprt;
	xdrproc_t	xdr_args;
	caddr_t		args_ptr;
{

	/* LINTED pointer alignment */
	return ((*xdr_args)(&(((struct udp_data *)(xprt->xp_p2))->ud_xdrin),
	    args_ptr));
}

bool_t
svc_clts_kfreeargs(xprt, xdr_args, args_ptr)
	SVCXPRT				*xprt;
	xdrproc_t			xdr_args;
	caddr_t				args_ptr;
{
	/* LINTED pointer alignment */
	register XDR			*xdrs;
	/* LINTED pointer alignment */
	register struct	udp_data	*ud;
	int				error;

	xdrs = &(((struct udp_data *)(xprt->xp_p2))->ud_xdrin);
	ud = (struct udp_data *)xprt->xp_p2;

	if (ud->ud_inudata)
		(void) t_kfree(xprt->xp_tiptr, (char *)ud->ud_inudata,
					    T_UNITDATA);

	ud->ud_inudata = (struct t_kunitdata *)NULL;
	if (args_ptr) {
		xdrs->x_op = XDR_FREE;
		return ((*xdr_args)(xdrs, args_ptr));
	} else {
		return (TRUE);
	}
}

/*
 * the dup cacheing routines below provide a cache of non-failure
 * transaction id's.  rpc service routines can use this to detect
 * retransmissions and re-send a non-failure response.
 */

/*
 * MAXDUPREQS is the number of cached items.  It should be adjusted
 * to the service load so that there is likely to be a response entry
 * when the first retransmission comes in.
 */
#define	MAXDUPREQS	1024

/*
 * This should be appropriately scaled to MAXDUPREQS.
 */
#define	DRHASHSZ	257

#if ((DRHASHSZ & (DRHASHSZ - 1)) == 0)
#define	XIDHASH(xid)	((xid) & (DRHASHSZ - 1))
#else
#define	XIDHASH(xid)	((xid) % DRHASHSZ)
#endif
#define	DRHASH(dr)	XIDHASH((dr)->dr_xid)
#define	REQTOXID(req)	((struct udp_data *)((req)->rq_xprt->xp_p2))->ud_xid

int	ndupreqs = 0;
int	maxdupreqs = MAXDUPREQS;
int	dupreqs = 0;
int	dupchecks = 0;
extern kmutex_t dupreq_lock;
struct dupreq *drhashtbl[DRHASHSZ];
int	drhashstat[DRHASHSZ];

static void unhash();

/*
 * drmru points to the head of a circular linked list in lru order.
 * drmru->dr_next == drlru
 */
struct dupreq *drmru;

/*
 * svc_clts_kdup searches the request cache and returns 0 if the
 * request is not found in the cache.  If it is found, then it
 * returns the state of the request (in progress or done) and
 * the status or attributes that were part of the original reply.
 *
 * NOTE: If you change the way you interpret members of the svc_req
 *	or SVCXPRT structure or use previously unused members then
 *	please verfy that NFS fast path will still correctly
 *	use this routine.
 */
int
svc_clts_kdup(req, res, size, drpp)
	register struct svc_req *req;
	caddr_t res;
	register int size;
	struct dupreq **drpp;
{
	register struct dupreq *dr;
	register u_long xid;
	u_long drhash;
	int status;

	/* LINTED pointer alignment */
	xid = REQTOXID(req);
	mutex_enter(&dupreq_lock);
	dupchecks++;
	/*
	 * Check to see whether an entry already exists in the cache.
	 */
	dr = drhashtbl[XIDHASH(xid)];
	while (dr != NULL) {
		if (dr->dr_xid == xid &&
		    dr->dr_proc == req->rq_proc &&
		    dr->dr_prog == req->rq_prog &&
		    dr->dr_vers == req->rq_vers &&
		    dr->dr_addr.len == req->rq_xprt->xp_rtaddr.len &&
		    dr->dr_status != DUP_DROP &&
		    bcmp((caddr_t)dr->dr_addr.buf,
		    (caddr_t)req->rq_xprt->xp_rtaddr.buf,
		    dr->dr_addr.len) == 0) {
			if (dr->dr_status == DUP_DONE)
				bcopy((caddr_t)dr->dr_resp.buf, res,
				    (u_int)size);
			status = dr->dr_status;
			dupreqs++;
			mutex_exit(&dupreq_lock);
			return (status);
		}
		dr = dr->dr_chain;
	}

	/*
	 * There wasn't an entry, either allocate a new one or recycle
	 * an old one.
	 */
	if (ndupreqs < maxdupreqs) {
		dr = (struct dupreq *)kmem_alloc(sizeof (*dr), KM_NOSLEEP);
		if (dr == NULL) {
			mutex_exit(&dupreq_lock);
			return (DUP_ERROR);
		}
		dr->dr_resp.buf = NULL;
		dr->dr_resp.maxlen = 0;
		dr->dr_addr.buf = NULL;
		dr->dr_addr.maxlen = 0;
		if (drmru) {
			dr->dr_next = drmru->dr_next;
			drmru->dr_next = dr;
		} else {
			dr->dr_next = dr;
		}
		ndupreqs++;
	} else {
		dr = drmru->dr_next;
		while (dr->dr_status == DUP_INPROGRESS)
			dr = dr->dr_next;
		unhash(dr);
	}
	drmru = dr;

	dr->dr_xid = xid;
	dr->dr_prog = req->rq_prog;
	dr->dr_vers = req->rq_vers;
	dr->dr_proc = req->rq_proc;
	if (dr->dr_addr.maxlen < req->rq_xprt->xp_rtaddr.len) {
		if (dr->dr_addr.buf != NULL)
			kmem_free((caddr_t)dr->dr_addr.buf, dr->dr_addr.maxlen);
		dr->dr_addr.maxlen = req->rq_xprt->xp_rtaddr.len;
		dr->dr_addr.buf = (char *)kmem_alloc(dr->dr_addr.maxlen,
							KM_NOSLEEP);
		if (dr->dr_addr.buf == NULL) {
			dr->dr_addr.maxlen = 0;
			dr->dr_status = DUP_DROP;
			mutex_exit(&dupreq_lock);
			return (DUP_ERROR);
		}
	}
	dr->dr_addr.len = req->rq_xprt->xp_rtaddr.len;
	bcopy((caddr_t)req->rq_xprt->xp_rtaddr.buf,
	    (caddr_t)dr->dr_addr.buf, dr->dr_addr.len);
	if (dr->dr_resp.maxlen < size) {
		if (dr->dr_resp.buf != NULL)
			kmem_free((caddr_t)dr->dr_resp.buf, dr->dr_resp.maxlen);
		dr->dr_resp.maxlen = (unsigned int)size;
		dr->dr_resp.buf = (char *)kmem_alloc((u_int)size, KM_NOSLEEP);
		if (dr->dr_resp.buf == NULL) {
			dr->dr_resp.maxlen = 0;
			dr->dr_status = DUP_DROP;
			mutex_exit(&dupreq_lock);
			return (DUP_ERROR);
		}
	}
	dr->dr_status = DUP_INPROGRESS;

	drhash = DRHASH(dr);
	dr->dr_chain = drhashtbl[drhash];
	drhashtbl[drhash] = dr;
	drhashstat[drhash]++;
	mutex_exit(&dupreq_lock);
	*drpp = dr;
	return (DUP_NEW);
}

/*
 * svc_clts_kdupdone marks the request done (DUP_DONE or DUP_DROP)
 * and stores the response.
 *
 * NOTE: If you change the way you interpret members of the svc_req
 *	or SVCXPRT structure or use previously unused members then
 *	please verfy that NFS fast path will still correctly
 *	use this routine.
 */
void
svc_clts_kdupdone(dr, res, size, status)
	register struct dupreq *dr;
	register caddr_t res;
	register int size;
	int status;
{

	if (status == DUP_DONE)
		bcopy(res, dr->dr_resp.buf, (u_int)size);
	dr->dr_status = status;
}

/*
 * This routine expects that the mutex, dupreq_lock, is already held.
 */
static void
unhash(dr)
	struct dupreq *dr;
{
	struct dupreq *drt;
	struct dupreq *drtprev = NULL;
	u_long drhash;

	ASSERT(MUTEX_HELD(&dupreq_lock));

	drhash = DRHASH(dr);
	drt = drhashtbl[drhash];
	while (drt != NULL) {
		if (drt == dr) {
			drhashstat[drhash]--;
			if (drtprev == NULL) {
				drhashtbl[drhash] = drt->dr_chain;
			} else {
				drtprev->dr_chain = drt->dr_chain;
			}
			return;
		}
		drtprev = drt;
		drt = drt->dr_chain;
	}
}
#endif	/* _KERNEL */
