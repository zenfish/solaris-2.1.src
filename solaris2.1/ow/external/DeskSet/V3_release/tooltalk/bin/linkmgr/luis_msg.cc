/*
 * luis_msg.cc - ToolTalk message handling for the Link Service UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <string.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <api/c/tt_c.h>
#include <api/c/ls_c.h>
#include <util/tt_enumname.h>
#include <util/ls_enumname.h>
#include <util/tt_string.h>
#include "luis_api.h"
#include "ui_status.h"
#include "luis_utils.h"
#include "ctrl_panel.h"
#include "previewer.h"
#include "props.h"
#include "nodelink_chooser.h"
#include "node_chooser.h"
#include "error.h"
#include "luis_msg.h"

/*
 * External Variables
 */
extern char		       *our_process_name;
extern _Tt_string		session_id;
extern int			tt_filedesc;
extern bool_t			trace_msgs;
extern bool_t			last_msg_was_processed_in_callback;
extern bool_t			exercise_reject_bug;
extern object_list_info	       *the_selected_nodes;
extern link_list_info	       *the_selected_links;
extern ctrl_panel_module       *the_ctrl_panel;
extern previewer_module	       *the_previewer;
extern props_module            *the_props;
extern nodelink_chooser_module *the_nodelink_deleter;
extern nodelink_chooser_module *the_nodelink_follower;
extern node_chooser_module     *the_link_maker;
extern error_module	       *the_error_panel;

/*
 * Procedure Declarations
 */
static Ui_status	handle_unbidden_msg( Tt_message msg );
static Ui_status	handle_notification( Tt_message msg );
static Ui_status	handle_request( Tt_message msg );
static Ui_status	handle_nodes_delete( Tt_message msg );
static Ui_status	handle_links_follow( Tt_message msg );
static Tt_callback_action reply_to_links_follow(
				Tt_message msg, Tt_pattern pattern );
static Ui_status	handle_link_make( Tt_message msg,
				Link_maker_state linker_state );
static Ui_status	reply_to_link_start( Tt_message *msg,
				Ui_status suggested_result, char *node_chosen );
static Ui_status	start_a_link_end( Tt_message *msg,
				Ui_status suggested_result, char *node_chosen );
static Tt_callback_action reply_to_link_end(
				Tt_message msg, Tt_pattern pattern );
static _Tt_string	session_link_src_node(
				Ui_status *session_prop_get_status );
static int		load_nodes_of_msg( Tt_message msg );
static _Tt_string	msg_get_string_arg( Tt_message msg, int nth_arg,
				Ui_status *how_it_went );
static Ui_status	msg_get_nodelist_arg( Tt_message msg, int nth_arg,
				char ***strings_ptr );
static Ui_status	fail_and_destroy( Tt_message msg );
static Ui_status	reject_and_destroy( Tt_message msg );
static Tt_status	ls_ui_message_reply( Tt_message msg );
static Tt_status	ls_ui_message_fail( Tt_message msg );
static Tt_status	ls_ui_message_reject( Tt_message msg );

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
		note_err( ls_ui_message_reply( msg ));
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
			(void) fprintf( stderr, "%s: Was not expecting "
				        "this reply...\n", our_process_name );
			print_message( msg );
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
static Ui_status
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
			        _tt_enumname( msg_class ) );
		print_message( msg );
		return (Ui_status)TT_ERR_INTERNAL;
	}
}

/*
 * handle_notification() - Deal with a message which we merely observe.
 */
static Ui_status
handle_notification( Tt_message msg )
{
	_Tt_string op;

	note_ptr_err( tt_message_op(msg) );
	switch (err_noted) {
	    case TT_OK:
		op = ptr_returned;
		my_tt_free( ptr_returned );
		break;
	    case TT_ERR_POINTER:
		note_err( tt_message_destroy( msg ));
		return (Ui_status)err_noted;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			return (Ui_status)err_noted;
		}
	}
	if ( op == LS_NODES_SELECTED ) {
		(void) load_nodes_of_msg( msg );
		//the_ctrl_panel->deiconify();
		//the_previewer->activate();
		note_err( tt_message_destroy( msg ));
		return (Ui_status)err_noted;
	} else {
		print_message( msg );
		fprintf( stderr,
			 "%s: handle_notification(): "
			 "Unknown notification \"%s\"\n",
			 our_process_name, (char *)op );
		note_err( tt_message_destroy( msg ));
		return (Ui_status)LS_ERR_BAD_NOTIFICATION_OP;
	}
}

/*
 * handle_request() - Deal with a "request" -- a message which we must handle.
 */
static Ui_status
handle_request( Tt_message msg )
{
	_Tt_string op;

	note_ptr_err(tt_message_op(msg));
	switch (err_noted) {
	    case TT_OK:
		op = ptr_returned;
		my_tt_free( ptr_returned );
		break;
	    case TT_ERR_POINTER:
		return reject_and_destroy( msg );
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
		return (Ui_status)err_noted;
	}
	if ( op == LS_NODES_PROPS) {
		(void) load_nodes_of_msg( msg );
		//the_ctrl_panel->deiconify();
		// change setting to "General" category
		// before switching page (bug fix: #1049853)
		xv_set(the_props->general_custom_setting, 
			 PANEL_VALUE, 0, NULL);
		the_props->set_page( GENERAL );
		the_props->activate();
		return reply_and_destroy( msg, (char *)op,
					  NODES_PROPS_STATUS_ARG, UI_OK );
	} else if ( op == LS_SUN_LINKS_PROPS) {
		(void) load_nodes_of_msg( msg );
		//the_ctrl_panel->deiconify();
		// change setting to "General" category
		// before switching page (bug fix: #1049853)
		xv_set(the_props->general_custom_setting, 
			 PANEL_VALUE, 0, NULL);
		the_props->set_page( GENERAL );
		the_props->activate();
		return reply_and_destroy( msg, (char *)op,
					  LINKS_PROPS_STATUS_ARG, UI_OK );
	} else if ( op == LS_NODES_DELETION_DISAMBIGUATE) {
		return handle_nodes_delete( msg );
	} else if ( op == LS_SUN_LINKS_FOLLOW) {
		return handle_links_follow( msg );
	} else if ( op == LS_SUN_LINK_START) {
		return handle_link_make( msg, LINK_MAKER_START_LINK );
	} else if ( op == LS_SUN_LINK_END) {
		return handle_link_make( msg, LINK_MAKER_END_LINK );
	} else {
		fprintf( stderr,
			 "%s: handle_request(): Unknown request \"%s\"\n",
			 our_process_name, (char *)op );
		return reject_and_destroy( msg );
	}
}

/*
 * handle_nodes_delete() - Delete some links or nodes.
 */
