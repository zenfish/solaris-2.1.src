#
#ident	"@(#)add.t	1.17	92/10/13 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Add Printer popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Add Host window
set EDIT_ADD_LOCAL		{Local Printer}
set ADD_BANNER_LABEL		[concat $TOOL_NAME: $EDIT_ADD_LOCAL]
set ADD_APPLY_LABEL		{Add}
set ADD_RESET_LABEL		{Reset}
set ADD_PRTNAME_LABEL		{Printer Name:}
set ADD_PRTSERVER_LABEL		{Printer Server:}
set ADD_PRTTYPE_LABEL		{Printer Type:}
set ADD_SERIAL_LABEL		{Printer Port:}
set ADD_COMMENT_LABEL		{Comment:}
set ADD_UACCESS_LABEL		{User Access List:}
set ADD_SYSDEFAULT_LABEL	{System Default:}
set ADD_CONTENTS_LABEL 		{File Contents:}
set ADD_PBANNER_LABEL		{Print Banner:}
set ADD_FAULT_LABEL		{Fault Notification:}
set ADD_NS_SCOPE_LABEL		{Register with NIS+:}
set ADD_PBANNER_ALWAYS		{Required}
set ADD_PBANNER_USER		{Not required}
set ADD_FAULT_WRITE		{Write to superuser}
set ADD_FAULT_MAIL		{Mail to superuser}
set ADD_FAULT_NONE		{None}
set ADD_SYSDEFAULT_YES		{Yes}
set ADD_SYSDEFAULT_NO		{No}
set ADD_NS_SCOPE_YES		{Yes}
set ADD_NS_SCOPE_NO		{No}
set ADD_CONTENTS_PS		{Postscript}
set ADD_CONTENTS_SIMPLE		{ASCII}
set ADD_CONTENTS_BOTH		[concat Both $ADD_CONTENTS_PS and $ADD_CONTENTS_SIMPLE]
set ADD_CONTENTS_NONE		{None}
set ADD_CONTENTS_ANY		{Any}
set ADD_WAIT			{Adding printer...}
set ADD_FAILED			{}
set ADD_SUCCEEDED		{}
set ADD_OK_UPDATING_LIST	{Addition complete.}
set ADD_PTYPE_PS		{Postscript}
set ADD_PTYPE_PSR		{Reverse Postscript}
set ADD_PTYPE_NEWSPRINT		{NeWSprint}
set ADD_PTYPE_DAISY		{Daisy}
set ADD_PTYPE_DATAGRAPHIX	{Datagraphix}
set ADD_PTYPE_DECLA100		{DEC LA100}
set ADD_PTYPE_DECLN03		{DEC LN03}
set ADD_PTYPE_DECWRITER		{DECwriter}
set ADD_PTYPE_DIABLO		{Diablo}
set ADD_PTYPE_EP2500		{Epson 2500}
set ADD_PTYPE_IBM		{IBM ProPrinter}
set ADD_PTYPE_QUME		{Qume Sprint 5}
set ADD_PTYPE_TI		{Texas Instruments 800}
set ADD_PTYPE_OTHER		{Other...}
set ADD_EDIT_BUTTON_LABEL	{Edit}
set ADD_EDIT_MENU_INSERT	{Insert}
set ADD_EDIT_MENU_DELETE	{Delete}


set ADD_MISSING_REQUIRED \
{You did not specify a value for each of the following required \
parameters: %s.  Please enter values for these parameters and then \
you can retry adding the printer.\
}


