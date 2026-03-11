/*
 *
 * Sun_Include_Link.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/* 
 * This file implements the operations of the Sun_Include_Link otype
 */

#include <string.h>
#include "api/c/tt_c.h"
#include "api/c/ls_c.h"
#include "lm/link.h"
#include "lm/linkdb.h"
#include "lm/lm_xdr.h"
#include "linkmaker.h"
#include "util/tt_enumname.h"
#include "Sun_Include_Link.h"

extern int trace_flag, debug_flag;

Ls_status SIL_create_link(Tt_message msg);
Tt_callback_action SIL_create_link_cleanup(Tt_message msg, Tt_pattern);
Ls_status SIL_include_type(_Tt_string origin, _Tt_string dest,
			   _Tt_string &type);
void SIL_update_include(char *link);
Tt_callback_action SIL_include_link_cleanup(Tt_message msg, Tt_pattern);
Ls_status SIL_send_super(Tt_message msg, Tt_message_callback fn, void *data);
Ls_status SIL_delete_link(Tt_message msg);
Tt_callback_action SIL_delete_link_cleanup(Tt_message msg, Tt_pattern);
void SIL_check_update(Tt_message msg);

/* 
 * A notification message has matched an observe signature of the otype
 */
void
SIL_observe_msg(Tt_message msg, int opnum)
{
	switch (opnum) {
	      case SIL_end_deleted:
		break;
	      case SIL_end_changed:
		SIL_check_update(msg);
		break;
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unknown opnum - %d\n", opnum);
		}
		break;
	}
}

/* 
 * A request message has matched a handle signature of the otype
 */
Ls_status
SIL_handle_object_msg(Tt_message msg, int opnum)
{
	switch (opnum) {
	      case SIL_create:
		return SIL_create_link(msg);
	      case SIL_delete:
		return SIL_delete_link(msg);
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unknown opnum - %d\n", opnum);
		}
		return LS_ERR_INTERNAL;
	}
}

/* 
 * An include link is being created.  Check the args then get the origins
 * and destinations.  An include link is only allowed from a single origin
 * to a single destination.  Access the otypes for the origin and destination
 * and find a data type which the origin exports and the destination imports.
 * If this fails, the create fails.  Send the message on to the parent type
 * of this link type and await the reply.
 */
Ls_status
SIL_create_link(Tt_message msg)
{
	char *argtype;
	unsigned char *xorigins, *xdests;
	int cnt, len;
	Tt_status tterr;

	// check the args
	if ((cnt = tt_message_args_count(msg)) < 3) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has wrong number of args - %d\n",
				cnt);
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
	if (strcmp(argtype, "node_list") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 2 of wrong type - %s\n",
				argtype);
		}
		return LS_ERR_INTERNAL;
	}
	argtype = tt_message_arg_type(msg, 2);
	if (tt_is_err(tterr = tt_pointer_error(argtype))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_type failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (strcmp(argtype, "node_list") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: create msg has arg 3 of wrong type - %s\n",
				argtype);
		}
		return LS_ERR_INTERNAL;
	}
	// get the origins and destinations and decode them
	tterr = tt_message_arg_bval(msg, 1, (unsigned char **)&xorigins, &len);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_arg_bval failed with %d\n",
				tterr);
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
			fprintf(stderr, "Linkmaker: tt_message_arg_bval failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	_Tt_string dests_string;
	dests_string.set(xdests, len);
	_Tt_string_list_ptr dests;
	_ls_xdr_decode((xdrproc_t)_ls_xdr_node_list, &dests, dests_string);
	// only allow singleton end points
	if (origins->count() != 1 || dests->count() != 1) {
		return LS_ERR_INTERNAL;
	}
	_Tt_string origin((*origins)[0]);
	_Tt_string dest((*dests)[0]);
	SIL_create_data *data = (SIL_create_data *)malloc(
						     sizeof(SIL_create_data));
	// save the typename and the incoming msg for later
	data->typename = new _Tt_string;
	data->msg = msg;
	// compute the datatype common to the origin and destination
	Ls_status lserr = SIL_include_type(origin, dest, *(data->typename));
	if (lserr != LS_OK) {
		// couldn't find a get/put with same type
		return lserr;
	}
	int err = SIL_send_super(msg, SIL_create_link_cleanup, data);
	if (err != 0) {
		return LS_ERR;
	}
	return (Ls_status)-1;  // means don't reply
}

/* 
 * A send super create has returned, now we can finish up the create
 * operation.  Fetch the msg and typename from the user data cell and
 * if the create failed, pass on the failure.  Otherwise save the
 * include datatype on the link and reply with success.  Finally,
 * update the include link causing the origin contents to be sent
 * to the destination object.
 */