static Ui_status
handle_nodes_delete( Tt_message msg ) {
	int		num_args;
	int		nodes_added;
	int		num_links;
	_Tt_string	node_id;
	char	      **node_ids	= NULL;
	int		first_ttmalloc;
	Ui_status	status;

	first_ttmalloc = tt_mark();
	/*
	 * Reply to any outstanding LS_NODES_DELETION_DISAMBIGUATE message.
	 */
	reply_to_nodes_delete( &the_nodelink_deleter->last_msg, UI_OK,
			       TRUE, NULL );
	the_nodelink_deleter->last_msg = msg;
	/*
	 * Flush whatever might be in the node/link chooser.
	 */
	the_nodelink_deleter->nodes->flush();
	the_nodelink_deleter->links->flush();

	num_args = tt_message_args_count( msg );
	if (num_args <= 0) {
		(void) fprintf( stderr, "%s: handle_nodes_delete(): "
			        "no arguments in %s message! "
			        "See for yourself:\n",
			        our_process_name, LS_NODES_DELETION_DISAMBIGUATE );
		the_nodelink_deleter->last_msg = NULL;
		my_tt_release( first_ttmalloc );
		return fail_and_destroy( msg );
	} else {
		status = msg_get_nodelist_arg( msg, 0, &node_ids );
		if ((!IS_TT_ERR(status)) && (node_ids != NULL)) {
			int i = 0;
			while (node_ids[i] != NULL) {
				node_id = node_ids[i];
				the_nodelink_deleter->nodes->
					add_node( node_id );
				i++;
			}
		} else {
			(void) fprintf( stderr, "%s: handle_nodes_delete(): "
					"Could not discern any nodes in "
					"argument 0 of this %s message:\n",
					our_process_name, LS_NODES_DELETION_DISAMBIGUATE );
			the_nodelink_deleter->last_msg = NULL;
			my_tt_release( first_ttmalloc );
			return fail_and_destroy( msg );
		}
	}
	the_nodelink_deleter->nodes->enlist_nodes();

	nodes_added = the_nodelink_deleter->nodes->nodes->ids->count();
	if (nodes_added <= 0) {
		status = reply_to_nodes_delete( &the_nodelink_deleter->last_msg,
					        (Ui_status)LS_ERR_NO_NODES_IN_MSG,
					        TRUE, NULL );
		if (status == UI_OK) {
			status = (Ui_status)LS_ERR_NO_NODES_IN_MSG;
		}
	} else if (nodes_added == 1) {
		node_id = (_Tt_string)
			  (*the_nodelink_deleter->nodes->nodes->ids)[0];
		note_int_err( ls_node_links_count( (char *)node_id ));
		switch (err_noted) {
		    case TT_OK:
			num_links = int_returned;
			break;
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			status = reply_to_nodes_delete(
					&the_nodelink_deleter->last_msg,
					(Ui_status)err_noted, TRUE, NULL );
			if (status == UI_OK) {
				status = (Ui_status)err_noted;
			}
			the_nodelink_deleter->last_msg = NULL;
			my_tt_release( first_ttmalloc );
			return status;
		    default:
			if (IS_TT_ERR(err_noted)) {
				// With our dying breath.
				status = reply_to_nodes_delete(
						&the_nodelink_deleter->last_msg,
						(Ui_status)err_noted, TRUE,
						NULL );
				DIE( (int)err_noted );
			}
		}
		if (num_links <= 0) {
			_Tt_string_list_ptr short_node_list(
							new _Tt_string_list);
			/*
			 * If there's only one linkless node, just reply
			 * that we want it deleted.
			 */
			short_node_list->push( node_id );
			status = reply_to_nodes_delete(
					&the_nodelink_deleter->last_msg,
					UI_OK, TRUE, short_node_list );
		} else {
			the_nodelink_deleter->nodes->select_entry( 0 );
#ifdef LIST_KNOWS_LISTERS
			the_nodelink_deleter->links->links->get_links_of_node(
				(_Tt_string)(*the_nodelink_deleter->nodes->
						nodes->ids)[0] );
			the_nodelink_deleter->links->links->draw_links();
#else
			the_nodelink_deleter->links->get_links_of_node(
				(_Tt_string)(*the_nodelink_deleter->nodes->
						nodes->ids)[0] );
			the_nodelink_deleter->links->enlist_links();
#endif
			if (the_nodelink_deleter->links->num_entries() > 0) {
				the_nodelink_deleter->links->select_entry( 0 );
			}
			the_nodelink_deleter->set_buttons();
			the_nodelink_deleter->activate();
			status = UI_OK;
		}
	} else {
		the_nodelink_deleter->nodes->select_entry( 0 );
#ifdef LIST_KNOWS_LISTERS
		the_nodelink_deleter->links->links->get_links_of_node(
			(_Tt_string)
			(*the_nodelink_deleter->nodes->nodes->ids)[0] );
		the_nodelink_deleter->links->links->draw_links();
#else
		the_nodelink_deleter->links->get_links_of_node(
			(_Tt_string)
			(*the_nodelink_deleter->nodes->nodes->ids)[0] );
		the_nodelink_deleter->links->enlist_links();
#endif
		if (the_nodelink_deleter->links->num_entries() > 0) {
			the_nodelink_deleter->links->select_entry( 0 );
		}
		the_nodelink_deleter->set_buttons();
		//the_ctrl_panel->deiconify();
		the_nodelink_deleter->activate();
		status = UI_OK;
	}
	my_tt_release( first_ttmalloc );
	return status;

} /* handle_nodes_delete() */

/*
 * reply_to_nodes_delete() - Reply to the this LS_NODES_DELETION_DISAMBIGUATE msg,
 *	and set the given message pointer to NULL.
 *	oids can safely be NULL only if result == LS_ERR_CANCEL.
 */
Ui_status
reply_to_nodes_delete( Tt_message *msg, Ui_status result, bool_t are_nodes,
		       _Tt_string_list_ptr oids )
{
	Ui_status		status;
	unsigned char  	       *opaque_data;
	int			opaque_data_len;
	_Tt_string_list_ptr	empty_oids_list(new _Tt_string_list);

	if (*msg == NULL) {
		return UI_OK;
	} else {
		/*
		 * Fill in boolean are_nodes field.
		 */
		note_err( tt_message_arg_ival_set( *msg, NODES_DELETE_ARE_NODES_ARG, are_nodes ));
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_NUM:
			(void) fprintf( stderr, "%s: reply_to_nodes_delete(): "
				        "I expect at least %d arguments in "
				        "a %s message:\n", our_process_name,
				        NODES_DELETE_ARE_NODES_ARG + 1,
				        LS_NODES_DELETION_DISAMBIGUATE );
			status = fail_and_destroy( *msg );
			*msg = NULL;
			if (IS_TT_ERR(status)) {
				return status;
			} else {
				return (Ui_status)err_noted;
			}
			/*NOTREACHED*/
		    default:
			if (IS_TT_ERR(err_noted)) {
			        (void) fail_and_destroy( *msg );
				*msg = NULL;
				DIE( (int)err_noted );
			}
		}
		/*
		 * Fill in oids_to_delete field.
		 */
		if (result == LS_ERR_CANCEL) {
			opaque_data_len = string_list_encode(
						empty_oids_list, &opaque_data );
		} else {
			opaque_data_len = string_list_encode(
						oids, &opaque_data );
		}
		note_err( tt_message_arg_bval_set( *msg, NODES_DELETE_OIDS_TO_DELETE_ARG, opaque_data, opaque_data_len ));
		switch (err_noted) {
		    case TT_OK:
		    case TT_ERR_POINTER:
			break;
		    case TT_ERR_NUM:
			(void) fprintf( stderr, "%s: reply_to_nodes_deletey(): "
				        "I expect at least %d arguments in "
				        "a %s message:\n", our_process_name,
				        NODES_DELETE_OIDS_TO_DELETE_ARG + 1,
				        LS_NODES_DELETION_DISAMBIGUATE );
			status = fail_and_destroy( *msg );
			*msg = NULL;
			if (IS_TT_ERR(status)) {
				return status;
			} else {
				return (Ui_status)err_noted;
			}
			/*NOTREACHED*/
		    default:
			if (IS_TT_ERR(err_noted)) {
			        (void) fail_and_destroy( *msg );
				*msg = NULL;
				DIE( (int)err_noted );
			}
		}
		/*
		 * Fill in status field, reply, and destroy.
		 */
		status = reply_and_destroy( *msg,
					    LS_NODES_DELETION_DISAMBIGUATE,
					    NODES_DELETE_STATUS_ARG, result );
		*msg = NULL;
		if (IS_TT_ERR(status)) {
			return status;
		} else {
			return (Ui_status)err_noted;
		}
	}
} /* reply_to_nodes_delete() */

/*
 * handle_links_follow() - Follow one of the links from one of these nodes.
 */
