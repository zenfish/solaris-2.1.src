/*
 * Tool Talk Message Passer (MP) - mp_file.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Implementation of the _Tt_file class representing a document.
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
#include <util/tt_global_env.h>
#include <util/tt_xdr_version.h>
#include <unistd.h>

bool_t _Tt_qmsg_info::
xdr(XDR *xdrs)
{
	_Tt_xdr_version		xvers(1);

	return(xdr_int(xdrs, &version) &&
	       xdr_int(xdrs, &id) &&
	       xdr_int(xdrs, &nparts) &&
	       xdr_int(xdrs, &size) &&
	       categories.xdr(xdrs) &&
	       ptypes.xdr(xdrs) &&
	       xdr_int(xdrs, &m_id) &&
	       sender.xdr(xdrs));
}


_Tt_file::
_Tt_file()
{
	_path = (char *)0;
	_flags = 0;
}

_Tt_file::
_Tt_file(_Tt_string path)
{
	_path = path;
	_flags = 0;
}


/* 
 * create
 * 
 * Creates a _Tt_file object (node) given a pathname.  If succeeds,
 * returns TT_OK. Otherwise, returns TT_ERR_FILE.
 */

Tt_status _Tt_file::
create()
{
	if (_path.len() == 0) {
		return TT_ERR_FILE;
	}
	_node = new _Tt_node();
	if (_node->open_doc(_path) != _MP_OK) {
		// open_doc apparently tries to create if needed,
		// and calling create after the failure causes program
		// checks.  RFM, in haste, 11/14/90
		//if (_node->create_doc(_path) != _MP_OK) {
		return TT_ERR_FILE;
		//}
	}
	return TT_OK;
}



_Tt_file::
~_Tt_file()
{
	if (!_node.is_null()) {
		_node->close();
	}
}


_Tt_key_ptr _Tt_file::
doc_key()
{
	if (_node.is_null()) {
		return (_Tt_key *)0;
	}
	return _node->key();
}

/* Returns the list of all oids contained in this file. */

Tt_status _Tt_file::
oids(_Tt_oid_list_ptr &os)
{
	if (_node.is_null()) {
		return TT_ERR_FILE;
	}
// we can't cache these oids until we have a way to update it when
// oids are added
//	if (_oids.is_null()) {
		/* fetch all the oids from */
		/* oid-container db 	   */ 
		_Tt_dbref_ptr 			dbref;
		_Tt_oid_container_record_ptr	ocrec;

		_oids = new _Tt_oid_list();
		// this needs to be fixed - docpath_to_dbref wants a relative path
		_Tt_string relpath;
		_Tt_dm_status dmerr;
		dmerr = _tt_rel_path_of(_node->_path, relpath);
		if (dmerr != DM_OK) {
			return TT_ERR_FILE;
		}
		if (_tt_dm->docpath_to_dbref(relpath, dbref) !=
		    DM_OK) { 
			return TT_ERR_FILE;
		}
		if (_node->contdb() != _MP_OK) {
			return TT_ERR_FILE;
		}
		ocrec = new _Tt_oid_container_record;
		ocrec->set_dockey(_node->key());
		while (_node->_contdb->read(ocrec) == DM_OK) {
			_oids->append(new _Tt_oid(dbref, ocrec->oidkey()));
		}
		if (_node->_contdb->error_code() == DM_READ_FAILED) {
			return TT_ERR_FILE;
		}
//	}
	os = _oids;
	return TT_OK;
}


/* 
 * Joins the set of processes interested in this file. This means that
 * file-scoped messages on this file will get sent to this process if
 * appropiate. The responsibility for delivering file-scope messages is
 * shared among all of the tooltalk sessions joined to a file. The way
 * this responsibility is effectively distributed depends heavily on how
 * joining a file is done. The protocol is biased towards offloading much
 * of the computation (especially database accesses) on the client rather
 * than the server. Here is a summary of the protocol:
 * 
 *  CLIENT:
 *  *. Lock TT_SESSIONS property on the node associated with this file.
 *  *. Add our session id to the property if not already there.
 *     Otherwise, increment the "timestamp" (see add_session below)
 *     associated with out session id.
 *  *. Unlock TT_SESSIONS property on the node as well as the TT_QMSGS
 *     property.
 *  *. Invoke the join_file RPC procedure on the server passing our
 *     procid and the file being joined.
 *  *. Check for any queued messages addressed to one of the ptypes
 *     declared by this process. If there are any that are unlocked then
 *     lock them and retrieve the messages. Forward them to our tooltalk
 *     session with the handler field filled in to be "p" (This will tell
 *     tooltalk that a handler process has already been found.) Note that
 *     dequeueing file-scoped messages is done after invoking the join
 *     file procedure on the server (which will updated patterns) so that
 *     when the messages are dispatched to the server the patterns to
 *     match them will be in place.
 * 
 *  SERVER:
 *   *. Update file-scoped patterns to include the new file.
 */
