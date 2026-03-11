#pragma ident	"@(#)OlgCheck.c	3.6	92/01/20 lib/libXol SMI"	/* olg:OlgCheck.c 1.3	*/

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


#include <X11/Intrinsic.h>
#include <X11/Xlib.h>

#include <Xol/Olg.h>
#include <Xol/OpenLook.h>


/* Determine the size of the box portion of a checkbox.
 *
 * The bitmap that contains the check is larger than the actual box.
 * Calculate the size of the box from the bitmap.  The method used is
 * to find the first pixel from the top that is set in the left column.
 * The distance from this pixel to the bottom define the interior height
 * of the box.  The right-most pixel set of the bottom line is similarly
 * used to find the interior width of the box.
 */

static void
sizeBox (pDev)
    _OlgDevice	*pDev;
{
    XImage	*image;
    Dimension	width, height;
    int		i;

    width = pDev->widthChecks / 2;
    height = pDev->heightChecks;

    image = XGetImage (DisplayOfScreen (pDev->scr), pDev->checks, width, 0,
		       width, height, 1, ZPixmap);

    for (i=0; i<(int)width; i++)
    {
	if (XGetPixel (image, 0, i))
	    break;
    }
    pDev->heightCheckBox = height - i + pDev->verticalStroke * 2;

    for (i=width-1; i>=0; i--)
    {
	if (XGetPixel (image, i, height - 1))
	    break;
    }
    pDev->widthCheckBox = i + pDev->horizontalStroke * 2 + 1;

    XDestroyImage (image);
}

/* Draw a check box.
 *
 * Draw a check box of the type indicated.  Valid types are:
 *
 *	CB_CHECKED
 *	CB_DIM
 *	CB_PRESSED 	-added by JMK
 *
 * The area under the box is assumed to be cleared to the background.
 */

