/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _CL_USER_PARMS_H
#define _CL_USER_PARMS_H

#pragma	ident	"@(#)cl_user_parms.h	1.2	92/08/20 SMI"

#include <libintl.h>

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * The name of this class is:
 */
#define USR_CLASS	"user"

/*
 * The methods for this class are:
 */
#define USR_ADD_USER_MTHD	"add_user"
#define USR_MODIFY_USER_MTHD	"modify_user"
#define USR_DELETE_USER_MTHD	"delete_user"
#define USR_VIEW_USER_MTHD	"view_user"
#define USR_LIST_USERS_MTHD	"list_users"

#define USR_ADD_DB_ENTRIES_MTHD	    "add_db_entries"	/* Internal method */
#define USR_MODIFY_DB_ENTRIES_MTHD  "modify_db_entries"	/* Internal method */
#define USR_DELETE_DB_ENTRIES_MTHD  "delete_db_entries"	/* Internal method */
#define USR_VIEW_DB_ENTRIES_MTHD    "view_db_entries"   /* Internal method */

/*
 * The arguments to the methods are:
 */
#define USR_CURR_UID_PAR		"curruid"
#define USR_CURR_USERNAME_PAR		"currusername"

#define USR_NS_PAR			"nameservice"
#define USR_DOMAIN_PAR			"domain"
#define USR_DB_SERVER_PAR		"dbserver"

#define USR_USERNAME_PAR		"username"
#define USR_GCOS_PAR			"gcos"
#define USR_SPECIAL_PASSWD_PAR		"specialpasswd"
#define USR_NORMAL_PASSWD_PAR		"passwd"
#define USR_UID_PAR			"uid"
#define USR_GID_PAR			"gid"
#define USR_GROUPS_PAR			"groups"
#define USR_SHELL_PAR			"shell"
#define USR_MIN_PAR			"min"
#define USR_MAX_PAR			"max"
#define USR_WARN_PAR			"warn"
#define USR_INACTIVE_PAR		"inactive"
#define USR_EXPIRE_PAR			"expire"
#define USR_HOME_SERVER_PAR		"homeserver"
#define USR_HOME_PATH_PAR		"homepath"
#define USR_HOME_MODE_PAR		"homemode"
#define USR_SKEL_PATH_PAR		"skelpath"
#define USR_AUTO_HOME_PAR		"autohome"
#define USR_MAIL_SERVER_PAR		"mailserver"
#define USR_CRED_PAR			"cred"

#define USR_HOME_CREATE_PAR		"homecreate"
#define USR_DELETE_HOME_PAR		"deletehome"
#define USR_DELETE_MBOX_PAR		"deletembox"
#define USR_ROOT_UPDATE_PAR		"rootupdate"

#define USR_VIEW_PAR			"view"

#define USR_EPASSWD_PAR			"epasswd"
#define USR_PUBLICKEY_PAR		"publickey"
#define USR_ESECRETKEY_PAR		"esecretkey"

/*
 * Special values for the arguments are:
 */
#define USR_VAL_NS_NIS_PLUS		"nis_plus"
#define USR_VAL_NS_NIS			"nis"
#define USR_VAL_NS_UFS			"ufs"

#define USR_VAL_PASSWD_NONE		"NP"
#define USR_VAL_PASSWD_BLANK		""
#define USR_VAL_PASSWD_LOCKED		"*LK*"

#define USR_VAL_VIEW_MINIMAL		"minimal"
#define USR_VAL_VIEW_BASIC		"basic"
#define USR_VAL_VIEW_ALL		"all"

#define USR_VAL_YES			"yes"
#define USR_VAL_NO			"no"
#define USR_VAL_NONE			""

/*
 * Default values for the arguments are:
 */
#define USR_DEF_GID			"other"
#define USR_DEF_GROUPS			USR_VAL_NONE
#define USR_DEF_SHELL			""
#define USR_DEF_PASSWD			USR_VAL_PASSWD_BLANK
#define USR_DEF_MIN			USR_VAL_NONE
#define USR_DEF_MAX			USR_VAL_NONE
#define USR_DEF_WARN			USR_VAL_NONE
#define USR_DEF_INACTIVE		USR_VAL_NONE
#define USR_DEF_EXPIRE			USR_VAL_NONE
#define USR_DEF_HOME_MODE		"0755"
#define USR_DEF_SKEL_PATH		USR_VAL_NONE
#define USR_DEF_AUTO_HOME		USR_VAL_YES
#define USR_DEF_CRED			USR_VAL_YES
#define USR_DEF_HOME_CREATE		USR_VAL_NO
#define USR_DEF_DELETE_HOME		USR_VAL_NO
#define USR_DEF_DELETE_MBOX		USR_VAL_YES
#define USR_DEF_ROOT_UPDATE		USR_VAL_NO

#define USR_DEF_HOME_PREFIX		"/export/home/"
#define USR_DEF_AUTO_PREFIX		"/home/"

/*
 * Other constants and macros:
 */

#define USR_MAX_ERR_SIZE  1024	  /* Max error message length */

#define USR_ROOT_UNAME	  "root"  /* Root account definition */
#define USR_ROOT_UID	  "0"

#define USR_IS_ROOT(username, uid)				\
								\
	(((username != NULL) && (strcmp(username, USR_ROOT_UNAME) == 0)) && \
	 ((uid != NULL) && (strcmp(uid, USR_ROOT_UID) == 0)))

#ifdef  __cplusplus
}
#endif

#endif /* !_CL_USER_PARMS_H */
