/*
 * luis_api.h - Message interface for the Link Service UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LUIS_API_H
#define	_LUIS_API_H

#define LUIS_PTYPE		"Sun_Link_Manager"

#define SESSION_LINK		"Sun_Link_Session_Link"

/*
 * Names of requests made by the ui server.
 */
#define NODE_EXTENT_SHOW	"Extent_Show"

/*
 * Message interface expected of linkmaker.  This should be in ls_c.h.
 */
#define FOLLOW_OP		"follow"
#define FOLLOW_BAD_NODE_ARG	1

/*
 * Names of User Preferences (stored in "User Data" node in user's home dir).
 * No <company>_<product> prefix in NODE_CUSTOM_PROPS, since its generic
 * to any ToolTalk spec.
 */
#define RNAME_LABELS		".Sun_Link_Relationship_Labels"
#define DEFAULT_RNAME		".Sun_Link_Default_Relationship_Name"
#define DEFAULT_FILTER		".Sun_Link_Default_Filter"
#define LINK_CUSTOM_PROPS	".Sun_Link_Custom_Prop_"
#define NODE_CUSTOM_PROPS	".Spec_Custom_Prop_"


/*
 * Property to distinguish user-data node in user's home directory.
 * The user-data node is where user-specific data are stored, such as
 * User Preferences.  No <company>_<product> prefix is needed in its
 * name, since ToolTalk user data is stored here, and ToolTalk is
 * running this show.
 */
#define USER_DATA_PROP		".User_Data_Spec"


#endif /* _LUIS_API_H */
