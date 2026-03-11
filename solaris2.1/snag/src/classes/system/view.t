#
#ident	"@(#)view.t	1.14	92/09/08 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#


# Script for implementing the View Host Popup.
# Make sure this file is `sourced' AFTER add.t


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.
 
# Labels for View Host window
set VIEW_BANNER_LABEL		[concat $TOOL_NAME: View Host]
set VIEW_APPLY_LABEL		{Dismiss}
set VIEW_CLIENT_LABEL		$ADD_CLIENT_LABEL
set VIEW_SYSNAME_LABEL		$ADD_SYSNAME_LABEL
set VIEW_ETHER_LABEL		$ADD_ETHER_LABEL
set VIEW_IPADDR_LABEL		$ADD_IPADDR_LABEL
set VIEW_REGION_LABEL		$ADD_REGION_LABEL
set VIEW_TIMEZONE_LABEL		$ADD_TIMEZONE_LABEL
set VIEW_GMT_OFFSET_LABEL	$ADD_GMT_OFFSET_LABEL
set VIEW_GMT_UNITS_LABEL	$ADD_GMT_UNITS_LABEL
set VIEW_OS_LABEL		$ADD_OS_LABEL
set VIEW_FILESERVER_LABEL	$ADD_FILESERVER_LABEL
set VIEW_MEDIASERVER_LABEL	$ADD_MEDIASERVER_LABEL
set VIEW_ROOTDIR_LABEL		$ADD_ROOTDIR_LABEL
set VIEW_SWAPFILE_LABEL		$ADD_SWAPFILE_LABEL
set VIEW_COREPATH_LABEL		{System Core Path:}

set VIEW_FAILED 		{}
set VIEW_SUCCEEDED		{}
set VIEW_WAIT			{Retrieving information...}


########### END OF CONSTANT SECTION ######################

set view_items			{}
set view_popup_created		0


set view_externs \
{global	VIEW_BANNER_LABEL	VIEW_APPLY_LABEL \
	VIEW_CLIENT_LABEL	VIEW_SYSNAME_LABEL \
	VIEW_ETHER_LABEL	VIEW_IPADDR_LABEL \
	VIEW_REGION_LABEL	VIEW_TIMEZONE_LABEL \
	VIEW_GMT_OFFSET_LABEL	VIEW_GMT_UNITS_LABEL \
	VIEW_OS_LABEL		VIEW_FILESERVER_LABEL \
	VIEW_MEDIASERVER_LABEL	VIEW_FAILED \
	VIEW_SUCCEEDED		VIEW_WAIT \
	VIEW_ROOTDIR_LABEL	VIEW_SWAPFILE_LABEL \
	VIEW_COREPATH_LABEL	\
	\
	view_items		view_popup_created \
}



######################## PROCEDURES ###############################




