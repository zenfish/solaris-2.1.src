/*
 *
 * mp_rpc_implement.cc -- implementation of RPC functions
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file implements the RPC wrapper functions for each RPC
 * procedure number. The responsibility of each wrapper is to decode and
 * encode argumetns and results and invoke the right methods
 * corresponding to each activity.
 *
 */
#include <tt_options.h>
#include <util/tt_xdr_version.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <mp/mp_global.h>
#include <mp/mp_file.h>
#include <mp/mp_mp.h>
#include <mp/mp_message.h>
#include <mp/mp_otype.h>
#include <mp/mp_signature.h>
#include <mp/mp_arg.h>
#include <mp/mp_pattern.h>
#include <mp/mp_procid.h>
#include <mp/mp_rpc_fns.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_xdr_functions.h>
#include <util/tt_trace.h>
#if defined(OPT_TLI) && ! defined(SVR4)
#include <util/tt_rpc_bandaid.h>
#endif /* OPT_TLI */

static	uid_t	req_auth_uid;
static	gid_t	req_auth_gid;
static	short	req_auth_gidlen;

// authdes_getucred() in 4.x is declared to take int* instead of gid_t*
#if defined(SVR4)
static	gid_t	req_auth_gids[10];
#define RPC_ARG_T	caddr_t
#else
static	int	req_auth_gids[10];
#define RPC_ARG_T	char *
#endif /* SVR4 */


void _tt_rpc_nullproc(SVCXPRT *); 
void _tt_rpc_dispatch(SVCXPRT *);
void _tt_rpc_update_msg(SVCXPRT *);
void _tt_rpc_join_file(SVCXPRT *);
void _tt_rpc_quit_file(SVCXPRT *);
void _tt_rpc_join_session(SVCXPRT *);
void _tt_rpc_quit_session(SVCXPRT *);
void _tt_rpc_next_message(SVCXPRT *);
void _tt_rpc_add_pattern(SVCXPRT *);
void _tt_rpc_del_pattern(SVCXPRT *);
void _tt_rpc_declare_ptype(SVCXPRT *);
void _tt_rpc_set_fd_channel(SVCXPRT *);
void _tt_rpc_set_prop(SVCXPRT *);
void _tt_rpc_add_prop(SVCXPRT *);
void _tt_rpc_get_prop(SVCXPRT *);
void _tt_rpc_prop_count(SVCXPRT *);
void _tt_rpc_prop_name(SVCXPRT *);
void _tt_rpc_prop_names_count(SVCXPRT *);
void _tt_rpc_alloc_procid_key(SVCXPRT *);
void _tt_rpc_close_procid(SVCXPRT *);
void _tt_rpc_otype_deriveds_count(SVCXPRT *);
void _tt_rpc_otype_derived(SVCXPRT *);
void _tt_rpc_otype_base(SVCXPRT *);
void _tt_rpc_otype_is_derived(SVCXPRT *);
void _tt_rpc_otype_osig_count(SVCXPRT *);
void _tt_rpc_otype_hsig_count(SVCXPRT *);
void _tt_rpc_otype_osig_op(SVCXPRT *);
void _tt_rpc_otype_hsig_op(SVCXPRT *);
void _tt_rpc_otype_osig_args_count(SVCXPRT *);
void _tt_rpc_otype_hsig_args_count(SVCXPRT *);
void _tt_rpc_otype_osig_arg_mode(SVCXPRT *);
void _tt_rpc_otype_hsig_arg_mode(SVCXPRT *);
void _tt_rpc_otype_osig_arg_type(SVCXPRT *);
void _tt_rpc_otype_hsig_arg_type(SVCXPRT *);
void _tt_rpc_hdispatch(SVCXPRT *);
void _tt_rpc_hupdate_msg(SVCXPRT *);
void _tt_rpc_get_omap(SVCXPRT *);
void _tt_rpc_add_omap(SVCXPRT *);
void _tt_rpc_dispatch_2(SVCXPRT *);
void _tt_rpc_update_msg_2(SVCXPRT *);
void _tt_rpc_msgread_2(SVCXPRT *);

