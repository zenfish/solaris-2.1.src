/*
 *
 * linkmaker.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdlib.h>
#include <stdio.h>
#include <sys/time.h>
#include <sysent.h>

#include <sys/resource.h>
#if defined(SVR4)	/* bug 1055809 */
extern "C" int getrlimit(int resource, struct rlimit *rlp);
#endif /* SVR4 */

#include <errno.h>
#include <string.h>
#include "api/c/tt_c.h"
#include "api/c/ls_c.h"
#include "lm/link.h"
#include "lm/linkdb.h"
#include "lm/lm_xdr.h"
#include "util/tt_enumname.h"
#include "util/copyright.h"
#include "util/tt_port.h"
#include "linkmaker.h"
#include "Sun_Link.h"
#include "Sun_Include_Link.h"

enum Return_type { LM_PTR, LM_INT, LM_STATUS };
const LM_MSG = 0;

void dispatch_msg(Tt_message msg);
void incoming_msg(Tt_message msg);
void handle_msg(Tt_message msg);
void observe_msg(Tt_message msg);
void lm_observe_msg(Tt_message msg, int opnum);
void handle_object_msg(Tt_message msg);
Ls_status lm_handle_object_msg(Tt_message msg, int opnum);
void lm_obj_changed(Tt_message msg, int deleted);
void handle_procedural_msg(Tt_message msg);
void print_msg(Tt_message msg);

char *LM_PTYPE = "Sun_Link_Maker";

char *my_sessid;
char *my_procid;
int trace_flag, debug_flag;

TT_INSERT_COPYRIGHT

/* 
 * This is the main function of the linkmaker - a program which manages
 * links.  The linkmaker provides no user interface, it only responds to
 * Tooltalk messages.  The main function checks any flags,
 * initializes tooltalk, then waits for messages to arrive.
 * 
 * Flags:
 * 	-t	Trace activity
 * 	-d	Debug prints
 *	-v	Version
 *	-h	Help
 */
void
main(int argc, char **argv)
{
	Tt_status	tterr;
	Ls_status	lserr;
	int		fd_tt;
	int		stackmark;
	Tt_message	msg;
	char	       *progname;
	char		c;

	trace_flag = debug_flag = 0;
	progname = *argv;
	while ((c = getopt(argc, argv, "tdvh")) != -1) {
		switch (c) {
		      case 't':
			trace_flag = 1;
			// includes debug msgs so fall through
		      case 'd':
			debug_flag = 1;
			break;
		      case 'v':
			_TT_PRINT_VERSIONS(progname)
			exit(0);
		      case 'h':
		      default:
			printf("Usage: %s -tdvh\n"
			       "\t-t\tTrace linkmaker activity\n"
			       "\t-d\tDebugging output\n"
			       "\t-v\tPrint out version number\n"
			       "\t-h\tPrint out this information\n",
			       progname);
			exit(0);
		}
	}
	// Initialize tooltalk
	stackmark = tt_mark();
	my_procid = tt_open();
	if (tt_is_err(tterr = tt_pointer_error(my_procid))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_open failed with %d\n", tterr);
		} else {
			fprintf(stderr, "Linkmaker: Unable to initialize\n");
		}
		exit(1);
	}
	lserr = ls_open();
	if (lserr != LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: ls_open failed with %d\n", lserr);
		} else {
			fprintf(stderr, "Linkmaker: Unable to initialize\n");
		}
		exit(1);
	}
	tterr = tt_ptype_declare(LM_PTYPE);
	if (tt_is_err(TT_OK)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_ptype_declare failed with %d\n", tterr);
		} else {
			fprintf(stderr, "Linkmaker: Unable to initialize\n");
		}
		exit(1);
	}
	my_sessid = tt_default_session();
	if (tt_is_err(tterr = tt_pointer_error(my_sessid))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_default_session failed with %d\n", tterr);
		} else {
			fprintf(stderr, "Linkmaker: Unable to initialize\n");
		}
		exit(1);
	}
	tterr = tt_session_join(my_sessid);
	if (tt_is_err(TT_OK)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_session_join failed with %d\n", tterr);
		} else {
			fprintf(stderr, "Linkmaker: Unable to initialize\n");
		}
		exit(1);
	}

	fd_tt = tt_fd();
	if (tt_is_err(tterr = tt_int_error(fd_tt))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_fd failed with %d\n", tterr);
		} else {
			fprintf(stderr, "Linkmaker: Unable to initialize\n");
		}
		exit(1);
	}
		
	if (trace_flag) {
		printf("Linkmaker: started\n");
	}

	// event loop
	while (1) {
		fd_set readfdmask;
		int sel;
		int width = _tt_getdtablesize();

		FD_ZERO(&readfdmask);
		FD_SET(fd_tt,&readfdmask);
		sel = select (width, &readfdmask, NULL, NULL, NULL);
		if (sel == 0) {
			continue;
		} else if (sel == -1) {
			if (errno == EINTR) {
				continue;
			}
			if (debug_flag) {
				perror("Linkmaker: select");
			}
			continue;
		}
		msg = tt_message_receive();
		if (msg == (Tt_message)0) {
			continue;
		}
		if (tt_is_err(tterr = tt_pointer_error(msg))) {
			if (tterr == TT_ERR_NOMP) {
				if (debug_flag) {
					fprintf(stderr,"Linkmaker: ttsession died.\n");
				}
				exit(0);
			}
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_receive failed with %d\n", tterr);
			}
			continue;
		}
		dispatch_msg(msg);
	}
}