Tt_status _Tt_file::
c_join(_Tt_procid_ptr &p)
{
	Tt_status			s;
	Tt_status			rs;
	_Tt_file_join_args		args;
	_Tt_session_ptr			d_session;
	_Tt_c_procid			*sp;

	sp = (_Tt_c_procid *)_tt_mp->default_procid().c_pointer();
	args.procid = _tt_mp->default_procid();
	args.path = _path;
	d_session = sp->default_session();
	rs = d_session->call(TT_RPC_JOIN_FILE,
			     (xdrproc_t)tt_xdr_file_join_args,
			     (char *)&args,
			     (xdrproc_t)xdr_int,
			     (char *)&s);
	if (s == TT_WRN_NOTFOUND) {
		// No file patterns updated on the server side.
		s = TT_OK;
	} else {
		_flags |= (1<<_TT_FILE_JOINED);
		if (_path.len() == 0 || _node.is_null()) {
			return(TT_ERR_FILE);
		}
		sp->add_joined_file(_path);
		// add our session to the list of sessions
		// interested in this file.
		if (s == TT_WRN_STALE_OBJID) {
			s = (Tt_status)_node->add_session(d_session->process_tree_id());
		}
		if (s != TT_OK) {
			return(s);
		}
		// process any queued messages on this file
		// for any of the ptypes we've declared.
		process_message_queue();
	}
	
	return((rs == TT_OK) ? s : rs);
}




void _Tt_file::
process_message_queue(int dispatch_msgs)
{
	// find out if there are any queued messages for this file. If
	// so, then for each message destined for a ptype declared by
	// the current default procid, retrieve the message and
	// dispatch it to our current session. Note that messages are
	// stored only once even if they're destined for multiple
	// ptypes so we only de-queue the message if we've processed
	// all of the
	_Tt_qmsg_info_list_ptr		qmsgs;
	int				process_msg;
	int				qmsgs_changed = 0;
	
	if (qmsg_info(qmsgs, 0) != TT_OK) {
		return;
	}
	
	_Tt_qmsg_info_list_cursor	qc(qmsgs);
	
	while (qc.next()) {
		process_msg = 0;
		_Tt_string_list_cursor	declared_ptypes(_tt_mp->default_procid()->ptypes());
		_Tt_string		dp;
		
		while (declared_ptypes.next()) {
			_Tt_string_list_cursor	msg_ptypes(qc->ptypes);
			_Tt_int_rec_list_cursor	msg_categories(qc->categories);
			dp = *declared_ptypes;
			while (msg_ptypes.next() && msg_categories.next()) {
				if (dp == *msg_ptypes) {
					process_msg = 1;
					qmsgs_changed = 1;
					msg_ptypes.remove();
					msg_categories.remove();
				}
			}
		}
		if (process_msg) {
			process_queued_msg(*qc,
					   dispatch_msgs,
					   qc->ptypes->count() == 0);
		}
	}
	// write out updated qmsg info (if required)
	if (qmsgs_changed) {
		(void)set_qmsg_info(qmsgs);
	}
}

