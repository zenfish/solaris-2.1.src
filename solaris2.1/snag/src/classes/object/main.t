#
#ident	"@(#)main.t	1.12	92/07/27 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementation of the main Administration Tool window.


# variables global to more than one routine in this file
set help_menu_exists 0
lappend titlelist $TOOL_NAME
lappend documentlist $TOOL_DOC_NAME


######################### refresh #############################
#
#	Refresh the main window with the list of classes that have
#	display methods that are callable by this tool.
#
#	The scheme is to define a fixed cell size for each displayable
#	object.  This fixed size is the largest cell required for any
#	one object.  Within each cell is a 48X48 size icon and a text
#	label centered below the icon.  Each icon is centered horizontally
#	with in the cell.  So for each discovered class, we have need
#	tp retrieve it's text label, and the largest of these will effect
#	the size of the cell horizontally.
#
#	This routine is generalized to handle multiple calls, so that
#	at any time it can be called to update the display with the
#	latest available classes that are callable by this tool.
#
proc refresh {} {

	global global_externs;	eval $global_externs
 	global titlelist documentlist help_menu_exists
	global env

#	Run the method
	set filters [concat $P_CLASSNAME $P_CLASSGENERICNAME $P_CLASSPATH]
	set classes [apm -a $filters $MODE $C_CLASS $M_LISTCLASSPATH \
			$execution_host]

#	Check for fatal error.
	if {$errno != 0} {
		display_subr_errmsg welcome $classes
		exit 1
	}

#	Exit gracefully of no classes found.
	if ![llength $classes] {
		set adminpath .
		if [info exists env(ADMINPATH)] {
			set adminpath $env(ADMINPATH)
		}
		set msg [format $CLASSES_NOT_FOUND \
			$TOOL_NAME \
			$adminpath \
		]
		display_errmsg welcome $msg
		exit 0
	}

	foreach obj $widgets { WDestroy $obj }
	set widgets {}


#	For each class found, run the `admintool.tellabout' method
#	to retrieve the text that this tool should display below
#	the tool's icon, plus some descriptive text about the
#	administrative object.  While doing this, keep track of the
#	longest text string that needs to be displayed, as this will
#	effect the icon layout in the main window.

#	Initialize the help menu lists
	set titlelist {}
	lappend titlelist $TOOL_NAME
	set documentlist {}
	lappend documentlist $TOOL_DOC_NAME

	set maxlabel 0
	set toolinfo {}
	foreach tool $classes {

		set class_name [lindex $tool 0]
		set class_generic_name [lindex $tool 1]
		set class_path [lindex $tool 2]
		set tellabout [apm $MODE -a $P_INFOSTR $class_name \
			$M_TELLABOUT $execution_host]

#		The displayable text is the first value returned.
#		If it ain't there, default to the class's location
#		in the ADMINPATH hierarchy.
		if $errno {
			set tellabout $class_name
		}

#		Keep track of longest displayable text.
		set maxlabel [MAX $maxlabel \
			[string length [lindex $tellabout 0]]]

#		Store all necessary display information about the object.
		set toolinfo [concat $toolinfo [list \
			[list $class_name $class_generic_name $class_path \
				[lindex $tellabout 0]]]]

#		Initialize the help menu
		lappend titlelist [lindex $tellabout 0]
		lappend documentlist $class_generic_name
	}

#	Determine the max number of columns of icons to display.
#	We'll assume 2 for a square layout up to a max of 4 icons.
#	Anything more than 4 and we fix the max #columns to be 3.
	set maxcols 2
	if {[llength $classes] > 4} { incr maxcols }


#	Intialize left and right margins, and cell gaps in each direction
	set margin [WCol panel 2]
	set x_gap [WCol panel 2]
	set y_gap [expr {[lindex $fontsize 1] * 3}]

#	Initialize location of first cell, and cell dimensions
	set cell_x $margin
	set cell_y [expr {[WGet sub_welcome -y] + \
		[expr {[lindex $fontsize 1] * 3}]}]
	set cell_width  [MAX $ICONSIZE [WCol panel $maxlabel]]
	set cell_height [expr {$ICONSIZE + [lindex $fontsize 1]}]

#	Get label height for the default font used.
	set label_height [lindex [WGet panel -fontsize {ABC}] 1]

#	Layout each cell
	set colnum 1
	foreach tool $toolinfo {

		set class_name [lindex $tool 0]
		set class_generic_name [lindex $tool 1]
		set class_path [lindex $tool 2]
		set class_label [lindex $tool 3]
		set iconpath $class_path/.$class_name.icon
		if { ![file exists $iconpath] } {
			set iconpath [where_am_i]/.default.icon
		}
		set label_width [lindex [WGet panel -fontsize $class_label] 0]

#		Icon will be centered horizontally within each cell.
		set icon_x [expr {[expr {$cell_width - $ICONSIZE}] / 2}]

#		Create the icon.
		WCreate image -id glyph$class_name -icon_file $iconpath
		WCreate button -id $class_name -owner panel \
			-callback class_notify \
			-image glyph$class_name \
			-x [expr {$icon_x + $cell_x}] -y $cell_y \
			-help $class_name:BasewinControls

#		Create the label, centered horizontally within the cell,
#		and below the icon.
		set txt_y [expr {[WGet $class_name -y] + \
			[WGet $class_name -height]}]
		set txt_y [expr {$txt_y + $label_height}]
		set txt_x [expr {[expr {$cell_width - $label_width}] / 2}]
		set txt_x [expr {$txt_x + $cell_x}]
		WCreate message -id label_$class_name -owner panel -bold \
			-x $txt_x -y $txt_y -label $class_label

#		Check for row wrap.  If the last icon was the last for this
#		row, then update what we think the window width should be.
		if {$colnum == $maxcols} {
			set colnum 1
			set cell_x $margin
			set cell_y [WGet label_$class_name -y]
			set cell_y [expr {$cell_y + $y_gap}]
		} else {
			incr colnum
			set cell_x [incr cell_x $cell_width]
			set cell_x [incr cell_x $x_gap]
			set width [expr {[expr {$cell_x + $cell_width}] + $margin}]
		}

		lappend widgets glyph$class_name $class_name label_$class_name
	}

#	If an old menu list exists, delete it
	if { $help_menu_exists != 0 } {
		WDestroy help_menu
	}
 
#	Create a new menu list for use behind the help buttong
#	Reset the menu list behind the help button
	WCreate menu -id help_menu -callback help_notify \
		-help [help help_menu] \
		-menu_strings $titlelist -auto_pin_window frame {}
	set help_menu_exists 1
	WSet help_button -menu help_menu

#	Apply optimal fit.
#	Temporarily move the sub-welcome and help button away from 
#	the edge so they don't mess up the calculation of optimum window size
	WSet sub_welcome -x 50
	WSet help_button -x 150

	WSet panel -fit_width -fit_height

#	Window width is the maximum of optimal, and what we think it should be.
	set width [MAX $width [WGet panel -width]]
	WSet panel -width $width
	WSet frame -width $width -fit_height

#	Finally, center the welcome and sub_welcome messages within the window.
#	(Center.*button.* routines work for text too.)
	center_1button panel welcome
	center_2buttons panel sub_welcome help_button
}




