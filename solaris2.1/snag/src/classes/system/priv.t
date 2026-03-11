#
#ident	"@(#)priv.t	1.21	92/10/06 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Add Remote Install Privileges popup.
# Make sure this file is `sourced' AFTER add.t


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Add Host window
set PRIV_BANNER_LABEL		[concat $TOOL_NAME: Remote Install]
set PRIV_APPLY_LABEL		{Apply}
set PRIV_RESET_LABEL		{Reset}
set PRIV_HELP_LABEL		{Help...}
set PRIV_MEDIASERVER_LABEL	$ADD_MEDIASERVER_LABEL
set PRIV_MEDIAPATH_LABEL	$ADD_MEDIAPATH_LABEL
set PRIV_MEDIADEVICE_LABEL	$ADD_MEDIADEVICE_LABEL
set PRIV_OS_LABEL		$ADD_OS_LABEL
set PRIV_SYSNAME_LABEL		$ADD_SYSNAME_LABEL
set PRIV_ETHER_LABEL		$ADD_ETHER_LABEL
set PRIV_OTHER_MEDIASERVER	$ADD_OTHER_MEDIASERVER
set PRIV_DISKLESS		$ADD_DISKLESS
set PRIV_DATALESS		$ADD_DATALESS
set PRIV_DISKFULL		$ADD_DISKFULL
set PRIV_WAIT			{Adding privileges, please wait...}
set PRIV_FAILED			{Addition of privileges failed.}
set PRIV_SUCCEEDED		{Addition of privileges succeeded.}

set PRIV_ALREADY_ENABLED \
{Host `%s' already has %s capabilities.\
}

set PRIV_CANT_ADD_NIS \
{Sorry, the %s program only runs on Solaris 2.x and \
cannot make updates to the %s maps for the %s domain.  \
}

set PRIV_UNKNOWN_CLIENT_TYPE \
{Sorry, the %s is unable edit the %s capabilities for the host `%s' \
because it does not recognize the client type of `%s'.  \
Editting %s can only be done for client types of `%s' and `%s'.\
}


set PRIV_NOT_DISKLESS \
{Sorry, the %s is unable to edit the %s capabilities for the host `%s' \
because it is a %s client.  \
Editting %s can only be done for client types of `%s' and `%s'.\
}

set PRIV_NO_ETHER \
{You did not specify a value for `%s'.}

set PRIV_NO_OS \
{You did not select a value for `%s'.  Please select a %s that \
returns values for `%s'.\
}

set PRIV_MISSING_MEDIASERVER	$ADD_MISSING_MEDIASERVER

########### END OF CONSTANT SECTION ######################


######### INITIALIZE GLOBAL VARIABLES #############

# A string containing what is *usually* the maximum number of
# characters for the `OS Release' field.  Pad as necessary.
set PRIV_MAX_OSRELEASE		$ADD_MAX_OSRELEASE

set PRIV_CLIENT_TOKENS		$ADD_CLIENT_TOKENS

set priv_popup_created		0
set priv_accepting		0
set priv_items			{}
set priv_ipaddr			{}

# Initial values each time the Remote Install window is exposed.  Used
# to backup values when the Reset button is hit.
set priv_hostname		{}
set priv_ether			{}
set priv_os_release		0
set priv_media_server		0


set priv_server_choices		[concat \
	[exec uname -n] \
	[list $PRIV_OTHER_MEDIASERVER] \
]

# External declarations for Add Remote Install Privileges functionality,
set priv_externs \
{global	PRIV_BANNER_LABEL	PRIV_APPLY_LABEL \
	PRIV_RESET_LABEL	PRIV_HELP_LABEL \
	PRIV_NO_ETHER \
	PRIV_MEDIASERVER_LABEL	PRIV_MEDIAPATH_LABEL \
	PRIV_MEDIADEVICE_LABEL	PRIV_OS_LABEL \
	PRIV_ETHER_LABEL	PRIV_OTHER_MEDIASERVER \
	PRIV_WAIT		PRIV_FAILED \
	PRIV_SUCCEEDED		PRIV_CANT_ADD_NIS \
	PRIV_DISKLESS		PRIV_DATALESS \
	PRIV_DISKFULL		PRIV_UNKNOWN_CLIENT_TYPE \
	PRIV_NOT_DISKLESS	PRIV_NO_OS \
	PRIV_MAX_OSRELEASE	PRIV_ALREADY_ENABLED \
	PRIV_SYSNAME_LABEL	PRIV_CLIENT_TOKENS \
	PRIV_MISSING_MEDIASERVER \
	\
	DEFAULT_PRIV		\
	\
	priv_popup_created	priv_items \
	priv_ether		priv_os_release \
	priv_media_server	priv_ipaddr \
	priv_server_choices	priv_hostname \
	priv_accepting
}
########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### priv_notify ###################
#
#	Notify proc for Enabling/Disabling remote install
#	privileges for an existing host.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu.
#
proc priv_notify {item} {

	global priv_externs;	eval $priv_externs
	global global_externs;	eval $global_externs
	global ns_externs;	eval $ns_externs
	global method_externs;	eval $method_externs
	global view_externs;	eval $view_externs
	global main_externs;	eval $main_externs

	WSet frame -leftfooter {}
	set_all_windows $windows busy

#	Set this to the ID of the button associated with this notifier.
#	This is used only as a focus for Notices in cases where other
#	notify procs for panel items are invoked directly from procedures
#	called by this notify proc.
	set focus_object edit_button


#	Check for NIS - we can't support modifications to NIS.
	set name_service_token [lindex $NS_TOKENS $ns_name_service]
	set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_name_service] \
						-value]
	if ![string compare $name_service_token $V_NIS] {
		set msg [format $PRIV_CANT_ADD_NIS \
			$TOOL_NAME \
			$NIS \
			$domain \
		]
		display_errmsg $focus_object $msg

		WSet $focus_object -callback_err
		set_all_windows $windows !busy
		return
	}