void
OlgDrawCheckBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, unsigned flags)
{
    _OlgDevice	*pDev = pInfo->pDev;
    Position	xBox, yBox;
    Dimension	width, height;
    GC		gc;

    /* Load the bitmaps, if we haven't already. */
    if (!pDev->checks)
    {
	_OlgGetBitmaps (scr, pInfo, OLG_CHECKS);
	sizeBox (pDev);
    }

    /* The checks bitmap contains two subimages.  The left one contains the
     * actual check; the right one contains the mask where the check isn't.
     * Both are the same size.
     */
    width = pDev->widthChecks / 2;
    height = pDev->heightChecks;

    /* If the check box is dim, we have to muck with the GCs to add a
     * stipple.
     */
    if (flags & CB_DIM)
    {
	if (OlgIs3d(scr))
	{
	    gc = OlgGetBrightGC (pInfo);
	    XSetStipple (DisplayOfScreen (scr), gc, pDev->inactiveStipple);
	    XSetFillStyle (DisplayOfScreen (scr), gc, FillStippled);

	    gc = OlgGetBg3GC (pInfo);
	    XSetStipple (DisplayOfScreen (scr), gc, pDev->inactiveStipple);
	    XSetFillStyle (DisplayOfScreen (scr), gc, FillStippled);
	}
	else
	{
	    gc = OlgGetFgGC (pInfo);
	    XSetStipple (DisplayOfScreen (scr), gc, pDev->inactiveStipple);
	    XSetFillStyle (DisplayOfScreen (scr), gc, FillStippled);
	}
    }

    /* Draw the box */
    yBox = y + pDev->heightChecks + OlgGetVerticalStroke (pInfo) -
	pDev->heightCheckBox;

    if (OlgIs3d(scr))
    {
#ifndef	sun	/*OWV3*/
	OlgDrawRBox (scr, win, pInfo, x, yBox, pDev->widthCheckBox,
		     pDev->heightCheckBox, &pDev->rect3UL, &pDev->rect3UR,
		     &pDev->rect3LL, &pDev->rect3LR, RB_UP);
#else	sun	/*OWV3*/
	OlgDrawBox (scr, win, pInfo, x, yBox, pDev->widthCheckBox,
		pDev->heightCheckBox, flags & CB_PRESSED ? True : False);
#endif	sun	/*OWV3*/
    }
    else
    {
	OlgDrawBox (scr, win, pInfo, x, yBox, pDev->widthCheckBox,
		    pDev->heightCheckBox, False);
    }

    /* Draw the check, if present */
    if (flags & CB_CHECKED)
    {
	/* Determine upper left of interior of box */
	xBox = x + OlgGetHorizontalStroke (pInfo);

	/* If the thing is also dim, then make the check be a clip mask.
	 * The performance of this approach is perhaps sub-optimal, but it
	 * seems better than creating a temporary pixmap, copying the check,
	 * ANDing in the stipple pattern, copying the result to the window,
	 * and freeing the temporary pixmap.  Besides, it should be a
	 * relatively infrequent operation.
	 */
	gc = OlgIs3d(scr) ? OlgGetBg3GC (pInfo) : OlgGetFgGC (pInfo);
	if (flags & CB_DIM)
	{
	    XSetClipMask (DisplayOfScreen (scr), gc, pDev->checks);
	    XSetClipOrigin (DisplayOfScreen (scr), gc, xBox, y);
	    XSetStipple (DisplayOfScreen (scr), gc, pDev->inactiveStipple);

	    XFillRectangle (DisplayOfScreen (scr), win, gc, xBox, y,
			    width, height);

	    XSetClipMask (DisplayOfScreen (scr), gc, None);
	    XSetClipOrigin (DisplayOfScreen (scr), gc, 0, 0);
	    XSetFillStyle (DisplayOfScreen (scr), gc, FillSolid);
	}
	else
	{
	    XSetStipple (DisplayOfScreen (scr), gc, pDev->checks);
	    XSetFillStyle (DisplayOfScreen (scr), gc, FillStippled);
	    XSetTSOrigin (DisplayOfScreen (scr), gc, xBox, y);

	    XFillRectangle (DisplayOfScreen (scr), win, gc, xBox, y,
			    width, height);

	    XSetFillStyle (DisplayOfScreen (scr), gc, FillSolid);
	    XSetTSOrigin (DisplayOfScreen (scr), gc, 0, 0);
	}

	/* Fill the interior of the button where the check isn't.  More
	 * nonsense if the background is a pixmap.
	 */
	gc = OlgGetBg1GC (pInfo);
	if (pInfo->flags & OLG_BGPIXMAP)
	{
	    XSetClipMask (DisplayOfScreen (scr), gc, pDev->checks);
	    XSetClipOrigin (DisplayOfScreen(scr), gc, xBox - width, y);

	    XFillRectangle (DisplayOfScreen (scr), win, gc, xBox, y,
			    width, height);

	    XSetClipMask (DisplayOfScreen (scr), gc, None);
	    XSetClipOrigin (DisplayOfScreen (scr), gc, 0, 0);
	}
	else
	{
	    XSetStipple (DisplayOfScreen (scr), gc, pDev->checks);
	    XSetFillStyle (DisplayOfScreen (scr), gc, FillStippled);
	    XSetTSOrigin (DisplayOfScreen (scr), gc, xBox - width, y);

	    XFillRectangle (DisplayOfScreen (scr), win, gc, xBox, y,
			    width, height);

	    XSetFillStyle (DisplayOfScreen (scr), gc, FillSolid);
	    XSetTSOrigin (DisplayOfScreen (scr), gc, 0, 0);
	}
    }
    else
    {
	Dimension	hStroke, vStroke;

	/* The box is not checked.  Fill the interior */
	gc = OlgGetBg1GC (pInfo);
	hStroke = OlgGetHorizontalStroke (pInfo);
	vStroke = OlgGetVerticalStroke (pInfo);
	XFillRectangle (DisplayOfScreen (scr), win, gc,
			x + hStroke, yBox + vStroke,
			pDev->widthCheckBox - 2 * hStroke,
			pDev->heightCheckBox - 2 * vStroke);

	/* Clean up any GCs that were polluted */
	if (flags & CB_DIM)
	    if (OlgIs3d(scr))
	    {
		XSetFillStyle (DisplayOfScreen (scr), OlgGetBrightGC (pInfo),
			       FillSolid);
		XSetFillStyle (DisplayOfScreen (scr), OlgGetBg3GC (pInfo),
			       FillSolid);
	    }
	    else
		XSetFillStyle (DisplayOfScreen (scr), OlgGetFgGC (pInfo),
			       FillSolid);
    }
}

/* Size a check box.
 *
 * Determine the size of a check box for the current scale.  All types of
 * check boxes have the same size.
 */

void
OlgSizeCheckBox (scr, pInfo, pWidth, pHeight)
    Screen	*scr;
    OlgAttrs	*pInfo;
    Dimension	*pWidth, *pHeight;
{
    register _OlgDevice	*pDev;

    pDev = pInfo->pDev;

    /* Load the bitmaps, if we haven't already. */
    if (!pDev->checks)
    {
	_OlgGetBitmaps (scr, pInfo, OLG_CHECKS);
	sizeBox (pDev);
    }
    *pWidth = pDev->widthChecks / 2 + OlgGetHorizontalStroke (pInfo);
    *pHeight = pDev->heightChecks + OlgGetVerticalStroke (pInfo);
}
