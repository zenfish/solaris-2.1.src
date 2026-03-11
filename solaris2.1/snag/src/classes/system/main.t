#
#ident	"@(#)main.t	1.14	92/08/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Main program for Host Manager GUI.



set NAME_SERVICE_BUTTON_LABEL	{Naming Service...}
set EDIT_BUTTON_LABEL		{Edit}
set EDIT_MENU_ADD		{Add Host...}
set EDIT_MENU_VIEW		{View Host...}
set EDIT_MENU_DELETE		{Delete Host}
set EDIT_MENU_RINSTALL		{Enable Remote Install...}
set FIND_BUTTON_LABEL		{Find...}
set ICON_LABEL			{Hosts}
set HOST_LIST_LABEL		{Hosts:}
set TOOL_OPENING		[concat Opening $TOOL_NAME]
set MAIN_HELP_BUTTON_LABEL	{Help...}


# Menu entries and their notify procs.  They must be in a
# 1-1 correspondence. ie, the ordinal position of the displayable text for a
# menu item MUST be identical to the ordinal position of its associated
# notify proc.

set EDIT_MENU_PROCS	[list \
	add_notify \
	view_notify \
	delete_notify \
	{} \
	priv_notify \
]
set EDIT_MENU_CHOICES	[concat \
	[list $EDIT_MENU_ADD] \
	[list $EDIT_MENU_VIEW] \
	[list $EDIT_MENU_DELETE] \
	[list {}] \
	[list $EDIT_MENU_RINSTALL] \
]


set main_externs \
{global	EDIT_MENU_CHOICES	EDIT_MENU_VIEW \
	EDIT_MENU_DELETE	EDIT_MENU_RINSTALL \
}


#################### edit_notify ###################
#
#	Notify proc for the `Edit' button-menu.
#	This is generic for all menu items in the menu.  Specific
#	callbacks for each menu item should be in the EDIT_MENU_PROCS
#	list, into which we index to call the proper callback
#	for the selected item.
#
proc edit_notify {menu item} {
	global	EDIT_MENU_PROCS

	set notify_proc [lindex $EDIT_MENU_PROCS [expr $item-1]]
	if ![string length $notify_proc] {
		return
	}
	$notify_proc $item
}





#################### syslist_notify ###################
#
#	Notify proc for List selection
#
proc syslist_notify {item string client_data op} {

	global global_externs;	eval $global_externs
	global view_externs;	eval $view_externs

#	Clear the base frame footer for any oustanding msgs.
	WSet frame -leftfooter {}

#	We play games with the scrolling list, so that we can have
#	it be exclusive, but also have nothing selected.  So if it's
#	currently non-exclusive, then make it exclusive.

	if [WGet syslist -non-exclusive] {
		WSet syslist -exclusive -!choose_none
	}

#	If entry is unselected, NULL out our global selection variable.
	if ![string compare $op unselect] {
		set selection(syslist) {}
		set selection_num(syslist) -1
		set_edit_functions inactive

		return
	}

#	Otherwise, record the selection.
	set selection(syslist) $string

	set_edit_functions active
	set selection_num(syslist) [lsearch $host_list $selection(syslist)]

	if ![string compare $op doubleclick] {
		view_notify syslist
	}

}

