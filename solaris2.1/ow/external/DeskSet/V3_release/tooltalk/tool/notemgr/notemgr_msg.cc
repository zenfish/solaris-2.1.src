/*
 * notemgr_msg.cc - ToolTalk message handling for Note Manager.
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <string.h>
#include <tt_c.h>
#include <ls_c.h>
#include "notemgr_utils.h"
#include "notemgr_api.h"
#include "notemgr.h"
#include "notemgr_msg.h"

/*
 * External Variables
 */
extern char	       *our_process_name;
extern char	       *session_id;
extern int		tt_filedesc;
extern bool_t		trace_msgs;
extern bool_t		last_msg_was_processed_in_callback;
extern Attr_attribute	INSTANCE;
extern notemgr_module  *the_notemgr;

/*
 * Procedure Declarations
 */
static Ls_status	handle_unbidden_msg( Tt_message msg );
static Ls_status	handle_notification( Tt_message msg );
static Ls_status	handle_request( Tt_message msg );
static Ls_status	handle_display( Tt_message msg );
static Ls_status	reply_and_destroy( Tt_message msg );
static Ls_status	fail_and_destroy( Tt_message msg );
static Ls_status	reject_and_destroy( Tt_message msg );
static Tt_status	my_tt_message_reply( Tt_message msg );
static Tt_status	my_tt_message_fail( Tt_message msg );
static Tt_status	my_tt_message_reject( Tt_message msg );

/*
 * tooltalk_msg_retriever() - Retrieve and handle a ToolTalk message.
 *	This callback is registered with the Notifier to handle activity
 *	on tt_filedesc.
 */
Notify_value
tooltalk_msg_retriever( Notify_client /* client */, int /* filedesc */ )
{
	Tt_message	msg;
	Tt_class	msg_class;
	bool_t		required_to_reply = FALSE;

	note_msg_err( tt_message_receive());
	switch (err_noted) {
	    case TT_ERR_NOMP:
		notify_set_input_func( (Notify_client)INSTANCE,
				       NOTIFY_FUNC_NULL,
				       tt_filedesc );
		return NOTIFY_DONE;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	msg = msg_returned;
	/*
	 * We are required to reply, fail, or reject a message if its
         * status tells us it's the message that started us.  Since we
	 * always reply, fail, or reject requests, we only need to
	 * remember to reply if it's a notice.
	 */
	int status = tt_message_status( msg );
	if (status == TT_WRN_START_MESSAGE) {
		note_int_err( (Tt_class)tt_message_class( msg ));
		msg_class = (Tt_class)int_returned;
		if (msg_class == TT_NOTICE) {
			required_to_reply = TRUE;
		}
	}
	Notify_value val = (Notify_value) tooltalk_msg_handler( msg );
	if (required_to_reply) {
		note_err( my_tt_message_reply( msg ));
	}
	return val;
}

/*
 * tooltalk_msg_handler() - Handle a ToolTalk message.
 */
int
tooltalk_msg_handler( Tt_message msg )
{
	int	state;

	if (trace_msgs) {
		if ((msg != NULL) || (! last_msg_was_processed_in_callback)) {
			(void) fprintf( stderr, "%s: Received message...\n",
					our_process_name );
			print_message( msg );
			last_msg_was_processed_in_callback = FALSE;
		}
	}
	if (msg != NULL) {
		/*
		 * Check if it's a reply to a request we've sent.
		 */
		note_int_err( tt_message_state( msg ));
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_POINTER:
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		state = (Tt_state)int_returned;
		if (state == TT_HANDLED) {
			/*
			 * It's a reply to a request we sent.
			 */
		} else {
			(void) handle_unbidden_msg( msg );
		}
	}
	return NOTIFY_DONE;

}

/*
 * handle_unbidden_msg() - Handle a message that isn't a reply.
 *	This message is either a request to do something, or a
 *	notification of some event.  Since we don't register any
 *	dynamic patterns, these are the result of a signature in
 *	our ptype.
 */
static Ls_status
handle_unbidden_msg( Tt_message msg )
{
	Tt_class msg_class;

	note_int_err( (Tt_class)tt_message_class( msg ));
	msg_class = (Tt_class)int_returned;
	switch ( msg_class ) {
	      case TT_NOTICE:
		return handle_notification( msg );
	      case TT_REQUEST:
		return handle_request( msg );
	      default:
		(void) fprintf( stderr,
			        "%s: handle_unbidden_msg(): Unknown message "
			        "class: \"%s\"\n", our_process_name,
			        enumname( msg_class ) );
		print_message( msg );
		return (Ls_status)TT_ERR_INTERNAL;
	}
}

/*
 * handle_notification() - Deal with a message which we merely observe.
 */
static Ls_status
handle_notification( Tt_message msg )
{
	char *op;

	note_ptr_err( tt_message_op(msg) );
	op = ptr_returned;
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_POINTER:
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			my_tt_free( op );
			return (Ls_status)err_noted;
		}
	}
	if ( STRING_EQUAL(op, LS_SUN_LINK_CAN_END)) {
		the_notemgr->can_end_link_set( TRUE );
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_SUN_LINK_CANNOT_END)) {
		the_notemgr->can_end_link_set( FALSE );
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_SUN_LINK_FILTER_NEW)) {
		/*
		 * Re-init ourselves, rereading all our notes.
		 */
		if (the_notemgr->init() != NM_OK) {
			if (xv_destroy_safe( the_notemgr->win ) != XV_OK) {
				/*
				 * Sorry, but we've got to go down if
				 * init() fails.
				 */
				xv_destroy( the_notemgr->win );
			}
		}
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_NODE_ADDED_OP)) {
		/*
		 * TO_DO: LS_NODE_ADDED_OP
		 */
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_NODE_DELETED_OP)) {
		/*
		 * TO_DO: LS_NODE_DELETED_OP
		 */
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_LINK_ADDED_OP)) {
		/*
		 * TO_DO: LS_LINK_ADDED_OP
		 */
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_LINK_CHANGED_OP)) {
		/*
		 * TO_DO: LS_LINK_CHANGED_OP
		 */
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else if ( STRING_EQUAL(op, LS_LINK_REMOVED_OP)) {
		/*
		 * TO_DO: LS_LINK_REMOVED_OP
		 */
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)err_noted;
	} else {
		fprintf( stderr,
			 "%s: handle_notification(): "
			 "Unknown notification \"%s\"\n",
			 our_process_name, (char *)op );
		print_message( msg );
		note_err( tt_message_destroy( msg ));
		my_tt_free( op );
		return (Ls_status)LS_ERR_BAD_NOTIFICATION_OP;
	}
}

