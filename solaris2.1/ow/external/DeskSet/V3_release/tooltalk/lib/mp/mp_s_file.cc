/*
 *
 * mp_s_file.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <stdio.h>
#include <dm/dm.h>
#include <dm/dm_docoid_path_record.h>
#include <dm/dm_msg_queue_record.h>
#include <dm/dm_oid_utils.h>
#include <dm/dm_oid_container_record.h>
#include <dm/dm_oid_prop_record.h>
#include <mp/mp_file.h>
#include <mp/mp_mp.h>
#include <mp/mp_pattern.h>
#include <mp/mp_node.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <dm/dm_path.h>
#include <util/tt_assert.h>
#include <util/tt_xdr_utils.h>
#include <util/tt_table.h>
/* HACK: C++2.1 beta unistd.h declares setuid differently from stdlib.h
 * and sysent.h [unistd.h is arguably right, but outnumbered.]  #define
 * away the declaration here.
 */
#define setuid _Tt_unused
#include <unistd.h>
#undef setuid 


Tt_status _Tt_file::
s_join(_Tt_procid_ptr &p) 
{
	_Tt_pattern_list_cursor		pats(p->patterns());
	int				scopes;
	int				fpatterns_found = 0;

	while (pats.next()) {
		scopes = pats->scopes();
		if (scopes&(1<<TT_FILE)) {
			fpatterns_found = 1;
		}
		if (scopes&(1<<TT_FILE) ||
		    scopes&(1<<TT_FILE_IN_SESSION)) {
			pats->add_file(_path);
			_tt_s_mp->mod_file_scope(_path, 1);
		}
	}
	if (fpatterns_found) {
		p->add_joined_file(_path);
	}
	// note: TT_WRN_NOTFOUND is returned if there are no
	// TT_FILE patterns that were updated. This is just an
	// indication to the client side that it doesn't need
	// to update the database. If patterns were found and
	// this is the first procid in the session to join
	// this file then TT_WRN_STALE_OBJID is returned
	// telling the client side to update the database.
	return((fpatterns_found) ?
	       ((procs_joined() == 1) ? TT_WRN_STALE_OBJID : TT_OK)
	       : TT_WRN_NOTFOUND);
}


Tt_status _Tt_file::
s_quit(_Tt_procid_ptr &p)
{
	_Tt_pattern_list_cursor		pats(p->patterns());
	int				scopes;
	int				fpatterns_found = 0;
		
	while (pats.next()) {
		scopes = pats->scopes();
		if (scopes&(1<<TT_FILE)) {
			fpatterns_found = 1;
		}
		if (scopes&(1<<TT_FILE) ||
		    scopes&(1<<TT_FILE_IN_SESSION)) {
			pats->del_file(_path);
			_tt_s_mp->mod_file_scope(_path, 0);
		}
	}
	if (fpatterns_found) {
		p->del_joined_file(_path);
	}
	return((fpatterns_found) ?
	       ((procs_joined() == 0) ? TT_WRN_STALE_OBJID : TT_OK)
	       : TT_WRN_NOTFOUND);
}


int _Tt_file::
procs_joined()
{
	_Tt_procid_table_cursor	procs(_tt_mp->active_procs);
	int			nprocs = 0;
	
	while (procs.next()) {
		if (procs->joined_to_file(_path)) {
			nprocs++;
		}
	}
	return(nprocs);
}
