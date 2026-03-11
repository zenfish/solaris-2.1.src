#
#ident	"@(#)add_client.t	1.13	92/09/08 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#


# Script for implementing the Add Printer Client Popup.
# Make sure this file is `sourced' AFTER add.t


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.
 
# Labels for Modify Printer window
set EDIT_ADD_REMOTE		{Access to Remote Printer}
set CL_BANNER_LABEL		[concat $TOOL_NAME: $EDIT_ADD_REMOTE]
set CL_APPLY_LABEL		{Add}
set CL_RESET_LABEL		{Reset}
set CL_PRTNAME_LABEL		$ADD_PRTNAME_LABEL
set CL_PRTSERVER_LABEL		$ADD_PRTSERVER_LABEL
set CL_PRTCLIENT_LABEL		{Printer Client:}
set CL_COMMENT_LABEL		$ADD_COMMENT_LABEL
set CL_BSD_SERVER_LABEL		{Print Server OS:}
set CL_BSD_SERVER		{BSD}
set CL_NON_BSD_SERVER		{System V}
set CL_SYSDEFAULT_LABEL		$ADD_SYSDEFAULT_LABEL
set CL_CONTENTS_INFO_1		{List the kinds of data your}
set CL_CONTENTS_INFO_2		{remote printer can accept.}
set CL_CONTENTS_INFO_3		{Choose "any" to defer all}
set CL_CONTENTS_INFO_4		{software filtering to the}
set CL_CONTENTS_INFO_5		{remote server system.}
set CL_CONTENTS_INFO_6		{}
set CL_SYSDEFAULT_YES		$ADD_SYSDEFAULT_YES
set CL_SYSDEFAULT_NO		$ADD_SYSDEFAULT_NO
set CL_WAIT			{Adding information...}
set CL_FAILED 			{}
set CL_SUCCEEDED		{}
set CL_OK_UPDATING_LIST		{Adding complete}

set CL_MISSING_REQUIRED		$ADD_MISSING_REQUIRED


########### END OF CONSTANT SECTION ######################

set CL_TEXT_DISPLAY_LENGTH	$ADD_TEXT_DISPLAY_LENGTH
set CL_SYSDEFAULT_CHOICES	$ADD_SYSDEFAULT_CHOICES
set CL_SYSDEFAULT_TOKENS	$ADD_SYSDEFAULT_TOKENS

set CL_BSD_SERVER_CHOICES	[concat \
	[list $CL_BSD_SERVER] \
	[list $CL_NON_BSD_SERVER] \
]
set CL_BSD_SERVER_TOKENS		[concat \
	$V_BSD_PRT_SERVER \
	$V_NONBSD_PRT_SERVER \
]

# Default values.  You can change these to suit your needs.  Defaults
# for lists that appear in menus and finite choice lists should be
# specified via reference to a constant which MUST also be a member of
# the list.  Defaults for text items can be anything you want.
set DEFAULT_BSD_SERVER		$CL_BSD_SERVER


set client_popup_created	0

# Initial values each time the Print Client window is exposed.  Used
# to backup values when the Reset button is hit.
set client_printername		{}
set client_print_server		{}
set client_comment		{}
set client_bsd_server		0
set client_sysdefault		0


set client_externs \
{global	CL_BANNER_LABEL		CL_APPLY_LABEL \
	CL_RESET_LABEL		CL_PRTNAME_LABEL \
	CL_PRTSERVER_LABEL	CL_COMMENT_LABEL \
	CL_SYSDEFAULT_LABEL	CL_MISSING_REQUIRED \
	CL_SYSDEFAULT_YES	CL_SYSDEFAULT_NO \
	CL_WAIT			CL_FAILED \
	CL_SUCCEEDED		CL_OK_UPDATING_LIST \
	CL_BSD_SERVER_LABEL	CL_BSD_SERVER_CHOICES \
	CL_BSD_SERVER_TOKENS	CL_BSD_SERVER \
	CL_NON_BSD_SERVER	CL_TEXT_DISPLAY_LENGTH \
	CL_SYSDEFAULT_CHOICES	CL_SYSDEFAULT_TOKENS \
	CL_PRTCLIENT_LABEL	\
	CL_CONTENTS_INFO_1	CL_CONTENTS_INFO_2 \
	CL_CONTENTS_INFO_3	CL_CONTENTS_INFO_4 \
	CL_CONTENTS_INFO_5	CL_CONTENTS_INFO_6 \
	\
	DEFAULT_BSD_SERVER	\
	\
	client_printername	client_print_server \
	client_comment		client_sysdefault \
	client_popup_created	client_bsd_server \
}



######################## PROCEDURES ###############################




