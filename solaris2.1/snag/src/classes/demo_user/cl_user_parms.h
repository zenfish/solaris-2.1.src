/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)cl_user_parms.h 1.1 92/04/24 SMI"

#ifndef _cl_user_parms_h
#define _cl_user_parms_h

/*
 * The name of this class is:
 */
#define USR_CLASS	"user"
#define CL_USER		USER_CLASS

/*
 * the methods for this class are:
 */
#define USR_ADDUSER_MTHD	"adduser"
#define USR_RMUSER_MTHD		"rmuser"
#define USR_SETUP_HOMEDIR_MTHD	"setup_homedir"
#define USR_SETUP_FILES_MTHD	"setup_files"
#define USR_RM_HOMEDIR_MTHD	"rm_homedir"

#define USR_MAXSTRLEN 256

/*
 * The following string defines represent the names of the input arguments
 * for this method:
 */
#define USR_LOGINNAME_PAR		"loginname"
#define USR_FULLNAME_PAR		"fullname"
#define USR_HOME_DIRECTORY_PAR		"home_directory"
#define USR_HOME_DIR_SERVER_PAR		"home_dir_server"
#define USR_UID_PAR			"uid"
#define USR_GID_PAR			"gid"
#define USR_PASSWORD_PAR		"password"
#define USR_INITIAL_PROGRAM_PAR		"initial_program"
#define USR_DOMAIN_PAR			"domain"
#define USR_SYSTEM_PAR			"system"
#define USR_HOME_DIR_PERMISSIONS_PAR	"home_dir_permissions"

#endif /* !_cl_user_parms_h */
