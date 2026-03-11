/*
 *
 * Sun_Link.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/* 
 * This file implements the operations of the Sun_Link otype
 */

#include <string.h>
#include <sysent.h>     
#include "api/c/tt_c.h"
#include "api/c/ls_c.h"
#include "lm/link.h"
#include "lm/linkdb.h"
#include "lm/lm_xdr.h"
#include "linkmaker.h"
#include "Sun_Link.h"

extern int trace_flag, debug_flag;

const char *_ls_link_ext = ".|<links>|";

Tt_callback_action SL_follow_cleanup(Tt_message msg, Tt_pattern);
Tt_callback_action SL_delete_end_cleanup(Tt_message msg, Tt_pattern);
void SL_delete_end(Tt_message msg);

/* 
 * A notification message has matched an observe signature of the otype
 */
void
SL_observe_msg(Tt_message msg, int opnum)
{
	switch (opnum) {
	      case SL_end_deleted:
		SL_delete_end(msg);
		break;
	      case SL_end_changed:
		// Navigation links don't care about changes
		break;
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unknown opnum - %d\n",
				opnum);
		}
		break;
	}
}

/* 
 * Notification that an end for a link has been deleted.  Remove this
 * node from both ends of the link.  If either end is left empty, current
 * policy is to delete the link.
 */
void
SL_delete_end(Tt_message msg)
{
	char *linkid, *nodeid;
	_Ls_lm_status lserr;
	Tt_status tterr;
	_Ls_link_ptr link;

	linkid = tt_message_object(msg);
	if (tt_is_err(tterr = tt_pointer_error(linkid))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		}
		return;
	}
	nodeid = tt_message_arg_val(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(nodeid))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_val failed with %d\n", tterr);
		}
		return;
	}
	lserr = _lm_open(linkid, link);
	if (lserr != _LS_OK) {
		// debug print
		return;
	}
	_Tt_string_list_ptr origins;
	lserr = link->origins_get(origins);
	if (lserr != _LS_OK) {
		// debug print
		return;
	}
	_Tt_string_list_cursor oc(origins);
	while (oc.next()) {
		if (*oc == nodeid) {
			oc.remove();
		}
	}
	_Tt_string_list_ptr dests;
	lserr = link->destinations_get(dests);
	if (lserr != _LS_OK) {
		// debug print
		return;
	}
	_Tt_string_list_cursor dc(dests);
	while (dc.next()) {
		if (*dc == nodeid) {
			dc.remove();
		}
	}
	if (origins->count() == 0 || dests->count() == 0) {
		// current policy is to delete the link
		Tt_message dmsg = ls_link_destroy(linkid);
		tt_message_callback_add(dmsg, SL_delete_end_cleanup);
		tterr = tt_message_send(dmsg);
		if (tt_is_err(tterr)) {
			// debug print
		}
	}
} 

/* 
 * A delete link message sent from the delete end notification has
 * returned.  If it failed, print a debug message - nothing else we
 * can do?
 */
Tt_callback_action
SL_delete_end_cleanup(Tt_message msg, Tt_pattern)
{
	Tt_status result;

	switch (tt_message_state(msg)) {
	      case TT_HANDLED:
		return TT_CALLBACK_PROCESSED;
	      case TT_FAILED:
		result = (Tt_status)tt_message_status(msg);
		if (debug_flag) {
			fprintf(stderr, "Link delete messaged failed with %d\n", result);
		}
		return TT_CALLBACK_PROCESSED;
	      case TT_QUEUED:
	      case TT_STARTED:
		return TT_CALLBACK_PROCESSED;
	      case TT_SENT:
		// this means the display came back to us
		return TT_CALLBACK_CONTINUE;
	      case TT_REJECTED:
	      case TT_CREATED:
	      case TT_STATE_LAST:
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received message with funny state\n");
		}
		return TT_CALLBACK_PROCESSED;
	}
}	

/* 
 * A request message has matched a handle signature of the otype
 */
Ls_status
SL_handle_object_msg(Tt_message msg, int opnum)
{
	switch (opnum) {
	      case SL_create:
		return SL_create_link(msg);
	      case SL_update:
		return SL_update_link(msg);
	      case SL_follow:
		return SL_follow_link(msg);
	      case SL_delete:
		return SL_delete_link(msg);
	      case SL_check:
		return SL_check_link(msg);
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unknown opnum - %d\n",
				opnum);
		}
		return LS_ERR_INTERNAL;
	}
}

