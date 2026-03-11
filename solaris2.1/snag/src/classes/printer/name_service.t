#
#ident	"@(#)name_service.t	1.13	92/10/29 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Show Naming Service printers popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.  Eventually, the actually default strings
# will be pumped thru a gettext() interface so that we are fully
# internationalized and displayable text can be localized.

# Labels for Name Service selection window
set NS_BANNER_LABEL		[concat $TOOL_NAME: Show NIS+ Printers]
set NS_DOMAIN_LABEL		{NIS+ Domain Name:}
set NS_POPUP_APPLY		{Apply}
set NS_POPUP_RESET		{Reset}
set NS_REPLACE_YES		{Replace}
set NS_REPLACE_NO		{Cancel}
set NISPLUS			{NIS+}

set NS_LIST_WAIT		{Loading...}
set NS_LIST_FAILED		{}
set NS_LIST_SUCCEEDED		{}


set NS_REPLACE \
{The contents of the scrolling list will be replaced with the contents \
of the selected %s.  Do you want to continue?\
}


set NS_MISSING_DOMAIN \
{You did not specify a value for the field labeled `%s'. \
Please enter a value and try again.\
}

########### END OF CONSTANT SECTION ######################




######### INITIALIZE GLOBAL VARIABLES #############

set ns_popup_created	0
set min_ns_popup_width		0
set min_ns_popup_height		0
set ns_popup_width		0
set ns_popup_height		0

# External declarations for Name Service functionality,
set ns_externs \
{global	NS_BANNER_LABEL		NS_DOMAIN_LABEL \
	NS_POPUP_APPLY 		NS_POPUP_RESET \
	NS_LIST_WAIT		NISPLUS	\
	NS_LIST_FAILED		NS_LIST_SUCCEEDED \
	NS_REPLACE \
	NS_REPLACE_YES		NS_REPLACE_NO \
	NS_MISSING_DOMAIN \
	\
	nisprinter_list \
	ns_popup_created	\
	min_ns_popup_height	\
	min_ns_popup_width	\
	ns_popup_width	\
	ns_popup_height	\
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################


#################### update_nis_list ###################
#
#	procedure used for updating the list of NIS+
#	printers. This list only needs to be updated
#	if the list is displayed while an add/modify/delete
#	is being done.
#
proc update_nis_list {item function} {
	global	ns_externs;	eval $ns_externs
	global	global_externs;	eval $global_externs

	if {!$ns_popup_created || ![WGet ns_popup -visible]} {
		return
	}
	if ![string compare $function add] {
#	We were requested to do an add
		for {set i 0} {$i < [llength $nisprinter_list]} {incr i} {
			set trial_printer [lindex [lindex $nisprinter_list $i] 0]
			if {[string compare $item $trial_printer] < 0} {
				break
			}
#	If the printer is already there, don't do anything
			if {[string compare [lindex $item 0] \
				$trial_printer] == 0} {
				return
			}
		}

		if {$i == 0} {
			set nisprinter_list [concat [list $item] $nisprinter_list]
		} else { if {$i == [llength $nisprinter_list]} {
			lappend nisprinter_list $item
		} else {
			set nisprinter_list [concat \
				[lrange $nisprinter_list 0 [expr $i-1]] \
				[list $item] \
				[lrange $nisprinter_list $i end]]
		}}
		WSet ns.prtlist -choice_strings $nisprinter_list -non-exclusive -choose_none
		return
	}
	if ![string compare $function delete] {

#	We were requested to do a delete
#	We can get here from either modify or delete.
#	In the case of modify, we have a three item list
#	and we only want the printer name. In the case
#	of delete, we have only the printer name.

		if {[llength $item] > 1} {
			set item [lindex $item 0]
		}
		set i [lcsearch $nisprinter_list $item 0]
		if {$i < 0} {
			return
		}
		if {$i == 0} {
			set nisprinter_list [lrange $nisprinter_list 1 end]
		} else { if {$i == [expr [llength $nisprinter_list]-1]} {
			set nisprinter_list [lrange $printer_list 0 [expr $i-1]]
		} else {
			set nisprinter_list [concat \
				[lrange $nisprinter_list 0 [expr $i-1]] \
				[lrange $nisprinter_list [expr $i+1] end]]
		}}
		WSet ns.prtlist -delete $i -non-exclusive -choose_none
	}
}


#################### display_name_service_popup ###################
#
#	Generic utility for display the Name Service
#	selection window.  If not created, then create
#	it, otherwise simply make it visible.  Also get
#	rid of any outstanding message in footer.
#
proc display_name_service_popup {item} {
	global	ns_externs;	eval $ns_externs
	global	global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet frame -leftfooter {}
	if !$ns_popup_created {
		create_ns_popup
	}
	ns.apply_notify ns.apply
	WSet ns_popup -pin_in -visible
	set_all_windows $windows !busy
#	WSet ns_popup -callback ns_frame_interpose
}


#################### frame_interpose ###################
#
#	Base frame event interpose function.  Used for receiving
#	certain frame events that might require application-specific
#	action, such as scrolling list resizing.
#
proc ns_frame_interpose {client event} {

	global ns_externs;	eval $ns_externs

#	No need to process events at program startup, as we set
#	the default size at startup.  That is, only look at user-generated
#	events.  The user can't generate an event if the client isn't mapped.
#	So simply return "done", even though we are really ignoring the
#	event.
#	if ![WGet $client -mapped] { return {done} }

#	Ignore all but window resize events
	if [string compare $event {resize}] { return {ignored} }

#	Check dimensions against previous dimensions.  Ignore
#	the event if nothing changed.
	if {[WGet ns_popup -width] == $ns_popup_width && \
	    [WGet ns_popup -height] == $ns_popup_height} {
		return {ignored}
	}

#	Set all subwindows to have the same new width as the frame,
#	but not to shrink below the minimum width.
	set width [MAX $min_ns_popup_width [WGet ns_popup -width]]
	WSet ns_popup  -width $width

#	Set height for the scroll list panel to be either the computed value
#	based on the new frame size, or it's minimum height, whichever is
#	larger.
#	set height [expr {[WGet ns_popup -height] - [WGet ns_popup -height]}]
	set height [WGet ns_popup -height]
	incr height -2
	WSet ns_popup -height [MAX $height $min_ns_popup_height]

#	Expand scrolling list to panel border, with adjustment for scrollbar.
	WSet ns.prtlist -width [expr {[WGet ns_popup -width] - [WCol ns_popup 5]}]

#	Compute height of scroll list so that it fits within the new
#	height of it's parent panel.
	set height [expr {[WGet ns_popup -height] - [WGet ns.prtlist -y]}]

#	Compute the number of rows that'll fit within this height.
	set numrows [expr {$height / [WGet ns.prtlist -row_height]}]
	set numrows [incr numrows -1]
	if {$numrows <= 0} {set numrows 1}

#	Set number of displayable rows, and apply optimal panel fit.
	WSet ns.prtlist -rows $numrows
	WSet ns_popup -fit_height

#	Optimal window fit for frame and remember the dimensions.
	WSet ns_popup -fit_width -fit_height
	set frame_width [WGet ns_popup -width]
	set frame_height [WGet ns_popup -height]

#	Rewrite existing footers.
	anchor_footers

#	Now ensure that the right edge of the icon aligns with the
#	scrollbar.
#	set x [expr {[WGet ns_popup -width] - [WCols ns_popup 2]}]
#	set x [expr {$x - [WGet icon_msg -width]}]
#	set minx [expr {[WGet goto_text -x] + \
#			[WCols ns_popup [WGet goto_text -display]]}]
#	set minx [expr {$minx + [WCol ns_popup 2]}]
#	set x [MAX $x $minx]
#	WSet icon_msg -x $x
	return {done}

}



#################### create_ns_popup ###################
#
#	Create the Name Service selection popup.
#
#
proc create_ns_popup {} {
	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs

#	Flag to indicate whether or not to align the domain name
#	labels as per OL requirement.
	set align_em 0

	WCreate popup -id ns_popup -owner frame -label $NS_BANNER_LABEL \
		-vertical -footer -help [help ns_popup]

	lappend windows ns_popup

#	We'll start the layout in column 2
	set ns_left_margin 20
	set top_margin 1
	set row [expr $top_margin+2]

#	Create Domain Name choice:
	WCreate text -id ns.domainname -owner ns_popup \
		-display 20 -store 256 -label $NS_DOMAIN_LABEL \
		-x $ns_left_margin \
		-y [WRow ns_popup 1] \
		-value [exec domainname] \
		-help [help ns.domainname]

#	Create Labels for the scrolling list
	WCreate message -id nslist_label1 -owner ns_popup -bold \
		-help [help ns_popup] \
		-x $ns_left_margin -label $PRINTER_LIST_NAME_LABEL

	set dy [expr {[lindex [WGet ns_popup -fontsize {A}] 1] * 3}]
	WSet nslist_label1 -y [expr {[WGet ns.domainname -y] +$dy}]

	WSet ns_popup -horizontal
	WCreate message -id nslist_label2 -owner ns_popup -bold \
		-help [help ns_popup] \
		-x [expr {[WGet nslist_label1 -x] + [WCols ns_popup 16]}] \
		-label $PRINTER_LIST_HOST_LABEL
	WCreate message -id nslist_label3 -owner ns_popup -bold \
		-help [help ns_popup] \
		-x [expr {[WGet nslist_label2 -x] + [WCols ns_popup 20]}] \
		-label $PRINTER_LIST_COMMENT_LABEL
	WSet ns_popup -vertical

	WCreate scroll_list -id ns.prtlist -owner ns_popup -rows 1 \
		-read_only -exclusive -width [WCol ns_popup 50] \
		-x $ns_left_margin

	set dy [expr {[lindex [WGet ns_popup -fontsize { }] 1] / 2}]
	set dy [expr {[lindex [WGet ns_popup -fontsize { }] 1] +$dy}]
	WSet ns.prtlist -y [expr {[WGet nslist_label1 -y] +$dy}]

#	set overlap [expr {[lindex [WGet ns_popup -fontsize { }] 1] / 3}]
#	WSet ns.prtlist -y [expr {[WGet ns.prtlist -y] + $overlap}]

	WSet ns_popup -fit_width -fit_height

	WSet ns.prtlist -rows 7
	WSet ns_popup -fit_height

	WCreate button -id ns.apply -owner ns_popup \
		-callback ns.apply_notify \
		-label $NS_POPUP_APPLY -help [help ns.apply]

	WSet ns_popup -horizontal

	WCreate button -id ns.reset -owner ns_popup \
		-callback ns.reset_notify \
		-label $NS_POPUP_RESET -help [help ns.reset]

	WCreate button -id ns.help -owner ns_popup \
		-callback ns.help_notify \
		-label $HELP_BUTTON_LABEL -help [help help_button]

	set y [expr {[WGet ns.apply -y] + [WRows ns_popup 1]}]
	WSet ns.apply -y $y
	WSet ns.reset -y $y
	WSet ns.help -y $y

	set min_ns_popup_width [WGet ns_popup -width]

	set frame_width [WGet ns_popup -width]
	set frame_height [WGet ns_popup -height]

#	Make OL-compliant, if desired.
	align_panel_items ns.domainname

	WSet ns_popup -fit_width -fit_height
	center_3buttons ns_popup ns.apply ns.reset ns.help

	set min_ns_popup_height [WGet ns_popup -height]

	set ns_popup_created 1
}




#################### ns.reset_notify ###################
#
#	Notify procedure for the Name Service popup Reset button.
#	Restore displayed values from backed up variables.
#
proc ns.reset_notify {item} {
	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs

	set_item_value ns.domainname $current_domain
}



#################### ns.help_notify ###################
#
#	Notify proc for Help button in Show NIS+ Printers popup
#
proc ns.help_notify {item} {
	helpopen $item {printer.hh:1 #prtmgr.show}
	return
}



#################### ns.apply ###################
#
#	Notice proc for Apply button in Name Service popup
#	window.  It archives applied values from the windows
#	objects, and loads the specified printers (if requested)
#	for the specified domain.
#
proc ns.apply_notify {item} {

	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs
	global modify_externs;	eval $modify_externs

	set_all_windows $windows busy

#	Make sure a domain name is provided
	set current_domain [WGet ns.domainname -value]
	if ![string compare $current_domain {}] {
		set msg [format $NS_MISSING_DOMAIN \
			[string trimright $NS_DOMAIN_LABEL ":"]
		]
		display_errmsg $item $msg
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}

	set err [load_all $item [WGet ns.domainname -value]]
	if $err {
		WSet $item -callback_err
		set_all_windows $windows !busy
#		WSet frame -callback frame_interpose
		return
	}

	anchor_footers
#	set_edit_functions inactive

	set_all_windows $windows !busy


}



#################### load_all ###################
#
#	Procedure for retrieving and displaying all printers from
#	the selected domain.  Invoked when you click on
#	the Apply button in the Name Service selection window.
#
#	Input:
#		`item' is the ID of the button that was pressed
#		to invoke this load function.
#
#		`ns_value' is the index of the selected name service
#		in the name service lists.
#
proc load_all {item ns_value} {

	global ns_externs;	eval $ns_externs
	global method_externs;	eval $method_externs
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

	WSet ns_popup -leftfooter $NS_LIST_WAIT


#	Clear selection if there is one
	unhilite_selection ns.prtlist
#	For the heck of it, make sure entry zero in the list is not selected.
	WSet ns.prtlist -unselect 0

#	*** Setup method input parameters ***

#	NAMING SERVICE
	set args [concat $P_DOMAIN=$ns_value]

#	DOMAIN NAME is always for NIS+, so we execute locally
	set execution_host $LOCALHOST

#	Run the method.  All output will be returned in $results.
	set filters [concat $P_PRINTERNAME $P_PRINTERHOST $P_COMMENT]
	set results [apm $MODE -a $filters $C_CLASS $M_LIST_NIS_PRINTERS \
			$execution_host $args]


#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results

		WSet ns_popup -leftfooter $NS_LIST_FAILED

		return 1
	}

#	Otherwise success, set scrolling list to contain new list of systems.

#	Sort the list
	set nisprinter_list [exec /bin/sort +0 -1 << $results]

	foreach printer $nisprinter_list {
		lappend list [format $LIST_FORMAT \
			[lindex $printer 0] \
			[lindex $printer 1] \
			[lrange $printer 2 end]]
	}

	set nisprinter_list $list

#	Create new scroll list entries.
	WSet ns.prtlist -choice_strings $nisprinter_list -non-exclusive \
		-choose_none -unselect 0

#	Indulge in a little bragging!
	WSet frame -leftfooter $NS_LIST_SUCCEEDED
	WSet ns_popup -leftfooter {}

	return 0
}