typedef	void (*_Tt_rpc_stub)(SVCXPRT *);
/* 
 * Dispatch table for rpc procedures. Note that the position of the
 * dispatch functions must correspond to the _Tt_rpc_procedure number
 * enum. 
 */
const _Tt_rpc_stub	_tt_rpc_dispatch_table[TT_RPC_LAST] = {
	0, 				/* 0 */
	_tt_rpc_dispatch,		/* 1 */
	_tt_rpc_update_msg,		/* 2 */
	_tt_rpc_join_file,		/* 3 */
	_tt_rpc_quit_file,		/* 4 */
	_tt_rpc_join_session,		/* 5 */
	_tt_rpc_quit_session,		/* 6 */
	_tt_rpc_next_message,		/* 7 */
	_tt_rpc_add_pattern,		/* 8 */
	_tt_rpc_del_pattern,		/* 9 */
	_tt_rpc_declare_ptype,		/* 10 */
	_tt_rpc_set_fd_channel,		/* 11 */
	_tt_rpc_set_prop,		/* 12 */
	_tt_rpc_add_prop,		/* 13 */
	_tt_rpc_get_prop,		/* 14 */
	_tt_rpc_prop_count,		/* 15 */
	_tt_rpc_prop_name,		/* 16 */
	_tt_rpc_prop_names_count,	/* 17 */
	_tt_rpc_alloc_procid_key,	/* 18 */
	_tt_rpc_close_procid,		/* 19 */
	_tt_rpc_otype_deriveds_count,	/* 20 */
	_tt_rpc_otype_derived,		/* 21 */
	_tt_rpc_otype_base,		/* 22 */
	_tt_rpc_otype_is_derived,	/* 23 */
	_tt_rpc_otype_osig_count,	/* 24 */
	_tt_rpc_otype_hsig_count,	/* 25 */
	_tt_rpc_otype_osig_op,		/* 26 */
	_tt_rpc_otype_hsig_op,		/* 27 */
	_tt_rpc_otype_osig_args_count,	/* 28 */
	_tt_rpc_otype_hsig_args_count,	/* 29 */
	_tt_rpc_otype_osig_arg_mode,	/* 30 */
	_tt_rpc_otype_hsig_arg_mode,	/* 31 */
	_tt_rpc_otype_osig_arg_type,	/* 32 */
	_tt_rpc_otype_hsig_arg_type,	/* 33 */
	_tt_rpc_hdispatch,		/* 34 */
	_tt_rpc_hupdate_msg,		/* 35 */
	_tt_rpc_dispatch_2,		/* 36 */
	_tt_rpc_update_msg_2,		/* 37 */
	_tt_rpc_msgread_2		/* 38 */
};



/* 
 * Called when a sender sends a message to the server. 
 */
void
_tt_rpc_dispatch(SVCXPRT *transp)
{
	_Tt_s_message_ptr		msg;
	Tt_status			status;
	_Tt_dispatch_reply_args		args;

	msg = new _Tt_s_message();
	if (!_tt_svc_getargs(transp,
			     (xdrproc_t)tt_xdr_message,
			     (char *)&msg)) {
		svcerr_decode(transp);
		return;
	}

	args.status = TT_OK; // XXX:any errors are reported asynchronously

	if (_tt_mp->active_messages > _tt_s_mp->max_active_messages) {
		args.status = TT_ERR_OVERFLOW;
	} else {
		// dispatch the message so that any information regarding
		// scope, and queueing can be relayed back to the sender.
		status = msg->dispatch();
		msg->qmsg_info(args.qmsg_info);
	}
	if (msg->scope() != TT_SESSION) {
		// if no file-scope patterns exist for this file then
		// return an error to allow the client to remove this
		// session from the file's scope.
		if (! _tt_s_mp->in_file_scope(msg->file())) {
			args.status = TT_ERR_FILE;
		}
	}
	if (!svc_sendreply(transp,
			   (xdrproc_t)tt_xdr_dispatch_reply_args,
			   (RPC_ARG_T)&args)) {
		return;
	}

	if ((args.status == TT_OK || args.status == TT_ERR_FILE)
	    && msg->paradigm() != TT_HANDLER) {
		// now deliver the message
		msg->deliver_to_observers_and_handlers();
	}
}


