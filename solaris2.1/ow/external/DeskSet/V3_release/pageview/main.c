#ifndef lint
static char *sccsid = "@(#)main.c 1.1 90/05/07";
#endif /*lint*/

/*
 * Copyright (c) 1990 - Sun Microsystems Inc.
 */

/*
 * pageview.c - PostScript page previewer.
 */

#include "pageview.h"

init_pageview(argv, argc)
    int         argc;
    char       *argv[];
{
    pageview.pagesize = DEFAULT_PAGESIZE;
    pageview.dpi = DEFAULT_DPI;
    pageview.orient = DEFAULT_ORIENT;
}

main(argc, argv)
    int         argc;
    char       *argv[];
{
    Frame       frame;

    xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);
    init_pageview(argv, argc);

    UI1 = xv_unique_key();
    UI2 = xv_unique_key();
    UI3 = xv_unique_key();

    frame = init_xv();

    xv_main_loop(frame);
}
