/*      @(#)sdutil.c	1.8 7/21/92 Copyright Sun Micro     */

/*************************************************************************
	This file contains utility routines used by SunDiag tests. 

	Routines
	--------
	trace_before()		- beginning trace string declaration
	trace_after()		- ending trace string declaration
	get_test_id()           - get a test id number from  known name list.
	get_sccs_version()      - get integer number from SCCS version string.
*******************************************************************************/
#include <stdio.h>
#ifndef SVR4
#include <mon/idprom.h>
#endif
#include "sdrtns.h"

int     test_id = 999;          /* test_id default as 999 */
int     version_id = 99; 	/* SCCS version id */
int     subtest_id = 999; 	/* subtest_id version id */
int     error_base;		/* message type indicator */
char    *versionid = "unknown_version";		/* SCCS version id */

#define MAX_LEVEL	  40
#define FUNC_NAME_LENGTH  80
static char func_name_buf[MAX_LEVEL+1][FUNC_NAME_LENGTH];

/****************************************************************************
 NAME: trace_before(), trace_after() -  Trace where you are as test in progress.
	Use trace_before() prior to entering one place, trace_after right
	after leaving that place.
 SYNOPSIS:
        void trace_before(string)
	void trace_after(string)

 ARGUMENTS:
	input:  char *string - name of the place.	 
 
 DESCRIPTION:
	When trace_before(string) is called,  the following message will 
	display at on-line mode:
	  "@test_name device_name: L# func_name (before) string".
	For trace_after(string):
	  "@test_name device_name: L# func_name (after) string"; 

	where, L# indicates the scope level of function func_name relative
	to main (L0).  The string should be the place to enter or leave.

	At Sundaig mode, "@test_name device_name" is replaced by a standard
	formatted prepending message.
 
 MACROS:
	MAX_LEVEL - the maximun scope level depth that this trace allows.
	FUNC_NAME_LENGTH - the length limit of function name (func_name).

 NOTE:
	There is two macros pertaining to trace_before and trace_after:
	   TRACE_IN  --  defined in sdrtns.h as
			 (void)trace_before((char *)NULL)
	   TRACE_OUT --  (void)trace_after((char *)NULL)
	They are used as follows:
		function()
		{
			func_name = "function";
		      	TRACE_IN
			...
			...
			TRACE_OUT
			return(0)
		} 
	At on-line mode, TRACE_IN will display:
	"@test_name device_name: L# func_name(Enter) string".
        At Sundaig mode, "@test_name device_name" is replaced by a standard 
        formatted prepending message. 
 
 RETURN VALUE:  void
*****************************************************************************/
void trace_before(string)
char *string;
{
    extern int  trace_level;
    char  *control_str;

    if( (string== (char *)NULL  || string[0]==NULL) &&
		trace_level < MAX_LEVEL) {
 	strcpy (func_name_buf[++trace_level], func_name);
	send_message (0, TRACE, "%s%d %s(Enter)", "L", trace_level,
		func_name);
    }
    else
    	send_message (0, TRACE, "%s%d %s (before) %s", "L", trace_level, 
		func_name_buf[trace_level], string);
}

void trace_after(string)
char *string;
{
    extern int trace_level;

    if( (string== (char *)NULL  || string[0]==NULL) && 
	  trace_level >0 ) {   
        send_message (0, TRACE, "%s%d %s(Leave)", "L", trace_level,
		func_name_buf[trace_level]);
	trace_level -= 1;
	func_name = "unknown_function";
    }
    else
        send_message (0, TRACE, "%s%d %s (after) %s", "L", trace_level, 
		func_name_buf[trace_level], string);
} 


/****************************************************************************
 NAME: get_test_id -  get a test id number from  known name list.
 SYNOPSIS: 
	int get_test_id(test_name, name_list)
 ARGUMENTS:
        Input: char *test_name - testname string to match. 
        Output: char *name_list[] - a known name list to search. 

 DESCRIPTION: 
	Used for diagnostics standard message format.

 RETURN VALUE: 
	if search successful, return test id number (integer); 
	otherwise, return 999.
 GLOBAL: 
	strcmp()
*****************************************************************************/
int
get_test_id(test_name, name_list)
char *test_name;
char *name_list[];
{
    register int i;

    for (i=0; name_list[i] != NULL; i++) {
        if (!strcmp (name_list[i], test_name))
                return (i);
    }
    return (999);               /* Couldn't get test id */
}


/****************************************************************************
 NAME: get_sccs_version - get an integer number from SCCS version string.
 SYNOPSIS: 
	int get_sccs_version(vstring)
 ARGUMENTS:
        Input: char *vstring - SCCS version string format, e.g. "1.5" 

 DESCRIPTION:
	gets integer number from SCCS that can help identify the test.

 RETURN VALUE:  
	Return an integer number that only counts the portion right after 
	'.', e.g.  return 5 for "1.5"; return 21 for "2.21".  If no '.' is 
	found in the input string, return 99.

 GLOBAL : 
	atoi()
*****************************************************************************/
int
get_sccs_version(vstring)
char *vstring;
{
register int count;

    count = 0;
    while (*vstring++ != '.') 
	if (++count > 5) return(99);
    return (atoi(vstring));
}