/* 
 * Called when a sender sends a session-scoped message to the server. 
 */
void
_tt_rpc_dispatch_2(SVCXPRT *transp)
{
	_Tt_s_message_ptr		msg;

	msg = new _Tt_s_message();
	if (!_tt_svc_getargs(transp,
			     (xdrproc_t)tt_xdr_message,
			     (char *)&msg)) {
		svcerr_decode(transp);
		return;
	}
	// dispatch the message so that any information regarding
	// scope, and queueing can be relayed back to the sender.
	(void)msg->dispatch();
	if (msg->paradigm() != TT_HANDLER) {
		// now deliver the message
		msg->deliver_to_observers_and_handlers();
	}
}



/* 
 * Called when a handler updates a message in any way (ie. state change)
 */
void
_tt_rpc_update_msg(SVCXPRT *transp)
{
	_Tt_procid_ptr			proc;
	Tt_status			status;
	int				remote_msg = 0;
	
	if (!_tt_svc_getargs(transp,
			     (xdrproc_t)tt_xdr_update_args,
			     (char *)&(_tt_s_mp->update_args))) {
		svcerr_decode(transp);
		return;
	}
	
	if (_tt_s_mp->find_proc((_tt_s_mp->update_args.message)->handler(),
				proc, 0)) {
		status = TT_OK;
	} else {
		status = TT_ERR_PROCID;
	}
	
 	if (svc_sendreply(transp,
 			  (xdrproc_t)xdr_int,
 			  (RPC_ARG_T)&status) == 0) {
 		return;
 	}
	
	if (status == TT_OK) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		(void)sp->update_message(_tt_s_mp->update_args.message,
					 _tt_s_mp->update_args.newstate);
	}
}


/* 
 * Called when a handler updates a message in any way (ie. state change)
 */
void
_tt_rpc_update_msg_2(SVCXPRT *transp)
{
	_Tt_procid_ptr			proc;
	Tt_status			status;
	int				remote_msg = 0;
	
	if (!_tt_svc_getargs(transp,
			     (xdrproc_t)tt_xdr_update_args,
			     (char *)&(_tt_s_mp->update_args))) {
		svcerr_decode(transp);
		return;
	}
	
	if (_tt_s_mp->find_proc((_tt_s_mp->update_args.message)->handler(),
				proc, 0)) {
		status = TT_OK;
	} else {
		status = TT_ERR_PROCID;
	}
	
	if (status == TT_OK) {
		if ((_tt_s_mp->update_args.message)->is_observer()) {
			(_tt_s_mp->update_args.message)->clr_observer_procid();
		}
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		(void)sp->update_message(_tt_s_mp->update_args.message,
					 _tt_s_mp->update_args.newstate);
	}
}


/* 
 * Called when a process joins a file.
 */
void
_tt_rpc_join_file(SVCXPRT *transp)
{
	_Tt_file_join_args	args;
	_Tt_procid_ptr		proc;
	Tt_status		status;
	_Tt_file_ptr		fptr;
	
	if (! _tt_svc_getargs(transp, (xdrproc_t)tt_xdr_file_join_args,
			      (char *)&args)) {
		svcerr_decode(transp);
	}
	if (_tt_s_mp->find_proc(args.procid, proc, 1)) {
		fptr = new _Tt_file(args.path);
		status = fptr->s_join(proc);
	} else {
		status = TT_ERR_PROCID;
	}
	(void)svc_sendreply(transp, (xdrproc_t)xdr_int, (RPC_ARG_T)&status);
}


/* 
 * Called when a process quits a file.
 */
