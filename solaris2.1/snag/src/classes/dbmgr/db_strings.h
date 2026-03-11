/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DB_STRINGS_DEFINED
#define _DB_STRINGS_DEFINED

#pragma	ident	"@(#)db_strings.h	1.5	92/06/26 SMI"


#ifdef  __cplusplus
extern "C" {
#endif


#define WRITE_TEXT_HEADER	dgettext("dbmgr_labels", \
				    "Database Manager: Write Text File")
#define WRITE_TEXT_BUTTON_LABEL	dgettext("dbmgr_labels", "Write")
#define WRITE_TEXT_DEFAULT_DIR	dgettext("dbmgr_labels", "/var/adm")

#define NAMING_SERVICE_NISPLUS	dgettext("dbmgr_labels", "Naming Service: NIS+")
#define NAMING_SERVICE_NIS	dgettext("dbmgr_labels", "Naming Service: NIS")
#define NAMING_SERVICE_ETC	dgettext("dbmgr_labels", \
				    "Naming Service: None")

#define LOAD_IN_PROGRESS	dgettext("dbmgr_labels", \
				    "Loading Database...")

#define METHODFAIL_1		dgettext("dbmgr_labels", \
				    "The operation failed with this status:")
#define METHODFAIL_2		""

#define OPENFAIL_1		dgettext("dbmgr_labels", "Unable to open file:")
#define OPENFAIL_2		""

#define ACK_STRING		dgettext("dbmgr_labels", "OK")

#define BUSY_SEARCHING		dgettext("dbmgr_labels", "Searching...")
#define BUSY_GENERIC		dgettext("dbmgr_labels", "Please wait...")

#define NO_MATCH		dgettext("dbmgr_labels", "No Match")

#define LOAD_CONFIRM_MSG \
	dgettext("dbmgr_labels", \
	"The contents of the scrolling list will be replaced \n" \
	"with the contents of the %s database. \n" \
	"Do you want to continue?")
#define LOAD_CONFIRM_YES	dgettext("dbmgr_labels", "Replace")
#define LOAD_CONFIRM_NO		dgettext("dbmgr_labels", "Cancel")

#define MODIFYING_DB		dgettext("dbmgr_labels", \
				    "Updating the database...")
#define ADDING_TO_DB		dgettext("dbmgr_labels", \
				    "Adding to the database...")

#define NO_ERROR		dgettext("dbmgr_labels", "<No error>")
#define NO_ERROR_DETAILS	dgettext("dbmgr_labels", "<None>")
#define UNKNOWN_ERROR		dgettext("dbmgr_labels", \
				    "Could not execute %1$s")
#define UNKNOWN_ERROR_REASON	dgettext("dbmgr_labels", \
	"Execution of command\n%1$s\nfailed with return code %2$d")
#define SYSTEM_ERROR		dgettext("dbmgr_labels", \
				    "Could not start subshell to execute %1$s")
#define SYSTEM_ERROR_GENERIC	dgettext("dbmgr_labels", \
	"Possibly not enough system resources, for example not enough memory")
#define SYSTEM_ERROR_REASON	dgettext("dbmgr_labels", \
	"Could not start subshell to execute\n%1$s\nbecause: %2$s")
#define COMMAND_SIGNAL		dgettext("dbmgr_labels", \
	"Execution of command %1$s failed after receiving a signal")
#define COMMAND_SIGNAL_REASON	dgettext("dbmgr_labels", \
	"Execution of command\n%1$s\nfailed after receiving signal %2$d")
#define COMMAND_ERROR		dgettext("dbmgr_labels", \
	"Execution of command %1$s failed with return code %2$d")
#define COMMAND_ERROR_DETAILS	dgettext("dbmgr_labels", \
	"Execution of command\n%1$s\nfailed after issuing these messages:\n")

#define ERRMSG_DETAIL_QUERY	dgettext("dbmgr_labels", \
	"\nDo you want to see a more detailed error message?")
#define ERRMSG_DETAIL_NO	dgettext("dbmgr_labels", "No")
#define ERRMSG_DETAIL_YES	dgettext("dbmgr_labels", "View Details")
#define ERRMSG_TRACE_HEADER	dgettext("dbmgr_labels", "\nTrace--   ")
#define ERRMSG_TEXT_HEADER	dgettext("dbmgr_labels", "\nMessage--   ")

#define DBMGR_ERR_OTHERMOD_TXT	dgettext("dbmgr_labels", \
	"The search failed!\nThe database may have been modified by\nanother administrator.")

#endif	/* !_DB_STRINGS_DEFINED */
