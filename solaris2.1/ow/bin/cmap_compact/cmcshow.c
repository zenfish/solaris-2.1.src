#ifndef lint
static char sccsid[] = "@(#)cmcshow.c 1.4 91/02/25";
#endif

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

#include <config/generic.h> 
#include <portable/portable.h>

#include <stdio.h>
#include <X11/Xlib.h>
#include "cmc.h"
#include "cmcutil.h"


static void print_xcolors();


/*
** Print contents of workspace colors file in human readable form.
*/

void
cmc_show ()

{
	char	*filename;
	FILE	*f;

	filename = comp_colors_filename(basename);
	if ((f = fopen(filename, "r")) == NULL)
		fatal_error("cannot open file '%s' for reading\n", filename);

	/* Check magic number and version */
	cmc_header_test(f);

	for (;;) {
		int	scr_num;
		int	ncolors;
		XColor	*colors;

		if (!cmc_read(f, &scr_num, &ncolors, &colors))
			break;

		printf("Screen %s.%d\n", XDisplayName(display_name), scr_num);	
		printf("%d saved colors\n", ncolors);

		print_xcolors(colors, ncolors);
		printf("\n");

		free((char *)colors);
	}
}


static void
print_xcolors (colors, ncolors)
XColor	*colors;
int	ncolors;

{
	register XColor	*c;
	register int	i;
	register int	max = 0;
	char	      	format[50];
	int		ndigits = 4;
	int		planes;

	for (c = colors; c < colors + ncolors; c++) {
            planes = c->red | c->green | c->blue;
            for(i = 4; i > 1 && (planes&0xf)==0; i--) {
                c->red >>= 4;
                c->green >>= 4;
                c->blue >>= 4;
                planes >>= 4;
            }
            printf("#%0*x%0*x%0*x\n", i, c->red, i, c->green, i, c->blue);
	}
}	
