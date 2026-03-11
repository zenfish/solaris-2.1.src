#
#ident	"@(#)main.t	1.12	92/08/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Main program for Printer Manager GUI.


set NAME_SERVICE_BUTTON_LABEL	{Naming Service...}
set EDIT_BUTTON_LABEL		{Edit}
set VIEW_BUTTON_LABEL		{View}
set GOTO_BUTTON_LABEL		{Goto:}
set HELP_BUTTON_LABEL		{Help...}
set EDIT_MENU_ADD		{Add Printer}
set EDIT_ADD_SUBMENU_REMOTE	[concat Add $EDIT_ADD_REMOTE...]
set EDIT_ADD_SUBMENU_LOCAL	[concat Add $EDIT_ADD_LOCAL...]
set EDIT_MENU_MOD		{Modify Printer...}
set EDIT_MENU_DELETE		{Delete Printer}
set VIEW_MENU_SHOWNET		{Show NIS+ Printers...}
set VIEW_MENU_FIND		{Find...}
set GOTO_MENU_ENTRY		{Entry}
set ICON_LABEL			{Printers}
set PRINT_CONFIGURATIONS_LABEL	{Print Configurations on Host: }
set PRINTER_LIST_NAME_LABEL	{Printer Name}
set PRINTER_LIST_HOST_LABEL	{Printer Server}
set PRINTER_LIST_COMMENT_LABEL	{Comment}
set RIGHTFOOTER_LEAD		{Default Printer:}
set NO_DEFAULT			{None}
set TOOL_OPENING		[concat Opening $TOOL_NAME]

set NO_HOST \
{Please enter a valid hostname, or select one from the menu.}

set LIST_WAIT			{Loading...}
set LIST_FAILED			{}
set LIST_SUCCEEDED		{}
set default_printer		$NO_DEFAULT

# Menu entries and their notify procs.  They must be in a
# 1-1 correspondence. ie, the ordinal position of the displayable text for a
# menu item MUST be identical to the ordinal position of its associated
# notify proc.

set EDIT_MENU_PROCS	[list \
	edit_add_submenu_notify \
	modify_notify \
	delete_notify \
]
set EDIT_ADD_SUBMENU_PROCS	[list \
	add_client_notify \
	add_notify \
]
# Note: Because some of these choices have pullrights associated with them,
# you will need to change not only this list but also some executable code
# below if you change this menu.
set EDIT_MENU_CHOICES	[concat \
	[list $EDIT_MENU_ADD] \
	[list $EDIT_MENU_MOD] \
	[list $EDIT_MENU_DELETE] \
]
set EDIT_MENU_ITEMS	[list \
	add_menu_item_1 \
	add_menu_item_2 \
	add_menu_item_3 \
]
	
set EDIT_ADD_SUBMENU_CHOICES	[concat \
	[list $EDIT_ADD_SUBMENU_REMOTE] \
	[list $EDIT_ADD_SUBMENU_LOCAL] \
]

set VIEW_MENU_PROCS	[list \
	display_name_service_popup \
	display_find_popup \
]
set VIEW_MENU_CHOICES	[concat \
	[list $VIEW_MENU_SHOWNET] \
	[list $VIEW_MENU_FIND] \
]

set min_control2_height		0
set min_frame_width		0
set frame_width			0
set frame_height		0
set narrow_horizspace		0
set normal_horizspace		0
set wide_horizspace		0

set goto_menu_choices		[concat \
	[list $GOTO_MENU_ENTRY] \
	[exec uname -n] \
]


set DEFAULT_PRINTER_FILE	{/etc/lp/default}
set NIS_CLIENT_FILE		{/var/nis/NIS_COLD_START}

set main_externs \
{global	EDIT_MENU_CHOICES	EDIT_MENU_MOD \
	EDIT_MENU_DELETE	VIEW_BUTTON_LABEL \
	HELP_BUTTON_LABEL \
	VIEW_MENU_SHOWNET	VIEW_MENU_FIND \
	VIEW_MENU_CHOICES	GOTO_MENU_ENTRY \
	NO_HOST			LIST_WAIT \
	LIST_FAILED		LIST_SUCCEEDED \
	EDIT_ADD_REMOTE		EDIT_ADD_LOCAL \
	RIGHTFOOTER_LEAD \
	\
	min_control2_height	min_frame_width \
	frame_width		frame_height \
	narrow_horizspace	normal_horizspace \
	wide_horizspace \
	goto_menu_choices	\
	PRINT_CONFIGURATIONS_LABEL \
	PRINTER_LIST_NAME_LABEL \
	PRINTER_LIST_HOST_LABEL \
	PRINTER_LIST_COMMENT_LABEL \
	DEFAULT_PRINTER_FILE \
	default_printer		NO_DEFAULT \
	NIS_CLIENT_FILE \
}


