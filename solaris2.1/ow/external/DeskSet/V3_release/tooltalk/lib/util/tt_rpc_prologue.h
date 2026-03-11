/*
 *
 * tt_rpc_prologue.h -- Prototypes missing/bad in some versions of the rpc
 *	headers, so include this file right before including <rpc/rpc.h>.
 *	Then, include <util/tt_rpc_epilogue.h>.
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 */

#ifndef _TT_RPC_PROLOGUE_H
#define _TT_RPC_PROLOGUE_H

#if defined(sun)

#include <util/tt_rpc_xdr.h>
#include <util/tt_rpc_auth.h>
#include <util/tt_rpc_clnt.h>
#include <util/tt_rpc_svc.h>

#if defined(SVR4)

/*
 * Starting in SunOS 5.0, C++ isn't responsible for prototyping
 * header files.  See bugs 1052664, 1051283.
 */
#define clnt_create		_Tt_unused_clnt_create
#define rpc_broadcast		_Tt_unused_rpc_broadcast
#define rpcb_set		_Tt_unused_rpcb_set
#define rpcb_unset		_Tt_unused_rpcb_unset

#endif /* SVR4 */

#endif /* defined(sun) */

#endif /* _TT_RPC_PROLOGUE_H */
