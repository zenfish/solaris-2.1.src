/*
 * ls_c.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Link Service 2.0 API C language headers. Works for Sun C, ANSI C, and C++.
 */
#ifndef _ls_c_h
#define _ls_c_h

#if defined(LINK_MANAGER)

#if defined(_EXTERN_) && defined(__STDC__)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list) extern XS_LVAL x##name ()
#elif defined(_EXTERN_)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list) extern XS_LVAL x/**/name ()
#elif defined(_NAMES_)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list)name
#elif defined(_XSCHEME_)
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list)type; name; list
#elif defined(__cplusplus)
/* C++ 2.0 or later*/
#	define _LS_CONST const
#	define _LS_EXTERN_FUNC(type,name,list) extern "C" { type name list; }
#elif defined(__STDC__) 
/* ANSI C */
#	define _LS_CONST const
#	define _LS_EXTERN_FUNC(type,name,list) type name list
#else
/* Sun C (K&R C, almost) */
#	define _LS_CONST
#	define _LS_EXTERN_FUNC(type,name,list) type name()
#endif

#if !defined(_EXTERN_) && !defined(_NAMES_) && !defined(_XSCHEME_)

typedef enum ls_status {
	LS_OK,
	LS_WRN_STOPPED		= 512,	/* TT_WRN_APPFIRST */
	LS_WRN_APPFIRST		= 768,	/* TT_WRN_APPFIRST + 256 */
	LS_ERR			= 1536,	/* TT_ERR_APPFIRST */
	LS_ERR_INVALID,
	LS_ERR_DB,
	LS_ERR_MSG,
	LS_ERR_HANDLE,
	LS_ERR_INIT,
	LS_ERR_UNIMP,
	LS_ERR_INTERNAL,
	LS_ERR_APPFIRST		= 1792,	/* TT_ERR_APPFIRST + 256 */
	LS_ERR_LAST		= 2047,	/* TT_ERR_LAST */
        LS_STATUS_LAST} Ls_status;
        
typedef enum ls_ui_status {
	LS_ERR_NO_NODES_IN_MSG = LS_ERR_APPFIRST,
	LS_ERR_STRING_ARG_TYPE,
	LS_ERR_BAD_NOTIFICATION_OP,
	LS_ERR_CANCEL,
	LS_ERR_NO_SESSION_LINK} Ls_ui_status;
        
/*********** Additional Error Codes **************/
/* For user-visible errors and warnings.  
 * Applications should display a notice or a
 * footer msg when these errors occur.
 * Associated msg strings will eventually be available 
 * somewhere in /tt/locale/LC_MESSAGES
 * 	
 *	** Following Links **
 *	LS_ERR_NO_READ_PERMISSION_FOR_DOC
 *	LS_ERR_CANT_FIND_FILE_AT_OTHER_END
 *	LS_ERR_CANT_FIND_NODE_AT_OTHER_END
 *	
 *	** Deleting Links, Anchors / Setting Props **
 *	LS_ERR_NO_WRITE_PERMISSION
 *
 *	** Ending Links **
 *	LS_ERR_SOURCE_APP_CANT_SUPPORT_DEST_LINK_TYPE
 *	LS_ERR_SOURCE_APP_CANT_SUPPORT_NAV_LINKS
 *	LS_ERR_SOURCE_APP_CANT_SUPPORT_INCLUDE_LINKS
 * 	LS_ERR_DEST_APP_CANT_DISPLAY_SOURCE_APP_DATA
 *
 *	** Starting or Ending Links **
 *	LS_ERR_NO_LS
 *
 *	** Database errors **
 *	LS_ERR_DISK_FULL (is this user visible?)
 *
 * 
 */   

typedef enum ls_filter_action {
	LS_FILTER_CONTINUE, 
	LS_FILTER_STOP, 
	LS_FILTER_LAST} Ls_filter_action;

#ifndef _XENUMS_

#include "tt_c.h"

/* 
 * The following define opaque handles which can be type checked (as compared
 * to void *).  Don't bother looking for the definitions of the structs, there
 * aren't any.
 */
typedef struct _Ls_link_handle *Ls_link;
typedef struct _Ls_filter_handle *Ls_filter;

/* Default link access permission is read/write for user, group, and other */
#include <sys/stat.h>
#define LS_DEFAULT_ACCESS (S_IRUSR+S_IWUSR+S_IRGRP+S_IWGRP+S_IROTH+S_IWOTH)

