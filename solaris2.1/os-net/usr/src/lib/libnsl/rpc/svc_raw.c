/*
 * Copyright (c) 1984-1991 by Sun Microsystems Inc.
 */

#ident	"@(#)svc_raw.c	1.9	92/07/14 SMI"

#if !defined(lint) && defined(SCCSIDS)
static char sccsid[] = "@(#)svc_raw.c 1.25 89/01/31 Copyr 1984 Sun Micro";
#endif

/*
 * svc_raw.c,   This a toy for simple testing and timing.
 * Interface to create an rpc client and server in the same UNIX process.
 * This lets us similate rpc and get rpc (round trip) overhead, without
 * any interference from the kernal.
 *
 */

#include <rpc/rpc.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <rpc/raw.h>
#ifndef UDPMSGSIZE
#define	UDPMSGSIZE 8800
#endif

/*
 * This is the "network" that we will be moving data over
 */
static struct svc_raw_private {
	char	*raw_buf;	/* should be shared with the cl handle */
	SVCXPRT	server;
	XDR	xdr_stream;
	char	verf_body[MAX_AUTH_BYTES];
} *svc_raw_private;

static struct xp_ops *svc_raw_ops();
extern char *calloc();

SVCXPRT *
svc_raw_create()
{
	register struct svc_raw_private *srp = svc_raw_private;

	trace1(TR_svc_raw_create, 0);
	if (srp == NULL) {
		srp = (struct svc_raw_private *)calloc(1, sizeof (*srp));
		if (srp == NULL) {
			trace1(TR_svc_raw_create, 1);
			return ((SVCXPRT *)NULL);
		}
		if (_rawcombuf == NULL)
			_rawcombuf = (char *)calloc(UDPMSGSIZE, sizeof (char));
		srp->raw_buf = _rawcombuf; /* Share it with the client */
		svc_raw_private = srp;
	}
	srp->server.xp_fd = FD_SETSIZE;
	srp->server.xp_port = 0;
	srp->server.xp_p3 = NULL;
	srp->server.xp_ops = svc_raw_ops();
	srp->server.xp_verf.oa_base = srp->verf_body;
	xdrmem_create(&srp->xdr_stream, srp->raw_buf, UDPMSGSIZE, XDR_DECODE);
	xprt_register(&srp->server);
	trace1(TR_svc_raw_create, 1);
	return (&srp->server);
}

static enum xprt_stat
svc_raw_stat(xprt)
SVCXPRT *xprt; /* args needed to satisfy ANSI-C typechecking */
{
	trace1(TR_svc_raw_stat, 0);
	trace1(TR_svc_raw_stat, 1);
	return (XPRT_IDLE);
}

static bool_t
svc_raw_recv(xprt, msg)
	SVCXPRT *xprt;
	struct rpc_msg *msg;
{
	register struct svc_raw_private *srp = svc_raw_private;
	register XDR *xdrs;

	trace1(TR_svc_raw_recv, 0);
	if (srp == NULL) {
		trace1(TR_svc_raw_recv, 1);
		return (FALSE);
	}
	xdrs = &srp->xdr_stream;
	xdrs->x_op = XDR_DECODE;
	(void) XDR_SETPOS(xdrs, 0);
	if (! xdr_callmsg(xdrs, msg)) {
		trace1(TR_svc_raw_recv, 1);
		return (FALSE);
	}
	trace1(TR_svc_raw_recv, 1);
	return (TRUE);
}

static bool_t
svc_raw_reply(xprt, msg)
	SVCXPRT *xprt;
	struct rpc_msg *msg;
{
	register struct svc_raw_private *srp = svc_raw_private;
	register XDR *xdrs;

	trace1(TR_svc_raw_reply, 0);
	if (srp == NULL) {
		trace1(TR_svc_raw_reply, 1);
		return (FALSE);
	}
	xdrs = &srp->xdr_stream;
	xdrs->x_op = XDR_ENCODE;
	(void) XDR_SETPOS(xdrs, 0);
	if (! xdr_replymsg(xdrs, msg)) {
		trace1(TR_svc_raw_reply, 1);
		return (FALSE);
	}
	(void) XDR_GETPOS(xdrs);  /* called just for overhead */
	trace1(TR_svc_raw_reply, 1);
	return (TRUE);
}

static bool_t
svc_raw_getargs(xprt, xdr_args, args_ptr)
	SVCXPRT *xprt;
	xdrproc_t xdr_args;
	caddr_t args_ptr;
{
	register struct svc_raw_private *srp = svc_raw_private;
	static bool_t dummy1;

	trace1(TR_svc_raw_getargs, 0);
	if (srp == NULL) {
		trace1(TR_svc_raw_getargs, 1);
		return (FALSE);
	}
	dummy1 = (*xdr_args)(&srp->xdr_stream, args_ptr);
	trace1(TR_svc_raw_getargs, 1);
	return (dummy1);
}

static bool_t
svc_raw_freeargs(xprt, xdr_args, args_ptr)
	SVCXPRT *xprt;
	xdrproc_t xdr_args;
	caddr_t args_ptr;
{
	register struct svc_raw_private *srp = svc_raw_private;
	register XDR *xdrs;
	static bool_t dummy2;

	trace1(TR_svc_raw_freeargs, 0);
	if (srp == NULL) {
		trace1(TR_svc_raw_freeargs, 1);
		return (FALSE);
	}
	xdrs = &srp->xdr_stream;
	xdrs->x_op = XDR_FREE;
	dummy2 = (*xdr_args)(xdrs, args_ptr);
	trace1(TR_svc_raw_freeargs, 1);
	return (dummy2);
}

static void
svc_raw_destroy(xprt)
SVCXPRT *xprt;
{
	trace1(TR_svc_raw_destroy, 0);
	trace1(TR_svc_raw_destroy, 1);
}

static struct xp_ops *
svc_raw_ops()
{
	static struct xp_ops ops;

	trace1(TR_svc_raw_ops, 0);
	if (ops.xp_recv == NULL) {
		ops.xp_recv = svc_raw_recv;
		ops.xp_stat = svc_raw_stat;
		ops.xp_getargs = svc_raw_getargs;
		ops.xp_reply = svc_raw_reply;
		ops.xp_freeargs = svc_raw_freeargs;
		ops.xp_destroy = svc_raw_destroy;
	}
	trace1(TR_svc_raw_ops, 1);
	return (&ops);
}
