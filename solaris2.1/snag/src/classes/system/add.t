#
#ident	"@(#)add.t	1.27	92/10/06 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Add Host popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Add Host window
set ADD_BANNER_LABEL		[concat $TOOL_NAME: Add Host]
set ADD_APPLY_LABEL		{Add}
set ADD_RESET_LABEL		{Reset}
set ADD_HELP_LABEL		{Help...}
set ADD_CLIENT_LABEL		{Client Type:}
set ADD_SYSNAME_LABEL		{Host Name:}
set ADD_ETHER_LABEL		{Ethernet Address:}
set ADD_IPADDR_LABEL		{IP Address:}
set ADD_ROOTDIR_LABEL		{Root Path:}
set ADD_SWAPFILE_LABEL		{Swap Path:}
set ADD_SERVER_LABEL		{File Server:}
set ADD_SWAPSIZE_LABEL		{Swap Size:}
set ADD_SWAP_UNITS_LABEL	{megabytes}
set ADD_REGION_LABEL		{Timezone Region:}
set ADD_TIMEZONE_LABEL		{Timezone:}
set ADD_GMT_OFFSET_LABEL	{GMT Offset:}
set ADD_GMT_UNITS_LABEL		{hours}
set ADD_OS_LABEL		{OS Release:}
set ADD_MEDIASERVER_LABEL 	{Media Server:}
set ADD_MEDIAPATH_LABEL 	{Media Path:}
set ADD_MEDIADEVICE_LABEL	{Device:}
set ADD_FILESERVER_LABEL 	{File Server:}
set ADD_TERMTYPE_LABEL 		{Terminal Type:}
set ADD_INSTALL_REMOTE_LABEL	{Remote Install:}
set ADD_REMOTE_YES		{Enable}
set ADD_REMOTE_NO		{Disable}
set ADD_DISKLESS		{diskless}
set ADD_DATALESS		{dataless}
set ADD_DISKFULL		{standalone}
set ADD_OTHER_FILESERVER	{Other...}
set ADD_OTHER_MEDIASERVER	$ADD_OTHER_FILESERVER
set ADD_LEFTFOOTER_LEAD		$NS_CHOICE_LABEL
set ADD_RIGHTFOOTER_LEAD_NS	{Domain:}
set ADD_RIGHTFOOTER_LEAD_ETC	{Server:}
set ADD_WAIT			{Adding host...}
set ADD_FAILED			{}
set ADD_SUCCEEDED		{}
set ADD_OK_UPDATING_LIST	{Addition complete.}


set ADD_NO_4X_INSTALL \
{You have already specified that you wish to install this host \
from a remote server.  However, remote installation is not supported \
for hosts which match the %s value of `%s'. \


To install a host with %s value of `%s', first set the %s selection \
to `%s', and then re-select the %s value of `%s'. \


Or, if you wish to do a remote install, then simply re-select an \
alternate %s value.\
}


set ADD_NO_INSTALL_4X \
{Sorry, remote installation is not supported \
for hosts which match the %s value of `%s'. \


To do a remote install, first select another %s, then you can \
set the %s option to `%s'. \
}


set ADD_CANT_ADD_NIS \
{Sorry, the %s program only runs on Solaris 2.x and \
cannot make updates to the %s maps for the %s domain.  \
To add a new host under %s, you can upgrade your domain to %s, \
or else do the following:\


1. Select a naming service of `%s' and specify a host \
whose local /etc files are to be updated.  Then go ahead \
and add the new host.\


2. When %s completes, manually merge the new entries from \
the host's /etc files into the corresponding files on the %s \
master server for the %s domain.  To find the entries you need \
to merge, look on the /etc server in the files: /etc/hosts, /etc/ethers, \
/etc/timezone, and /etc/bootparams.\


3. Remake the %s maps for the %s domain. \


4. Clean up the /etc server by removing the entries added by %s. \
}


set ADD_MISSING_REQUIRED \
{You did not specify a value for each of the following required \
parameters: %s.  Please enter values for these parameters and then \
you can retry adding the host.\
}

set ADD_MISSING_SPECIFIC \
{You did not specify a value for each of the following required \
parameters for %s host: %s.  \
Please enter values for these parameters and then \
you can retry adding the host.\
}