Tt_callback_action
SIL_create_link_cleanup(Tt_message msg, Tt_pattern)
{
	SIL_create_data *data;
	char *link;
	Tt_status tterr;
	Ls_status result;

	switch (tt_message_state(msg)) {
	      case TT_HANDLED:
		// What we expect, continue below
		result = LS_OK;
		break;
	      case TT_QUEUED:
	      case TT_STARTED:
		// Nothing to do
		return TT_CALLBACK_PROCESSED;
	      case TT_FAILED:
		// the create failed for some reason
		result = (Ls_status)tt_message_status(msg);
		break;
	      case TT_SENT:
		// confusingly, this is our own msg sent to us
		return TT_CALLBACK_CONTINUE;
	      case TT_CREATED:
	      case TT_REJECTED:
	      case TT_STATE_LAST:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received unusual state change - %s\n",
				_tt_enumname(tt_message_state(msg)));
		}
		return TT_CALLBACK_PROCESSED;
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received unknown state change - %d\n",
				tt_message_state(msg));
		}
		return TT_CALLBACK_PROCESSED;
	}
	data = (SIL_create_data *)tt_message_user(msg, 0);
	if (tt_is_err(tterr = tt_pointer_error(data))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_user failed with %d\n", tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (result != LS_OK) {
		// failed, return failure
		tterr = tt_message_status_set(data->msg, result);
		if (tt_is_err(tterr)) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_status_set failed with %d\n",
					tterr);
			}
			return TT_CALLBACK_PROCESSED;
		}
		tterr = tt_message_fail(data->msg);
		if (tt_is_err(tterr)) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_fail failed with %d\n",
					tterr);
			}
			return TT_CALLBACK_PROCESSED;
		}
		return TT_CALLBACK_PROCESSED;
	}
	// get the link and store the typename on it
	link = tt_message_object(msg);
	if (tt_is_err(tterr = tt_pointer_error(link))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (lm_set_prop(link, SIL_TYPE_PROPNAME, *(data->typename)) != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unable to set typename prop on link\n");
		}
		return TT_CALLBACK_PROCESSED;
	}
	// put in the link and reply
	tterr = tt_message_object_set(data->msg, link);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_object_set failed with %d\n",
				tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	tterr = tt_message_reply(data->msg);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_reply failed with %d\n",
				tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	delete data->typename;
	free((char *)data);
	// update the include by transmitting the data
	SIL_update_include(link);
	return TT_CALLBACK_PROCESSED;
}

/* 
 * Find a datatype, if any, which is exported by the origin node and
 * imported by the destination node via "get_contents" and "put_contents"
 * otype methods.
 */
