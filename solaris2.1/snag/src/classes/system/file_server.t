#
#ident	"@(#)file_server.t	1.5	92/05/22 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the File Server popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.  Eventually, the actually default strings
# will be pumped thru a gettext() interface so that we are fully
# internationalized and displayable text can be localized.

# Labels for File Server window
set FS_SERVER_LABEL	{File Server:}
set FS_BANNER_LABEL	[concat $TOOL_NAME: Specify File Server]
set FS_APPLY_LABEL	{Apply}
set FS_RESET_LABEL	{Reset}

set FS_RETRIEVING_ARCHS	{Checking for supported configurations...}
set FS_NO_FILESERVER	{You have not specified a file server.}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set fs_popup_created		0
set fs_file_server		{}

set fs_externs \
{global FS_SERVER_LABEL		FS_BANNER_LABEL \
	FS_APPLY_LABEL		FS_RESET_LABEL \
	FS_NO_FILESERVER 	FS_RETRIEVING_ARCHS \
	\
	fs_file_server		fs_popup_created \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### file_server_notify ###################
#
#	Notify proc for specifying a file server, normally
#	called for a diskless or dataless client.
#
#	This routine can be called without direct user manipulation
#	of the `File Server' field - eg., during automatic loading
#	of the first instance of the Add popup window.
#
#	Automatic loading is "signaled" when argument `value' is -1.
#	This means to disable the interactive prompting - ie., don't
#	let the popup become visible.
#
proc file_server_notify {item value} {

	global fs_externs;	eval $fs_externs
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

#	Set flag to indicate whether automatic loading is happening.
	set autoflag 0
	if {$value < 0} {
		incr autoflag
		set value 0
	}

#	Default server is what the user selected.  If "Other"
#	was selected, default to nothing.
	set default_server [WGet $item -choice_string $value]
	if ![string compare $default_server $ADD_OTHER_FILESERVER] {
		set default_server {}
	}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$fs_popup_created && \
	    [WGet file_server_popup -visible]} {
		WSet file.server -value $default_server
		set fs_file_server [WGet file.server -value]
		return
	}

	set_all_windows $windows busy
	create_file_server_popup
	WSet file.server -value $default_server
	set fs_file_server [WGet file.server -value]
	if !$autoflag {
		WSet file_server_popup -visible
	}
	set_all_windows $windows !busy
}




#################### create_file_server_popup ###################
#
#	Create the File Server specification popup
#
proc create_file_server_popup {} {

	global add_externs;	eval $add_externs
	global ns_externs;	eval $ns_externs
	global fs_externs;	eval $fs_externs
	global global_externs;	eval $global_externs

#	Check to see if the file_server_popup was already created.
	if $fs_popup_created {
		return
	}


#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the popup is set to vertical orientation
	WCreate popup -id file_server_popup -owner frame -vertical \
		-help [help file_server_popup] -footer_on \
		-label $FS_BANNER_LABEL

	lappend windows file_server_popup
	anchor_footers

	set left_margin 1
	set top_margin 1
	WCreate text -id file.server -owner file_server_popup \
		-x [WCol file_server_popup 1] \
		-y [WRow file_server_popup 1] \
		-display $MAXTXTLEN -store 64 \
		-help [help file.server] \
		-label $FS_SERVER_LABEL

	WCreate button -id file.apply \
		-y [expr {[WGet file.server -y] + [WRow file_server_popup 3]}] \
		-owner file_server_popup \
		-callback file.apply_notify \
		-help [help file.apply] \
		-label $FS_APPLY_LABEL

	WSet file_server_popup -horizontal

	WCreate button -id file.reset \
		-owner file_server_popup \
		-label $FS_RESET_LABEL \
		-callback file.reset_notify \
		-help [help file.reset]

#	Tight fit window boundaries around all items.
	WSet file_server_popup -fit_width -fit_height

#	Center the action buttons within the window.
	center_2buttons file_server_popup file.apply file.reset

	set fs_popup_created 1
}




