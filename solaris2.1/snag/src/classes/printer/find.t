#
#ident	"@(#)find.t	1.3	92/06/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Find Printer popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Find Printer window
set FIND_BANNER_LABEL	[concat $TOOL_NAME: Find Printer]
set FIND_PRINTER_LABEL	{Printer Name:}
set FIND_APPLY_LABEL	{Find}
set FIND_WAIT		{Searching ...}
set FIND_FAILED		{No Match.}
set FIND_NO_PRINTER	{You have not specified a printer.}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set find_popup_created		0


set find_externs \
{global FIND_BANNER_LABEL	FIND_PRINTER_LABEL \
	FIND_APPLY_LABEL	FIND_WAIT \
	FIND_FAILED		FIND_NO_PRINTER \
	\
	find_popup_created	\
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################




#################### display_find_popup ###################
#
#	Display the Find Printer popup for searching for a specified
#	printer in the scrolling list.
#
proc display_find_popup {item} {

	global find_externs;	eval $find_externs

	create_find_popup
	WSet find.printername -value {}
	WSet find_popup -visible -leftfooter {} -pin_in
	WSet frame -leftfooter {}
}




#################### create_find_popup ###################
#
#	Create the Find Printer popup.
#
proc create_find_popup {} {

	global find_externs;	eval $find_externs
	global global_externs;	eval $global_externs

#	Check to see if the find_popup was already created.
	if $find_popup_created { return }


	WCreate popup -id find_popup -owner frame -footer_on -vertical \
		-label $FIND_BANNER_LABEL -help [help find_popup]

	lappend windows find_popup
	anchor_footers

	set left_margin 1
	set top_margin 1

	WCreate text -id find.printername -owner find_popup \
		-x [WCol find_popup $left_margin] \
		-y [WRow find_popup $top_margin] \
		-callback find.text_notify \
		-help [help find.server] \
		-display $MAXTXTLEN -store 64 \
		-label $FIND_PRINTER_LABEL

	WCreate button -id find.apply -owner find_popup \
		-y [expr {[WGet find.printername -y] + [WRow find_popup 3]}] \
		-callback find.apply_notify \
		-help [help find.apply] -label $FIND_APPLY_LABEL

	WSet find_popup -fit_width -fit_height -default find.apply

	center_1button find_popup find.apply
	set find_popup_created 1
}




#################### find.apply_notify ###################
#
#	Notifier for the FIND button in the Find Printer popup
#
proc find.apply_notify {item} {

	global find_externs;	eval $find_externs
	global global_externs;	eval $global_externs

	WSet frame -leftfooter {}
	set_all_windows $windows busy
	WSet find_popup -leftfooter $FIND_WAIT
	if ![string compare [WGet $item -type] button] {
		WSet $item -callback_err
	}

	set key [WGet find.printername -value]

#	Error if no printer to find was specified
	if ![string compare $key {}] {
		display_errmsg $item $FIND_NO_PRINTER

		WSet find_popup -leftfooter $FIND_FAILED
		WSet frame -leftfooter {}
		set_all_windows $windows !busy
		return
	}


#	We implement a circular search thru the scroll list contents,
#	starting with the the element immediately after the current
#	selection.  Need to check for first or last selection.
#
#	The list is divided into 2 lists, one containing everything
#	above the selection, inclusive.  The other contains everything
#	below it.
	if {![info exist selection_num(mainlist)]} {
		set top $printer_list
		set bottom {}
	} else { if {$selection_num(mainlist) < 0} {
		set top $printer_list
		set bottom {}
	} else { if {$selection_num(mainlist) == [expr [llength $printer_list]-1]} {
		set top $printer_list
		set bottom {}
	} else {
		set bottom [lrange $printer_list [expr $selection_num(mainlist)+1] end]
		set top [lrange $printer_list 0 $selection_num(mainlist)]
	}}}


#	Search below the selection first.  If not found, then search
#	above it.  If a match is found below it, need to account for
#	its position relative to the whole scroll list.
#
#	Note that we can't use the `lsearch' function because we have
#	multi-column rows to deal with.  So we use our own function,
#	`lcsearch'.

	set i [lcsearch $bottom $key 0]
	if {$i == -1} {
		set i [lcsearch $top $key 0]
	} else {
		set i [expr {$i + [llength $top]}]
	}


#	Error if specified printer was not found.  Unselect any selection.
	if {$i == -1} {
		WSet mainlist -!exclusive -choose_none
		unhilite_selection mainlist
		WSet find_popup -leftfooter $FIND_FAILED
		set_all_windows $windows !busy
		return
	}

#	Match found.  Make it the current selection.
	hilite_selection mainlist $i
	mainlist_notify mainlist [lindex $printer_list $i] {} select


	WSet find_popup -leftfooter {}
	set_all_windows $windows !busy

}




#################### find.text_notify ###################
#
#	Notifier for the carriage return in the Find Printer popup
#	Simply calls the `Find' button's notifier.
#
proc find.text_notify {item char} {

	find.apply_notify $item
}
