#
#ident	"@(#)delete.t	1.5	92/06/17 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing Printer delete.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.
set DEL_WAIT			{Deleting printer...}
set DEL_FAILED			{}
set DEL_SUCCEEDED		{Delete completed.}
set DEL_PROMPT 			{Do you really want to Delete the printer `%s'?}
set DEL_PROMPT_YES		{Delete}
set DEL_PROMPT_NO		{Cancel}


########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

# External declarations for Add Host functionality
set del_externs \
{global	DEL_WAIT		DEL_FAILED \
	DEL_SUCCEEDED		DEL_PROMPT \
	DEL_PROMPT_YES		DEL_PROMPT_NO \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################


#################### delete_notify ###################
#
#	Notify proc for Deleting an existing printer, specified
#	via selection from the scrolling list.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu.
#
proc delete_notify {item} {

	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs
	global del_externs;	eval $del_externs
	global modify_externs;	eval $modify_externs

	set_all_windows $windows busy

#	Clear the base frame footer for any outstanding msgs.
	WSet frame -leftfooter {}

	set printer [lindex $selection(mainlist) 0]
	set target_host $current_system

#	Confirm the deletion!
	set msg [format $DEL_PROMPT $printer]
	if ![WCreate notice -owner [WGet edit_button -owner] \
		-button_yes $DEL_PROMPT_YES \
		-button_no $DEL_PROMPT_NO \
		-focus [center edit_button x width] \
		       [center edit_button y height] \
		-message_strings [lines [exec fmt << $msg]]] {

		set_all_windows $windows !busy
		return
	}

	WSet frame -leftfooter $DEL_WAIT

	set execution_host $LOCALHOST

	set args {}
#	set args [concat $args $P_DB_HOSTNAME=$domain]

#	PRINTERNAME
	set args [concat $args $P_PRINTERNAME=$printer]

#	HOSTNAME
	set args [concat $args $P_PRINTERHOST=$target_host]

#	DOMAIN
	set args [concat $args $P_DOMAIN=$current_domain]

#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_REMOVE_PRINTER \
		$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg edit_button $results

		WSet frame -leftfooter $DEL_FAILED

		set_all_windows $windows !busy
		return
	}

#	*** SUCCESS, client was deleted ***


#	Update scrolling list.  Careful about deleting
#	the first or last entries.  Note that we use our own `lcsearch'
#	function rather than the TCL builtin `lsearch' function, due
#	to our multi-column rows.

	set i [lcsearch $printer_list $printer 0]
	if {$i == 0} {
		set printer_list [lrange $printer_list 1 end]
	} else { if {$i == [expr [llength $printer_list]-1]} {
		set printer_list [lrange $printer_list 0 [expr $i-1]]
	} else {
		set printer_list [concat \
			[lrange $printer_list 0 [expr $i-1]] \
			[lrange $printer_list [expr $i+1] end]]
	}}
	WSet mainlist -delete $i -non-exclusive -choose_none


	update_nis_list $printer delete

#	In case the default printer changed:
	do_rightfooter

	set_edit_functions inactive
	WSet frame -leftfooter $DEL_SUCCEEDED

#	If the deleted printer was being viewed, then dismiss the
#	view popup window.
	if {[expr {$modify_popup_created && [WGet modify_popup -visible]}]} {
		if ![string compare $printer [WGet modify.printername -value]] {
			WSet modify_popup -pin_out -invisible
		}
	}

	set selection(mainlist) {}
	set selection_num(mainlist) -1
	set_all_windows $windows !busy
}
