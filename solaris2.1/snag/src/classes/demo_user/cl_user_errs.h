/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)cl_user_errs.h 1.1 92/04/24 SMI"

#ifndef _cl_user_errs_h
#define _cl_user_errs_h


#define USR_ERR_BASE		0
#define USR_ERR_MISSARGS	(USR_ERR_BASE + 1)
#define USR_ERR_CREDIR_FAIL	(USR_ERR_MISSARGS + 1)
#define USR_ERR_RMDIR_FAIL	(USR_ERR_CREDIR_FAIL + 1)
#define USR_ERR_NOMEMORY	(USR_ERR_RMDIR_FAIL + 1)
#define USR_ERR_CHOWN_FAIL	(USR_ERR_NOMEMORY + 1)
#define USR_ERR_OFILE_FAIL	(USR_ERR_CHOWN_FAIL + 1)
#define USR_ERR_CREAT_FAIL	(USR_ERR_OFILE_FAIL + 1)
#define USR_ERR_READ_FAIL	(USR_ERR_CREAT_FAIL + 1)
#define USR_ERR_WRITE_FAIL	(USR_ERR_READ_FAIL + 1)
#define USR_ERR_CLOSE_FAIL	(USR_ERR_WRITE_FAIL + 1)
#define USR_ERR_CHMOD_FAIL	(USR_ERR_CLOSE_FAIL + 1)
#define USR_ERR_CHOWNF_FAIL	(USR_ERR_CHMOD_FAIL + 1)
#define USR_ERR_BADARG		(USR_ERR_CHOWNF_FAIL + 1)
#define USR_ERR_UID_EXISTS	(USR_ERR_BADARG + 1)
#define USR_ERR_IN_MTHD		(USR_ERR_UID_EXISTS + 1)
#define USR_ERR_LOGNAME_EXISTS	(USR_ERR_IN_MTHD + 1)
#define USR_ERR_MISSLOCATION	(USR_ERR_LOGNAME_EXISTS + 1)
#define USR_ERR_BAD_OUTPUT	(USR_ERR_MISSLOCATION + 1)
#define USR_ERR_RM_FILES_FAIL	(USR_ERR_BAD_OUTPUT + 1)


#define USR_ERR_MISSARGS_TXT	"%1$s: Value for argument %2$s was missing."
#define USR_ERR_CREDIR_FAIL_TXT	"%1$s: Create of new home directory %2$s failed."
#define USR_ERR_RMDIR_FAIL_TXT	"%1$s: Remove of home directory %2$s failed."
#define USR_ERR_NOMEMORY_TXT	"%1$s: Could not allocate memory during create of %2$s"
#define USR_ERR_CHOWN_FAIL_TXT	"%1$s: Could not change owner of home directory"
#define USR_ERR_OFILE_FAIL_TXT	"%1$s: Could not open source file %2$s"
#define USR_ERR_CREAT_FAIL_TXT	"%1$s: Could not create file %2$s"
#define USR_ERR_READ_FAIL_TXT	"%1$s: Error during read of %2$s"
#define USR_ERR_WRITE_FAIL_TXT	"%1$s: Error during write of %2$s"
#define USR_ERR_CLOSE_FAIL_TXT	"%1$s: Error during close of target file %2$s"
#define USR_ERR_CHMOD_FAIL_TXT	"%1$s: Could not change permissions on %2$s"
#define USR_ERR_CHOWNF_FAIL_TXT	"%1$s: Could not change ownership on %2$s"
#define USR_ERR_BADARG_TXT	"%1$s: Argument type not string for arugment %2$s"
#define USR_ERR_UID_EXISTS_TXT	"%1$s: The UID, %2$s, already exists in the password database"
#define USR_ERR_IN_MTHD_TXT	"%1$s->%$2s: %$3s"
#define USR_ERR_LOGNAME_EXISTS_TXT	"%1$s: The loginname, %$2s, already exists in the password database"
#define USR_ERR_MISSLOCATION_TXT	"%1$s: No location provided for where to create the user account"
#define USR_ERR_BAD_OUTPUT_TXT	"1$%s: returned values from method %$2s were not formatted"
#define USR_ERR_RM_FILES_FAIL_TXT	"%1$s: Could not successfully remove all files/subdirectories from home directory %$2s"

#endif /* !_cl_user_errs_h */