/* 
 * A navigation link is being created.  First check all of the args for
 * correctness.  Then unpack the origins and destinations and write out
 * the link.  Finally send link_added messages to all of the end nodes.
 */
Ls_status
SL_create_link(Tt_message msg)
{
	char *argtype;
	unsigned char *xorigins, *xdests, *xchanges;
	int cnt, len;
	_Ls_lm_status lserr;
	Tt_status tterr;
	_Tt_string first_nodeid;

	/* 
	 * Check the args for number and type
	 */
	if ((cnt = tt_message_args_count(msg)) != 4) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has wrong number of args - %d\n", cnt);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "string") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 1 of wrong type - %s\n", argtype);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 1);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "node_list") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 2 of wrong type - %s\n", argtype);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 2);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "node_list") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 3 of wrong type - %s\n", argtype);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 3);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "link_changes") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 4 of wrong type - %s\n", argtype);
		}
		return LS_ERR_INTERNAL;
	}
	/* 
	 * Get the link type (the first arg)
	 */
	char *linktype = tt_message_arg_val(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(linktype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_val failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	/* 
	 * Get the origins and destinations and unpack them
	 */
	tterr = tt_message_arg_bval(msg, 1, (unsigned char **)&xorigins, &len);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_bval failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	_Tt_string origins_string;
	origins_string.set(xorigins, len);
	_Tt_string_list_ptr origins;
	_ls_xdr_decode((xdrproc_t)_ls_xdr_node_list, &origins, origins_string);
	tterr = tt_message_arg_bval(msg, 2, (unsigned char **)&xdests, &len);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_bval failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	_Tt_string dests_string;
	dests_string.set(xdests, len);
	_Tt_string_list_ptr dests;
	_ls_xdr_decode((xdrproc_t)_ls_xdr_node_list, &dests, dests_string);
	// get the properties from the changes list
	tterr = tt_message_arg_bval(msg, 3, (unsigned char **)&xchanges, &len);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_bval failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	_Tt_string changes_string;
	changes_string.set(xchanges, len);
	_Ls_link_change_list_ptr changes;
	_ls_xdr_decode((xdrproc_t)_ls_xdr_changes, &changes, changes_string);
	// add the origins and destinations to the changes
	changes->append(new _Ls_link_change(_LS_ORIGINS, "", origins));
	changes->append(new _Ls_link_change(_LS_DESTINATIONS, "", dests));
	int ownerdef = 0;
	int groupdef = 0;
	int accessdef = 0;
	_Ls_link_change_list_cursor change(changes);
	while (change.next()) {
		if (change->kind() == _LS_SET_PROP) {
		      if (change->prop() == TT_OBJECT_OWNER_PROPERTY) {
			      ownerdef = 1;
			      continue;
		      }
		      if (change->prop() == TT_OBJECT_GROUP_PROPERTY) {
			      groupdef = 1;
			      continue;
		      }
		      if (change->prop() == TT_OBJECT_MODE_PROPERTY) {
			      accessdef = 1;
			      continue;
		      }
		}
	}
	if (!ownerdef) {
		uid_t euid;
		euid = tt_message_uid(msg);
		_Tt_string euid_string((unsigned char *)&euid,sizeof(euid));
		_Tt_string_list_ptr ownerlist = new _Tt_string_list;
		ownerlist->push(euid_string);
		changes->append(new _Ls_link_change(_LS_SET_PROP,
						    TT_OBJECT_OWNER_PROPERTY,
						    ownerlist));
	}
	if (!groupdef) {
		gid_t group;
		group = tt_message_gid(msg);
		_Tt_string group_string((unsigned char *)&group,sizeof(gid_t));
		_Tt_string_list_ptr grouplist = new _Tt_string_list;
		grouplist->push(group_string);
		changes->append(new _Ls_link_change(_LS_SET_PROP,
						    TT_OBJECT_GROUP_PROPERTY,
						    grouplist));
	}
	if (!accessdef) {
		mode_t mode;
		mode = LS_DEFAULT_ACCESS;
		_Tt_string mode_string((unsigned char *)&mode,sizeof(mode_t));
		_Tt_string_list_ptr modelist = new _Tt_string_list;
		modelist->push(mode_string);
		changes->append(new _Ls_link_change(_LS_SET_PROP,
						    TT_OBJECT_MODE_PROPERTY,
						    modelist));
	}
	_Ls_link_ptr link(new _Ls_link);
	lserr = link->create();
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: link->create failed with %d\n", lserr);
		}
		switch (lserr) {
		      default:
			return LS_ERR_INTERNAL;
		}
	}
	lserr = link->type_set(linktype);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: link->type_set failed with %d\n", lserr);
		}
		switch (lserr) {
		      case _LS_OK:
			break;
		      case _LS_ERR_LINK_EXISTS:
			return LS_ERR_INVALID;
		      default:
			return LS_ERR_INTERNAL;
		}
	}
	lserr = link->write(changes);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: link->write failed with %d\n", lserr);
		}
		switch (lserr) {
		      case _LS_OK:
			break;
		      case _LS_ERR_NO_ENDS:
		      case _LS_ERR_NO_TYPE:
			return LS_ERR_INVALID;
		      case _LS_ERR_BAD_OID:
			return (Ls_status)TT_ERR_OBJID;
		      case _LS_ERR_DB:
			return LS_ERR_DB;
		      default:
			return LS_ERR_INTERNAL;
		}
	}
	_Tt_string linkid;
	lserr = link->link_nodeid(linkid);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: link->link_nodeid failed with %d\n", lserr);
		}
		return LS_ERR_INTERNAL;
	}
	tterr = tt_message_object_set(msg, linkid);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object_set failed with %d\n", tterr);
		}
		return LS_ERR_MSG;
	}
	/* 
	 * Send the link added messages to all of the end points
	 */
	_Tt_string_list_cursor originc(origins);
	while (originc.next()) {
		SL_link_changed(*originc, linkid, "link_added");
	}
	_Tt_string_list_cursor destc(dests);
	while (destc.next()) {
		SL_link_changed(*destc, linkid, "link_added");
	}
	return LS_OK;
}

