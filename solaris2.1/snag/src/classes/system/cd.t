#
#ident	"@(#)cd.t	1.7	92/09/08 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the CD Device popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Device window
set CD_BANNER_LABEL	[concat $TOOL_NAME: Specify Device]
set CD_SERVER_LABEL	$MS_SERVER_LABEL
set CD_PATH_LABEL	$MS_PATH_LABEL
set CD_DEVICE_LABEL	$MS_DEVICE_LABEL
set CD_APPLY_LABEL	{Apply}
set CD_RESET_LABEL	{Reset}
set CD_WAIT		{Mounting device ...}
set CD_FAILED		{Mount failed.}
set CD_SUCCEEDED	{Mount succeeded.}
set CD_NO_CDPATH	{You have not specified a device path.}
set SHARE_WAIT		{Sharing mount point...}
set SHARE_FAILED	{Share failed.}
set SHARE_SUCCEEDED	{Share succeeded.}


set DEFAULT_CD			{/dev/dsk/c0t6d0s0}
set DEFAULT_INSTALLPATH		{/export/install}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set cd_popup_created		0
set cd_server			{}
set cd_path			{}
set cd_device_path		$DEFAULT_CD
set install_hierarchy_shared	0


set cd_externs \
{global CD_SERVER_LABEL		CD_BANNER_LABEL \
	CD_APPLY_LABEL		CD_RESET_LABEL \
	CD_PATH_LABEL		CD_NO_NOCDPATH \
	CD_DEVICE_LABEL \
	CD_WAIT			CD_FAILED \
	CD_SUCCEEDED		\
	DEFAULT_CD		DEFAULT_INSTALLPATH \
	SHARE_WAIT		SHARE_FAILED \
	SHARE_SUCCEEDED \
	\
	cd_server		cd_popup_created \
	cd_path			cd_device_path \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################




#################### display_cd_popup ###################
#
#	Display the CD Device popup for specifying the CD
#	device path on the media server.  The default CD
#	path is the last one applied.  The default Media
#	server is taken from the Media Server popup.
#
proc display_cd_popup {} {

	global cd_externs;	eval $cd_externs

	create_cd_popup
	WSet cd.server -value [WGet media.server -value]
	WSet cd.path -value $DEFAULT_INSTALLPATH
	WSet cd.device_path -value $cd_device_path
	WSet cd_popup -visible
}




#################### create_cd_popup ###################
#
#	Create the CD Device popup for specifying the CD
#	device path on the media server.
#
proc create_cd_popup {} {

	global cd_externs;	eval $cd_externs
	global global_externs;	eval $global_externs

#	Check to see if the cd_server_popup was already created.
	if $cd_popup_created { return }


	WCreate popup -id cd_popup -owner frame -footer_on -vertical \
		-label $CD_BANNER_LABEL -help [help cd_popup]

	lappend windows cd_popup
	anchor_footers

	set left_margin 1
	set top_margin 1

	WCreate text -id cd.server -owner cd_popup \
		-x [WCol cd_popup $left_margin] \
		-y [WRow cd_popup $top_margin] \
		-read_only -!underlined -help [help cd.server] \
		-display $MAXTXTLEN -store 64 \
		-label $CD_SERVER_LABEL

	WCreate text -id cd.path -owner cd_popup \
		-read_only -!underlined -help [help cd.path] \
		-display $MAXTXTLEN -store 64 \
		-label $CD_PATH_LABEL

	WCreate text -id cd.device_path -owner cd_popup \
		-help [help cd.device_path] \
		-display $MAXTXTLEN -store $MAXPATHLEN \
		-label $CD_DEVICE_LABEL

	WCreate button -id cd.apply -owner cd_popup \
		-y [expr {[WGet cd.device_path -y] + [WRow cd_popup 3]}] \
		-callback cd.apply_notify \
		-help [help cd.apply] -label $CD_APPLY_LABEL

	align_panel_items cd_popup cd.server cd.path cd.device_path

	WSet cd_popup -horizontal

	WCreate button -id cd.reset -owner cd_popup \
		-help [help cd.reset] -label $CD_RESET_LABEL \
		-callback cd.reset_notify

	WSet cd_popup -fit_width -fit_height

	center_2buttons cd_popup cd.apply cd.reset
	set cd_popup_created 1
}




#################### cd.apply_notify ###################
#
#	Notifier for the APPLY button in the CD DEVICE popup
#	Mount the specified CD device.  If it succeeds, then
#	try to get the list of supported architectures from the
#	specified media server.
#
proc cd.apply_notify {item} {

	global cd_externs;	eval $cd_externs
	global global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet cd_popup -leftfooter $CD_WAIT

	set input_focus $item

#	Always request to execute method on specified media host.
	set results [mount_cd [WGet cd.server -value] [WGet cd.device_path -value]]
	if $errno {
		display_subr_errmsg $item $results

		WSet $item -callback_err
		WSet cd_popup -leftfooter $CD_FAILED
		set input_focus {}
		set_all_windows $windows !busy
		return
	}

	WSet cd_popup -leftfooter $CD_SUCCEEDED
	WSet cd_popup -leftfooter $SHARE_WAIT

#	Now share the mount point of the CD so that clients can access it
#       Always request to execute method on specified media host.
        set results [share_cd [WGet cd.server -value]]
        if $errno {  
		display_subr_errmsg $item $results

                WSet $item -callback_err
                WSet cd_popup -leftfooter $SHARE_FAILED
                set input_focus {}
                set_all_windows $windows !busy
                return
        }
 
	WSet cd_popup -leftfooter $SHARE_SUCCEEDED

#	Now that a CD is mounted, we need to try to get the supported
#	archs from the media server again.
	media.apply_notify media_popup

	set input_focus {}
	set_all_windows $windows !busy

}




#################### mount_cd ###################
#
#	General procedure that attempts to mount the 
#	specified CD device onto the default install
#	path on a specified server.
#
proc mount_cd {server device_path} {

	global cd_externs;	eval $cd_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs

	set args [concat $P_RESOURCE=$device_path]
	set args [concat $args $P_FSTYPE=$V_HSFS]
	set args [concat $args $P_OPTIONS=$V_RO]
	set args [concat $args $P_TAKEEFFECT=$V_NOWANDBOOT]
	set args [concat $args $P_MOUNTPT=$DEFAULT_INSTALLPATH]
	set args [concat $args $P_FSCKDEV=$V_DEF_MNT_OPT]
	set args [concat $args $P_FSCKPASS=$V_DEF_MNT_OPT]

#	Run the method.  All output will be returned in $results.
	return [apm $MODE $C_CLASS $M_MOUNTFS $server $args]
}


#################### share_cd ###################
#
#	General procedure that attempts to share the 
#	default install	path on a specified server.
#
proc share_cd {server} {

	global install_hierarchy_shared;
	global cd_externs;	eval $cd_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs

	# do this only once
	if {$install_hierarchy_shared != 0} {
		return;
	}

	set args [concat $P_DFSTYPE=$V_NFS]
	set args [concat $args $P_OPTIONS=$V_ROANDANON]
	set args [concat $args $P_TAKEEFFECT=$V_NOWANDBOOT]
	set args [concat $args $P_PATHNAME=$DEFAULT_INSTALLPATH]

#	Run the method.  All output will be returned in $results.
	return [apm $MODE $C_CLASS $M_SHAREFS $server $args]
}




#################### cd.reset_notify ###################
#
#	Notifier for the RESET button in the CD DEVICE popup
#
proc cd.reset_notify {item} {

	global cd_externs;	eval $cd_externs

	WSet $item -callback_err
	set_item_value cd.device_path $cd_device_path
}
