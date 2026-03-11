/*
 *
 * mp_rpc_implement.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef _MP_RPC_IMPLEMENT_H
#define _MP_RPC_IMPLEMENT_H

/*
 * Current rpc version
 */
#define TT_RPC_VERSION	2
#define TT_XDR_VERSION	2

/* 
 * Default timeout for RPC requests (in seconds).
 * Use a very large value to indicate almost infinity.
 * In addition to accommodating a loaded ttsession, it will also
 * facilitate debugging.  
 * ONE HUNDRED MILLION IS THE MAXIMUM PERMITTED VALUE
 * ON SunOS 4.1.  Use ONE MILLION to leave room for possible weird system
 * dependencies.  That will still allow the sender to wait a patient 11.6 days.
 */
#define TT_RPC_TMOUT		1000000

/*
 * RPC procedure numbers
 */
/* 
 * Note that each rpc procedure number cannot be re-used. Adding a new
 * rpc procedure thus means allocating a new number below (and then
 * bumping up TT_RPC_LAST) and adding the dispatch function to the
 * _tt_rpc_dispatch_table in mp_rpc_implement.cc. The only exception
 * to this is TT_RPC_VRFY_SESSION which has an out-of-sequence rpc
 * number (it is chosen to minimize the likelyhood of being implemented
 * by another program since the purpose of it is to identify a tooltalk
 * session.)
 */
enum _Tt_rpc_procedure_number {
	TT_RPC_NULLPROC		=	0, 
	TT_RPC_DISPATCH		=	1,
	TT_RPC_UPDATE_MSG	=	2,
	TT_RPC_JOIN_FILE	=	3,
	TT_RPC_QUIT_FILE	=	4,
	TT_RPC_JOIN_SESSION	=	5,
	TT_RPC_QUIT_SESSION	=	6,
	TT_RPC_NEXT_MESSAGE	=	7,
	TT_RPC_ADD_PATTERN	=	8,
	TT_RPC_DEL_PATTERN	=	9,
	TT_RPC_DECLARE_PTYPE	=	10,
	TT_RPC_SET_FD_CHANNEL	=	11,
	TT_RPC_SET_PROP		=	12,
	TT_RPC_ADD_PROP		=	13,
	TT_RPC_GET_PROP		=	14,
	TT_RPC_PROP_COUNT	=	15,
	TT_RPC_PROP_NAME	=	16,
	TT_RPC_PROP_NAMES_COUNT	=	17,
	TT_RPC_ALLOC_PROCID_KEY	=	18,
	TT_RPC_CLOSE_PROCID	=	19,
	TT_RPC_OTYPE_DERIVEDS_COUNT =	20,
	TT_RPC_OTYPE_DERIVED	=	21,
	TT_RPC_OTYPE_BASE	=	22,
	TT_RPC_OTYPE_IS_DERIVED	=	23,
	TT_RPC_OTYPE_OSIG_COUNT =	24,
	TT_RPC_OTYPE_HSIG_COUNT =	25,
	TT_RPC_OTYPE_OSIG_OP	=	26,
	TT_RPC_OTYPE_HSIG_OP	=	27,
	TT_RPC_OTYPE_OSIG_ARGS_COUNT =	28,
	TT_RPC_OTYPE_HSIG_ARGS_COUNT =	29,
	TT_RPC_OTYPE_OSIG_ARG_MODE =	30,
	TT_RPC_OTYPE_HSIG_ARG_MODE =	31,
	TT_RPC_OTYPE_OSIG_ARG_TYPE =	32,
	TT_RPC_OTYPE_HSIG_ARG_TYPE =	33,
	TT_RPC_HDISPATCH	=	34,
	TT_RPC_HUPDATE_MSG	=	35,

	/* version 2 numbers */

	TT_RPC_DISPATCH_2	=	36,
	TT_RPC_UPDATE_MSG_2	=	37,
	TT_RPC_MSGREAD_2	=	38,

	TT_RPC_LAST		=	39,

	TT_RPC_VRFY_SESSION	=	400
};

void _tt_service_rpc(svc_req *rqstp, SVCXPRT *transp);
#endif				/* _MP_RPC_IMPLEMENT_H */