/*
 * Official properties of Sun Link Service links.
 */
#define LS_LINK_RELATIONSHIP_PROPERTY		".Relationship"
#define LS_LINK_CUSTOM_PROPERTIES		"Custom_Properties"
#define LS_LINK_TYPE_PROPERTY			"_Link_Type"

/*
 * Message argument types understood by Link Service.
 */
#define LS_STRING_LIST_MSG_ARG_TYPE		"string_list"

/*
 * Names of notices observed by linkmgr.
 */
#define LS_NODES_SELECTED			"Nodes_Selected"

/*
 * Names of requests handled by linkmgr.
 */
#define LS_NODES_PROPS			"Nodes_Props"
#define LS_SUN_LINKS_PROPS		"Sun_Links_Props"
#define LS_SUN_LINKS_FOLLOW		"Sun_Links_Follow"
#define LS_NODES_DELETION_DISAMBIGUATE	"Nodes_Deletion_Disambiguate"
#define LS_SUN_LINK_START		"Sun_Link_Start"
#define LS_SUN_LINK_END			"Sun_Link_End"

/*
 * Names of notices sent by linkmgr.
 */
#define LS_SUN_LINK_CAN_END		"Sun_Link_Can_End"
#define LS_SUN_LINK_CANNOT_END		"Sun_Link_Cannot_End"
#define LS_SUN_LINK_FILTER_NEW		"Sun_Link_Filter_New"

/* 
 * Link filter definitions and bundled Link Filters
 */ 
#define LS_FILTER_PROPNAME		".Sun_Link_Filter"
#define SHOW_ALL_LINKS			"Show Symbols"
#define HIDE_ALL_LINKS			"Hide Symbols"
#define HIDE_THIRD_PARTY_LINKS		"Hide Third-Party Symbols"


#if defined(__cplusplus) || defined(__STDC__)
typedef Ls_filter_action (*Ls_filter_function)(_LS_CONST char *nodeid,
					       void *context,
					       void *accumulator);
typedef Ls_filter_action (*Ls_linkfilter_function)(_LS_CONST char *nodeid,
						   int is_visible,
						   int links,
						   int visible_links,
						   void *context,
						   void *accumulator);
#else
typedef Ls_filter_action (*Ls_filter_function)();
typedef Ls_filter_action (*Ls_linkfilter_function)();
#endif

#endif /* _XENUMS_ */
#endif /* !defined(_EXTERN_) && !defined(_NAMES_) && !defined(_XSCHEME_) */

#ifndef _XENUMS_

_LS_EXTERN_FUNC(Ls_status,ls_open,(void));
_LS_EXTERN_FUNC(Ls_status,ls_close,(void));
_LS_EXTERN_FUNC(Ls_status,ls_file_links_query,
                (_LS_CONST char * filepath,
                 Ls_filter_function filter,
                 void *context,void *accumulator));
_LS_EXTERN_FUNC(Ls_status,ls_filelist_links_query,
                (_LS_CONST char ** filepathlist,
                 Ls_filter_function filter,
                 void *context,void *accumulator));

_LS_EXTERN_FUNC(Ls_link,ls_link_create,(void));
_LS_EXTERN_FUNC(Tt_message,ls_link_write,(Ls_link lhandle));
_LS_EXTERN_FUNC(Tt_message,ls_link_destroy,(_LS_CONST char *linkid));
_LS_EXTERN_FUNC(Ls_link,ls_link_open,(_LS_CONST char *linkid));
_LS_EXTERN_FUNC(Ls_status,ls_link_close,(Ls_link lhandle));

_LS_EXTERN_FUNC(char *,ls_link_propname,(Ls_link lhandle,int n));
_LS_EXTERN_FUNC(int,ls_link_propnames_count,(Ls_link lhandle));
_LS_EXTERN_FUNC(char *,ls_link_prop,
		(Ls_link lhandle,_LS_CONST char *propname,int i));
_LS_EXTERN_FUNC(Ls_status,ls_link_prop_add,
                (Ls_link lhandle,_LS_CONST char *propname,
		 _LS_CONST char *value));
_LS_EXTERN_FUNC(int,ls_link_prop_count,
		(Ls_link lhandle,_LS_CONST char *propname));
_LS_EXTERN_FUNC(Ls_status,ls_link_prop_set,
                (Ls_link lhandle,_LS_CONST char *propname,
		 _LS_CONST char *value));
