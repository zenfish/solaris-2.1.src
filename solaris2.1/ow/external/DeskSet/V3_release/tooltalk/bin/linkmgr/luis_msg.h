/*
 * luis_msg.h - Interface to ToolTalk message handling for the LS UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LUIS_MSG_H
#define	_LUIS_MSG_H

#include <api/c/tt_c.h>
#include <xview/notify.h>
#include "node_chooser.h"

/*
 * Constants
 */
#define NODES_DELETE_ARE_NODES_ARG	1
#define NODES_DELETE_OIDS_TO_DELETE_ARG	2
#define NODES_DELETE_STATUS_ARG		3
#define NODES_PROPS_STATUS_ARG		1
#define LINKS_PROPS_STATUS_ARG		1
#define LINKS_FOLLOW_NODE_CHOSEN_ARG	1
#define LINKS_FOLLOW_LINK_CHOSEN_ARG	2
#define LINKS_FOLLOW_STATUS_ARG		3
#define LINK_START_NODE_CHOSEN_ARG	1
#define LINK_START_STATUS_ARG		2
#define LINK_END_LINK_TYPE_ARG		1
#define LINK_END_NODE_CHOSEN_ARG	2
#define LINK_END_LINK_CREATED_ARG	3
#define LINK_END_STATUS_ARG		4

/*
 * Function declarations
 */

Notify_value	tooltalk_msg_retriever( Notify_client client, int filedesc );
int		tooltalk_msg_handler( Tt_message incoming_msg );
Ui_status	reply_to_nodes_delete( Tt_message *msg, Ui_status result,
				       bool_t are_nodes,
				       _Tt_string_list_ptr oids );
Ui_status	start_a_link_follow( Tt_message *msg, char *node_chosen,
				     char *link_chosen,
				     Ui_status result );
Ui_status	reply_to_link_make( Link_maker_state linker_state,
				    Tt_message *msg, char *node_chosen,
				    Ui_status result );
Ui_status	send_show_extent( _Tt_string oid );
Ui_status	reply_and_destroy( Tt_message msg, const char *msg_op,
				   int status_arg, Ui_status status_out );
Tt_callback_action handle_link_reply( Tt_message msg, Tt_pattern pattern );
Tt_status	ls_ui_message_send( Tt_message msg );
Tt_message	object_msg_create( Tt_class the_class, const char *oid,
			       const char *op, Tt_status *how_it_went );
Tt_message	procedure_msg_create( Tt_class the_class, const char *op,
				      Tt_status *how_it_went );
#endif _LUIS_MSG_H