/* 
 * Follow a link.  Get the from node from the first arg and figure out if
 * it is in the origin or destination set of the link.  Send a display
 * message to all of the nodes at the other end of the link.
 *
 * Note: This is currently implemented only for singleton to singleton
 *       links.  It will have to be modified to handle set to set links.
 */
Ls_status
SL_follow_link(Tt_message msg)
{
	char *link, *from, *argtype;
	_Tt_string_list_ptr to;
	int cnt;
	Tt_status tterr;
	_Ls_lm_status lserr;

	link = tt_message_object(msg);
	// check the args
	if (tt_is_err(tterr = tt_pointer_error(link))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if ((cnt = tt_message_args_count(msg)) < 2) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: follow msg has wrong number of args - %d\n",
				cnt);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "string") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 1 of wrong type - %s\n",
				argtype);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 1);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "string") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 2 of wrong type - %s\n",
				argtype);
		}
		return LS_ERR_INTERNAL;
	}
	// get the source node for the follow
	from = tt_message_arg_val(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(from))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_val failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	// open the db and get the origins and destinations for the link
	_Ls_linkdb_ptr ldb;
	lserr = _ls_linkdb_open_link(link, ldb);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: _ls_linkdb_open_link failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	_Tt_string_list_ptr origins, dests;
	lserr = ldb->origins(link, origins);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb origins failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	if (origins->count() == 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: No origins in link\n");
		}
		// this means there is nothing to follow
		return LS_OK;
	}
	ldb->destinations(link, dests);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb destinations failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	if (dests->count() == 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: No dests in link\n");
		}
		// this means there is nothing to follow
		return LS_OK;
	}
	// figure out if the source node is in the origin or destination set
	_Tt_string_list_cursor end_node;
	end_node.reset(origins);
	while (end_node.next()) {
		if (*end_node == from) {
			to = dests;
			break;
		}
	}
	if (! end_node.is_valid()) {
		end_node.reset(dests);
		while (end_node.next()) {
			if (*end_node == from) {
				to = origins;
				break;
			}
		}
	}
	if (! end_node.is_valid()) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: received follow for a node which is not in the link\n");
		}
		return (Ls_status)TT_ERR_OBJID;
	}
	// send a display message to the other ends
	Tt_message dmsg;
		
	int *display_count, *follow_result;
	display_count = (int *)malloc(sizeof(int));
	follow_result = (int *)malloc(sizeof(int));
	*display_count = to->count();
	*follow_result = 0;
	end_node.reset(to);
	while (end_node.next()) {
		dmsg = tt_orequest_create(*end_node, "display");
		tt_message_callback_add(dmsg, SL_follow_cleanup);
		tt_message_user_set(dmsg, 0, msg);
		tt_message_user_set(dmsg, 1, display_count);
		tt_message_user_set(dmsg, 2, follow_result);
		tterr = tt_message_send(dmsg);
		if (tt_is_err(tterr)) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_send failed with %d\n",
					tterr);
			}
			return LS_ERR_MSG;
		}
		if (trace_flag) {
			printf("Linkmaker: Sent display message\n");
		}
	}
	return (ls_status)-1;  // don't reply yet
}

