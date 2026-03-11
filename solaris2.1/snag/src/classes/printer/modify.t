#
#ident	"@(#)modify.t	1.20	92/08/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#


# Script for implementing the Modify Printer Popup.
# Make sure this file is `sourced' AFTER add.t


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.
 
# Labels for Modify Printer window
set MOD_BANNER_LABEL		[concat $TOOL_NAME: Modify Printer]
set MOD_APPLY_LABEL		{Apply}
set MOD_RESET_LABEL		{Reset}
set MOD_PRTNAME_LABEL		$ADD_PRTNAME_LABEL
set MOD_PRTSERVER_LABEL		$ADD_PRTSERVER_LABEL
set MOD_PRTTYPE_LABEL		$ADD_PRTTYPE_LABEL
set MOD_SERIAL_LABEL		$ADD_SERIAL_LABEL
set MOD_COMMENT_LABEL		$ADD_COMMENT_LABEL
set MOD_UACCESS_LABEL		$ADD_UACCESS_LABEL
set MOD_SYSDEFAULT_LABEL	$ADD_SYSDEFAULT_LABEL
set MOD_CONTENTS_LABEL		$ADD_CONTENTS_LABEL
set MOD_PBANNER_LABEL		$ADD_PBANNER_LABEL
set MOD_FAULT_LABEL		$ADD_FAULT_LABEL
set MOD_NS_SCOPE_LABEL		$ADD_NS_SCOPE_LABEL
set MOD_PBANNER_ALWAYS		$ADD_PBANNER_ALWAYS
set MOD_PBANNER_USER		$ADD_PBANNER_USER
set MOD_FAULT_WRITE		$ADD_FAULT_WRITE
set MOD_FAULT_MAIL		$ADD_FAULT_MAIL
set MOD_FAULT_NONE		$ADD_FAULT_NONE
set MOD_SYSDEFAULT_YES		$ADD_SYSDEFAULT_YES
set MOD_SYSDEFAULT_NO		$ADD_SYSDEFAULT_NO
set MOD_NS_SCOPE_YES		$ADD_NS_SCOPE_YES
set MOD_NS_SCOPE_NO		$ADD_NS_SCOPE_NO
set MOD_CONTENTS_PS		$ADD_CONTENTS_PS
set MOD_CONTENTS_SIMPLE		$ADD_CONTENTS_SIMPLE
set MOD_CONTENTS_BOTH		$ADD_CONTENTS_BOTH
set MOD_CONTENTS_NON		$ADD_CONTENTS_NONE
set MOD_CONTENTS_ANY		$ADD_CONTENTS_ANY
set MOD_GET_WAIT		{Retrieving information...}
set MOD_FAILED 			{}
set MOD_SUCCEEDED		{}
set MOD_PUTPRT_WAIT		{Modifying printer...}
set MOD_PUTCNFG_WAIT		{Modifying configuration...}
set MOD_OK_UPDATING_LIST	{Modification complete}
set MOD_PTYPE_PS		$ADD_PTYPE_PS
set MOD_PTYPE_OTHER		$ADD_PTYPE_OTHER
set MOD_EDIT_BUTTON_LABEL	$ADD_EDIT_BUTTON_LABEL
set MOD_EDIT_MENU_INSERT	$ADD_EDIT_MENU_INSERT
set MOD_EDIT_MENU_DELETE	$ADD_EDIT_MENU_DELETE


set MOD_MISSING_SERIAL_PORT 	$ADD_MISSING_SERIAL_PORT
set MOD_MISSING_REQUIRED	$ADD_MISSING_REQUIRED

set MOD_ENABLE_QUEUE_YES	{Yes}
set MOD_ENABLE_QUEUE_NO		{No}
set MOD_ACCEPT_JOBS_YES		{Yes}
set MOD_ACCEPT_JOBS_NO		{No}
set MOD_ENABLE_QUEUE_LABEL	{Enable Print Queue:}
set MOD_ACCEPT_JOBS_LABEL	{Accept Print Jobs:}

########### END OF CONSTANT SECTION ######################

set MOD_ENABLE_QUEUE_CHOICES	[concat \
	[list $MOD_ENABLE_QUEUE_YES] \
	[list $MOD_ENABLE_QUEUE_NO] \
]

set MOD_ACCEPT_JOBS_CHOICES	[concat \
	[list $MOD_ACCEPT_JOBS_YES] \
	[list $MOD_ACCEPT_JOBS_NO] \
]

