
#ident "@(#)cmcNeWSinit.c	1.2 91/02/25 CMAP_COMPACT SMI"

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

#include <config/generic.h> 
#include <portable/portable.h>

#include <stdio.h>
#include <X11/Xlib.h>
#include "cmc.h"
#include "cmcutil.h"


/*
** For each screen, generates NeWS PostScript commands on stdio
** capable of doing X11/NeWS-specific initialization when executed.
**
** Output is of the form:
**
** 	<scr_num> <ncolors> cmap_compact_rearrange_scr
** 	<scr_num> <ncolors> cmap_compact_rearrange_scr
**	...
**
** where <scr_num> is the screen index of each screen,
** <ncolors> is the number of saved colors, and 'cmap_compact_rearrange_scr'
** is a NeWS routine which performs rearrangement of various predefined
** colors to further reduce colormap flashing with other X11/NeWS
** programs.
*/

void
cmc_NeWSinit ()

{
	char	*filename;
	FILE	*f;

	filename = comp_colors_filename(basename);
	if ((f = fopen(filename, "r")) == NULL)
		exit(0);

	/* Check magic number and version */
	cmc_header_test(f);

	for (;;) {
		int	scr_num;
		int	ncolors;
		XColor	*colors;

		if (!cmc_read(f, &scr_num, &ncolors, &colors))
			break;

		printf("%d %d cmap_compact_rearrange_scr\n", scr_num, ncolors);

		free((char *)colors);
	}
}


