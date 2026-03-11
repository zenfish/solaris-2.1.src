/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _USERS_STRINGS
#define _USERS_STRINGS

#pragma	ident	"@(#)user_strings.h	1.7	92/08/20 SMI"

#ifdef  __cplusplus
extern "C" {
#endif

#define FALSE  0
#define TRUE   1

#define NAMING_SERVICE_NISPLUS  dgettext("user_labels", "NIS+")
#define NAMING_SERVICE_NIS      dgettext("user_labels", "NIS")
#define NAMING_SERVICE_ETC	dgettext("user_labels", "None")
#define RIGHT_FOOTER_MSG_NIS	dgettext("user_labels", \
	"Naming Service: %s, Domain: %s")
#define RIGHT_FOOTER_MSG_ETC	dgettext("user_labels", \
	"Naming Service: None, Host: %s")

#define LOCALE_DIRECTORY  "/usr/snadm/classes/locale"

#define ROW_FORMAT_STR    "%-9.9s   %6.6s    %s"

#define PASSWORDS_DONT_MATCH	dgettext("user_labels", \
	"You entered two different passwords. Please enter the password again.")
#define ACK_STRING		dgettext("user_labels", \
	"   OK   ")
#define ADD_USER_TITLE		dgettext("user_labels", \
	"User Account Manager: Add User")
#define COPY_USER_TITLE		dgettext("user_labels", \
	"User Account Manager: Copy User")
#define ADD_USER_BUTTON		dgettext("user_labels", "Add")
#define COPY_USER_BUTTON	dgettext("user_labels", "Copy")
#define NO_MATCH		dgettext("user_labels", "No match")
#define NO_ENTRIES_FOUND	dgettext("user_labels", \
	"No user accounts found")
#define MODIFY_MENU_NIS_TEXT	dgettext("user_labels", "View User...")
#define MODIFY_WINDOW_NIS_HEADER dgettext("user_labels", \
	"User Account Manager: View User")
#define LOAD_CONFIRM_MSG	dgettext("user_labels", \
	"The contents of the scrolling list will be replaced\n" \
	"with user account data for Naming Service %s on %s.\n" \
	"Do you want to continue?")
#define LOAD_CONFIRM_YES	dgettext("user_labels", "Replace")
#define LOAD_CONFIRM_NO		dgettext("user_labels", "Cancel")
#define LOADING_MSG		dgettext("user_labels", "Loading...")
#define REFRESHING_MSG		dgettext("user_labels", "Refreshing...")
#define DELETING_MSG		dgettext("user_labels", "Deleting user...")
#define ADDING_MSG		dgettext("user_labels", "Adding user...")
#define MODIFYING_MSG		dgettext("user_labels", "Modifying user...")
#define ROOT_MODIFY_CAUTION_MSG	dgettext("user_labels", \
	"Caution! You are modifying the root account.\n" \
	"An imprudent change could render the system unusable.")
#define ROOT_ADD_NOTICE_MSG		dgettext("user_labels", \
	"You are adding a new ROOT account.\n" \
	"The system could be unusable if the root account is not correct.\n" \
	"Are you sure you have specified the correct values?")
#define ROOT_MODIFY_NOTICE_MSG		dgettext("user_labels", \
	"You are modifying the ROOT account.\n" \
	"An imprudent change could render the system unusable.\n" \
	"Are you sure you want to proceed?")
#define ROOT_DELETE_NOTICE_MSG		dgettext("user_labels", \
	"You are deleting the ROOT account.\n" \
	"You will not be able to maintain the system without " \
	"a working root account.\n" \
	"Are you sure you want to proceed?")
#define ROOT_UPDATE_CANCEL_BUTTON	dgettext("user_labels", "Cancel")
#define ROOT_UPDATE_CONFIRM_BUTTON	dgettext("user_labels", "Confirm")
#define ROOT_UPDATE_NOTICE_CANCEL	101
#define ROOT_UPDATE_NOTICE_CONFIRM	102

#define NO_ERROR		dgettext("user_labels", "<No error>")
#define NO_ERROR_DETAILS	dgettext("user_labels", "<None>")
#define UNKNOWN_ERROR		dgettext("user_labels", \
	"Could not execute %1$s")
#define UNKNOWN_ERROR_REASON	dgettext("user_labels", \
	"Execution of command\n%1$s\nfailed with return code %2$d")
#define SYSTEM_ERROR		dgettext("user_labels", \
	"Could not start subshell to execute %1$s")
#define SYSTEM_ERROR_GENERIC	dgettext("user_labels", \
	"Possibly not enough system resources, for example not enough memory")
#define SYSTEM_ERROR_REASON	dgettext("user_labels", \
	"Could not start subshell to execute\n%1$s\nbecause: %2$s")
#define COMMAND_SIGNAL		dgettext("user_labels", \
	"Execution of command %1$s failed after receiving a signal")
#define COMMAND_SIGNAL_REASON	dgettext("user_labels", \
	"Execution of command\n%1$s\nfailed after receiving signal %2$d")
#define COMMAND_ERROR		dgettext("user_labels", \
	"Execution of command %1$s failed with return code %2$d")
#define COMMAND_ERROR_DETAILS	dgettext("user_labels", \
	"Execution of command\n%1$s\nfailed after issuing these messages:\n")

#define ERRMSG_DETAIL_QUERY	dgettext("user_labels", \
	"\nDo you want to see a more detailed error message?")
#define ERRMSG_DETAIL_NO	dgettext("user_labels", "No")
#define ERRMSG_DETAIL_YES	dgettext("user_labels", "View Details")
#define ERRMSG_TRACE_HEADER	dgettext("user_labels", "\nTrace--   ")
#define ERRMSG_TEXT_HEADER	dgettext("user_labels", "\nMessage--   ")

#define METHODFAIL_1		dgettext("user_labels", \
	"The operation failed ")
#define METHODFAIL_2		dgettext("user_labels", \
	"with this status:")

#define ERR_CODES_FORMAT	dgettext("user_labels", \
	"Error code is %d, failure mode is %s.")
#define ERR_IS_CLEAN		dgettext("user_labels", "CLEAN")
#define ERR_IS_DIRTY		dgettext("user_labels", "DIRTY")

#ifdef  __cplusplus
}
#endif

#endif	/* !_USERS_STRINGS */
