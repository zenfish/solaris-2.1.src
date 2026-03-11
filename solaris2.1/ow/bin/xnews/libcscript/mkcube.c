#ident "@(#)mkcube.c	24.4 91/07/06 LIBCSCRIPT SMI"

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



#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#ifdef DEBUG

/*
** This code is now only used for test purposes only.
*/

#include	<cscript/cscript.h>
#include	"cv_common.h"

unsigned char red_map[256];
unsigned char green_map[256];
unsigned char blue_map[256];
unsigned char red_inverse[256];
unsigned char green_inverse[256];
unsigned char blue_inverse[256];
unsigned char gray_inverse[256];


static void
compute_inverse (N, stride, offset, inverse)
    register unsigned char *inverse;
    register short N,
                stride;
{
    register short ipos;
    register    halfslot = 256 / N / 2;
    for (ipos = 0; ipos < 256; ipos++) {
	inverse[ipos] = (ipos * N - halfslot) / 256 * stride + offset;
    }
}

static int
grcomp(a, b)
    unsigned short *a,
               *b;
{
    return *a - *b;
}

/*
** Generate a color cube + gray ramp of the given size.
** Also generate an inverse description of the cube/ramp 
** for use in NeWS RGB->pixel mapping.
**
** The cube/ramp is generated at the high end of the color map.
**
** REMIND: currently this modifies the global cube tables
** In the future, this should modify a structure hung off a
** colormap
*/

void
make_cube (nred, ngreen, nblue, total_grays, base, size)
int	nred, ngreen, nblue, total_grays;
int	*base, *size;

{
    static unsigned char gray[256];
    unsigned short graytable[256];
    register    r,
                g,
                b,
                i;
    int         placed;
    int         interval;
    int 	cubebase;
    int         xgray, ngray = 0;

    /* initialize unused with white/black */
    for (i = 0; i<255; i+=2) {
	red_map[i] = 255;
	green_map[i] = 255;
	blue_map[i] = 255;
	red_map[i+1] = 0;
	green_map[i+1] = 0;
	blue_map[i+1] = 0;
    }

    /* generate color cube */
    *size = nred*ngreen*nblue;
    cubebase = 255 - *size;
    i = cubebase;
    for (g = 0; g < ngreen; g++)
	for (b = 0; b < nblue; b++)
	    for (r = 0; r < nred; r++) {
		red_map[i] = (r * 255) / (nred - 1);
		green_map[i] = (g * 255) / (ngreen - 1);
		blue_map[i] = (b * 255) / (nblue - 1);
		if (red_map[i] == green_map[i] && 
		    green_map[i] == blue_map[i])
		    gray[ngray++] = red_map[i];
		i++;
	    }

    /* calculate # of grays in ramp */
    xgray = total_grays - ngray;
    if (xgray < 0) xgray = 0;
    *base = cubebase - xgray;

    /* generate gray ramp */
    i = *base;
    b = 0;
    placed = 0;
    for (g = 0; g < ngray; g++) {
	if ((r = gray[g] * total_grays / 256 - placed + 1) > 1) {
	    register    k;
	    register    delta = gray[g] - b;
	    for (k = 1; k < r; k++) {
		red_map[i] = green_map[i] = blue_map[i] =
			 b + k * delta / r;
		i++;
		placed++;
	    }
	}
	b = gray[g];
	placed++;
    }

    /* calculate inverse of cube */
    compute_inverse(nred, 1, 0, red_inverse);
    compute_inverse(ngreen, nred * nblue, 0, green_inverse);
    compute_inverse(nblue, nred, cubebase, blue_inverse);
 
    /* calculate inverse of ramp */
    g = 0;
    for (i = *base; i < 256; i++)
	if ((red_map[i] == green_map[i]) && 
	         (green_map[i] == blue_map[i]))
			graytable[g++] = (green_map[i] << 8) | i;
    qsort(graytable, g, sizeof graytable[0], grcomp);
    errorif(g < total_grays);

    b = 0;
    for (i = 1; i < g; i++) {
	register    mid = ((graytable[i - 1] >> 8) + (graytable[i] >> 8)) >> 1;
	while (b < mid)
	    gray_inverse[b++] = graytable[i - 1];
    }
    while (b < 256)
	gray_inverse[b++] = graytable[g - 1];

    /* add in gray values and white at end */
    *size += xgray + 1;
}

#endif /*DEBUG*/