Tt_status _Tt_file::
set_qmsg_info(_Tt_qmsg_info_list_ptr &qm)
{
	XDR				xdrs;
	XDR				*xdrsz;
	unsigned long			size;
	_Tt_mp_status			prop_status;
	_Tt_string			TT_QUEUED_MSGS("TT_QUEUED_MSGS");
	_Tt_qmsg_info_list_cursor	qc;
	int				first = 1;
	_Tt_xdr_version			xvers(1);
	
	if (qm->count() == 0) {
		prop_status = _node->set_propval(TT_QUEUED_MSGS, (char *)0);
	} else {
		qc.reset(qm);
		while (qc.next()) {
			xdrsz = tt_xdr_size_stream();
			if (! qc->xdr(xdrsz)) {
				return(TT_ERR_INVALID);
			} else {
				size = (unsigned long)(xdrsz->x_handy);
			}
			if (size == 0) {
				return(TT_ERR_INVALID);
			}
			_Tt_string		s((int)size);
			xdrmem_create(&xdrs, (char *)s,
				      (u_int)size, XDR_ENCODE);
			if (! qc->xdr(&xdrs)) {
				return(TT_ERR_INVALID);
			}
			if (first) {
				prop_status = _node->set_propval(TT_QUEUED_MSGS, s);
				first = 0;
			} else {
				prop_status = _node->add_propval(TT_QUEUED_MSGS, s);
			}
			if (prop_status != _MP_OK) {
				return(TT_ERR_INTERNAL);
			}
		}
	}
	_Tt_mp_lock_ptr	l;

	return((Tt_status)_node->flush(l));
}


Tt_status _Tt_file::
dq_message(_Tt_qmsg_info_ptr &qmi)
{
	_Tt_message_ptr			m;
	int				found = 0;
	_Tt_qmsg_info_list_ptr		qm;
	_Tt_qmsg_info_list_cursor	qmc;
	
	
	switch (qmsg_info(qm, 0)) {
	      case TT_OK:
		break;
	      case TT_ERR_NO_VALUE:
		qm = (_Tt_qmsg_info_list *)0;
		break;
	      case TT_ERR_INVALID:
		qm = (_Tt_qmsg_info_list *)0;
		found = 1;
		break;
	      default:
		return(TT_ERR_INTERNAL);
	}
	qmc.reset(qm);
	while (qmc.next()) {
		if (qmc->id == qmi->id) {
			qmc.remove();
			found = 1;
			break;
		}
	}
	if (found) {
		set_qmsg_info(qm);
	}
	return(xfer_q_message(qmi, m, 1));
}


void _Tt_file::
process_queued_msg(_Tt_qmsg_info_ptr &qmi, int dispatch_msgs, int delmsg)
{
	_Tt_message_ptr		m;
	
	// read the message from the database and dispatch it to the
	// current session.
	if (xfer_q_message(qmi,m) != TT_OK ||
	    (delmsg && xfer_q_message(qmi, m, delmsg) != TT_OK) ||
	    !dispatch_msgs) {
		return;
	}
	m->set_state(TT_QUEUED);
	(void)((_Tt_c_message *)m.c_pointer())->dispatch(1);
}


_Tt_mp_status _Tt_file::
lock(_Tt_mp_lock_ptr &l)
{
	_Tt_mp_status		lock_status;
	int			lock_tries = 2;
	
	if (_node.is_null()) {
		return(_MP_ERR);
	}
	while ((lock_status = _node->lock(l)) == _MP_NODE_LOCKED) {
		if (lock_tries-- == 0) {
			return(_MP_NODE_LOCKED);
		}
		sleep(1);
	}
	return(lock_status);
}

Tt_status _Tt_file::
remove_session(_Tt_string &id)
{
	Tt_status	s;
	s = (Tt_status)(_node->del_session(id));

	if (s==TT_ERR_NO_VALUE) {
		s = TT_OK;
	}
	return s;
}


Tt_status _Tt_file::
c_quit(_Tt_procid_ptr &p)
{
	_Tt_file_join_args		args;
	Tt_status			rs;
	Tt_status			s;
	_Tt_session_ptr			d_session;
		
	if (_path.len() == 0 || _node.is_null()) {
		return(TT_ERR_FILE);
	}
	if (p.is_null()) {
		return(TT_ERR_PROCID);
	}
	d_session = ((_Tt_c_procid *)p.c_pointer())->default_session();
	if (d_session.is_null()) {
		return(TT_ERR_SESSION);
	}
	args.procid = p;
	args.path = _path;
	rs = d_session->call(TT_RPC_QUIT_FILE,
			     (xdrproc_t)tt_xdr_file_join_args,
			     (char *)&args,
			     (xdrproc_t)xdr_int,
			     (char *)&s);
	if (s == TT_WRN_NOTFOUND) {
		s = TT_OK; 
	} else if (s == TT_WRN_STALE_OBJID) {
		s = remove_session(d_session->id());
	}
	p->del_joined_file(_path);
	return((s == TT_OK) ? rs : s);
}



