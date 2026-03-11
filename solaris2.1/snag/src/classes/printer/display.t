#
#ident	"@(#)display.t	1.7	92/06/17 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Top level script for the Printer Manager GUI.

#######################################################################
#
# The user interface for the `Print' class object, Printer Manager, is
# written using the TCL script language, and uses a GUI interpreter to
# interface with the XView toolkit.
#
# All interfaces to XView are functions that begin with "W" (WCreate,
# WGet, WDestroy, WSet, ... ).  The interface to the Framework
# (admin_perf_method) is via the function "apm".  The "where_am_i" 
# function will return the path to this class object in
# the class hierarchy.  All other functions
# are local procedures defined in these script files, or builtin TCL
# procedures.  Note also that standard UNIX commands are used wherever
# possible.  For example, error messages are formatted using the UNIX
# `fmt' utility.  All functions return their results as function
# values, including errors.  TCL syntax errors are immediately caught
# and cause the TCL execution stack to complete unwind back up to the
# top-level, whereby the error is then displayed in a popup notice by
# the GUI interpreter.  Same for errors in calling TCL and GUI
# procedures, like missing arguments, and such.
# 
# Errors from methods are treated differently than syntax errors.  In
# this case, the exit status from the method is set in the TCL global
# variable `errno'.  Non-zero `errno' implies method failure, and the
# results returned are displayed in a popup notice.  Otherwise, errno=0
# implies method success, in which case the results are assumed to be
# formatted data which can be processed.  Consult the GUI interpreter
# src code for the routine `admapm' in the file method.c for more
# details.
#
#######################################################################


###### Initialize some general constants  and variables that aren't
###### tied to any window or specific functionality.

set TOOL_NAME			{Printer Manager}
set MAXPATHLEN			1024
set MAXTXTLEN			24
set PROMPT_OK			{OK}
set UNKNOWN			{unknown}
# following two lines should not be necessary 
# they were intended to catch "use before set" logic errors,
# but are probably obsolete now that we use arrays and
# have a text for (non)existence in unhilite
set selection(null)		{}
set selection_num(null)		-1
set printer_list		{}
set input_focus			{}
set ignore_error		0
set windows			{}
set LIST_FORMAT			{%-14.14s   %-20.20s   %s}

# See the src file method.c in the interpreter for special
# instructions on how to use this special mode.  Otherwise,
# it always empty.
set MODE			{}

# Should match ADM_LOCALHOST in the Framework header files
set LOCALHOST			{}

# Note that we include `errno', which is a builtin variable.
set global_externs \
{global	TOOL_NAME		MAXPATHLEN \
	MAXTXTLEN		PROMPT_OK \
	UNKNOWN			MODE \
	LOCALHOST		LIST_FORMAT \
	\
	selection		selection_num \
	printer_list		input_focus \
	errno			\
	windows			ignore_error \
	current_system \
	current_domain \
}

######



source [where_am_i]/method_params.t
source [where_am_i]/misc_util.t
source [where_am_i]/window_util.t
source [where_am_i]/help_msgs_util.t
source [where_am_i]/name_service.t
source [where_am_i]/print_type.t
source [where_am_i]/add_port.t
source [where_am_i]/modify_port.t
source [where_am_i]/add.t
source [where_am_i]/add_client.t
source [where_am_i]/modify.t
source [where_am_i]/delete.t
source [where_am_i]/find.t
source [where_am_i]/main.t
