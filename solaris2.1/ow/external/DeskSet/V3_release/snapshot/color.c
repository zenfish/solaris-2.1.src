#ifndef lint
static char     sccsid[] = "@(#)color.c 1.3 86/06/14 Copyr 1985 Sun Micro";
#endif

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.  Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
	Government is subject to restrictions as set forth in subparagraph 
	(c)(1)(ii) of the Rights in Technical Data and Computer Software 
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
	NASA FAR Supplement. */

#include	"snapshot.h"

/*
 * copy pr into a new pixrect of the appropriate depth
 * destroy the old pixrect and return a pointer to the new one
 */
Pixrect *
mono_to_color(pr, newdepth)
    Pixrect *pr;
    int             newdepth;
{
    Pixrect *newpr;

    newpr = mem_create(pr->pr_size.x, pr->pr_size.y, newdepth);
    pr_rop(newpr, 0, 0, pr->pr_size.x, pr->pr_size.y, PIX_SRC, pr, 0, 0);
    pr_destroy(pr);
    return (newpr);
}


/*
 * stuff a pixrect into one of depth 1
 * destroy the old pixrect and return a pointer to the new one
 */
Pixrect *
color_to_mono(pr)
    Pixrect *pr;
{
    Pixrect *newpr;
    int             i, j;

    newpr = mem_create(pr->pr_size.x, pr->pr_size.y, 1);
    for (j = 0; j < pr->pr_size.y; j++)
	for (i = 0; i < pr->pr_size.x; i++)
	    pr_put(newpr, i, j, pr_get(pr, i, j) ? 1 : 0);
    pr_destroy(pr);
    return (newpr);
}