void
_tt_rpc_quit_file(SVCXPRT *transp)
{
	_Tt_file_join_args	args;
	_Tt_procid_ptr		proc;
	Tt_status		status;
	_Tt_file_ptr		fptr;
	
	if (! _tt_svc_getargs(transp, (xdrproc_t)tt_xdr_file_join_args,
			      (char *)&args)) {
		svcerr_decode(transp);
	}
	
	if (_tt_s_mp->find_proc(args.procid, proc, 1)) {
		fptr = new _Tt_file(args.path);
		status = fptr->s_quit(proc);
	} else {
		status = TT_ERR_PROCID;
	}
	(void)svc_sendreply(transp, (xdrproc_t)xdr_int, (RPC_ARG_T)&status);
}

/* 
 * Called when a procid joins a session.
 */
void
_tt_rpc_join_session(SVCXPRT *transp)
{
	_Tt_procid_ptr		cproc;
	_Tt_procid_ptr		proc;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_procid,
			      (char *)&cproc)) {
		svcerr_decode(transp);
		return;
	}
	if (_tt_s_mp->find_proc(cproc, proc, 1)) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		if (cproc->start_token().len() != 0) {
			sp->set_start_token(cproc->start_token());
		}
		status = _tt_mp->initial_session->s_join(proc);
	} else {
		status = TT_ERR_PROCID;
	}
	
	if (svc_sendreply(transp, (xdrproc_t)xdr_int, (RPC_ARG_T)&status) == 0) {
		return;
	}
}


/* 
 * Called when a procid quits a session.
 */
void
_tt_rpc_quit_session(SVCXPRT *transp)
{
	_Tt_procid_ptr		cproc;
	_Tt_procid_ptr		proc;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_procid,
			      (char *)&cproc)) {
		svcerr_decode(transp);
		return;
	}
	if (_tt_s_mp->find_proc(cproc, proc, 1)) {
		status = _tt_mp->initial_session->s_quit(proc);
	} else {
		status = TT_ERR_PROCID;
	}
	
	if (svc_sendreply(transp, (xdrproc_t)xdr_int, (RPC_ARG_T)&status) == 0) {
		return;
	}
}


/* 
 * Called when a procid wants to retrieve the next undelivered message
 * for it.
 */
void
_tt_rpc_next_message(SVCXPRT *transp)
{
	_Tt_procid_ptr		cproc;
	_Tt_next_message_args	args;
	_Tt_procid_ptr		proc;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_procid,
			      (char *)&cproc)) {
		svcerr_decode(transp);
		return;
	}
	// default is to tell client to clear fd, that way in case of
	// any errors, at least the client won't loop.
	args.clear_signal = 1;
	args.msgs = (_Tt_message_list *)0;
	if (_tt_s_mp->find_proc(cproc, proc, 0)) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		sp->next_message(args);
	}
	
	if (svc_sendreply(transp,
			  (xdrproc_t)tt_xdr_next_message_args,
			  (RPC_ARG_T)&args) == 0) {
		return;
	}
}


/* 
 * Called when a procid wants to register a new pattern.
 */
void
_tt_rpc_add_pattern(SVCXPRT *transp)
{
	_Tt_procid_ptr		proc;
	_Tt_add_pattern_args	args;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_add_pattern_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	if (_tt_s_mp->find_proc(args.procid, proc, 1)) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		status = sp->add_pattern(args.pattern);
	} else {
		status = TT_ERR_PROCID;
	}
	
	if (svc_sendreply(transp,(xdrproc_t)xdr_int,(RPC_ARG_T)&status) == 0) {
		return;
	}
}


/* 
 * Called when a procid wants to unregister a pattern with the server.
 */
void
_tt_rpc_del_pattern(SVCXPRT *transp)
{
	_Tt_procid_ptr		proc;
	_Tt_del_pattern_args	args;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_del_pattern_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	if (_tt_s_mp->find_proc(args.procid, proc, 1)) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		status = sp->del_pattern(args.pattern_id);
	} else {
		status = TT_ERR_PROCID;
	}
	
	if (svc_sendreply(transp,(xdrproc_t)xdr_int,(RPC_ARG_T)&status) == 0) {
		return;
	}
}



