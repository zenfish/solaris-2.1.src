#
#ident	"@(#)name_service.t	1.18	92/09/01 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing the Name Service Selection popup.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.  Eventually, the actually default strings
# will be pumped thru a gettext() interface so that we are fully
# internationalized and displayable text can be localized.

# Labels for Name Service selection window
set NS_BANNER_LABEL		[concat $TOOL_NAME: Select Naming Service]
set NS_NIS_DOMAIN_LABEL		{Domain Name:}
set NS_NISP_DOMAIN_LABEL	{Domain Name:}
set NS_ETC_DOMAIN_LABEL		{Use /etc files on host:}
set NS_LOAD_ALL			{All Hosts}
set NS_LOAD_ONE			{One Host}
set NS_LOAD_NONE		{No Hosts}
set NS_CHOICE_LABEL		{Naming Service:}
set NS_POPUP_APPLY		{Apply}
set NS_POPUP_RESET		{Reset}
set NS_LOAD_LABEL		{Show:}
set NS_REPLACE_YES		{Replace}
set NS_REPLACE_NO		{Cancel}
set NISPLUS			{NIS+}
set NIS				{NIS}
set UFS				{None}

set NS_LIST_WAIT		{Loading...}
set NS_LIST_FAILED		{}
set NS_LIST_SUCCEEDED		{}
set NS_SHOW_WAIT		{Retrieving host...}
set NS_SHOW_FAILED		{}
set NS_SHOW_SUCCEEDED		{}

set NS_REPLACE \
{The contents of the scrolling list will be replaced with the contents \
of the selected %s.  Do you want to continue?\
}


set NS_VIEW_IN_PROGRESS \
{You cannot change the Naming Service while you are currently viewing \
or adding Remote Install privileges to an existing host.  Please \
dismiss these windows first, and then apply the Naming Service change \
you desire.\
}