static Ui_status
handle_links_follow( Tt_message msg ) {
	int		num_args;
	int		nodes_added;
	int		num_links;
	_Tt_string	node_id;
	char	      **node_ids	= NULL;
	int		first_ttmalloc;
	Ui_status	status;

	first_ttmalloc = tt_mark();
	/*
	 * Reply to any outstanding LS_SUN_LINKS_FOLLOW message.
	 */
	start_a_link_follow( &the_nodelink_follower->last_msg, NULL, NULL,
			     (Ui_status)LS_ERR_CANCEL );
	the_nodelink_follower->last_msg = msg;
	/*
	 * Flush whatever might be in the node/link follower.
	 */
	the_nodelink_follower->nodes->flush();
	the_nodelink_follower->links->flush();

	num_args = tt_message_args_count( msg );
	if (num_args <= 0) {
		(void) fprintf( stderr, "%s: handle_links_follow(): "
			        "no arguments in %s message! "
			        "See for yourself:\n",
			        our_process_name, LS_NODES_DELETION_DISAMBIGUATE );
		the_nodelink_follower->last_msg = NULL;
		my_tt_release( first_ttmalloc );
		return fail_and_destroy( msg );
	} else {
		status = msg_get_nodelist_arg( msg, 0, &node_ids );
		if ((!IS_TT_ERR(status)) && (node_ids != NULL)) {
			int i = 0;
			while (node_ids[i] != NULL) {
				node_id = node_ids[i];
				the_nodelink_follower->nodes->
					add_node( node_id );
				i++;
			}
		} else {
			(void) fprintf( stderr, "%s: handle_links_follow(): "
					"Could not discern any nodes in "
					"argument 0 of this %s message:\n",
					our_process_name, LS_NODES_DELETION_DISAMBIGUATE );
			the_nodelink_follower->last_msg = NULL;
			my_tt_release( first_ttmalloc );
			return fail_and_destroy( msg );
		}
	}
	the_nodelink_follower->nodes->enlist_nodes();

	nodes_added = the_nodelink_follower->nodes->nodes->ids->count();
	if (nodes_added <= 0) {
		status = start_a_link_follow(
				&the_nodelink_follower->last_msg, NULL,
				NULL, (Ui_status)LS_ERR_NO_NODES_IN_MSG );
		if (status == UI_OK) {
			status = (Ui_status)LS_ERR_NO_NODES_IN_MSG;
		}
	} else if (nodes_added == 1) {
		node_id = (_Tt_string)
			  (*the_nodelink_follower->nodes->nodes->ids)[0];
		note_int_err( ls_node_links_count( (char *)node_id ));
		switch (err_noted) {
		    case TT_OK:
			num_links = int_returned;
			break;
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			status = start_a_link_follow(
					&the_nodelink_follower->last_msg,
					NULL, NULL, (Ui_status)err_noted );
			if (status == UI_OK) {
				status = (Ui_status)err_noted;
			}
			my_tt_release( first_ttmalloc );
			return status;
		    default:
			if (IS_TT_ERR(err_noted)) {
				// With our dying breath.
				status = start_a_link_follow(
					      &the_nodelink_follower->last_msg,
					      NULL, NULL,
					      (Ui_status)err_noted );
				DIE( (int)err_noted );
			}
		}
		if (num_links <= 0) {
			/*
			 * If there's only one linkless node, just cancel.
			 */
			status = start_a_link_follow(
					&the_nodelink_follower->last_msg,
					NULL, NULL, (Ui_status)LS_ERR_CANCEL );
		} else if (num_links == 1) {
			/*
			 * If there's 1 node with 1 link, follow!
			 */
			_Tt_string	link_id;

			note_int_err( ls_node_links_in_count((char *)node_id));
			Ui_status link_count_status = (Ui_status)err_noted;
			switch (err_noted) {
			    case TT_OK:
				break;
			    case TT_ERR_DBAVAIL:
			    case TT_ERR_OBJID:
				status = start_a_link_follow(
					      &the_nodelink_follower->last_msg,
					      NULL, NULL,
					      (Ui_status)err_noted );
				my_tt_release( first_ttmalloc );
				return (Ui_status)link_count_status;
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
			}
			if (int_returned >= 1) {
				note_ptr_err( ls_node_link_in((char *)node_id, 0));
			} else {
				note_ptr_err( ls_node_link_out((char *)node_id, 0));
			}
			Ui_status link_id_status = (Ui_status)err_noted;
			switch (err_noted) {
			    case TT_OK:
				link_id = ptr_returned;
				break;
			    case TT_ERR_DBAVAIL:
			    case TT_ERR_NUM:
			    case TT_ERR_OBJID:
				status = start_a_link_follow(
					      &the_nodelink_follower->last_msg,
					      NULL, NULL,
					      (Ui_status)err_noted );
				my_tt_release( first_ttmalloc );
				return (Ui_status)link_id_status;
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
			}
			status = start_a_link_follow(
					&the_nodelink_follower->last_msg,
					(char *)node_id, (char *)link_id,
					(Ui_status)link_id_status );
		} else {
			/*
			 * TO_DO: Use the link chooser.
			 */
			the_nodelink_follower->nodes->select_entry( 0 );
#ifdef LIST_KNOWS_LISTERS
			the_nodelink_follower->links->links->get_links_of_node(
#else
			the_nodelink_follower->links->get_links_of_node(
#endif
				(_Tt_string)(*the_nodelink_follower->nodes->
						nodes->ids)[0] );
			the_nodelink_follower->links->enlist_links();
			if (the_nodelink_follower->links->num_entries() > 0) {
				the_nodelink_follower->links->select_entry( 0 );
			}
			the_nodelink_follower->set_buttons();
			//the_ctrl_panel->deiconify();
			the_nodelink_follower->activate();
			status = UI_OK;
		}
	} else {
		the_nodelink_follower->nodes->select_entry( 0 );
#ifdef LIST_KNOWS_LISTERS
		the_nodelink_follower->links->links->get_links_of_node(
#else
		the_nodelink_follower->links->get_links_of_node(
#endif
			(_Tt_string)
			(*the_nodelink_follower->nodes->nodes->ids)[0] );
		the_nodelink_follower->links->enlist_links();
		if (the_nodelink_follower->links->num_entries() > 0) {
			the_nodelink_follower->links->select_entry( 0 );
		}
		the_nodelink_follower->set_buttons();
		//the_ctrl_panel->deiconify();
		the_nodelink_follower->activate();
		status = UI_OK;
	}
	my_tt_release( first_ttmalloc );
	return status;

} /* handle_links_follow() */

/*
 * start_a_link_follow() - If all is well, initiate the ls_link_follow()
 *	process; otherwise, reply immediately to this message and
 *	set the given message pointer to NULL.
 */
Ui_status
start_a_link_follow( Tt_message *msg, char *node_chosen,
		      char *link_chosen, Ui_status suggested_result )
{
	Ui_status	arg_val_set_status;
	Ui_status	actual_result;
	Tt_message	follow_msg;

	if (*msg == NULL) {
		return UI_OK;
	} else {
		/*
		 * Fill in node_id_chosen field.
		 */
		note_err( tt_message_arg_val_set( *msg, LINKS_FOLLOW_NODE_CHOSEN_ARG, node_chosen ));
		arg_val_set_status = (Ui_status)err_noted;
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_NUM:
			(void) fprintf( stderr, "%s: start_a_link_follow(): "
				        "I expect at least %d arguments in "
				        "a %s message:\n", our_process_name,
				        LINKS_FOLLOW_NODE_CHOSEN_ARG + 1,
				        LS_SUN_LINKS_FOLLOW );
			(void) fail_and_destroy( *msg );
			*msg = NULL;
			return arg_val_set_status;
		    default:
			if (IS_TT_ERR(err_noted)) {
			        (void) fail_and_destroy( *msg );
				*msg = NULL;
				DIE( (int)err_noted );
			}
		}
		/*
		 * Fill in link_id_chosen field.
		 */
		note_err( tt_message_arg_val_set( *msg, LINKS_FOLLOW_LINK_CHOSEN_ARG, link_chosen ));
		arg_val_set_status = (Ui_status)err_noted;
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_NUM:
			(void) fprintf( stderr, "%s: start_a_link_follow(): "
				        "I expect at least %d arguments in "
				        "a %s message:\n", our_process_name,
				        LINKS_FOLLOW_LINK_CHOSEN_ARG + 1,
				        LS_SUN_LINKS_FOLLOW );
			(void) fail_and_destroy( *msg );
			*msg = NULL;
			return arg_val_set_status;
		    default:
			if (IS_TT_ERR(err_noted)) {
			        (void) fail_and_destroy( *msg );
				*msg = NULL;
				DIE( (int)err_noted );
			}
		}
		/*
		 * If it's suggested we follow the link, generate the
		 * link-follow message, install a callback on it, and
		 * ship it.
		 */
		actual_result = suggested_result;
		if (suggested_result == UI_OK) {
			note_msg_err( ls_link_follow( link_chosen, node_chosen ));
			actual_result = (Ui_status)err_noted;
			switch (err_noted) {
			    case TT_OK:
				break;
			    case TT_ERR_OBJID:
			    case TT_ERR_NOMP:
			    case TT_ERR_DBAVAIL:
			    case TT_ERR_INVALID:
				(void) fail_and_destroy( *msg );
				*msg = NULL;
				return actual_result;
			    case TT_ERR_DBEXIST:
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
			}
			follow_msg = msg_returned;
			if (actual_result == UI_OK) {
				note_err( tt_message_callback_add( follow_msg, reply_to_links_follow ));
				actual_result = (Ui_status)err_noted;
				switch (err_noted) {
			    	    // TO_DO: tt_message_callback_add() errors?
				    default:
					if (IS_TT_ERR(err_noted)) {
						DIE( (int)err_noted );
					}
				}
				if (actual_result == UI_OK) {
					/*
					 * Hang our pointer to the
					 * LS_SUN_LINKS_FOLLOW request
					 * as user data on the
					 * ls_link_follow() request,
					 * so that we can fetch the
					 * former during the callback
					 * for the latter.
					 */
					note_err( tt_message_user_set( follow_msg, 0, (void *)msg ));
					switch (err_noted) {
					    case TT_ERR_POINTER:
						break;
					    default:
						if (IS_TT_ERR(err_noted)) {
							DIE( (int)err_noted );
						}
					}
					note_err( ls_ui_message_send( follow_msg ));
					actual_result = (Ui_status)err_noted;
					switch (err_noted) {
					    case TT_OK:
						break;
					    case TT_ERR_POINTER:
						break;
					    default:
						if (IS_TT_ERR(err_noted)) {
							DIE( (int)err_noted );
						}
					}
				}
			}
		}
		if (actual_result != UI_OK) {
			/*
			 * If no follow message was sent, then fill in
			 * status field, reply, and destroy.
			 */
			(void) reply_and_destroy( *msg, LS_SUN_LINKS_FOLLOW,
						  LINKS_FOLLOW_STATUS_ARG,
						  actual_result );
			*msg = NULL;
		}
		return actual_result;
	}
} /* start_a_link_follow() */