Ls_status
SIL_include_type(_Tt_string origin, _Tt_string dest, _Tt_string &type)
{
	char *origin_type, *dest_type;
	Tt_status tterr;

	origin_type = tt_spec_type(origin);
	if (tt_is_err(tterr = tt_pointer_error(origin_type))) {
		// if debug
		fprintf(stderr, "Linkmaker: tt_spec_type failed with %d",
			tterr);
		return LS_ERR_INTERNAL;
	}
	dest_type = tt_spec_type(dest);
	if (tt_is_err(tterr = tt_pointer_error(dest_type))) {
		// if debug
		fprintf(stderr, "Linkmaker: tt_spec_type failed with %d\n", tterr);
		return LS_ERR_INTERNAL;
	}
	// Look for all signatures for exporting data and save the types
	_Tt_string_list_ptr gettypes(new _Tt_string_list);
	int i, sigcnt;
	Tt_mode arg_mode;
	char *sig_op, *arg_type;
	sigcnt = tt_otype_hsig_count(origin_type);
	if (tt_is_err(tterr = tt_int_error(sigcnt))) {
		// if debug
		fprintf(stderr, "Linkmaker: tt_otype_hsig_count failed with %d\n", tterr);
		return LS_ERR_INTERNAL;
	}
	for (i = 0; i < sigcnt; i++) {
		/* 
		 * For each handle signature of the otype, look for the
		 * get contents op.  If found, check the first arg for
		 * mode out and save the type on the list.
		 */
		sig_op = tt_otype_hsig_op(origin_type, i);
		if (tt_is_err(tterr = tt_pointer_error(sig_op))) {
			// if debug
			fprintf(stderr, "Linkmaker: tt_otype_hsig_op failed with %d\n", tterr);
			return LS_ERR_INTERNAL;
		}
		if (strcmp(sig_op, SIL_GET_DATA_OP) != 0) {
			continue;
		}
		arg_mode = tt_otype_hsig_arg_mode(origin_type, i, 0);
		if (tt_is_err(tterr = tt_int_error(arg_mode))) {
			// if debug
			fprintf(stderr, "Linkmaker: tt_otype_hsig_arg_mode failed with %d\n", tterr);
			continue;
		}
		if (arg_mode != TT_OUT) {
			// if debug
			fprintf(stderr, "Linkmaker: mode of first arg for get_contents for type %s is not 'out'?\n", origin_type);
			continue;
		}
		arg_type = tt_otype_hsig_arg_type(origin_type, i, 0);
		if (tt_is_err(tterr = tt_pointer_error(arg_type))) {
			// if debug
			fprintf(stderr, "Linkmaker: tt_otype_hsig_arg_type failed with %d\n", tterr);
			continue;
		}
		gettypes->append(_Tt_string(arg_type));
	}
	if (gettypes->count() == 0) {
		// we didn't find a get contents
		return LS_ERR;
	}
	// Now that we have all of the get type names, look for a put
	// with one of these types
	sigcnt = tt_otype_hsig_count(dest_type);
	if (tt_is_err(tterr = tt_int_error(sigcnt))) {
		// if debug
		fprintf(stderr, "Linkmaker: tt_otype_hsig_count failed with %d\n", tterr);
		return LS_ERR_INTERNAL;
	}
	for (i = 0; i < sigcnt; i++) {
		/* 
		 * For each handle signature of the otype, look for the
		 * put contents op.  If found, check the first arg for
		 * mode in and see if the type name is on the get types list.
		 * If so, return it.
		 */
		sig_op = tt_otype_hsig_op(dest_type, i);
		if (tt_is_err(tterr = tt_pointer_error(sig_op))) {
			// if debug
			fprintf(stderr, "Linkmaker: tt_otype_hsig_op failed with %d\n", tterr);
			return LS_ERR_INTERNAL;
		}
		if (strcmp(sig_op, SIL_PUT_DATA_OP) != 0) {
			continue;
		}
		arg_mode = tt_otype_hsig_arg_mode(dest_type, i, 0);
		if (tt_is_err(tterr = tt_int_error(arg_mode))) {
			// if debug
			fprintf(stderr, "Linkmaker: tt_otype_hsig_arg_mode failed with %d\n", tterr);
			continue;
		}
		if (arg_mode != TT_IN) {
			// if debug
			fprintf(stderr, "Linkmaker: mode of first arg for put_contents for type %s is not 'in'?\n", dest_type);
			continue;
		}
		arg_type = tt_otype_hsig_arg_type(dest_type, i, 0);
		if (tt_is_err(tterr = tt_pointer_error(arg_type))) {
			// if debug
			fprintf(stderr, "Linkmaker: tt_otype_hsig_arg_type failed with %d\n", tterr);
			continue;
		}
		_Tt_string_list_cursor typec(gettypes);
		while (typec.next()) {
			if (*typec == arg_type) {
				// found a type!
				type = *typec;
				return LS_OK;
			}
		}
	}
	// Didn't find a suitable type
	return LS_ERR;
}

/* 
 * Update an include link by transferring the data exported by the
 * origin node to the destination node.
 */
void
SIL_update_include(char *link)
{
	char *origin, *dest, *typename;
	Tt_message get_msg, put_msg;
	Ls_status lserr;
	Ls_link lh;

	lh = ls_link_open(link);
	origin = ls_link_origin(lh, 0);
	if ((lserr = (ls_status)tt_pointer_error(origin)) != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: ls_link_origin failed with %d\n", lserr);
		}
		return;
	}
	dest = ls_link_dest(lh, 0);
	if ((lserr = (ls_status)tt_pointer_error(dest)) != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: ls_link_dest failed with %d\n", lserr);
		}
		return;
	}
	typename = ls_link_prop(lh, SIL_TYPE_PROPNAME, 0);
	if ((lserr = (ls_status)tt_pointer_error(typename)) != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: ls_link_prop failed with %d\n", lserr);
		}
		return;
	}
	ls_link_close(lh);
	get_msg = tt_orequest_create(origin, "get_contents");
	tt_message_arg_add(get_msg, TT_OUT, typename, 0);
	tt_message_callback_add(get_msg, SIL_include_link_cleanup);

	// create the put message and save it as user data on the get
	// message - we'll send it when the get reply arrives
	put_msg = tt_orequest_create(dest, "put_contents");
	tt_message_user_set(get_msg, 0, put_msg);
	tt_message_user_set(get_msg, 1, link);
	Tt_status tterr;
	tterr = tt_message_send(get_msg);
	if (tt_is_err(tterr) && debug_flag) {
		fprintf(stderr, "Linkmaker: get_contents send failed with %d\n", tterr);
	}
}

/* 
 * The get message has returned for an include update, now we can send
 * off the put message which we created earlier.  First we need to
 * fill in the data received from the get message.
 */