#################### do_rightfooter ###################
#
#	To set up the right footer, we want to
#	use the current default printer for the
#	system:
#
proc do_rightfooter {} {

	global main_externs;	eval $main_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs

	set orig_system [exec uname -n]
	set args {}

	if {$orig_system == $current_system} {
		if ![file exists $DEFAULT_PRINTER_FILE] {
			set default_printer $NO_DEFAULT
		} else {
			set default_printer [exec lpstat -d]
			set index [llength $default_printer]
			set default_printer \
				[lindex $default_printer [expr $index-1]]
		}
		WSet frame -rightfooter \
			[concat $RIGHTFOOTER_LEAD $default_printer]
		return
	}

#	Run the method.  All output will be returned in $results.
	set filters $P_DEF_PRT_NAME
	set results [apm $MODE -a $filters $C_CLASS $M_GET_DEF_PRT \
			$current_system $args]


#	Check global variable `errno' for method status.
#	If any error, just give value of "Unknown"
	if {$errno != 0} {
		set default_printer $UNKNOWN
	} else {
		set default_printer $results
	}

	WSet frame -rightfooter \
		[concat $RIGHTFOOTER_LEAD [lindex $default_printer 0]]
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
	global	EDIT_MENU_PROCS EDIT_MENU_ITEMS

	set index [lsearch $EDIT_MENU_ITEMS $item]
	set notify_proc [lindex $EDIT_MENU_PROCS $index]
	if ![string length $notify_proc] {
		return
	}
	$notify_proc $item
}




#################### edit_add_notify ###################
#
#	Notify proc for the `Edit' add pullright button-menu.
#	This is generic for all menu items in the menu.  Specific
#	callbacks for each menu item should be in the EDIT_ADD_SUBMENU_PROCS
#	list, into which we index to call the proper callback
#	for the selected item.
#
proc edit_add_notify {menu item} {
	global	EDIT_ADD_SUBMENU_PROCS

	set notify_proc [lindex $EDIT_ADD_SUBMENU_PROCS [expr $item-1]]
	if ![string length $notify_proc] {
		return
	}
	$notify_proc $item
}
proc edit_add_submenu_notify {item} {
# needs work -- this code works, but it isn't the right way to do it
# in particular, it ignores the sub-menu's choice of default
	edit_add_notify edit_add_submenu 1
	return
}




#################### view_notify ###################
#
#	Notify proc for the `View' button-menu.
#	This is generic for all menu items in the menu.  Specific
#	callbacks for each menu item should be in the VIEW_MENU_PROCS
#	list, into which we index to call the proper callback
#	for the selected item.
#
proc view_notify {menu item} {
	global	VIEW_MENU_PROCS

	set notify_proc [lindex $VIEW_MENU_PROCS [expr $item-1]]
	if ![string length $notify_proc] {
		return
	}
	$notify_proc $item
}




#################### goto_text_notify ###################
#
#	Notifier for the carriage return in the GoTo text
#	field of the main control panel.  It simply calls
#	the `Goto' button-menu's notifier, with the "Entry"
#	menu item as the selected item.
#
proc goto_text_notify {item char} {
	goto_notify goto_menu 1
}


