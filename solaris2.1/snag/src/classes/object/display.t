#
#ident	"@(#)display.t	1.8	92/07/17 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Top level script for the Administration Tool GUI.

#######################################################################
#
# The user interface for the `Object' class object, Adminstration Tool, is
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


###### Initialize some general constants and variables.

set TOOL_NAME			{Administration Tool}
set TOOL_DOC_NAME		{admintool}

set TOOL_WELCOME		[concat Welcome to $TOOL_NAME.]
set TOOL_SUBWELCOME		{For an introduction press}
set HELP_BUTTON_MENU_NAME	{Help}
set PROMPT_OK			{OK}

set CLASSES_NOT_FOUND \
{The `%s' tool could not find any administrative objects on this \
system.  Please check that the directory %s/classes has a valid \
set of directories that full describe an administrative object and \
its display method.  The name of a display method MUST be \
`admintool.display', and it must also have an icon file of the \
form `.<classname>.icon'.\
}

set OPENING			{Opening %s...}

set HOW_TO \
{Click once on an icon to start an application.}

# These are names of parameters (P_), methods (M_) and
# class (C_) used to communicate with a method.
#
# DO NOT CHANGE THESE UNLESS YOU KNOW WHAT YOU'RE DOING!  There is no
# way (yet) to derive these automatically from the src code
set C_CLASS			{object}
set M_LISTCLASSPATH		{listclasspath}
set M_TELLABOUT			{admintool.tellabout}
set P_CLASSNAME			{class_name}
set P_CLASSGENERICNAME		{class_generic_name}
set P_CLASSPATH			{class_path}
set P_INFOSTR			{info_string}


# See the src file method.c in the interpreter for special
# instructions on how to use this special mode.  Otherwise,
# it always empty.
set MODE			{}

# Should match ADM_LOCALHOST in the Framework header files
set LOCALHOST			{}

# This is the square size of icons we expect to deal with.
# If you send anything diferent, tough luck.
set ICONSIZE			48

# This is a record of all the widget ID's we create in the
# main window.  This is so that we can easily loop thru
# delete'em so that we can support a refresh at any time.
set widgets			{}

set toolinfo			{}

# We run all display methods on the same machine as we are
# currently running, so cache the machine name.
set execution_host		[exec uname -n]

# Note that we include `errno', which is a builtin variable.
set global_externs \
{global	TOOL_NAME		TOOL_DOC_NAME \
	TOOL_WELCOME		TOOL_SUBWELCOME \
	HELP_BUTTON_MENU_NAME \
	PROMPT_OK		C_CLASS \
	M_LISTCLASSPATH		M_TELLABOUT \
	P_CLASSNAME		P_CLASSPATH \
	P_CLASSGENERICNAME \
	P_INFOSTR		MODE \
	LOCALHOST		ICONSIZE \
	CLASSES_NOT_FOUND	HOW_TO \
	OPENING			\
	\
	errno			fontsize \
	widgets			toolinfo\
	execution_host		\
}

######


source [where_am_i]/help_msgs_util.t
source [where_am_i]/misc_util.t
source [where_am_i]/window_util.t
source [where_am_i]/main.t