_LS_EXTERN_FUNC(Ls_status,ls_link_bprop,
                (Ls_link lhandle,_LS_CONST char *propname,int i,
                 unsigned char **value,int *length));
_LS_EXTERN_FUNC(Ls_status,ls_link_bprop_add,
                (Ls_link lhandle, _LS_CONST char *propname,
                 _LS_CONST unsigned char *value,int length));
_LS_EXTERN_FUNC(Ls_status,ls_link_bprop_set,
                (Ls_link lhandle,_LS_CONST char *propname,
                 _LS_CONST unsigned char *value,int length));
_LS_EXTERN_FUNC(char *,ls_link_dest,(Ls_link lhandle,int n));
_LS_EXTERN_FUNC(Ls_status,ls_link_dest_add,
		(Ls_link lhandle,_LS_CONST char *nodeid));
_LS_EXTERN_FUNC(Ls_status,ls_link_dest_remove,
		(Ls_link lhandle,_LS_CONST char *nodeid));
_LS_EXTERN_FUNC(int,ls_link_dests_count,(Ls_link lhandle));
_LS_EXTERN_FUNC(char *,ls_link_origin,(Ls_link lhandle,int n));
_LS_EXTERN_FUNC(Ls_status,ls_link_origin_add,
		(Ls_link lhandle,_LS_CONST char *nodeid));
_LS_EXTERN_FUNC(Ls_status,ls_link_origin_remove,
		(Ls_link lhandle,_LS_CONST char *nodeid));
_LS_EXTERN_FUNC(int,ls_link_origins_count,(Ls_link lhandle));

_LS_EXTERN_FUNC(char *,ls_link_type,(Ls_link lhandle));
_LS_EXTERN_FUNC(Ls_status,ls_link_type_set,
		(Ls_link lhandle,_LS_CONST char *ltype));

_LS_EXTERN_FUNC(Tt_message,ls_link_check,(_LS_CONST char *linkid));
_LS_EXTERN_FUNC(Tt_message,ls_link_follow,
		(_LS_CONST char *linkid,_LS_CONST char *from_nodeid));

_LS_EXTERN_FUNC(char *,ls_node_link, (_LS_CONST char * nodeid,int n));
_LS_EXTERN_FUNC(char *,ls_node_link_in,(_LS_CONST char * nodeid,int n));
_LS_EXTERN_FUNC(char *,ls_node_link_out,(_LS_CONST char * nodeid,int n));
_LS_EXTERN_FUNC(int,ls_node_links_count,(_LS_CONST char * nodeid));
_LS_EXTERN_FUNC(int,ls_node_links_in_count,(_LS_CONST char * nodeid));
_LS_EXTERN_FUNC(int,ls_node_links_out_count,(_LS_CONST char * nodeid));

_LS_EXTERN_FUNC(int,ls_filter_shows_node,
		(Ls_filter f, _LS_CONST char *objid));
_LS_EXTERN_FUNC(int,ls_filter_shows_link,
		(Ls_filter f, _LS_CONST char *linkid));
_LS_EXTERN_FUNC(Ls_filter,ls_session_filter,(_LS_CONST char *sessid));
_LS_EXTERN_FUNC(Ls_status,ls_filter_destroy,(Ls_filter f));
_LS_EXTERN_FUNC(Ls_status,ls_file_nodes_filter,
		(_LS_CONST char *filepath,
		 Ls_linkfilter_function filter,
		 void *context, void *accumulator));

_LS_EXTERN_FUNC(int,ls_string_list_encode,
		(_LS_CONST char **list,unsigned char **opaque_data_ptr));
_LS_EXTERN_FUNC(int,ls_string_list_decode,
		(_LS_CONST unsigned char *opaque_data,int opaque_data_len,
		 char ***list_ptr));

_LS_EXTERN_FUNC(Ls_status,ls_node_glyph,
		(_LS_CONST char *nodeid, Ls_filter filter,
		 int maxpixelsize,
		 unsigned int *width, unsigned int *height,
		 char **data));
_LS_EXTERN_FUNC(Ls_status,ls_nodes_glyph,
		(int maxpixelsize,
		 unsigned int *width, unsigned int *height,
		 char **data));
#endif /* _XENUMS_ */

#undef _LS_EXTERN_FUNC

#endif /* LINK_MANAGER */

#endif