#################### goto_notify ###################
#
#	Notify proc for the `Goto' button-menu.
#	This is generic for all menu items in the menu.
#
proc goto_notify {menu item} {

	global main_externs;	eval $main_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs

	set host [lindex $goto_menu_choices [expr $item-1]]
	if ![string compare $host $GOTO_MENU_ENTRY] {
		if ![string compare [WGet goto_text -value] {}] {
			display_errmsg goto_button $NO_HOST
			return
		}
		set host [WGet goto_text -value]
	}
	
#	If new host, add to current list and re-sort
	set i [lsearch $goto_menu_choices $host]
	if {$i < 0} {
		lappend goto_menu_choices $host

		set goto_menu_choices [concat $GOTO_MENU_ENTRY \
			[lsort [lrange $goto_menu_choices 1 end]]]

		WDestroy goto_menu

		WCreate menu -id goto_menu -callback goto_notify \
			-help [help goto_menu] -default 1 \
			-menu_strings $goto_menu_choices

		WSet goto_button -menu goto_menu
	}

	set_item_value goto_text $host
	set_all_windows $windows busy
	WSet frame -leftfooter $LIST_WAIT


#	*** Setup method input parameters ***
	set args {}

	set execution_host $host

#	Run the method.  All output will be returned in $results.
	set filters [concat $P_PRINTERNAME $P_PRINTERHOST $P_COMMENT]
	set results [apm $MODE -a $filters $C_CLASS $M_LIST_PRINTERS \
			$execution_host $args]


#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg goto_button $results

		WSet frame -leftfooter $LIST_FAILED
		set_all_windows $windows !busy

		return 1
	}

#	Otherwise success, set scrolling list to contain new list of printers.

#	Sort the list
	set printer_list [exec /bin/sort +0 -1 << $results]

	set list {}
	foreach printer $printer_list {
		lappend list [format $LIST_FORMAT \
			[lindex $printer 0] \
			[lindex $printer 1] \
			[lrange $printer 2 end]]
	}

	set printer_list $list

#	Clear selection
	unhilite_selection mainlist

#	Create new scroll list entries.  For the heck of it, make sure entry
#	zero in the list is not selected, just in case XView insists on
#	a default selection.  It shouldn't, but it's been seen to happen.
	WSet mainlist -choice_strings $printer_list -non-exclusive \
		-choose_none -unselect 0

#	Indulge in a little bragging!
	WSet frame -leftfooter $LIST_SUCCEEDED

	set_item_value goto_text {}
	set_item_value title_text $host

	set current_system $host

#	Set up the right footer
	do_rightfooter

	anchor_footers
	set_all_windows $windows !busy
}



