/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _COLOR_H
#define _COLOR_H

#pragma ident "@(#)color.h	1.5 92/06/12	SMI"

#define	MAXRGB	0xff
#define	MAXH	360
#define	MAXSV	MAXRGB

#define	VMUL	12		/* brighten by 20% (12 = 1.2*10) */
#define	SDIV	2		/* unsaturate by 50% (divide by 2) */
#define	VMIN	((4*MAXSV)/10)	/* highlight brightness 40% minimum */

typedef struct {
	int	r,
		g,
                b;
} RGB;

typedef struct {
	int	h,
                s,
                v;
} HSV;

void hsv_to_rgb(HSV *hsv, RGB *rgb);
void rgb_to_hsv(RGB *rgb, HSV *hsv);

void rgb_to_xcolor(RGB *r, XColor *x);
void hsv_to_xcolor(HSV *h, XColor *x);

void xcolor_to_hsv(XColor *x, HSV *h);

void olgx_hsv_to_3D(HSV *bg1, XColor *bg2, XColor *bg3, XColor *white);
void olgx_calculate_3Dcolors(XColor *fg,
			     XColor *bg1, XColor *bg2, XColor *bg3,
			     XColor *white);

#endif /* _COLOR_H */