Tt_status _Tt_file::
sessions(_Tt_string_list_ptr &session_list, int lock_first)
{
	_Tt_string		TT_SESSIONS(_TT_FILEJOIN_PROPNAME);
	_Tt_mp_status		rc;
	_Tt_string		s;
	int			nvals;
	_Tt_mp_status		worst_rc;
	
	// query the object descriptor for the file
	// for the TT_INTERESTED_SESSIONS property
	// which contains the list of session ids
	// accessing the file
	
	rc = _node->prop_count(TT_SESSIONS,nvals);
	switch (rc) {
	      case _MP_OK:
		break;
	      case _MP_NO_VALUE:
		// it's OK if the property does not exist, it just means
		// no one has ever joined the file (so the message won't
		// go anywhere.)
		rc = _MP_OK;
		nvals = 0;
		break;
	      default:
		return(TT_ERR_FILE);
	}
	if (nvals > 0 && session_list.is_null()) {
		session_list = new _Tt_string_list();
	}
	
	worst_rc = _MP_OK;
	for (int i=0; i < nvals; i++) {
		rc = _node->get_propval(TT_SESSIONS,i,s);
		if (rc == _MP_OK) {
			session_list->append(s);
		} else {
			worst_rc = rc;
		}
	}
	
	rc = (rc != _MP_OK) ? rc : worst_rc;
	switch (rc) {
	    case _MP_OK:
		return(TT_OK);
	    case _MP_NO_VALUE:
		return(TT_ERR_NO_VALUE);
	    default:
		return(TT_ERR_INTERNAL);
	}
}


/*
 *  query - iterate through each node in this file and apply the given filter
 *  to it.  Returns one of the following codes:
 *	TT_OK	-  successful
 *	TT_ERR_DBAVAIL   -  error occurred while accessing database
 *	TT_WRN_STOPPED -  filter returns TT_FILTER_STOP
 */

Tt_status _Tt_file::
query(_Tt_file_callback callback, Tt_filter_function filter,
      void *context, void *accumulator)
{
	/* Apply 'filter' function to each node belonging to this file.
	   If Filter returns FILTER_STOP then the query function should return
	   immediately. */
	
	_Tt_oid_list_ptr nodeids;
	if (oids(nodeids) != TT_OK) {
		return TT_ERR_DBAVAIL;
	}
	_Tt_string s;
	_Tt_oid_list_cursor nodeid(nodeids);
	while (nodeid.next()) {
		s = *(*nodeid);
		if ((*callback)(filter, s.quote_nulls(), context, accumulator)
		    == TT_FILTER_STOP) {
			return TT_WRN_STOPPED;
		}
	}
	return TT_OK;
}

/*
 * _Tt_file::move() - Move this file (and it's children) to a new path.
 *	If the file stays in the same partition, we just update all
 *	docoid_path db entries with the same prefix.
 *	Otherwise, we move the instance's _node, and all the nodes
 *	on the file, to the new path.  Returns one of
 *	TT_OK
 *	TT_ERR_FILE	
 *	TT_ERR_INTERNAL	
 */
