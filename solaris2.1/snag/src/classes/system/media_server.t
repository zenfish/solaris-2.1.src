#
#ident	"@(#)media_server.t	1.10	92/09/08 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Media Server popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Media Server window
set MS_BANNER_LABEL	[concat $TOOL_NAME: Specify Media Server]
set MS_SERVER_LABEL	$ADD_MEDIASERVER_LABEL
set MS_PATH_LABEL	$ADD_MEDIAPATH_LABEL
set MS_DEVICE_LABEL	$ADD_MEDIADEVICE_LABEL
set MS_APPLY_LABEL	{Apply}
set MS_RESET_LABEL	{Reset}

set MS_RETRIEVING_ARCHS	{Checking for supported configurations...}
set MS_NO_FILESERVER	{You have not specified a media server.}
set MS_YES_DO_CD	{Specify device}
set MS_NO_DO_CD		{Cancel}



set MS_BAD_INSTALL_DIR1 \
{The %s `%s' on the %s `%s' is not in the \
proper format, and the %s was unable to retrieve any values for `%s'.  \
This may be due to the %s not being mounted.  \


You can select another %s to try, or you can move to the `%s' \
window that is displayed for the %s `%s', and enter the %s.  When you \
click on the `%s' button in that window, the %s will request the %s \
to mount the %s, and will again attempt to retrieve values for `%s'.\
}


set MS_BAD_INSTALL_DIR2 \
{The %s `%s' on the %s `%s' is not in the \
proper format, and the %s was unable to retrieve any values for `%s'.  \
This may be due to the %s not being mounted.  \


Would you like to specify a %s to mount on the %s `%s'?  If you do, \
a separate window will be displayed and you can enter the %s.  When you \
click on the `%s' button in that window, the %s will request the %s \
to mount the %s, and will again attempt to retrieve values for `%s'.\
}


set MS_NO_SUPPORTED_ARCHS1 \
{No values for `%s' were detected on the %s `%s' on the %s `%s'.  \
This may be due to the %s not being mounted.  \


You can select another %s to try, or you can move to the `%s' \
window that is displayed for the %s `%s', and enter the %s.  When you \
click on the `%s' button in that window, the %s will request the %s \
to mount the %s, and will again attempt to retrieve values for `%s'.\
}


set MS_NO_SUPPORTED_ARCHS2 \
{No values for `%s' were detected on the %s `%s' on the %s `%s'.  \
This may be due to the %s not being mounted.  \


Would you like to specify a %s to mount on the %s `%s'?  If you do, \
a separate window will be displayed and you can enter the %s.  When you \
click on the `%s' button in that window, the %s will request the %s \
to mount the %s, and will again attempt to retrieve values for `%s'.\
}


set MS_ORPHAN \
{Neither the `%s' window or the `%s' window are displayed for enabling \
%s for a host.  Therefore, specifying a %s is not appropriate.\
}

set MS_ADOPT \
{Both the `%s' window and the `%s' window are displayed for enabling \
%s for a host.  Please decide which window you want to update \
with this %s.\
}


########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set ms_popup_created		0
set ms_media_server		{}
set ms_checkflag		1

set MS_NO_WINNER		0
set MS_ADD_WINNER		1
set MS_RI_WINNER		2

set ms_externs \
{global MS_SERVER_LABEL		MS_BANNER_LABEL \
	MS_PATH_LABEL		MS_DEVICE_LABEL \
	MS_APPLY_LABEL		MS_RESET_LABEL \
	MS_NO_FILESERVER 	MS_RETRIEVING_ARCHS \
	MS_NO_WINNER		MS_ADD_WINNER \
	MS_RI_WINNER		MS_ORPHAN \
	MS_ADOPT		MS_YES_DO_CD \
	MS_NO_DO_CD		MS_BAD_INSTALL_DIR1 \
	MS_BAD_INSTALL_DIR2	MS_NO_SUPPORTED_ARCHS1 \
	MS_NO_SUPPORTED_ARCHS2	\
	\
	ms_media_server		ms_popup_created \
	ms_checkflag		\
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### media_server_notify ###################
#
#	Notify proc for specifying a media server, normally
#	called for a standalone or dataless client.
#
#	This routine can be called without direct user manipulation
#	of the `Media Server' field - eg., during automatic loading
#	of the first instance of the Add popup window.
#
#	Automatic loading is "signaled" when argument `value' is -1.
#	This means to disable the interactive prompting - ie., don't
#	let the popup become visible.
#
proc media_server_notify {item value} {

	global ms_externs;	eval $ms_externs
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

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
	if {$ms_popup_created && \
	    [WGet media_server_popup -visible]} {
		WSet media.server -value $default_server
		WSet media.apply -callback media.apply_notify
		set ms_media_server [WGet media.server -value]
		return
	}

	set_all_windows $windows busy
	create_media_server_popup
	WSet media.server -value $default_server
	WSet media.apply -callback media.apply_notify
	set ms_media_server [WGet media.server -value]
	if !$autoflag {
		WSet media_server_popup -visible
	}
	WSet add.dataless.media_server $value
	WSet add.diskfull.media_server $value
	set_all_windows $windows !busy
}




#################### create_media_server_popup ###################
#
#	Create the Media Server specification popup
#
proc create_media_server_popup {} {

	global add_externs;	eval $add_externs
	global ns_externs;	eval $ns_externs
	global ms_externs;	eval $ms_externs
	global global_externs;	eval $global_externs

#	Check to see if the media_server_popup was already created.
	if $ms_popup_created {
		return
	}


#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the popup is set to vertical orientation
	WCreate popup -id media_server_popup -owner frame -vertical \
		-help [help media_server_popup] -footer_on \
		-label $MS_BANNER_LABEL

	lappend windows media_server_popup
	anchor_footers

	set left_margin 1
	set top_margin 1
	WCreate text -id media.server -owner media_server_popup \
		-x [WCol media_server_popup $left_margin] \
		-y [WRow media_server_popup $top_margin] \
		-display $MAXTXTLEN -store 64 \
		-help [help media.server] \
		-label $MS_SERVER_LABEL

	WCreate button -id media.apply \
		-y [expr {[WGet media.server -y] + [WRow media_server_popup 3]}] \
		-owner media_server_popup \
		-callback media.apply_notify \
		-help [help media.apply] \
		-label $MS_APPLY_LABEL

	WSet media_server_popup -horizontal

	WCreate button -id media.reset \
		-owner media_server_popup \
		-label $MS_RESET_LABEL \
		-callback media.reset_notify \
		-help [help media.reset]

#	Tight fit window boundaries around all items.
	WSet media_server_popup -fit_width -fit_height

#	Center the action buttons within the window.
	center_2buttons media_server_popup media.apply media.reset

	set ms_popup_created 1
}




#################### media.apply_notify ###################
#
# 	Notify proc for the apply button in the Media Server popup.
#
#	Note that the same Media Server popup is used when adding
#	remote install privileges to an existing host, except we change 
#	the callback for the Media Server
#	popup depending on the context in which it popped up.
#	(See the procedures `priv.media_server_notify' and
#	`media_server_notify' and `who_gets_media_server').
#
#	This routine can be called without direct user clicking
#	of the `Apply' button - eg., during automatic loading
#	of the first instance of the Add popup window.
#
proc media.apply_notify {item} {

	global add_externs;	eval $add_externs;
	global priv_externs;	eval $priv_externs;
	global ms_externs;	eval $ms_externs;
	global cd_externs;	eval $cd_externs;
	global global_externs;	eval $global_externs;

	set_all_windows $windows busy

#	Determine what window in which to place footer messages.
#	Normally, this is popup itself during interactive input.
#	However, during automatic loading, the popup will not be
#	visible, in which we just use the base window.
	if [WGet media_server_popup -visible] {
		set msgwindow media_server_popup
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
	set execution_host [WGet media.server -value]

	if ![string compare $execution_host {}] {
		display_errmsg $focus_object $MS_NO_FILESERVER
		if ![string compare [WGet $focus_object -type] button] {
			WSet $focus_object -callback_err
		}
		WSet $msgwindow -leftfooter {}

		set_all_windows $windows !busy
		return
	}

#	If the CD Device popup is visible, set it's server to be the
#	same as the media server popup
	if {$cd_popup_created && [WGet cd_popup -visible]} {
		WSet cd.server -value [WGet media.server -value]
	}

#	Check to see which window should really accept the
#	specified media server.
	if $ms_checkflag {
		set i [who_gets_media_server \
			[string trimleft $ADD_BANNER_LABEL $TOOL_NAME:] \
			[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
			$focus_object]

		if {$i == $MS_NO_WINNER} {
			set_all_windows $windows !busy 
			return
		}

		if {$i == $MS_RI_WINNER} {

#			The Add Host window wins, so call the notifier.
#			Make sure to disable the check flag so the called
#			notifier does not attempt to do the same check.
#			Then enable the check when the call returns.

			set ms_checkflag 0
			priv_media.apply_notify $focus_object
			set ms_checkflag 1

			set_all_windows $windows !busy
			return
		}
	}

	set client_type [lindex $ADD_CLIENT_CHOICES \
				[WGet add.client_type -value]]

	WSet $msgwindow -leftfooter $MS_RETRIEVING_ARCHS

	set supported_archs [get_server_archs $execution_host $focus_object]

	if ![llength $supported_archs] {

#		Keep OS Release field inactive if we haven't got any
#		supported archs to list.
		if ![string compare [WGet add.diskfull.os_release -choice_string 0] {}] {
			WSet add.diskfull.os_release -inactive
		}

		if ![string compare [WGet $focus_object -type] button] {
			WSet $focus_object -callback_err
		}
		WSet $msgwindow -leftfooter {}

		set_all_windows $windows !busy
		return
	}

#	Create new os release choices
	WSet add.diskfull.os_release -choice_strings $supported_archs

#	Activate OS Release and invoke it's notifier.
	activate_item add.diskfull.os_release
	if ![string compare $client_type $ADD_DISKFULL] {
		set i 0
		foreach arch $supported_archs {
			if ![is_4.x $arch] {
				set i [lsearch $supported_archs $arch]
				break;
			}
		}
		os_release_notify add.diskfull.os_release $i
	}

##### Need to verify supported archs against those of the file server
##### for dataless.  If no match, put up error.
###	TBD


#	If new mediaserver, add to current list and re-sort.
	set i [lsearch $media_server_choices $execution_host]
	if {$i < 0} {

#		Insert at top of list.
		set media_server_choices \
			[linsert $media_server_choices 0 $execution_host]

#		Find where "Other" menu item option is in the list.
		set i [lsearch $media_server_choices $ADD_OTHER_FILESERVER]

#		Sort the list, without the "Other" option.
		set media_server_choices [lsort \
			[lrange $media_server_choices 0 [incr i -1]]]

#		Append the "Other" option to the list.
		lappend media_server_choices $ADD_OTHER_FILESERVER

#		Apply list to Media Server stack item.  Note that we keep
#		diskfull & dataless in sync.
		WSet add.dataless.media_server -choice_strings $media_server_choices \
			-value [lsearch $media_server_choices $execution_host]
		WSet add.diskfull.media_server -choice_strings $media_server_choices \
			-value [lsearch $media_server_choices $execution_host]
	}

	if ![string compare $client_type $ADD_DISKFULL] {
		set add_diskfull_current_os_release \
			[WGet add.diskfull.os_release -value]
	}
	set ms_media_server $execution_host
	WSet $msgwindow -leftfooter {}
	set_all_windows $windows !busy

}



#################### media.reset_notify ###################
#
#	Notify procedure for the Media Server popup Reset button.
#	Restore displayed values from backed up variables.
#
proc media.reset_notify {item} {

	global	ms_externs;	eval $ms_externs

	WSet $item -callback_err
	set_item_value media.server  $ms_media_server
}




#################### get_server_archs ###################
#
#	Utility to retrieve the list of supported architectures
#	from a specified media server.  The function returns
#	the list.
#
proc get_server_archs {server focus_object} {

	global method_externs;	eval $method_externs
	global add_externs;	eval $add_externs
	global ms_externs;	eval $ms_externs
	global global_externs;	eval $global_externs
	global cd_externs;	eval $cd_externs

#	*** Set input parameters for method ***
	set args {}

#	INSTALL flag
	set args [concat $args $P_CLIENTFLAG=$V_INSTALL]

#	PATHNAME
	set args [concat $args $P_DIRPATH=$DEFAULT_INSTALLPATH]

#	Filter out values for specified parameters
	set filters [concat $P_INST_ARCH $P_IMP_ARCH \
		$P_OS_PROD $P_OS_VERSION]


#	Run the method.  All output will be returned in $results.
	set results [apm $MODE -a $filters $I_CLASS \
		$M_LIST_SUPPORTED_ARCHS $server $args]


#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
#
#	If the error is 'no archs found' or `cannot find required
#	directory', then ask the user if he/she would like to mount
#	the CD on the media server.  If so, display the popup
#	for specifying the CD device path.


#	If archs received, return them to the caller
	if {$errno == 0} { return $results }

#	If error reporting should be ignored, then return immediately.
	if $ignore_error { return {} }

#	If invalid install hierarchy
	if {$errno == 1 || $errno == 7} {
		if {$cd_popup_created && [WGet cd_popup -visible]} {
			set msg [format $MS_BAD_INSTALL_DIR1 \
				[string trimright $ADD_MEDIAPATH_LABEL ":"] \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				$server \
				$TOOL_NAME \
				[string trimright $ADD_OS_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				[string trimleft $CD_BANNER_LABEL $TOOL_NAME:] \
				[string trimright $ADD_MEDIAPATH_LABEL ":"] \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				$CD_APPLY_LABEL \
				$TOOL_NAME \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_OS_LABEL ":"] \
			]
			display_errmsg $focus_object $msg

			return {}
		} else {
			set msg [format $MS_BAD_INSTALL_DIR2 \
				[string trimright $ADD_MEDIAPATH_LABEL ":"] \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				$server \
				$TOOL_NAME \
				[string trimright $ADD_OS_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_MEDIAPATH_LABEL ":"] \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				$CD_APPLY_LABEL \
				$TOOL_NAME \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_OS_LABEL ":"] \
			]

			if [WCreate notice -owner [WGet $focus_object -owner] \
				-button_yes $MS_YES_DO_CD \
				-button_no  $MS_NO_DO_CD \
				-message_strings [lines [exec fmt << $msg] ]] {

				display_cd_popup
			}
			return {}
		}
	}

#	If no supported archs found in valid install hierarchy
	if {$errno == 16} {
		if {$cd_popup_created && [WGet cd_popup -visible]} {
			set msg [format $MS_NO_SUPPORTED_ARCHS1 \
				[string trimright $ADD_OS_LABEL ":"] \
				[string trimright $ADD_MEDIAPATH_LABEL ":"] \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				$server \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimleft $ADD_MEDIASERVER_LABEL ":"] \
				[string trimleft $CD_BANNER_LABEL $TOOL_NAME:] \
				[string trimleft $ADD_MEDIAPATH_LABEL ":" \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				$CD_APPLY_LABEL \
				$TOOL_NAME \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_OS_LABEL ":"] \
			]
			display_errmsg $focus_object $msg

			return {}
		} else {
			set msg [format $MS_NO_SUPPORTED_ARCHS2 \
				[string trimright $ADD_OS_LABEL ":"] \
				[string trimright $ADD_MEDIAPATH_LABEL ":"] \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				$server \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimleft $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimleft $ADD_MEDIAPATH_LABEL ":" \
				$DEFAULT_INSTALLPATH \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				$CD_APPLY_LABEL \
				$TOOL_NAME \
				[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				[string trimright $ADD_MEDIADEVICE_LABEL ":"] \
				[string trimright $ADD_OS_LABEL ":"] \
			]
			if [WCreate notice -owner [WGet $focus_object -owner] \
				-button_yes $MS_YES_DO_CD \
				-button_no  $MS_NO_DO_CD \
				-message_strings [lines [exec fmt << $msg] ]] {

				display_cd_popup
			}
			return {}
		}
	}

#	Fatal error, report it and return
	display_subr_errmsg $focus_object $results
	return {}
}




#################### who_gets_media_server ###################
#
#	WARNING!!!  This routine is not for the faint-of-heart.
#	Before changing it, you must have a thorough understanding
#	of the context in which it is called.
#
#	Because the Media Server popup is shared by the Add Host
#	and Remote Install windows, the callback for the apply button
#	in the Media Server popup dynamically changes, based on the
#	window that requested the Media Server popup.  That is, the
#	window that wants to specify a media server "registers" its
#	callback - the last one to do so claims ownership of the Media
#	Server popup.
#
#	However, there are times, like when the Media Server popup is
#	pinned and the visibility state of the Add Host and/or Remote 
#	Install windows are changing dynamically or when the
#	Remote Install Enable/Disable options for the Add window changes
#	based on user actions, that the registered callback is not
#	appropriate to the current display.  So we have to try to
#	intelligently determine which window should really own the
#	Media Server popup window.  If it's a tossup, then we ask
#	ask the user.
#
#	This routine will always be called by the registered callback,
#	and will return a value indicative of which window should be
#	updated with the new media server.  It is the responsibility
#	of the caller to check the return value and ensure that the
#	"right" callback is executed for the winning window.
#
#	Return values are:
#		MS_NO_WINNER	- caller decides who wins
#		MS_ADD_WINNER	- Add Host window wins
#		MS_RI_WINNER	- Remote Install window wins
#
proc who_gets_media_server {default alternate focus_object} {

	global add_externs;	eval $add_externs
	global priv_externs;	eval $priv_externs
	global ms_externs;	eval $ms_externs
	global global_externs;	eval $global_externs

	set addflg 0;  set privflg 0
	set orphan_msg [format $MS_ORPHAN \
		$default \
		$alternate \
		[string trimright $ADD_INSTALL_REMOTE_LABEL ":"] \
		[string trimright $ADD_MEDIASERVER_LABEL ":"] \
	]

#	Check if neither window has been created.  This should
#	never be the case by the time this routine is called, since
#	you had to have at least one of the windows created in order
#	to hit the Media Server popup Apply button in the 1st place.
	if {!$add_popup_created && !$priv_popup_created} { return $MS_NO_WINNER }

#	If only the Add Host window was created, it wins.
	if {$add_popup_created && !$priv_popup_created} { return $MS_ADD_WINNER }


#	If only the Remote Install window was created, it wins.
	if {!$add_popup_created && $priv_popup_created} { return $MS_RI_WINNER }


#	*** At this point, both windows were created.  Check to 
#	*** see which ones are visible and which are prepared to 
#	*** accept a new media server.

#	Add Host window can accept if not adding a diskless client,
#	and Remote Install option is set to Enable.  Note that if
#	the focus object is the Remote Install option, then that means
#	the user was selected the Enable option in the Add window.  By
#	default this rules out the Remote Install window from contention,
#	and we declare the Add window the automatic winner.

	if [WGet add_popup -visible] {
		set client_type [lindex $ADD_CLIENT_CHOICES \
				[WGet add.client_type -value]]
		if ![string compare $client_type $ADD_DATALESS] {
			incr addflg
			set item add.dataless.install_remote
		}
		if ![string compare $client_type $ADD_DISKFULL] {
			incr addflg
			set item add.diskfull.install_remote
		}
		if $addflg {
			set install_choice [lindex $ADD_REMOTE_CHOICES \
				[WGet $item -value]]
			if ![string compare $install_choice $ADD_REMOTE_NO] {
				set addflg 0
			}
		}

		if {$addflg && ![string compare $item $focus_object]} {
			return $MS_ADD_WINNER
		}
	}


#	Remote Install window can accept if it's visible or it will soon be
#	visible via the priv_accepting flag.  Note that if priv_accepting
#	is set, then that means that the window is just about to be
#	displayed via direct user action.  By default, this rules out
#	the Add window from contention, and we declare the Remote Install
#	window the automatic winner.

	if $priv_accepting { return $MS_RI_WINNER }
	if [WGet priv_popup -visible] {
		incr privflg
	}




#	Check if Add Host window wins.
	if {$addflg && !$privflg} { return $MS_ADD_WINNER }

#	Check if Remote Install window wins.
	if {!$addflg && $privflg} { return $MS_RI_WINNER }

#	If neither window is prepared to accept, inform user,
#	but NOT during automatic loading of either window.  This
#	can be determined via the `input_focus', which indicates
#	whether the calling function was invoked directly by user
#	action upon the default widget to thich the caller is attached,
#	or by some other widget.
	if {!$addflg && !$privflg} {
		if ![string compare $focus_object $input_focus] {
			return $MS_NO_WINNER
		}
		display_errmsg $focus_object $orphan_msg

		WSet $focus_object -callback_err
		return $MS_NO_WINNER
	}

#	It's a tie.  Ask user to decide.  Note that we make the default 
#	be what the caller thinks the default should be.  This is usually
#	the window that last requested to specify a Media Server.
	set msg [format $MS_ADOPT \
		$default \
		$alternate \
		[string trimright $ADD_INSTALL_REMOTE_LABEL ":"] \
		[string trimright $ADD_MEDIASERVER_LABEL ":"] \
	]
	set i [WCreate notice -owner [WGet $focus_object -owner] \
		-button_yes $default \
		-button_no $alternate \
		-message_strings [lines [exec fmt << $msg]]]

	if {$i && ![string compare $default \
		[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:]]} {
		return $MS_RI_WINNER
	}
	if {$i && ![string compare $default \
		[string trimleft $ADD_BANNER_LABEL $TOOL_NAME:]]} {
		return $MS_ADD_WINNER
	}
	if {!$i && ![string compare $alternate \
		[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:]]} {
		return $MS_RI_WINNER
	}
	if {!$i && ![string compare $alternate \
		[string trimleft $ADD_BANNER_LABEL $TOOL_NAME:]]} {
		return $MS_ADD_WINNER
	}
	return $MS_NO_WINNER

}
