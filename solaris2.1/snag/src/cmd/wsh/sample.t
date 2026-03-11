#
#ident	"@(#)sample.t	1.7	92/03/20 SMI"
#

# sample TCL GUI script

set popup_created no

set NO_POPUP \
{The popup hasn't been created yet. \
Click the button labeled `Popup', then try again.}


# Find the center of a given item for a specified dimension.
proc center {item axis length} {
	return [expr {[WGet $item -$axis] + \
		[expr [WGet $item -$length]/2 ]}]
}


#       Good for debugging
proc echo {args} {puts stdout $args}


# Given a string with embedded NEWLINE characters, return
# a list of strings, where each string in the list consists
# of the sequence of characters exclusively between the previous
# string and the following NEWLINE character.  ie., make each
# line that ends with NEWLINE a unique list entity.  The returned
# list of strings can then be used as an argument to the 
# -message_strings option to "WCreate notice"

proc lines {inp} {

	set outp {}
	set j 0
	for {set i 0} {[string length $inp] > 0} {set i 0} {
		set j [string first "\n" $inp]
		if {$j < 0} {
			set outp [concat $outp [list $inp]]
			break
		}
		if $j {
			incr j -1
			set outp [concat $outp [list [string range $inp $i $j]]]
			set inp [string range $inp [expr $j+2] end]
		} else {
			set outp [concat $outp [list {}]]
			set inp [string range $inp [expr $j+1] end]
		}
	}
	return $outp
}


proc scroll_list_notify "item string client_data op" {
	puts stdout "`$item' entry `$string' has been " nonewline
	if {[string compare $op select] == 0} {
		puts stdout "selected"
	} else {
		puts stdout "un-selected"
	}
}

proc my_print_notify {item} {
        global popup_created  NO_POPUP

        if {[string compare $popup_created no] == 0} then {
		WCreate notice -owner control -button_yes {Ok} \
			-focus [center $item x width] \
			       [center $item y height] \
			-message_strings [lines [exec fmt << $NO_POPUP]]
		return;
	}

	foreach obj {my_text my_choice my_numeric_text \
			my_button_stack my_checkbox} {
		echo "The value of widget id `$obj' is `[WGet $obj -value]'"
	}

}


proc choice_notify {item ivalue} {
	echo "The value of item `[WGet $item -label]' is $ivalue"
}

proc menu_notify {menu mi} {
	echo "You selected menu item $mi from menu `$menu'"
}



proc my_popup_notify item {
        global popup_created

        if {[string compare $popup_created no] != 0} then {
		WSet my_popup -visible
		return;
	}

        WCreate popup -id my_popup -owner base -label {My Popup Window} \
		-vertical

	WCreate text -id my_text -owner my_popup -label {Panel Text:} \
		-display 25 -store 80

	WCreate choice -id my_choice -owner my_popup -horizontal \
		-label {Panel choice:} -callback choice_notify \
		-choice_strings {{Choice 1} {Choice 2}}

	WCreate numeric_text -id my_numeric_text -owner my_popup \
		-label {Numeric text:} -min_value 1 -max_value 25 \
		-display 2 -store 2

	WCreate message -id my_message -owner my_popup -bold \
		-label {Panel message}

	WCreate stack -id my_button_stack -owner my_popup -horizontal \
		-label {Button Stack:} -callback choice_notify \
		-choice_strings {{Stack1} {Stack2} {Stack3}}

	WCreate checkbox -id my_checkbox -owner my_popup \
		-label {Panel checkbox:} -columns 3 -horizontal \
		-callback choice_notify \
		-choice_strings {{box1} {box2} {box3}}

	WCreate button -id apply_button -owner my_popup -label {Apply} \
		-x 100

	WSet my_popup -horizontal

	WCreate button -id reset_button -owner my_popup -label {Reset}

	set popup_created yes
	WSet my_popup -fit_width -fit_height -visible

}


# Start of Main program program

WCreate base -id base -label {My Tool} \
        -footer_on -leftfooter {Left footer} -rightfooter {Right footer}

WCreate menu -id my_menu -callback menu_notify \
	-menu_strings {{Entry 1} {Entry 2} {Entry 3}}

WCreate panel -id control -owner base

WCreate button -id my_popup_button -owner control \
	-callback my_popup_notify -help example:my_popup_button \
	-label Popup

WCreate button -id my_menu_button -owner control -menu my_menu \
	-label {Button with Menu}

WCreate button -id my_print_button -owner control -label {Print Values} \
	-callback my_print_notify

WSet control -vertical

WCreate message -id tool_message -owner control \
	-label {This is a sample GUI TCL script}

WCreate scroll_list -id my_scroll_list -owner control \
	-exclusive -vertical -width 300 -rows 3 \
	-callback scroll_list_notify \
	-label {Panel Scroll List:}

WSet my_scroll_list -choice_strings {{list item 1} {list item 2} \
		{list item 3} {list item 4} {list item 5} }

WSet control -fit_width -fit_height
WSet base -fit_width -fit_height

# Example of how to create and attach an icon to a frame.
# WCreate image -id image -icon_file sample.mono.icon
# WCreate image -id mask -icon_file sample.mask.icon
# WCreate icon -id icon -transparent -image image -mask mask -label {Hello}
# WSet base -icon icon

WLoop base

# End of Main program