set NS_MISSING_DOMAIN \
{You did not specify a value for the field labeled `%s' \
associated with the %s choice of %s.  Please enter a value \
and try again.\
}

set NS_MISSING_ONE_HOST \
{You have elected to %s %s, but you did not specify the name of the host.  \
Please enter a value and try again.\
}

########### END OF CONSTANT SECTION ######################




######### INITIALIZE GLOBAL VARIABLES #############

set NS_LOAD_CHOICES		[concat \
	[list $NS_LOAD_ALL] \
	[list $NS_LOAD_ONE] \
	[list $NS_LOAD_NONE] \
]

set DEFAULT_NS_LOAD		$NS_LOAD_ALL
set DEFAULT_NS			$NISPLUS

# Associated with each naming service, is the displayable choice
# text, a token that is recognized by methods, label for the
# domain name, max length of the domain name, and the name of
# the GUI object ID.  These lists MUST be in a 1-1 correspondence
# with each other; ie, the ordinal position of a name service's
# attribute in one of these lists MUST be identical for all lists.
set NS_CHOICES			[concat \
	[list $NISPLUS] \
	[list $NIS] \
	[list $UFS] \
]
set NS_TOKENS			[concat \
	$V_NISPLUS \
	$V_NIS \
	$V_UFS \
]
set NS_DOMAIN_LABELS		[concat \
        [list $NS_NISP_DOMAIN_LABEL] \
        [list $NS_NIS_DOMAIN_LABEL] \
        [list $NS_ETC_DOMAIN_LABEL] \
]
set NS_DOMAIN_MAXLEN		[concat \
        256 \
        256 \
        64 \
]
set NS_DOMAIN_WIDGETS		[concat \
        ns.nisp_domain \
        ns.nis_domain \
        ns.etc_system \
]


set ns_load		0
set ns_onehost		{}
set ns_popup_created	0
set ns_name_service	0

# We default to the domain and host of the running system.
# These will change as the user applies changes to the
# Name Service selection window.
set ns_domain_names	[concat \
	[list [string trimright [exec domainname]]] \
	[list [string trimright [exec domainname]]] \
	[list [string trimright [exec uname -n]]] \
]



# External declarations for Name Service functionality,
set ns_externs \
{global	NS_NIS_DOMAIN_LABEL	NS_NISP_DOMAIN_LABEL \
	NS_ETC_DOMAIN_LABEL	NS_LOAD_ALL \
	NS_LOAD_ONE 		NS_LOAD_NONE \
	NS_BANNER_LABEL		NS_CHOICE_LABEL \
	NS_POPUP_APPLY 		NS_POPUP_RESET \
	NS_LOAD_LABEL		NS_LOAD_CHOICES \
	DEFAULT_NS_LOAD 	NS_CHOICES \
	NS_TOKENS 		NS_DOMAIN_LABELS \
	NS_DOMAIN_MAXLEN	NS_DOMAIN_WIDGETS \
	NS_LIST_WAIT		\
	NS_LIST_FAILED		NS_LIST_SUCCEEDED \
	NS_SHOW_WAIT		NS_SHOW_FAILED \
	NS_SHOW_SUCCEEDED	NS_REPLACE \
	NS_REPLACE_YES		NS_REPLACE_NO \
	NS_VIEW_IN_PROGRESS	NS_MISSING_DOMAIN \
	NS_MISSING_ONE_HOST	\
	NISPLUS   NIS		UFS \
	DEFAULT_NS \
	\
	ns_load 		ns_onehost	\
	ns_popup_created	ns_name_service \
	ns_domain_names \
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################


#################### display_name_service_popup ###################
#
#	Generic utility for display the Name Service
#	selection window.  If not created, then create
#	it, otherwise simply make it visible.  Also get
#	rid of any outstanding message in footer.
#
proc display_name_service_popup {item} {
	global	ns_externs;	eval $ns_externs
	global	global_externs;	eval $global_externs

	set_all_windows $windows busy
	WSet frame -leftfooter {}
	if !$ns_popup_created {
		create_ns_popup
	}
	WSet ns_popup -visible
	set_all_windows $windows !busy
}




#################### create_ns_popup ###################
#
#	Create the Name Service selection popup.
#
#
proc create_ns_popup {} {
	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs

#	Flag to indicate whether or not to align the domain name
#	labels as per OL requirement.
	set align_em 0

#	Initialize widgetvalues to their defaults
	set ns_name_service [lsearch $NS_CHOICES $DEFAULT_NS]
	set ns_load [lsearch $NS_LOAD_CHOICES $DEFAULT_NS_LOAD]
	set ns_onehost {}

	WCreate popup -id ns_popup -owner frame -label $NS_BANNER_LABEL \
		-vertical -footer -help [help ns_popup]

	lappend windows ns_popup

#	We'll start the layout in column 2
	set left_margin 2
	set top_margin 1
	set row [expr $top_margin+2]

#	Create Name Service choices
	WCreate choice -id ns.name_service -owner ns_popup \
		-callback name_service_choice_notify \
		-label $NS_CHOICE_LABEL \
		-choice_strings $NS_CHOICES -vertical \
		-value $ns_name_service \
		-help [help ns.name_service] \
		-x [WCol ns_popup $left_margin] -y [WRow ns_popup $top_margin]

#	Now, for each supported name service, create a text item
#	for the domain name.
	set row [incr row -1]
	for {set i 0} {$i < [llength $NS_DOMAIN_LABELS]} {incr i} {
		WCreate text -id [lindex $NS_DOMAIN_WIDGETS $i] \
			-owner ns_popup -display 20 \
			-store [lindex $NS_DOMAIN_MAXLEN $i] \
			-label [lindex $NS_DOMAIN_LABELS $i] \
			-value [lindex $ns_domain_names $i] \
			-help [help [lindex $NS_DOMAIN_WIDGETS $i]] \
			-y [WRow ns_popup [incr row 2]]
	}

#	Make OL-compliant, if desired.
	if $align_em {
		align_panel_items ns_popup [lindex $NS_DOMAIN_WIDGETS 0] \
			[lindex $NS_DOMAIN_WIDGETS 1] \
			[lindex $NS_DOMAIN_WIDGETS 2]
	}

#	Compute the length of the longest name service choice string.
	set maxsel 0
	foreach object $NS_CHOICES {
		set maxsel [MAX $maxsel [string length $object]]
	}

#	Position the domain name text item for each name service choice
#	so that it aligns next to the choice.
	set font_y [lindex [WGet ns_popup -fontsize $NS_BANNER_LABEL] 1]
	set y [expr {$font_y / 2}]
	set y [expr {$y + [WGet ns.name_service -value_y]}]
	foreach object $NS_DOMAIN_WIDGETS {
		if $align_em {
			set x [WGet $object -x]
		} else {
			set x [WGet ns.name_service -x]
		}
		set x [expr {$x + [WCol ns_popup $maxsel]}]
		set x [expr {$x + [WCol ns_popup 3]}]
		WSet $object -x $x -y $y
		set y [expr {[expr {$y + 10}] + $font_y}]
	}

#	Create choice stack for set of hosts to load.
	WCreate stack -id ns.load_set -owner ns_popup -label $NS_LOAD_LABEL \
		-callback ns_load_set_notify -x [WCol ns_popup $left_margin] \
		-help [help ns.load_set] \
		-choice_strings $NS_LOAD_CHOICES -value $ns_load \
		-y [WRow ns_popup [incr row 2]]

	WSet ns_popup -horizontal

#	Create special text item for entering one specific host to load.
#	Position it next to the "One Host" choice.
	WCreate text -id ns.one_host -owner ns_popup -label {} \
		-help [help ns.one_host] \
		-store 64 -display 16 -invisible -value $ns_onehost
	set y [expr {$font_y / 2}]
	set y [expr {$y + [WGet ns.load_set -value_y]}]
	WSet ns.one_host -y $y

	WSet ns_popup -vertical

	WCreate button -id ns.apply -owner ns_popup \
		-callback ns.apply_notify \
		-label $NS_POPUP_APPLY -help [help ns.apply] \
		-y [WRow ns_popup [incr row 3]]

	WSet ns_popup -horizontal

	WCreate button -id ns.reset -owner ns_popup \
		-callback ns.reset_notify \
		-label $NS_POPUP_RESET -help [help ns.reset]

	WSet ns_popup -fit_width -fit_height
	center_2buttons ns_popup ns.apply ns.reset

	ns_load_set_notify ns.load_set $ns_load
	set ns_popup_created 1
}




#################### ns_load_set_notify ###################
#
#	Notify procedure for selection of host to load.
#	If loading a single host is selected, make visible
#	a text item for manual entry of that host.  Otherwise,
#	keep it hidden
#
proc ns_load_set_notify {item value} {
	global ns_externs;	eval $ns_externs

	if ![string compare $NS_LOAD_ONE [lindex $NS_LOAD_CHOICES $value]] {
		WSet ns.one_host -visible
	} else {
		WSet ns.one_host -invisible
	}
}




#################### ns.reset_notify ###################
#
#	Notify procedure for the Name Service popup Reset button.
#	Restore displayed values from backed up variables.
#
proc ns.reset_notify {item} {
	global ns_externs;	eval $ns_externs

	WSet $item -callback_err

	set_item_value ns.name_service $ns_name_service
	set_item_value ns.load_set $ns_load
	set_item_value ns.one_host $ns_onehost
	ns_load_set_notify ns.load_set $ns_load

	for {set i 0} {$i < [llength $NS_DOMAIN_LABELS]} {incr i} {
		set_item_value [lindex $NS_DOMAIN_WIDGETS $i] \
			[lindex $ns_domain_names $i]
	}

	name_service_choice_notify ns.name_service $ns_name_service
}




#################### ns.apply ###################
#
#	Notice proc for Apply button in Name Service popup
#	window.  It archives applied values from the windows
#	objects, and loads the specified hosts (if requested)
#	for the specified domain.
#
proc ns.apply_notify {item} {

	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs
	global view_externs;	eval $view_externs
	global priv_externs;	eval $priv_externs

	set_all_windows $windows busy

#	Can't change naming service if already viewing an existing host,
#	as that host could be from another name service.  Sorry, this is
#	a policy we are enforcing, as all displayed windows must be with
#	respect to the same name service.

	if {[expr {$view_popup_created && [WGet view_popup -visible]}] || \
	    [expr {$priv_popup_created && [WGet priv_popup -visible]}] } {
		display_errmsg $item $NS_VIEW_IN_PROGRESS
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}


#	Make sure a domain name or /etc server is provided.
	set value [WGet ns.name_service -value]
	set widgetID [lindex $NS_DOMAIN_WIDGETS $value]
	set domain [WGet $widgetID -value]
	if ![string compare $domain {}] {
		set msg [format $NS_MISSING_DOMAIN \
			[string trimright [lindex $NS_DOMAIN_LABELS $value] ":"] \
			[string trimright $NS_CHOICE_LABEL ":"] \
			[WGet ns.name_service -choice_string $value] \
		]
		display_errmsg $item $msg
		WSet $item -callback_err
		set_all_windows $windows !busy
		return
	}

#	If one host is selected, make sure it is specified
	if ![string compare $NS_LOAD_ONE [lindex $NS_LOAD_CHOICES \
				[WGet ns.load_set -value]]] {

		if ![string compare [WGet ns.one_host -value] {}] {
			set msg [format $NS_MISSING_ONE_HOST \
				[string trimright $NS_LOAD_LABEL ":"] \
				$NS_LOAD_ONE \
			]
			display_errmsg $item $msg

			WSet $item -callback_err
			set_all_windows $windows !busy
			return
		}
	}

#	During program startup, the main window isn't mapped, so no
#	need to prompt for scroll list overwrite.
	set loop 0
	if [WGet frame -!mapped] {
		WSet frame -mapped
		set loop 1
	} else {
		set msg [format $NS_REPLACE [string trimright $NS_CHOICE_LABEL ":"]]
		if ![WCreate notice -owner [WGet $item -owner] \
			-button_yes $NS_REPLACE_YES \
			-button_no $NS_REPLACE_NO \
			-message_strings [lines [exec fmt << $msg]]] {

			WSet $item -callback_err
			set_all_windows $windows !busy
			return
		}
	}

	set err 0
	if ![string compare $NS_LOAD_ALL [lindex $NS_LOAD_CHOICES \
				[WGet ns.load_set -value]]] {
		set err [load_all $item [WGet ns.name_service -value]]
	}

	if ![string compare $NS_LOAD_ONE [lindex $NS_LOAD_CHOICES \
				[WGet ns.load_set -value]]] {
		set err [load_one $item [WGet ns.name_service -value] \
			[WGet ns.one_host -value]]
	}

	if ![string compare $NS_LOAD_NONE [lindex $NS_LOAD_CHOICES \
				[WGet ns.load_set -value]]] {
		set err [load_none $item [WGet ns.name_service -value]]
	}

	if $err {
		WSet $item -callback_err
		set_all_windows $windows !busy
		if $loop { WLoop frame }
		return
	}

	set ns_name_service [WGet ns.name_service -value]
	set ns_load [WGet ns.load_set -value]
	set ns_onehost [WGet ns.one_host -value]
	for {set i 0} {$i < [llength $NS_DOMAIN_LABELS]} {incr i} {
		set ns_domain_names [lreplace $ns_domain_names $i $i \
			[list [WGet [lindex $NS_DOMAIN_WIDGETS $i] -value]]]
	}

	anchor_footers
	set_edit_functions inactive

	set_all_windows $windows !busy
	if $loop { WLoop frame }
}




#################### name_service_choice_notify ###################
#
#	Notify proc for the name service selection.
#	Depending on the selection, (de)-activate the associated
#	domain name field.
#
proc name_service_choice_notify {item value} {

	global ns_externs;	eval $ns_externs

	for {set i 0} {$i < [llength $NS_CHOICES]} \
		{incr i} {
		if {$i == $value} {
			WSet [lindex $NS_DOMAIN_WIDGETS $i] -active \
				-underlined
		} else {
			WSet [lindex $NS_DOMAIN_WIDGETS $i] -!active \
				-!underlined
		}
	}
	WSet ns_popup -rightfooter [concat $NS_CHOICE_LABEL \
				[WGet $item -choice_string $value]]
}





#################### load_all ###################
#
#	Procedure for retrieving and displaying all hosts from
#	the selected domain.  Invoked when you click on
#	the Apply button in the Name Service selection window.
#
#	Input:
#		`item' is the ID of the button that was pressed
#		to invoke this load function.
#
#		`ns_value' is the index of the selected name service
#		in the name service lists.
#
proc load_all {item ns_value} {

	global ns_externs;	eval $ns_externs
	global method_externs;	eval $method_externs
	global add_externs;	eval $add_externs
	global global_externs;	eval $global_externs

	WSet frame -leftfooter $NS_LIST_WAIT


#	Clear selection
	set selection(syslist) {}

#	*** Setup method input parameters ***

#	NAMING SERVICE
#	set args [concat $P_NAMESERVICE=[lindex $NS_TOKENS $ns_value]]

#	DOMAIN NAME (if not UFS).  For domain, request to execute
#	method locally.  For UFS, ask a specific system.
	if ![string compare $UFS [lindex $NS_CHOICES $ns_value]] {
		set execution_host [WGet [lindex $NS_DOMAIN_WIDGETS \
			$ns_value] -value]
		set domain ""
	} else {
		set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_value] -value]
		set execution_host $LOCALHOST
	}

