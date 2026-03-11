/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*  @(#)cl_install_errs.h 1.2 91/08/21 SMI  */

#ifndef		_cl_install_errs_h
#define		_cl_install_errs_h

/*
 * This header defines all the error messages used by the install class methods
 *
 * This header file was supplied to SNAG by the 'install' group so we could
 * compile in calls to some of their methods.  
 * WC version number is: #ident	 "@(#)cl_install_errs.h 1.4     91/08/08 SMI"
 */

#define		INST_ERR_BASE		0

#define		INST_ERR_NO_DIRECTORY	(INST_ERR_BASE + 1)
#define		INST_ERR_NO_DIRECTORY_TXT	\
	"Method %s: Cannot find required directory: %s"

#define		INST_ERR_NO_FILE	(INST_ERR_BASE + 2)
#define		INST_ERR_NO_FILE_TXT	\
	"Method %s: Cannot find required file: %s"

#define		INST_ERR_ENTRY_INV	(INST_ERR_BASE + 3)
#define		INST_ERR_ENTRY_INV_TXT	\
	"Method %s: Invalid %s entry in %s file: %s"

#define		INST_ERR_ENTRY_MISSING	(INST_ERR_BASE + 4)
#define		INST_ERR_ENTRY_MISSING_TXT	\
	"Method %s: Missing %s entry in %s file: %s"

#define		INST_ERR_RO_DIRECTORY	(INST_ERR_BASE + 5)
#define		INST_ERR_RO_DIRECTORY_TXT	\
	"Method %s: Cannot write in directory: %s"

#define		INST_ERR_REQ_PARM	(INST_ERR_BASE + 6)
#define		INST_ERR_REQ_PARM_TXT	\
	"Method %s: Missing parameter %s"

#define		INST_ERR_BAD_VAL	(INST_ERR_BASE + 7)
#define		INST_ERR_BAD_VAL_TXT	\
	"In method %s, %s is not a valid value for parameter %s"

#define		INST_ERR_NO_MEMORY	(INST_ERR_BASE + 8)
#define		INST_ERR_NO_MEMORY_TXT	\
	"Method %s: unable to allocate memory"

#define		INST_ERR_PARTIAL	(INST_ERR_BASE + 9)
#define		INST_ERR_PARTIAL_TXT	\
    "Method %s: installation failed into %s; some files may have been installed"

#define		INST_ERR_ABS_DIRECTORY	(INST_ERR_BASE + 10)
#define		INST_ERR_ABS_DIRECTORY_TXT	\
	"Method %s: Directory name must begin with \"/\": %s"

#define		INST_ERR_CMDEXEC	(INST_ERR_BASE + 11)
#define		INST_ERR_CMDEXEC_TXT	\
	"Method %s: Error encountered trying to start program \"%s\""

#define		INST_ERR_CMDRUN		(INST_ERR_BASE + 12)
#define		INST_ERR_CMDRUN_TXT	\
	"Method %s: Error detected by program \"%s\""

#define		INST_ERR_BADPART	(INST_ERR_BASE + 13)
#define		INST_ERR_BADPART_TXT	\
	"Method %s: Invalid partition number %d specified for operation \"%s\""

#define		INST_ERR_NOPART		(INST_ERR_BASE + 14)
#define		INST_ERR_NOPART_TXT	\
	"Method %s: No partition was specified for operation \"%s\""

#define		INST_ERR_REQARCH	(INST_ERR_BASE + 15)
#define		INST_ERR_REQARCH_TXT	\
	"Method %s: Architecture/OS combination (%s/%s/%s/%s) not supported"

#define		INST_ERR_NOARCH		(INST_ERR_BASE + 16)
#define		INST_ERR_NOARCH_TXT	\
	"Method %s: No supported architectures found"

#endif		/* ! _cl_install_errs_h */