/* 
 * Called by a procid to declare a ptype.
 */
void
_tt_rpc_declare_ptype(SVCXPRT *transp)
{
	_Tt_declare_ptype_args	args;
	_Tt_procid_ptr		proc;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_declare_ptype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	if (_tt_s_mp->find_proc(args.procid, proc, 1)) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		status = sp->declare_ptype(args.ptid);
	} else {
		status = TT_ERR_PROCID;
	}	
	
	if (svc_sendreply(transp,(xdrproc_t)xdr_int,(RPC_ARG_T)&status) == 0) {
		return;
	}
}


/* 
 * Called by a procid to notify the server of its fd signalling channel. 
 */
void
_tt_rpc_set_fd_channel(SVCXPRT *transp)
{
	_Tt_fd_args		fd_args;
	_Tt_procid_ptr		proc;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_fd_args,
			      (char *)&fd_args)) {
		svcerr_decode(transp);
		return;
	}
	
	if (_tt_s_mp->find_proc(fd_args.procid, proc, 1)) {
		status = TT_OK;
	} else {
		status = TT_ERR_PROCID;
	}
	
	//
	// Note: it's important to reply immediately here because
	// setting up the channel involves connecting to the socket
	// on the client side so if we attempted to reply after
	// the operation then we would get deadlock.
	//
	if (svc_sendreply(transp,
			  (xdrproc_t)xdr_int,
			  (RPC_ARG_T)&status) == 0) {
		return;
	}
	
	if (status == TT_OK) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		sp->set_start_token(fd_args.start_token);
		sp->set_fd_channel(fd_args.fd);
	}
}


/* 
 * Set the value of a session property
 */
void
_tt_rpc_set_prop(SVCXPRT *transp)
{
	_Tt_prop_args		args;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_prop_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	status = _tt_mp->initial_session->s_setprop(args.prop, args.value);
	
	if (svc_sendreply(transp,(xdrproc_t)xdr_int,(RPC_ARG_T)&status) == 0) {
		return;
	}
}

/* 
 * Add a value to a session property
 */
void
_tt_rpc_add_prop(SVCXPRT *transp)
{
	_Tt_prop_args		args;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_prop_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	status = _tt_mp->initial_session->s_addprop(args.prop, args.value);
	if (svc_sendreply(transp,(xdrproc_t)xdr_int,(RPC_ARG_T)&status) == 0) {
		return;
	}
}

/* 
 * Get a value from a session property
 */
