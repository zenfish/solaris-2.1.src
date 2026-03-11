/* 
 * admin_user.h 
 *
 *	This file contains definitions for admin_user*.c methods  
 *	Most of these are for error handling
 *
 *	Mary Lautman	November 14, 1990
 */

#define MAXSTRLEN 256

/*
 * The following string defines represent the names of the input arguments
 * for this method:
 */
#define LOGINNAME	"loginname"
#define FULLNAME	"fullname"
#define HOMEDIR		"homedir"
#define HOMESERVER	"homeserver"
#define UID		"uid"
#define GID		"gid"
#define PASSWORD	"password"
#define INITPROG	"initprog"
#define DOMAIN		"domain"
#define SYSTEM		"system"

/*
 * The name of this class is:
 */
#define USR_CLASS	"user"

/*
 * the methods for this class are:
 */
#define USR_METH_ADD		"user_add"
#define USR_METH_DEL		"user_del"
#define USR_METH_HOMEDIR	"user_homedir"
#define USR_METH_FILES		"user_files"
#define USR_METH_DELHD		"user_delhd"


/*
 * The following descriptions are the names of the methods
 * available for this class:
 */

#define CLUSR_HOMEDIR	"User home directory"
#define CLUSR_FILE	"User copy home files"
#define CLUSR_ADD	"User add"
#define CLUSR_LIST	"User list"
#define CLUSR_DELHD	"User delete home directory"
#define CLUSR_DEL	"User delete"

#define REMOVEALL	"rm -r "

#define CLUSR_SUCCESS		0
#define CLUSR_UID_NONUNIQUE	1
#define CLUSR_LOGNAME_NONUNIQUE	2
#define CLUSR_METHODFAIL	3

#define CLUSR_MISSARGS		0xc001
#define CLUSR_CREDIR_FAIL	0xc002
#define CLUSR_RMDIR_FAIL	0xc003
#define CLUSR_NOMEMORY		0xc004
#define CLUSR_CHOWN_FAIL	0xc005
#define CLUSR_OFILE_FAIL	0xc006
#define CLUSR_CREAT_FAIL	0xc007
#define CLUSR_READ_FAIL		0xc008
#define CLUSR_WRITE_FAIL	0xc009
#define CLUSR_CLOSE_FAIL	0xc00a
#define CLUSR_CHMOD_FAIL	0xc00b
#define CLUSR_CHOWNF_FAIL	0xc00c
#define CLUSR_BADARG		0xc00d
#define CLUSR_UID_EXISTS	0xc00e
#define CLUSR_EXMETHOD_FAIL	0xc00f
#define CLUSR_LOGNAME_EXISTS	0xc010
#define CLUSR_MISSLOCATION	0xc011
#define CLUSR_BAD_OUTPUT	0xc012
#define CLUSR_RM_FILES_FAIL	0xc013


#define CLUSR_MISSARGS_TXT	"%s: Value for argument %s was missing."
#define CLUSR_CREDIR_FAIL_TXT	"%s: Create of new home directory %s failed."
#define CLUSR_RMDIR_FAIL_TXT	"%s: Remove of home directory %s failed."
#define CLUSR_NOMEMORY_TXT	"%s: Could not allocate memory during create of %s"
#define CLUSR_CHOWN_FAIL_TXT	"%s: Could not change owner of home directory"
#define CLUSR_OFILE_FAIL_TXT	"%s: Could not open source file %s"
#define CLUSR_CREAT_FAIL_TXT	"%s: Could not create file %s"
#define CLUSR_READ_FAIL_TXT	"%s: Error during read of %s"
#define CLUSR_WRITE_FAIL_TXT	"%s: Error during write of %s"
#define CLUSR_CLOSE_FAIL_TXT	"%s: Error during close of target file %s"
#define CLUSR_CHMOD_FAIL_TXT	"%s: Could not change permissions on %s"
#define CLUSR_CHOWNF_FAIL_TXT	"%s: Could not change ownership on %s"
#define CLUSR_BADARG_TXT	"%s: Argument type not string for arugment %s"
#define CLUSR_UID_EXISTS_TXT	"%s: The UID, %s, already exists in the password database"
#define CLUSR_EXMETHOD_FAIL_TXT	"%s: The method %s for class %s failed"
#define CLUSR_LOGNAME_EXISTS_TXT	"%s: The loginname, %s, already exists in the password database"
#define CLUSR_MISSLOCATION_TXT	"%s: No location provided for where to create the user account"
#define CLUSR_BAD_OUTPUT_TXT	"%s: returned values from method %s were not formatted"
#define CLUSR_RM_FILES_FAIL_TXT	"%s: Could not successfully remove all files/subdirectories from home directory %s"
