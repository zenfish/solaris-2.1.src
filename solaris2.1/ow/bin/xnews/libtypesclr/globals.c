#pragma ident "@(#)globals.c	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */

/*
 * Global initialized data for the shared typesclr library.
 */

#include "cdefs.h"
#include "path.h"

/* from gpath/gpath.c */

char    *gpath_errs[] = {
	"Not initialized with enough memory (gpath).",
	"Error in parsing line data (gpath).",
	"Error in parsing conic data (gpath).",
	"Error in parsing bezier data (gpath).",
	"Not enough memory for path (gpath).",
	"Illegal path definition (gpath)."
};

/* from share/errors.c */

char	*error_errs[] = {
	"No errors",
	"Too many errors"
};
