/*
 * Tool Talk Database Server - dm_server_clnt.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *  This file contains the client side interface procedure for the db server.
 */

#include <dm/dm.h>
#include <rpc/rpc.h>
#include <sys/time.h>
#include <stdlib.h>
#include <memory.h>
#include <dm/dm_server.h>

/* Default timeout can be changed using clnt_control() */
static struct timeval TIMEOUT = { 25, 0 };
static _Tt_isam_results res;

#if _TT_DBSERVER

int *
_tt_min_auth_level_1(char **argp, CLIENT *clnt, clnt_stat *result)
{
	static int res;

	if (DM_DEBUG(5)) {
		printf("_tt_min_auth_level_1: entering . . .\n");
	}
	memset((char *)&res, 0, sizeof(res));
	*result = clnt_call(clnt, _TT_MIN_AUTH_LEVEL,
			    (xdrproc_t)xdr_wrapstring, argp,
			    (xdrproc_t)xdr_int, &res,
			    TIMEOUT);
	switch (*result) {
	      case RPC_SUCCESS:
		return (&res);
	      case RPC_TIMEDOUT:
		// caller handles timeouts specially.
		return (NULL);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_min_auth_level_1");
 */		
		return (NULL);
	}
}


_Tt_isam_results *
_tt_isaddindex_1(_Tt_isaddindex_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISADDINDEX,
				     (xdrproc_t)xdr__Tt_isaddindex_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isaddindex_1:");
 */
		return (NULL);
	}

}


_Tt_isam_results *
_tt_isbuild_1(_Tt_isbuild_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISBUILD,
				     (xdrproc_t)xdr__Tt_isbuild_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isbuild_1:");
 */
		return (NULL);
	}

}


_Tt_isam_results *
_tt_isclose_1(int *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISCLOSE,
				     (xdrproc_t)xdr_int, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isclose_1:");
 */
		return (NULL);
	}
}


_Tt_iscntl_results *
_tt_iscntl_1(_Tt_iscntl_args *argp, CLIENT *clnt)
{
	static _Tt_iscntl_results res;

	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISCNTL,
				     (xdrproc_t)xdr__Tt_iscntl_args, argp,
				     (xdrproc_t)xdr__Tt_iscntl_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_iscntl_1:");
 */
		return (NULL);
	}
}


_Tt_isam_results *
_tt_isdelrec_1(_Tt_isdelrec_args *argp,	CLIENT *clnt)
{
	if (DM_DEBUG(5)) {
		printf("_tt_isdelrec_1: entering . . .\n");
	}
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISDELREC,
				     (xdrproc_t)xdr__Tt_isdelrec_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isdelrec_1:");
 */
		return (NULL);
	}
}


_Tt_isam_results *
_tt_iserase_1(char **argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISERASE,
				     (xdrproc_t)xdr_wrapstring, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_iserase_1:");
 */
		return (NULL);
	}
}


_Tt_isam_results *
_tt_isopen_1(_Tt_isopen_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISOPEN,
				     (xdrproc_t)xdr__Tt_isopen_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isopen_1:");
 */
		return (NULL);
	}
}


_Tt_isread_results *
_tt_isread_1(_Tt_isread_args *argp, CLIENT *clnt)
{
	static _Tt_isread_results res;

	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISREAD,
				     (xdrproc_t)xdr__Tt_isread_args, argp,
				     (xdrproc_t)xdr__Tt_isread_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isread_1");
 */
		return (NULL);
	}
}


_Tt_isam_results *
_tt_isrewrec_1(_Tt_isrewrec_args *argp,	CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISREWREC,
				     (xdrproc_t)xdr__Tt_isrewrec_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isrewrec_1");
 */
		return (NULL);
	}
}


_Tt_isam_results *
_tt_isstart_1(_Tt_isstart_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISSTART,
				     (xdrproc_t)xdr__Tt_isstart_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_isstart_1");
 */
		return (NULL);
	}
}


_Tt_isam_results *
_tt_iswrite_1(_Tt_iswrite_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ISWRITE,
				     (xdrproc_t)xdr__Tt_iswrite_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_iswrite_1:");
 */
		return (NULL);
	}
}


