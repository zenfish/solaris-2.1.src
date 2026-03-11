#
#ident	"@(#)help_msgs_util.t	1.11	92/10/06 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# Script for implementing hot link to a Help Handbook.
# Scripts for displaying error messages to the user.  


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

set HELP_FAILED_NOTICE \
{Could not start Help viewer (return code %d). \
}

set METHODFAIL \
{The operation failed with this status:\
\
}

set METHODOK \
{The operation completed successfully.\
\
}

set WARNINGMSG_HEADER \
{\
\
Important !\
}

set ERRMSG_DETAIL_QUERY \
{\
\
Do you want to see a more detailed error message?\
}

set ERRMSG_DETAIL_NO {No}

set ERRMSG_DETAIL_YES {View Details}

set ERRMSG_HELP {Help}

set ERRMSG_TRACE_HEADER	\
{\
\
Trace--  \
}

set ERRMSG_TEXT_HEADER \
{\
\
Message--  \
}

set PROMPT_OK {OK}

# This parameter is common to all methods, so it's defined here 
# rather than in the various <class>/method_params.t files.
set P_MESSAGE	{message}

set help_env_initialized 0

########### END OF CONSTANT SECTION ######################


# External declarations for Help Handbook and Message/Notice
# display functionality

set help_msgs_externs \
{global		HELP_FAILED_NOTICE \
		METHODFAIL		METHODOK \
		ERRMSG_DETAIL_QUERY \
		ERRMSG_DETAIL_NO	ERRMSG_DETAIL_YES \
		ERRMSG_HELP \
		ERRMSG_TRACE_HEADER	ERRMSG_TEXT_HEADER \
		WARNINGMSG_HEADER \
		PROMPT_OK		P_MESSAGE \
		env 			windows \
		help_env_initialized \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### helpopen ###################
#
#	Notify proc for Enabling/Disabling remote install
#	privileges for an existing host.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu.
#
proc helpopen {item doc_name_and_page} {

	global help_msgs_externs;	eval $help_msgs_externs

	if {$help_env_initialized == 0} {
		# We need to have DISPLAY set in the environment if it isn't already
		if ![info exists env(DISPLAY)] {
			set env(DISPLAY) [WGet [lindex $windows 0] -display]
		}

		if [info exists env(ADM_LPATH)] {
			set adm_lpath $env(ADM_LPATH)
		} else {
			set adm_lpath {/usr/snadm/classes/locale}
		}

		if [info exists env(LC_MESSAGES)] {
			set lc_messages $env(LCMESSAGES)
		} else {
			if [info exists env(LANG)] {
				set lc_messages $env(LANG)
			} else {
				set lc_messages {C}
			}
		}

		# Extend or initialize HELPPATH.  (Won't be necessary once
		# `helpopen` properly consults LANG and LC_MESSAGES.)
		if [info exists env(HELPPATH)] {
			set env(HELPPATH) $adm_lpath/$lc_messages/help:$env(HELPPATH)
		} else {
			# This should never happen  ...but just in case
			# HELPPATH should always be set to at least $adm_lpath
			set env(HELPPATH) $adm_lpath/$lc_messages/help
		}
		set help_env_initialized 1
	}

	set returncode [catch \
	    "exec helpopen \"$doc_name_and_page\" > /dev/null" \
	    errormessages]


	if {$returncode != 0} {
		set notice_msg [format $HELP_FAILED_NOTICE \
			$returncode \
		]
		set answer [WCreate notice -owner [WGet $item -owner] \
			-button_yes $ERRMSG_DETAIL_NO \
			-button_no $ERRMSG_DETAIL_YES \
			-message_strings [concat \
			    [lines $notice_msg] \
			    [lines $ERRMSG_DETAIL_QUERY ] ] ]
		if {$answer == 0} {
			WCreate notice -owner [WGet $item -owner] \
			    -button_yes $PROMPT_OK \
			    -message_strings [lines $errormessages]
		}
		set_all_windows $windows !busy
	}
	return
}



##################### check_for_warning ################
# use this to check the results returned by a call to
# 'apm' that returned with errno==0 but that might have
# included a "warning" message in its returned arguments
#
proc check_for_warning {item results} {

	global help_msgs_externs;	eval $help_msgs_externs

	set warning [row_value $results $P_MESSAGE]
	if [string length $warning] {
		display_warning $item $warning
	}

	return
}



##################### display_warning ################
# use this for messages that are completely specified
# inside the UI and contain no traceback info at all
#
proc display_warning {item warning} {

	global help_msgs_externs;	eval $help_msgs_externs

	# First check that the warning message isn't just empty.
	# If it is, we were called mistakenly.  But rather than
	# either comlaining or dispalying an empty message, just
	# return silently.  
	set warningmsg [string trim $warning]
	if ![string length $warningmsg] {
		return
	}

	# Treat "##" embedded in the message as a 'comment'
	# delimiter.  Display what comes before it, but suppress
	# what comes after it.  This supports annotating messages
	# with a pointer to a more detailed explanation in a 
	# "help handbook".  The "help for messages" feature was not
	# completely implemented as of Sep 92.  
	set helpindex [string first "##" $warningmsg]
	if {$helpindex <= 0} {
		WCreate notice -owner [WGet $item -owner] \
			-button_yes $PROMPT_OK \
			-message_strings [concat \
			    [lines $METHODOK] \
			    [lines $WARNINGMSG_HEADER] \
			    [lines [exec fmt << $warningmsg] ] ]
	} else {
		set text [string trimright \
		    [string range $warningmsg 0 [expr {$helpindex - 1}]]]
		set helppointer [string trimleft \
		    [string range $warningmsg [expr {$helpindex + 2}] end]]
		set answer [WCreate notice -owner [WGet $item -owner] \
			-button_yes $PROMPT_OK \
			-button_no $ERRMSG_HELP \
			-message_strings [concat \
			    [lines $METHODOK] \
			    [lines $WARNINGMSG_HEADER] \
			    [lines [exec fmt << $warningmsg] ] ]
		if {$answer == 0} {
			helpopen $item $helppointer
		}
	}

	return
}



##################### display_errmsg ################
# use this for messages that are completely specified
# inside the UI and contain no traceback info at all
#
proc display_errmsg {item errmsg} {

	global help_msgs_externs;	eval $help_msgs_externs

	# Treat "##" embedded in the message as a 'comment'
	# delimiter.  Display what comes before it, but suppress
	# what comes after it.  This supports annotating messages
	# with a pointer to a more detailed explanation in a 
	# "help handbook".  The "help for messages" feature was not
	# completely implemented as of Sep 92.  
	set helpindex [string first "##" $errmsg]
	if {$helpindex <= 0} {
		WCreate notice -owner [WGet $item -owner] \
			-button_yes $PROMPT_OK \
			-message_strings [lines [exec fmt << $errmsg] ]
	} else {
		set text [string trimright \
		    [string range $errmsg 0 [expr {$helpindex - 1}]]]
		set helppointer [string trimleft \
		    [string range $errmsg [expr {$helpindex + 2}] end]]
		set answer [WCreate notice -owner [WGet $item -owner] \
			-button_yes $PROMPT_OK \
			-button_no $ERRMSG_HELP \
			-message_strings [lines [exec fmt << $text] ] ]
		if {$answer == 0} {
			helpopen $item $helppointer
		}
	}

	return
}



##################### display_subr_errmsg ################
# use this for messages that are passed back up from
# subroutines or methods and may contain traceback info
#
proc display_subr_errmsg {item errmsg} {

	global help_msgs_externs;	eval $help_msgs_externs

	set indexes1 {0 0}
	# find first whitespace not preceeded by a colon
	# beware literal tabs and newlines in match string
	regexp -indices {[^: 	
][ 	
]} $errmsg indexes1 
	set index1 [lindex $indexes1 1]
	if {$index1 > 0} {
		# find first colon-whitespace before it
		set indexes2 {0 0}
		# beware literal tabs and newlines in match string
		regexp -indices {.*:[ 	
]} [string range $errmsg 0 $index1] indexes2
		set index2 [lindex $indexes2 1]
		if {$index2 > 0} {
			set leftindex [expr {$index2 - 1}]
		} else {
			set leftindex 0
		}
	} else {
		set leftindex 0
	}

	if {$leftindex == 0} {
		# Treat "##" embedded in the message as a 'comment'
		# delimiter.  Display what comes before it, but suppress
		# what comes after it.  This supports annotating messages
		# with a pointer to a more detailed explanation in a 
		# "help handbook".  The "help for messages" feature was not
		# completely implemented as of Sep 92.  
		set helpindex [string first "##" $errmsg]
		if {$helpindex <= 0} {
			WCreate notice -owner [WGet $item -owner] \
				-button_yes $PROMPT_OK \
				-message_strings [concat \
				    [lines $METHODFAIL] \
				    [lines [exec fmt << $errmsg] ] ]
		} else {
			set text [string trimright \
			    [string range $errmsg 0 [expr {$helpindex - 1}]]]
			set helppointer [string trimleft \
			    [string range $errmsg [expr {$helpindex + 2}] end]]
			set answer [WCreate notice -owner [WGet $item -owner] \
				-button_yes $PROMPT_OK \
				-button_no $ERRMSG_HELP \
				-message_strings [concat \
				    [lines $METHODFAIL] \
				    [lines [exec fmt << $text] ] ] ]
			if {$answer == 0} {
				helpopen $item $helppointer
			}
		}
	} else {
		set rightindex [expr {$leftindex + 2}]
		set trace [string trimright \
		    [string range $errmsg 0 $leftindex]]
		set text [string trimleft \
		    [string range $errmsg $rightindex end]]
		# Treat "##" embedded in the message as a 'comment'
		# delimiter.  Display what comes before it, but suppress
		# what comes after it.  This supports annotating messages
		# with a pointer to a more detailed explanation in a 
		# "help handbook".  The "help for messages" feature was not
		# completely implemented as of Sep 92.  
		set helpindex [string first "##" $text]
		if {$helpindex > 0} {
			# note code depends on order of next two statements
			# it won't work if they are reversed
			set helppointer [string trimleft \
			    [string range $text [expr {$helpindex + 2}] end]]
			set text [string trimright \
			    [string range $text 0 [expr {$helpindex - 1}]]]
		}
			set answer [WCreate notice -owner [WGet $item -owner] \
				-button_yes $ERRMSG_DETAIL_NO \
				-button_no $ERRMSG_DETAIL_YES \
				-message_strings [concat \
				    [lines $METHODFAIL] \
				    [lines [exec fmt << $text]] \
				    [lines $ERRMSG_DETAIL_QUERY] ] ]
		if {$answer == 0} {
			if {$helpindex <= 0} {
				WCreate notice -owner [WGet $item -owner] \
				    -button_yes $PROMPT_OK \
				    -message_strings [concat \
					[lines $METHODFAIL] \
					[lines $ERRMSG_TRACE_HEADER] \
					[lines [exec fmt << $trace]] \
					[lines $ERRMSG_TEXT_HEADER] \
					[lines [exec fmt << $text] ] ]
			} else {
				set answer2 [WCreate notice \
				    -owner [WGet $item -owner] \
				    -button_yes $PROMPT_OK \
				    -button_no $ERRMSG_HELP \
				    -message_strings [concat \
					[lines $METHODFAIL] \
					[lines $ERRMSG_TRACE_HEADER] \
					[lines [exec fmt << $trace]] \
					[lines $ERRMSG_TEXT_HEADER] \
					[lines [exec fmt << $text] ] ] ]
				if {$answer2 == 0} {
					helpopen $item $helppointer
				}
			}
		}
	}

	return
}
