/*
 *
 * tt_xdr_utils.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <util/tt_xdr_utils.h>
#include <memory.h>

#if defined(sgi)

/* current SGI xdrproc_t typedef is bool_t (*xdrproc_t)() */
/* Should be bool_t (*xdrproc_t)(XDR *, caddr_t *) */

	typedef bool_t (*local_xdrproc_t)(XDR *, caddr_t *);
	
#else

	typedef xdrproc_t local_xdrproc_t;

#endif	


static bool_t
tt_x_putlong(XDR *xp, long *)
{
    xp->x_handy += 4;
    return TRUE;
}

static bool_t
tt_x_putbytes(XDR *xp, void *, u_int len)
{
    xp->x_handy += RNDUP (len);
    return TRUE;
}

static long *
tt_x_inline(XDR *xp, int len)
{
	/* Be paranoid -- some code really expects inline to
	 * always succeed, so we keep a small buffer around
	 * just in case.  Not too paranoid, though -- it's
	 * legal to not support inline!
	 */
    if (len > 0 && len < (int) xp->x_base) {
	xp->x_handy += RNDUP (len);
	return (long *) xp->x_private;
    } else
	return 0;
}


unsigned long
tt_xdr_sizeof(xdrproc_t f, void *data)
{
	XDR *x;

	x = tt_xdr_size_stream();

	if ((*(local_xdrproc_t)f) (x, (caddr_t *)data) == TRUE) {
		return (unsigned) x->x_handy;
	} else {
		return 0;
	}
}


XDR *
tt_xdr_size_stream()
{
	static XDR x;
#if defined(sgi)
/* SGI's cfront (2.0)  doesn't like the qualified name.  Try unqualified and
 * hope it gets the right one.  This ifdef probably can be removed
 * once SGI moves to cfront 3.0.
 */
	static xdr_ops ops;
#else
	static XDR::xdr_ops ops;
#endif	
	static long buf [5];

	memset ((char *)&ops, 0, sizeof ops);
#if defined(sgi)
	ops.x_putlong = tt_x_putlong;
	ops.x_putbytes = tt_x_putbytes;
	ops.x_inline = tt_x_inline;
#else
	ops.x_putlong = (int (*)(...))tt_x_putlong;
	ops.x_putbytes = (int (*)(...))tt_x_putbytes;
	ops.x_inline = (long *(*)(...))tt_x_inline;
#endif	
	x.x_op = XDR_ENCODE;
	x.x_ops = &ops;
	x.x_handy = 0;
	x.x_private = (caddr_t) buf;
	x.x_base = (caddr_t) sizeof buf;

	return(&x);
}