#################### main_help_notify ###################
#
#	Notify proc for Help button on main panel
#
proc main_help_notify {item} {
	helpopen $item {system.hh:1 #hostmgr.basewin}
	return
}



#################### set_edit_functions ###################
#
#	Utility for enabling functions which require a selection
#	to be made.
#
proc set_edit_functions {state} {

	global main_externs;	eval $main_externs

	set i [lsearch $EDIT_MENU_CHOICES $EDIT_MENU_VIEW]
	if [WGet edit_menu -pinnable] {incr i}
	WSet edit_menu -$state [expr $i+1]

	set i [lsearch $EDIT_MENU_CHOICES $EDIT_MENU_DELETE]
	if [WGet edit_menu -pinnable] {incr i}
	WSet edit_menu -$state [expr $i+1]

	set i [lsearch $EDIT_MENU_CHOICES $EDIT_MENU_RINSTALL]
	if [WGet edit_menu -pinnable] {incr i}
	WSet edit_menu -$state [expr $i+1]
}





############################ MAIN PROGRAM ########################

# Create base frame.  Note that we create this as invisible, as the
# Name Service Selection popup will be presented first.
WCreate base -id frame -label $TOOL_NAME -footer_on -help [help frame] \
	-!resize -invisible -leftfooter $TOOL_OPENING

set windows {frame}

# Create the icons
WCreate image -id glyph -icon_file [where_am_i]/hostmgr.mono.icon
WCreate image -id mask -icon_file [where_am_i]/hostmgr.mask.icon
WCreate icon -id icon -transparent -image glyph -mask mask -label $ICON_LABEL
WSet frame -icon icon

# Create main control panel for buttons/menus
WCreate panel -id control -owner frame -noborder -help [help BasewinControls]

# Create menus that will be attached to control buttons
WCreate menu -id edit_menu -callback edit_notify \
	-help [help edit_menu] \
	-default [expr {[lsearch $EDIT_MENU_CHOICES $EDIT_MENU_ADD] + 1}] \
	-menu_strings $EDIT_MENU_CHOICES -auto_pin_window frame {}

for {set i 0} {$i < [llength $EDIT_MENU_CHOICES]} {incr i} {
	set j $i
	if [WGet edit_menu -pinnable] {incr j}
	if ![string length [lindex $EDIT_MENU_CHOICES $i]] {
		WSet edit_menu -inactive [expr $j+1]
	}
}

set_edit_functions inactive

# Set left and top margin indentation.  Since the items being laid out
# are buttons, we need to specify the top margin in terms of the font,
# and not in terms of character rows.  This is because XView will alter
# the width of the row to be in terms of the button image - and thus
# row 1 is much further south than we want it to be.

set left_margin [WCol control 1]
set top_margin [lindex [WGet control -fontsize { }] 1]


# Create controls, attaching menus as needed.  Lay down the first
# control explicitly specifying the Y position.  The other items
# will inherit this.

WCreate button -id edit_button -owner control \
	-label $EDIT_BUTTON_LABEL -help [help edit_button] -menu edit_menu \
	-y $top_margin
WCreate button -id find_button -owner control \
	-callback display_find_popup -help [help find_button] \
	-label $FIND_BUTTON_LABEL
# leave a gap before next (group of) buttons
set x [expr {[WGet find_button -x] + [WGet find_button -width]}]
set x [expr {$x + [WCol control 2]}]
WCreate button -id name_service_button -owner control \
	-callback display_name_service_popup -help [help name_service_button] \
	-label $NAME_SERVICE_BUTTON_LABEL \
	-x $x
# leave a gap before next (group of) buttons
set x [expr {[WGet name_service_button -x] + \
	[WGet name_service_button -width]}]
set x [expr {$x + [WCol control 2]}]
WCreate button -id main_help_button -owner control \
	-callback main_help_notify \
	-label $MAIN_HELP_BUTTON_LABEL \
	-x $x \
	-help [help help_button]
# Allow at least 2 character widths between last button and icon image.
set x [expr {[WGet main_help_button -x] + \
	[WGet main_help_button -width]}]
set x [expr {$x + [WCol control 2]}]


# Create an icon image of what this application is administering.
set size 32
WCreate image -id glyph$size -icon_file [where_am_i]/hostmgr$size.mono.icon
WCreate message -id icon_msg -owner control -image glyph$size \
	-help [help icon_image]
set size [WGet icon_msg -width]

# Center the image vertically with respect to the buttons.  Just pick any
# button in the top row as a reference.
set height [WGet edit_button -height]
if {$height < $size} {
	set offset [expr {$size - $height}]
	set offset [expr {$offset >> 1}]
	WSet icon_msg -y [expr {[WGet edit_button -y] - $offset}] -x $x
} else {
	set offset [expr {$height - $size}]
	set offset [expr {$offset >> 1}]
	WSet icon_msg -y [expr {[WGet edit_button -y] + $offset}] -x $x
}

# Trash local variables we don't need anymore
unset size
unset height
unset x

# Apply optimal fit.
WSet control -fit_width -fit_height

# Now create a seperate panel below the top panel.  This is because we
# want the button menus in the top panel to display directly below each
# button, and so the top panel must have maintain a horizontal layout.
# This bottom panel will contain any remaining control items which
# can be layed out any way you want.
WCreate panel -id control2 -owner frame -noborder -x 0 \
	-y [WGet control -height] -vertical -help [help BasewinControls]

# Overlap the top panel a bit, say 1/3 the default font height.
set overlap [expr {[lindex [WGet control2 -fontsize { }] 1] / 3}]
WSet control2 -y [expr {[WGet control -height] - $overlap}]

# Create label for scrolling list.  We use a message item for this.
WCreate message -id syslist_label -owner control2 -label $HOST_LIST_LABEL \
	-bold -help [help syslist] -x $left_margin -y 0

# Create scrolling list below its label.  We want it to be a minimum
# display width of 32 characters.
WCreate scroll_list -id syslist -owner control2 -rows 10 -non-exclusive \
	-choose_none -callback syslist_notify -read_only \
	-width [WCol control 32] -help [help syslist] -x $left_margin \
	-y [lindex [WGet control2 -fontsize $HOST_LIST_LABEL] 1]

# Add a little space between the scroll list label, and the list itself.
# Use say 1/3 the default height.
set overlap [expr {[lindex [WGet control2 -fontsize { }] 1] / 3}]
WSet syslist -y [expr {[WGet syslist -y] + $overlap}]

# Apply optimal fit to 2nd panel.
WSet control2 -fit_height -fit_width

# Tool width is widest of the 2 panels.
if {[WGet control2 -width] > [WGet control -width]} {
	WSet control -width [WGet control2 -width]
} else {
	WSet control2 -width [WGet control -width]
}

# Expand scrolling list to panel border, with adjustment for scrollbar.
WSet syslist -width [expr {[WGet control2 -width] - [WCol control2 5]}]

# Optimal window fit for frame.
WSet frame -fit_width -fit_height

# Initialize default NameService
create_ns_popup
name_service_choice_notify ns.name_service [WGet ns.name_service -value]
WSet ns_popup -leftfooter {}
WSet ns_popup -visible