set MOD_TEXT_DISPLAY_LENGTH	$ADD_TEXT_DISPLAY_LENGTH
set MOD_EDIT_MENU_CHOICES	$ADD_EDIT_MENU_CHOICES
set MOD_SYSDEFAULT_CHOICES	$ADD_SYSDEFAULT_CHOICES
set MOD_SYSDEFAULT_TOKENS	$ADD_SYSDEFAULT_TOKENS
set MOD_NS_SCOPE_CHOICES	$ADD_NS_SCOPE_CHOICES
set MOD_NS_SCOPE_TOKENS		$ADD_NS_SCOPE_TOKENS
set MOD_CONTENTS_CHOICES	$ADD_CONTENTS_CHOICES
set MOD_CONTENTS_TOKENS		$ADD_CONTENTS_TOKENS
set MOD_PBANNER_CHOICES		$ADD_PBANNER_CHOICES
set MOD_PBANNER_TOKENS		$ADD_PBANNER_TOKENS
set MOD_FAULT_CHOICES		$ADD_FAULT_CHOICES
set MOD_FAULT_TOKENS		$ADD_FAULT_TOKENS
set MOD_PTYPE_TOKENS		$ADD_PTYPE_TOKENS

set MOD_ENABLE_QUEUE_TOKENS	[concat \
	$V_ENABLE_QUEUE_YES \
	$V_ENABLE_QUEUE_NO \
	]

set MOD_ACCEPT_JOBS_TOKENS	[concat \
	$V_ACCEPT_JOBS_YES \
	$V_ACCEPT_JOBS_NO \
	]


set modify_items		{}
set modify_popup_created	0

# Initial values each time the Modify window is exposed.  Used
# to backup values when the Reset button is hit.
set modify_printername		{}
set modify_print_server		{}
set modify_comment		{}
set modify_serial_port		0
set modify_print_type		{}
set modify_contents		0
set modify_fault		0
set modify_sysdefault		0
set modify_banner		0
set modify_ns_scope		0
set modify_user			{}
set modify_uaccess		{}
set modify_enable_queue		{}
set modify_accept_jobs		{}


set modify_externs \
{global	MOD_BANNER_LABEL	MOD_APPLY_LABEL \
	MOD_RESET_LABEL		MOD_PRTNAME_LABEL \
	MOD_PRTSERVER_LABEL	MOD_PRTTYPE_LABEL \
	MOD_SERIAL_LABEL	MOD_COMMENT_LABEL \
	MOD_COMMENT_LABEL	MOD_UACCESS_LABEL \
	MOD_DOMDEFAULT_LABEL	MOD_CONTENTS_LABEL \
	MOD_SYSDEFAULT_LABEL	MOD_FAILED \
	MOD_SUCCEEDED		MOD_GET_WAIT \
	MOD_SYSDEFAULT_CHOICES	MOD_SYSDEFAULT_TOKENS \
	MOD_NS_SCOPE_CHOICES	MOD_NS_SCOPE_TOKENS \
	MOD_CONTENTS_CHOICES	MOD_CONTENTS_TOKENS \
	MOD_CONTENTS_PS	\
	MOD_CONTENTS_ANY	MOD_CONTENTS_SIMPLE \
	MOD_CONTENTS_BOTH	MOD_CONTENTS_NONE \
	MOD_PBANNER_LABEL	MOD_PBANNER_CHOICES \
	MOD_PBANNER_TOKENS	MOD_FAULT_LABEL \
	MOD_FAULT_CHOICES	MOD_PBANNER_USER \
	MOD_PBANNER_ALWAYS	MOD_FAULT_WRITE \
	MOD_FAULT_MAIL		MOD_FAULT_NONE \
	MOD_FAULT_TOKENS	MOD_SYSDEFAULT_YES \
	MOD_SYSDEFAULT_NO	MOD_TEXT_DISPLAY_LENGTH \
	MOD_PTYPE_PS		MOD_PTYPE_OTHER \
	MOD_EDIT_BUTTON_LABEL	MOD_EDIT_MENU_INSERT \
	MOD_EDIT_MENU_DELETE	MOD_EDIT_MENU_CHOICES \
	MOD_NS_SCOPE_LABEL	MOD_PTYPE_TOKENS \
	MOD_MISSING_SERIAL_PORT	MOD_MISSING_REQUIRED \
	MOD_PUTPRT_WAIT		MOD_PUTCNFG_WAIT \
	MOD_NS_SCOPE_YES \
	MOD_ENABLE_QUEUE_TOKENS	MOD_ACCEPT_JOBS_TOKENS \
	MOD_ENABLE_QUEUE_YES	MOD_ENABLE_QUEUE_NO \
	MOD_ACCEPT_JOBS_YES	MOD_ACCEPT_JOBS_NO \
	MOD_ENABLE_QUEUE_LABEL	MOD_ACCEPT_JOBS_LABEL \
	MOD_ENABLE_QUEUE_CHOICES MOD_ACCEPT_JOBS_CHOICES \
	\
	modify_other_ports \
	modify_popup_created	modify_printername \
	modify_print_server	modify_comment \
	modify_serial_port	modify_print_type \
	modify_contents		modify_fault \
	modify_sysdefault	modify_banner \
	modify_ns_scope		modify_user \
	modify_uaccess		modify_items \
	modify_enable_queue	modify_accept_jobs \
}



