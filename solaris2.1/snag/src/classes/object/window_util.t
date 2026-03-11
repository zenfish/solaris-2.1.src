#
#ident	"@(#)window_util.t	1.5	92/06/16 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#


# File containing miscellaneous window-system-related utilities.



#################### help ###################
#
proc help {token} {
	global	C_CLASS

	if {[string compare $C_CLASS object] == 0} {
		return admintool:$token
	} else {
		return $C_CLASS:$token
	}
}




#################### center ###################
#
proc center {item axis length} {
	if [string compare [WGet $item -type] button] {
		return [WGet $item -value_$axis]
	}
	return [expr {[WGet $item -$axis] + \
		[expr [WGet $item -$length]/2 ]}]
}



################### right_justify_item ########################
#
#  Procedure to justify an item to the right edge of a panel
#
#
proc right_justify_item {panel item} {
      set x [WGet $panel -width]
      set x [expr {$x - 4}]
      set x [expr {$x - [WGet $item -width]}]
      WSet $item -x $x
      return
}



#################### set_item_value ###################
#
#	Utility to set an item value, but ONLY if it's changing,
#	so as to avoid the "flickering" effect.
#
proc set_item_value {item value} {
	if {[string compare [WGet $item -value] $value] != 0} {
		WSet $item -value $value
	}
}




#################### set_item_attrs ###################
#
proc set_item_attrs {item value state} {
#	Initialize command
	set command {WSet $item}

	if ![WGet $item -$state] {
		set command [concat $command -$state]
	}
	if {[string compare [WGet $item -value] $value] != 0} {
		set command [concat $command -value [list $value]]
	}
#	Now apply new state and value.
	if {[llength $command] > 2} {
		eval $command
	}
}




#################### show_item ###################
#
#	Utility to make an item visible, but ONLY if changing state,
#	so as to avoid the "flickering" effect.
#
proc show_item {object} {

	if {[WGet $object -visible] == 0} {
		WSet $object -visible
	}
}




#################### hide_item ###################
#
#	From a given item, make invisible only if changing state.
#
proc hide_item {object} {

	if {[WGet $object -invisible] == 0} {
		WSet $object -invisible
	}
}




#################### activate_item ###################
#
#	Utility to make an item activated, but ONLY if changing state,
#	so as to avoid the "flickering" effect.
#
proc activate_item {object} {

	if {[WGet $object -active] == 0} {
		WSet $object -active
	}
}




#################### deactivate_item ###################
#
#	From a given item, make inactive only if changing state.
#
proc deactivate_item {object} {

	if {[WGet $object -inactive] == 0} {
		WSet $object -inactive
	}
}




#################### center_1button ###################
#
#	Procedure to horizontally center 1 button within a window.
#
proc center_1button {window but1} {

	set width [WGet $but1 -width]
	set x [expr {[WGet $window -width] - $width}]
	set x [expr {$x / 2}]
	WSet $but1 -x $x
}




#################### center_2buttons ###################
#
#	Procedure to horizontally center 2 buttons within a window.
#
proc center_2buttons {window but1 but2} {

#	First, compute the total button width.
	set width 0
	foreach object [concat $but1 $but2] {
		set width [expr {$width + [WGet $object -width]}]
	}

#	Add an approximate padding for spacing between the buttons.
	set width [expr {$width + [lindex \
		[WGet $window -fontsize {    }] 0] } ]

#	Compute X coordinate of first button, and set it.
	set x [expr {[WGet $window -width] - $width}]
	set x [expr {$x / 2}]
	WSet $but1 -x $x

#	Likewise for the 2nd button
	WSet $but2 -x [expr {$x + [WGet $but1 -width] \
		+ [lindex [WGet $window -fontsize {    }] 0] } ]
}




#################### center_3buttons ###################
#
#	Procedure to horizontally center 3 buttons within a window.
#
proc center_3buttons {window but1 but2 but3} {

#	First, compute the total button width.
	set width 0
	foreach object [concat $but1 $but2 $but3] {
		set width [expr {$width + [WGet $object -width]}]
	}

#	Add an approximate padding for spacing between the buttons.
	set width [expr {$width \
                + [lindex [WGet $window -fontsize {  }] 0] \
                + [lindex [WGet $window -fontsize {  }] 0] \
                } ]

#	Compute X coordinate of first button, and set it.
	set x [expr {[WGet $window -width] - $width}]
	set x [expr {$x / 2}]
	WSet $but1 -x $x

#	Likewise for the 2nd button
	WSet $but2 -x [expr {$x + [WGet $but1 -width] \
		+ [lindex [WGet $window -fontsize {  }] 0] } ]

#	Likewise for the 3rd button
	WSet $but3 -x [expr {$x + [WGet $but1 -width] + [WGet $but2 -width] + \
			[lindex [WGet $window -fontsize {  }] 0] + \
			[lindex [WGet $window -fontsize {  }] 0] } ]
}




#################### align_panel_items ###################
#
#	Procedure to right-justify panel item labels, to
#	enforce OpenLook compliance for property sheets.
#
proc align_panel_items {window args} {

#	First, we loop over all items we want to align to determine the
#	the character length of the longest label string.
	set maxlabel 0
	foreach object $args {
		set maxlabel [MAX $maxlabel \
			[string length [WGet $object -label]]]
	}

#	Then we shift each item by an amount needed to make them 
#	all line up.  This is done by setting the position of the
#	the item *value* x-coordinate to that of the longest label.
	foreach object $args {
		WSet $object -value_x [WCols $window [expr $maxlabel+1]]
	}

	return $maxlabel
}




#################### lalign_panel_items ###################
#
#	Same as align_panel_items, except operates on a list
#	argument rather than on a variable length argument list.
#
proc lalign_panel_items {window larg} {

#	First, we loop over all items we want to align to determine the
#	the character length of the longest label string.
	set maxlabel 0
	foreach object $larg {
		set maxlabel [MAX $maxlabel \
			[string length [WGet $object -label]]]
	}

#	Then we shift each item by an amount needed to make them 
#	all line up.  This is done by setting the position of the
#	the item *value* x-coordinate to that of the longest label.
	foreach object $larg {
		WSet $object -value_x [WCol $window [expr $maxlabel+1]]
	}

	return $maxlabel
}




#################### unit_position ###################
#
#	For a given numeric_text item, compute where the units label
#	should be, with respect to the X axis.
#
proc unit_position {item} {
	set owner [WGet $item -owner]
	set x [WGet $item -value_x]
	set x [expr {$x + [WCols $owner [expr {[WGet $item -display] + 2}]]}]
	set x [expr {$x + [WCols $owner 5]}]

	return $x
}




#################### unhilite_selection ###################
#
proc unhilite_selection {list} {
	global	selection	selection_num

	if {![info exists selection_num($list)]} {
		return
	}
	if {$selection_num($list) == -1} {
		return
	}
	WSet $list -unselect $selection_num($list)
	set selection_num($list) -1
	set selection($list) {}
}



#################### hilite_selection ###################
#
proc hilite_selection {list n} {
	global  selection       selection_num

	unhilite_selection $list
	set selection_num($list) $n
	WSet $list -select $selection_num($list)
	set selection($list) [WGet $list -choice_string $selection_num($list)]
}



#################### set_all_windows ###################
#
#	For a given set of windows, apply the the specified
#	attribute to each window.
#
proc set_all_windows {windows state} {
	foreach w $windows {
		WSet $w -$state
	}
}