/* 
 * A message has been received.  This message is either:
 * 1) a change of state (like a reply) of a message previously sent
 * 2) a request or notification for us to handle or observe
 */
void
dispatch_msg(Tt_message msg)
{
	Tt_state state;

	print_msg(msg);
	switch (state = tt_message_state(msg)) {
	      case TT_SENT:
		incoming_msg(msg);
		break;
	      case TT_HANDLED:
	      case TT_FAILED:
	      case TT_QUEUED:
	      case TT_STARTED:
	      case TT_REJECTED:
		if (debug_flag) {
			fprintf(stderr,
				"Linkmaker: Got reply but no callback? (op %s)\n",
				tt_message_op(msg));
		}
		break;
	      case TT_CREATED:
	      case TT_STATE_LAST:
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received message with funny state\n");
		}
		break;
	}
}

/* 
 * An incoming message.  This message is either a request to do
 * something, or a notification of some event.
 */
void
incoming_msg(Tt_message msg)
{
	char *handler;
	Tt_status tterr;

	// check to see if we are the handler for this message
	handler = tt_message_handler(msg);
	if (handler == (char *)0) {
		observe_msg(msg);
	} else if (tt_is_err(tterr = tt_pointer_error(handler))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_handler failed with %d\n", tterr);
		}
		return;
	} else if (strcmp(handler, my_procid) == 0) {
		handle_msg(msg);
	} else {
		observe_msg(msg);
	}
}

/* 
 * An incoming message which we must handle.  The message is either object
 * oriented (hence directed to a link object), or procedural (hence directed
 * at our process type).
 */
void
handle_msg(Tt_message msg)
{
	switch(tt_message_address(msg)) {
	      case TT_OBJECT:
	      case TT_OTYPE:
		handle_object_msg(msg);
		break;
	      case TT_PROCEDURE:
	      case TT_HANDLER:
		handle_procedural_msg(msg);
		break;
	      case TT_ADDRESS_LAST:
	      default:
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Received msg with unknown address type %d\n", (int)tt_message_address(msg));
		}
	}
}

/* 
 * A message to be observed - no reply
 */