set ADD_MISSING_SERIAL_PORT \
{You need to select another value for %s because the program \
was unable to determine the set of %s values for the %s `%s'.\
}


set ADD_PRINTER_NAME_LENGTH 14


########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set ADD_TEXT_DISPLAY_LENGTH	$MAXTXTLEN

set ADD_EDIT_MENU_CHOICES	[concat \
	[list $ADD_EDIT_MENU_INSERT] \
	[list $ADD_EDIT_MENU_DELETE] \
]

set ADD_SYSDEFAULT_CHOICES	[concat \
	[list $ADD_SYSDEFAULT_YES] \
	[list $ADD_SYSDEFAULT_NO] \
]

set ADD_SYSDEFAULT_TOKENS	[concat \
	$V_DEFAULT_PRT \
	$V_NODEFAULT_PRT \
]

set ADD_NS_SCOPE_CHOICES	[concat \
	[list $ADD_NS_SCOPE_YES] \
	[list $ADD_NS_SCOPE_NO] \
]

set ADD_NS_SCOPE_TOKENS		[concat \
	[list $V_NS_SCOPE_YES] \
	[list $V_NS_SCOPE_NO] \
]


set ADD_CONTENTS_CHOICES	[concat \
	[list $ADD_CONTENTS_PS] \
	[list $ADD_CONTENTS_SIMPLE] \
	[list $ADD_CONTENTS_BOTH] \
	[list $ADD_CONTENTS_NONE] \
	[list $ADD_CONTENTS_ANY] \
]
set ADD_CONTENTS_TOKENS		[concat \
	$V_PS \
	$V_SIMPLE \
	$V_BOTH \
	$V_NONE \
	$V_ANY \
]


set ADD_PBANNER_CHOICES		[concat \
	[list $ADD_PBANNER_ALWAYS] \
	[list $ADD_PBANNER_USER] \
]
set ADD_PBANNER_TOKENS		[concat \
	$V_BANNER_ALWAYS \
	$V_BANNER_USER \
]


set ADD_FAULT_CHOICES		[concat \
	[list $ADD_FAULT_WRITE] \
	[list $ADD_FAULT_MAIL] \
	[list $ADD_FAULT_NONE] \
]

set ADD_FAULT_TOKENS		[concat \
	$V_FAULT_WRITE \
	$V_FAULT_MAIL \
	$V_FAULT_NONE \
]


set print_type_choices		[concat \
	[list $ADD_PTYPE_PS] \
	[list $ADD_PTYPE_PSR] \
	[list $ADD_PTYPE_EP2500] \
	[list $ADD_PTYPE_IBM] \
	[list $ADD_PTYPE_QUME] \
	[list $ADD_PTYPE_DAISY] \
	[list $ADD_PTYPE_DIABLO] \
	[list $ADD_PTYPE_DATAGRAPHIX] \
	[list $ADD_PTYPE_DECLA100] \
	[list $ADD_PTYPE_DECLN03] \
	[list $ADD_PTYPE_DECWRITER] \
	[list $ADD_PTYPE_TI] \
	[list $ADD_PTYPE_OTHER] \
]
set ADD_PTYPE_TOKENS		[concat \
	$V_PTYPE_PS \
	$V_PTYPE_PSR \
	$V_PTYPE_EP2500 \
	$V_PTYPE_IBM \
	$V_PTYPE_QUME \
	$V_PTYPE_DAISY \
	$V_PTYPE_DIABLO \
	$V_PTYPE_DATAGRAPHIX \
	$V_PTYPE_DECLA100 \
	$V_PTYPE_DECLN03 \
	$V_PTYPE_DECWRITER \
	$V_PTYPE_TI \
	{}
]

if [file exists /etc/lp/model/newsprint] {
	set print_type_choices \
	    [linsert $print_type_choices 2 $ADD_PTYPE_NEWSPRINT]
	set ADD_PTYPE_TOKENS \
	    [linsert $ADD_PTYPE_TOKENS 2 $V_PTYPE_NEWSPRINT]
}

# Default values.  You can change these to suit your needs.  Defaults
# for lists that appear in menus and finite choice lists should be
# specified via reference to a constant which MUST also be a member of
# the list.  Defaults for text items can be anything you want.
set DEFAULT_NS_SCOPE		$ADD_NS_SCOPE_NO
set DEFAULT_CONTENTS		$ADD_CONTENTS_PS
set DEFAULT_PTYPE		$ADD_PTYPE_PS
set DEFAULT_FAULT		$ADD_FAULT_WRITE
set DEFAULT_BANNER		$ADD_PBANNER_ALWAYS

set add_popup_created		0

# Initial values each time the Add window is exposed.  Used
# to backup values when the Reset button is hit.
set add_printername		{}
set add_print_server		0
set add_comment			{}
set add_serial_port		0
set add_print_type		{}
set add_contents		0
set add_fault			0
set add_sysdefault		0
set add_banner			0
set add_ns_scope		0
set add_user			{}
set add_uaccess			{}





# External declarations for Add Host functionality,
set add_externs \
{global	ADD_BANNER_LABEL	ADD_APPLY_LABEL \
	ADD_RESET_LABEL		ADD_NS_SCOPE_LABEL \
	ADD_PRTNAME_LABEL	ADD_SERIAL_LABEL \
	ADD_COMMENT_LABEL	ADD_UACCESS_LABEL \
	ADD_SERVER_LABEL 	ADD_CONTENTS_LABEL\
	ADD_SYSDEFAULT_LABEL 	ADD_EDIT_MENU_INSERT \
	ADD_SYSDEFAULT_YES	ADD_SYSDEFAULT_NO \
	ADD_NS_SCOPE_YES	ADD_NS_SCOPE_NO \
	ADD_CONTENTS_PS	\
	ADD_CONTENTS_ANY	ADD_CONTENTS_SIMPLE \
	ADD_CONTENTS_BOTH	ADD_CONTENTS_NONE \
	ADD_WAIT 		ADD_PRTSERVER_LABEL \
	ADD_FAILED		ADD_SUCCEEDED \
	ADD_CANT_ADD_NIS	ADD_MISSING_REQUIRED \
	ADD_OK_UPDATING_LIST	ADD_MISSING_SERIAL_PORT \
	ADD_SYSDEFAULT_CHOICES	ADD_NS_SCOPE_CHOICES \
	ADD_CONTENTS_CHOICES	ADD_EDIT_MENU_DELETE \
	ADD_SYSDEFAULT_TOKENS	ADD_NS_SCOPE_TOKENS \
	ADD_PRTTYPE_LABEL	ADD_CONTENTS_TOKENS \
	ADD_PBANNER_LABEL	ADD_PBANNER_ALWAYS \
	ADD_PBANNER_USER	ADD_PBANNER_TOKENS \
	ADD_PBANNER_CHOICES	ADD_FAULT_LABEL \
	ADD_FAULT_CHOICES	ADD_FAULT_WRITE \
	ADD_FAULT_MAIL		ADD_FAULT_NONE \
	ADD_FAULT_TOKENS	ADD_TEXT_DISPLAY_LENGTH \
	ADD_PTYPE_PS		ADD_PTYPE_OTHER \
	ADD_EDIT_BUTTON_LABEL	ADD_PTYPE_TOKENS \
	ADD_EDIT_MENU_CHOICES	\
	ADD_PRINTER_NAME_LENGTH \
	DEFAULT_PTYPE \
	DEFAULT_NS_SCOPE 	DEFAULT_CONTENTS \
	DEFAULT_FAULT		DEFAULT_BANNER \
	\
	add_popup_created	add_printername \
	add_print_server	add_serial_port \
	add_comment		add_uaccess \
	add_print_type		add_contents \
	add_sysdefault		print_type_choices \
	printer_port_choices \
	add_fault		add_banner \
	add_ns_scope		add_user \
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

	global add_externs;	eval $add_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs

	WSet frame -leftfooter {}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$add_popup_created && [WGet add_popup -visible]} {
		WSet add_popup -visible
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

#	Create the add properties sheet
	create_add_popup
	WSet add_popup -pin_in -leftfooter {}


#	***Set Default Values for adding a printer***

	set_item_value add.printername {}
	set_item_value add.print_server $current_system

	set_item_value add.comment {}

	set_item_value add.print_type \
		[lsearch $print_type_choices $DEFAULT_PTYPE]

	set_item_value add.file_contents \
		[lsearch $ADD_CONTENTS_CHOICES $DEFAULT_CONTENTS]

	set_item_value add.fault \
		[lsearch $ADD_FAULT_CHOICES $DEFAULT_FAULT]

	if {$default_printer == $NO_DEFAULT || $default_printer == $UNKNOWN} {
			set_item_value add.system_default \
			[lsearch $ADD_SYSDEFAULT_CHOICES $ADD_SYSDEFAULT_YES]
	} else {
			set_item_value add.system_default \
			[lsearch $ADD_SYSDEFAULT_CHOICES $ADD_SYSDEFAULT_NO]
	}

	set_item_value add.banner \
		[lsearch $ADD_PBANNER_CHOICES $DEFAULT_BANNER]

	set_item_value add.ns_scope \
		[lsearch $ADD_NS_SCOPE_CHOICES $DEFAULT_NS_SCOPE]

	set_item_value add.user {}
	WSet add.uaccess -choice_strings {}


#	*** Attempt to retrieve the list of available serial ports
#	*** on the print server.
#	*** We do this by running the `list_ttys' method on the server.

#	Set input parameters for method
	set args {}

#	Filter out values for specified parameters
	set filters [concat $P_PORT]

#	Run the method.  All output will be returned in $results.
	set execution_host [WGet add.print_server -value]
	set results [apm $MODE -a $filters $C_CLASS $M_LIST_PORTS \
		$execution_host $args]
	

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg edit_button $results

#		Keep Serial Port field inactive if we haven't got any
#		support ttys to list.
		WSet add.serial_port -inactive
		set_all_windows $windows !busy
		return
	}

	set printer_port_choices $results
	lappend printer_port_choices $ADD_PTYPE_OTHER

	WSet add.serial_port -choice_strings $printer_port_choices -value 0 -active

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

	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs

	return
}




