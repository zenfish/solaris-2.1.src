#
#ident	"@(#)add_port.t	1.1	92/06/17 SMI"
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
set PP_TYPE_LABEL	{Printer Port:}
set PP_BANNER_LABEL	[concat $TOOL_NAME: Specify Printer Port]
set PP_APPLY_LABEL	{Apply}
set PP_RESET_LABEL	{Reset}

set PP_NO_PRTTYPE	{You have not specified a printer port.}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set pp_popup_created		0
set pp_printer_port		{}

set pp_externs \
{global PP_TYPE_LABEL		PP_BANNER_LABEL \
	PP_APPLY_LABEL		PP_RESET_LABEL \
	PP_NO_PRTTYPE 		\
	\
	pp_popup_created 	pp_printer_port \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### printer_port_notify ###################
#
#	Notify proc for specifying a printer type.
#
#
proc printer_port_notify {item value} {

	global pp_externs;	eval $pp_externs
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

#	Default type is what the user selected.  If "Other"
#	was selected, default to nothing.
	set default_type [WGet $item -choice_string $value]
	if ![string compare $default_type $ADD_PTYPE_OTHER] {
		set default_type {}
	} else {
		return
	}

#	Check to see if the popup was already created.
#	Then display it, but only if it isn't already displayed.
	if {$pp_popup_created && \
	    [WGet pp_popup -visible]} {
		WSet pp.type -value $default_type
		set pp_printer_port [WGet pp.type -value]
		return
	}

	set_all_windows $windows busy
	create_pp_popup
	WSet pp.type -value $default_type
	set pp_printer_port [WGet pp.type -value]
	WSet pp_popup -visible
	set_all_windows $windows !busy
}




#################### create_pp_popup ###################
#
#	Create the Printer Type specification popup
#
proc create_pp_popup {} {

	global add_externs;	eval $add_externs
	global ns_externs;	eval $ns_externs
	global pp_externs;	eval $pp_externs
	global global_externs;	eval $global_externs

#	Check to see if the pp_popup was already created.
	if $pp_popup_created {
		return
	}


#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the popup is set to vertical orientation
	WCreate popup -id pp_popup -owner frame -vertical \
		-help [help pp_popup] -footer_on \
		-label $PP_BANNER_LABEL

	lappend windows pp_popup
	anchor_footers

	set left_margin 1
	set top_margin 1
	WCreate text -id pp.type -owner pp_popup \
		-x [WCol pp_popup 1] \
		-y [WRow pp_popup 1] \
		-display $MAXTXTLEN -store 64 \
		-help [help pp.type] \
		-label $PP_TYPE_LABEL

	WCreate button -id pp.apply \
		-y [expr {[WGet pp.type -y] + [WRow pp_popup 3]}] \
		-owner pp_popup \
		-callback pp.apply_notify \
		-help [help pp.apply] \
		-label $PP_APPLY_LABEL

	WSet pp_popup -horizontal

	WCreate button -id pp.reset \
		-owner pp_popup \
		-label $PP_RESET_LABEL \
		-callback pp.reset_notify \
		-help [help pp.reset]

#	Tight fit window boundaries around all items.
	WSet pp_popup -fit_width -fit_height

#	Center the action buttons within the window.
	center_2buttons pp_popup pp.apply pp.reset

	set pp_popup_created 1
}




#################### pp.apply_notify ###################
#
# 	Notify proc for the apply button in the Printer Port popup.
#
proc pp.apply_notify {item} {

	global method_externs;	eval $method_externs;
	global add_externs;	eval $add_externs;
	global pp_externs;	eval $pp_externs;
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

	set porttype [WGet pp.type -value]

	if ![string compare $porttype {}] {
		display_errmsg $focus_object $PP_NO_PRTTYPE
		WSet $focus_object -callback_err
		set_all_windows $windows !busy
		return
	}

#	If new port, take out Other option, 
#	append to current list and put back Other option.
	set i [lsearch $printer_port_choices $porttype]
	if {$i < 0} {

#		Find where "Other" menu item option is in the list.
		set i [lsearch $printer_port_choices $ADD_PTYPE_OTHER]

#		Remove the "Other" option:
		set printer_port_choices [lrange $printer_port_choices 0 [incr i -1]]

#		Append the new printer type.
		lappend printer_port_choices $porttype

#		Append the "Other" option to the list.
		lappend printer_port_choices $ADD_PTYPE_OTHER

#		Apply list to Printer Port stack item.
		WSet add.serial_port -choice_strings $printer_port_choices
	}

	WSet add.serial_port -value [lsearch $printer_port_choices $porttype]
	set pp_printer_port $porttype
	set_all_windows $windows !busy

}



#################### pp.reset_notify ###################
#
#	Notify procedure for the Printer Type popup Reset button.
#	Restore displayed values from backed up variables.
#
proc pp.reset_notify {item} {

	global	pp_externs;	eval $pp_externs

	WSet $item -callback_err
	set_item_value pp.type  $pp_printer_port
}