/*
 * handle_request() - Deal with a "request" -- either a message which
 *	we must handle, or the reply to a request we've made.
 */
static Ls_status
handle_request( Tt_message msg )
{
	char	       *op;
	Ls_status	val2return = LS_OK;

	note_int_err( tt_message_state( msg ));
	if (IS_TT_ERR(err_noted)) {
		return (Ls_status)err_noted;
	}
	Tt_state msg_state = (Tt_state)int_returned;
	note_ptr_err(tt_message_op(msg));
	if (IS_TT_ERR(err_noted)) {
		return (Ls_status)err_noted;
	}
	op = ptr_returned;
	switch (msg_state) {
	    case TT_SENT:
		if ( STRING_EQUAL( op, LS_ANCHOR_DISPLAY_OP)) {
			val2return = handle_display( msg );
		} else if ( STRING_EQUAL( op, LS_ANCHOR_CHECK_OP)) {
			/*
			 * TO_DO: LS_ANCHOR_CHECK_OP
			 */
			val2return = reject_and_destroy( msg );
		} else if ( STRING_EQUAL( op, LS_ANCHOR_GET_CONTENTS_OP)) {
			/*
			 * TO_DO: LS_ANCHOR_GET_CONTENTS_OP
			 */
			val2return = reject_and_destroy( msg );
		} else if ( STRING_EQUAL( op, LS_ANCHOR_PUT_CONTENTS_OP)) {
			/*
			 * TO_DO: LS_ANCHOR_PUT_CONTENTS_OP
			 */
			val2return = reject_and_destroy( msg );
		} else {
			fprintf( stderr,
				 "%s: handle_request(): Unknown request \"%s\"\n",
				 our_process_name, (char *)op );
			val2return = reject_and_destroy( msg );
		}
		break;
	    case TT_FAILED:
		if (! trace_msgs) {
			fprintf( stderr, "%s: Message failed:\n",
				 our_process_name );
			print_message( msg );
		}
	    case TT_HANDLED:
		break;
	    default:
		break;
	}
	my_tt_free( op );
	return val2return;
}

/*
 * handle_display()
 */
static Ls_status
handle_display( Tt_message msg )
{
	int mem_mark = tt_mark();
	/*
	 * Get the spec id of the note to display.
	 */
	note_ptr_err( tt_message_object( msg ));
	if (IS_TT_ERR(err_noted)) {
		return fail_and_destroy( msg );
	}
	char *spec_id = string_duplicate( ptr_returned );
	the_notemgr->deiconify();
	if (the_notemgr->open_note( spec_id ) != NM_OK) {
		my_tt_release( mem_mark );
		return fail_and_destroy( msg );
	}
	my_tt_release( mem_mark );
	return reply_and_destroy( msg );
}

