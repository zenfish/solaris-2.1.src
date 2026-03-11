/*
 * notemgr_api.h - Message interface for the Link Service UI server.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_NOTEMGR_API_H
#define	_NOTEMGR_API_H

#define NOTEMGR_PTYPE		"Sun_Note_Manager"

#define NOTEMGR_OTYPE		"Sun_Note"

#define NOTES_SUBDIR		".Sun_Notes"

/*
 * The rest of this needs to be in ls_c.h
 */

#define LS_SESSION_LINK		"Sun_Link_Session_Link"

#define LS_SUN_LINK		"Sun_Link"

/*
 * Names of requests made by the Link Manager.
 */
#define NODE_EXTENT_SHOW	"Extent_Show"

/*
 * Message interface expected of linkmaker.
 */
#define LS_ANCHOR_DISPLAY_OP	"display"
#define LS_LINK_FOLLOW_OP	"follow"
#define LS_NODE_ADDED_OP	"node_added"
#define LS_NODE_DELETED_OP	"node_deleted"
#define LS_LINK_ADDED_OP	"link_added"
#define LS_LINK_CHANGED_OP	"link_changed"
#define LS_LINK_REMOVED_OP	"link_removed"
#define LS_ANCHOR_CHECK_OP	"check"
#define LS_ANCHOR_GET_CONTENTS_OP	"get_contents"
#define LS_ANCHOR_PUT_CONTENTS_OP	"put_contents"

#endif /* _NOTEMGR_API_H */