#################### add.reset_notify ###################
#
#	Notify procedure for Add Printer `Reset' button
#
proc add.reset_notify {item} {
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet $item -callback_err

	set_item_value add.printername	$add_printername
	set_item_value add.print_server	$add_print_server
	set_item_value add.comment	$add_comment
	set_item_value add.serial_port	$add_serial_port
	set_item_value add.print_type \
			[lsearch $print_type_choices $add_print_type]

	set_item_value add.file_contents $add_contents
	set_item_value add.fault 	 $add_fault
	set_item_value add.system_default $add_sysdefault
	set_item_value add.banner 	 $add_banner
	set_item_value add.ns_scope 	 $add_ns_scope
	set_item_value add.user		 $add_user
	WSet add.uaccess -choice_strings $add_uaccess

	set_all_windows $windows !busy

}



#################### add.help_notify ###################
#
#	Notify proc for Help button in Add properties sheet
#
proc add.help_notify {item} {
	helpopen $item {printer.hh:5 #prtmgr.add}
	return
}




#################### add.apply_notify ###################
#
#	Notify proc for apply button in Add properties sheet
#
proc add.apply_notify {item} {

	global add_externs;	eval $add_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs


	set_all_windows $windows busy
	WSet add_popup -leftfooter $ADD_WAIT
	set required {}
	set args {}


#	*** Set up method input parameters ***

#	PRINTERNAME
	set args [concat $args $P_PRINTERNAME=[WGet add.printername -value]]
	if ![string length [WGet add.printername -value]] {
		set required [concat $required `[string trimright \
				[WGet add.printername -label] ":"]']
	}

#	COMMENT
	set args [concat $args [list $P_COMMENT=[WGet add.comment -value]]]
# 	based on feedback from early access, do not require an entry in comment field

#	PRINTER TYPE
#	if the printer type chosen from the list represents
#	something that the user added using the "Other" option,
#	we need to use that printer type and not translate it
#	to something from the token list. On the other hand,
#	if the chosen printer type is a standard one, we need
#	to translate it into something from the token list:

	set ptype_index [WGet add.print_type -value]
	if {$ptype_index < [llength $ADD_PTYPE_TOKENS]} {
		set ptype [lindex $ADD_PTYPE_TOKENS $ptype_index]
	} else {
		set ptype [lindex $print_type_choices $ptype_index]
	}
	set args [concat $args $P_PRINTER_TYPE=$ptype]
	if ![string compare $ptype {}] {
		set required [concat $required `[string trimright \
				[WGet add.print_type -label] ":"]']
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

#	PRINT SERVER
	set prthost [WGet add.print_server -value]
	set args [concat $args $P_PRINTERHOST=$prthost]
	set execution_host $prthost

#	SERIAL PORT
	set port [WGet add.serial_port -choice_string \
				[WGet add.serial_port -value]]
	if [string compare $port {}] {
        	set args [concat $args $P_PORT=$port]
	} else {
#		Serial Port not specified.  This is an error.
		set msg [format $ADD_MISSING_SERIAL_PORT \
			[string trimright $ADD_PRTSERVER_LABEL ":"] \
			[string trimright $ADD_SERIAL_LABEL ":"] \
			[string trimright $ADD_PRTSERVER_LABEL ":"] \
			$prthost \
		]
		display_errmsg $item $msg

		WSet $item -callback_err
		WSet add_popup -leftfooter {}
		set_all_windows $windows !busy
		return
	}

#	USER ACCESS - Create a comma-seperated list of user names
#	from the scrolling list.
	set access {}
	for {set i 0} {$i < [WGet add.uaccess -nrows]} {incr i} {
		set access [format "%s,%s" $access \
			[WGet add.uaccess -choice_string $i]]
	}

#	Strip off leading comma
	set access [string range $access 1 end]

	set args [concat $args $P_ALLOW_USERS=$access]


#	SYSTEM DEFAULT
	set args [concat $args $P_DEFAULT_PRINTER=[lindex \
		$ADD_SYSDEFAULT_TOKENS [WGet add.system_default -value]]]

#	FILE CONTENTS
	set args [concat $args $P_FILE_CONTENTS=[lindex $ADD_CONTENTS_TOKENS \
				[WGet add.file_contents -value]]]

#	FAULT_NOTIFICATION
	set args [concat $args $P_FAULT_NOTIFY=[lindex $ADD_FAULT_TOKENS \
				[WGet add.fault -value]]]

#	PRINT BANNER
	set args [concat $args $P_BANNER=[lindex $ADD_PBANNER_TOKENS \
				[WGet add.banner -value]]]

#	NAME SERVICE SCOPE
	set args [concat $args $P_NS_SCOPE=[lindex $ADD_NS_SCOPE_TOKENS \
				[WGet add.ns_scope -value]]]

#	NIS+ DOMAIN, if needed
	set args [concat $args [list $P_DOMAIN=$current_domain]]
#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_ADD_PRINTER \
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
	}

#	*** SUCCESS, new client was added ***

#	Update scrolling list and re-sort.
#	Format new printer entry for scrolling list.
	set new_printer [format $LIST_FORMAT \
		[WGet add.printername -value] \
		[WGet add.print_server -value] \
		[WGet add.comment -value]]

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

	if {[lindex $ADD_NS_SCOPE_CHOICES [WGet add.ns_scope -value]] \
			== $ADD_NS_SCOPE_YES} {
		update_nis_list $new_printer add
	}

#	Except for a few values that should be unique with respect to
#	identifying a printer, we'll leave all other values alone and
#	let them be the defaults for adding another printer (this works
#	only if the popup is pinned, otherwise clicking on "Add" again
#	yields the real defaults.

	set_item_value add.printername	{}
	set_item_value add.comment 	{}

#	in case the default printer changed:
	if {[lindex $ADD_SYSDEFAULT_CHOICES [WGet add.system_default -value]] \
		 == $ADD_SYSDEFAULT_YES} {
		do_rightfooter
	}

	WSet add_popup -leftfooter $ADD_SUCCEEDED
	set_all_windows $windows !busy
}



#################### create_add_popup ###################
#
#	Procedure to create the Add Host popup.
#
#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the window is set to vertical orientation.
#
proc create_add_popup {} {
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs
	global main_externs;	eval $main_externs

#	Check to see if the popup was already created.
	if $add_popup_created {
		return
	}


#	Create popup.
	WCreate popup -id add_popup -owner frame -vertical \
		-help [help add_popup] -footer_on \
		-label $ADD_BANNER_LABEL

	lappend windows add_popup
	anchor_footers


	WCreate text -id add.printername -owner add_popup \
		-display $ADD_TEXT_DISPLAY_LENGTH \
		-help [help add.printername] -store $ADD_PRINTER_NAME_LENGTH \
		-y [WRow add_popup 1] \
		-label $ADD_PRTNAME_LABEL

	WCreate text -id add.print_server -owner add_popup \
		-display $ADD_TEXT_DISPLAY_LENGTH \
		-help [help add.print_server] -read_only -!underlined \
		-store 64 -label $ADD_PRTSERVER_LABEL

	WCreate text -id add.comment -owner add_popup \
		-help [help add.comment] \
		-display $ADD_TEXT_DISPLAY_LENGTH -store 256 \
		-label $ADD_COMMENT_LABEL

	WCreate stack -id add.serial_port -owner add_popup \
		-callback printer_port_notify \
		-help [help add.serial_port] -label $ADD_SERIAL_LABEL

	WCreate stack -id add.print_type -owner add_popup \
		-help [help add.print_type] \
		-callback print_type_notify \
		-choice_strings $print_type_choices \
		-label $ADD_PRTTYPE_LABEL

	WCreate stack -id add.file_contents -owner add_popup \
		-label $ADD_CONTENTS_LABEL -help [help add.file_contents] \
		-choice_strings $ADD_CONTENTS_CHOICES

	WCreate stack -id add.fault -owner add_popup \
		-label $ADD_FAULT_LABEL -help [help add.fault] \
		-choice_strings $ADD_FAULT_CHOICES

	WCreate choice -id add.system_default -owner add_popup \
		-label $ADD_SYSDEFAULT_LABEL -help [help add.system_default] \
		-choice_strings $ADD_SYSDEFAULT_CHOICES

	WCreate choice -id add.banner -owner add_popup \
		-label $ADD_PBANNER_LABEL -help [help add.banner] \
		-choice_strings $ADD_PBANNER_CHOICES

	WCreate choice -id add.ns_scope -owner add_popup \
		-label $ADD_NS_SCOPE_LABEL -help [help add.ns_scope] \
		-choice_strings $ADD_NS_SCOPE_CHOICES

#	if this system is not set up to talk with NIS+, then
#	we don't want to let them get to the register button:
	set return_code [catch {exec /usr/lib/nis/nisshowcache} rc]
	if {$return_code != 0} {
		WSet add.ns_scope -!active
	}

	WCreate text -id add.user -owner add_popup -store 8 \
		-label $ADD_UACCESS_LABEL -underlined -display 12 \
		-help [help add.uaccess]

#	Move the above text item down another row, so we have some space
#	in which to offset the gadgets associated with the user access list.
	WSet add.user -y [expr {[WGet add.user -y] + [WRows add_popup 1]}]


#	Create the menu that will be attached to the `Edit' button.
	WCreate menu -id add.uaccess_edit_menu \
		-callback add.edit_notify \
		-menu_strings $ADD_EDIT_MENU_CHOICES \
		-help [help add.uaccess] \
		-default [expr {[lsearch $ADD_EDIT_MENU_CHOICES \
				$ADD_EDIT_MENU_INSERT] + 1}]

#	Create the `Edit' button to the right of the preceding text field,
#	while also attaching it menu.
	WSet add_popup -horizontal
	WCreate button -id add.edit_button -owner add_popup \
		-label $ADD_EDIT_BUTTON_LABEL -menu add.uaccess_edit_menu \
		-help [help add.uaccess]
	WSet add_popup -vertical

	WCreate scroll_list -id add.uaccess -owner add_popup \
		-width [WCols add_popup [expr {$ADD_TEXT_DISPLAY_LENGTH - 2}]] \
		-non-exclusive -choose_none -read_only \
		-rows 3 -horizontal -label {} \
		-help [help add.uaccess]

	WCreate button -id add.apply -owner add_popup \
		-callback add.apply_notify \
		-help [help add.apply] \
		-label $ADD_APPLY_LABEL

	WSet add_popup -horizontal

	WCreate button -id add.reset -owner add_popup \
		-callback add.reset_notify \
		-help [help add.reset] \
		-label $ADD_RESET_LABEL

	WCreate button -id add.help -owner add_popup \
		-callback add.help_notify \
		-help [help help_button] \
		-label $HELP_BUTTON_LABEL

	set y [expr {[WGet add.apply -y] + [WRows add_popup 2]}]
	WSet add.apply -y $y
	WSet add.reset -y $y
	WSet add.help -y $y


#	Popup is created, but we gotta make it OPENLOOK compliant
#	by right-justifying the panel item labels so that they
#	all line up with the longest label.
	align_panel_items add_popup \
		add.printername		add.print_server \
		add.comment		add.serial_port \
		add.print_type		add.file_contents \
		add.fault		add.system_default \
		add.banner		add.ns_scope \
		add.user		\
		add.uaccess		\


#	Position the `Edit' button so that it right-justifies with the
#	the edge of the scrollbar of the user access scrolling list.
	set x [expr {[WGet add.uaccess -value_x] + \
		[WCols add_popup $ADD_TEXT_DISPLAY_LENGTH]}]
	set x [expr {$x - [WGet add.edit_button -width]}]
	WSet add.edit_button -x $x

#	Set the display length for the user access text entry field to
#	almost reach the `Edit' button.
	set len [expr {$ADD_TEXT_DISPLAY_LENGTH - \
			[string length $ADD_EDIT_BUTTON_LABEL]}]
	set len [expr $len-4]
	WSet add.user -display $len

#	Position the next text item so that characters in it are at the
#	same vertical position as the characters inside the `Edit' button
#	image - we can do this reasonably well by offsetting the default
#	position of the text item by say, 1/4 the font height.
	set dy [expr {[lindex [WGet add_popup -fontsize {A}] 1] / 4}]
	WSet add.user -y [expr {[WGet add.edit_button -y] + $dy}]

#	Now apply optimal horizontal fit.
	WSet add_popup -fit_width -fit_height

#	Center the action buttons.
	center_3buttons add_popup add.apply add.reset add.help

	set add_popup_created 1
}




#################### backup_add_popup ###################
#
#	Procedure to backup values for the Add Host window, so
#	they can easily be reset upon click on the "Reset" button.
#
proc backup_add_popup {} {

	global add_externs;	eval $add_externs

	set add_printername	[WGet add.printername    -value]
	set add_print_server	[WGet add.print_server   -value]
	set add_comment		[WGet add.comment        -value]
	set add_serial_port  	[WGet add.serial_port    -value]

	set add_print_type	[WGet add.print_type -choice_string \
			[WGet add.print_type -value]]

	set add_contents	[WGet add.file_contents  -value]
	set add_fault		[WGet add.fault  	 -value]
	set add_sysdefault	[WGet add.system_default -value]
	set add_banner		[WGet add.banner	 -value]
	set add_ns_scope	[WGet add.ns_scope	 -value]
	set add_user		[WGet add.user		 -value]

	set add_uaccess {}
	for {set i 0} {$i < [WGet add.uaccess -nrows]} {incr i} {
		lappend add_uaccess [WGet add.uaccess -choice_string $i]
	}
}




#################### add.edit_notify ###################
#
#	Notify proc for the `Edit' button in the Add Printer
#	popup window, associated with editting of the User
#	Access List for the printer.  It simply call the generic
#	notifier for editting a user access list, passing in the
#	unique prefix for identifying items within the Add Window.
#
proc add.edit_notify {menu item} {
	user_access_edit add $item
}




#################### user_access_edit ###################
#
#	Generic notifier associated with editting of a User
#	Access List for the printer.  Utilized by both the
#	Add Printer window and the Modify Printer window.
#
#	The `op' argument is the unique prefix that is used
#	to identify items within the specific window.  Note
#	that this assumes items and operation associated with
#	the user access list are identical between all windows
#	that utilize this utility.
#
#	If the `Delete' option is selected from the menu, then
#	all selected user entries are deleted from the list
#
#	If the `Insert' option was selected, then the value
#	of the text field into which the user should have typed
#	the new user being granted access, is inserted into the
#	user access scroll list.  A sorted list is maintained.
#
proc user_access_edit {op item} {

	global add_externs;	eval $add_externs

#	Get the menu selection
	set select [lindex $ADD_EDIT_MENU_CHOICES [expr $item-1]]

#	Delete selected entries
	if ![string compare $select $ADD_EDIT_MENU_DELETE] {
		set access {}
		for {set i 0} {$i < [WGet $op.uaccess -nrows]} {incr i} {
			if [WGet $op.uaccess -unselect $i] {
				lappend access [WGet $op.uaccess \
						-choice_string $i]
			}
		}
		WSet $op.uaccess -choice_strings $access
		return
	}

#	Insert new entry
	if ![string compare [WGet $op.user -value] {}] { return }
	set access {}
	for {set i 0} {$i < [WGet $op.uaccess -nrows]} {incr i} {
		lappend access [WGet $op.uaccess -choice_string $i]
	}

	lappend access [WGet $op.user -value]
	set access [lsort $access]
	WSet $op.uaccess -choice_strings [lsort $access]
	WSet $op.uaccess -select [lsearch $access [WGet $op.user -value]]
	WSet $op.user -value {}
}
