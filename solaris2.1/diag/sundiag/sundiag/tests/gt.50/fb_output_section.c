
#ifndef lint
static  char sccsid[] = "@(#)fb_output_section.c 1.5 91/06/06 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <sdrtns.h>
#include <gttest.h>

extern char *fb_output_test();

/**********************************************************************/
char *
fb_output_section()
/**********************************************************************/

{
    char *errmsg;
    int wind;


    func_name = "fb_output_section";
    TRACE_IN

    errmsg = fb_output_test();
    if (errmsg) {
	TRACE_OUT
	return(errmsg);
    }

    TRACE_OUT
    return (char *)0;
}

