
#ifndef lint
static  char sccsid[] = "@(#)fb_video_mem_host.c 1.4 92/08/12 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <sdrtns.h>

extern char *raster_complete_test();

/**********************************************************************/
char *
fb_video_mem_host()
/**********************************************************************/

{
    char *errmsg;

    func_name = "fb_video_mem_host";
    TRACE_IN

    errmsg = (char *)raster_complete_test();

    TRACE_OUT
    if (errmsg) return(errmsg);
    return (char *)0;
}

