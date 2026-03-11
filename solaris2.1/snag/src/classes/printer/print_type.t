#
#ident	"@(#)print_type.t	1.4	92/07/25 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

# Script for implementing the Printer Model popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.  Eventually, the actually default strings
# will be pumped thru a gettext() interface so that we are fully
# internationalized and displayable text can be localized.

# Labels for Printer Model window
set PT_TYPE_LABEL	{Printer Model:}
set PT_BANNER_LABEL	[concat $TOOL_NAME: Specify Printer Model]
set PT_APPLY_LABEL	{Apply}
set PT_RESET_LABEL	{Reset}

set PT_NO_PRTTYPE	{You have not specified a printer model.}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set pt_popup_created		0
set pt_print_type		{}

set pt_externs \
{global PT_TYPE_LABEL		PT_BANNER_LABEL \
	PT_APPLY_LABEL		PT_RESET_LABEL \
	PT_NO_PRTTYPE 		\
	\
	pt_popup_created 	pt_print_type \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################



#################### print_type_notify ###################
#
#	Notify proc for specifying a printer type.
#
#
proc print_type_notify {item value} {

	global pt_externs;	eval $pt_externs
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
	if {$pt_popup_created && \
	    [WGet pt_popup -visible]} {
		WSet pt.type -value $default_type
		set pt_print_type [WGet pt.type -value]
		return
	}

	set_all_windows $windows busy
	create_pt_popup
	WSet pt.type -value $default_type
	set pt_print_type [WGet pt.type -value]
	WSet pt_popup -visible
	set_all_windows $windows !busy
}




#################### create_pt_popup ###################
#
#	Create the Printer Model specification popup
#
proc create_pt_popup {} {

	global add_externs;	eval $add_externs
	global ns_externs;	eval $ns_externs
	global pt_externs;	eval $pt_externs
	global global_externs;	eval $global_externs

#	Check to see if the pt_popup was already created.
	if $pt_popup_created {
		return
	}


#	We don't explicitly set x/y pixel coordinates, so make sure
#	item layout for the popup is set to vertical orientation
	WCreate popup -id pt_popup -owner frame -vertical \
		-help [help pt_popup] -footer_on \
		-label $PT_BANNER_LABEL

	lappend windows pt_popup
	anchor_footers

	set left_margin 1
	set top_margin 1
	WCreate text -id pt.type -owner pt_popup \
		-x [WCol pt_popup 1] \
		-y [WRow pt_popup 1] \
		-display $MAXTXTLEN -store 64 \
		-help [help pt.type] \
		-label $PT_TYPE_LABEL

	WCreate button -id pt.apply \
		-y [expr {[WGet pt.type -y] + [WRow pt_popup 3]}] \
		-owner pt_popup \
		-callback pt.apply_notify \
		-help [help pt.apply] \
		-label $PT_APPLY_LABEL

	WSet pt_popup -horizontal

	WCreate button -id pt.reset \
		-owner pt_popup \
		-label $PT_RESET_LABEL \
		-callback pt.reset_notify \
		-help [help pt.reset]

#	Tight fit window boundaries around all items.
	WSet pt_popup -fit_width -fit_height

#	Center the action buttons within the window.
	center_2buttons pt_popup pt.apply pt.reset

	set pt_popup_created 1
}




#################### pt.apply_notify ###################
#
# 	Notify proc for the apply button in the Printer Model popup.
#
proc pt.apply_notify {item} {

	global method_externs;	eval $method_externs;
	global add_externs;	eval $add_externs;
	global pt_externs;	eval $pt_externs;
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

	set ptype [WGet pt.type -value]

	if ![string compare $ptype {}] {
		display_errmsg $focus_object $PT_NO_PRTTYPE
		WSet $focus_object -callback_err
		set_all_windows $windows !busy
		return
	}

#	If new printtype, take out Other option, 
#	append to current list and put back Other option.
	set i [lsearch $print_type_choices $ptype]
	if {$i < 0} {

#		Find where "Other" menu item option is in the list.
		set i [lsearch $print_type_choices $ADD_PTYPE_OTHER]

#		Remove the "Other" option:
		set print_type_choices [lrange $print_type_choices 0 [incr i -1]]

#		Append the new printer type.
		lappend print_type_choices $ptype

#		Append the "Other" option to the list.
		lappend print_type_choices $ADD_PTYPE_OTHER

#		Apply list to Printer Stack stack item.
		WSet add.print_type -choice_strings $print_type_choices
	}

	WSet add.print_type -value [lsearch $print_type_choices $ptype]
	set pt_print_type $ptype
	set_all_windows $windows !busy

}



#################### pt.reset_notify ###################
#
#	Notify procedure for the Printer Model popup Reset button.
#	Restore displayed values from backed up variables.
#
proc pt.reset_notify {item} {

	global	pt_externs;	eval $pt_externs

	WSet $item -callback_err
	set_item_value pt.type  $pt_print_type
}