set ADD_MISSING_FILESERVER \
{You have not selected a valid `%s'.  Please specify another.}

set ADD_MISSING_MEDIASERVER	$ADD_MISSING_FILESERVER

set ADD_MISSING_OS_MEDIA \
{You have selected a %s option of `%s', but you have not specified a valid \
%s that can provide the %s to install.  Please specify another %s.\
}

set ADD_MISSING_OS_FILE \
{You have not specified a valid \
%s that can provide the %s for this client.  Please specify another %s.\
}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set ADD_REMOTE_CHOICES		[concat \
	$ADD_REMOTE_YES \
	$ADD_REMOTE_NO \
]

# A string containing what is *usually* the maximum number of
# characters for the `OS Release' field.  Pad as necessary.
set ADD_MAX_OSRELEASE		{sparc sun4c Solaris x.y.z }

# For each client type, there is a choice list of displayable text, and a
# list of corresponding tokens that are recognized by methods.  Each
# choice/token list pair MUST be in a 1-1 correspondence with each
# other; ie, the ordinal position of the displayable text for a
# client type MUST be identical to the ordinal position of its associated
# token.
set ADD_CLIENT_CHOICES	[concat \
	$ADD_DISKFULL \
	$ADD_DISKLESS \
	$ADD_DATALESS \
]
set ADD_CLIENT_TOKENS	[concat \
	$V_DISKFULL \
	$V_DISKLESS \
	$V_DATALESS \
]


# Default values.  You can change these to suit your needs.  Defaults
# for lists that appear in menus and finite choice lists should be
# specified via reference to a constant which MUST also be a member of
# the list.  Defaults for text items can be anything you want.
set DEFAULT_ROOTDIR		{/export/root}
set DEFAULT_SWAPPATH		{/export/swap}
set DEFAULT_SWAPSIZE		{24}
set DEFAULT_4X_SWAPSIZE		{16}
set DEFAULT_CORESIZE		{}
set DEFAULT_REGION		$UNITED_STATES
set DEFAULT_CLIENT_TYPE		$ADD_DISKFULL
set DEFAULT_COREPATH		{}
set DEFAULT_INSTALL_REMOTE	$ADD_REMOTE_NO
set DEFAULT_TERMTYPE		{sun}

set add_popup_created		0
set add_diskless_items		{}
set add_dataless_items		{}
set add_diskfull_items		{}
set add_items			{}
set add_diskless_current_os_release 0
set add_dataless_current_os_release 0
set add_diskfull_current_os_release 0

# Initial values each time the Add window is exposed.  Used
# to backup values when the Reset button is hit.
set add_client_type		0
set add_hostname		{}
set add_ipaddr			{}
set add_ether			{}
set results [apm $MODE -a [list $P_CURR_TZ] $C_CLASS $M_GET_TIMEZONE $LOCALHOST {}] 
if {$errno == 0} {
	set local_region_and_timezone [reverse_timezone [lindex $results 0]]
} else {
	set local_region_and_timezone [list [list -1 $V_UNKNOWN] [list -1 $V_UNKNOWN]]
}
set add_region			[MAX [lindex [lindex $local_region_and_timezone 0] 0] 0]
set previous_add_region		-1
set add_timezone		[MAX [lindex [lindex $local_region_and_timezone 1] 0] 0]
set add_diskless_file_server	0
set add_diskless_os_release	0
set add_diskless_rootdir	{}
set add_diskless_swap_path	{}
set add_diskless_swap_size	{}
set add_diskless_terminal_type	{}
set add_dataless_file_server	0
set add_dataless_os_release	0
set add_dataless_install_remote	0
set add_dataless_media_server	0
set add_diskfull_os_release	0
set add_diskfull_install_remote	0
set add_diskfull_media_server	0

set file_server_choices		[concat \
	[exec uname -n] \
	[list $ADD_OTHER_FILESERVER] \
]

set media_server_choices	[concat \
	[exec uname -n] \
	[list $ADD_OTHER_FILESERVER] \
]


# External declarations for Add Host functionality,
set add_externs \
{global	ADD_BANNER_LABEL	ADD_APPLY_LABEL \
	ADD_RESET_LABEL		ADD_HELP_LABEL \
	ADD_CLIENT_LABEL \
	ADD_SYSNAME_LABEL	ADD_ETHER_LABEL \
	ADD_IPADDR_LABEL	ADD_ROOTDIR_LABEL \
	ADD_SWAPFILE_LABEL	ADD_SERVER_LABEL \
	ADD_SWAPSIZE_LABEL	ADD_SWAP_UNITS_LABEL \
	ADD_REGION_LABEL \
	ADD_TIMEZONE_LABEL	ADD_GMT_OFFSET_LABEL \
	ADD_GMT_UNITS_LABEL	ADD_OS_LABEL \
	ADD_MEDIASERVER_LABEL	ADD_MEDIAPATH_LABEL \
	ADD_MEDIADEVICE_LABEL \
	ADD_FILESERVER_LABEL	ADD_TERMTYPE_LABEL \
	ADD_INSTALL_REMOTE_LABEL ADD_REMOTE_YES \
	ADD_REMOTE_NO		ADD_REMOTE_CHOICES \
	ADD_CLIENT_CHOICES	ADD_CLIENT_TOKENS \
	ADD_OTHER_FILESERVER 	ADD_LEFTFOOTER_LEAD \
	ADD_RIGHTFOOTER_LEAD_NS	ADD_RIGHTFOOTER_LEAD_ETC \
	ADD_OTHER_MEDIASERVER	ADD_NO_4X_INSTALL \
	ADD_NO_INSTALL_4X	ADD_WAIT \
	ADD_FAILED		ADD_SUCCEEDED \
	ADD_OK_UPDATING_LIST	ADD_DISKFULL \
	ADD_DATALESS		ADD_DISKLESS \
	ADD_CANT_ADD_NIS	ADD_MISSING_REQUIRED \
	ADD_MISSING_SPECIFIC	ADD_MISSING_FILESERVER \
	ADD_MISSING_MEDIASERVER	ADD_MISSING_OS_MEDIA \
	ADD_MAX_OSRELEASE	ADD_MISSING_OS_FILE \
	\
	DEFAULT_ROOTDIR		DEFAULT_SWAPPATH \
	DEFAULT_SWAPSIZE 	DEFAULT_TERMTYPE \
	DEFAULT_CORESIZE	DEFAULT_REGION \
	DEFAULT_CLIENT_TYPE	DEFAULT_COREPATH \
	DEFAULT_INSTALL_REMOTE	DEFAULT_4X_SWAPSIZE \
	\
	add_popup_created	file_server_choices \
	media_server_choices	add_diskless_items \
	add_dataless_items	add_diskfull_items \
	add_items 		\
	add_diskless_current_os_release \
	add_dataless_current_os_release \
	add_diskfull_current_os_release \
	\
	add_client_type 	add_hostname \
	add_ipaddr 		add_ether \
	add_region 		add_timezone \
	previous_add_region \
	add_diskless_file_server add_diskless_os_release \
	add_diskless_rootdir 	add_diskless_swap_path \
	add_diskless_swap_size 	 add_diskless_terminal_type \
	add_dataless_file_server add_dataless_os_release \
	add_dataless_install_remote add_dataless_media_server \
	add_diskfull_os_release add_diskfull_install_remote \
	add_diskfull_media_server \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### add_notify ###################
#
#	Notify proc for Adding a host.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu.
#
proc add_notify {item} {

	global ns_externs;	eval $ns_externs
	global tz_externs;	eval $tz_externs
	global add_externs;	eval $add_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs

	WSet frame -leftfooter {}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$add_popup_created && [WGet add_popup -visible]} {
		return
	}

#	Set this to the ID of the button associated with this notifier.
#	This is used only as a focus for Notices in cases where other
#	notify procs for panel items are invoked directly from procedures
#	called by this notify proc.
	set input_focus edit_button

#	Clear the base frame footer for any outstanding msgs.
	WSet frame -leftfooter {}
	set_all_windows $windows busy

#	Check for NIS - we can't support modifications to NIS.
	set name_service_token [lindex $NS_TOKENS $ns_name_service]
	set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_name_service] \
						-value]
	if ![string compare $name_service_token $V_NIS] {
		set msg [format $ADD_CANT_ADD_NIS \
			$TOOL_NAME \
			$NIS \
			$domain \
			$NIS \
			$NISPLUS \
			$UFS \
			$TOOL_NAME \
			$NIS \
			$domain \
			$NIS \
			$domain \
			$TOOL_NAME \
		]
		display_errmsg $input_focus $msg

		set input_focus {}
		set_all_windows $windows !busy
		return
	}



#	Create the add properties sheet
	create_add_popup
	WSet add_popup -pin_in -leftfooter {}

#	***Set Default Values for adding a client***

	set_item_value add.client_type \
		[lsearch $ADD_CLIENT_CHOICES $DEFAULT_CLIENT_TYPE]

#	Items generic to client type
	set_item_attrs add.hostname {} active
	set_item_attrs add.ether {} active
	set_item_attrs add.ipaddr {} active
	WSet add.gmt_offset -value 0
	set_item_attrs add.region $add_region active
	region_notify add.region [WGet add.region -value]
	set_item_attrs add.timezone [WGet add.timezone -value] active