/*
 * handle_links_delete_reply()
 */
Tt_callback_action
handle_links_delete_reply( Tt_message msg, Tt_pattern /* pattern */ )
{
	Ls_status	msg_status;

	int mem_mark = tt_mark();
	if (trace_msgs) {
		fprintf( stderr, "%s: Received message in callback...\n",
			 our_process_name );
		print_message( msg );
	}
	last_msg_was_processed_in_callback = TRUE;
	note_int_err( tt_message_state( msg ));
	if (IS_TT_ERR(err_noted)) {
		my_tt_release( mem_mark );
		return TT_CALLBACK_PROCESSED;
	}
	Tt_state msg_state = (Tt_state)int_returned;
	switch (msg_state) {
	    case TT_HANDLED:
		/*
		 * Get the linkmgr's opinion of how the operation went.
		 * The last argument of all linkmgr replies is the status.
		 */
		note_int_err( tt_message_args_count( msg ));
		if (IS_TT_ERR(err_noted)) {
			my_tt_release( mem_mark );
			return TT_CALLBACK_PROCESSED;
		}
		int status_arg = int_returned - 1;
		int status = (int)LS_ERR_INTERNAL;
		note_err( tt_message_arg_ival( msg, status_arg, &status ));
		if (IS_TT_ERR(err_noted)) {
			my_tt_release( mem_mark );
			return TT_CALLBACK_PROCESSED;
		}
		Ls_status delete_status = (Ls_status)status;
		if (delete_status != LS_OK) {
			/*
			 * Cancel is the only normal error.
			 */
			if (delete_status == LS_ERR_CANCEL) {
				my_tt_release( mem_mark );
				return TT_CALLBACK_PROCESSED;
			}
			(void) fprintf( stderr, "%s: %s:%d: "
				        "handle_links_delete_reply(): "
				        "Link delete disambiguation has "
				        "resulted in %s\n", our_process_name,
				        __FILE__, __LINE__,
					enumname( delete_status ));
			my_tt_release( mem_mark );
			return TT_CALLBACK_PROCESSED;
		}
		/*
		 * Find out if the object(s) the user wants deleted
		 * are links or anchors.
		 */
		int are_nodes = 0;
		note_err( tt_message_arg_ival( msg, NODES_DELETE_ARE_NODES_ARG, &are_nodes ));
		if (IS_TT_ERR(err_noted)) {
			my_tt_release( mem_mark );
			return TT_CALLBACK_PROCESSED;
		}
		if (are_nodes == 0) {
			/*
			 * destroy the links
			 */
			char	      **link_ids;
			unsigned char  *bytes;
			int		bytes_len;

			note_err( tt_message_arg_bval( msg, NODES_DELETE_OIDS_TO_DELETE_ARG, &bytes, &bytes_len ));
			if (IS_TT_ERR(err_noted)) {
				my_tt_release( mem_mark );
				return TT_CALLBACK_PROCESSED;
			}
			ls_string_list_decode( bytes, bytes_len, &link_ids );
			int i = -1;
			while (link_ids[++i] != NULL) {
				/*
				 * Generate the destroy message.
				 */
				note_msg_err( ls_link_destroy( link_ids[i] ));
				if (IS_TT_ERR(err_noted)) {
					continue;
				}
				Tt_message destroy_msg = msg_returned;
				/*
				 * Send the destroy message to the link.
				 */
				note_err( my_tt_message_send( destroy_msg ));
				if (IS_TT_ERR(err_noted)) {
					continue;
				}
			}
		} else {
			/*
			 * TO_DO: put up notice telling user to delete
			 * the whole note, and not just its anchor.
			 */
		}
		my_tt_release( mem_mark );
		return TT_CALLBACK_PROCESSED;
	    case TT_FAILED:
		msg_status = (Ls_status)tt_message_status( msg );
		fprintf( stderr,
			 "%s: %s:%d: handle_links_delete_reply(): "
			 "Link delete disambiguation has failed "
			 "with status %s...\n",
			 our_process_name, __FILE__, __LINE__,
			 enumname(msg_status) );
		print_message( msg );
		my_tt_release( mem_mark );
		return TT_CALLBACK_PROCESSED;
	    default:
		my_tt_release( mem_mark );
		return TT_CALLBACK_PROCESSED;
	}

} /* handle_links_delete_reply() */

/*
 * reply_and_destroy()
 */