#################### view_notify ###################
#
#	Notify proc for Viewing a host.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu,
#	or even the ID for the scroll list in the case of a
#	double-click.
#
proc view_notify {item} {

	global view_externs;	eval $view_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs
	global add_externs;	eval $add_externs
	global ns_externs;	eval $ns_externs
	global tz_externs;	eval $tz_externs

	set_all_windows $windows busy
	if ![string compare $item syslist] {
		set focus_object $item
	} else {
		set focus_object edit_button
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

#	Destroy all items in the View window.
	foreach obj $view_items {
		WDestroy $obj
	}
	set view_items {}

#	Create the window, if not already exists.
	if !$view_popup_created {
		WCreate popup -id view_popup -owner frame -vertical \
			-help [help view_popup] -footer_on \
			-label $VIEW_BANNER_LABEL

		lappend windows view_popup
		anchor_footers
		set view_popup_created 1
	}

	set row -1

#	*** Create a read-only text item for each attribute we get. ***
#	*** Note that we create each item invisible, then we loop   ***
#	*** at the end and turn'em all on, so as to reduce any      ***
#	*** "flicker" effect.

#	CLIENT TYPE
#	If we don't recognize it, then default to diskfull.
	set arg [row_value $viewhost $P_CLIENTTYPE]
	if {[lsearch $ADD_CLIENT_TOKENS $arg] == -1} {
		set arg $V_DISKFULL
	}
	if [llength $arg] {
		WCreate text -id view.client_type -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 15 -store 40 -help [help view.client_type] \
			-read_only -!underlined -invisible \
			-value [lindex $ADD_CLIENT_CHOICES \
				[lsearch $ADD_CLIENT_TOKENS $arg]] \
			 -label $VIEW_CLIENT_LABEL
		set view_items [lappend view_items view.client_type]
		set last_view_item view.client_type
	}

#	HOSTNAME
	set arg [row_value $viewhost $P_HOSTNAME]
	if [llength $arg] {
		WCreate text -id view.hostname -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 24 -store 64 -help [help view.hostname] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_SYSNAME_LABEL
		set view_items [lappend view_items view.hostname]
		set last_view_item view.hostname
	}

#	IP ADDRESS
	set arg [row_value $viewhost $P_IPADDR]
	if [llength $arg] {
		WCreate text -id view.ipaddr -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 15 -store 15 -help [help view.ipaddr] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_IPADDR_LABEL
		set view_items [lappend view_items view.ipaddr]
		set last_view_item view.ipaddr
	}

#	ETHERNET ADDRESS
	set arg [check [row_value $viewhost $P_ETHERADDR]]
	if [llength $arg] {
		WCreate text -id view.ether -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 17 -store 17 -help [help view.ether] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_ETHER_LABEL
		set view_items [lappend view_items view.ether]
		set last_view_item view.ether
	}

#	TIMEZONE
	set arg [check [row_value $viewhost $P_TIMEZONE]]
	if [llength $arg] {
		set current_region_and_timezone [reverse_timezone $arg]
		set current_region [lindex [lindex $current_region_and_timezone 0] 1]
		set current_timezone [lindex [lindex $current_region_and_timezone 1] 1]

		WCreate text -id view.region -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 15 -store 80 -help [help view.region] \
			-read_only -!underlined -invisible \
			-value $current_region \
			-label $VIEW_REGION_LABEL
		set view_items [lappend view_items view.region]
		set last_view_item view.region

		WCreate text -id view.timezone -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 15 -store 80 -help [help view.timezone] \
			-read_only -!underlined -invisible \
			-value $current_timezone -label $VIEW_TIMEZONE_LABEL
		set view_items [lappend view_items view.timezone]
		set last_view_item view.timezone
	}

	set arg [check [row_value $viewhost $P_INSTALL_HOST]]
	if [llength $arg] {
		WCreate text -id view.media_server -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 24 -store 64 -help [help view.media_server] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_MEDIASERVER_LABEL
		set view_items [lappend view_items view.media_server]
		set last_view_item view.media_server
	}

#	FILE SERVER
	set arg [check [row_value $viewhost $P_RUN_HOST]]
	if [llength $arg] {
		WCreate text -id view.file_server -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 24 -store 64 -help [help view.file_server] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_FILESERVER_LABEL
		set view_items [lappend view_items view.file_server]
		set last_view_item view.file_server
	}

#	ROOT PATH
	set arg [check [row_value $viewhost $P_ROOTPATH]]
	if [llength $arg] {
		WCreate text -id view.root_path -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 24 -store $MAXPATHLEN -help [help view.root_path] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_ROOTDIR_LABEL
		set view_items [lappend view_items view.root_path]
		set last_view_item view.root_path
	}

#	SWAP PATH
	set arg [check [row_value $viewhost $P_SWAPPATH]]
	set save_swappath $arg
	if [llength $arg] {
		WCreate text -id view.swap_path -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 24 -store $MAXPATHLEN -help [help view.swap_path] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_SWAPFILE_LABEL
		set view_items [lappend view_items view.swap_path]
		set last_view_item view.swap_path
	}

#	CORE PATH
	set arg [check [row_value $viewhost $P_COREPATH]]
	if { [llength $arg] && $arg != $save_swappath } {
		WCreate text -id view.core_path -owner view_popup \
			-y [WRow view_popup [incr row 2]] \
			-display 24 -store $MAXPATHLEN -help [help view.core_path] \
			-read_only -!underlined -invisible \
			-value $arg -label $VIEW_COREPATH_LABEL
		set view_items [lappend view_items view.core_path]
		set last_view_item view.core_path
	}
	unset save_swappath

	lalign_panel_items view_popup $view_items

	WCreate button -id view.apply -owner view_popup \
		-y [expr {[WGet $last_view_item -y] + [WRow view_popup 3]}] \
		-help [help view.apply_notify] -invisible \
		-label $VIEW_APPLY_LABEL

	set view_items [lappend view_items view.apply]
	WSet view_popup -fit_width -fit_height

	foreach obj $view_items {
		WSet $obj -visible
	}

	center_1button view_popup view.apply

	WSet frame -leftfooter $VIEW_SUCCEEDED
	WSet view_popup -visible
	set_all_windows $windows !busy
}




#################### get_host ###################
#
#	Utility to retrieve the information for a
#	specified host.
#
proc get_host {host focus_object} {

	global view_externs;	eval $view_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs
	global ns_externs;	eval $ns_externs

#	Set some local variables so we don't have to recompute every time,
#	and it'll help to keep the code a little cleaner.

	set name_service_token [lindex $NS_TOKENS $ns_name_service]
	set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_name_service] \
						-value]

#	Always run locally
	set execution_host $LOCALHOST

#	NAMING SERVICE type
	set args [concat $P_NAMESERVICE=$name_service_token]

#	DOMAIN NAME (if not UFS)
	if [string compare $V_UFS $name_service_token] {
		set args [concat $args $P_DOMAIN=$domain]
	} else {
#		Set system whose /etc files are affected
		set args [concat $args $P_DB_HOSTNAME=$domain]
	}

#	Flag to indicate not to contact client for information
	set args [concat $args $P_NOCONTACT=$V_NO]

#	HOSTNAME
	set args [concat $args $P_HOSTNAME=$host]

	WSet frame -leftfooter $VIEW_WAIT

#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_SHOW_CLIENT_PROPS \
			$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $focus_object $results
		return {}
	}

	return $results
}
