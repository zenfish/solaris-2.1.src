#ident "@(#)hsvrgb.c	24.3 91/07/06 LIBCSCRIPT SMI"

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

/*
	Convert between hue/saturation/brightness and red/green/blue

		These were borrowed from some code by D C Martin
		and minimally adapted.
 */

#include "cv_common.h"

/*
 * cv_rgb8tofrhsb -
 * Convert red/green/blue to hue/saturation/brightness.
 */
cv_rgb8tofrhsb(red, green, blue, huep, saturationp, brightnessp)
    register unsigned char red, green, blue;
    fract      *huep,
               *saturationp,
               *brightnessp;
{
    register unsigned char cmax, cmin;
    fract       redc,
                greenc,
                bluec;

    cmax = red > green ? red : green;
    if (blue > cmax)
	cmax = blue;
    cmin = red < green ? red : green;
    if (blue < cmin)
	cmin = blue;
    *brightnessp = fraction(cmax,0xFF);
    if (cmax != 0)
	*saturationp = fraction(cmax - cmin, cmax);
    else
	*saturationp = 0;
    if (*saturationp == 0)
	*huep = 0;
    else {
	redc = frdiv(fracti(cmax - red), fracti(cmax - cmin));
	greenc = frdiv(fracti(cmax - green), fracti(cmax - cmin));
	bluec = frdiv(fracti(cmax - blue), fracti(cmax - cmin));
	if (red == cmax)
	    *huep = bluec - greenc;
	else if (green == cmax)
	    *huep = fracti(2) + redc - bluec;
	else
	    *huep = fracti(4) + greenc - redc;
	*huep = *huep / 6;
	if (*huep < 0)
	    *huep += fracti(1);
    }
}

/*
 * cv_frhsbtorgb8 -
 * Convert hue/saturation/brightness to red/green/blue.
 */
cv_frhsbtorgb8(hue, saturation, brightness, pred, pgreen, pblue)
    fract       hue,
                saturation,
                brightness;
    unsigned char *pred, *pgreen, *pblue;
{
    int         i, f;
    fract       p, q, t;
    fract       red, green, blue;
    if (saturation == 0)
	red = green = blue = brightness;
    else {
	hue = (hue & (fracti(1) - 1)) * 6;
	i = cfloorfr(hue);
	f = hue & (fracti(1) - 1);
	p = frmul(brightness, fracti(1) - saturation);
	q = frmul(brightness, fracti(1) - frmul(saturation, f));
	t = frmul(brightness, (fracti(1) - frmul(saturation, fracti(1) - f)));
	switch (i) {
	case 0:
	    red = brightness;
	    green = t;
	    blue = p;
	    break;
	case 1:
	    red = q;
	    green = brightness;
	    blue = p;
	    break;
	case 2:
	    red = p;
	    green = brightness;
	    blue = t;
	    break;
	case 3:
	    red = p;
	    green = q;
	    blue = brightness;
	    break;
	case 4:
	    red = t;
	    green = p;
	    blue = brightness;
	    break;
	case 5:
	    red = brightness;
	    green = p;
	    blue = q;
	    break;
	}
    }
    red *= 0xFF;
    *pred = cfloorfr(red) < 0xFF ? cfloorfr(red) : 0xFF;
    green *= 0xFF;
    *pgreen = cfloorfr(green) < 0xFF ? cfloorfr(green) : 0xFF;
    blue *= 0xFF;
    *pblue = cfloorfr(blue) < 0xFF ? cfloorfr(blue) : 0xFF;
}