#################### client_notify ###################
#
#	Notify proc for Adding a Print Client to some printer
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu.
#
proc add_client_notify {item} {

	global client_externs;	eval $client_externs
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs
	global main_externs;	eval $main_externs

	WSet frame -leftfooter {}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$client_popup_created && [WGet client_popup -visible]} {
		WSet client_popup -visible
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

#	Create the client properties sheet
	create_client_popup
	WSet client_popup -pin_in -leftfooter {}


#	***Set Default Values for adding a printer client***

	set_item_value client.printername {}
	set_item_value client.print_server {}
	set_item_value client.comment {}
	set_item_value client.print_client $current_system

	set_item_value client.bsd_server \
		[lsearch $CL_BSD_SERVER_CHOICES $DEFAULT_BSD_SERVER]

	if {$default_printer == $NO_DEFAULT || $default_printer == $UNKNOWN} {
			set_item_value client.system_default \
			[lsearch $CL_SYSDEFAULT_CHOICES $CL_SYSDEFAULT_YES]
	} else {
			set_item_value client.system_default \
			[lsearch $CL_SYSDEFAULT_CHOICES $CL_SYSDEFAULT_NO]
	}

#	Take a snapshot of all default values
	backup_client_popup

	anchor_footers
	set input_focus {}

	set_all_windows $windows !busy
	WSet client_popup -visible
}




#################### client.reset_notify ###################
#
#	Notify procedure for Add Printer Client `Reset' button
#
proc client.reset_notify {item} {

	global client_externs;	eval $client_externs
	global global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet $item -callback_err

	set_item_value client.printername	$client_printername
	set_item_value client.print_server	$client_print_server
	set_item_value client.comment		$client_comment
	set_item_value client.bsd_server	$client_bsd_server
	set_item_value client.system_default 	$client_sysdefault

	set_all_windows $windows !busy

}



