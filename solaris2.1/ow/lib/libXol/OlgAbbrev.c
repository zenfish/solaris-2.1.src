#pragma ident	"@(#)OlgAbbrev.c	3.5	92/02/24 lib/libXol SMI"	/* olg:OlgAbbrev.c 1.4	*/

/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#include <X11/Xlib.h>
#include <X11/Intrinsic.h>

#include <Xol/OpenLook.h>
#include <Xol/Olg.h>


/* Draw an abbreviated menu button.
 *
 * Draw an abbreviated menu button in either the normal or selected modes.
 * The type of button drawn is specified by the flag:
 *
 *	AM_NORMAL
 *	AM_SELECTED
 *	AM_INSENSITIVE
 */

void
OlgDrawAbbrevMenuB(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, unsigned type)
{
    register _OlgDevice	*pDev;
    _OlgDesc		*ul, *ur, *ll, *lr;
    Dimension		width, height;

    /* Get the size of the button */
    OlgSizeAbbrevMenuB (scr, pInfo, &width, &height);

    pDev = pInfo->pDev;

    /* if button is insensitive, add stipple to GCs 
     * NOTE: We are playing around with GCs which might be used by other
     * widgets here . However we restore the GC back, when we are done.
     * But, in a MT environment, this could screw up things! Watch out for
     * this same problem in OlgCheck.c, OlgRect.c, OlgOblong.c ... -JMK
     */
    if (type & AM_INSENSITIVE)
	if (OlgIs3d(scr)) {
		XSetStipple(DisplayOfScreen(scr), OlgGetBrightGC(pInfo), 
				pDev->inactiveStipple);
		XSetFillStyle(DisplayOfScreen(scr), OlgGetBrightGC(pInfo),
				FillStippled);
	   	XSetStipple(DisplayOfScreen(scr), OlgGetBg3GC(pInfo),
				pDev->inactiveStipple);
		XSetFillStyle(DisplayOfScreen(scr), OlgGetBg3GC(pInfo),
				FillStippled);
	}
	else
	{
		XSetStipple(DisplayOfScreen(scr), OlgGetFgGC(pInfo),
				pDev->inactiveStipple);
		XSetFillStyle(DisplayOfScreen(scr), OlgGetFgGC(pInfo),
				FillStippled);
	}

    /* Draw outer box */
    if (OlgIs3d(scr))
    {
#ifndef	sun	/*OWV3*/
	ul = &pDev->rect3UL;
	ur = &pDev->rect3UR;
	ll = &pDev->rect3LL;
	lr = &pDev->rect3LR;
    }
    else
    {
	ul = &pDev->rect2UL;
	ur = &pDev->rect2UR;
	ll = &pDev->rect2LL;
	lr = &pDev->rect2LR;
#else	sun	/*OWV3*/
	ul = &pDev->abbrevB3UL;
	ur = &pDev->abbrevB3UR;
	ll = &pDev->abbrevB3LL;
	lr = &pDev->abbrevB3LR;
    }
    else
    {
	ul = &pDev->abbrevB2UL;
	ur = &pDev->abbrevB2UR;
	ll = &pDev->abbrevB2LL;
	lr = &pDev->abbrevB2LR;
#endif	sun	/*OWV3*/
    }

    OlgDrawFilledRBox (scr, win, pInfo, x, y, width, height, ul, ur, ll, lr,
		       (type & AM_NORMAL || !OlgIs3d(scr)) ? FB_UP : 0);
    OlgDrawRBox (scr, win, pInfo, x, y, width, height, ul, ur, ll, lr,
		 (type & AM_NORMAL) ? RB_UP : 0);

    /* If the button is selected and 2-D, then fill the interior with the
     * foreground color.
     */
    if (!OlgIs3d(scr) && (type & AM_SELECTED))
    {
	Position	insetX, insetY;
	Dimension	insetWidth, insetHeight;

	insetX = x + pDev->rect2OrigX;
	insetY = y + pDev->rect2OrigY;
	insetWidth = width - pDev->rect2CornerX - pDev->rect2OrigX;
	insetHeight = height - pDev->rect2CornerY - pDev->rect2OrigY;

	XFillRectangle (DisplayOfScreen (scr), win, OlgGetFgGC (pInfo),
			insetX, insetY, insetWidth, insetHeight);
    }

    /* Draw the triangle in the box */
    (void) OlgDrawMenuMark (scr, win, pInfo, x, y, width, height,
			    MM_DOWN | MM_CENTER | ((type & AM_SELECTED) ?
			        MM_INVERT : 0));

    /* If we fooled with the GCs, restore them. */
    if (type & AM_INSENSITIVE)
	if (OlgIs3d(scr)) {
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetBrightGC (pInfo),
			   FillSolid);
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetBg3GC (pInfo),
			   FillSolid);
	}
	else {
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetFgGC (pInfo),
			   FillSolid);
	}
}

/* Determine the size of an abbreviated menu mark
 *
 * Calculate the correct size of an abbreviated menu mark for the
 * given scale and screen.  This routine is currently correct only
 * for the 12 point scale.
 */

void
OlgSizeAbbrevMenuB (scr, pInfo, pWidth, pHeight)
    Screen	*scr;
    OlgAttrs	*pInfo;
    Dimension	*pWidth, *pHeight;
{
#ifndef	sun	/*OWV3*/
    if (OlgIs3d(scr))
    {
	*pWidth = OlScreenPointToPixel(OL_HORIZONTAL, 16, scr);
	*pHeight = OlScreenPointToPixel(OL_VERTICAL, 15, scr);
    }
    else
    {
	*pWidth = OlScreenPointToPixel(OL_HORIZONTAL, 17, scr);
	*pHeight = OlScreenPointToPixel(OL_VERTICAL, 16, scr);
    }
#else	sun	/*OWV3*/
        *pWidth = OlScreenPointToPixel(OL_HORIZONTAL, 
		pInfo->pDev->widthAbbrMenuB, scr);
        *pHeight = OlScreenPointToPixel(OL_VERTICAL, 
		pInfo->pDev->heightAbbrMenuB, scr);
#endif	sun	/*OWV3*/
}