#	Client-specific items handled by the notifier for client type
	client_type_notify add.client_type \
		[lsearch $ADD_CLIENT_CHOICES $DEFAULT_CLIENT_TYPE]


#	Take a snapshot of all default values
	backup_add_popup

	anchor_footers
	set input_focus {}

	set_all_windows $windows !busy
	WSet add_popup -visible
}




#################### anchor_footers ###################
#
#	Set the proper footer values for each window
#
proc anchor_footers {} {

	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs

	set footer [concat $NS_CHOICE_LABEL \
			[lindex $NS_CHOICES $ns_name_service]]

	foreach window $windows {
		WSet $window -rightfooter $footer
	}
}




#################### region_notify ###################
#
#	Notify proc for Region stack
#
proc region_notify {item value} {
	global tz_externs;	eval $tz_externs
	global add_externs;	eval $add_externs


#	If GMT offset is selected, replace timezone menu with
#	item more appropriate for entering the offset.  Otherwise,
#	substitute appropriate timezone menu for selected region

	if ![string compare $GMT_OFFSET \
			[WGet $item -choice_string $value]] {
		WSet add.timezone -invisible
		if [WGet add.gmt_offset -invisible] {
			WSet add.gmt_offset -visible
			WSet add.gmt_units -visible
		}
	} else {
		WSet add.gmt_offset -invisible
		WSet add.gmt_units -invisible
		if {$value != $previous_add_region} {
			WSet add.timezone -choice_strings \
				[lindex $TZ_TIMEZONE_CHOICES $value] \
				-visible
			if {$value == $add_region} {
				# if the region was reset to the "default"
				# value set the timezone to its "default" too
				set_item_value add.timezone $add_timezone
			} else {
				# otherwise default timezone to 1st in list
				set_item_value add.timezone 0
			}
			# remember current setting so we can tell
			# next time whether it's a change or not
		}
	}
	set previous_add_region $value
}




#################### is_4.x ###################
#
#	Given an OS Release argument (which is a list consisting of
#	instruction set, implementation architecture, OS name, and
#	OS release, return 1 if the OS Release is SunOS 4.x, and 0
#	if it is not.
#
proc is_4.x {os_release} {

	set inst_set [lindex $os_release 0]
	set imp_arch [lindex $os_release 1]
	set os_name [lindex $os_release 2]
	set os_version [lindex $os_release 3]

	set sun4x 0
	set sun4x [expr {$sun4x | [string match $inst_set sun4]}]
	set sun4x [expr {$sun4x | [string match $inst_set sun3]}]
	set sun4x [expr {$sun4x | [string match $inst_set sparc]}]
	set sun4x [expr {$sun4x & [string match $os_name sunos]}]
	set sun4x [expr {$sun4x & [expr {[string index $os_version 0] == 4}]}]

	return $sun4x
}




