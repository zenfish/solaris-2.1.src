/*
 *
 * mp_s_mp.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_file.h>
#include <mp/mp_mp.h>
#include <mp/mp_node.h>
#include <mp/mp_procid.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_rpc.h>
#include <mp/mp_session.h>
#include <mp/mp_xdr_functions.h>
#include <mp/mp_ptype.h>
#include <mp/mp_otype.h>
#include <mp/mp_signature.h>
#include <mp/mp_message.h>
#include <dm/dm_path.h>
#include <util/tt_base64.h>
#include <util/tt_host.h>
#include <errno.h>
#include <sysent.h>
#include <sys/resource.h>

_Tt_s_mp	*_tt_s_mp;

void _Tt_s_mp::
install_signatures(_Tt_signature_list_ptr &s)
{
	_Tt_signature_list_cursor	sigs(s);
	_Tt_sigs_by_op_ptr		sigs_byop;

	while (sigs.next()) {
		sigs_byop = (_Tt_sigs_by_op *)0;
		sigs_byop = sig_table->lookup(sigs->op());
		if (sigs_byop.is_null()) {
			sigs_byop = new _Tt_sigs_by_op(sigs->op());
			sigs_byop->sigs = new _Tt_signature_list();
			sig_table->insert(sigs_byop);
		} 
		sigs_byop->sigs->push(*sigs);
	}
}


void _Tt_s_mp::
install_ptable(_Tt_ptype_table_ptr &p)
{
	_Tt_ptype_table_cursor	ptypes;

	ptable = p;
	ptypes.reset(ptable);
	while (ptypes.next()) {
		install_signatures(ptypes->hsigs());
		install_signatures(ptypes->osigs());
	}
}


void _Tt_s_mp::
install_otable(_Tt_otype_table_ptr &o)
{
	_Tt_otype_table_cursor	otypes;

	otable = o;
	otypes.reset(otable);
	while (otypes.next()) {
		install_signatures(otypes->hsigs());
		install_signatures(otypes->osigs());
	}
}



/* 
 * It is important that the mp contain exactly one object for each procid
 * that is registered. This method takes a string id representing a
 * procid and returns either the procid object that the mp has for the
 * given id or else creates a new object if create_ifnot is equal to 1.
 */
int _Tt_s_mp::
find_proc(_Tt_procid_ptr &procid, _Tt_procid_ptr &proc, int create_ifnot)
{
	_Tt_procid_ptr		sp;

	if (! procid.is_null()) {
		if (! _last_proc_hit.is_null()) {
			if (_last_proc_hit->is_equal(procid)) {
				proc = _last_proc_hit;
				return(1);
			}
		}
		sp = _tt_mp->active_procs->lookup(procid->id());
	}
	
	if (!sp.is_null()) {
		_last_proc_hit = sp;
		proc = sp;
		return(1);
	}
	
	if (create_ifnot) {
		sp = new _Tt_s_procid(procid);

		/* procid not found, add it to list */
		if (((_Tt_s_procid *)sp.c_pointer())->init() == TT_OK) {
			proc = sp;
			_active_fds->push(new _Tt_int_rec(-1));
			_active_fds_procids->push(proc->id());
			_tt_mp->active_procs->insert(proc);
			_last_proc_hit = proc;
			return(1);
		} else {
			return(0);
		}
	} else {
		return(0);
	}
}

_Tt_s_mp::
_Tt_s_mp()
{
	_active_fds = new _Tt_int_rec_list();
	_active_fds_procids = new _Tt_string_list();
	_mp_start_time = (int)time(0);
	trace_on = 0;
	_min_timeout = -1;
	_next_procid_key = 0;
	xfd = -1;
	exit_main_loop = 0;
	max_active_messages = 2000;
	fin = 0;
	fout = 0;
	ptable = new _Tt_ptype_table(_tt_ptype_ptid, 50);
	otable = new _Tt_otype_table(_tt_otype_otid, 50);
	sig_table = new _Tt_sigs_by_op_table(_tt_sigs_by_op_op, 250);
	pat_table = new _Tt_patlist_table(_tt_patlist_op, 250);
	pats_with_no_op = new _Tt_pattern_list();
	pattern_db_key = 0;
	update_args.message = new _Tt_s_message();
}


_Tt_s_mp::
~_Tt_s_mp()
{
}


Tt_status _Tt_s_mp::
init()
{
	if (xfd != -1) {
		// put in fd for X connection
		_active_fds->push(new _Tt_int_rec(xfd));
		_active_fds_procids->push(_Tt_string("X"));
	}
#ifdef OPT_UNIX_SOCKET_RPC
	/* XXX: UNIX_SOCKET */		
	if (unix_fd != -1) {
		// put in fd for local rpc connections
		_active_fds->push(new _Tt_int_rec(unix_fd));
		_active_fds_procids->push(_Tt_string("U"));
	}		
	/* XXX: UNIX_SOCKET */		
#endif	// OPT_UNIX_SOCKET_RPC

	return(TT_OK);
}