Ls_status
reply_and_destroy( Tt_message msg )
{
	if (msg == NULL) {
		return LS_OK;
	} else {
		note_err( my_tt_message_reply( msg ));
		if (IS_TT_ERR(err_noted)) {
			return (Ls_status)err_noted;
		}
		note_err( tt_message_destroy( msg ));
		return (Ls_status)err_noted;
	}
} /* reply_and_destroy() */

/*
 * fail_and_destroy() - Fail the message and destroy it.
 */
static Ls_status
fail_and_destroy( Tt_message msg ) {
	Ls_status status;

	note_err( my_tt_message_fail( msg ));
	switch (err_noted) {
	    case TT_OK:
	    case TT_ERR_POINTER:
		status = (Ls_status)err_noted;
	    case TT_ERR_NOMP:
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	note_err( tt_message_destroy( msg ));
	switch (err_noted) {
	    case TT_OK:
		return status;
	    case TT_ERR_POINTER:
	    case TT_ERR_NOTHANDLER:
		return (Ls_status)err_noted;
	    case TT_ERR_NOMP:
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return (Ls_status)err_noted;

} /* fail_and_destroy() */

/*
 * reject_and_destroy() - Reject the message and destroy it.
 */
static Ls_status
reject_and_destroy( Tt_message msg ) {
	Ls_status status;

	note_err( my_tt_message_reject( msg ));
	switch (err_noted) {
	    case TT_OK:
	    case TT_ERR_POINTER:
		status = (Ls_status)err_noted;
	    case TT_ERR_NOMP:
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	note_err( tt_message_destroy( msg ));
	switch (err_noted) {
	    case TT_OK:
		return status;
	    case TT_ERR_POINTER:
	    case TT_ERR_NOTHANDLER:
		return (Ls_status)err_noted;
	    case TT_ERR_NOMP:
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return (Ls_status)err_noted;
} /* reject_and_destroy() */

/*
 * object_msg_create() - Create a message to send to an object.
 */
Tt_message
object_msg_create( Tt_class the_class, const char *oid, const char *op,
		   Tt_status *how_it_went )
{
	Tt_message msg;

	switch (the_class) {
	    case TT_NOTICE:
		note_msg_err( tt_onotice_create( (char *)oid, (char *)op ));
		break;
	    case TT_REQUEST:
		note_msg_err( tt_orequest_create( (char *)oid, (char *)op ));
		break;
	    case TT_CLASS_UNDEFINED:
	    case TT_CLASS_LAST:
	    default:
		*how_it_went = (Tt_status)LS_ERR_INTERNAL;
		return (Tt_message)NULL;
	}
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_POINTER:
		*how_it_went = err_noted;
		return (Tt_message)NULL;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			*how_it_went = err_noted;
			return (Tt_message)NULL;
		}
	}
	msg = msg_returned;
	*how_it_went = err_noted;
	return msg;
}

/*
 * procedure_msg_create() - Create a message to invoke a procedure.
 */
Tt_message
procedure_msg_create( Tt_class the_class, const char *op,
		      Tt_status *how_it_went )
{
	Tt_message msg;

	switch (the_class) {
	    case TT_NOTICE:
		note_msg_err( tt_pnotice_create( TT_SESSION, (char *)op ));
		break;
	    case TT_REQUEST:
		note_msg_err( tt_prequest_create( TT_SESSION, (char *)op ));
		break;
	    case TT_CLASS_UNDEFINED:
	    case TT_CLASS_LAST:
	    default:
		*how_it_went = (Tt_status)LS_ERR_INTERNAL;
		return (Tt_message)NULL;
	}
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_POINTER:
		*how_it_went = err_noted;
		return (Tt_message)NULL;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			*how_it_went = err_noted;
			return (Tt_message)NULL;
		}
	}
	msg = msg_returned;
	note_err( tt_message_session_set(msg, session_id));
	switch (err_noted) {
	    case TT_ERR_POINTER:
		*how_it_went = err_noted;
		return (Tt_message)NULL;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	*how_it_went = err_noted;
	return msg;
}

/*
 * my_tt_message_send() - Call tt_message_send().
 */
Tt_status
my_tt_message_send( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Sending message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_send( msg );
}

/*
 * my_tt_message_reply() - Call tt_message_reply().
 */
static Tt_status
my_tt_message_reply( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Replying to message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_reply( msg );
}

/*
 * my_tt_message_fail() - Call tt_message_fail().
 */
static Tt_status
my_tt_message_fail( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Failing message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_fail( msg );
}

/*
 * my_tt_message_reject() - Call tt_message_reject().
 */
static Tt_status
my_tt_message_reject( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Rejecting message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_reject( msg );
}
