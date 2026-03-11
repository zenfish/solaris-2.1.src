#
#ident	"@(#)find.t	1.9	92/06/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Find Host popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Labels for Find Host window
set FIND_BANNER_LABEL	[concat $TOOL_NAME: Find Host]
set FIND_HOST_LABEL	{Host Name:}
set FIND_APPLY_LABEL	{Find}
set FIND_WAIT		{Searching ...}
set FIND_FAILED		{No Match.}
set FIND_NO_HOST	{You have not specified a host.}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

set find_popup_created		0


set find_externs \
{global FIND_BANNER_LABEL	FIND_HOST_LABEL \
	FIND_APPLY_LABEL	FIND_WAIT \
	FIND_FAILED		FIND_NO_HOST \
	\
	find_popup_created	\
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################




#################### display_find_popup ###################
#
#	Display the Find Host popup for searching for a specified
#	host in the scrolling list.
#
proc display_find_popup {item} {

	global find_externs;	eval $find_externs

	create_find_popup
	WSet find.hostname -value {}
	WSet find_popup -visible -leftfooter {} -pin_in
	WSet frame -leftfooter {}
}




#################### create_find_popup ###################
#
#	Create the Find Host popup.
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

	WCreate text -id find.hostname -owner find_popup \
		-x [WCol find_popup $left_margin] \
		-y [WRow find_popup $top_margin] \
		-callback find.text_notify \
		-help [help find.server] \
		-display $MAXTXTLEN -store 64 \
		-label $FIND_HOST_LABEL

	WCreate button -id find.apply -owner find_popup \
		-y [expr {[WGet find.hostname -y] + [WRow find_popup 3]}] \
		-callback find.apply_notify \
		-help [help find.apply] -label $FIND_APPLY_LABEL

	WSet find_popup -fit_width -fit_height -default find.apply

	center_1button find_popup find.apply
	set find_popup_created 1
}




#################### find.apply_notify ###################
#
#	Notifier for the FIND button in the Find Host popup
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

	set key [WGet find.hostname -value]

#	Error if no host to find was specified
	if ![string compare $key {}] {
		display_errmsg $item $FIND_NO_HOST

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
	if {![info exist selection_num(syslist)]} {
		set top $host_list
		set bottom {}
	} else { if {$selection_num(syslist) < 0} {
		set top $host_list
		set bottom {}
	} else { if {$selection_num(syslist) == [expr [llength $host_list]-1]} {
		set top $host_list
		set bottom {}
	} else {
		set bottom [lrange $host_list [expr $selection_num(syslist)+1] end]
		set top [lrange $host_list 0 $selection_num(syslist)]
	}}}

#	Search below the selection first.  If not found, then search
#	above it.  If a match is found below it, need to account for
#	its position relative to the whole scroll list.
	set i [lsearch $bottom $key]
	if {$i == -1} {
		set i [lsearch $top $key]
	} else {
		set i [expr {$i + [llength $top]}]
	}

#	Error if specified host was not found.  Unselect any selection.
	if {$i == -1} {
		WSet syslist -!exclusive -choose_none
		unhilite_selection syslist
		WSet find_popup -leftfooter $FIND_FAILED
		set_all_windows $windows !busy
		return
	}

#	Match found.  Make it the current selection.
	hilite_selection syslist $i
	syslist_notify syslist [lindex $host_list $i] {} select


	WSet find_popup -leftfooter {}
	set_all_windows $windows !busy

}




#################### find.text_notify ###################
#
#	Notifier for the carriage return in the Find Host popup
#	Simply calls the `Find' button's notifier.
#
proc find.text_notify {item char} {

	find.apply_notify $item
}