void
observe_msg(Tt_message msg)
{
	Tt_status tterr;
	int opnum;

	// if this was the message that caused us to be started by
	// ttsession then we're required to reply.
	if (tt_message_status(msg) == TT_WRN_START_MESSAGE) {
		(void)tt_message_reply(msg);
	}
	// should check otype in msg to make sure we understand it?
	opnum = tt_message_opnum(msg);
	if (tt_is_err(tterr = tt_int_error(opnum))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_opnum failed with %d\n", tterr);
		}
		return;
	}
	/* 
	 * The opnum is used to figure out which signature this notification
	 * matched.  The observe signatures are divided (by number range) into
	 * each of the types, either link manager (through the ptype), the
	 * Sun_Link otype, the Sun_Include_Link otype, etc.
	 */
	if (opnum >= lm_start && opnum < lm_end) {
		lm_observe_msg(msg, opnum);
	} else if (opnum >= SL_start && opnum < SL_end) {
		SL_observe_msg(msg, opnum);
	} else if (opnum >= SIL_start && opnum < SIL_end) {
		SIL_observe_msg(msg, opnum);
	} else {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unknown opnum - %d\n",
				opnum);
		}
	}

	return;
}

/* 
 * Observe a notification matched by a ptype observe signature
 */
void
lm_observe_msg(Tt_message msg, int opnum)
{
	switch (opnum) {
	      case obj_changed:
		lm_obj_changed(msg, 0);
		break;
	      case obj_deleted:
		lm_obj_changed(msg, 1);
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
 * Handle an object request.  The opnum is used to distinguish which otype
 * the request is directed at.  If a return value is provided, do the reply
 * for the message.
 */
void
handle_object_msg(Tt_message msg)
{
	Tt_status tterr;
	int opnum;
	Ls_status err;

	opnum = tt_message_opnum(msg);
	if (tt_is_err(tterr = tt_int_error(opnum))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_opnum failed with %d\n", tterr);
		}
		return;
	}
	if (opnum >= lm_start && opnum < lm_end) {
		err = lm_handle_object_msg(msg, opnum);
	} else if (opnum >= SL_start && opnum < SL_end) {
		err = SL_handle_object_msg(msg, opnum);
	} else if (opnum >= SIL_start && opnum < SIL_end) {
		err = SIL_handle_object_msg(msg, opnum);
	} else {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Unknown opnum - %d\n",
				opnum);
		}
		err = LS_ERR_INTERNAL;
	}
	if (err == -1) {
		// means don't reply
		return;
	}
	if (err == LS_OK) {
		tterr = tt_message_reply(msg);
	} else {
		tterr = tt_message_status_set(msg, err);
		if (tt_is_err(TT_OK)) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: tt_message_status_set failed with %d\n", tterr);
			}
			return;
		}
		tterr = tt_message_fail(msg);
	}
	if (tt_is_err(TT_OK)) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: tt_message_reply/fail failed with %d\n", tterr);
		}
		return;
	}
	if (trace_flag) {
		printf("Linkmaker: Replied to `%s` message with status %d\n",
		       tt_message_op(msg), err);
	}
}

/* 
 * Handle a link manager object message.  For now, there aren't any.
 */
Ls_status
lm_handle_object_msg(Tt_message /* msg */, int /* opnum */)
{
	// None (now)
	return LS_OK;
}

/* 
 * A tt_obj_changed or tt_obj_deleted notification has arrived.  Look up
 * the links for the node which was changed (the first arg) and for each
 * link, send a "end_changed" or "end_deleted" object oriented
 * notification.
 */