#################### os_release_notify ###################
#
#	Notify proc for OS Release item
#
#	This routine can be called without direct user manipulation
#	of the `OS Release' field - eg., during automatic loading
#	of the first instance of the Add popup window.
#
proc os_release_notify {item value} {

	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

#	Return if we don't have any OS choices.
	if ![string compare [WGet $item -choice_string 0] {}] {
		return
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


#	If we are adding a 4.x diskless system, we need to
#	do special things.
	if ![string compare [lindex $ADD_CLIENT_CHOICES \
		[WGet add.client_type -value]] $ADD_DISKLESS] {

		if [is_4.x [WGet $item -choice_string $value]] {
			set_item_value add.diskless.swap_size $DEFAULT_4X_SWAPSIZE
			activate_item add.diskless.terminal_type
		} else {
			set_item_value add.diskless.swap_size $DEFAULT_SWAPSIZE
			deactivate_item add.diskless.terminal_type
		}

		set add_diskless_current_os_release $value
		set add_dataless_current_os_release $value
		WSet add.dataless.os_release -value $value

		return
	}

#	If we are adding a 4.x dataless system, we need to
#	do special things, including forcing disabling of the
#	the remote install option.
	if ![string compare [lindex $ADD_CLIENT_CHOICES \
		[WGet add.client_type -value]] $ADD_DATALESS] {

		set os_info [WGet $item -choice_string $value]
		if ![is_4.x $os_info] {
			set add_dataless_current_os_release $value
			set add_diskless_current_os_release $value
			WSet add.diskless.os_release -value $value
			return
		}

		set install_choice [lindex $ADD_REMOTE_CHOICES \
			[WGet add.dataless.install_remote -value]]

		if ![string compare $install_choice $ADD_REMOTE_YES] {

			set msg [format $ADD_NO_4X_INSTALL \
				[string trimright [WGet add.dataless.os_release -label] ":"] \
				$os_info \
				[string trimright [WGet add.dataless.os_release -label] ":"] \
				$os_info \
				[string trimright [WGet add.dataless.install_remote -label] ":"] \
				$ADD_REMOTE_NO \
				[string trimright [WGet add.dataless.os_release -label] ":"] \
				$os_info \
				[string trimright [WGet add.dataless.os_release -label] ":"] \
			]
			set_all_windows $windows busy
			display_errmsg $focus_object $msg

			WSet add.dataless.os_release -value $add_dataless_current_os_release
			set_all_windows $windows !busy
			return
		}

		set_item_value add.dataless.install_remote \
			[lsearch $ADD_REMOTE_CHOICES $ADD_REMOTE_NO]
		deactivate_item add.dataless.media_server

		set add_dataless_current_os_release $value
		set add_diskless_current_os_release $value
		WSet add.diskless.os_release -value $value
		return
	}

	set add_diskfull_current_os_release $value
}






#################### client_type_notify ###################
#
#	Notify proc for specifying client type.
#
#	This routine can be called without direct user manipulation
#	of the `Client Type' field - eg., during automatic loading
#	of the first instance of the Add popup window.
#
proc client_type_notify {item value} {

	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

	set choice [WGet $item -choice_string $value]

	if ![string compare $ADD_DISKLESS $choice] {

#		Make invisible all items not in the diskless set.
		foreach obj $add_diskfull_items {
			hide_item $obj
		}
		foreach obj $add_dataless_items {
			hide_item $obj
		}

#		Set default values.
		set_item_value add.diskless.rootdir      $DEFAULT_ROOTDIR
		set_item_value add.diskless.swap_path    $DEFAULT_SWAPPATH
		set_item_value add.diskless.swap_size    $DEFAULT_SWAPSIZE
		set_item_value add.diskless.terminal_type $DEFAULT_TERMTYPE

#		Make visible all items in the diskless set.
		foreach obj $add_diskless_items {
			show_item $obj
		}

#		Apply optimal vertical fit for diskless items.
		WSet add_popup -height [expr {[WGet add.diskless.apply -y] + \
						[WRow add_popup 2]}]

#		If we don't have a list of OS releases for the default
#		file server, then attempt to generate them.  Otherwise,
#		we just use what we already have.  Note, we "signal"
#		this automatic loading by calling the File Server notifier
#		with a value of -1.
		if ![string compare [WGet add.diskless.os_release -choice_string 0] {}] {
			set i 0
			if ![string compare $input_focus {} ] {
				set input_focus $item
				set i 1
			}
			file_server_notify add.diskless.file_server -1
			set ignore_error 1
			file.apply_notify file.apply
			set ignore_error 0

			if $i { set input_focus {} }
		} else {
			WSet add.diskless.os_release -active
			set_item_value add.diskless.os_release 0
			os_release_notify add.diskless.os_release 0
		}
	} 

	if ![string compare $ADD_DATALESS $choice] {

#		Make invisible all items not in the dataless set.
		foreach obj $add_diskless_items {
			hide_item $obj
		}
		foreach obj $add_diskfull_items {
			hide_item $obj
		}

#		Make visible all items in the dataless set.
		foreach obj $add_dataless_items {
			show_item $obj
		}

#		Apply optimal vertical fit for dataless items.
		WSet add_popup -height [expr {[WGet add.dataless.apply -y] + \
						[WRow add_popup 2]}]

#		If we don't have a list of OS releases for the default
#		file server, then attempt to generate them.  Otherwise,
#		we just use what we already have.  Note, we "signal"
#		this automatic loading by calling the File Server notifier
#		with a value of -1.
		if ![string compare [WGet add.dataless.os_release -choice_string 0] {}] {
			set i 0
			if ![string compare $input_focus {} ] {
				set input_focus $item
				set i 1
			}
			file_server_notify add.dataless.file_server -1
			set ignore_error 1
			file.apply_notify file.apply
			set ignore_error 0
			if $i { set input_focus {} }
		} else {
			WSet add.dataless.os_release -active
			set_item_value add.dataless.os_release 0
			os_release_notify add.dataless.os_release 0
		}

		set_item_attrs add.dataless.install_remote \
			[lsearch $ADD_REMOTE_CHOICES \
				$DEFAULT_INSTALL_REMOTE] active

		set i 0
		if ![string compare $input_focus {} ] {
			set input_focus $item
			set i 1
		}
		set ignore_error 1
		install_remote_notify add.dataless.install_remote \
			[WGet add.dataless.install_remote -value]
		set ignore_error 0
		if $i { set input_focus {} }
	}

	if ![string compare $ADD_DISKFULL $choice] {

#		Make invisible all items not in the diskfull set.
		foreach obj $add_dataless_items {
			hide_item $obj
		}
		foreach obj $add_diskless_items {
			hide_item $obj
		}

#		Make visible all items in the diskfull set.
		foreach obj $add_diskfull_items {
			show_item $obj
		}

#		Apply optimal vertical fit for diskfull items.
		WSet add_popup -height [expr {[WGet add.diskfull.apply -y] + \
						[WRow add_popup 2]}]
		set_item_attrs add.diskfull.install_remote \
			[lsearch $ADD_REMOTE_CHOICES \
				$DEFAULT_INSTALL_REMOTE] active

		set i 0
		if ![string compare $input_focus {} ] {
			set input_focus $item
			set i 1
		}
		set ignore_error 1
		install_remote_notify add.diskfull.install_remote \
			[WGet add.diskfull.install_remote -value]
		set ignore_error 0
		if $i { set input_focus {} }
	}
}




#################### add.reset_notify ###################
#
#	Notify procedure for Add Properties `Reset' button
#
proc add.reset_notify {item} {
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet $item -callback_err

#	Common
	set_item_value add.client_type	$add_client_type
	set_item_value add.hostname	$add_hostname
	set_item_value add.ipaddr	$add_ipaddr
	set_item_value add.ether	$add_ether
	set_item_value add.region	$add_region
	region_notify add.region [WGet add.region -value]


#	Diskless
	set_item_value add.diskless.file_server $add_diskless_file_server
	set_item_value add.diskless.os_release  $add_diskless_os_release
	os_release_notify add.diskless.os_release \
		[WGet add.diskless.os_release -value]

	set_item_value add.diskless.rootdir     $add_diskless_rootdir
	set_item_value add.diskless.swap_path   $add_diskless_swap_path
	set_item_value add.diskless.swap_size   $add_diskless_swap_size
	set_item_value add.diskless.terminal_type $add_diskless_terminal_type


#	Dataless
	set_item_value add.dataless.file_server $add_dataless_file_server
	set_item_value add.dataless.os_release  $add_dataless_os_release
	os_release_notify add.dataless.os_release \
		[WGet add.dataless.os_release -value]

	set_item_value add.dataless.install_remote $add_dataless_install_remote
	install_remote_notify add.dataless.install_remote \
		[WGet add.dataless.install_remote -value]

	set_item_value add.dataless.media_server $add_dataless_media_server


#	Diskfull
	set_item_value add.diskfull.os_release   $add_diskfull_os_release
	os_release_notify add.diskfull.os_release \
		[WGet add.diskfull.os_release -value]

	set_item_value add.diskfull.install_remote $add_diskfull_install_remote
	install_remote_notify add.diskfull.install_remote \
		[WGet add.diskfull.install_remote -value]

	set_item_value add.diskfull.media_server $add_diskfull_media_server

#	Display of client-specific items handled by the notifier for client type
	set input_focus $item
	client_type_notify add.client_type $add_client_type

	set input_focus {}
	set_all_windows $windows !busy

}




#################### add.help_notify ###################
#
#	Notify proc for Help button in Add properties sheet
#
proc add.help_notify {item} {
	helpopen $item {system.hh:9 #hostmgr.add}
	return
}



#################### add.apply_notify ###################
#
#	Notify proc for apply button in Add properties sheet
#
proc add.apply_notify {item} {

	global ns_externs;	eval $ns_externs
	global tz_externs;	eval $tz_externs
	global add_externs;	eval $add_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs


	set_all_windows $windows busy
	WSet add_popup -leftfooter $ADD_WAIT


#	Set some local variables so we don't have to recompute every time,
#	and it'll help to keep the code a little cleaner.

	set client_type_token [lindex $ADD_CLIENT_TOKENS \
			[WGet add.client_type -value]]
	set name_service_token [lindex $NS_TOKENS $ns_name_service]
	set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_name_service] \
						-value]

#	Check for NIS - we can't support modifications to NIS.
	if ![string compare $name_service_token $V_NIS] {
		set msg [format $ADD_CANT_ADD_NIS \
			$TOOL_NAME \
			$NIS \
			$domain \
			$NIS \
			$NISPLUS \
			$UFS \
			$TOOL_NAME \
			$NIS \
			$domain \
			$NIS \
			$domain \
			$TOOL_NAME \
		]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet add_popup -leftfooter {}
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

	set required {}

#	HOSTNAME
	set args [concat $args $P_HOSTNAME=[WGet add.hostname -value]]
	if ![string length [WGet add.hostname -value]] {
		set required [concat $required `[string trimright \
				[WGet add.hostname -label] ":"]']
	}

#	IP ADDRESS
	set args [concat $args $P_IPADDR=[WGet add.ipaddr -value]]
	if ![string length [WGet add.ipaddr -value]] {
		set required [concat $required `[string trimright \
				[WGet add.ipaddr -label] ":"]']
	}

#	ETHERNET ADDRESS
	set args [concat $args $P_ETHERADDR=[WGet add.ether -value]]
	if ![string length [WGet add.ether -value]] {
		set required [concat $required `[string trimright \
				[WGet add.ether -label] ":"]']
	}

#	Error if required values aren't specified.
	if [string length $required] {
		set msg [format $ADD_MISSING_REQUIRED $required]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet add_popup -leftfooter {}
		set_all_windows $windows !busy
		return
	}

	set required {}

#	CLIENT TYPE
        set args [concat $args $P_CLIENTTYPE=$client_type_token]

	set os_info {}
	if ![string compare $client_type_token $V_DISKLESS] {
		set os_info [WGet add.diskless.os_release -choice_string \
					$add_diskless_current_os_release]
	}
	if ![string compare $client_type_token $V_DATALESS] {
		set os_info [WGet add.dataless.os_release -choice_string \
					$add_dataless_current_os_release]
	}
	if ![string compare $client_type_token $V_DISKFULL] {
		set os_info [WGet add.diskfull.os_release -choice_string \
					$add_diskfull_current_os_release]
	}

#	Parse out the fields from the os release; the method
#	expects these as separate args.
	if [string compare $os_info {}] {

#		CPU_TYPE
		set args [concat $args $P_CPU_TYPE=[lindex $os_info 0]]

#		ARCHITECTURE TYPE
		set args [concat $args $P_ARCH_TYPE=[lindex $os_info 1]]

#		OS NAME & VERSION
		set args [concat $args $P_OS_NAME=[lindex $os_info 2]]
		set args [concat $args $P_OS_VERSION=[lindex $os_info 3]]

#		If this is a 4.x install, we need to send in the 
#		terminal type
		if {[is_4.x $os_info] && \
		    ![string compare $V_DISKLESS $client_type_token]} {
			set args [concat $args \
				$P_TERMTYPE=[WGet add.diskless.terminal_type -value]]
			if ![string length [WGet add.diskless.terminal_type -value]] {
				set required [concat `[string trimright \
					[WGet add.diskless.terminal_type -label] ":"]']
			}
		}

	} else {

#		OS Release not specified.  This is an error for
#		diskless/dataless clients, which must specify an OS
#		Release on the File Server.
		if [string compare $V_DISKFULL $client_type_token] {
			set msg [format $ADD_MISSING_OS_FILE \
				[string trimright $ADD_SERVER_LABEL ":"] \
				[string trimright $ADD_OS_LABEL ":"] \
				[string trimright $ADD_SERVER_LABEL ":"] \
			]
			display_errmsg $item $msg

			WSet $item -callback_err
			WSet add_popup -leftfooter {}
			set_all_windows $windows !busy
			return
		}

		set args [concat $args $P_CPU_TYPE=]
		set args [concat $args $P_ARCH_TYPE=]
		set args [concat $args $P_OS_NAME=]
		set args [concat $args $P_OS_VERSION=]
	}

#	TIMEZONE
	if ![string compare $GMT_OFFSET \
	     [WGet add.region -choice_string [WGet add.region -value]]] {
		if {[WGet add.gmt_offset -value] == 0} {
			set args [concat $args $P_TIMEZONE=GMT]
		} else {
			if {[WGet add.gmt_offset -value] > 0} {
				set args [concat $args \
					$P_TIMEZONE=GMT+[WGet add.gmt_offset -value]]
			} else {
				set args [concat $args \
					$P_TIMEZONE=GMT[WGet add.gmt_offset -value]]
			}
		}
	} else {
		set region [lindex $TZ_TIMEZONE_TOKENS \
				[WGet add.region -value]]
		set args [concat $args $P_TIMEZONE=[lindex $region \
				[WGet add.timezone -value]]]
	}

#	RUN_HOST
	if [string compare $V_DISKFULL $client_type_token] {
		set runhost [WGet add.diskless.file_server -choice_string \
				[WGet add.diskless.file_server -value]]
		set args [concat $args $P_RUN_HOST=$runhost]
		if ![string compare $runhost $ADD_OTHER_FILESERVER] {
			set msg [format $ADD_MISSING_FILESERVER \
				[string trimright $ADD_SERVER_LABEL ":"] ]
			display_errmsg $item $msg

			WSet $item -callback_err
			WSet add_popup -leftfooter {}
			set_all_windows $windows !busy
			return
		}
	} else {

#		NULL parameters that aren't needed for diskfull systems
		set args [concat $args $P_RUN_HOST=]
	}


#	ROOTPATH, SWAPPATH, COREPATH, SWAPSIZE, INSTALL_HOST, CD_DEVICE
	if ![string compare $client_type_token $V_DISKLESS] {

#		DISKLESS specific parameters
		set args [concat $args \
			$P_ROOTPATH=[WGet add.diskless.rootdir -value]/[WGet add.hostname -value]]

		if ![string length [WGet add.diskless.rootdir -value]] {
			set required [concat $required `[string trimright \
				[WGet add.diskless.rootdir -label] ":"]']
		}

		set args [concat $args \
			$P_SWAPPATH=[WGet add.diskless.swap_path -value]/[WGet add.hostname -value]]

		if ![string length [WGet add.diskless.swap_path -value]] {
			set required [concat $required `[string trimright \
				[WGet add.diskless.swap_path -label] ":"]']
		}

		set args [concat $args $P_SWAPSIZE=[WGet add.diskless.swap_size -value][WGet add.diskless.swap_size_units -label]]

#		NULL parameters for coresize/corepath, since these aren't
#		used by either 4.x or 5.x systems
		set args [concat $args $P_COREPATH=$DEFAULT_COREPATH]
		set args [concat $args $P_CORESIZE=$DEFAULT_CORESIZE]

#		NULL parameters that aren't needed for diskless systems
		set args [concat $args $P_INSTALL_HOST=]
		set args [concat $args $P_CDPATH=]

	} else {

#		DISKFULL/DATALESS specific parameters
		if ![string compare $client_type_token $V_DATALESS] {
			set install_choice [lindex $ADD_REMOTE_CHOICES \
				[WGet add.dataless.install_remote -value]]
			set value [WGet add.dataless.media_server -value]
			set install_host [WGet add.dataless.media_server \
				-choice_string $value]
		} else {
			set install_choice [lindex $ADD_REMOTE_CHOICES \
				[WGet add.diskfull.install_remote -value]]
			set value [WGet add.diskfull.media_server -value]
			set install_host [WGet add.diskfull.media_server \
				-choice_string $value]
		}
		if ![string compare $ADD_REMOTE_YES $install_choice] {
			set args [concat $args \
				$P_INSTALL_HOST=$install_host]

			if ![string compare $install_host \
					$ADD_OTHER_MEDIASERVER] {
				set msg [format $ADD_MISSING_MEDIASERVER \
					[string trimright $ADD_MEDIASERVER_LABEL ":"] ]
				display_errmsg $item $msg

				WSet $item -callback_err
				WSet add_popup -leftfooter {}
				set_all_windows $windows !busy
				return
			}

			if ![string compare $os_info {}] {
				set msg [format $ADD_MISSING_OS_MEDIA \
					[string trimright $ADD_INSTALL_REMOTE_LABEL ":"] \
					$ADD_REMOTE_YES \
					[string trimright $ADD_MEDIASERVER_LABEL ":"] \
					[string trimright $ADD_OS_LABEL ":"] \
					[string trimright $ADD_MEDIASERVER_LABEL ":"] \
				]
				display_errmsg $item $msg

				WSet $item -callback_err
				WSet add_popup -leftfooter {}
				set_all_windows $windows !busy
				return
			}
		} else {
			set args [concat $args $P_INSTALL_HOST=]
		}

		set args [concat $args $P_CDPATH=]

#		NULL parameters that aren't needed for diskfull/dataless
		set args [concat $args $P_ROOTPATH=]
		set args [concat $args $P_SWAPPATH=]
		set args [concat $args $P_COREPATH=]
		set args [concat $args $P_SWAPSIZE=]
	}

#	Finally, for parameters which we never use, supply NULL values
	set args [concat $args $P_RUN_HIERARCHY=]
	set args [concat $args $P_INSTALL_HIERARCHY=]
	set args [concat $args $P_EXECPATH=]
	set args [concat $args $P_KVMPATH=]

	if [string length $required] {
		set msg [format $ADD_MISSING_SPECIFIC \
			[lindex $ADD_CLIENT_CHOICES \
				[WGet add.client_type -value]] \
			$required \
		]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet add_popup -leftfooter {}
		set_all_windows $windows !busy
		return
	}


#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_ADD_CLIENT \
				$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results
		WSet add_popup -leftfooter $ADD_FAILED
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	} else {
		check_for_warning $item $results
	}

#	*** SUCCESS, new client was added ***

#	Silently share the install hierarchy in case it isn't already
#	ignore errors
	if [info exists install_host] {
		if { [string length $install_host] > 0 } {
			share_cd $install_host
		}
	}

#	Update scrolling list and re-sort.
	set host_list [lsort [lappend host_list [WGet add.hostname -value]]]
	WSet syslist -choice_strings $host_list -exclusive -!choose_none


#	Because the list just got rewacked, we can't maintain an existing
#	selection if one exists.  However, we *can* automatically select
#	the host just added.  This is the best user feedback.
	set i [lsearch $host_list [WGet add.hostname -value]]
	hilite_selection syslist $i
	set_edit_functions active


#	Except for a few values that should be unique with respect to
#	identifying a client, we'll leave all other values alone and
#	let them be the defaults for adding another client (this works
#	only if the popup is pinned, otherwise clicking on "Add" again
#	yields the real defaults.

	set_item_value add.hostname	{}
	set_item_value add.ether	{}
	set_item_value add.ipaddr 	{}

	WSet add_popup -leftfooter $ADD_SUCCEEDED
	set_all_windows $windows !busy
}



#################### create_add_popup ###################
#
#	Procedure to create the Add Host popup.
#
#	Within the `Add Host' window, there are items that are specific
#	for each client type, plus some others that are common among all
#	client types.  What we do is create a set of items that are common,
#	plus unique sets of items for each client type.
#	
#	We first create all the common items, so that they appears at
#	the top of the window.  Then we create each set of items
#	per client in sequence.  We want to let XView handle the default
#	spacing between various item types, so we simply specify a vertical
#	layout and create all items for all client types.
#
#	Then, after all items have been created, we perform a vertical
#	translation of all the items in the dataless & diskfull sets
#	to be aligned with the diskless set.  Thus, the sets overlay
#	each other starting at the same vertical coordinate, but below
#	the common items.  When the client type is changed by the user,
#	we simply make visible only the item set for the selected client
#	type, and make the other sets invisible.  Pretty slick, eh!
#
#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the window is set to vertical orientation.
#
proc create_add_popup {} {
	global add_externs;	eval $add_externs
	global ns_externs;	eval $ns_externs
	global tz_externs;	eval $tz_externs
	global global_externs;	eval $global_externs

#	Check to see if the popup was already created.
	if $add_popup_created {
		return
	}

	set_all_windows $windows busy

#	Create popup.  The top of this will contain the common items.
	WCreate popup -id add_popup -owner frame -vertical \
		-help [help add_popup] -footer_on \
		-label $ADD_BANNER_LABEL

	lappend windows add_popup
	anchor_footers


######################## Common items ###########################
	WCreate stack -id add.client_type -owner add_popup -horizontal \
		-callback client_type_notify -y [WRow add_popup 1] \
		-label $ADD_CLIENT_LABEL \
		-help [help add.client_type] \
		-choice_strings $ADD_CLIENT_CHOICES

	WCreate text -id add.hostname -owner add_popup -display 24 \
		-help [help add.hostname] -store 64 \
		-label $ADD_SYSNAME_LABEL

	WCreate text -id add.ipaddr -owner add_popup -display 15 -store 15 \
		-help [help add.ipaddr] -label $ADD_IPADDR_LABEL

	WCreate text -id add.ether -owner add_popup -display 17 -store 17 \
		-help [help add.ether] -label $ADD_ETHER_LABEL

	WCreate stack -id add.region -owner add_popup \
		-callback region_notify \
		-help [help add.region] -label $ADD_REGION_LABEL \
		-choice_strings $TZ_REGION_CHOICES \
		-value $add_region

	WCreate stack -id add.timezone -owner add_popup \
		-help [help add.timezone] -label $ADD_TIMEZONE_LABEL \
		-choice_strings [lindex $TZ_TIMEZONE_CHOICES \
					[WGet add.region -value]] \
                -value $add_timezone

	WCreate numeric_text -id add.gmt_offset -owner add_popup \
		-display 3 -store 3 -min_value -12 -max_value 13 \
		-y [WGet add.timezone -y] -invisible \
		-label $ADD_GMT_OFFSET_LABEL -help [help add.gmt_offset]


  
######################## Diskless items ###########################
	WCreate stack -id add.diskless.file_server -owner add_popup \
		-help [help add.diskless.file_server] \
		-callback file_server_notify \
		-choice_strings $file_server_choices \
		-label $ADD_FILESERVER_LABEL

#	Important to set this to the Y coordinate of the first diskless item.
	set first_diskless [WGet add.diskless.file_server -y]

	WCreate stack -id add.diskless.os_release -owner add_popup \
		-callback os_release_notify \
		-label $ADD_OS_LABEL -help [help add.os_release]

	WCreate text -id add.diskless.rootdir -owner add_popup \
		-help [help add.diskless.rootdir] \
		-display $MAXTXTLEN -store $MAXPATHLEN \
		-label $ADD_ROOTDIR_LABEL

	WCreate text -id add.diskless.swap_path -owner add_popup \
		-display $MAXTXTLEN -store $MAXPATHLEN \
		-help [help add.diskless.swap_path] \
		-label $ADD_SWAPFILE_LABEL

	WCreate numeric_text -id add.diskless.swap_size -owner add_popup \
		-label $ADD_SWAPSIZE_LABEL \
		-help [help add.diskless.swap_size] \
		-display 3 -store 3 min_value 0 -max_value 100

	WCreate text -id add.diskless.terminal_type -owner add_popup \
		-display 24 -store $MAXPATHLEN \
		-help [help add.diskless.terminal_type] \
		-label $ADD_TERMTYPE_LABEL

#	Must be set to the ID of the last created item above.
	set last_item add.diskless.terminal_type

	WCreate button -id add.diskless.apply -owner add_popup \
		-y [expr {[WGet $last_item -y] + [WRow add_popup 3]}] \
		-callback add.apply_notify \
		-help [help add.apply] \
		-label $ADD_APPLY_LABEL

	WSet add_popup -horizontal

	WCreate button -id add.diskless.reset -owner add_popup \
		-label $ADD_RESET_LABEL -callback add.reset_notify \
		-help [help add.reset]

	WCreate button -id add.diskless.help -owner add_popup \
		-label $ADD_HELP_LABEL -callback add.help_notify \
		-help [help help_button]

	WSet add_popup -vertical

	set add_diskless_items [concat \
		add.diskless.file_server	add.diskless.os_release \
		add.diskless.rootdir		add.diskless.swap_path \
		add.diskless.swap_size		add.diskless.apply \
		add.diskless.reset 		add.diskless.help \
		add.diskless.terminal_type \
	]



######################## Dataless items ###########################

	WCreate stack -id add.dataless.file_server -owner add_popup \
		-help [help add.dataless.file_server] \
		-callback file_server_notify \
		-choice_strings $file_server_choices \
		-label $ADD_FILESERVER_LABEL

	WCreate stack -id add.dataless.os_release -owner add_popup \
		-callback os_release_notify \
		-label $ADD_OS_LABEL \
		-help [help add.os_release]

	WCreate choice -id add.dataless.install_remote -owner add_popup \
		-help [help add.install_remote] \
		-callback install_remote_notify \
		-choice_strings $ADD_REMOTE_CHOICES \
		-value [lsearch $ADD_REMOTE_CHOICES $DEFAULT_INSTALL_REMOTE] \
		-label $ADD_INSTALL_REMOTE_LABEL

	WCreate stack -id add.dataless.media_server -owner add_popup \
		-help [help add.dataless.media_server] \
		-callback media_server_notify \
		-choice_strings $media_server_choices \
		-label $ADD_MEDIASERVER_LABEL

#	Must be set to the ID of the last created item above.
	set last_item add.dataless.media_server

	WCreate button -id add.dataless.apply -owner add_popup \
		-y [expr {[WGet $last_item -y] + [WRow add_popup 3]}] \
		-callback add.apply_notify \
		-help [help add.apply] \
		-label $ADD_APPLY_LABEL

	WSet add_popup -horizontal

	WCreate button -id add.dataless.reset -owner add_popup \
		-callback add.reset_notify \
		-help [help add.reset] \
		-label $ADD_RESET_LABEL

	WCreate button -id add.dataless.help -owner add_popup \
		-callback add.help_notify \
		-label $ADD_HELP_LABEL \
		-help [help help_button]

	WSet add_popup -vertical

	set add_dataless_items [concat \
		add.dataless.install_remote	add.dataless.media_server \
		add.dataless.file_server	add.dataless.os_release \
		add.dataless.reset 		add.dataless.apply \
		add.dataless.help \
	]

#	Do a vertical translation of all dataless items so that they
#	overlay the diskless items.  The translation is the difference
#	between the first diskless item and the first dataless item.
	set delta [expr {[WGet add.dataless.file_server -y] - \
					$first_diskless}]
	foreach obj $add_dataless_items {
		WSet $obj -y [expr {[WGet $obj -y] - $delta}]
	}



######################## Diskfull items ###########################

	WCreate choice -id add.diskfull.install_remote -owner add_popup \
		-help [help add.install_remote] \
		-callback install_remote_notify \
		-choice_strings $ADD_REMOTE_CHOICES \
		-value [lsearch $ADD_REMOTE_CHOICES $DEFAULT_INSTALL_REMOTE] \
		-label $ADD_INSTALL_REMOTE_LABEL

	WCreate stack -id add.diskfull.media_server -owner add_popup \
		-help [help add.diskfull.media_server] \
		-callback media_server_notify \
		-choice_strings $media_server_choices \
		-label $ADD_MEDIASERVER_LABEL

	WCreate stack -id add.diskfull.os_release -owner add_popup \
		-callback os_release_notify \
		-label $ADD_OS_LABEL \
		-help [help add.os_release]

#	Must be set to the ID of the last created item above.
	set last_item add.diskfull.os_release

	WCreate button -id add.diskfull.apply -owner add_popup \
		-y [expr {[WGet $last_item -y] + [WRow add_popup 3]}] \
		-callback add.apply_notify \
		-help [help add.apply] \
		-label $ADD_APPLY_LABEL

	WSet add_popup -horizontal

	WCreate button -id add.diskfull.reset -owner add_popup \
		-callback add.reset_notify \
		-help [help add.reset] \
		-label $ADD_RESET_LABEL

	WCreate button -id add.diskfull.help -owner add_popup \
		-callback add.help_notify \
		-label $ADD_HELP_LABEL \
		-help [help help_button]


	set add_diskfull_items [concat \
		add.diskfull.install_remote	add.diskfull.media_server \
		add.diskfull.os_release		add.diskfull.apply \
		add.diskfull.reset		add.diskfull.help \
	]


#	Do a vertical translation of all diskfull items so that they
#	overlay the diskless items.  The translation is the difference
#	between the first diskless item and the first diskfull item.
	set delta [expr {[WGet add.diskfull.install_remote -y] - \
					$first_diskless}]
	foreach obj $add_diskfull_items {
		WSet $obj -y [expr {[WGet $obj -y] - $delta}]
	}


#	Popup is created, but we gotta make it OPENLOOK compliant
#	by right-justifying the panel item labels so that they
#	all line up with the longest label.
	align_panel_items add_popup \
		add.client_type		add.hostname \
		add.ether		add.ipaddr \
		add.region		add.timezone \
		add.gmt_offset \
		\
		add.dataless.install_remote	add.dataless.media_server \
		add.dataless.file_server	add.dataless.os_release \
		\
		add.diskfull.install_remote	add.diskfull.media_server \
		add.diskfull.os_release		\
		\
		add.diskless.file_server	add.diskless.os_release \
		add.diskless.rootdir		add.diskless.swap_path \
		add.diskless.swap_size		add.diskless.terminal_type

#	Now apply optimal horizontal fit.  Vertical fit is dynamic,
#	depending upon selected client type.
	WSet add_popup -fit_width


#	Now adjust window width to ensure that the *largest* (at least the
#	most common) OS Release can be selected and the entire value will
#	fit within the window.  There's no way to guarantee all possible
#	OS's will fit, so we can make an intelligent guess, which includes
#	any padding for good measure.

	set min_width [WGet add.client_type -value_x]
	set min_width [expr {$min_width + [WCol add_popup \
			[string length $ADD_MAX_OSRELEASE]]}]
	WSet add_popup -width [MAX $min_width [WGet add_popup -width]]


#	Center the action buttons for each client type.
	center_3buttons add_popup \
		add.diskless.apply add.diskless.reset add.diskless.help
	center_3buttons add_popup \
		add.dataless.apply add.dataless.reset add.dataless.help
	center_3buttons add_popup \
		add.diskfull.apply add.diskfull.reset add.diskfull.help


#	Now that all items have been layed out, create appropriate
#	unit labels for numeric text fields.
	WCreate message -id add.diskless.swap_size_units -owner add_popup \
		-x [unit_position add.diskless.swap_size] \
		-y [WGet add.diskless.swap_size -y] \
		-label $ADD_SWAP_UNITS_LABEL \
		-help [help add.diskless.swap_size]

	WCreate message -id add.gmt_units -owner add_popup \
		-x [unit_position add.gmt_offset] \
		-y [WGet add.gmt_offset -y] \
		-label $ADD_GMT_UNITS_LABEL \
		-help [help add.gmt_offset]

#	Update item sets for unit labels
	set add_diskless_items [lappend add_diskless_items \
		add.diskless.swap_size_units]


	set add_popup_created 1
	set_all_windows $windows !busy
}




#################### install_remote_notify ###################
#
#	Notify proc for Remote Install enable/disable selection
#
#	This routine can be called without direct user manipulation
#	of the `Remote Install' field - eg., during automatic loading
#	of the first instance of the Add popup window.
#
proc install_remote_notify {item value} {

	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs


#	Determine the object focus for Notices.  This is the object
#	on which the user initiated some action.  The global variable
#	`input_focus' will indicate if the object was OTHER THAN the
#	default widget to which this notifier is associated.
	if ![string compare $input_focus {}] {
		set focus_object $item
	} else {
		set focus_object $input_focus
	}

	set install_choice [lindex $ADD_REMOTE_CHOICES $value]

	if {![string compare [lindex $ADD_CLIENT_CHOICES \
			[WGet add.client_type -value]] $ADD_DATALESS] && \
	    ![string compare $install_choice $ADD_REMOTE_YES]} {

		set os_info [WGet add.dataless.os_release -choice_string \
			[WGet add.dataless.os_release -value]]

		if [is_4.x $os_info] {
			set msg [format $ADD_NO_INSTALL_4X \
				[string trimright [WGet add.dataless.os_release -label] ":"] \
				$os_info \
				[string trimright [WGet add.dataless.os_release -label] ":"] \
				[string trimright [WGet add.dataless.install_remote -label] ":"] \
				$ADD_REMOTE_YES \
			]
			set_all_windows $windows busy
			display_errmsg $focus_object $msg

			WSet add.dataless.install_remote -value \
				[lsearch $ADD_REMOTE_CHOICES $ADD_REMOTE_NO]

			set_all_windows $windows !busy
			return
		}
	}

	if ![string compare $install_choice $ADD_REMOTE_NO] {
		deactivate_item add.dataless.media_server
		deactivate_item add.diskfull.media_server
		if ![string compare [lindex $ADD_CLIENT_CHOICES \
			    [WGet add.client_type -value]] $ADD_DISKFULL] {
			deactivate_item add.diskfull.os_release
		}
		return
	}
	activate_item add.dataless.media_server
	activate_item add.diskfull.media_server

#	If we don't have a list of OS releases for the default
#	media server, then attempt to generate them.  Otherwise,
#	we just use what we already have.  Note, we "signal"
#	this automatic loading by calling the Media Server notifier
#	with a value of -1.
	if ![string compare [WGet add.diskfull.os_release -choice_string 0] {}] {
		if ![string compare $input_focus {}] {
			set input_focus $focus_object
			set i 1
		}
		media_server_notify add.dataless.media_server -1
		media.apply_notify media.apply

		if $i { set input_focus {} }
	} else {
		WSet add.diskfull.os_release -active
	}
}




#################### backup_add_popup ###################
#
#	Procedure to backup values for the Add Host window, so
#	they can easily be reset upon click on the "Reset" button.
#
proc backup_add_popup {} {

	global add_externs;	eval $add_externs

#	Common
	set add_client_type	[WGet add.client_type  -value]
	set add_hostname	[WGet add.hostname     -value]
	set add_ipaddr		[WGet add.ipaddr       -value]
	set add_ether		[WGet add.ether        -value]
	set add_region		[WGet add.region       -value]
	set add_timezone	[WGet add.timezone     -value]

#	Diskless
	set add_diskless_file_server [WGet add.diskless.file_server  -value]
	set add_diskless_os_release  [WGet add.diskless.os_release   -value]
	set add_diskless_rootdir   [WGet add.diskless.rootdir      -value]
	set add_diskless_swap_path [WGet add.diskless.swap_path    -value]
	set add_diskless_swap_size [WGet add.diskless.swap_size    -value]
	set add_diskless_terminal_type [WGet add.diskless.terminal_type -value]

#	Dataless
	set add_dataless_file_server [WGet add.dataless.file_server  -value]
	set add_dataless_os_release  [WGet add.dataless.os_release   -value]
	set add_dataless_install_remote  [WGet add.dataless.install_remote   -value]
	set add_dataless_media_server [WGet add.dataless.media_server   -value]

#	Diskfull
	set add_diskfull_os_release  [WGet add.diskfull.os_release   -value]
	set add_diskfull_install_remote  [WGet add.diskfull.install_remote   -value]
	set add_diskfull_media_server [WGet add.diskfull.media_server   -value]
}