Tt_status _Tt_file::
move(_Tt_string new_path, _Tt_oid_ptr &new_oid)
{
	_Tt_dm_status	dmerr;
	_Tt_mp_status	mperr;
	Tt_status	tterr;
	
	/*
	 * XXX Should I lock the node?
	 */
	_Tt_dbref_ptr old_dbref, new_dbref;
	_Tt_oid_ptr oid(new _Tt_oid);
	_Tt_string nodeid;
	_node->nodeid( nodeid );
	if (oid->open(nodeid) != DM_OK) {
		return TT_ERR_INTERNAL;
	}
	/*
	 * Assume we won't have to move across partitions,
	 * and so set the reference parameter to the new oid.
	 */
	new_oid = oid;
	old_dbref = oid->dbref();
	// this needs to be fixed - docpath_to_dbref wants a relative path
	_Tt_string relpath;
	if (_tt_rel_path_of(new_path, relpath) != DM_OK) {
		return TT_ERR_FILE;
	}
	if (_tt_dm->docpath_to_dbref(relpath, new_dbref) != DM_OK) {
		return TT_ERR_FILE;
	}
	if (*new_dbref == old_dbref) {
		/*
		 * The file is staying in the same database, so just
		 * update all docoid_path db entries with _path as a prefix.
		 */
		_Tt_db_ptr dpdb(new _Tt_db());
		if (_tt_rel_path_of(_node->_path, relpath) != DM_OK) {
			return TT_ERR_FILE;
		}
		dmerr = dpdb->open_path(relpath, DM_TABLE_DOCOID_PATH);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_OPEN_FAILED:
		      case DM_CREATE_FAILED:
			return TT_ERR_DBEXIST; // XXX or DBAVAIL?
		      case DM_INVALID_VERSION_NUMBER:
			return TT_ERR_INTERNAL;
		      case DM_PATHMAP_FAILED:
		      default:
			return TT_ERR_FILE;
		}
		dpdb->reset_read();
		_Tt_string parent = _path.cat("/");
		_Tt_docoid_path_record_ptr dprec(new _Tt_docoid_path_record);
		dprec->set_path( _path );
		dmerr = dpdb->readfirst(dprec);
		while (dmerr == DM_OK) {
			if (_path == dprec->path()) {
				dprec->set_path( new_path );
			} else if (    parent
				   == dprec->path().left( parent.len()))
			{
				/*
				 * This entry is (in) a subdirectory of _path
				 */
				_Tt_string subpath;
				subpath = dprec->path().right(
							      dprec->path().len() - parent.len());
				dprec->set_path( new_path.cat("/")
						.cat( subpath ));
			} else if (    _path
				   != dprec->path().left( _path.len()))
			{
				/*
				 * There are no more docoid_path records
				 * with _path as an ancestor.
				 */
				break;
			}
			dmerr = dpdb->write(dprec);
			switch (dmerr) {
			      case DM_OK:
				break;
			      case DM_WRITE_FAILED:
			      case DM_RECORD_LOCKED:
			      default:
				return TT_ERR_INTERNAL;
			}
			dmerr = dpdb->readnext(dprec);
		}
	} else {
		/*
		 * Move a _Tt_file across databases.  XXX I don't
		 * handle the recursive case (i.e., directories),
		 * because I assume here that our databases are
		 * per-partition, and mv(1) doesn't let you move
		 * directories across partitions.
		 *
		 * First, move the _Tt_file's node.
		 */
		_Tt_string new_nodeid;
		mperr = _node->move_doc(new_path, new_nodeid);
		switch (mperr) {
		      case _MP_OK:
			break;
		      case _MP_ERR_ACCESS:
			return TT_ERR_ACCESS;
		      case _MP_ERR_DB:
			return TT_ERR_DBAVAIL;
		      default:
			return TT_ERR_INTERNAL;
		}
		/*
		 * Set caller's new_oid ptr.
		 */
		_Tt_oid_ptr oid(new _Tt_oid);
		if (oid->open(new_nodeid) != DM_OK) {
			return TT_ERR_INTERNAL;
		}
		new_oid = oid;
		/*
		 * Get a list of the nodes in this _Tt_file.
		 * Don't access _oids directly, since the oids()
		 * method is responsible for filling _oids.
		 */
		_Tt_oid_list_ptr nodeids;
		tterr = oids(nodeids);
		if (tterr != TT_OK) {
			return tterr;
		}
		_Tt_oid_list_cursor oid_cursor(nodeids);
		/*
		 * Move the node of each oid of the _Tt_file
		 */
		while (oid_cursor.next()) {
			_Tt_node_ptr node(new _Tt_node);
			if (node->open( *(*oid_cursor)) != _MP_OK) {
				return TT_ERR_INTERNAL;
			}
			_Tt_string new_nodeid;
			if (node->move(new_path, new_nodeid) != _MP_OK) {
				return TT_ERR_FILE;
			}
		}
		/*
		 * XXX Update _Tt_file::_path?  No, move_doc() set
		 * up a forwarding pointer on our _node, but our _node
		 * still corresponds to our old _path.  _Tt_file cache
		 * should be ok, because anyone opening the new path
		 * won't get this _Tt_file.
		 */
	}
	
	return(TT_OK);
	
}			/* _Tt_file::move() */

/*
 * _Tt_file::destroy_recursive() - Destroy the objects for the file
 *	_and_ its children.
 *
 *	XXX What about other _Tt_file instances that are children of this
 *	directory?
 *	XXX What if a mountpoint for another filesystem is below this
 *	directory?
 */