/*
 * reply_to_links_follow() - Reply to the outstanding LS_SUN_LINKS_FOLLOW
 *	that caused us to send the ls_link_follow() message that we are
 *	being called back about.  If we get here, then start_a_link_follow()
 *	is guaranteed to have filled in all the TT_OUT fields for the
 *	LS_SUN_LINKS_FOLLOW request except for the status.  We also assume
 *	that UI_OK is the status to return, unless the ls_link_follow()
 *	message says there was a problem.
 */
static Tt_callback_action
reply_to_links_follow( Tt_message msg, Tt_pattern /* pattern */ ) {
	Tt_message     *request;
	Tt_state	msg_state;
	_Tt_string	spec;
	_Tt_string	file;

#ifndef REPLY
#define REPLY( status_to_return )					\
	(void) reply_and_destroy( *request, LS_SUN_LINKS_FOLLOW,	\
				  LINKS_FOLLOW_STATUS_ARG,		\
				  (Ui_status)status_to_return );	\
	*request = NULL
#endif

	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Received message in callback...\n",
				our_process_name );
		print_message( msg );
		last_msg_was_processed_in_callback = TRUE;
	}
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
	msg_state = (Tt_state)int_returned;
	/*
	 * Retrieve the LS_SUN_LINKS_FOLLOW request that caused us to
	 * issue this ls_link_follow() request.
	 */
	note_voidptr_err( tt_message_user( msg, 0 ));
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
	request = (Tt_message *)voidptr_returned;
	if (request == NULL) {
		(void) fprintf( stderr, "%s: %s:%d: reply_to_links_follow(): "
			        "I can't find the application's request "
			        "that I stored on my <follow> message.\n",
			        our_process_name, __FILE__, __LINE__ );
		return TT_CALLBACK_PROCESSED;
	}
	if (*request == NULL) {
		/*
		 * If the request pointer (i.e., the last_msg field of
		 * the chooser in charge of this transaction) is null,
		 * we assume that means that the user initiated another
		 * LS_SUN_LINKS_FOLLOW request before we got an answer
		 * to the ls_link_follow() request that we only just
		 * fired off.  So now the linkmaker has replied to our
		 * request, but it's too late, and we've already told
		 * _our_ requestor that the follow has been canceled.
		 * The ideal way to handle this is to have the chooser
		 * in charge maintain a linked list of LS_SUN_LINKS_FOLLOW
		 * requests that have a ls_link_follow() request under
		 * way.  In that case, this is the point at which you
		 * would search the linked list for the request that
		 * this follow was initiated for.
		 */
		return TT_CALLBACK_PROCESSED;
	}
	switch (msg_state) {
	    case TT_HANDLED:
#ifdef LINKMAKER_REQUESTS_HAVE_STATUS_ARG
		/*
		 * Get the linkmaker's opinion of how the follow went.
		 * This is ifdef'd out because there is no longer a
		 * status arg in follow messages.
		 */
		note_int_err( tt_message_args_count( msg ));
		switch (err_noted) {
		    case TT_ERR_POINTER:
			REPLY( err_noted );
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				REPLY( err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		int status_arg = int_returned - 1;
		note_voidptr_err( tt_message_arg_val( msg, status_arg ));
		switch (err_noted) {
		    case TT_ERR_NUM:
		    case TT_ERR_POINTER:
			REPLY( err_noted );
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				REPLY( err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		Ls_status follow_status = (Ls_status)voidptr_returned;
		/*
		 * Send that opinion in the reply to our requestor.
		 */
		REPLY( follow_status );
#else
		REPLY( LS_OK );
#endif /* LINKMAKER_REQUESTS_HAVE_STATUS_ARG */
		return TT_CALLBACK_PROCESSED;
	    case TT_FAILED:
		int status = tt_message_status( msg );
		switch (status) {
		    case TT_ERR_FILE:
			/*
			 * Hygiene.  Someone moved the file out from
			 * underneath us, so we're going to ask the
			 * user to find it for us.
			 */
			note_ptr_err( (char *)tt_message_arg_val( msg, FOLLOW_BAD_NODE_ARG ));
			if (IS_TT_ERR(err_noted)) {
				(void) fail_and_destroy( *request );
				*request = NULL;
				return TT_CALLBACK_PROCESSED;
			}
			spec = ptr_returned;
			note_ptr_err( tt_spec_file( (char *)spec ));
			if (IS_TT_ERR(err_noted)) {
				(void) fail_and_destroy( *request );
				*request = NULL;
				return TT_CALLBACK_PROCESSED;
			}
			file = ptr_returned;
			the_error_panel->oldpath_set( file );
			the_error_panel->activate();
			return TT_CALLBACK_PROCESSED;
		    case TT_ERR_OBJID:
		    default:
			note_err( tt_message_status_set( *request, status ));
			(void) fail_and_destroy( *request );
			*request = NULL;
			return TT_CALLBACK_PROCESSED;
		}
	    case TT_CREATED:
	    case TT_SENT:
	    case TT_QUEUED:
	    case TT_STARTED:
		/*
		 * Don't NULL out our pointer to the request we're waiting
		 * to reply to; we still haven't replied to it.
		 */
		return TT_CALLBACK_PROCESSED;
	    case TT_REJECTED:
	    case TT_STATE_LAST:
	    default:
		(void) fprintf( stderr,
			        "%s: %s:%d: reply_to_links_follow(): Got "
			        "message with state <%s>!  Passing it on...\n",
			        our_process_name, __FILE__, __LINE__,
			        _tt_enumname( msg_state ) );
		return TT_CALLBACK_CONTINUE;
	}

#undef REPLY
} /* reply_to_links_follow() */

/*
 * handle_link_make() - Start a link from one of these nodes.
 */
static Ui_status
handle_link_make( Tt_message msg, Link_maker_state linker_state ) {
	int		num_args;
	int		nodes_added;
	_Tt_string	node_id;
	_Tt_string	source_node;
	char	      **node_ids	= NULL;
	int		first_ttmalloc;
	Ui_status	session_prop_get_status;
	Ui_status	status;

	first_ttmalloc = tt_mark();
	/*
	 * Reply to any outstanding LINK_START message.
	 */
	reply_to_link_make( linker_state, &the_link_maker->last_msg, NULL,
			    (Ui_status)LS_ERR_CANCEL );
	the_link_maker->assign_msg( msg );
	the_link_maker->linker_state = linker_state;
	/*
	 * Flush whatever might be in the link starter.
	 */
	the_link_maker->nodes->flush();

	if (linker_state == LINK_MAKER_END_LINK) {
		/*
		 * Gong LINK_END immediately if there's no session link.
		 */
		source_node = session_link_src_node( &session_prop_get_status );
		if (    IS_TT_ERR(session_prop_get_status)
		     || NULL_OR_EMPTY(source_node))
		{
			my_tt_release( first_ttmalloc );
			return reply_to_link_make( linker_state,
						   &the_link_maker->last_msg,
						   NULL,
						   (Ui_status)LS_ERR_NO_SESSION_LINK );
		}
	}

	num_args = tt_message_args_count( msg );
	if (num_args <= 0) {
		(void) fprintf( stderr, "%s: handle_link_make(): "
			        "no arguments in %s message! "
			        "See for yourself:\n",
			        our_process_name, LS_NODES_DELETION_DISAMBIGUATE );
		the_link_maker->assign_msg( NULL );
		my_tt_release( first_ttmalloc );
		return fail_and_destroy( msg );
	} else {
		status = msg_get_nodelist_arg( msg, 0, &node_ids );
		if ((!IS_TT_ERR(status)) && (node_ids != NULL)) {
			int i = 0;
			while (node_ids[i] != NULL) {
				node_id = node_ids[i];
				the_link_maker->nodes->
					add_node( node_id );
				i++;
			}
		} else {
			(void) fprintf( stderr, "%s: handle_link_make(): "
					"Could not discern any nodes in "
					"argument 0 of this %s message:\n",
					our_process_name, LS_NODES_DELETION_DISAMBIGUATE );
			the_link_maker->assign_msg( NULL );
			my_tt_release( first_ttmalloc );
			return fail_and_destroy( msg );
		}
	}
	the_link_maker->nodes->enlist_nodes();

	nodes_added = the_link_maker->nodes->nodes->ids->count();
	if (nodes_added <= 0) {
		status = reply_to_link_make( linker_state,
					     &the_link_maker->last_msg, NULL,
					     (Ui_status)LS_ERR_NO_NODES_IN_MSG );
		if (status == UI_OK) {
			status = (Ui_status)LS_ERR_NO_NODES_IN_MSG;
		}
	} else if (nodes_added == 1) {
		/*
		 * Only one node, so reply that it's the one.
		 */
		node_id = (_Tt_string)
			  (*the_link_maker->nodes->nodes->ids)[0];
		status = reply_to_link_make( linker_state, 
					     &the_link_maker->last_msg,
					     (char *)node_id, UI_OK );
	} else {
		the_link_maker->nodes->select_entry( 0 );
		the_link_maker->set_buttons();
		//the_ctrl_panel->deiconify();
		the_link_maker->activate();
		status = UI_OK;
	}
	my_tt_release( first_ttmalloc );
	return status;

} /* handle_link_make() */

/*
 * reply_to_link_make() - Reply to the this LS_SUN_LINK_START,END msg.
 *	If the message is LS_SUN_LINK_END and all is well, we'll
 *	really just install a callback that will actually reply to
 *	the message.  In either the case, the end result will be that
 *	the message will be replied to and the message pointer will be
 *	set to NULL afterwards.
 */
Ui_status
reply_to_link_make( Link_maker_state linker_state, Tt_message *msg,
		    char *node_chosen, Ui_status suggested_result )
{
	Ui_status	reply_status;
	Ui_status	arg_val_set_status;
	int		node_chosen_arg;
	int		status_arg;

	if (*msg == NULL) {
		return UI_OK;
	} else {
		/*
		 * Fill in node_id_chosen field.
		 */
		if (linker_state == LINK_MAKER_START_LINK) {
			 node_chosen_arg = LINK_START_NODE_CHOSEN_ARG;
			 status_arg	 = LINK_START_STATUS_ARG;
		} else {
			 node_chosen_arg = LINK_END_NODE_CHOSEN_ARG;
			 status_arg	 = LINK_END_STATUS_ARG;
		}
		note_err( tt_message_arg_val_set( *msg, node_chosen_arg, node_chosen ));
		arg_val_set_status = (Ui_status)err_noted;
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_NUM:
			(void) fprintf( stderr, "%s: reply_to_link_make(): "
				        "I expect at least %d arguments in "
				        "a %s message:\n", our_process_name,
				        node_chosen_arg + 1,
				        LS_SUN_LINK_START );
			reply_status = fail_and_destroy( *msg );
			*msg = NULL;
			if (IS_TT_ERR(reply_status)) {
				return reply_status;
			} else {
				return arg_val_set_status;
			}
			/*NOTREACHED*/
		    default:
			if (IS_TT_ERR(err_noted)) {
			        (void) fail_and_destroy( *msg );
				*msg = NULL;
				DIE( (int)arg_val_set_status );
			}
		}
		/*
		 * Do the link start or end.
		 */
		if (linker_state == LINK_MAKER_START_LINK) {
			return reply_to_link_start( msg, suggested_result,
						    node_chosen );
		} else {
			return start_a_link_end( msg, suggested_result,
					       node_chosen );
		}
	}
} /* reply_to_link_make() */

/*
 * reply_to_link_start() - Reply to a LS_SUN_LINK_START, and, if suggested,
 *	start the link and send out a notice to that effect.
 */
static Ui_status
reply_to_link_start( Tt_message *msg, Ui_status suggested_result,
		     char *node_chosen )
{
	Ui_status 	actual_result;
	Ui_status	reply_status;
	_Tt_string	node_id = node_chosen;
	_Tt_string	source_node;
	bool_t		was_a_session_link	= FALSE;

	actual_result = suggested_result;
	if (suggested_result == UI_OK) {
		Ui_status status;
		/*
		 * Was a link already started?
		 */
		source_node = session_link_src_node( &status );
		if (    ! IS_TT_ERR(status)
		     && ! NULL_OR_EMPTY(source_node))
		{
			was_a_session_link = TRUE;
		}
		/*
		 * Store the node id in a session property.
		 */
		note_err( tt_session_bprop_set( (char *)session_id, SESSION_LINK, (unsigned char *)(char *)node_id, node_id.len() ));
		actual_result = (Ui_status)err_noted;
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_PROPNAME:
		    case TT_ERR_PROPLEN:
		    case TT_ERR_DBAVAIL:
			break;
		    default:
			if (IS_TT_ERR(err_noted)) {
				fail_and_destroy( *msg );
				DIE( (int)err_noted );
				return actual_result;
			}
		}
	}
	/*
	 * Fill in status field, reply, and destroy.
	 */
	reply_status = reply_and_destroy( *msg, LS_SUN_LINK_START,
					  LINK_START_STATUS_ARG,
					  actual_result );
	*msg = NULL;
	/*
	 * If we are successful, tell the world.
	 * But don't send a LS_SUN_LINK_CAN_END if there already
	 * was a session link.
	 */
	if (    ! IS_TT_ERR(actual_result)
	     && ! was_a_session_link )
	{
		Tt_message	make_link_msg;
		Tt_status	create_status;

		make_link_msg = procedure_msg_create( TT_NOTICE,
						      LS_SUN_LINK_CAN_END,
						      &create_status );
		if (! IS_TT_ERR(create_status)) {
			note_err( ls_ui_message_send( make_link_msg ));
			switch (err_noted) {
			    case TT_ERR_POINTER:
				break;
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
			}
			note_err( tt_message_destroy( make_link_msg ));
		}
	}
	return actual_result;

} /* reply_to_link_start() */

/*
 * start_a_link_end() - If all is well, initiate the ls_link_create()
 *	process; otherwise, reply immediately to this message and
 *	set the given message pointer to NULL.
 */
static Ui_status
start_a_link_end( Tt_message *msg, Ui_status suggested_result,
	        char *node_chosen )
{
#ifndef REPLY_AND_RETURN
#define REPLY_AND_RETURN( error_to_return ) 				\
		actual_result = (Ui_status)error_to_return; 		\
		reply_status = reply_and_destroy( *msg, LS_SUN_LINK_END,\
						  LINK_END_STATUS_ARG,	\
						  actual_result );	\
		*msg = NULL;						\
		my_tt_release( first_ttmalloc );				\
		return actual_result
#endif

	Ui_status 	actual_result;
	Ui_status 	reply_status;
	Ui_status	session_prop_get_status;
	Ui_status	link_type_get_status;
	int		first_ttmalloc;
	_Tt_string 	source_node;
	Ls_link		link_created;
	_Tt_string 	link_type;
	Tt_message	create_msg;

	first_ttmalloc = tt_mark();
	actual_result = suggested_result;

	if (suggested_result != UI_OK) {
		REPLY_AND_RETURN( suggested_result );
	}
	/*
	 * Retrieve the source node of the session link.
	 */
	source_node = session_link_src_node( &session_prop_get_status );
	if (    (IS_TT_ERR(session_prop_get_status))
	     || (NULL_OR_EMPTY(source_node)))
	{
		REPLY_AND_RETURN( LS_ERR_NO_SESSION_LINK );
	}
	/*
	 * Retrieve the type of link being made.
	 */
	link_type = msg_get_string_arg( *msg, LINK_END_LINK_TYPE_ARG,
					&link_type_get_status );
	if (    (IS_TT_ERR(link_type_get_status))
	     || (NULL_OR_EMPTY(link_type)))
	{
		REPLY_AND_RETURN( link_type_get_status );
	}
	/*
	 * Create the link-create message.
	 */
	link_created = ls_link_create();
	note_ls_err( ls_link_origin_add( link_created, (char *)source_node ));
	switch (ls_err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_NOMP:
	    case TT_ERR_DBAVAIL:
		REPLY_AND_RETURN( ls_err_noted );
	    case TT_ERR_DBEXIST:
	    default:
		if (IS_TT_ERR(ls_err_noted)) {
			DIE( (int)ls_err_noted );
			REPLY_AND_RETURN( ls_err_noted );
		}
	}
	/*
	 * Add the chosen node as a destination of the new link.
	 */
	note_ls_err( ls_link_dest_add( link_created, (char *)node_chosen ));
	switch (ls_err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_NOMP:
	    case TT_ERR_DBAVAIL:
		REPLY_AND_RETURN( ls_err_noted );
	    case TT_ERR_DBEXIST:
	    default:
		if (IS_TT_ERR(ls_err_noted)) {
			DIE( (int)ls_err_noted );
			REPLY_AND_RETURN( ls_err_noted );
		}
	}
	/*
	 * Set the link's type.
	 */
	note_ls_err( ls_link_type_set( link_created, (char *)link_type ));
	switch (ls_err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_DBAVAIL:
	    case TT_ERR_LTYPE:
		REPLY_AND_RETURN( ls_err_noted );
	    default:
		if ( IS_TT_ERR( err_noted )) {
			DIE( (int)err_noted );
			REPLY_AND_RETURN( ls_err_noted );
		}
	}
	/*
	 * Generate the link-create message, install a
	 * callback on it, and ship it.
	 */
	note_msg_err( ls_link_write( link_created ));
	actual_result = (Ui_status)err_noted;
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_DBAVAIL:
	    case TT_ERR_NOMP:
		REPLY_AND_RETURN( ls_err_noted );
	    default:
		if ( IS_TT_ERR( err_noted )) {
			DIE( (int)err_noted );
			REPLY_AND_RETURN( err_noted );
		}
	}
	create_msg = msg_returned;
	note_err( tt_message_callback_add( create_msg, reply_to_link_end ));
	actual_result = (Ui_status)err_noted;
	switch (err_noted) {
	    // TO_DO: tt_message_callback_add() errors?
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			REPLY_AND_RETURN( err_noted );
		}
	}
	/*
	 * Hang our pointer to the link-make request as user data on
	 * the ls_link_write() request, so that we can fetch the
	 * former during the callback for the latter.
	 */
	note_err( tt_message_user_set( create_msg, 0, (void *)msg ));
	switch (err_noted) {
	    case TT_ERR_POINTER:
		REPLY_AND_RETURN( err_noted );
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			REPLY_AND_RETURN( err_noted );
		}
	}
	note_err( ls_ui_message_send( create_msg ));
	actual_result = (Ui_status)err_noted;
	switch (err_noted) {
	    case TT_ERR_POINTER:
		REPLY_AND_RETURN( err_noted );
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	my_tt_release( first_ttmalloc );
	return actual_result;

#undef REPLY_AND_RETURN
} /* start_a_link_end() */