/* 
 * This is the callback function for a display request of a follow.
 * We are possibly waiting for multiple replies.
 * Check to make sure the display succeeded and return the status code.
 */
Tt_callback_action
SL_follow_cleanup(Tt_message msg, Tt_pattern)
{
	Tt_message fmsg;
	Tt_status tterr;
	int result, *display_count, *follow_result;

	switch (tt_message_state(msg)) {
	      case TT_HANDLED:
		result = LS_OK;
		break;
	      case TT_FAILED:
		result = tt_message_status(msg);
		break;
	      case TT_QUEUED:
	      case TT_STARTED:
		return TT_CALLBACK_PROCESSED;
	      case TT_SENT:
		// this means the display came back to us
		return TT_CALLBACK_CONTINUE;
	      case TT_REJECTED:
	      case TT_CREATED:
	      case TT_STATE_LAST:
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received message with funny state\n");
		}
		return TT_CALLBACK_PROCESSED;
	}
	// these errors should do something else, like return a follow error
	fmsg = (Tt_message)tt_message_user(msg, 0);
	if (fmsg == 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: No user data in returned message\n");
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (tt_is_err(tterr = tt_pointer_error(fmsg))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_user failed with %d\n", tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	display_count = (int *)tt_message_user(msg, 1);
	if (display_count == (int *)0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: No user data in returned message\n");
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (tt_is_err(tterr = tt_pointer_error(display_count))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_user failed with %d\n", tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	follow_result = (int *)tt_message_user(msg, 2);
	if (follow_result == (int *)0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: No user data in returned message\n");
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (tt_is_err(tterr = tt_pointer_error(follow_result))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_user failed with %d\n", tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	// Remember this result if ok so far
	if (*follow_result == LS_OK) {
		*follow_result = result;
		if (result != LS_OK) {
			// if result is bad, remember which node caused it
			tt_message_user_set(fmsg, 0, tt_message_object(msg));
		}
	}
	if (--(*display_count) > 0) {
		// We got a display but we're still waiting for more
		return TT_CALLBACK_PROCESSED;
	}
	// Now we can reply to the original follow msg
	if (tt_is_err(tterr = tt_message_status_set(fmsg, *follow_result))) {
		if (debug_flag) {
			fprintf(stderr,
				"tt_message_status_set failed with %d\n",
				tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (*follow_result == LS_OK) {
		tterr = tt_message_reply(fmsg);
	} else {
		// if result is not OK, return the bad node in the follow msg
		tt_message_arg_val_set(fmsg, 1,
				       (char *)tt_message_user(fmsg, 0));
		tterr = tt_message_fail(fmsg);
	}
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_reply/fail failed with %d\n",
				tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	free((char *)display_count);
	free((char *)follow_result);
	return TT_CALLBACK_PROCESSED;
}		

/* 
 * Delete a link. Check the args and then retrieve the origins and
 * destinations of the link.  Destroy the link and its node, then send
 * out link_removed messages to all of the end nodes, and a tt_obj_deleted
 * notification.
 */
Ls_status
SL_delete_link(Tt_message msg)
{
	char *link;
	int cnt;
	Tt_status tterr;
	_Ls_lm_status lserr;

	link = tt_message_object(msg);
	if (tt_is_err(tterr = tt_pointer_error(link))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	// check the args
	if ((cnt = tt_message_args_count(msg)) != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: delete msg has wrong number of args - %d\n",
				cnt);
		}
		return LS_ERR_INTERNAL;
	}
	// open the master link db
	_Ls_linkdb_ptr ldb;
	lserr = _ls_linkdb_open_link(link, ldb, 1);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: _ls_linkdb_open_link failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	_Tt_string_list_ptr origins, dests;
	lserr = ldb->origins(link, origins);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb origins failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	ldb->destinations(link, dests);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb destinations failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	// destroy the link and the node
	lserr = ldb->destroy(link);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb delete failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	tterr = tt_spec_destroy(link);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_spec_destroy failed with %d\n", tterr);
		}
		// return LS_ERR_INTERNAL;
	}
	// send the link_removed notifications
	_Tt_string_list_cursor originc(origins);
	while (originc.next()) {
		SL_link_changed(*originc, link, "link_removed");
	}
	_Tt_string_list_cursor destc(dests);
	while (destc.next()) {
		SL_link_changed(*destc, link, "link_removed");
	}
	Tt_message link_del = tt_pnotice_create(TT_SESSION, "tt_obj_deleted");
	tt_message_arg_add(link_del, TT_IN, "string", link);
	tterr = tt_message_send(link_del);
	if (tt_is_err(tterr) && debug_flag) {
		fprintf(stderr, "Linkmaker: tt_message_send of notification failed with %d\n", tterr);
	}
	return LS_OK;
}

/* 
 * Check a link.  Check the args and then open the link db.  Read the end
 * nodes and the properties to check for errors.  Check the end nodes by
 * getting their types.
 */
Ls_status
SL_check_link(Tt_message msg)
{
	char *link, *node_type;
	int cnt;
	Tt_status tterr;
	_Ls_lm_status lserr;

	// Need to check the slave dbs with the master

	link = tt_message_object(msg);
	if (tt_is_err(tterr = tt_pointer_error(link))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	// check the args
	if ((cnt = tt_message_args_count(msg)) != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: check msg has wrong number of args - %d\n",
				cnt);
		}
		return LS_ERR_INTERNAL;
	}
	// open the master link db
	_Ls_linkdb_ptr ldb;
	lserr = _ls_linkdb_open_link(link, ldb);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: _ls_linkdb_open_link failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	// read the origins, destinations, and propnames to make sure they're
	// ok.
	_Tt_string_list_ptr origins, dests, propnames;
	lserr = ldb->origins(link, origins);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb origins failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	ldb->destinations(link, dests);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb destinations failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	lserr = ldb->propnames(link, propnames);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb propnames failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	// Check each linked node by asking for its type (if the node has
	// been deleted, we'll get an error).
	_Tt_string_list_cursor originc(origins);
	while (originc.next()) {
		node_type = tt_spec_type(*originc);
		tterr = tt_pointer_error(node_type);
		switch (tterr) {
		      case TT_OK:
			continue;
		      case TT_WRN_STALE_OBJID:
			// should replace the oid with the right one
			break;
		      case TT_ERR_INVALID:
		      case (Ls_status)TT_ERR_OBJID:
		      default:
			return (Ls_status)TT_ERR_OBJID;
		}
	}
	_Tt_string_list_cursor destc(dests);
	while (destc.next()) {
		node_type = tt_spec_type(*destc);
		tterr = tt_pointer_error(node_type);
		switch (tterr) {
		      case TT_OK:
			continue;
		      case TT_WRN_STALE_OBJID:
			// should replace the oid with the right one
			break;
		      case TT_ERR_INVALID:
		      case (Ls_status)TT_ERR_OBJID:
		      default:
			return (Ls_status)TT_ERR_OBJID;
		}
	}
	return LS_OK;
}

/* 
 * Update a link.  Check the args then write out the changes from the
 * message.  Send out link_changed notifications to the end nodes.
 * Send out a tt_obj_changed message.
 */
Ls_status
SL_update_link(Tt_message msg)
{
	char *link, *argtype;
	unsigned char *xchanges;
	int cnt, len;
	_Ls_lm_status lserr;
	Tt_status tterr;

	link = tt_message_object(msg);
	if (tt_is_err(tterr = tt_pointer_error(link))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		}
		return LS_ERR_INTERNAL;
	}
	// check the args
	if ((cnt = tt_message_args_count(msg)) != 1) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has wrong number of args - %d\n",
				cnt);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "link_changes") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: update msg has arg 1 of wrong type - %s\n",
				argtype);
		}
		return LS_ERR_INTERNAL;
	}
	// get the changes and unpack them
	tterr = tt_message_arg_bval(msg, 0, (unsigned char **)&xchanges, &len);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_bval failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	_Ls_linkdb_ptr ldb;
	lserr = _ls_linkdb_open_link(link, ldb, 1);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: _ls_linkdb_open_link failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	// save the old origins and destinations
	_Tt_string_list_ptr old_origins, old_dests;
	lserr = ldb->origins(link, old_origins);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb origins failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	ldb->destinations(link, old_dests);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb destinations failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	_Tt_string changes_string;
	changes_string.set(xchanges, len);
 	_Ls_link_change_list_ptr changes;
	_ls_xdr_decode((xdrproc_t)_ls_xdr_changes, &changes, changes_string);
	lserr = ldb->write(link, changes);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb write failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	// get the current origins and destinations
	_Tt_string_list_ptr origins, dests;
	lserr = ldb->origins(link, origins);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb origins failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}
	ldb->destinations(link, dests);
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: linkdb destinations failed with %d\n", lserr);
		}
		return LS_ERR_DB;
	}

	_Tt_string_list_cursor old_orig;
	_Tt_string_list_cursor new_orig;
	_Tt_string_list_cursor old_dest;
	_Tt_string_list_cursor new_dest;
	// First we look for any of the original origins or destinations
	// which have been dropped from the link, we send them a link_removed
	// message
	old_orig.reset(old_origins);
	while (old_orig.next()) {  // check all of the origins
		new_orig.reset(origins);
		while (new_orig.next()) {
			if (*old_orig == *new_orig) {
				// this old one is still linked
				break;
			}
		}
		if (! new_orig.is_valid()) {
			// we didn't find this old end in the link, remove it
			SL_link_changed(*old_orig, link, "link_removed");
		}
	}
	old_dest.reset(old_dests);
	while (old_dest.next()) {  // check all of the dests
		new_dest.reset(dests);
		while (new_dest.next()) {
			if (*old_dest == *new_dest) {
				// this old one is still linked
				break;
			}
		}
		if (! new_dest.is_valid()) {
			// we didn't find this old end in the link, remove it
			SL_link_changed(*old_dest, link, "link_removed");
		}
	}
	// Now we look for ends which have either stayed, they get a
	// link changed message, or new ends, they get a link added message
	new_orig.reset(origins);
	while (new_orig.next()) {
		old_orig.reset(old_origins);
		while (old_orig.next()) {
			if (*new_orig == *old_orig) {
				// An original origin, link just changed
				SL_link_changed(*new_orig, link,
						"link_changed");
				break;
			}
		}
		if (! old_orig.is_valid()) {
			// we didn't find this new origin in the list
			SL_link_changed(*new_orig, link, "link_added");
		}
	}
	new_dest.reset(dests);
	while (new_dest.next()) {
		old_dest.reset(old_dests);
		while (old_dest.next()) {
			if (*new_dest == *old_dest) {
				// An original dest, link just changed
				SL_link_changed(*new_dest, link,
						"link_changed");
				break;
			}
		}
		if (! old_dest.is_valid()) {
			// we didn't find this new dest in the list
			SL_link_changed(*new_dest, link, "link_added");
		}
	}
	Tt_message link_chg = tt_pnotice_create(TT_SESSION, "tt_obj_changed");
	tt_message_arg_add(link_chg, TT_IN, "string", link);
	tterr = tt_message_send(link_chg);
	if (tt_is_err(tterr) && debug_flag) {
		fprintf(stderr, "Linkmaker: tt_message_send of notification failed with %d\n", tterr);
	}
	return LS_OK;
}

/* 
 * Send a notification message to the specified node about the specified
 * link.  This is called by the functions above which change links.
 */
void
SL_link_changed(char *node, char *link, char *change)
{
	Tt_message msg;
	Tt_status tterr;

	msg = tt_onotice_create(node, change);
	tt_message_arg_add(msg, TT_IN, "string", link);
	tterr = tt_message_send(msg);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_send failed with %d\n",
				tterr);
		}
		return;
	}
	if (trace_flag) {
		printf("Linkmaker: Sent %s message\n", change);
	}
}

