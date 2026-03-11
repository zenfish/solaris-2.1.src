/*
 *
 * mp_api_otype.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file contains API functions related to the MP. For
 * each API function named tt_<name> there is a _tt_<name> function in
 * some file named api_mp_*.cc.
 */

#include "mp/mp.h"
#include "mp/mp_rpc_implement.h"
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"

/*
 * These functions differ from the usual layering in the API/MP interface.
 * Usually, we would realize the _Tt_otype and _Tt_otype_table objects on
 * the client side, with the methods split up so the client side makes
 * RPC calls and the server side does the work.  In this case, this would
 * end up caching most of the otype information in the client side, which
 * would give us cache-coherency problems we don't have time to deal with
 * right now.  So we have a simpler interface of the API routines just
 * making RPC calls to the server. RFM 11/7/90.
 */

extern _Tt_mp *_tt_mp;


int
tt_otype_deriveds_count(const char *otype)
{
	return _tt_otype_deriveds_count(otype);
}

char *
tt_otype_derived(const char *otype, int i)
{
	return _tt_otype_derived(otype,i);
}

char *
tt_otype_base(const char *otype)
{
	return _tt_otype_base(otype);
}

int
tt_otype_is_derived(const char *derivedotype, const char *baseotype)
{
	return _tt_otype_is_derived(derivedotype,baseotype);
}

int
tt_otype_osig_count(const char *otype)
{
	return _tt_otype_osig_count(otype);
}

int
tt_otype_hsig_count(const char *otype)
{
	return _tt_otype_hsig_count(otype);
}

char *
tt_otype_osig_op(const char *otype, int sig)
{
	return _tt_otype_osig_op(otype, sig);
}

char *
tt_otype_hsig_op(const char *otype, int sig)
{
	return _tt_otype_hsig_op(otype, sig);
}

int
tt_otype_osig_args_count(const char *otype, int sig)
{
	return _tt_otype_osig_args_count(otype, sig);
}

int
tt_otype_hsig_args_count(const char *otype, int sig)
{
	return _tt_otype_hsig_args_count(otype, sig);
}

Tt_mode
tt_otype_osig_arg_mode(const char *otype, int sig, int arg)
{
	return _tt_otype_osig_arg_mode(otype, sig, arg);
}

Tt_mode
tt_otype_hsig_arg_mode(const char *otype, int sig, int arg)
{
	return _tt_otype_hsig_arg_mode(otype, sig, arg);
}

char *
tt_otype_osig_arg_type(const char *otype, int sig, int arg)
{
	return _tt_otype_osig_arg_type(otype, sig, arg);
}

char *
tt_otype_hsig_arg_type(const char *otype, int sig, int arg)
{
	return _tt_otype_hsig_arg_type(otype, sig, arg);
}


/*
 * otype retrieval functions
 */

int
_tt_otype_deriveds_count(const char * otype)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	INT_INITCHECK;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	d_session->call(TT_RPC_OTYPE_DERIVEDS_COUNT,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return error_int(result.status);
	} else {
		return result.int_val;
	}
}


char *
_tt_otype_derived(const char * otype, int i)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;
	
	PTR_INITCHECK(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	args.base_otid = otype;
	args.num = i;
	d_session->call(TT_RPC_OTYPE_DERIVED,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (char *)error_pointer(result.status);
	} else {
		return _tt_strdup(result.str_val);
	}
}

char *
_tt_otype_base(const char *otype)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	PTR_INITCHECK(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.derived_otid = otype;
	d_session->call(TT_RPC_OTYPE_BASE,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (char *)error_pointer(result.status);
	} else {	
		return _tt_strdup(result.str_val);
	}
}

int
_tt_otype_is_derived(const char *derivedotype,
		     const char *baseotype)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	INT_INITCHECK;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.derived_otid = derivedotype;
	args.base_otid = baseotype;
	
	d_session->call(TT_RPC_OTYPE_IS_DERIVED,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return 0;	// Predicates that return failure are a pain
	} else {
		return result.int_val;
	}
}

int
_tt_otype_osig_count(const char *otype)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	INT_INITCHECK;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	
	d_session->call(TT_RPC_OTYPE_OSIG_COUNT,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return error_int(result.status);
	} else {
		return result.int_val;
	}
}

int
_tt_otype_hsig_count(const char *otype)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	INT_INITCHECK;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	
	d_session->call(TT_RPC_OTYPE_HSIG_COUNT,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return error_int(result.status);
	} else {
		return result.int_val;
	}
}

char *
_tt_otype_osig_op(const char *otype, int sig)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	PTR_INITCHECK(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	
	d_session->call(TT_RPC_OTYPE_OSIG_OP,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (char *)error_pointer(result.status);
	} else {
		return result.str_val;
	}
}

char *
_tt_otype_hsig_op(const char *otype, int sig)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	PTR_INITCHECK(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	
	d_session->call(TT_RPC_OTYPE_HSIG_OP,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (char *)error_pointer(result.status);
	} else {
		return result.str_val;
	}
}

int
_tt_otype_osig_args_count(const char *otype, int sig)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	INT_INITCHECK;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	
	d_session->call(TT_RPC_OTYPE_OSIG_ARGS_COUNT,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return error_int(result.status);
	} else {
		return result.int_val;
	}
}

int
_tt_otype_hsig_args_count(const char *otype, int sig)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	INT_INITCHECK;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	
	d_session->call(TT_RPC_OTYPE_HSIG_ARGS_COUNT,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return error_int(result.status);
	} else {
		return result.int_val;
	}
}

Tt_mode
_tt_otype_osig_arg_mode(const char *otype, int sig, int arg)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	ENUM_INITCHECK(Tt_mode);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	args.num2 = arg;
	
	d_session->call(TT_RPC_OTYPE_OSIG_ARG_MODE,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (Tt_mode)error_int(result.status);
	} else {
		return (Tt_mode)result.int_val;
	}
}

Tt_mode
_tt_otype_hsig_arg_mode(const char *otype, int sig, int arg)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	ENUM_INITCHECK(Tt_mode);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	args.num2 = arg;
	
	d_session->call(TT_RPC_OTYPE_HSIG_ARG_MODE,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (Tt_mode)error_int(result.status);
	} else {
		return (Tt_mode)result.int_val;
	}
}

char *
_tt_otype_osig_arg_type(const char *otype, int sig, int arg)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	PTR_INITCHECK(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	args.num2 = arg;
	
	d_session->call(TT_RPC_OTYPE_OSIG_ARG_TYPE,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (char *)error_pointer(result.status);
	} else {
		return result.str_val;
	}
}

char *
_tt_otype_hsig_arg_type(const char *otype, int sig, int arg)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	PTR_INITCHECK(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.base_otid = otype;
	args.num = sig;
	args.num2 = arg;
	
	d_session->call(TT_RPC_OTYPE_HSIG_ARG_TYPE,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	if (result.status!=TT_OK) {
		return (char *)error_pointer(result.status);
	} else {
		return result.str_val;
	}
}

/* 
 * Check to see if the given typename is a valid otype by getting its
 * base class.  If the otype doesn't exist, an error will be returned.
 */
Tt_status
_tt_valid_otype(const char *otype)
{
	_Tt_otype_args args;
	_Tt_rpc_result result;
	_Tt_session_ptr d_session;

	d_session = _tt_mp->default_c_procid()->default_session();
	
	args.derived_otid = otype;
	d_session->call(TT_RPC_OTYPE_BASE,
			 (xdrproc_t)tt_xdr_otype_args,
			 (char *)&args,
			 (xdrproc_t)tt_xdr_rpc_result,
			 (char *)&result);
	return result.status;
}