#################### main_help_notify ###################
#
#	Notify proc for Help button on main panel
#
proc main_help_notify {item} {
	helpopen $item {printer.hh:1 #prtmgr.basewin}
	return
}





#################### mainlist_notify ###################
#
#	Notify proc for List selection
#
proc mainlist_notify {item string client_data op} {

	global global_externs;	eval $global_externs
	global modify_externs;	eval $modify_externs

#	Clear the base frame footer for any outstanding msgs.
	WSet frame -leftfooter {}

#	We play games with the scrolling list, so that we can have
#	it be exclusive, but also have nothing selected.  So if it's
#	currently non-exclusive, then make it exclusive.

	if [WGet mainlist -non-exclusive] {
		WSet mainlist -exclusive -!choose_none
	}

#	If entry is unselected, NULL out our global selection variable.
	if ![string compare $op unselect] {
		set selection(mainlist) {}
		set selection_num(mainlist) -1
		set_edit_functions inactive

		return
	}

#	Otherwise, record the selection.
	set selection(mainlist) $string

	set_edit_functions active
	set selection_num(mainlist) [lsearch $printer_list $selection(mainlist)]

	if ![string compare $op doubleclick] {
		modify_notify mainlist
	}

}




#################### set_edit_functions ###################
#
#	Utility for enabling functions which require a selection
#	to be made.
#
proc set_edit_functions {state} {

	global main_externs;	eval $main_externs

	set i [lsearch $EDIT_MENU_CHOICES $EDIT_MENU_MOD]
	if [WGet edit_menu -pinnable] {incr i}
	WSet edit_menu -$state [expr $i+1]

	set i [lsearch $EDIT_MENU_CHOICES $EDIT_MENU_DELETE]
	if [WGet edit_menu -pinnable] {incr i}
	WSet edit_menu -$state [expr $i+1]
}




#################### frame_interpose ###################
#
#	Base frame event interpose function.  Used for receiving
#	certain frame events that might require application-specific
#	action, such as scrolling list resizing.
#
proc frame_interpose {client event} {

	global main_externs;	eval $main_externs

#	No need to process events at program startup, as we set
#	the default size at startup.  That is, only look at user-generated
#	events.  The user can't generate an event if the client isn't mapped.
#	So simply return "done", even though we are really ignoring the
#	event.
	if ![WGet $client -mapped] { return {done} }

#	Ignore all but window resize events
	if [string compare $event {resize}] { return {ignored} }

#	Check dimensions against previous dimensions.  Ignore
#	the event if nothing changed.
	if {[WGet frame -width] == $frame_width && \
	    [WGet frame -height] == $frame_height} {
		return {ignored}
	}

#	Set all subwindows to have the same new width as the frame,
#	but not to shrink below the minimum width.
	set width [MAX $min_frame_width [WGet frame -width]]
	WSet control  -width $width
	WSet control2 -width $width

#	Set height for the scroll list panel to be either the computed value
#	based on the new frame size, or it's minimum height, whichever is
#	larger.
	set height [expr {[WGet frame -height] - [WGet control -height]}]
	incr height -2
	WSet control2 -height [MAX $height $min_control2_height]

#	Expand scrolling list to panel border, with adjustment for scrollbar.
	WSet mainlist -width [expr {[WGet control2 -width] - [WCol control2 5]}]

#	Compute height of scroll list so that it fits within the new
#	height of it's parent panel.
	set height [expr {[WGet control2 -height] - [WGet mainlist -y]}]

#	Compute the number of rows that'll fit within this height.
	set numrows [expr {$height / [WGet mainlist -row_height]}]
	set numrows [incr numrows -1]
	if {$numrows <= 0} {set numrows 1}

#	Set number of displayable rows, and apply optimal panel fit.
	WSet mainlist -rows $numrows
	WSet control2 -fit_height

#	Optimal window fit for frame and remember the dimensions.
	WSet frame -fit_width -fit_height
	set frame_width [WGet frame -width]
	set frame_height [WGet frame -height]

#	Rewrite existing footers.
	anchor_footers

#	Now ensure that the right edge of the icon aligns with the
#	scrollbar.
	set x [expr {[WGet control -width] - [WCols control 2]}]
	set x [expr {$x - [WGet icon_msg -width]}]
	set minx [expr {[WGet main_help_button -x] + \
			[WGet main_help_button -width]}]
	set minx [expr {$minx + $wide_horizspace}]
	set x [MAX $x $minx]
	WSet icon_msg -x $x
	return {done}

}





############################ MAIN PROGRAM ########################

# Create base frame.  Note that we create this as invisible, as the
# Name Service Selection popup will be presented first.
WCreate base -id frame -label $TOOL_NAME -footer_on -help [help frame] \
	-resize -leftfooter $TOOL_OPENING \
	-rightfooter [concat $RIGHTFOOTER_LEAD[exec uname -n]]

set windows {frame}

# Create the icons
WCreate image -id glyph -icon_file [where_am_i]/printmgr.mono.icon
WCreate image -id mask -icon_file [where_am_i]/printmgr.mask.icon
WCreate icon -id icon -transparent -image glyph -mask mask -label $ICON_LABEL
WSet frame -icon icon

# Create main control panel for buttons/menus
WCreate panel -id control -owner frame -noborder -help [help BasewinControls]
# We have our first panel, initialize the global font-size-dependent
#  spacing settings
set emsize [WGet control -fontsize {m}]
set horizspace [lindex $emsize 0]
set vertspace [lindex $emsize 1]
set narrow_horizspace [expr {$horizspace / 4}]
set normal_horizspace $horizspace
set wide_horizspace [expr {$horizspace * 2}]
unset emsize
unset horizspace
unset vertspace
# Set the default spacing for the panel since we couldn't do it earlier
WSet control -x_gap $normal_horizspace

# Create menus that will be attached to control buttons
WCreate menu -id view_menu -callback view_notify \
	-help [help view_menu] \
	-default [expr {[lsearch $VIEW_MENU_CHOICES $VIEW_MENU_SHOWNET] + 1}] \
	-menu_strings $VIEW_MENU_CHOICES

WCreate menu -id edit_add_submenu -callback edit_add_notify \
	-help [help edit_menu] \
	-menu_strings $EDIT_ADD_SUBMENU_CHOICES -auto_pin_window frame {}

WCreate menu_item -id [lindex $EDIT_MENU_ITEMS 0] \
	-menu_string [lindex $EDIT_MENU_CHOICES 0] -pullright edit_add_submenu
WCreate menu_item -id [lindex $EDIT_MENU_ITEMS 1] \
	-menu_string [lindex $EDIT_MENU_CHOICES 1]
WCreate menu_item -id [lindex $EDIT_MENU_ITEMS 2] \
	-menu_string [lindex $EDIT_MENU_CHOICES 2]

WCreate menu -id edit_menu -callback edit_notify \
	-help [help edit_menu] \
	-menu_item [lindex $EDIT_MENU_ITEMS 0] \
	-menu_item [lindex $EDIT_MENU_ITEMS 1] \
	-menu_item [lindex $EDIT_MENU_ITEMS 2] \
	-auto_pin_window frame {}

WCreate menu -id goto_menu -callback goto_notify \
	-help [help goto_menu] -default 1 \
	-menu_strings $goto_menu_choices

for {set i 0} {$i < [llength $VIEW_MENU_CHOICES]} {incr i} {
	set j $i
	if [WGet view_menu -pinnable] {incr j}
	if ![string length [lindex $VIEW_MENU_CHOICES $i]] {
		WSet view_menu -inactive [expr $j+1]
	}
}

for {set i 0} {$i < [llength $EDIT_MENU_CHOICES]} {incr i} {
	set j $i
	if [WGet edit_menu -pinnable] {incr j}
	if ![string length [lindex $EDIT_MENU_CHOICES $i]] {
		WSet edit_menu -inactive [expr $j+1]
	}
}

set_edit_functions inactive

#	if system is not using NIS+, grey out
#	menu item under "View"
set return_code [catch {exec /usr/lib/nis/nisshowcache} rc]
if {$return_code != 0} {
	set i [lsearch $VIEW_MENU_CHOICES $VIEW_MENU_SHOWNET]
	if [WGet view_menu -pinnable] {incr i}
	WSet view_menu -!active [expr $i+1]
}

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

WCreate button -id view_button -owner control \
	-label $VIEW_BUTTON_LABEL -help [help view_button] -menu view_menu \
	-y $top_margin -x $left_margin

WCreate button -id edit_button -owner control \
	-label $EDIT_BUTTON_LABEL -help [help edit_button] -menu edit_menu

# Leave a large gap before this button rather than just a normal gap.
WSet control -x_gap $wide_horizspace
WCreate button -id goto_button -owner control \
	-help [help goto_button] \
	-label $GOTO_BUTTON_LABEL -menu goto_menu

# Position the next text item so that characters in it are at the same
# vertical position as the characters inside the GOTO button image - we
# can do this reasonably well by offsetting the default position of
# the text item by say, 1/4 the font height.
set dy [expr {[lindex [WGet control -fontsize {A}] 1] / 4}]

# Also, position it horizontally so that it is close to the edge of the
# button offset by say, 1/4 the font width.
WSet control -x_gap $narrow_horizspace

WCreate text -id goto_text -owner control \
	-value [exec uname -n] \
	-y [expr {[WGet goto_button -y] + $dy}] \
	-help [help goto_text] -callback goto_text_notify \
	-display 20 -store 64
# Note that the "-value" we set above is used further on during initialization
# but then removed, so it's not visible to the user by the time the window opens

unset dy

# Leave a normal gap before this button.
WSet control -x_gap $normal_horizspace

# Next create a help button
# Put y dimension back the way it was before we shifted it down by 'dy'
#  for previous item so it aligns with the other buttons.
WCreate button -id main_help_button -owner control \
	-help [help help_button] \
	-y [WGet goto_button -y] \
	-callback main_help_notify \
	-label $HELP_BUTTON_LABEL

# Leave a large gap before the icon rather than just a normal gap.
WSet control -x_gap $wide_horizspace
# Create an icon image of what this application is administering.
set size 32
WCreate image -id glyph$size -icon_file [where_am_i]/printmgr$size.mono.icon
WCreate message -id icon_msg -owner control -image glyph$size \
	-help [help icon_image]
set size [WGet icon_msg -width]

# Center the image vertically with respect to the buttons.  Just pick any
# button in the top row as a reference.
set height [WGet edit_button -height]
if {$height < $size} {
	set offset [expr {$size - $height}]
	set offset [expr {$offset >> 1}]
	WSet icon_msg -y [expr {[WGet edit_button -y] - $offset}]
} else {
	set offset [expr {$height - $size}]
	set offset [expr {$offset >> 1}]
	WSet icon_msg -y [expr {[WGet edit_button -y] + $offset}]
}

# Trash local variables we don't need anymore
unset size
unset height

# Apply optimal fit.
WSet control -fit_width -fit_height

# Save this as the minimum width for the base frame - used during
# resizing events.
set min_frame_width [WGet control -width]

# Now create a seperate panel below the top panel.  This is because we
# want the button menus in the top panel to display directly below each
# button, and so the top panel must have maintain a horizontal layout.
# This bottom panel will contain any remaining control items which
# can be layed out any way you want.
WCreate panel -id control2 -owner frame -noborder -x 0 \
	-y [WGet control -height] -vertical -help [help BasewinControls] \
	-x_gap $normal_horizspace

# Create title for what we are showing in the scrolling list
WCreate message -id mainlist_title -owner control2 -bold \
	-help [help mainlist_title] \
	-x $left_margin -label $PRINT_CONFIGURATIONS_LABEL -y 0

WSet control2 -horizontal
WSet control2 -x_gap $narrow_horizspace
WCreate text -id title_text -owner control2 -read_only \
	-value [exec uname -n] \
	-help [help mainlist_title] -display 20 -store 64 \
	-y [WGet mainlist_title -y] \
	-!underlined
WSet control2 -x_gap $normal_horizspace

# set two global variables for accessing within subroutines
set current_system [exec uname -n]
if {$return_code == 0} {
	set current_domain [exec domainname]
} else {
	set current_domain {}
}

WSet control2 -vertical

# Create label for scrolling list.  We use a message item for this.

WCreate message -id mainlist_label1 -owner control2 -bold \
	-help [help mainlist] \
	-x $left_margin -label $PRINTER_LIST_NAME_LABEL
WSet control2 -horizontal
WCreate message -id mainlist_label2 -owner control2 -bold \
	-help [help mainlist] \
	-x [expr {[WGet mainlist_label1 -x] + [WCols control2 16]}] \
	-label $PRINTER_LIST_HOST_LABEL
WCreate message -id mainlist_label3 -owner control2 -bold \
	-help [help mainlist] \
	-x [expr {[WGet mainlist_label2 -x] + [WCols control2 20]}] \
	-label $PRINTER_LIST_COMMENT_LABEL
WSet control2 -vertical

# Create scrolling list below its label.  We want it to be a minimum
# display width of 45 characters.  Also, create it with the minimum
# number of displayable rows, so we can extract the minimum height of
# panel during resizing.  Below, we can apply the default number
# of displayable rows.
WCreate scroll_list -id mainlist -owner control2 -rows 1 -non-exclusive \
	-choose_none -callback mainlist_notify -read_only \
	-width [WCol control 45] -help [help mainlist] -x $left_margin 

# Add a little space between the scroll list label, and the list itself.
# Use say 1/3 the default height.
set overlap [expr {[lindex [WGet control2 -fontsize { }] 1] / 2}]
set overlap [expr {[lindex [WGet control2 -fontsize { }] 1] + $overlap}]
WSet mainlist -y [expr {[WGet mainlist_label1 -y] + $overlap}]

# Apply optimal fit to 2nd panel.
WSet control2 -fit_height -fit_width

# Panel containing scroll list is now at its minimum height.  Extract
# that value, then set the default number of displayable rows, then
# re-apply optimal vertical fit to the panel.
set min_control2_height [WGet control2 -height]
WSet mainlist -rows 7
WSet control2 -fit_height

# Tool width is widest of the 2 panels.
if {[WGet control2 -width] > [WGet control -width]} {
	WSet control -width [WGet control2 -width]
} else {
	WSet control2 -width [WGet control -width]
}

# Expand scrolling list to panel border, with adjustment for scrollbar.
WSet mainlist -width [expr {[WGet control2 -width] - [WCol control2 5]}]

# Optimal window fit for frame, and remember the dimensions.
WSet frame -fit_width -fit_height
set frame_width [WGet frame -width]
set frame_height [WGet frame -height]


# Now ensure that the right edge of the icon aligns with the scrollbar.
set x [expr {[WGet control -width] - [WCols control 2]}]
set x [expr {$x - [WGet icon_msg -width]}]
if {$x > [WGet icon_msg -x]} {
	WSet icon_msg -x $x
}
unset x

WSet frame -callback frame_interpose
WLoop frame

goto_notify goto_menu 1