Tt_status _Tt_file::
destroy_recursive()
{
	_Tt_dm_status	dmerr;
	
	_Tt_db_ptr dpdb(new _Tt_db());
	_Tt_string relpath;
	if (_tt_rel_path_of(_node->_path, relpath) != DM_OK) {
		return TT_ERR_FILE;
	}
	dmerr = dpdb->open_path(relpath, DM_TABLE_DOCOID_PATH);
	switch (dmerr) {
	      case DM_OK:
		break;
	      case DM_OPEN_FAILED:
	      case DM_CREATE_FAILED:
		return TT_ERR_DBEXIST; // XXX or DBAVAIL?
	      case DM_INVALID_VERSION_NUMBER:
		return TT_ERR_INTERNAL;
	      case DM_PATHMAP_FAILED:
	      default:
		return TT_ERR_FILE;
	}
	_Tt_string parent = _path.cat("/");
	_Tt_docoid_path_record_ptr dprec(new _Tt_docoid_path_record);
	dprec->set_path(_path);
	//dpdb->reset_read();
	dmerr = dpdb->readfirst(dprec);
	while (dmerr == DM_OK) {
		if (_path == dprec->path()) {
			/*
			 * It's this file.  Do nothing; we destroy below.
			 */
		} else if (    parent
			   == dprec->path().left( parent.len()))
		{
			_Tt_file_ptr file2destroy;
			if (! _tt_mp->find_file( dprec->path(),
						file2destroy, 1 ))
			{
				return TT_ERR_FILE;
			}
			Tt_status err = file2destroy->destroy();
			if ( err != TT_OK) {
				return err;
			}
		} else {
			/*
			 * There are no more docoid_path records
			 * with _path as an ancestor.
			 */
			break;
		}
		dmerr = dpdb->readnext(dprec);
	}
	//if (dpdb->close() != DM_OK) {
	//	return TT_ERR_INTERNAL;
	//}
	return destroy();
	
}			/* _Tt_file::destroy_recursive() */

/*
 * _Tt_file::destroy() - Destroy the objects for the file.
 *	Delete the docoid-path entry from the database, all the
 *	oid-container entries, and destroy all the oids in this file.
 */
Tt_status _Tt_file::
destroy()
{
	_Tt_dm_status dmerr;
	
	/* Delete the docoid-path entry */
	_Tt_db_ptr dpdb(new _Tt_db());
	_Tt_string relpath;
	if (_tt_rel_path_of(_node->_path, relpath) != DM_OK) {
		return TT_ERR_FILE;
	}
	dmerr = dpdb->open_path(relpath, DM_TABLE_DOCOID_PATH);
	switch (dmerr) {
	      case DM_OK:
		break;
	      case DM_OPEN_FAILED:
	      case DM_CREATE_FAILED:
		return TT_ERR_DBEXIST; // XXX or DBAVAIL?
	      case DM_INVALID_VERSION_NUMBER:
		return TT_ERR_INTERNAL;
	      case DM_PATHMAP_FAILED:
	      default:
		return TT_ERR_FILE;
	}
	_Tt_docoid_path_record_ptr dprec(new _Tt_docoid_path_record);
	dprec->set_docoid_key(_node->key());
	//dpdb->reset_read();
	dmerr = dpdb->read(dprec);
	switch (dmerr) {
	      case DM_OK:
		break;
	      case DM_NO_RECORD:
		return TT_OK;
	      case DM_RECORD_LOCKED:
	      case DM_READ_FAILED:
	      default:
		return TT_ERR_INTERNAL;
	}
	if ((dmerr = dpdb->remove((_Tt_record *)dprec.c_pointer())) != DM_OK) {
		return TT_ERR_FILE;
	}
	//if (dpdb->close() != DM_OK) {
	//	return TT_ERR_INTERNAL;
	//}
	
	/* Delete all the oid-container entries */
	_Tt_db_ptr ocdb(new _Tt_db());
	if (ocdb->open_path(relpath, DM_TABLE_OID_CONTAINER) != DM_OK) {
		return TT_ERR_FILE;
	}
	_Tt_oid_container_record_ptr ocrec(new _Tt_oid_container_record);
	ocrec->set_dockey(_node->key());
	while ((dmerr = ocdb->read(ocrec)) == DM_OK) {
		if (    ocdb->remove((_Tt_record *)ocrec.c_pointer())
		    == DM_DELETE_FAILED)
		{
			return TT_ERR_FILE;
		}
	}
	if (ocdb->error_code() == DM_READ_FAILED) {
		return TT_ERR_FILE;
	}
	//if (ocdb->close() != DM_OK) {
	//	return TT_ERR_INTERNAL;
	//}
	
	/* Delete all the oids contained in this file */
	_Tt_db_ptr propdb(new _Tt_db());
	if (propdb->open_path(relpath, DM_TABLE_OID_PROP) != DM_OK) {
		return TT_ERR_FILE;
	}
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	/*
	 * Get a list of the nodes in this _Tt_file.
	 * Don't access _oids directly, since the oids()
	 * method is responsible for filling _oids.
	 */
	_Tt_oid_list_ptr nodeids;
	Tt_status tterr = oids(nodeids);
	if (tterr != TT_OK) {
		return tterr;
	}
	_Tt_oid_list_cursor c(nodeids);
	while (c.next()) {
		proprec->set_oidkey((*c)->key()); /* delete all oid's */
		/* properties       */ 
		while ((dmerr = propdb->read(proprec)) == DM_OK) {
			_Tt_dm_status err;
			err = propdb->remove((_Tt_record *)
					     proprec.c_pointer());
			switch (err) {
			      case DM_OK:
			      case DM_NO_RECORD:
				break;
			      case DM_ACCESS_DENIED:
				return TT_ERR_ACCESS;
			      case DM_DELETE_FAILED:
			      default:
				return TT_ERR_FILE;
			}
		}
		switch (dmerr) {
		      case DM_OK:
		      case DM_NO_RECORD:
			break;
		      case DM_ACCESS_DENIED:
			return TT_ERR_ACCESS;
		      case DM_READ_FAILED:
		      default:
			return TT_ERR_FILE;
		}
	}
	//if (propdb->close() != DM_OK) {
	//	return TT_ERR_INTERNAL;
	//}
	return TT_OK;
	
}			/* _Tt_file::destroy() */