/*
 * reply_to_link_end() - Reply to the outstanding LS_SUN_LINK_END that
 *	caused us to send the ls_link_create() message that we are
 *	being called back about.  If we get here, then
 *	start_a_link_end() is guaranteed to have filled in all the
 *	TT_OUT fields for the LS_SUN_LINK_END request except for the
 *	linkid and the status.  We also assume that UI_OK is the
 *	status to return, unless the ls_link_create() message says
 *	there was a problem.
 */
static Tt_callback_action
reply_to_link_end( Tt_message msg, Tt_pattern /* pattern */ ) {
	Tt_message     *request;
	Tt_state	msg_state;
	int		status_arg;
	Ls_status	create_status;

#ifndef REPLY
#define REPLY( status_to_return )					\
	(void) reply_and_destroy( *request, LS_SUN_LINK_END,		\
				  LINK_END_STATUS_ARG,			\
				  (Ui_status)status_to_return ); 	\
	*request = NULL
#endif

	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Received message in callback...\n",
				our_process_name );
		print_message( msg );
		last_msg_was_processed_in_callback = TRUE;
	}
	note_int_err( tt_message_state( msg ));
	switch (err_noted) {
	    case TT_ERR_POINTER:
		return TT_CALLBACK_PROCESSED;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			return TT_CALLBACK_PROCESSED;
		}
	}
	msg_state = (Tt_state)int_returned;
	/*
	 * Retrieve the LS_SUN_LINK_END request that caused us to
	 * issue this ls_link_end() request.
	 */
	note_voidptr_err( tt_message_user( msg, 0 ));
	switch (err_noted) {
	    case TT_ERR_POINTER:
		return TT_CALLBACK_PROCESSED;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			return TT_CALLBACK_PROCESSED;
		}
	}
	request = (Tt_message *)voidptr_returned;
	if (request == NULL) {
		(void) fprintf( stderr, "%s: %s:%d: reply_to_link_end(): "
			        "I can't find the application's request "
			        "that I stored on my <create> message.\n",
			        our_process_name, __FILE__, __LINE__ );
		return TT_CALLBACK_PROCESSED;
	}
	if (*request == NULL) {
		/*
		 * If the request pointer (i.e., the last_msg field of
		 * the chooser in charge of this transaction) is null,
		 * we assume that means that the user initiated another
		 * LS_SUN_LINK_END request before we got an answer
		 * to the ls_link_create() request that we only just
		 * fired off.  So now the linkmaker has replied to our
		 * request, but it's too late, and we've already told
		 * _our_ requestor that the create has been canceled.
		 * The ideal way to handle this is to have the chooser
		 * in charge maintain a linked list of LS_SUN_LINK_END
		 * requests that have a ls_link_create() request under
		 * way.  In that case, this is the point at which you
		 * would search the linked list for the request that
		 * this create was initiated for.
		 */
		return TT_CALLBACK_PROCESSED;
	}
	switch (msg_state) {
	    case TT_HANDLED:
		/*
		 * Get the linkmaker's opinion of how the create went.
		 */
		note_int_err( tt_message_args_count( msg ));
		switch (err_noted) {
		    case TT_ERR_POINTER:
			REPLY( err_noted );
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				REPLY( err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		status_arg = int_returned - 1;
		note_voidptr_err( tt_message_arg_val( msg, status_arg ));
		switch (err_noted) {
		    case TT_ERR_NUM:
		    case TT_ERR_POINTER:
			REPLY( err_noted );
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				REPLY( err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		create_status = (Ls_status)voidptr_returned;
		if (! IS_TT_ERR(create_status)) {
			/*
			 * Get the id of the link created.
			 */
			note_ptr_err( tt_message_object( msg ));
			switch (err_noted) {
			    case TT_OK:
			    case TT_ERR_POINTER:
				break;
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
			}
			char *link_created = ptr_returned;
			/*
			 * Put the id of the created link into our reply.
			 */
			if (! IS_TT_ERR(err_noted)) {
				note_err( tt_message_arg_val_set( *request, LINK_END_LINK_CREATED_ARG, link_created ));
				switch (err_noted) {
				    case TT_OK:
				    case TT_ERR_POINTER:
					break;
				    case TT_ERR_NUM:
					(void) fprintf( stderr,"%s: reply_to_"
						        "link_end(): I expect "
						        "at least %d arguments"
						        " in a %s message:\n",
						        our_process_name,
							LINK_END_LINK_CREATED_ARG,
						        LS_SUN_LINK_END );
					(void) fail_and_destroy( *request );
					*request = NULL;
					return TT_CALLBACK_PROCESSED;
				    default:
					if (IS_TT_ERR(err_noted)) {
						(void) fail_and_destroy( msg );
						DIE( (int)err_noted );
						*request = NULL;
						return TT_CALLBACK_PROCESSED;
					}
				}
			}
		}
		/*
		 * Send that opinion in the reply to our requestor.
		 */
		REPLY( create_status );

		/*
		 * Erase the SESSION_LINK.  Does not affect the success
		 * code we give back to the entity requesting that
		 * a link be ended.
		 */
		note_err( tt_session_bprop_set( (char *)session_id, SESSION_LINK, (unsigned char *)NULL, 0 ));
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_PROPNAME:
		    case TT_ERR_PROPLEN:
		    case TT_ERR_DBAVAIL:
			break;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
		/*
		 * Send the LS_SUN_LINK_CANNOT_END notice.  I wonder if we
		 * shouldn't just let the link remain started for when
		 * people want to make a bunch of links from one node.
		 */
		if (! IS_TT_ERR(err_noted)) {
			Tt_message	msg;
			Tt_status	create_status;

			msg = procedure_msg_create( TT_NOTICE,
						    LS_SUN_LINK_CANNOT_END,
						    &create_status );
			if (! IS_TT_ERR(create_status)) {
				note_err( ls_ui_message_send( msg ));
				switch (err_noted) {
				    case TT_ERR_POINTER:
					break;
				    default:
					if (IS_TT_ERR(err_noted)) {
						DIE( (int)err_noted );
					}
				}
				note_err( tt_message_destroy( msg ));
			}
		}
		return TT_CALLBACK_PROCESSED;
	    case TT_FAILED:
		(void) fail_and_destroy( *request );
		*request = NULL;
		return TT_CALLBACK_PROCESSED;
	    case TT_CREATED:
	    case TT_SENT:
	    case TT_QUEUED:
	    case TT_STARTED:
		/*
		 * Don't NULL out our pointer to the request we're waiting
		 * to reply to; we still haven't replied to it.
		 */
		return TT_CALLBACK_PROCESSED;
	    case TT_REJECTED:
	    case TT_STATE_LAST:
	    default:
		(void) fprintf( stderr,
			        "%s: %s:%d: reply_to_links_follow(): Got "
			        "message with state <%s>!  Passing it on...\n",
			        our_process_name, __FILE__, __LINE__,
			        _tt_enumname( msg_state ) );
		return TT_CALLBACK_CONTINUE;
	}

#undef REPLY
} /* reply_to_link_end() */


/*
 * send_show_extent() - Tell an object to show its extent.
 */
Ui_status
send_show_extent(_Tt_string oid) {
	Tt_message	msg;
	Tt_status	status;
	
	if (NULL_OR_EMPTY(oid)) {
		return UI_OK;
	}
	msg = object_msg_create( TT_NOTICE, (char *)oid,
				 NODE_EXTENT_SHOW, &status );
	if (IS_TT_ERR(status)) {
		return (Ui_status)status;
	}
	note_err( ls_ui_message_send(msg));
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_POINTER:
	    case TT_ERR_OBJID:
		return (Ui_status)err_noted;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return UI_OK;

} /* send_show_extent() */

/*
 * session_link_src_node() - Return the id of the session link's source node,
 *	or a length-zero string if there is none.
 */
static _Tt_string
session_link_src_node( Ui_status *session_prop_get_status ) {
	char   	       *source_node;
	int		node_id_len;
	_Tt_string	source_node_to_return((int)0);

	err_noted = tt_session_bprop( (char *)session_id, SESSION_LINK, 0, (unsigned char **)&source_node, &node_id_len );
	*session_prop_get_status = (Ui_status)err_noted;
	switch (err_noted) {
	    case TT_OK:
		source_node_to_return = source_node;
		break;
	    case TT_ERR_NUM:
	    case TT_ERR_PROPNAME:
		break;
	    default:
		if (err_noted != TT_OK) {
			note_error( err_noted, "tt_session_bprop( session_id, "
				    "SESSION_LINK, 0, &src_node, &id_len )",
				    __FILE__, __LINE__ );
		}
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return source_node_to_return;

} /* session_link_src_node() */

/*
 * load_nodes_of_msg() - Put the msg's nodes and links in the previewer
 *	and property sheet.  Returns number of nodes loaded.
 */
static int
load_nodes_of_msg( Tt_message msg ) {
	int		num_args;
	_Tt_string	node_id;
	char	      **node_ids	= NULL;
	int		first_ttmalloc;

	first_ttmalloc = tt_mark();
	/*
	 * Flush each scrolling list of the selected nodes.
	 */
	the_previewer->nodes->flush();
	the_props->link_selected_nodes->flush();

	num_args = tt_message_args_count( msg );
	if (num_args > 0) {
		msg_get_nodelist_arg( msg, 0, &node_ids );
		if (node_ids != NULL) {
			int i = 0;
			while (node_ids[i] != NULL) {
				node_id = node_ids[i];
				the_previewer->nodes->add_node( node_id );
				i++;
			}
		}
	}
	/*
	 * Have each scrolling list of selected nodes refill itself.
	 */
        the_previewer->nodes->enlist_nodes();
        the_props->link_selected_nodes->enlist_nodes();
     //   the_props->node_selected_nodes->enlist_nodes();
	the_props->update_node_props_displayed();

	/*
	 * Have any one of the modules that share the_ctrl_panel's
	 * 2 link_list_info's flush them.
	 */
	the_previewer->links->flush_internal_lists();

        if (the_selected_nodes->ids->count() > 0) {
#ifdef LIST_KNOWS_LISTERS
                the_selected_links->get_links_of_node(
#else
		/*
		 * Have any one of the modules that share the_ctrl_panel's
		 * 2 link_list_info's reload them.
		 */
                the_previewer->links->get_links_of_node(

#endif
			 (_Tt_string)(*the_selected_nodes->ids)[0] );
        }
	the_previewer->links->enlist_links();
	the_props->update_links();
	my_tt_release( first_ttmalloc );
	return the_selected_nodes->ids->count();
} /* load_nodes_of_msg() */

/*
 * msg_get_string_arg() - Get a string argument from a ToolTalk message.
 */
static _Tt_string
msg_get_string_arg( Tt_message msg, int nth_arg, Ui_status *how_it_went ) {
	_Tt_string	arg_type;
	_Tt_string	string_got( int(0) );

	note_ptr_err( tt_message_arg_type( msg, nth_arg ));
	*how_it_went = (Ui_status)err_noted;
	switch (err_noted) {
	    case TT_OK:
		arg_type = ptr_returned;
		break;
	    case TT_ERR_NUM:
		return string_got;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	if ( arg_type != TT_STRING_MSG_ARG_TYPE ) {
		(void) fprintf( stderr,
				"%s: msg_get_string_arg(): arg %d not"
				" of type %s; see for yourself:\n",
				our_process_name, nth_arg,
			        TT_STRING_MSG_ARG_TYPE );
		print_message( msg );
		*how_it_went = (Ui_status)LS_ERR_STRING_ARG_TYPE;
		return string_got;
	}
	note_ptr_err( (char *)tt_message_arg_val( msg, nth_arg ));
	*how_it_went = (Ui_status)err_noted;
	switch (err_noted) {
	    case TT_OK:
		string_got = ptr_returned;
		break;
	    case TT_ERR_NUM:
		break;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return string_got;

} /* msg_get_string_arg() */

/*
 * msg_get_nodelist_arg() - Get a NODELIST_ARG_TYPE from a ToolTalk message.
 *	Caller is responsible for tt_free()ing *strings_ptr and each string
 *	in it.
 */
static Ui_status
msg_get_nodelist_arg( Tt_message msg, int nth_arg, char ***strings_ptr ) {
	_Tt_string	arg_type;	// = "string";
	_Tt_string	node_id( int(0) );
	int		bytes_len;
	unsigned char  *bytes;

	*strings_ptr = NULL;	// In case we return early.
	note_ptr_err( tt_message_arg_type( msg, nth_arg ));
	switch (err_noted) {
	    case TT_OK:
		arg_type = ptr_returned;
		my_tt_free( ptr_returned );
		break;
	    case TT_ERR_NUM:
		my_tt_free( ptr_returned );
		return (Ui_status)err_noted;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	if ( arg_type != LS_STRING_LIST_MSG_ARG_TYPE ) {
		(void) fprintf( stderr,
				"%s: msg_get_nodelist_arg(): arg %d not"
				" of type %s; see for yourself:\n",
				our_process_name, nth_arg,
			        LS_STRING_LIST_MSG_ARG_TYPE );
		print_message( msg );
		return (Ui_status)LS_ERR_STRING_ARG_TYPE;
	}
	note_err(tt_message_arg_bval(msg,nth_arg,&bytes,&bytes_len));
	switch (err_noted) {
	    case TT_OK:
		ls_string_list_decode( bytes, bytes_len, strings_ptr );
		break;
	    case TT_ERR_NUM:
		return (Ui_status)err_noted;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return (Ui_status)err_noted;

} /* msg_get_nodelist_arg() */

/*
 * reply_and_destroy() - Fill in the msg's status field, reply, destroy.
 */
Ui_status
reply_and_destroy( Tt_message msg, const char *msg_op, int status_arg,
		   Ui_status status_out )
{
	Ui_status	status;

	if (msg == NULL) {
		return UI_OK;
	} else {
		note_err( tt_message_arg_ival_set( msg, status_arg, (int)status_out ));
		switch (err_noted) {
		    case TT_OK:
		    case TT_ERR_POINTER:
			break;
		    case TT_ERR_NUM:
			(void) fprintf( stderr, "%s: reply_and_destroy(): "
				        "I expect at least %d arguments in "
				        "a %s message:\n", our_process_name,
				        status_arg + 1, msg_op );
			status = fail_and_destroy( msg );
			if (IS_TT_ERR(status)) {
				return status;
			} else {
				return (Ui_status)err_noted;
			}
		    default:
			if (IS_TT_ERR(err_noted)) {
			        (void) fail_and_destroy( msg );
				DIE( (int)err_noted );
			}
		}
		note_err( ls_ui_message_reply( msg ));
		switch (err_noted) {
		    case TT_OK:
		    case TT_ERR_POINTER:
		    case TT_ERR_NOTHANDLER:
			break;
		    case TT_ERR_NOMP:
		    default:
			if (IS_TT_ERR(err_noted)) {
				// Try to fail the message anyway.
			        (void) fail_and_destroy( msg );
				DIE( (int)err_noted );
			}
		}
		note_err( tt_message_destroy( msg ));
		switch (err_noted) {
		    case TT_OK:
		    case TT_ERR_POINTER:
		    case TT_ERR_NOTHANDLER:
			break;
		    case TT_ERR_NOMP:
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
		return (Ui_status)err_noted;
	}
} /* reply_and_destroy() */

/*
 * fail_and_destroy() - Fail the message and destroy it.
 */
static Ui_status
fail_and_destroy( Tt_message msg ) {
	Ui_status status;

	note_err( ls_ui_message_fail( msg ));
	switch (err_noted) {
	    case TT_OK:
	    case TT_ERR_POINTER:
		status = (Ui_status)err_noted;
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
		return (Ui_status)err_noted;
	    case TT_ERR_NOMP:
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	return (Ui_status)err_noted;

} /* fail_and_destroy() */

/*
 * reject_and_destroy() - Reject the message and destroy it.
 */
static Ui_status
reject_and_destroy( Tt_message msg ) {
	Ui_status status;

	if (exercise_reject_bug) {
		note_err( ls_ui_message_reject( msg ));
		switch (err_noted) {
		    case TT_OK:
		    case TT_ERR_POINTER:
			status = (Ui_status)err_noted;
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
			return (Ui_status)err_noted;
		    case TT_ERR_NOMP:
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
		return (Ui_status)err_noted;
	} else {
		return UI_OK;
	}
} /* reject_and_destroy() */

/*
 * handle_link_reply() - Tell the user if things didn't go ok.
 */
Tt_callback_action
handle_link_reply( Tt_message msg, Tt_pattern /* pattern */ ) {
	Tt_state	msg_state;
	_Tt_string	op;

	if (trace_msgs) {
		(void) fprintf(stderr, "%s: Received message in callback...\n",
				our_process_name );
		print_message( msg );
		last_msg_was_processed_in_callback = TRUE;
	}
	note_int_err( tt_message_state( msg ));
	switch (err_noted) {
	    case TT_ERR_POINTER:
		return TT_CALLBACK_PROCESSED;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			return TT_CALLBACK_PROCESSED;
		}
	}
	msg_state = (Tt_state)int_returned;
	note_ptr_err( tt_message_op(msg) );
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
	op = ptr_returned;
	my_tt_free( ptr_returned );
	switch (msg_state) {
	    case TT_HANDLED:
#ifdef LINKMAKER_REQUESTS_HAVE_STATUS_ARG
		/*
		 * The linkmaker used to put a status code as the last
		 * arg of each request it handles.  It doesn't anymore.
		 *
		 * Get the linkmaker's opinion of how the operation went.
		 * We assume here that the last arg in the reply is
		 * the status.
		 */
		note_int_err( tt_message_args_count( msg ));
		switch (err_noted) {
		    case TT_ERR_POINTER:
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		int status_arg = int_returned - 1;
		note_voidptr_err( tt_message_arg_val( msg, status_arg ));
		switch (err_noted) {
		    case TT_ERR_NUM:
		    case TT_ERR_POINTER:
			return TT_CALLBACK_PROCESSED;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				return TT_CALLBACK_PROCESSED;
			}
		}
		Lstatus write_status = (Ls_status)voidptr_returned;
		if (write_status != LS_OK) {
			/*
			 * TO_DO: Make this a notice.
			 */
			(void) fprintf( stderr, "%s: %s:%d: handle_link_reply"
				        "(): Link operation <%s> has "
				        "resulted in %s\n", our_process_name,
				        __FILE__, __LINE__, (char *)op,
					_ls_enumname( write_status ));
		}
#endif /* LINKMAKER_REQUESTS_HAVE_STATUS_ARG */
		return TT_CALLBACK_PROCESSED;
	    case TT_FAILED:
		/*
		 * TO_DO: Make this a notice.
		 */
		Ls_status status = (Ls_status)tt_message_status( msg );
		(void) fprintf( stderr,
				"%s: %s:%d: handle_link_reply(): "
				"Link operation <%s> has failed "
				"with status %s\n",
				our_process_name, __FILE__, __LINE__,
				(char *)op, _ls_enumname(status) );
		print_message( msg );
		return TT_CALLBACK_PROCESSED;
	    case TT_CREATED:
	    case TT_SENT:
	    case TT_QUEUED:
	    case TT_STARTED:
		return TT_CALLBACK_PROCESSED;
	    case TT_REJECTED:
	    case TT_STATE_LAST:
	    default:
		(void) fprintf( stderr,
			        "%s: %s:%d: handle_link_reply(): Got "
			        "message with state <%s>!  Passing it on...\n",
			        our_process_name, __FILE__, __LINE__,
			        _tt_enumname( msg_state ) );
		return TT_CALLBACK_CONTINUE;
	}

} /* handle_link_reply() */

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
		*how_it_went = (Tt_status)UI_ERR_INTERNAL;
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
		*how_it_went = (Tt_status)UI_ERR_INTERNAL;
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
	note_err( tt_message_session_set(msg, (char *)session_id));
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
 * ls_ui_message_send() - Call tt_message_send().
 */
Tt_status
ls_ui_message_send( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Sending message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_send( msg );
}

/*
 * ls_ui_message_reply() - Call tt_message_reply().
 */
static Tt_status
ls_ui_message_reply( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Replying to message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_reply( msg );
}

/*
 * ls_ui_message_fail() - Call tt_message_fail().
 */
static Tt_status
ls_ui_message_fail( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Failing message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_fail( msg );
}

/*
 * ls_ui_message_reject() - Call tt_message_reject().
 */
static Tt_status
ls_ui_message_reject( Tt_message msg ) {
	if (trace_msgs) {
		(void) fprintf( stderr, "%s: Rejecting message...\n",
			        our_process_name );
		print_message( msg );
	}
	return tt_message_reject( msg );
}