#################### client.help_notify ###################
#
#	Notify proc for Help button in Add Printer Client popup
#
proc client.help_notify {item} {
	helpopen $item {printer.hh:9 #prtmgr.addclient}
	return
}



#################### client.apply_notify ###################
#
#	Notify proc for apply button in Add Client properties sheet
#
proc client.apply_notify {item} {

	global client_externs;	eval $client_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs


	set_all_windows $windows busy
	WSet client_popup -leftfooter $CL_WAIT
	set required {}
	set args {}


#	*** Set up method input parameters ***

#	PRINTERNAME
	set args [concat $args $P_PRINTERNAME=[WGet client.printername -value]]
	if ![string length [WGet client.printername -value]] {
		set required [concat $required `[string trimright \
				[WGet client.printername -label] ":"]']
	}

#	PRINT SERVER
	set prthost [WGet client.print_server -value]
	set args [concat $args $P_PRINTERHOST=$prthost]
	if ![string length [WGet client.print_server -value]] {
		set required [concat $required `[string trimright \
				[WGet client.print_server -label] ":"]']
	}

#	COMMENT
	set args [concat $args [list $P_COMMENT=[concat [WGet client.comment -value]]]]
# 	based on feedback from early access, do not require an entry in comment field

#	Error if required values aren't specified.
	if [string length $required] {
		set msg [format $CL_MISSING_REQUIRED $required]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet client_popup -leftfooter {}
		set_all_windows $windows !busy
		return
	}

	set required {}

#	PRINT CLIENT
	set args [concat $args $P_PRINTERCLIENT=$current_system]


#	SYSTEM DEFAULT
	set args [concat $args $P_DEFAULT_PRINTER=[lindex \
		$CL_SYSDEFAULT_TOKENS [WGet client.system_default -value]]]

#	BSD SERVER
	set args [concat $args $P_BSD_SERVER=[lindex $CL_BSD_SERVER_TOKENS \
				[WGet client.bsd_server -value]]]


#	Run the method.  All output will be returned in $results.
	set execution_host $LOCALHOST
	set results [apm $MODE $C_CLASS $M_ADD_CLIENT \
				$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results
		WSet client_popup -leftfooter $CL_FAILED
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}

#	*** SUCCESS, new client was added ***

#	Update scrolling list and re-sort.
#	Format new printer entry for scrolling list.
	set new_printer [format $LIST_FORMAT \
		[WGet client.printername -value] \
		[WGet client.print_server -value] \
		[WGet client.comment -value]]

#	Find out where in the sorted list to insert new printer
	for {set i 0} {$i < [llength $printer_list]} {incr i} {
		if {[string compare $new_printer \
			     [lindex [lindex $printer_list $i] 0]] <= 0} {
			break
		}
	}

#	Insert new printer into the sorted list.  Need to be careful
#	about special case insert into beginning/end of list.
	if {$i == 0} {
		set printer_list [concat [list $new_printer] $printer_list]
	} else { if {$i == [llength $printer_list]} {
		lappend printer_list $new_printer
	} else {
		set printer_list [concat \
			[lrange $printer_list 0 [expr $i-1]] \
			[list $new_printer] \
			[lrange $printer_list $i end]]
	}}

#	Apply new list to the display.
	WSet mainlist -choice_strings $printer_list -exclusive -!choose_none


#	For best user feedback, automatically select the new host.
	hilite_selection mainlist $i

#	A selection implies activate of edit functions.
	set_edit_functions active

#	Except for a few values that should be unique with respect to
#	identifying a printer, we'll leave all other values alone and
#	let them be the defaults for adding another printer client (this works
#	only if the popup is pinned, otherwise clicking on "Add Client" again
#	yields the real defaults.

	set_item_value client.printername {}
	set_item_value client.print_server {}
	set_item_value client.comment {}

#	In case the default printer changed:
	if {[lindex $CL_SYSDEFAULT_CHOICES \
		[WGet client.system_default -value]] \
		 == $CL_SYSDEFAULT_YES} {
		do_rightfooter
	}

	WSet client_popup -leftfooter $CL_SUCCEEDED
	set_all_windows $windows !busy
}




#################### create_client_popup ###################
#
#	Procedure to create the Add Client popup.
#
#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the window is set to vertical orientation.
#
proc create_client_popup {} {

	global client_externs;	eval $client_externs
	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs
	global add_externs;	eval $add_externs

#	Check to see if the popup was already created.
	if $client_popup_created {
		return
	}

#	Create popup.
	WCreate popup -id client_popup -owner frame -vertical \
		-help [help client_popup] -footer_on \
		-label $CL_BANNER_LABEL

	lappend windows client_popup
	anchor_footers

	WCreate text -id client.print_client -owner client_popup \
		-display $CL_TEXT_DISPLAY_LENGTH -store 64 \
		-help [help client.print_client] \
		-y [WRow client_popup 1] \
		-read_only -!underlined \
		-label $CL_PRTCLIENT_LABEL

	WCreate text -id client.printername -owner client_popup \
		-display $CL_TEXT_DISPLAY_LENGTH \
		-help [help client.printername] -store 14 \
		-label $CL_PRTNAME_LABEL

	WCreate text -id client.print_server -owner client_popup \
		-display $CL_TEXT_DISPLAY_LENGTH -store 64 \
		-help [help client.printer_server] \
		-label $CL_PRTSERVER_LABEL

	WCreate text -id client.comment -owner client_popup \
		-help [help client.comment] \
		-display $CL_TEXT_DISPLAY_LENGTH -store 256 \
		-label $CL_COMMENT_LABEL

	WCreate choice -id client.bsd_server -owner client_popup \
		-label $CL_BSD_SERVER_LABEL -help [help client.bsd_server] \
		-choice_strings $CL_BSD_SERVER_CHOICES

	WCreate choice -id client.system_default -owner client_popup \
		-label $CL_SYSDEFAULT_LABEL -help [help client.system_default] \
		-choice_strings $CL_SYSDEFAULT_CHOICES


	WCreate button -id client.apply -owner client_popup \
		-callback client.apply_notify \
		-help [help client.apply] \
		-label $CL_APPLY_LABEL

	WSet client_popup -horizontal

	WCreate button -id client.reset -owner client_popup \
		-callback client.reset_notify \
		-help [help client.reset] \
		-label $CL_RESET_LABEL

	WCreate button -id client.help -owner client_popup \
		-callback client.help_notify \
		-help [help help_button] \
		-label $HELP_BUTTON_LABEL

	set y [expr {[WGet client.apply -y] + [WRows client_popup 2]}]
	WSet client.apply -y $y
	WSet client.reset -y $y
	WSet client.help -y $y


#	Popup is created, but we gotta make it OPENLOOK compliant
#	by right-justifying the panel item labels so that they
#	all line up with the longest label.
	align_panel_items client_popup \
		client.printername	client.print_server \
		client.comment		client.bsd_server \
		client.system_default 	client.print_client \

#	Now apply optimal horizontal fit.
	WSet client_popup -fit_width -fit_height

#	Center the action buttons.
	center_3buttons client_popup client.apply client.reset client.help

	set client_popup_created 1
}




#################### backup_client_popup ###################
#
#	Procedure to backup values for the Add Client window, so
#	they can easily be reset upon click on the "Reset" button.
#
proc backup_client_popup {} {

	global client_externs;	eval $client_externs

	set client_printername	[WGet client.printername    -value]
	set client_print_server	[WGet client.print_server   -value]
	set client_comment	[WGet client.comment        -value]
	set client_bsd_server	[WGet client.bsd_server	    -value]
	set client_sysdefault	[WGet client.system_default -value]
}