#################### file.apply_notify ###################
#
# 	Notify proc for the apply button in the File Server popup.
#
#	This routine can be called without direct user clicking
#	of the `Apply' button - eg., during automatic loading
#	of the first instance of the Add popup window.
#
proc file.apply_notify {item} {

	global method_externs;	eval $method_externs;
	global add_externs;	eval $add_externs;
	global fs_externs;	eval $fs_externs;
	global global_externs;	eval $global_externs;

	set_all_windows $windows busy

#	Determine what window in which to place footer messages.
#	Normally, this is popup itself during interactive input.
#	However, during automatic loading, the popup will not be
#	visible, in which we just use the base window.
	if [WGet file_server_popup -visible] {
		set msgwindow file_server_popup
	} else {
		set msgwindow frame
	}

#	Determine the object focus for Notices.  This is the object
#	on which the user initiated some action.  The global variable
#	`input_focus' will indicate if the object was OTHER THAN the
#	default widget to which this notifier is associated.
	if ![string compare $input_focus {}] {
		set focus_object $item
	} else {
		set focus_object $input_focus
	}

#	Always request to execute method on specified media host.
	set execution_host [WGet file.server -value]

	if ![string compare $execution_host {}] {
		display_subr_errmsg $focus_object $FS_NO_FILESERVER
		WSet $focus_object -callback_err
		WSet $msgwindow -leftfooter {}

		set_all_windows $windows !busy
		return
	}

	WSet $msgwindow -leftfooter $FS_RETRIEVING_ARCHS

#	*** Set input parameters for method ***
	set args {}

#	INSTALL flag
	set args [concat $args $P_CLIENTFLAG=$V_DISKLESS]

#	Filter out values for specified parameters
	set filters [concat $P_INST_ARCH $P_IMP_ARCH \
		$P_OS_PROD $P_OS_VERSION]

#	Run the method.  All output will be returned in $results.
	set supported_archs [apm $MODE -a $filters $I_CLASS \
		$M_LIST_SUPPORTED_ARCHS $execution_host $args]


#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
#	If the error is 'no archs found', tell the user and keep
#	the popup up so they can specify another server
	if {$errno != 0} {
		if !$ignore_error {
			display_subr_errmsg $focus_object $supported_archs
		}

#		Keep OS Release field inactive if we haven't got any
#		support archs to list.  Note, we keep diskless & dataless
#		OS release fields in sync.
		if ![string compare [WGet add.diskless.os_release \
					-choice_string 0] {}] {
			WSet add.diskless.os_release -inactive
		}
		if ![string compare [WGet add.dataless.os_release \
					-choice_string 0] {}] {
			WSet add.dataless.os_release -inactive
		}

		if ![string compare [WGet $focus_object -type] button] {
			WSet $focus_object -callback_err
		}
		WSet $msgwindow -leftfooter {}

		set_all_windows $windows !busy
		return
	}

#	Create new os release choices
	WSet add.diskless.os_release -choice_strings $supported_archs -value 0
	WSet add.dataless.os_release -choice_strings $supported_archs -value 0

#	Activate OS Release and invoke their notifiers.  Note that we
#	keep diskless & dataless OS fields in sync.
	activate_item add.diskless.os_release
	activate_item add.dataless.os_release
	os_release_notify add.diskless.os_release \
		[WGet add.diskless.os_release -value]
	os_release_notify add.dataless.os_release \
		[WGet add.dataless.os_release -value]


#	If new fileserver, add to current list and re-sort.
	set i [lsearch $file_server_choices $execution_host]
	if {$i < 0} {

#		Insert at top of list.
		set file_server_choices \
			[linsert $file_server_choices 0 $execution_host]

#		Find where "Other" menu item option is in the list.
		set i [lsearch $file_server_choices $ADD_OTHER_FILESERVER]

#		Sort the list, without the "Other" option.
		set file_server_choices [lsort \
			[lrange $file_server_choices 0 [incr i -1]]]

#		Append the "Other" option to the list.
		lappend file_server_choices $ADD_OTHER_FILESERVER

#		Apply list to File Server stack item.  Note that we keep
#		diskless & dataless in sync.
		WSet add.diskless.file_server -choice_strings $file_server_choices \
			-value [lsearch $file_server_choices $execution_host]
		WSet add.dataless.file_server -choice_strings $file_server_choices \
			-value [lsearch $file_server_choices $execution_host]
	}

	set fs_file_server $execution_host
	WSet $msgwindow -leftfooter {}
	set_all_windows $windows !busy

}



#################### file.reset_notify ###################
#
#	Notify procedure for the File Server popup Reset button.
#	Restore displayed values from backed up variables.
#
proc file.reset_notify {item} {

	global	fs_externs;	eval $fs_externs

	WSet $item -callback_err
	set_item_value file.server  $fs_file_server
}
