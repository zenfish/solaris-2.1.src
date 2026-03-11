#
#ident	"@(#)misc_util.t	1.3	92/06/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#


# File containing miscellaneous non-window-system-related utilities.


#################### echo ###################
#
#	Good for debugging
#
proc echo {args} {puts stdout $args}




#################### MAX ###################
#
#	Like the MAX macro
#
proc MAX {a b} {
	if {$a > $b} then { return $a } else { return $b }
}




#################### MIN ###################
#
#	Like the MIN macro
#
proc MIN {a b} {
	if {$a < $b} then { return $a } else { return $b }
}




#################### row_value ###################
#
#	For a given row of formatted text, return the value
#	of the parameter matching the specified key.
#
proc row_value {row key} {

	for {set i 0}   \
	    {[string compare [lindex $row $i] {} ] != 0} \
	    {set i [expr $i+1]} {

#		`parameter' will be in {"attribute=value"} format
		set parameter [lindex $row $i]

#		Get `attribute', if it doesn't match key, go to next column
		set attribute [string range $parameter 0 \
				[expr [string first "=" $parameter]-1]]
		if {[string compare $attribute $key] != 0} then {
			continue
		}

#		Get `value' associated with matching key.  `value' will
#		be everything in `parameter' after the '=' sign.
		set x [expr [string first "=" $parameter]+1]
		set y [expr [string length $parameter]-1]
		return [string range $parameter $x $y]
	}

#	Default is to return a NULL list
	return {}
}




#################### column_list ###################
#
#	For a given table of formatted text, generate a list of
#	values matching the specified column key.
#
proc column_list {table key} {

	set match {}
	for {set i 0}   \
	    {[string compare [lindex $table $i] {} ] != 0} \
	    {set i [expr $i+1]} {

#		`parameter' will be in {"attribute=value"} format
		set parameter [lindex $table $i]

#		Get `attribute', if it doesn't match key, go to next column
		set attribute [string range $parameter 0 \
				[expr [string first "=" $parameter]-1]]
		if {[string compare $attribute $key] != 0} then {
			continue
		}

#		Get `value' associated with matching key.  `value' will
#		be everything in `parameter' after the '=' sign.
		set x [expr [string first "=" $parameter]+1]
		set y [expr [string length $parameter]-1]
		set value [string range $parameter $x $y]

#		Include the value in the match list
		set match [concat $match [list $value]]
	}

	return $match
}




#################### lines ###################
#
#	Given a string with embedded NEWLINE characters, return
#	a list of strings, where each string in the list consists
#	of the sequence of characters exclusively between the previous
#	string and the following NEWLINE character.  ie., make each
#	line that ends with NEWLINE a unique list entity.  The returned
#	list of strings can then be used as an argument to the 
#	-message_strings option to "WCreate notice"
#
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




########################### check ###########################
#
#	For a specified value, see if it's the method keyword
#	or $V_NOT_APPLICABLE or
#	$V_UNKNOWN or $V_UNDETERMINED, or simply the empty string,
#	indicating that the value is unknown at this time.
#	If the value is unknown, then simply return the empty
#	string.  Otherwise, return the value.
#
proc check {value} {
	global	V_UNKNOWN  V_UNDETERMINED  V_NOT_APPLICABLE

	if ![string compare $value $V_NOT_APPLICABLE] { return {} }
	if ![string compare $value $V_UNKNOWN] { return {} }
	if ![string compare $value $V_UNDETERMINED] { return {} }
	if ![string compare $value ""] { return {} }

	return $value
}




########################### lcsearch ###########################
#
#	Works like the TCL builtin `lsearch' function, except that
#	it allows for searching on a specified column of a multi-
#	column list.
#	Interface is similar to `lsearch', with the addition of
#	the column argument.
#
proc lcsearch {list pattern column} {

	set len [llength $list]
	for {set i 0} {$i < $len} {incr i} {
		if [string match $pattern \
			[lindex [lindex $list $i] $column]] {
			break
		}
	}
	if {$i >= $len} { set i -1 }
	return $i
}