Tt_status _Tt_file::
qmsg_info(_Tt_qmsg_info_list_ptr &list, int lock_first)
{
	_Tt_string		TT_QUEUED_MSGS("TT_QUEUED_MSGS");
	_Tt_string		s;
	XDR			xdrs;
	int			nvals;
	_Tt_qmsg_info_ptr	qmi;
	_Tt_xdr_version		xvers(1);
	

	if (_node->prop_count(TT_QUEUED_MSGS, nvals) != _MP_OK) {
		return(TT_ERR_NO_VALUE);
	}
	if (list.is_null()) {
		list = new _Tt_qmsg_info_list();
	}
	for (int i=0; i < nvals; i++) {
		if (_node->get_propval(TT_QUEUED_MSGS, i, s) ==_MP_OK){
			xdrmem_create(&xdrs, (char *)s,
				      (u_int)s.len(), XDR_DECODE);
			qmi = new _Tt_qmsg_info();
			if (! qmi->xdr(&xdrs)) {
				return(TT_ERR_INVALID);
			} else {
				list->append(qmi);
			}
		}
	}
	
	return(TT_OK);
}



/* 
 * Queues a message on a file. The message is stored on the database
 * indexed by the file key, the queued message id, and the part number
 * (since NETIsam imposes a limit on the size of a record). The queued
 * message id is retrieved from the database by looking at the queued
 * message property on the file. This property contains the following
 * information: 
 * 
 *               <queued_id, receiver_ptype, nparts>
 * 
 * Finding a useable queued_id is done by just scanning the other queued
 * messages and choosing an id that is not already used up. If no queued
 * messages were found the 0 is used. The receiver_ptype(s) tells a joining
 * process whether this message should be retrieved and nparts tells the
 * receiver how many parts there are to this message.
 */