void
_tt_rpc_get_prop(SVCXPRT *transp)
{
	_Tt_prop_args		args;
	Tt_status		status;
	_Tt_string		value;
	_Tt_rpc_result		result;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_prop_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	
	if ((status = _tt_mp->initial_session->s_getprop(args.prop, args.num, value))
	    != TT_OK) {
		result.status = status;
		result.str_val = "";
		result.int_val = 0;
	} else {
		result.status = TT_OK;
		result.str_val = value;
		result.int_val = 0;
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the number of values for a session property
 */
void
_tt_rpc_prop_count(SVCXPRT *transp)
{
	_Tt_prop_args		args;
	int			cnt;
	_Tt_rpc_result		result;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_prop_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	
	result.status = _tt_mp->initial_session->s_propcount(args.prop, cnt);
	result.str_val = "";
	if (result.status == TT_OK) {
		result.int_val = cnt;
	} else {
		result.int_val = 0;
	}
	
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return a session property name
 */
void
_tt_rpc_prop_name(SVCXPRT *transp)
{
	_Tt_prop_args		args;
	Tt_status		status;
	_Tt_string		prop;
	_Tt_rpc_result		result;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_prop_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	if ((status = _tt_mp->initial_session->s_propname(args.num, prop))
	    != TT_OK) {
		result.status = status;
		result.str_val = "";
		result.int_val = 0;
	} else {
		result.status = TT_OK;
		result.str_val = prop;
		result.int_val = 0;
	}
	
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the number of session properties
 */
void
_tt_rpc_prop_names_count(SVCXPRT *transp)
{
	_Tt_prop_args		args;
	int			cnt;
	_Tt_rpc_result		result;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_prop_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = _tt_mp->initial_session->s_propnames_count(cnt);
	result.str_val = "";
	if (result.status == TT_OK) {
		result.int_val = cnt;
	} else {
		result.int_val = 0;
	}
	
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}


void
_tt_rpc_alloc_procid_key(SVCXPRT *transp)
{
	_Tt_string		result;
	
	if (! _tt_svc_getargs(transp,(xdrproc_t)xdr_void,0)) {
		svcerr_decode(transp);
		return;
	}
	
	result = _tt_s_mp->alloc_procid_key();
	
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_string,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

void
_tt_rpc_close_procid(SVCXPRT *transp)
{
	_Tt_procid_ptr		p;
	_Tt_procid_ptr		rp;
	Tt_status		status;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_procid,
			      (char *)&p)) {
		svcerr_decode(transp);
	}
	if (_tt_s_mp->find_proc(p, rp, 0)) {
		status = _tt_mp->s_remove_procid(rp);
	} else {
		status = TT_ERR_PROCID;
	}
	(void)svc_sendreply(transp,(xdrproc_t)xdr_int, (RPC_ARG_T)&status);
}

void
_tt_rpc_vrfy_session(SVCXPRT *transp)
{
	_Tt_string		id;
	
	if (! _tt_svc_getargs(transp, (xdrproc_t)xdr_void, 0)) {
		svcerr_decode(transp);
		return;
	}
	if (_tt_global->xdr_version() == 1) {
		id = _tt_mp->initial_session->id();
	} else {
		id = _tt_mp->initial_session->process_tree_id();
	}
	if (svc_sendreply(transp,
			  (xdrproc_t)tt_xdr_string,
			  (RPC_ARG_T)&id) != 0) {
		svcerr_decode(transp);
	}
}
/* 
 * Return the number of otypes derived from a base otype
 */
void
_tt_rpc_otype_deriveds_count(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		base_otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.str_val = "";
	base_otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (base_otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		result.int_val = base_otype->children()->count();
		result.status = TT_OK;
	}
	
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the n'th otype derived from a base otype
 */
void
_tt_rpc_otype_derived(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_string_list_ptr	children;
	_Tt_otype_ptr		base_otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.str_val = "";
	base_otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (base_otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		children =  base_otype->children();
		if (args.num<0 || children->count()<args.num) {
			result.status = TT_ERR_NUM;
			result.str_val = "";
		} else if (children->count()==args.num) {
			result.status = TT_OK;
			result.str_val = (char *)0;
		} else {
			result.status = TT_OK;
			result.str_val = (*children)[args.num];
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the otype that is the base of a derived otype
 */
void
_tt_rpc_otype_base(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_string_list_ptr	parents;
	_Tt_otype_ptr		derived_otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	derived_otype = _tt_s_mp->otable->lookup(args.derived_otid);
	if (derived_otype.is_null()) {
		result.str_val = (char *)0;
		result.status = TT_ERR_OTYPE;
	} else {
		parents =  derived_otype->parents();
		if (parents.is_null() || parents->is_empty()) {
			result.status = TT_OK;
			result.str_val = (char *)0;
		} else {
			result.status = TT_OK;
			result.str_val = parents->top();
		}
	}
	
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return 1 iff the derived otype derives directly or indirectly from the
 * base otype.
 */
void
_tt_rpc_otype_is_derived(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_string_list_ptr	parents;
	_Tt_otype_ptr		derived_otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	if (args.derived_otid==args.base_otid) {
		result.int_val = 1;
	} else {
		derived_otype = _tt_s_mp->otable->lookup(args.derived_otid);
		if (derived_otype.is_null()) {
			result.status = TT_ERR_OTYPE;
		} else {
			parents =  derived_otype->parents();
			result.int_val = 0;
			while (!parents->is_empty()) {
				_Tt_otype_ptr parent =
				_tt_s_mp->otable->lookup(parents->top());
				if (parent.is_null()) {
					break;
				} else if (parent->otid()==args.base_otid) {
					result.int_val = 1;
					break;
				} else {
					parents = parent->parents();
				}
			}
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the number of observer signatures for the specified otype
 */
void
_tt_rpc_otype_osig_count(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->osigs();
		result.int_val = sigs->count();
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the number of handler signatures for the specified otype
 */
void
_tt_rpc_otype_hsig_count(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->hsigs();
		result.int_val = sigs->count();
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the op for an observer signature of an otype
 */
void
_tt_rpc_otype_osig_op(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->osigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			result.str_val = sig->op();
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the op for a handler signature of an otype
 */
void
_tt_rpc_otype_hsig_op(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->hsigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			result.str_val = sig->op();
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the number of arguments of an observer signature of an otype
 */
void
_tt_rpc_otype_osig_args_count(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->osigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			_Tt_arg_list_ptr sargs = sig->args();
			result.int_val = sargs->count();
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the number of arguments of a handler signature of an otype
 */
void
_tt_rpc_otype_hsig_args_count(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->hsigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			_Tt_arg_list_ptr sargs = sig->args();
			result.int_val = sargs->count();
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the mode of the specified arg of an observer signature of an otype
 */
void
_tt_rpc_otype_osig_arg_mode(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->osigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			_Tt_arg_list_ptr sargs = sig->args();
			if (args.num2 < 0 || args.num2 >= sargs->count()) {
				result.status = TT_ERR_NUM;
			} else {
				_Tt_arg_ptr sarg = (*sargs)[args.num2];
				result.int_val = (int)sarg->mode();
			}
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the mode of the specified arg of a handler signature of an otype
 */
void
_tt_rpc_otype_hsig_arg_mode(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->hsigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			_Tt_arg_list_ptr sargs = sig->args();
			if (args.num2 < 0 || args.num2 >= sargs->count()) {
				result.status = TT_ERR_NUM;
			} else {
				_Tt_arg_ptr sarg = (*sargs)[args.num2];
				result.int_val = (int)sarg->mode();
			}
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the type of the specified arg of an observer signature of an otype
 */
void
_tt_rpc_otype_osig_arg_type(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->osigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			_Tt_arg_list_ptr sargs = sig->args();
			if (args.num2 < 0 || args.num2 >= sargs->count()) {
				result.status = TT_ERR_NUM;
			} else {
				_Tt_arg_ptr sarg = (*sargs)[args.num2];
				result.str_val = sarg->type();
			}
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

/* 
 * Return the type of the specified arg of a handler signature of an otype
 */
void
_tt_rpc_otype_hsig_arg_type(SVCXPRT *transp)
{
	_Tt_otype_args		args;
	_Tt_rpc_result		result;
	_Tt_otype_ptr		otype;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_otype_args,
			      (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	
	result.status = TT_OK;
	result.str_val = "";
	result.int_val = 0;
	otype =  _tt_s_mp->otable->lookup(args.base_otid);
	if (otype.is_null()) {
		result.status = TT_ERR_OTYPE;
	} else {
		_Tt_signature_list_ptr sigs = otype->hsigs();
		if (args.num < 0 || args.num >= sigs->count()) {
			result.status = TT_ERR_NUM;
		} else {
			_Tt_signature_ptr sig = (*sigs)[args.num];
			_Tt_arg_list_ptr sargs = sig->args();
			if (args.num2 < 0 || args.num2 >= sargs->count()) {
				result.status = TT_ERR_NUM;
			} else {
				_Tt_arg_ptr sarg = (*sargs)[args.num2];
				result.str_val = sarg->type();
			}
		}
	}
	if (svc_sendreply(transp, (xdrproc_t)tt_xdr_rpc_result,
			  (RPC_ARG_T)&result) == 0) {
		return;
	}
}

void
_tt_rpc_hdispatch(SVCXPRT *transp)
{
	_Tt_s_message_ptr		msg;
	_Tt_qmsg_info_ptr		qm = (_Tt_qmsg_info *)0;
	_Tt_dispatch_reply_args		args;
	
	msg = new _Tt_s_message();
	if (!_tt_svc_getargs(transp,
			     (xdrproc_t)tt_xdr_message,
			     (char *)&msg)) {
		svcerr_decode(transp);
		return;
	}
	(void)msg->dispatch();
	(void)msg->deliver_to_observers_and_handlers();
}


void
_tt_rpc_hupdate_msg(SVCXPRT *transp)
{
	_Tt_procid_ptr			proc;
	_Tt_update_args			args;
	_Tt_s_message_ptr		smsg;
	_Tt_trace			t(_tt_global->tstream,
					  "* BEGIN HUPDATE_MSG\n",
					  "* END HUPDATE_MSG\n",
					  _tt_s_mp->trace_on);
	
	if (!_tt_svc_getargs(transp,
			     (xdrproc_t)tt_xdr_update_args,
			     (char *)&args)) {
		svcerr_decode(transp);
		return;
	}
	smsg = new _Tt_s_message(*args.message);
	if (_tt_s_mp->find_proc(smsg->sender(),proc, 0)) {
		_Tt_s_procid	*sp = (_Tt_s_procid *)proc.c_pointer();
		smsg->set_state(args.newstate);
		(void)sp->add_message(smsg);
	}
}


void
_tt_rpc_msgread_2(SVCXPRT *transp)
{
	_Tt_procid_ptr		p;
	_Tt_procid_ptr		rp;
	
	if (! _tt_svc_getargs(transp,
			      (xdrproc_t)tt_xdr_procid,
			      (char *)&p)) {
		svcerr_decode(transp);
	}
	if (_tt_s_mp->find_proc(p, rp, 0)) {
		((_Tt_s_procid *)rp.c_pointer())->msgread();
	}
}


/* 
 * Dispatch function invoked whenever an RPC request comes in. 
 */
void
_tt_service_rpc(svc_req *rqstp, SVCXPRT *transp)
{
	_Tt_auth_level		session_auth;
	authdes_cred		*des_cred;

	//
	// authenticate request
	//
	session_auth = _tt_mp->initial_session->auth_level();
	switch (rqstp->rq_cred.oa_flavor) {
	      case AUTH_UNIX:
	      case AUTH_SHORT:
		if (session_auth == _TT_AUTH_DES) {
			svcerr_auth(transp, AUTH_TOOWEAK);
			return;
		}
		break;
#if defined(OPT_SECURE_RPC)
	      case AUTH_DES:
		if (session_auth != _TT_AUTH_DES) {
			svcerr_auth(transp, AUTH_TOOWEAK);
			return;
		}
		des_cred = (authdes_cred *)rqstp->rq_clntcred;
		if (! authdes_getucred(des_cred,
				       &req_auth_uid,
				       &req_auth_gid,
				       &req_auth_gidlen,
				       req_auth_gids)) {
			svcerr_auth(transp, AUTH_BADCRED);
		}
		break;
#endif		
	      default:
		svcerr_weakauth(transp);
		return;
	}


	//
	// dispatch request to appropiate dispatch function
	//

	/* set and reset xdr version on entry and exit */
	_Tt_xdr_version		xvers((int)rqstp->rq_vers);

	switch (rqstp->rq_proc) {
	      case NULLPROC:
		(void)svc_sendreply(transp, (xdrproc_t)xdr_void, 0);
		break;
	      case TT_RPC_VRFY_SESSION:
		_tt_rpc_vrfy_session(transp);
		break;
	      default:
		if (rqstp->rq_proc >= 1 && rqstp->rq_proc < TT_RPC_LAST) {
			(*_tt_rpc_dispatch_table[rqstp->rq_proc])(transp);
		} else {
			svcerr_noproc(transp);
		}
		break;
	}
}