Tt_status _Tt_mp::
s_init()
{
	Tt_status		status;

	active_messages = 0;
	
	// initialize "initial" session which is the server session in
	// server mode and the "default" session in client mode.
	
	status = initial_session->s_init();
	if (status == TT_OK) {
		status = _tt_s_mp->init();
	}

	return(status);
}


Tt_status _Tt_mp::
s_remove_procid(_Tt_procid_ptr &proc)
{
	_Tt_s_procid		*sp = (_Tt_s_procid *)proc.c_pointer();

	// de-activate this procid
	sp->set_active(0);
	// remove from list of active procs
	active_procs->remove(proc->id());

	return(TT_OK);
}


_Tt_string _Tt_s_mp::
alloc_procid_key()
{
	int		key = _next_procid_key++;
	_Tt_string	result(_tt_base64_encode((unsigned long)key));
	
	result = result.cat(".").cat(_tt_base64_encode((unsigned long)_mp_start_time));
	return(result);
}


/* 
 * This is the main loop of the MP server. It basically just waits for
 * RPC requests and timeout events.
 *
 */
void _Tt_s_mp::
main_loop()
{
	_Tt_int_rec_list_cursor		fds;
	_Tt_string_list_cursor		fd_procid;
	_Tt_procid_ptr			p;
	
	while (! exit_main_loop && (fin == fout)) {
		switch (_tt_mp->initial_session->_rpc_server->run(_min_timeout,
								  0, _active_fds)) {
		      case _TT_RPCSRV_ERR:
		      case _TT_RPCSRV_OK:
			break;
		      case _TT_RPCSRV_TMOUT:
			service_timeout(_min_timeout);
			break;
		      case _TT_RPCSRV_FDERR:
			fds.reset(_active_fds);
			fd_procid.reset(_active_fds_procids);
			while (fds.next() && fd_procid.next()) {
				if (fds->val < 0) {
					if (*fd_procid == "X") {
						// X event came in
						fds->val *= -1;
						_tt_mp->initial_session->desktop_event_callback();
#ifdef OPT_UNIX_SOCKET_RPC
					} else if ((0 - fds->val)==unix_fd) {
						/* XXX: UNIX_SOCKET */
						// connection request
						// for local rpc
						// transport.
						fds->val = unix_fd;
						_tt_mp->initial_session->u_rpc_init();
#endif				// OPT_UNIX_SOCKET_RPC
					} else {
						p = _tt_mp->active_procs->lookup(*fd_procid);
						if (! p.is_null()) {
							_Tt_s_procid		*sp = (_Tt_s_procid *)p.c_pointer();
							sp->set_active(-1);
							_tt_mp->active_procs->remove(p->id());
						}
						fds.remove();
						fd_procid.remove();
					}
				}
			}
			break;
		      default:
			break;
		}
	}
}




/* 
 * service_timeout
 * 
 * This method gets called when a timeout event happend in main_loop. The
 * main purpose is to ask each procid object whether it wishes to take
 * some action on account of the timeout. The normal behavior is to
 * either bump any messages to be redelivered or bounce the messages if
 * they are point-to-point messages.
 */
void _Tt_s_mp::
service_timeout(int timeout)
{
	_Tt_procid_table_cursor		procs(_tt_mp->active_procs);
	_Tt_s_procid			*sp;
	int				ptimeout;
	
	_min_timeout = -1;
	while (procs.next()) {
		sp = (_Tt_s_procid *)(*procs).c_pointer();
		ptimeout = sp->service_timeout(timeout);
		set_timeout(ptimeout);
	}
}



/* 
 * Asks each procid for it's timeout interval and then sets the mp
 * timeout to the minimum number returned.
 */
void _Tt_s_mp::
set_timeout(int timeout)
{
	if ((_min_timeout == -1) ||
	    ((timeout != -1) && (timeout < _min_timeout))) {
		_min_timeout = timeout;
	}
}



int _Tt_s_mp::
in_file_scope(_Tt_string &f)
{
	if (_file_scope_refcounts.is_null()) {
		return(0);
	}
	_Tt_int_rec_list_cursor		refcounts(_file_scope_refcounts);
	_Tt_string_list_cursor		paths(_file_scope_paths);

	while (refcounts.next() && paths.next()) {
		if (*paths == f) {
			return(1);
		}
	}

	return(0);
}


void _Tt_s_mp::
mod_file_scope(_Tt_string &f, int add_scope)
{
	if (_file_scope_refcounts.is_null()) {
		_file_scope_refcounts = new _Tt_int_rec_list();
		_file_scope_paths = new _Tt_string_list();
	}

	_Tt_int_rec_list_cursor		refcounts(_file_scope_refcounts);
	_Tt_string_list_cursor		paths(_file_scope_paths);
	int				val;

	while (refcounts.next() && paths.next()) {
		if (*paths == f) {
			val = refcounts->val;
			refcounts->val = (val + ((add_scope) ? 1 : -1));
			if (refcounts->val == 0) {
				refcounts.remove();
				paths.remove();
			}
			return;
		}
	}
	if (add_scope) {
		_file_scope_refcounts->push(new _Tt_int_rec(1));
		_file_scope_paths->push(f);
	}
}

