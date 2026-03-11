#ifndef lint
static char sccsid[] = "@(#)cmcdiscard.c 1.3 91/02/25";
#endif

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

#include <config/generic.h> 
#include <portable/portable.h>

#include <sys/fcntl.h>
#include <X11/Xlib.h>
#include "cmc.h"
#include "cmcutil.h"


/*
** Removes the file containing the shared workspace colors,
** if it exists.
*/

void
cmc_discard ()

{
	char	*filename = comp_colors_filename(basename);	

	if (unlink(filename) < 0)
		fatal_error("cannot remove file '%s'", filename);
}
