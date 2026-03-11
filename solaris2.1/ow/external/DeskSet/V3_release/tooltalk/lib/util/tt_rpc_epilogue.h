/*
 *
 * tt_rpc_epilogue.h -- Prototypes missing/bad in some versions of the rpc
 *	headers, so include this file right after including <rpc/rpc.h>.
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 */

#ifndef _TT_RPC_EPILOGUE_H
#define _TT_RPC_EPILOGUE_H

#if defined(sun) 

#include <tt_options.h>
#if !defined(EXTERN_FUNCTION)
#include <c_varieties.h>
#endif /* EXTERN_FUNCTION */

/*
 * These declarations are missing in both the SVr4 C++ header files
 * and the 4.x TIRPC toolkit.
 */
#if defined(OPT_TLI) || defined(SVR4)

EXTERN_FUNCTION ( extern int user2netname, (char [], int, char*));
EXTERN_FUNCTION ( extern int netname2user, (const char *, uid_t *, gid_t *, int *, gid_t []));
EXTERN_FUNCTION ( extern int host2netname,	( char *,char *,char *));
EXTERN_FUNCTION ( extern int authdes_getucred,	(const struct authdes_cred *, uid_t *, gid_t *, short *, gid_t *));

#endif /* OPT_TLI || SVR4 */

/*
 * These declarations are only missing in the 4.x TIRPC toolkit.
 */
#if defined(OPT_TLI) && !defined(SVR4)

EXTERN_FUNCTION ( extern int authdes_getucred, 	(struct authdes_cred*, uid_t*, gid_t*, short*, int*));

#endif /* OPT_TLI && !SVR4 */

/*
 * These declarations are only messed up in the SVr4 C++ header files.
 * See bugs 1052664, 1051283.
 */
#if defined(SVR4)

#undef clnt_create
#undef rpc_broadcast	/* Already correctly declared in tt_rpc_clnt.h */
#undef rpcb_set
#undef rpcb_unset

EXTERN_FUNCTION( extern CLIENT * clnt_create, (char *, u_long, u_long, char *));
EXTERN_FUNCTION( extern bool_t rpcb_set, (u_long, u_long, struct netconfig *, struct netbuf *));
EXTERN_FUNCTION( extern bool_t rpcb_unset, (u_long, u_long, struct netconfig *));

#endif /* SVR4 */

#endif /* defined(sun) */

#endif /* _TT_RPC_EPILOGUE_H */