Tt_callback_action
SIL_include_link_cleanup(Tt_message msg, Tt_pattern)
{
	Tt_message put_msg;
	unsigned char *value;
	int len;
	Ls_status result;

	switch (tt_message_state(msg)) {
	      case TT_HANDLED:
		// What we expect, continue below
		result = LS_OK;
		break;
	      case TT_QUEUED:
	      case TT_STARTED:
		// Nothing to do
		return TT_CALLBACK_PROCESSED;
	      case TT_FAILED:
	      case TT_REJECTED:
		// the get_contents failed for some reason
		result = LS_ERR;  // does which error matter?
		break;
	      case TT_SENT:
		// confusingly, this is our own msg sent to us
		return TT_CALLBACK_CONTINUE;
	      case TT_CREATED:
	      case TT_STATE_LAST:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received unusual state change - %s\n",
				_tt_enumname(tt_message_state(msg)));
		}
		return TT_CALLBACK_PROCESSED;
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received unknown state change - %d\n",
				tt_message_state(msg));
		}
		return TT_CALLBACK_PROCESSED;
	}
	if (result != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: get_contents failed\n");
		}
		char *link = (char *)tt_message_user(msg, 1);
		if (lm_set_prop(link, "Link_status", "Out-of-date") != 0) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: Unable to set prop on link\n");
			}
		}
		return TT_CALLBACK_PROCESSED;
	}
	put_msg = (Tt_message)tt_message_user(msg, 0);
	tt_message_arg_bval(msg, 0, &value, &len);
	tt_message_barg_add(put_msg, TT_IN, tt_message_arg_type(msg, 0),
			    value, len);
	tt_message_send(put_msg);
	return TT_CALLBACK_PROCESSED;
}

/* 
 * Forward a message to the super type.
 */
Ls_status
SIL_send_super(Tt_message msg, Tt_message_callback fn, void *data)
{
	Tt_message smsg;
	Tt_status tterr;

	smsg = tt_message_create_super(msg);
	if (tt_is_err(tterr = tt_pointer_error(smsg))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_super_create failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	if (fn) {
		tterr = tt_message_callback_add(smsg, fn);
		if (tt_is_err(tterr)) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_callback_add failed with %d\n",
					tterr);
			}
			return LS_ERR_INTERNAL;
		}
	}
	tterr = tt_message_user_set(smsg, 0, data);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_user_set failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	tterr = tt_message_send(smsg);
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_send failed with %d\n",
				tterr);
		}
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Delete an include link.
 * Someday we may do something, but for now, just forward it on.
 */
Ls_status
SIL_delete_link(Tt_message msg)
{
	int err = SIL_send_super(msg, SIL_delete_link_cleanup, msg);
	if (err != 0) {
		return LS_ERR;
	}
	return (Ls_status)-1;  // means don't reply
}

Tt_callback_action
SIL_delete_link_cleanup(Tt_message msg, Tt_pattern)
{
	Ls_status result;

	switch (tt_message_state(msg)) {
	      case TT_HANDLED:
		// What we expect, continue below
		result = LS_OK;
		break;
	      case TT_QUEUED:
	      case TT_STARTED:
		// Nothing to do
		return TT_CALLBACK_PROCESSED;
	      case TT_FAILED:
	      case TT_REJECTED:
		// the delete failed
		result = (Ls_status)tt_message_status(msg);
		break;
	      case TT_SENT:
		// confusingly, this is our own msg sent to us
		return TT_CALLBACK_CONTINUE;
	      case TT_CREATED:
	      case TT_STATE_LAST:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received unusual state change - %s\n",
				_tt_enumname(tt_message_state(msg)));
		}
		return TT_CALLBACK_PROCESSED;
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received unknown state change - %d\n",
				tt_message_state(msg));
		}
		return TT_CALLBACK_PROCESSED;
	}
	Tt_message del_msg = (Tt_message)tt_message_user(msg, 0);
	Tt_status tterr;
	if (result == LS_OK) {
		tterr = tt_message_reply(del_msg);
	} else {
		tterr = tt_message_status_set(del_msg, result);
		if (tt_is_err(tterr)) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_status_set failed with %d\n",
					tterr);
			}
			return TT_CALLBACK_PROCESSED;
		}
		tterr = tt_message_fail(del_msg);
	}
	if (tt_is_err(tterr)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_reply/fail failed with %d\n",
				tterr);
		}
		return TT_CALLBACK_PROCESSED;
	}
	return TT_CALLBACK_PROCESSED;
}

/* 
 * An end of this link changed.  If it is the origin end, update the
 * contents of the destination end.
 */
void
SIL_check_update(Tt_message msg)
{
	char *link, *node, *origin;
	Ls_link lh;

	link = tt_message_object(msg);
	lh = ls_link_open(link);
	node = tt_message_arg_val(msg, 0);
	origin = ls_link_origin(lh, 0);
	ls_link_close(lh);
	if (strcmp(origin, node) != 0) {
		// the origin didn't change, ignore
		return;
	}
	SIL_update_include(link);
	// forward the notification to our parent type
	SIL_send_super(msg, 0, 0);
}

