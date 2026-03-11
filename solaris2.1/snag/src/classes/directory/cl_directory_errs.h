
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _CL_DIRECTORY_ERRS_H
#define _CL_DIRECTORY_ERRS_H

#pragma ident   "@(#)cl_directory_errs.h 1.5     92/08/20 SMI"

/*
 * Error codes and associated text for the directory class
 */
#define	DIR_ERR_BASE	0
#define	DIR_ERR_REQ_PAR		(DIR_ERR_BASE + 1)
#define DIR_ERR_OPT_PAR		(DIR_ERR_BASE + 2)
#define DIR_ERR_IN_LIB		(DIR_ERR_BASE + 3)
#define DIR_ERR_BAD_DIRECTORY	(DIR_ERR_BASE + 4)
#define DIR_ERR_BAD_MODE	(DIR_ERR_BASE + 5)
#define	DIR_ERR_IN_MTHD		(DIR_ERR_BASE + 6)
#define	DIR_ERR_IN_FMWK		(DIR_ERR_BASE + 7)
#define DIR_ERR_NO_MEMORY	(DIR_ERR_BASE + 8)
#define	DIR_ERR_BAD_VAL		(DIR_ERR_BASE + 9)
#define	DIR_ERR_CREATE_FAILED	(DIR_ERR_BASE + 10)
#define	DIR_ERR_COPY_FAILED	(DIR_ERR_BASE + 11)
#define	DIR_ERR_DIR_EXISTS	(DIR_ERR_BASE + 12)
#define	DIR_ERR_CHOWN_FAILED	(DIR_ERR_BASE + 13)
#define	DIR_ERR_CHMOD_FAILED	(DIR_ERR_BASE + 14)
#define	DIR_ERR_REMOVE_FAILED	(DIR_ERR_BASE + 15)
#define	DIR_ERR_VIEW_FAILED	(DIR_ERR_BASE + 16)
#define DIR_ERR_STAT		(DIR_ERR_BASE + 17)
#define DIR_ERR_WRONG_UID	(DIR_ERR_BASE + 18)
#define DIR_ERR_MISSING		(DIR_ERR_BASE + 19)

#define DIR_ERR_REQ_PAR_TXT	\
"%1$s: Missing parameter '%2$s'"
#define DIR_ERR_OPT_PAR_TXT	\
"%1$s: Requires one or more of the parameters %2$s"
#define	DIR_ERR_IN_LIB_TXT	\
"%1$s: %2$s: %3$s"
#define DIR_ERR_BAD_DIRECTORY_TXT	\
"%1$s: The string '%2$s' is not a valid directory pathname"
#define DIR_ERR_BAD_MODE_TXT	\
"%1$s: '%2$s' is not a valid directory mode"
#define	DIR_ERR_IN_MTHD_TXT	\
"%1$s->%2$s: %3$s"
#define	DIR_ERR_IN_FMWK_TXT	\
"%1$s: Error returned by administration framework: %2$s"
#define DIR_ERR_NO_MEMORY_TXT    \
"%1$s: Unable to allocate memory"
#define	DIR_ERR_BAD_VAL_TXT	\
"%1$s: '%2$s' is not a valid value for parameter '%3$s'"
#define	DIR_ERR_CREATE_FAILED_TXT	\
"%1$s: '%2$s' could not be created"
#define	DIR_ERR_COPY_FAILED_TXT	\
"%1$s: Could not copy files from '%2$s' to '%3$s' because: '%4$s'"
#define	DIR_ERR_DIR_EXISTS_TXT	\
"%1$s: '%2$s' already exists"
#define	DIR_ERR_CHOWN_FAILED_TXT	\
"%1$s: Could not change ownership of '%2$s': '%3$s'"
#define	DIR_ERR_CHMOD_FAILED_TXT	\
"%1$s: Could not change access permission mode of '%2$s': '%3$s'"
#define	DIR_ERR_REMOVE_FAILED_TXT	\
"%1$s: Could not remove directory '%2$s'"
#define	DIR_ERR_VIEW_FAILED_TXT	\
"%1$s: Could not read access modes of '%2$s': '%3$s'"
#define DIR_ERR_STAT_TXT \
"Could not stat %s: %s"
#define DIR_ERR_WRONG_UID_TXT \
"%1$s: Specified UID does not match the owner of directory %2$s"
#define DIR_ERR_MISSING_TXT \
"%1$s: Directory or file does not exist (%2$s)"

#endif	/* !_CL_DIRECTORY_ERRS_H */