#	If we already have the information for the selected host in the
#	cache, then use it.  Otherwise, retrieve the info.
	if ![string compare $selection(syslist) [row_value $host_cache $P_HOSTNAME]] {
		set viewhost $host_cache
	} else {
		set viewhost [get_host $selection(syslist) $focus_object]
		if {$errno != 0} {
			WSet frame -leftfooter $VIEW_FAILED
			set_all_windows $windows !busy
			return
		}
	}

#	Create the Remote Install popup
	create_priv_popup

#	HOSTNAME
	set priv_hostname [row_value $viewhost $P_HOSTNAME]
	set_item_value priv.hostname $priv_hostname

#	MEDIA SERVER - If host already has a remote install privileges,
#	we can't change it or delete it.
	set arg [check [row_value $viewhost $P_INSTALL_HOST]]
	if [llength $arg] {
		set msg [format $PRIV_ALREADY_ENABLED \
			$priv_hostname \
			[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
		]
		display_errmsg $focus_object $msg

		set_all_windows $windows !busy
		return
	}
	activate_item priv.media_server

#	IP ADDRESS
	set priv_ipaddr [row_value $viewhost $P_IPADDR]

#	CLIENT TYPE
#	If we don't recognize it, then default to diskfull.
	set arg [row_value $viewhost $P_CLIENTTYPE]
	if {[lsearch $PRIV_CLIENT_TOKENS $arg] == -1} {
		set arg $V_DISKFULL
	}
	if ![llength $arg] {
#		Can't do remote install for unrecognized client types.
		set msg [format $PRIV_UNKNOWN_CLIENT_TYPE \
			$TOOL_NAME \
			[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
			$selection(syslist) \
			$arg \
			[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
			$PRIV_DISKFULL \
			$PRIV_DATALESS \
		]
		display_errmsg $focus_object $msg

		WSet frame -leftfooter $PRIV_FAILED
		set_all_windows $windows !busy
		return

	} else {

#		Can't do remote install for diskless clients
		if ![string compare $arg $V_DISKLESS] {
			set msg [format $PRIV_NOT_DISKLESS \
				$TOOL_NAME \
				[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
				$selection(syslist) \
				$PRIV_DISKLESS \
				[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
				$PRIV_DISKFULL \
				$PRIV_DATALESS \
			]
			display_errmsg $focus_object $msg

			WSet frame -leftfooter $PRIV_FAILED
			set_all_windows $windows !busy
			return
		}
	}

#	ETHERNET ADDRESS
	set arg [row_value $viewhost $P_ETHERADDR]
	if [llength $arg] {
		WSet priv.ether -read_only -!underlined -value $arg
	} else {
		WSet priv.ether -read_write -underlined -value {}
	}


#	Call Remote Install notifier for automatic loading of OS Releases
#	supported by the media server.  Need to set the input focus for
#	notices in case of errors along the way.

#	If we don't have a list of OS releases for the default
#	media server, then attempt to generate them.  Otherwise,
#	we just use what we already have.  Note, we "signal"
#	this automatic loading by calling the Media Server notifier
#	with a value of -1.
	set input_focus $focus_object
	if ![WGet priv.os_release -active] {
		set priv_accepting 1
		priv.media_server_notify priv.media_server -1
		set ignore_error 1
		priv_media.apply_notify media.apply
		set ignore_error 0
		set priv_accepting 0
	} else {
		activate_item priv.os_release
		activate_item priv.media_server
	}
	set input_focus {}


	backup_priv_popup
	WSet priv_popup -visible
	set_all_windows $windows !busy

}




#################### priv_notify ################### 
#
#	Procedure to create the Remote Install popup
#
proc create_priv_popup {} {

	global priv_externs;	eval $priv_externs
	global global_externs;	eval $global_externs

#	Check to see if the popup was already created.
	if $priv_popup_created {
		return
	}


	WCreate popup -id priv_popup -owner frame -vertical \
		-help [help priv_popup] -footer_on \
		-label $PRIV_BANNER_LABEL

	lappend windows priv_popup
	anchor_footers

	WCreate text -id priv.hostname -owner priv_popup -display 24 \
		-y [WRow priv_popup 1] -store 64 -read_only -!underlined \
		-help [help priv.hostname] -label $PRIV_SYSNAME_LABEL

	WCreate text -id priv.ether -owner priv_popup -display 17 -store 17 \
		-help [help priv.ether] -label $PRIV_ETHER_LABEL

	WCreate stack -id priv.media_server -owner priv_popup \
		-help [help priv.media_server] \
		-callback priv.media_server_notify \
		-choice_strings $priv_server_choices \
		-label $PRIV_MEDIASERVER_LABEL

	WCreate stack -id priv.os_release -owner priv_popup \
		-inactive \
		-label $PRIV_OS_LABEL -help [help priv.os_release]

#	Must be set to the ID of the last created item above.
	set last_item priv.os_release

	WCreate button -id priv.apply -owner priv_popup \
		-y [expr {[WGet $last_item -y] + [WRow priv_popup 3]}] \
		-callback priv.apply_notify \
		-help [help priv.apply] \
		-label $PRIV_APPLY_LABEL

	WSet priv_popup -horizontal

	WCreate button -id priv.reset -owner priv_popup \
		-label $PRIV_RESET_LABEL -callback priv.reset_notify \
		-help [help priv.reset]

	WCreate button -id priv.help -owner priv_popup \
		-label $PRIV_HELP_LABEL -callback priv.help_notify \
		-help [help help_button]

	WSet priv_popup -vertical

	set priv_items [concat \
		priv.hostname		priv.media_server \
		priv.os_release		priv.ether \
	]

	lalign_panel_items priv_popup $priv_items

	WSet priv_popup -fit_width -fit_height


#	Now adjust window width to ensure that the *largest* (at least the
#	most common) OS Release can be selected and the entire value will
#	fit within the window.  There's no way to guarantee all possible
#	OS's will fit, so we can make an intelligent guess, which includes
#	any padding for good measure.

	set min_width [WGet priv.ether -value_x]
	set min_width [expr {$min_width + [WCol priv_popup \
			[string length $PRIV_MAX_OSRELEASE]]}]
	WSet priv_popup -width [MAX $min_width [WGet priv_popup -width]]


#	Center the action buttons.
	center_3buttons priv_popup priv.apply priv.reset priv.help

	set priv_popup_created 1
}




#################### backup_priv_popup ###################
#
#	Procedure to backup values for the Remote Install window, so
#	they can easily be reset upon click on the "Reset" button.
#
proc backup_priv_popup {} {

	global priv_externs;	eval $priv_externs

	set priv_ether		[WGet priv.ether	-value]
	set priv_os_release	[WGet priv.os_release	-value]
	set priv_media_server	[WGet priv.media_server	-value]
}




#################### priv.help_notify ###################
#
#	Notify proc for Help button on Remote Install panel
#
proc priv.help_notify {item} {
	helpopen $item {system.hh:1 #hostmgr.rmtinstall}
	return
}



#################### priv.reset_notify ###################
#
#	Notify procedure for Remote Install window `Reset' button.
#
proc priv.reset_notify {item} {

	global priv_externs;	eval $priv_externs
	global global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet $item -callback_err

	set_item_value priv.ether	   $priv_ether
	set_item_value priv.os_release	   $priv_os_release
	set_item_value priv.media_server   $priv_media_server

	set_all_windows $windows !busy
}




#################### priv.media_server_notify ###################
#
#	Notify proc for specifying a media server for an existing host,
#	normally called for a standalone or dataless client.
#
#	This routine can be called without direct user manipulation
#	of the `Media Server' field - eg., during automatic loading
#	of the first instance of the Remote Install popup window.
#
#	Automatic loading is "signaled" when argument `value' is -1.
#	This means to disable the interactive prompting - ie., don't
#	let the popup become visible.
#
proc priv.media_server_notify {item value} {
	global priv_externs;	eval $priv_externs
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
	if ![string compare $default_server $PRIV_OTHER_MEDIASERVER] {
		set default_server {}
	}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$ms_popup_created && \
	    [WGet media_server_popup -visible]} {
		WSet media.server -value $default_server
		WSet media.apply -callback priv_media.apply_notify
		set ms_media_server [WGet media.server -value]
		return
	}

	set_all_windows $windows busy
	create_media_server_popup
	WSet media.server -value $default_server
	WSet media.apply -callback priv_media.apply_notify
	set ms_media_server [WGet media.server -value]
	if !$autoflag {
		WSet media_server_popup -visible
	}
	WSet priv.media_server $value
	set_all_windows $windows !busy
}




#################### priv_media.apply_notify ###################
#
# 	Notify proc for the apply button in the Media Server popup,
#	when adding Remote Install privileges to an existing system.
#
#	Note that the same Media Server popup is used when adding
#	a host, except we change the callback for the Media Server
#	popup depending on the context in which it popped up.
#	(See the procedures `priv.media_server_notify' and
#	`media_server_notify' and `who_gets_media_server').
#
#	This routine can be called without direct user clicking
#	of the `Apply' button - eg., during automatic loading
#	of the first instance of the Add popup window.
#
proc priv_media.apply_notify {item} {

	global ms_externs;	eval $ms_externs;
	global cd_externs;	eval $cd_externs;
	global priv_externs;	eval $priv_externs;
	global add_externs;	eval $add_externs;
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
			[string trimleft $PRIV_BANNER_LABEL $TOOL_NAME:] \
			[string trimleft $ADD_BANNER_LABEL $TOOL_NAME:] \
			$focus_object]

		if {$i == $MS_NO_WINNER} {
			set_all_windows $windows !busy
			return
		}

		if {$i == $MS_ADD_WINNER} {

#			The Add Host window wins, so call the notifier.
#			Make sure to disable the check flag so the called
#			notifier does not attempt to do the same check.
#			Then enable the check when the call returns.

			set ms_checkflag 0
			media.apply_notify $focus_object
			set ms_checkflag 1

			set_all_windows $windows !busy
			return
		}
	}

	WSet $msgwindow -leftfooter $MS_RETRIEVING_ARCHS

	set supported_archs [get_server_archs $execution_host $focus_object]

	if {$errno != 0} {
		if ![string compare [WGet priv.os_release -choice_string 0] {}] {
			deactivate_item priv.os_release
		}
		if ![string compare [WGet $focus_object -type] button] {
			WSet $focus_object -callback_err
		}
		WSet $msgwindow -leftfooter {}
		set_all_windows $windows !busy
		return
	}

#	Filter out anything that's 4.x-related
	set archs {}
	foreach arch $supported_archs {
		if ![is_4.x $arch] {
			set archs [concat $archs [list $arch]]
		}
	}

#	Create new os release choices, but if we don't have any, inactivate'em.
	WSet priv.os_release -choice_strings $archs
	if ![string compare [WGet priv.os_release -choice_string 0] {}] {
		deactivate_item priv.os_release
	} else {
		activate_item priv.os_release
		activate_item priv.media_server
	}

#	If new mediaserver, add to current list and re-sort.
	set i [lsearch $priv_server_choices $execution_host]
	if {$i < 0} {

#		Insert at top of list.
		set priv_server_choices \
			[linsert $priv_server_choices 0 $execution_host]

#		Find where "Other" menu item option is in the list.
		set i [lsearch $priv_server_choices $PRIV_OTHER_MEDIASERVER]

#		Sort the list, without the "Other" option.
		set priv_server_choices [lsort \
			[lrange $priv_server_choices 0 [incr i -1]]]

#		Append the "Other" option to the list.
		lappend priv_server_choices $PRIV_OTHER_MEDIASERVER

#		Apply list to Media Server stack item.
		WSet priv.media_server -choice_strings $priv_server_choices \
			-value [lsearch $priv_server_choices $execution_host]
	}

	set ms_media_server $execution_host
	WSet $msgwindow -leftfooter {}
	set_all_windows $windows !busy
}




#################### priv.apply_notify ###################
#
#	Notify proc for the Remote Install popup apply button
#
proc priv.apply_notify {item} {

	global ns_externs;	eval $ns_externs
	global add_externs;	eval $add_externs
	global priv_externs;	eval $priv_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs


	set_all_windows $windows busy
	WSet frame -leftfooter $PRIV_WAIT


#	Set some local variables so we don't have to recompute every time,
#	and it'll help to keep the code a little cleaner.

	set name_service_token [lindex $NS_TOKENS $ns_name_service]
	set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_name_service] \
						-value]


#	Check for NIS - we can't support modifications to NIS.
	if ![string compare $name_service_token $V_NIS] {
		set msg [format $PRIV_CANT_ADD_NIS \
			$TOOL_NAME \
			$NIS \
			$domain \
		]
		display_errmsg $item $msg

		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}


#	*** Set up method input parameters ***

#	Always request to execute method locally.  
	set execution_host $LOCALHOST

#	NAMING SERVICE
	set args [concat $P_NAMESERVICE=$name_service_token]

#	DOMAIN NAME (if not UFS)
	if [string compare $V_UFS $name_service_token] {
		set args [concat $args $P_DOMAIN=$domain]
	} else {
		set args [concat $args $P_DB_HOSTNAME=$domain]
	}

#	HOSTNAME
	set args [concat $args $P_HOSTNAME=$priv_hostname]

#	IP ADDRESS
	set args [concat $args $P_IPADDR=$priv_ipaddr]

#	ETHERNET ADDRESS
	set args [concat $args $P_ETHERADDR=[WGet priv.ether -value]]
	if ![string compare [WGet priv.ether -value] {}] {
		set msg [format $PRIV_NO_ETHER \
			[string trimright $PRIV_ETHER_LABEL ":"] \
		]
		display_errmsg $item $msg

		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}

	if [WGet priv.os_release -inactive] {
		set msg [format $PRIV_NO_OS \
			[string trimright $PRIV_OS_LABEL ":"] \
			[string trimright $PRIV_MEDIASERVER_LABEL ":"] \
			[string trimright $PRIV_OS_LABEL ":"] \
		]
		display_errmsg $item $msg

		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}

	set os_info [WGet priv.os_release -choice_string \
			[WGet priv.os_release -value]]

#	CPU_TYPE
	set args [concat $args $P_CPU_TYPE=[lindex $os_info 0]]

#	ARCHITECTURE TYPE
	set args [concat $args $P_ARCH_TYPE=[lindex $os_info 1]]

#	OS NAME & VERSION
	set args [concat $args $P_OS_NAME=[lindex $os_info 2]]
	set args [concat $args $P_OS_VERSION=[lindex $os_info 3]]

#	INSTALL_HOST
	set install_host [WGet priv.media_server -choice_string \
			[WGet priv.media_server -value]]
	set args [concat $args $P_INSTALL_HOST=$install_host]
	if ![string compare $install_host $PRIV_OTHER_MEDIASERVER] {
		set msg [format $PRIV_MISSING_MEDIASERVER \
			[string trimright $PRIV_MEDIASERVER_LABEL ":"] ]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet priv_popup -leftfooter {}
		set_all_windows $windows !busy
		return
	}

#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_ADD_PRIV \
				$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results
		WSet frame -leftfooter $PRIV_FAILED
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	} else {
		check_for_warning $item $results
	}

#	Silently share the install hierarchy in case it isn't already
#	ignore errors
	if [info exists install_host] {
		if { [string length $install_host] > 0 } {
			share_cd $install_host
		}
	}

#	If we just changed the remote install privileges for the
#	host in the cache, then null out the cache.
	if ![string compare $priv_hostname [row_value $host_cache $P_HOSTNAME]] {
		set host_cache {}
	}
	WSet frame -leftfooter $PRIV_SUCCEEDED
	set_all_windows $windows !busy


}