######################## PROCEDURES ###############################




#################### modify_notify ###################
#
#	Notify proc for Modifying a printer.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu,
#	or even the ID for the scroll list in the case of a
#	double-click.
#
proc modify_notify {item} {

	global modify_externs;	eval $modify_externs
	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs
	global method_externs;	eval $method_externs
	global add_externs;	eval $add_externs

	set_all_windows $windows busy
	if ![string compare $item mainlist] {
		set focus_object $item
	} else {
		set focus_object edit_button
	}

	set modifyprinter [get_printer [lindex $selection(mainlist) 0] \
				$focus_object]
	if {$errno != 0} {
		WSet frame -leftfooter $MOD_FAILED
		set_all_windows $windows !busy
		return
	}

#	Destroy all items in the Modify window.
	foreach obj $modify_items {
		WDestroy $obj
	}
	set modify_items {}

#	Create the window, if not already exists.
	if !$modify_popup_created {
		WCreate popup -id modify_popup -owner frame \
			-help [help modify_popup] -footer_on \
			-label $MOD_BANNER_LABEL

		lappend windows modify_popup
		anchor_footers
		set modify_popup_created 1
	}
	WSet modify_popup -pin_in -leftfooter {} -vertical

#	PRINTER NAME
	set arg [row_value $modifyprinter $P_PRINTERNAME]
	WCreate text -id modify.printername -owner modify_popup \
		-display $MOD_TEXT_DISPLAY_LENGTH -invisible \
		-help [help modify.printername] -store 14 \
		-y [WRow modify_popup 1] -value $arg \
		-label $MOD_PRTNAME_LABEL -read_only -!underlined

	set modify_items [lappend modify_items modify.printername]

#	PRINT SERVER
	set arg [row_value $modifyprinter $P_PRINTERHOST]
	WCreate text -id modify.print_server -owner modify_popup \
		-display $MOD_TEXT_DISPLAY_LENGTH -invisible \
		-help [help modify.print_server] \
		-read_only -!underlined -value $arg \
		-store 64 -label $MOD_PRTSERVER_LABEL

	set modify_items [lappend modify_items modify.print_server]

#	COMMENT
	set arg [row_value $modifyprinter $P_COMMENT]
	WCreate text -id modify.comment -owner modify_popup \
		-help [help modify.comment] -value $arg -invisible \
		-display $MOD_TEXT_DISPLAY_LENGTH -store 256 \
		-label $MOD_COMMENT_LABEL

	set modify_items [lappend modify_items modify.comment]


#	SERIAL PORT 
	set arg [check [row_value $modifyprinter $P_PORT]]
	if [llength $arg] {
		set modify_other_ports [check [row_value $modifyprinter $P_ALT_PORTS]]
		if ![llength $modify_other_ports] {
			WCreate text -id modify.serial_port -owner modify_popup \
				-display $MOD_TEXT_DISPLAY_LENGTH -invisible \
				-help [help modify.serial_port] -value $arg \
				-read_only -!underlined \
				-store 16 -label $MOD_SERIAL_LABEL

		} else {
			WCreate stack -id modify.serial_port -owner modify_popup \
				-help [help modify.serial_port] \
				-invisible \
				-callback modify_port_notify \
				-label $MOD_SERIAL_LABEL
			set modify_other_ports [split $modify_other_ports ,]
			set i [lsearch $modify_other_ports $arg]
			if {$i < 0} {
				lappend modify_other_ports $arg
				set i [lsearch $modify_other_ports $arg]
			}
			lappend modify_other_ports $ADD_PTYPE_OTHER
			WSet modify.serial_port -choice_strings $modify_other_ports -value $i -active
		}
		set modify_items [lappend modify_items modify.serial_port]
	}

#	PRINTER TYPE
	set arg [row_value $modifyprinter $P_PRINTER_TYPE]
	WCreate text -id modify.print_type -owner modify_popup \
		-help [help modify.print_type] -invisible \
		-read_only -!underlined -value $arg \
		-display $MOD_TEXT_DISPLAY_LENGTH -store 16 \
		-label $MOD_PRTTYPE_LABEL

	set modify_items [lappend modify_items modify.print_type]

#	FILE CONTENTS
	set arg [row_value $modifyprinter $P_FILE_CONTENTS]
	regsub -all {[ 	][ 	]*} $arg {} arg
	if {[string length $arg] == 0 || [string match {*"*} $arg]} {
		set arg [expr $V_NONE]
	}
	set i [lsearch $MOD_CONTENTS_TOKENS $arg]
	set i [MAX $i 0]
	WCreate stack -id modify.file_contents -owner modify_popup \
		-label $MOD_CONTENTS_LABEL -help [help modify.file_contents] \
		-choice_strings $MOD_CONTENTS_CHOICES -value $i -invisible

	set modify_items [lappend modify_items modify.file_contents]

#	FAULT NOTIFICATION
	set arg [check [row_value $modifyprinter $P_FAULT_NOTIFY]]
	if [llength $arg] {
		set i [lsearch $MOD_FAULT_TOKENS $arg]
		WCreate stack -id modify.fault -owner modify_popup \
			-label $MOD_FAULT_LABEL -help [help modify.fault] \
			-value $i -invisible \
			-choice_strings $MOD_FAULT_CHOICES

		set modify_items [lappend modify_items modify.fault]
	}

#	SYSTEM DEFAULT
	set arg [check [row_value $modifyprinter $P_DEFAULT_PRINTER]]
	set i [lsearch $MOD_SYSDEFAULT_TOKENS $arg]
	set i [MAX $i 0]
	WCreate choice -id modify.system_default -owner modify_popup \
		-invisible \
		-label $MOD_SYSDEFAULT_LABEL -help [help modify.system_default] \
		-choice_strings $MOD_SYSDEFAULT_CHOICES -value $i
	set modify_items [lappend modify_items modify.system_default]

#	PRINT BANNER
	set arg [check [row_value $modifyprinter $P_BANNER]]
	if [llength $arg] {
		set i [lsearch $MOD_PBANNER_TOKENS $arg]
		WCreate choice -id modify.banner -owner modify_popup \
			-invisible \
			-label $MOD_PBANNER_LABEL -help [help modify.banner] \
			-choice_strings $MOD_PBANNER_CHOICES -value $i

		set modify_items [lappend modify_items modify.banner]
	}

#	NAME SERVICE SCOPE
	set arg [check [row_value $modifyprinter $P_NS_SCOPE]]
	if [llength $arg] {
		set i [lsearch $MOD_NS_SCOPE_TOKENS $arg]
		WCreate choice -id modify.ns_scope -owner modify_popup \
			-label $MOD_NS_SCOPE_LABEL -help [help modify.ns_scope] \
			-invisible -value $i \
			-choice_strings $MOD_NS_SCOPE_CHOICES

		set modify_items [lappend modify_items modify.ns_scope]
#	If not a client of NIS+, grey out button
		set return_code [catch {exec /usr/lib/nis/nisshowcache} rc]
		if {$return_code != 0} {
			WSet modify.ns_scope -!active
		}
	}

#	ENABLE PRINT QUEUE
	set arg [check [row_value $modifyprinter $P_ENABLE_QUEUE]]
	if [llength $arg] {
		set i [lsearch $MOD_ENABLE_QUEUE_TOKENS $arg]
		WCreate choice -id modify.enable_queue -owner modify_popup \
			-label $MOD_ENABLE_QUEUE_LABEL \
			-help [help modify.enable_queue] \
			-value $i \
			-choice_strings $MOD_ENABLE_QUEUE_CHOICES
	} else {
		WCreate message -id modify.enable_queue -owner modify_popup \
			-label {Trouble Enable Queue} -nobold
		}
	set modify_items [lappend modify_items modify.enable_queue]

#	ACCEPT PRINT JOBS
	set arg [check [row_value $modifyprinter $P_ACCEPT_JOBS]]
	if [llength $arg] {
		set i [lsearch $MOD_ACCEPT_JOBS_TOKENS $arg]
		WCreate choice -id modify.accept_jobs -owner modify_popup \
			-label $MOD_ACCEPT_JOBS_LABEL \
			-help [help modify.accept_jobs] \
			-value $i \
			-choice_strings $MOD_ACCEPT_JOBS_CHOICES
	} else {
		WCreate message -id modify.accept_jobs -owner modify_popup \
			-label {Trouble Accept Jobs} -nobold
		}
	set modify_items [lappend modify_items modify.accept_jobs]

#	USER ACCESS
	set flag 0
	set arg [check [row_value $modifyprinter $P_ALLOW_USERS]]
	if [llength $arg] {

		WCreate text -id modify.user -owner modify_popup -store 8 \
			-label $MOD_UACCESS_LABEL \
			-underlined -display 12 -invisible \
			-help [help modify.uaccess]

#		Move the above text item down another row, so we have
#		some space in which to offset the gadgets associated with
#		the user access list.
		WSet modify.user -y [expr {[WGet modify.user -y] + \
					[WRows modify_popup 1]}]


#		Create the menu that will be attached to the `Edit' button.
#		Don't add the ID to `modify_items' list, until all other
#		items are made visible (see below).
		WCreate menu -id modify.uaccess_edit_menu \
			-callback modify.edit_notify \
			-menu_strings $MOD_EDIT_MENU_CHOICES \
			-help [help modify.uaccess] \
			-default [expr {[lsearch $MOD_EDIT_MENU_CHOICES \
				$MOD_EDIT_MENU_INSERT] + 1}]

#		Create the `Edit' button to the right of the preceding 
#		text field
		WSet modify_popup -horizontal
		WCreate button -id modify.edit_button -owner modify_popup \
			-label $MOD_EDIT_BUTTON_LABEL -invisible \
			-help [help modify.uaccess] \
			-menu modify.uaccess_edit_menu
		WSet modify_popup -vertical

		WCreate scroll_list -id modify.uaccess -owner modify_popup \
			-width [WCols modify_popup [expr {$MOD_TEXT_DISPLAY_LENGTH - 2}]] \
			-non-exclusive -choose_none -read_only \
			-rows 3 -horizontal -label {} \
			-choice_strings [split $arg ,] -invisible \
			-help [help modify.uaccess]
#		Following lines are a kludge to try to work around intermittent "ghost"
#		display of part of the scrolling list
		WSet modify.uaccess -visible
		WSet modify.uaccess -invisible
		if { [WGet modify_popup -visible] != 0 } {
			WSet modify.uaccess -visible
		}

		set modify_items [lappend modify_items modify.user \
			modify.uaccess]

#		Indicate that we are doing User Access, for later on
#		in this routine.
		set flag 1
	}

#	Make most items OpenLook-compliant
	lalign_panel_items modify_popup $modify_items


#	Create and position the buttons at window bottom.
	WCreate button -id modify.apply -owner modify_popup \
		-callback modify.apply_notify -invisible \
		-help [help modify.apply] \
		-label $MOD_APPLY_LABEL

	WSet modify_popup -horizontal

	WCreate button -id modify.reset -owner modify_popup \
		-callback modify.reset_notify -invisible \
		-help [help modify.reset] \
		-label $MOD_RESET_LABEL

	WCreate button -id modify.help -owner modify_popup \
		-callback modify.help_notify -invisible \
		-help [help help_button] \
		-label $HELP_BUTTON_LABEL

	set y [expr {[WGet modify.apply -y] + [WRows modify_popup 2]}]
	WSet modify.apply -y $y
	WSet modify.reset -y $y
	WSet modify.help -y $y

#	Include the buttons in the item list.
	set modify_items [lappend \
		modify_items modify.apply modify.reset modify.help] 



#	If we're displaying User Access attribute, then fine-tune
#	the text-entry field and the `Edit' button.
	if $flag {
		set modify_items [lappend modify_items modify.edit_button]

#		Position the `Edit' button so that it right-justifies 
#		with the the edge of the scrollbar of the user access 
#		scrolling list.
		set x [expr {[WGet modify.uaccess -value_x] + \
			[WCols modify_popup $ADD_TEXT_DISPLAY_LENGTH]}]
		set x [expr {$x - [WGet modify.edit_button -width]}]
		WSet modify.edit_button -x $x

#		Set the display length for the user access text entry 
#		field to almost reach the `Edit' button.
		set len [expr {$ADD_TEXT_DISPLAY_LENGTH - \
			[string length $ADD_EDIT_BUTTON_LABEL]}]
		set len [expr $len-4]
		WSet modify.user -display $len

#		Position the text item so that characters in it are 
#		at the same vertical position as the characters inside 
#		the `Edit' button image - we can do this reasonably well 
#		by offsetting the default position of the text item by 
#		say, 1/4 the font height.
		set dy [expr {[lindex [WGet modify_popup -fontsize {A}] 1] / 4}]
		WSet modify.user -y [expr {[WGet modify.edit_button -y] + $dy}]
	}

	WSet modify_popup -fit_width -fit_height
	center_3buttons modify_popup modify.apply modify.reset modify.help

	foreach obj $modify_items {
		WSet $obj -visible
	}

#	Finally, include the menu in the widget ID item list.
#	Make sure it's the first ID in the items list.  Otherwise
#	if it's last, then XView complains when we destroy the button
#	it's attached to first.  Destruction takes place on the next
#	printer view, at the top of this procedure.
	if $flag {
		set modify_items [concat modify.uaccess_edit_menu \
					$modify_items]
	}

	backup_modify_popup
	WSet frame -leftfooter $MOD_SUCCEEDED
	WSet modify_popup -visible
	set_all_windows $windows !busy
}




#################### get_printer ###################
#
#	Utility to retrieve the information for a
#	specified printer.
#
proc get_printer {printer focus_object} {

	global modify_externs;	eval $modify_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs

#	Always run locally
	set execution_host $current_system

#	PRINTERNAME
	set args {}
	set args [concat $args $P_PRINTERNAME=$printer]

#	PRINTERHOST
	set args [concat $args $P_PRINTERHOST=[lindex $selection(mainlist) 1]]

#	DOMAIN, if NIS+ is being used
	set args [concat $args $P_DOMAIN=$current_domain]

	WSet frame -leftfooter $MOD_GET_WAIT

#	Run the method.  All output will be returned in $results.

	set results [apm $MODE $C_CLASS $M_VIEW_PRINTER \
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




#################### modify.reset_notify ###################
#
#	Notify procedure for Modify Printer `Reset' button
#
proc modify.reset_notify {item} {
	global modify_externs;	eval $modify_externs
	global global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet $item -callback_err

	set_item_value modify.printername	$modify_printername
	set_item_value modify.print_server	$modify_print_server
	set_item_value modify.comment		$modify_comment

	if {[lsearch $modify_items modify.serial_port] >= 0} {
		set_item_value modify.serial_port $modify_serial_port
	}

	if {[lsearch $modify_items modify.print_type] >= 0} {
		set_item_value modify.print_type $modify_print_type
	}

	if {[lsearch $modify_items modify.file_contents] >= 0} {
		set_item_value modify.file_contents $modify_contents
	}

	if {[lsearch $modify_items modify.fault] >= 0} {
		set_item_value modify.fault $modify_fault
	}

	if {[lsearch $modify_items modify.system_default] >= 0} {
		set_item_value modify.system_default $modify_sysdefault
	}

	if {[lsearch $modify_items modify.banner] >= 0} {
		set_item_value modify.banner $modify_banner
	}

	if {[lsearch $modify_items modify.ns_scope] >= 0} {
		set_item_value modify.ns_scope $modify_ns_scope
	}
	
	if {[lsearch $modify_items modify.enable_queue] >= 0} {
		set_item_value modify.enable_queue $modify_enable_queue
	}
	
	if {[lsearch $modify_items modify.accept_jobs] >= 0} {
		set_item_value modify.accept_jobs $modify_accept_jobs
	}

	if {[lsearch $modify_items modify.user] >= 0} {
		set_item_value modify.user $modify_user
	}

	if {[lsearch $modify_items modify.uaccess] >= 0} {
		WSet modify.uaccess -choice_strings $modify_uaccess
	}

	set_all_windows $windows !busy

}



#################### modify.help_notify ###################
#
#	Notify proc for Help button in Modify properties sheet
#
proc modify.help_notify {item} {
	helpopen $item {printer.hh:1 #prtmgr.modify}
	return
}




#################### modify.apply_notify ###################
#
#	Notify proc for apply button in Modify properties sheet
#
proc modify.apply_notify {item} {

	global modify_externs;	eval $modify_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs


	set_all_windows $windows busy

	set prthost [WGet modify.print_server -value]
	set prtclient $current_system
	if [string compare $prthost $prtclient] {
		WSet modify_popup -leftfooter $MOD_PUTPRT_WAIT
	} else {
		WSet modify_popup -leftfooter $MOD_PUTCNFG_WAIT
	}

	set required {}
	set args {}


#	*** Set up method input parameters ***

#	PRINTERNAME
	set args [concat $args $P_PRINTERNAME=[WGet modify.printername -value]]
	if ![string length [WGet modify.printername -value]] {
		set required [concat $required `[string trimright \
				[WGet modify.printername -label] ":"]']
	}

#	COMMENT
	set args [concat $args [list $P_COMMENT=[concat [WGet modify.comment -value]]]]
# 	based on feedback from early access, do not require an entry in comment field

#	PRINTER TYPE
	set ptype [WGet modify.print_type -value]
	set args [concat $args $P_PRINTER_TYPE=$ptype]
	if ![string compare $ptype {}] {
		set required [concat $required `[string trimright \
				[WGet modify.print_type -label] ":"]']
	}

#	Error if required values aren't specified.
	if [string length $required] {
		set msg [format $MOD_MISSING_REQUIRED $required]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet modify_popup -leftfooter {}
		set_all_windows $windows !busy
		return
	}

	set required {}

#	PRINT SERVER
	set prthost [WGet modify.print_server -value]
	set args [concat $args $P_PRINTERHOST=$prthost]

#	PRINT CLIENT
	set prtclient $current_system
	if [string compare $prthost $prtclient] {
		set args [concat $args $P_PRINTERCLIENT=$prtclient]
	}

#	SERIAL PORT
	if {[lsearch $modify_items modify.serial_port] >= 0} {
		set port [WGet modify.serial_port -choice_string \
				[WGet modify.serial_port -value]]
		if [string compare $port {}] {
        		set args [concat $args $P_PORT=$port]
		} else {
			Serial Port not specified.  This is an error.
			set msg [format $MOD_MISSING_SERIAL_PORT \
				[string trimright $MOD_PRTSERVER_LABEL ":"] \
				[string trimright $MOD_SERIAL_LABEL ":"] \
				[string trimright $MOD_PRTSERVER_LABEL ":"] \
				$prthost \
			]
			display_errmsg $item $msg

			WSet $item -callback_err
			WSet modify_popup -leftfooter {}
			set_all_windows $windows !busy
			return
		}
	}

#	USER ACCESS - Create a comma-separated list of user names
#	from the scrolling list.
	if {[lsearch $modify_items modify.uaccess] >= 0} {
		set access {}
		for {set i 0} {$i < [WGet modify.uaccess -nrows]} {incr i} {
			set access [format "%s,%s" $access \
				[WGet modify.uaccess -choice_string $i]]
		}

#		Strip off leading comma
		set access [string range $access 1 end]

		set args [concat $args $P_ALLOW_USERS=$access]
	}


#	SYSTEM DEFAULT
	if {[lsearch $modify_items modify.system_default] >= 0} {
		set args [concat $args $P_DEFAULT_PRINTER=[lindex \
			$MOD_SYSDEFAULT_TOKENS [WGet modify.system_default -value]]]
	}

#	FILE CONTENTS
	if {[lsearch $modify_items modify.file_contents] >= 0} {
		set args [concat $args $P_FILE_CONTENTS=[lindex $MOD_CONTENTS_TOKENS \
				[WGet modify.file_contents -value]]]
	}

#	FAULT_NOTIFICATION
	if {[lsearch $modify_items modify.fault] >= 0} {
		set args [concat $args $P_FAULT_NOTIFY=[lindex $MOD_FAULT_TOKENS \
				[WGet modify.fault -value]]]
	}

#	PRINT BANNER
	if {[lsearch $modify_items modify.banner] >= 0} {
		set args [concat $args $P_BANNER=[lindex $MOD_PBANNER_TOKENS \
				[WGet modify.banner -value]]]
	}

#	REGISTER WITH NIS+ and DOMAIN
	if {[lsearch $modify_items modify.ns_scope] >= 0} {
		set args [concat $args $P_NS_SCOPE=[lindex $MOD_NS_SCOPE_TOKENS \
				[WGet modify.ns_scope -value]]]
	}
	set args [concat $args [list $P_DOMAIN=$current_domain]]

#	ENABLE PRINT QUEUE
	if {[lsearch $modify_items modify.enable_queue] >= 0} {
		set args [concat $args \
			$P_ENABLE_QUEUE=[lindex $MOD_ENABLE_QUEUE_TOKENS \
					    [WGet modify.enable_queue -value]]]
		}

#	ACCEPT PRINT JOBS
	if {[lsearch $modify_items modify.accept_jobs] >= 0} {
		set args [concat $args \
			$P_ACCEPT_JOBS=[lindex $MOD_ACCEPT_JOBS_TOKENS \
					   [WGet modify.accept_jobs -value]]]
		}


#	Run the method.  All output will be returned in $results.
	set execution_host $LOCALHOST
	set results [apm $MODE $C_CLASS $M_MODIFY_PRINTER \
				$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results
		WSet modify_popup -leftfooter $MOD_FAILED
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}

#	*** SUCCESS, new client was modified ***

#	Format new printer entry for scrolling list.
	set new_printer [format $LIST_FORMAT \
		[WGet modify.printername -value] \
		[WGet modify.print_server -value] \
		[WGet modify.comment -value]]

#	Update scrolling list.
	set i [lcsearch $printer_list [WGet modify.printername -value] 0]
	WSet mainlist -choice_string $i $new_printer

	set printer_list [lreplace $printer_list $i $i $new_printer]

#	For best user feedback, automatically select the new host.
	hilite_selection mainlist $i

#	possibly update the nis+ list, if it is displayed
#	but only do this if a nis+ client and if this
#	printer is locally attached.
#
	if {[lsearch $modify_items modify.ns_scope] >= 0} {
		if {[lindex $MOD_NS_SCOPE_CHOICES [WGet modify.ns_scope -value]] \
			== $MOD_NS_SCOPE_YES} {
			update_nis_list $new_printer add
		} else {
			update_nis_list $new_printer delete
		}
	}

#	In case the default printer changed
	do_rightfooter

	WSet modify_popup -leftfooter $MOD_SUCCEEDED
	set_all_windows $windows !busy
}




#################### backup_modify_popup ###################
#
#	Procedure to backup values for the Modify Printer window, so
#	they can easily be reset upon click on the "Reset" button.
#
proc backup_modify_popup {} {

	global modify_externs;	eval $modify_externs

	set modify_printername	[WGet modify.printername    -value]
	set modify_print_server	[WGet modify.print_server   -value]
	set modify_comment	[WGet modify.comment        -value]

	if {[lsearch $modify_items modify.serial_port] >= 0} {
		set modify_serial_port [WGet modify.serial_port -value]
	}

	if {[lsearch $modify_items modify.print_type] >= 0} {
		set modify_print_type [WGet modify.print_type -value]
	}

	if {[lsearch $modify_items modify.file_contents] >= 0} {
		set modify_contents [WGet modify.file_contents  -value]
	}

	if {[lsearch $modify_items modify.fault] >= 0} {
		set modify_fault [WGet modify.fault -value]
	}

	if {[lsearch $modify_items modify.system_default] >= 0} {
		set modify_sysdefault [WGet modify.system_default -value]
	}

	if {[lsearch $modify_items modify.banner] >= 0} {
		set modify_banner [WGet modify.banner -value]
	}

	if {[lsearch $modify_items modify.ns_scope] >= 0} {
		set modify_ns_scope [WGet modify.ns_scope -value]
	}
	
	if {[lsearch $modify_items modify.enable_queue] >= 0} {
		set modify_enable_queue [WGet modify.enable_queue -value]
	}
	
	if {[lsearch $modify_items modify.accept_jobs] >= 0} {
		set modify_accept_jobs [WGet modify.accept_jobs -value]
	}

	if {[lsearch $modify_items modify.user] >= 0} {
		set modify_user	[WGet modify.user -value]
	}

	if {[lsearch $modify_items modify.uaccess] >= 0} {
		set modify_uaccess {}
		for {set i 0} {$i < [WGet modify.uaccess -nrows]} {incr i} {
			lappend modify_uaccess \
				[WGet modify.uaccess -choice_string $i]
		}
	}
}




#################### modify_edit_notify ###################
#
#	Notify proc for the `Edit' button in the Add Printer
#	popup window, associated with editting of the User
#	Access List for the printer.  It simply call the generic
#	notifier for editting a user access list, passing in the
#	unique prefix for identifying items within the Add Window.
#
proc modify.edit_notify {menu item} {
	user_access_edit modify $item
}