Tt_status _Tt_file::
q_message(_Tt_message_ptr &m, _Tt_qmsg_info_ptr &qmi)
{
	_Tt_db_ptr			opdb;
	_Tt_msg_queue_record		r;
	int				dblimit = r.max_body_length();
	_Tt_qmsg_info_list_ptr		qm;
	_Tt_qmsg_info_list_cursor	qmc;
	int				last_message_id = 0;
	_Tt_xdr_version			xvers(1);

	if (_node.is_null()) {
		return(TT_ERR_FILE);
	}
	
	switch (qmsg_info(qm, 0)) {
	      case TT_OK:
		break;
	      case TT_ERR_INVALID:
	      case TT_ERR_NO_VALUE:
		qm = new _Tt_qmsg_info_list;
		break;
	      default:
		return(TT_ERR_INTERNAL);
	}
	// find a suitable message id by scanning the other message
	// ids and selecting the largest of these + 1.
	qmc.reset(qm);
	while (qmc.next()) {
		if (last_message_id == 0) {
			last_message_id = qmc->id;
		} else if (qmc->id > last_message_id) {
			last_message_id = qmc->id;
		}
	}
	qmi->id = last_message_id + 1;
	qm->push(qmi);
	if (set_qmsg_info(qm) != TT_OK) {
		return(TT_ERR_INTERNAL);
	}

	// Now write out the message to the database.
	if (xfer_q_message(qmi, m, 0) == TT_OK) {
		return(TT_OK);
	}

	// we failed to do the database operation to queue the message
	// undo the write of the new qmsg_info structure
	qm->pop();
	(void)set_qmsg_info(qm);
	return(TT_ERR_INVALID);
	/* 
	 * // now we need to partition the message into different parts
	 * // if it happens to exceed the 8k limit imposed by the
	 * // database.
	 * 	cbody = (char *)body;
	 * 	for (partnum = 1, ci = 0, i = body.len();
	 * 	     i > 0;
	 * 	     i -= dblimit, ci += dblimit, partum++) {
	 * 		part.set(cbody, (i < dblimit) ? i : dblimit);
	 * 		r.set_part(partnum);
	 * 		r.set_body(part);
	 * 		if (opdb->write(r) != DM_OK) {
	 *		// delete all msg parts written so far
	 *		// and return an error code
	 * 		}
	 * 	}
	 * 	return(TT_OK);
	 */
}

/* 
 * Used to read and write queued messages from/to a database. If m is
 * null then this function assumes it is reading the message from the
 * database in which case delete_msg will cause message deletion.
 */
Tt_status _Tt_file::
xfer_q_message(_Tt_qmsg_info_ptr &qmi, _Tt_message_ptr &m, int delete_msg)
{
	_Tt_db_ptr			opdb;
	_Tt_msg_queue_record		r;
	_Tt_string			body;
	int				dblimit = r.max_body_length();
	XDR				xdrs;
	_Tt_xdr_version			xvers(1);
	int				read_mode = (m.is_null());
	XDR				*xdrsz = tt_xdr_size_stream();
	unsigned long			size;
	char				msg_prop[64];
	_Tt_mp_lock_ptr			l;
	
	if (_node.is_null()) {
		return(TT_ERR_FILE);
	}

	sprintf(msg_prop,"_TT_MSG_%d_0", qmi->id);

	_Tt_string	mprop = msg_prop;

	if (read_mode) {
		if (delete_msg) {
			_node->set_propval(mprop, (char *)0);
			
			return((Tt_status)_node->flush(l));
		}
		if (_node->get_propval(mprop, 0, body) == _MP_OK) {
			xdrmem_create(&xdrs, (char *)body,
				      (u_int)body.len(), XDR_DECODE);
			m = new _Tt_c_message();
			if (! m->xdr(&xdrs)) {
				// if we can't xdr the message then we might
				// as well remove it from the database.
				dq_message(qmi);
				return(TT_ERR_INVALID);
			}
		} else {
			return(TT_ERR_FILE);
		}
	} else {
		if (! m->xdr(xdrsz)) {
			return(TT_ERR_INVALID);
		} else {
			size = (unsigned long)(xdrsz->x_handy);
		}
		if (size == 0 || size > dblimit) {
			return(TT_ERR_INVALID);
		}

		qmi->size = (int)size;
	
		_Tt_string	s((int)size);
	
		xdrmem_create(&xdrs, (char *)s, (u_int)size, XDR_ENCODE);
		if (! m->xdr(&xdrs)) {
			return(TT_ERR_INVALID);
		}
		if (_node->set_propval(mprop, s) != _MP_OK) {
			return(TT_ERR_FILE);
		}
		if (_node->flush(l) != _MP_OK) {
			return(TT_ERR_FILE);
		}
	}

	return(TT_OK);
}



_Tt_string _Tt_file::
path()
{
	return(_path);
}

_Tt_string _tt_file_path(_Tt_object_ptr &o)
{
	return(((_Tt_file *)o.c_pointer())->path());
}


_Tt_qmsg_info::
_Tt_qmsg_info()
{
	categories = new _Tt_int_rec_list;
	ptypes = new _Tt_string_list;
	version = TT_QMSG_INFO_VERSION;
}

_Tt_qmsg_info::
~_Tt_qmsg_info()
{
}