_Tt_test_and_set_results *
_tt_test_and_set_1(_Tt_test_and_set_args *argp, CLIENT *clnt)
{
	static _Tt_test_and_set_results res;

	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_TEST_AND_SET,
				     (xdrproc_t)xdr__Tt_test_and_set_args, argp,
				     (xdrproc_t)xdr__Tt_test_and_set_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_test_and_set_1:");
 */
		return (NULL);
	}
	
}


_Tt_isam_results *
_tt_transaction_1(_Tt_transaction_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_TRANSACTION,
				     (xdrproc_t)xdr__Tt_transaction_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_transaction_1:");
 */
		return (NULL);
	}
}


/*
 * _tt_mfs_1()
 *	If the (char *) pointed at by the return value is non-null,
 *	the caller has to free it via
 *	xdr_free((xdrproc_t)xdr_wrapstring, *<return_val>).
 */
char **
_tt_mfs_1(char **argp, 	CLIENT *clnt)
{
	static char *res;
	res = 0;
	clnt_stat result = clnt_call(clnt, _TT_MFS,
				     (xdrproc_t)xdr_wrapstring, argp,
				     (xdrproc_t)xdr_wrapstring, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_mfs_1:");
 */
		return (NULL);
	}
}

_Tt_oidaccess_results *
_tt_getoidaccess_1(_Tt_oidaccess_args *argp, CLIENT *clnt)
{
	static _Tt_oidaccess_results res;

	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_GETOIDACCESS,
				     (xdrproc_t)xdr__Tt_oidaccess_args, argp,
				     (xdrproc_t)xdr__Tt_oidaccess_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_getoiduser:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		res.uid = 65534; // nobody.  Can't find a system define..
		return (&res);
	}
}

_Tt_isam_results *
_tt_setoiduser_1(_Tt_oidaccess_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_SETOIDUSER,
				     (xdrproc_t)xdr__Tt_oidaccess_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_setoiduser:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_isam_results *
_tt_setoidgroup_1(_Tt_oidaccess_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_SETOIDGROUP,
				     (xdrproc_t)xdr__Tt_oidaccess_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_setoidgroup:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_isam_results *
_tt_setoidmode_1(_Tt_oidaccess_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_SETOIDMODE,
				     (xdrproc_t)xdr__Tt_oidaccess_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_setoidmode:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_spec_props *
_tt_readspec_1(_Tt_spec_props *argp, CLIENT *clnt)
{
	static _Tt_spec_props res;

	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_READSPEC,
				     (xdrproc_t)xdr__Tt_spec_props, argp,
				     (xdrproc_t)xdr__Tt_spec_props, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_readspec:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_isam_results *
_tt_writespec_1(_Tt_spec_props *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_WRITESPEC,
				     (xdrproc_t)xdr__Tt_spec_props, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_writespec:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_isam_results *
_tt_addsession_1(_Tt_session_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_ADDSESSION,
				     (xdrproc_t)xdr__Tt_session_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_addsession:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_isam_results *
_tt_delsession_1(_Tt_session_args *argp, CLIENT *clnt)
{
	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_DELSESSION,
				     (xdrproc_t)xdr__Tt_session_args, argp,
				     (xdrproc_t)xdr__Tt_isam_results, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_delsession:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}

_Tt_spec_props *
_tt_gettype_1(_Tt_spec_props *argp, CLIENT *clnt)
{
	static _Tt_spec_props res;

	memset((char *)&res, 0, sizeof(res));
	clnt_stat result = clnt_call(clnt, _TT_GETTYPE,
				     (xdrproc_t)xdr__Tt_spec_props, argp,
				     (xdrproc_t)xdr__Tt_spec_props, &res,
				     TIMEOUT);
	switch (result) {
	      case RPC_SUCCESS:
		return (&res);
	      default:
/* 
 * 		clnt_perror(clnt,"_tt_gettype:");
 */
		res.result = DM_ERROR;
		res.iserrno = 0;
		return (&res);
	}
}


#endif /* _TT_DBSERVER */
