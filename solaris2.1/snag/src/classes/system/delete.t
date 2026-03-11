#
#ident	"@(#)delete.t	1.7	92/06/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Script for implementing Host delete.


######### INITIALIZE CONSTANTS (ala #define) #############

# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.
set DEL_WAIT			{Deleting host...}
set DEL_FAILED			{}
set DEL_SUCCEEDED		{Delete completed.}
set DEL_PROMPT 			{Do you really want to Delete the host `%s'?}
set DEL_PROMPT_YES		{Delete}
set DEL_PROMPT_NO		{Cancel}

set DEL_CANT_DELETE_NIS \
{Sorry, the %s program only runs on Solaris 2.x and \
cannot make updates to the %s maps for the %s domain.  \
To delete a host under %s, you must manually edit the \
/etc files on the %s master server, and then remake the %s \
maps for the domain.\


If the host is diskless, you must also delete the host's \
root and swap filesystems from it's fileserver.\
}

########### END OF CONSTANT SECTION ######################



######### INITIALIZE GLOBAL VARIABLES #############

# External declarations for Add Host functionality
set del_externs \
{global	DEL_WAIT		DEL_FAILED \
	DEL_SUCCEEDED		DEL_PROMPT \
	DEL_PROMPT_YES		DEL_PROMPT_NO \
	DEL_CANT_DELETE_NIS	\
}

########### END OF GLOBAL VARIABLE SECTION ######################




######################## PROCEDURES ###############################


#################### delete_notify ###################
#
#	Notify proc for Deleting an existing host, specified
#	via selection from the scrolling list.
#
#	Don't assume that argument `item' is a button ID.  It
#	could be a menu ID for a menu associated with a button-menu.
#
proc delete_notify {item} {

	global ns_externs;	eval $ns_externs
	global global_externs;	eval $global_externs
	global method_externs;	eval $method_externs
	global del_externs;	eval $del_externs
	global view_externs;	eval $view_externs
	global priv_externs;	eval $priv_externs

	set_all_windows $windows busy

#	Clear the base frame footer for any outstanding msgs.
	WSet frame -leftfooter {}

#	Set focus for Notice in case of error.
	set focus_object edit_button

#	Set some local variables so we don't have to recompute every time,
#	and it'll help to keep the code a little cleaner.
	set name_service_token [lindex $NS_TOKENS $ns_name_service]
	set domain [WGet [lindex $NS_DOMAIN_WIDGETS $ns_name_service] \
						-value]

#	Check for NIS - we can't support modifications to NIS.
	if ![string compare $name_service_token $V_NIS] {
		set msg [format $DEL_CANT_DELETE_NIS \
			$TOOL_NAME \
			$NIS \
			$domain \
			$NIS \
			$NIS \
			$NIS \
		]
		display_errmsg $focus_object $msg

		set_all_windows $windows !busy
		return
	}

#	Confirm the deletion!
	set msg [format $DEL_PROMPT $selection(syslist)]
	if ![WCreate notice -owner [WGet $focus_object -owner] \
		-button_yes $DEL_PROMPT_YES \
		-button_no $DEL_PROMPT_NO \
		-message_strings [lines [exec fmt << $msg]]] {

		set_all_windows $windows !busy
		return
	}

	WSet frame -leftfooter $DEL_WAIT

#	Always request to execute method locally.
	set execution_host $LOCALHOST

#	NAMING SERVICE
	set args [concat $P_NAMESERVICE=$name_service_token]

#	DOMAIN NAME, if not UFS.  Else /etc server.
	if [string compare $V_UFS $name_service_token] {
		set args [concat $args $P_DOMAIN=$domain]
	} else {
		set args [concat $args $P_DB_HOSTNAME=$domain]
	}

#	HOSTNAME
	set args [concat $args $P_HOSTNAME=$selection(syslist)]

#	NETWORK CONFIGURATION FLAG
	set args [concat $args $P_CLIENTDB_DEL=$V_CLIENTDB_REMOVE]

#	Finally, for parameters which we will not be over-riding, simply
#	specify NULL values, which imply for the method to figure out
#	the actual values or ignore them, as appropriate.
	set args [concat $args $P_RUN_HOST=]
	set args [concat $args $P_ROOTPATH=]
	set args [concat $args $P_SWAPPATH=]
	set args [concat $args $P_COREPATH=]
	set args [concat $args $P_EXECPATH=]
	set args [concat $args $P_KVMPATH=]

#	Run the method.  All output will be returned in $results.
	set results [apm $MODE $C_CLASS $M_REMOVE_CLIENT \
		$execution_host $args]

#	Check global variable `errno' for method status.
#	If an error, then `results' contains the error message, so
#	notify the user.  Note, we format the message using the UNIX
#	`fmt' utility.
	if {$errno != 0} {
		display_subr_errmsg $focus_object $results

		WSet frame -leftfooter $DEL_FAILED

		set_all_windows $windows !busy
		return
	}

#	*** SUCCESS, client was deleted ***


#	Update scrolling list and re-sort.  Careful about deleting
#	the first or last entries.

	set i [lsearch $host_list $selection(syslist)]
	if {$i == 0} {
		set host_list [lrange $host_list 1 end]
	} else { if {$i == [expr [llength $host_list]-1]} {
		set host_list [lrange $host_list 0 [expr $i-1]]
	} else {
		set host_list [lsort [concat \
			[lrange $host_list 0 [expr $i-1]] \
			[lrange $host_list [expr $i+1] end]]]
	}}
	WSet syslist -delete $i -non-exclusive -choose_none


	set_edit_functions inactive
	WSet frame -leftfooter $DEL_SUCCEEDED

#	If the deleted host was being viewed, then dismiss the
#	view popup window.
	if {[expr {$view_popup_created && [WGet view_popup -visible]}]} {
		if ![string compare $selection(syslist) [WGet view.hostname -value]] {
			WSet view_popup -pin_out -invisible
		}
	}

#	If the deleted host was being editted for enabling Remote Install
#	privileges, then dismiss the Remote Install popup window.
	if {[expr {$priv_popup_created && [WGet priv_popup -visible]}]} {
		if ![string compare $selection(syslist) $priv_hostname] {
			WSet priv_popup -pin_out -invisible
		}
	}
	set selection(syslist) {}
	set selection_num(syslist) -1
	set_all_windows $windows !busy
}