#	The following code has been replaced by the call to load_n_display
#
#	Run the method.  All output will be returned in $results.
#	set results [apm $MODE -a hostname $DB_CLASS $M_LIST_HOSTS \
#			$execution_host $args]


#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
#	if {$errno != 0} {
#		display_subr_errmsg $item $results
#
#		WSet frame -leftfooter $NS_LIST_FAILED
#
#		return 1
#	}

#	Otherwise success, set scrolling list to contain new list of systems.

#	Sort the list
#	set host_list [lsort $results]
#	set host_cache {}

	set host_list [load_n_display syslist [lindex $NS_CHOICES $ns_value] \
		$execution_host $domain]

#	Create new scroll list entries.
#	WSet syslist -choice_strings $host_list -non-exclusive -choose_none
	WSet syslist -non-exclusive -choose_none

#	Set global host_cache
	set host_cache {}

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results

		WSet frame -leftfooter $NS_LIST_FAILED

		return 1
	}

#	Indulge in a little bragging!
	WSet frame -leftfooter $NS_LIST_SUCCEEDED
	WSet ns_popup -leftfooter {}

	return 0
}





#################### load_one ###################
#
#	Procedure for retrieving and displaying one specified host from
#	the selected domain.  Invoked when you click on
#	the Apply button in the Name Service selection window.
#
#	Input:
#		`item' is the ID of the button that was pressed
#		to invoke this load function.
#
#		`ns_value' is the index of the selected name service
#		in the name service lists.
#
#		`host' is the name of the host to load
#
proc load_one {item ns_value host} {

	global ns_externs;	eval $ns_externs
	global method_externs;	eval $method_externs
	global global_externs;	eval $global_externs
	global add_externs;	eval $add_externs
	

	WSet frame -leftfooter $NS_SHOW_WAIT

#	Call the show_client_props method for the specified hostname
#	***First, compose method input parameters***

#	Always run locally
	set execution_host $LOCALHOST

#	NAMING SERVICE type
	set args [concat $P_NAMESERVICE=[lindex $NS_TOKENS $ns_value]]

#	DOMAIN NAME or /etc server
	if ![string compare $UFS [lindex $NS_CHOICES $ns_value]] {
#		/etc server
		set args [concat $args $P_DB_HOSTNAME=[WGet \
			[lindex $NS_DOMAIN_WIDGETS $ns_value] -value]]
	} else {
#		Domain
		set args [concat $args $P_DOMAIN=[WGet [lindex \
			$NS_DOMAIN_WIDGETS $ns_value] -value]]
	}

#	Flag to indicate not to contact client for information
	set args [concat $args $P_NOCONTACT=$V_NO]

#	HOSTNAME
	set args [concat $args $P_HOSTNAME=$host]

#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_SHOW_CLIENT_PROPS \
			$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $item $results

		WSet frame -leftfooter $NS_SHOW_FAILED
		return 1
	}

	set host_cache $results
	set host_list [check [row_value $results $P_HOSTNAME]]
	WSet syslist -choice_strings $host_list -non-exclusive -choose_none

	WSet frame -leftfooter {}

	return 0
}





#################### load_none ###################
#
#	Procedure for NOT retrieving and NOT displaying any hosts from
#	the selected domain.  Invoked when you click on
#	the Apply button in the Name Service selection window.
#
#	Input:
#		`item' is the ID of the button that was pressed
#		to invoke this load function.
#
#		`ns_value' is the index of the selected name service
#		in the name service lists.
#
proc load_none {item ns_value} {

	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs
	global add_externs;	eval $add_externs

	set host_cache {}
	set host_list {}
	WSet syslist -choice_strings $host_list -non-exclusive -choose_none

	WSet frame -leftfooter {}
	return 0
}