void
lm_obj_changed(Tt_message msg, int deleted)
{
	// look up all of the links for the changed node (first arg)
	char *node;
	Tt_status tterr;

	if (tt_message_args_count(msg) == 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: No objid in tt_obj_changed msg\n");
		}
		return;
	}
	if (tt_message_arg_mode(msg, 0) != TT_IN) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Wrong mode for objid arg in tt_obj_changed msg\n");
		}
		return;
	}
	if (strcmp(tt_message_arg_type(msg, 0), "string") != 0) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: Wrong type for objid in tt_obj_changed msg\n");
		}
		return;
	}
	node = tt_message_arg_val(msg, 0);
	int linkcnt = ls_node_links_count(node);
	if (tt_is_err(tterr = tt_int_error(linkcnt))) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: ls_node_links_count failed with %d\n", tterr);
		}
		return;
	}
	int i;
	char *link;
	Tt_message nmsg;
	for (i = 0; i < linkcnt; i++) {
		link = ls_node_link(node, i);
		if (tt_is_err(tterr = tt_pointer_error(link))) {
			if (debug_flag) {
				fprintf(stderr, "Linkmaker: Failure getting link %d for node\n", i);
			}
			continue;
		}
		nmsg = tt_onotice_create(link, deleted ? "end_deleted" :
					                 "end_changed");
		tt_message_arg_add(nmsg, TT_IN, "string", node);
		tterr = tt_message_send(nmsg);
		if (tt_is_err(tterr) && debug_flag) {
			fprintf(stderr, "Linkmaker: end_changed/deleted message failed with %d\n", tterr);
		}
	}
}

/* 
 * Handle a request to the link manager ptype.
 */
void
handle_procedural_msg(Tt_message /* msg */)
{
	// None (now)
}

/* 
 * Print out a message which has been received - for debugging only.
 */
void
print_msg(Tt_message msg)
{
	char *op, *state_name, *node, *linkname;
	Tt_state state;
	Tt_status tterr;
	Tt_address paradigm;
	Ls_link lh;

	if (! trace_flag) return;
	op = tt_message_op(msg);
	if (tt_is_err(tterr = tt_pointer_error(op))) {
		fprintf(stderr, "Linkmaker: tt_message_op failed with %d\n", tterr);
		op = "<unknown>";
	}
	state = tt_message_state(msg);
	if (tt_is_err(tterr = tt_int_error(state))) {
		fprintf(stderr, "Linkmaker: tt_message_state failed with %d\n", tterr);
		state_name = "<unknown>";
	} else {
		state_name = _tt_enumname(state);
	}
	linkname = (char *)0;
	paradigm = tt_message_address(msg);
	if (tt_is_err(tterr = tt_int_error(paradigm))) {
		fprintf(stderr, "Linkmaker: tt_message_address failed with %d\n", tterr);
	} else if (paradigm == TT_OBJECT) {
		node = tt_message_object(msg);
		if (tt_is_err(tterr = tt_pointer_error(node))) {
			fprintf(stderr, "Linkmaker: tt_message_object failed with %d\n", tterr);
		} else {
			lh = ls_link_open(node);
			linkname = ls_link_prop(lh, "name", 0);
			if (tt_is_err(tterr = tt_pointer_error(linkname))) {
				linkname = (char *)0;
			}
			ls_link_close(lh);
		}
	}
	printf("Linkmaker: Received operation `%s` with state %s", op, state_name);
	if (linkname) {
		printf(" for link `%s`\n", linkname);
	} else {
		printf("\n");
	}
}

/* 
 * Set a link prop value directly.  Doing an ls_link_write involves sending
 * ourselves a message, which makes things very complicated.
 */
int
lm_set_prop(char *link, char *propname, char *value)
{
	_Ls_lm_status lserr;
	_Ls_linkdb_ptr ldb;

	lserr = _ls_linkdb_open_link(link, ldb, 1);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: _ls_linkdb_open failed with %d\n", lserr);
		}
		return 1;
	}
	_Tt_string_list_ptr newvals(new _Tt_string_list);
	newvals->append(_Tt_string(value));
 	_Ls_link_change_list_ptr changes(new _Ls_link_change_list);
	changes->append(new _Ls_link_change(_LS_SET_PROP, propname, newvals));
	lserr = ldb->write(link, changes);
	if (lserr != _LS_OK) {
		if (debug_flag) {
			fprintf(stderr, "Linkmaker: ldb->write failed with %d\n", lserr);
		}
		return 1;
	}
	return 0;
}

