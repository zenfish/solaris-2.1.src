/*
 * notemgr_msg.h - Interface to ToolTalk message handling for Note Manager.
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	_NOTEMGR_MSG_H
#define	_NOTEMGR_MSG_H

#include <xview/notify.h>
#include <tt_c.h>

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
Tt_callback_action handle_links_delete_reply( Tt_message msg,
					      Tt_pattern pattern );
Tt_status	my_tt_message_send( Tt_message msg );
Tt_message	object_msg_create( Tt_class the_class, const char *oid,
			       const char *op, Tt_status *how_it_went );
Tt_message	procedure_msg_create( Tt_class the_class, const char *op,
				      Tt_status *how_it_went );
#endif _NOTEMGR_MSG_H