######################### class_notify #############################
#
#	Notify proc for each icon in the main window.  Because the
#	Framework doesn't return until the method completes, we don't
#	want Admintool to wait around, as we need to be ready to accept
#	invocation of another application.  So we fork, and run the
#	*request* to run the display method in another process.  When
#	the completes we exit, error or not.
#
proc class_notify {item} {

	global global_externs;	eval $global_externs
	global env;

	WSet frame -busy
	foreach tool $toolinfo {
		if ![string compare $item [lindex $tool 0]] {
			break
		}
	}

	WSet frame -leftfooter [format $OPENING [lindex $tool 3]]

	set args [concat XVIEWARG_DISPLAY=-display]
	set args [concat $args XVIEWARG_XSERVER=[WGet frame -display]]
	if [info exists env(XAUTHORITY)] {
		set xauthority $env(XAUTHORITY)
	} else {
		if [info exists env(HOME)] {
			set xauthority $env(HOME)/.Xauthority
		} else {
			set xauthority /.Xauthority
		}
	}
	set args [concat $args XVIEWARG_AUTH=-XAUTHORITY=$xauthority]

	set results [apm -f -d 4 $MODE $item admintool.display \
		$execution_host $args]


#	Error means fork failed.  Otherwise, child never returns
#	to this script.  Error handling associated with not being
#	able to start the method is handled by the driver in the
#	parent process, 'cause the child will always exit after a
#	successful fork and attempt to run the method.  So we don't
#	exit here - simply report the error and continue.

	if $errno {
		display_subr_errmsg $item $results
	}


	WSet frame -!busy -leftfooter $HOW_TO
}



######################### help_notify #####################
#
#  Notify routine for help menu button
#
proc help_notify {menu item} {
		global documentlist

		set docname [lindex $documentlist [expr {$item - 1}]]
		append docname ".hh"
		helpopen help_button $docname
		return
}



############################ MAIN PROGRAM ########################

# Create base frame.
WCreate base -id frame -label $TOOL_NAME -footer_on -help [help frame] \
	-!resize -leftfooter $HOW_TO

set windows {frame}

# Create the frame icon.
WCreate image -id glyph -icon_file [where_am_i]/admintool.mono.icon
WCreate image -id mask -icon_file [where_am_i]/admintool.mask.icon
WCreate icon -id icon -transparent -image glyph -mask mask
WSet frame -icon icon

# Create the main panel
WCreate panel -id panel -owner frame -border -help [help BasewinControls]

# Get the default font, we'll need this info many times.
set fontsize [WGet panel -fontsize $TOOL_WELCOME]

# Create a welcome message at the top of the main window.
# We'll center it after everything else is laid out.
WCreate message -id welcome -owner panel -label $TOOL_WELCOME -bold \
	-y [expr {[lindex $fontsize 1] * 2}]

# Also create a subwelcome message ending with the button.
	set dy [expr {[lindex [WGet panel -fontsize {A}] 1] / 4}]
# Move it down a little bit extra so we can move button back up
WCreate message -id sub_welcome -owner panel -label $TOOL_SUBWELCOME \
	-y [expr {[expr {[lindex $fontsize  1] * 4}] + $dy}]
# Position the button vertically slightly higher so the characters inside
# it line up with the characters in the message text.
WCreate button -id help_button -owner panel \
	-help [help help_button] \
	-label $HELP_BUTTON_MENU_NAME -menu {} \
	-y [expr {[WGet sub_welcome -y] - $dy}]

# Refresh the main window with classes that are callable by this tool
refresh

# Start the Notifier
WLoop frame

##################################################################
