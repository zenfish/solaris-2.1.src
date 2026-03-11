/*
 *
 * mp_xdr_functions.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * This file implements any XDR functions that are needed and not
 * directly related to any object (in which case they would be
 * implemented as methods)
 */
#ifndef MP_XDR_FUNCTIONS_H
#define MP_XDR_FUNCTIONS_H
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <api/c/tt_c.h>
#include <util/tt_string.h>
#include <mp/mp_file_utils.h>
#include <mp/mp_message_utils.h>
#include <mp/mp_procid_utils.h>
#include <mp/mp_pattern_utils.h>

/* 
 * Used by the rpc call to set an fd channel on a procid.
 */
struct _Tt_fd_args: public _Tt_allocated {
	_Tt_procid_ptr	procid;
	int		fd;
	_Tt_string	start_token;
};

struct _Tt_add_pattern_args: public _Tt_allocated {
	_Tt_procid_ptr	procid;
	_Tt_pattern_ptr	pattern;
};

struct _Tt_del_pattern_args: public _Tt_allocated {
	_Tt_procid_ptr	procid;
	_Tt_string	pattern_id;
};

struct _Tt_declare_ptype_args: public _Tt_allocated {
	_Tt_procid_ptr	procid;
	_Tt_string	ptid;
};

struct _Tt_update_args: public _Tt_allocated {
	_Tt_message_ptr	message;
	Tt_state	newstate;
};

struct _Tt_prop_args: public _Tt_allocated {
	_Tt_string	prop;
	_Tt_string	value;
	int		num;
};

struct _Tt_otype_args: public _Tt_allocated {
	_Tt_string	base_otid;	
	_Tt_string	derived_otid;
	int		num;
	int		num2;
};

struct _Tt_rpc_result: public _Tt_allocated {
	Tt_status	status;
	_Tt_string	str_val;
	int		int_val;
};

struct _Tt_file_join_args: public _Tt_allocated {
	_Tt_procid_ptr	procid;
	_Tt_string	path;
};

struct _Tt_next_message_args: public _Tt_allocated {
	_Tt_message_list_ptr	msgs;
	int			clear_signal;
};

struct _Tt_dispatch_reply_args: public _Tt_allocated {
	Tt_status		status;
	_Tt_qmsg_info_ptr	qmsg_info;
};

bool_t		tt_xdr_bstring(XDR *xdrs, char **bstrp);
bool_t		tt_xdr_fd_args(XDR *xdrs, _Tt_fd_args *args);
bool_t		tt_xdr_declare_ptype_args(XDR *xdrs,
					  _Tt_declare_ptype_args
					  *args);
bool_t		tt_xdr_file_join_args(XDR *xdrs, _Tt_file_join_args *args);
bool_t		tt_xdr_prop_args(XDR *xdrs, _Tt_prop_args *args);
bool_t		tt_xdr_add_pattern_args(XDR *xdrs,
					_Tt_add_pattern_args *args);
bool_t		tt_xdr_del_pattern_args(XDR *xdrs,
					_Tt_del_pattern_args *args);
bool_t		tt_xdr_otype_args(XDR *xdrs, _Tt_otype_args *args);
bool_t		tt_xdr_rpc_result(XDR *xdrs, _Tt_rpc_result *args);
bool_t		tt_xdr_update_args(XDR *xdrs, _Tt_update_args *args);
bool_t		tt_xdr_next_message_args(XDR *xdrs,
					 _Tt_next_message_args *args);
bool_t		tt_xdr_dispatch_reply_args(XDR *xdrs,
					   _Tt_dispatch_reply_args *args);
#endif				/*  MP_XDR_FUNCTIONS_H */


