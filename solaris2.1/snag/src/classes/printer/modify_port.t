#
#ident	"@(#)modify_port.t	1.1	92/06/17 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# Script for implementing the Printer Port popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.  Eventually, the actually default strings
# will be pumped thru a gettext() interface so that we are fully
# internationalized and displayable text can be localized.

# Labels for Printer Port window
set MP_TYPE_LABEL	{Printer Port:}
set MP_BANNER_LABEL	[concat $TOOL_NAME: Specify Printer Port]
set MP_APPLY_LABEL	{Apply}
set MP_RESET_LABEL	{Reset}
set MP_PORT_OTHER	{Other...}

set MP_NO_PORT		{You have not specified a printer port.}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set mp_popup_created		0
set mp_printer_port		{}

set mp_externs \
{global MP_TYPE_LABEL		MP_BANNER_LABEL \
	MP_APPLY_LABEL		MP_RESET_LABEL \
	MP_NO_PORT 		MP_PORT_OTHER \
	\
	mp_popup_created 	mp_printer_port \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### modify_port_notify ###################
#
#	Notify proc for specifying a printer type.
#
#
proc modify_port_notify {item value} {

	global mp_externs;	eval $mp_externs
	global modify_externs;	eval $modify_externs
	global global_externs;	eval $global_externs

#	Default type is what the user selected.  If "Other"
#	was selected, default to nothing.
	set default_type [WGet $item -choice_string $value]
	if ![string compare $default_type $MP_PORT_OTHER] {
		set default_type {}
	} else {
		return
	}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$mp_popup_created && \
	    [WGet mp_popup -visible]} {
		WSet mp.type -value $default_type
		set mp_printer_port [WGet mp.type -value]
		return
	}

	set_all_windows $windows busy
	create_mp_popup
	WSet mp.type -value $default_type
	set mp_printer_port [WGet mp.type -value]
	WSet mp_popup -visible
	set_all_windows $windows !busy
}




#################### create_mp_popup ###################
#
#	Create the Printer Type specification popup
#
proc create_mp_popup {} {

	global modify_externs;	eval $modify_externs
	global ns_externs;	eval $ns_externs
	global mp_externs;	eval $mp_externs
	global global_externs;	eval $global_externs

#	Check to see if the mp_popup was already created.
	if $mp_popup_created {
		return
	}


#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the popup is set to vertical orientation
	WCreate popup -id mp_popup -owner frame -vertical \
		-help [help mp_popup] -footer_on \
		-label $MP_BANNER_LABEL

	lappend windows mp_popup
	anchor_footers

	set left_margin 1
	set top_margin 1
	WCreate text -id mp.type -owner mp_popup \
		-x [WCol mp_popup 1] \
		-y [WRow mp_popup 1] \
		-display $MAXTXTLEN -store 64 \
		-help [help mp.type] \
		-label $MP_TYPE_LABEL

	WCreate button -id mp.apply \
		-y [expr {[WGet mp.type -y] + [WRow mp_popup 3]}] \
		-owner mp_popup \
		-callback mp.apply_notify \
		-help [help mp.apply] \
		-label $MP_APPLY_LABEL

	WSet mp_popup -horizontal

	WCreate button -id mp.reset \
		-owner mp_popup \
		-label $MP_RESET_LABEL \
		-callback mp.reset_notify \
		-help [help mp.reset]

#	Tight fit window boundaries around all items.
	WSet mp_popup -fit_width -fit_height

#	Center the action buttons within the window.
	center_2buttons mp_popup mp.apply mp.reset

	set mp_popup_created 1
}




#################### mp.apply_notify ###################
#
# 	Notify proc for the apply button in the Printer Port popup.
#
proc mp.apply_notify {item} {

	global method_externs;	eval $method_externs;
	global modify_externs;	eval $modify_externs;
	global mp_externs;	eval $mp_externs;
	global global_externs;	eval $global_externs;

	set_all_windows $windows busy

#	Determine the object focus for Notices.  This is the object
#	on which the user initiated some action.  The global variable
#	`input_focus' will indicate if the object was OTHER THAN the
#	default widget to which this notifier is associated.
	if ![string compare $input_focus {}] {
		set focus_object $item
	} else {
		set focus_object $input_focus
	}

	set porttype [WGet mp.type -value]

	if ![string compare $porttype {}] {
		display_errmsg $focus_object $MP_NO_PORT
		WSet $focus_object -callback_err
		set_all_windows $windows !busy
		return
	}

#	If new port, take out Other option, 
#	append to current list and put back Other option.
	set i [lsearch $modify_other_ports $porttype]
	if {$i < 0} {

#		Find where "Other" menu item option is in the list.
		set i [lsearch $modify_other_ports $MP_PORT_OTHER]

#		Remove the "Other" option:
		set modify_other_ports [lrange $modify_other_ports 0 [incr i -1]]

#		Append the new printer type.
		lappend modify_other_ports $porttype

#		Append the "Other" option to the list.
		lappend modify_other_ports $MP_PORT_OTHER

#		Apply list to Printer Port stack item.
		WSet modify.serial_port -choice_strings $modify_other_ports
	}

	WSet modify.serial_port -value [lsearch $modify_other_ports $porttype]
	set mp_printer_port $porttype
	set_all_windows $windows !busy

}



#################### mp.reset_notify ###################
#
#	Notify procedure for the Printer Type popup Reset button.
#	Restore displayed values from backed up variables.
#
proc mp.reset_notify {item} {

	global	mp_externs;	eval $mp_externs

	WSet $item -callback_err
	set_item_value mp.type  $mp_printer_port
}
