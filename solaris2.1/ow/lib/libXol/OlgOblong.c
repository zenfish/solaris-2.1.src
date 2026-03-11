#pragma ident	"@(#)OlgOblong.c	3.5	92/01/24 lib/libXol SMI"	/* olg:OlgOblong.c 1.3	*/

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


#include <Xol/Olg.h>
#include <Xol/OpenLook.h>
#include <Xol/Util.h>

#include <X11/Intrinsic.h>
#include <X11/Xlib.h>


static void downMMDimensions ();
static void rightMMDimensions ();


/* Draw an oblong button.
 *
 * Draw an oblong button to fit in the box given by x, y, width, height.
 * The label for the button is drawn by the function labelProc using label
 * as data.  Button appearance is controlled by flags.  Valid flags:
 *
 *	OB_SELECTED		button is selected
 *	OB_DEFAULT		draw default ring
 *	OB_BUSY			stipple interior with 15% gray
 *	OB_INSENSITIVE		stipple everything with 50% gray (assumes
 *					the label takes care of itself)
 *	OB_MENUITEM		button is part of a menu
 *	OB_MENU_R		draw right-pointing menu mark
 *	OB_MENU_D		draw down-pointing menu mark
 *
 * This function makes lots of assumptions about the corners.  Aside from
 * the usual assumptions that the dimensions are all reasonable, it also
 * assumes that the default ring is completely within the outer ring.
 */

void
OlgDrawOblongButton(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, caddr_t label,
	void (*labelProc)(Screen* scr, Drawable win, OlgAttrs* pInfo,
		Position x, Position y,  Dimension width, Dimension height,
		OlgTextLbl* labeldata),
	unsigned flags)
{
    register _OlgDevice	*pDev;
    Position	xCorner, yCorner;	/* coordinates of lower right of box */
    Position	dfltX, dfltY;		/* origin of default ring box */
    Dimension	dfltWidth, dfltHeight;	/* dimensions of default ring box */
    _OlgDesc	*ul, *ur, *ll, *lr;	/* arcs for whatever we're drawing */
    Position	xOrigLR, yOrigLR;	/* position of upper left point in
					 *   lower right arc of default ring
					 */
    Position	xLbl, yLbl;		/* position of label box */
    Position	xLblCorner, yLblCorner;	/* position of lower right of label */
    int		tmp;			/* temporary value */

    pDev = pInfo->pDev;
    xCorner = x + width;
    yCorner = y + height;

    /* If the button is insensitive, add a stipple to the GCs for
     * border drawing
     */
    if (flags & OB_INSENSITIVE)
	if (OlgIs3d(scr))
	{
	    XSetStipple (DisplayOfScreen (scr), OlgGetBrightGC (pInfo),
			 pDev->inactiveStipple);
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetBrightGC (pInfo),
			   FillStippled);
	    XSetStipple (DisplayOfScreen (scr), OlgGetBg3GC (pInfo),
			 pDev->inactiveStipple);
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetBg3GC (pInfo),
			   FillStippled);
	}
	else
	{
	    XSetStipple (DisplayOfScreen (scr), OlgGetFgGC (pInfo),
			 pDev->inactiveStipple);
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetFgGC (pInfo),
			   FillStippled);
	}

    /* Draw the button background */
    if (flags & OB_MENUITEM)
    {
	/* there is no outer ring; the default ring is used instead */
	OlgDrawFilledRBox (scr, win, pInfo, x, y, width, height,
			   &pDev->oblongDefUL, &pDev->oblongDefUR,
			   &pDev->oblongDefLL, &pDev->oblongDefLR,
			   (flags & OB_SELECTED) ? None : FB_UP);

	if (OlgIs3d(scr) && (flags & OB_SELECTED))
	{
	    /* Draw the highlighting to make it look pressed */
	    OlgDrawRBox (scr, win, pInfo, x, y, width, height,
			 &pDev->oblongDefUL, &pDev->oblongDefUR,
			 &pDev->oblongDefLL, &pDev->oblongDefLR,
			 None);
	}
	else
	    if (flags & OB_DEFAULT)
	    {
		/* Draw default ring */
		OlgDrawRBox (scr, win, pInfo, x, y, width, height,
			     &pDev->oblongDefUL, &pDev->oblongDefUR,
			     &pDev->oblongDefLL, &pDev->oblongDefLR,
			     RB_MONO);
	    }

	ul = &pDev->oblongDefUL;
	ur = &pDev->oblongDefUR;
	ll = &pDev->oblongDefLL;
	lr = &pDev->oblongDefLR;

	dfltX = x;
	dfltY = y;
	dfltWidth = width;
	dfltHeight = height;

	/* Determine bounding box of default ring */
	if (width < (Dimension) (ul->width + ur->width))
	    xOrigLR = ul->width;
	else
	    xOrigLR = width - ur->width;

	if (height < (Dimension) (ul->height + ll->height))
	    yOrigLR = ul->height;
	else
	    yOrigLR = height - ll->height;
    }
    else
    {
	/* Get the proper corners */
	if (OlgIs3d(scr))
	{
	    ul = &pDev->oblongB3UL;
	    ur = &pDev->oblongB3UR;
	    ll = &pDev->oblongB3LL;
	    lr = &pDev->oblongB3LR;
	}
	else
	{
	    ul = &pDev->oblongB2UL;
	    ur = &pDev->oblongB2UR;
	    ll = &pDev->oblongB2LL;
	    lr = &pDev->oblongB2LR;
	}

	OlgDrawFilledRBox (scr, win, pInfo, x, y, width, height,
			   ul, ur, ll, lr,
			   (OlgIs3d(scr) && (flags&OB_SELECTED)) ? None : FB_UP);

	/* Draw the outer ring */
	OlgDrawRBox (scr, win, pInfo, x, y, width, height,
		     ul, ur, ll, lr,
		     (flags & OB_SELECTED) ? None : FB_UP);

	/* Determine bounding box of default ring */
	dfltX = ul->width - pDev->oblongDefUL.width;
	dfltY = ul->height - pDev->oblongDefUL.height;
	if (dfltX >= (Position) width || dfltY >= (Position) height)
	{
	    /* The interior is entirely clipped out */
	    return;
	}

	if (width < (Dimension) (ul->width + ur->width))
	{
	    xOrigLR = ul->width;
	    tmp = xOrigLR + pDev->oblongDefUR.width;
	    if (tmp > (Position) width)
	    {
		/* must clip default ring */
		tmp = width;
	    }
	    dfltWidth = tmp - dfltX;
	}
	else
	{
	    xOrigLR = width - ur->width;
	    dfltWidth = xOrigLR + pDev->oblongDefUR.width - dfltX;
	}

	if (height < (Dimension) (ul->height + ll->height))
	{
	    yOrigLR = ul->height;
	    tmp = yOrigLR + pDev->oblongDefLL.height;
	    if (tmp > (Position) height)
	    {
		/* must clip default ring */
		tmp = height;
	    }
	    dfltHeight = tmp - dfltY;
	}
	else
	{
	    yOrigLR = height - ll->height;
	    dfltHeight = yOrigLR + pDev->oblongDefLL.height - dfltY;
	}

	dfltX += x;
	dfltY += y;

	ul = &pDev->oblongDefUL;
	ur = &pDev->oblongDefUR;
	ll = &pDev->oblongDefLL;
	lr = &pDev->oblongDefLR;

	if (OlgIs3d(scr))
	{
	    /* draw the default ring if needed */
	    if (flags & OB_DEFAULT)
		OlgDrawRBox (scr, win, pInfo,
			     dfltX, dfltY, dfltWidth, dfltHeight,
			     ul, ur, ll, lr,
			     RB_MONO);
	}
	else
	{
	    /* For 2-D buttons, fill the interior if it is selected and the
	     * default ring if it needs it.
	     */
	    if (flags & OB_SELECTED)
		OlgDrawFilledRBox (scr, win, pInfo,
				   dfltX, dfltY, dfltWidth, dfltHeight,
				   ul, ur, ll, lr,
				   None);
	    else
		if (flags & OB_DEFAULT)
		    OlgDrawRBox (scr, win, pInfo,
				 dfltX, dfltY, dfltWidth, dfltHeight,
				 ul, ur, ll, lr,
				 None);
	}
    }

    /* Calculate the bounding box for the interior of the button.  Vertically,
     * this box is inset 1 point from the default ring.  Horizontally, it
     * is completely within the caps of the default ring.
     */
    xLbl = dfltX + ul->width;
    xLblCorner = dfltX + xOrigLR;

    yLbl = dfltY + pDev->lblOrigY;
    yLblCorner = dfltY + dfltHeight - pDev->lblCornerY;

    /* clip the label area to the button bounding box */
    if (xLbl < xCorner && yLbl < yCorner)
    {
	if (xLblCorner > xCorner)
	    xLblCorner = xCorner;

	if (yLblCorner > yCorner)
	    yLblCorner = yCorner;

	/* Draw menu mark, if any. */
	if (flags & OB_MENUMARK)
	{
	    unsigned	menuFlags;

	    menuFlags = None;
	    if ((flags & OB_MENU_D) == OB_MENU_D)
		menuFlags |= MM_DOWN;
	    if (flags & OB_SELECTED)
		menuFlags |= MM_INVERT;
	    xLblCorner -= OlgDrawMenuMark (scr, win, pInfo, xLbl, yLbl,
					   xLblCorner-xLbl, yLblCorner-yLbl,
					   menuFlags);
	}

	/* Add the label */
	if (xLbl < xLblCorner)
	    (*labelProc)(scr, win, pInfo, xLbl, yLbl,
			  xLblCorner - xLbl, yLblCorner - yLbl, label);
    }

    /* If we fooled with the GCs, restore them. */
    if (flags & OB_INSENSITIVE)
	if (OlgIs3d(scr))
	{
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetBrightGC (pInfo),
			   FillSolid);
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetBg3GC (pInfo),
			   FillSolid);
	}
	else
	{
	    XSetFillStyle (DisplayOfScreen (scr), OlgGetFgGC (pInfo),
			   FillSolid);
	}

    /* Overlay any stipples */
    if (flags & OB_BUSY)
    {
	OlgDrawFilledRBox (scr, win, pInfo,
		     dfltX, dfltY, dfltWidth, dfltHeight,
		     ul, ur, ll, lr,
		     FB_BUSY);
    }
}

/* Size an oblong button.
 *
 * Determine the optimum size for an oblong button.  The button size is
 * calculated to "just fit" around the label.  The size of the label is
 * determined by the function sizeProc.  Flags describing the button
 * attributes are the same as for OlgDrawOblongButton.
 */
void
OlgSizeOblongButton(Screen*  scr, OlgAttrs*  pInfo,
	caddr_t label,
	void (*sizeProc)(Screen* scr, OlgAttrs* pInfo, caddr_t label,
		Dimension* pWidth, Dimension* pHeight),
	unsigned flags,
	Dimension* pWidth, Dimension* pHeight)
{
    unsigned	minHeight;
    register _OlgDevice	*pDev = pInfo->pDev;

    /* determine the size of label that can fit without stretching the
     * corners.
     */
    minHeight = pDev->oblongDefUL.height + pDev->oblongDefLR.height -
	pDev->lblOrigY - pDev->lblCornerY;

    /* get the actual label size to find how much the corners must be
     * separated.
     */
    (*sizeProc) (scr, pInfo, label, pWidth, pHeight);
    if (minHeight < *pHeight)
	*pHeight = *pHeight - minHeight;
    else
	*pHeight = 0;

    /* Add in the size of the menu mark */
    if (flags & OB_MENUMARK)
    {
	Dimension mmHeight, mmWidth, mmPad;

	if ((flags & OB_MENU_D) == OB_MENU_D)
	{
	    downMMDimensions (pDev, &mmHeight, &mmWidth, &mmPad);

	    *pWidth += mmWidth + mmPad;
	    minHeight += *pHeight;
	    *pHeight = MAX((int) (mmHeight - minHeight),
		(int) *pHeight);
	}
	else
	{
	    rightMMDimensions (pDev, &mmHeight, &mmWidth, &mmPad);

	    *pWidth += mmWidth + mmPad;
	    minHeight += *pHeight;
	    *pHeight = MAX((int) (mmHeight - minHeight),
		(int) *pHeight);
	}
    }

    /* Add in the size of the corners */
    if (flags & OB_MENUITEM)
    {
	*pWidth += pDev->oblongDefUL.width + pDev->oblongDefUR.width;
	*pHeight += pDev->oblongDefUL.height + pDev->oblongDefLL.height;
    }
    else
	if (OlgIs3d(scr))
	{
	    *pWidth += pDev->oblongB3UL.width + pDev->oblongB3UR.width;
	    *pHeight += pDev->oblongB3UL.height + pDev->oblongB3LL.height;
	}
	else
	{
	    *pWidth += pDev->oblongB2UL.width + pDev->oblongB2UR.width;
	    *pHeight += pDev->oblongB2UL.height + pDev->oblongB2LL.height;
	}
}

/* Calculate the dimensions of a menu mark pointing down.  This should be
 * sensitive to the scale, but for the moment, this is correct for the
 * 12 point scale only.
 */

static void
#ifndef	sun	/*OWV3*/
downMMDimensions (pDev)
    _OlgDevice	*pDev;
{
    pDev->downMenuMWidth = OlScreenPointToPixel(OL_HORIZONTAL, 7, pDev->scr);
    pDev->downMenuMHeight = OlScreenPointToPixel(OL_VERTICAL, 7, pDev->scr);
    pDev->menuMPad = OlScreenPointToPixel(OL_HORIZONTAL, 7, pDev->scr);
}
#else	sun	/*OWV3*/
downMMDimensions (pDev, mmHeight, mmWidth, mmPad)
    _OlgDevice  *pDev;
    Dimension *mmHeight, *mmWidth, *mmPad;
{
    *mmWidth = OlScreenPointToPixel(OL_HORIZONTAL, pDev->downMenuMWidth, pDev->scr);
    *mmHeight = OlScreenPointToPixel(OL_VERTICAL, pDev->downMenuMHeight, pDev->scr);
    *mmPad = OlScreenPointToPixel(OL_HORIZONTAL, pDev->menuMPad, pDev->scr);
}
#endif	sun	/*OWV3*/

/* Calculate the dimensions of a menu mark pointing right.  This should be
 * sensitive to the scale, but for the moment, this is correct for the
 * 12 point scale only.
 */

static void
#ifndef	sun	/*OWV3*/
rightMMDimensions (pDev)
    _OlgDevice	*pDev;
{
    pDev->rightMenuMWidth = OlScreenPointToPixel(OL_HORIZONTAL, 7, pDev->scr);
    pDev->rightMenuMHeight = OlScreenPointToPixel(OL_VERTICAL, 7, pDev->scr);
    pDev->menuMPad = OlScreenPointToPixel(OL_HORIZONTAL, 7, pDev->scr);
}
#else	sun	/*OWV3*/
rightMMDimensions (pDev, mmHeight, mmWidth, mmPad)
    _OlgDevice  *pDev;
    Dimension *mmHeight, *mmWidth, *mmPad;
{
    *mmWidth = OlScreenPointToPixel(OL_HORIZONTAL, pDev->rightMenuMWidth, pDev->scr);
    *mmHeight = OlScreenPointToPixel(OL_VERTICAL, pDev->rightMenuMHeight, pDev->scr);
    *mmPad = OlScreenPointToPixel(OL_HORIZONTAL, pDev->menuMPad, pDev->scr);
}
#endif	sun	/*OWV3*/

/* Draw a menu mark in the box given.  The mark can be right or down;
 * centered or right justified.  The mark is always centered vertically.
 * The width of the mark is returned.  Valid flags:
 *
 *	MM_DOWN		draw down, else draw right
 *	MM_CENTER	center justify, else right justify
 *	MM_INVERT	draw with background color, else foreground (2-D only)
 */

unsigned
OlgDrawMenuMark(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned flags)
{
    int		xMark, yMark;
    XPoint	pts [4];
    GC		gc, whiteGC;
    char	clip = False;
    XRectangle	clipRect;
    register _OlgDevice	*pDev = pInfo->pDev;
    Dimension	mmHeight, mmWidth, mmPad;

    if (flags & MM_DOWN)
    {
	downMMDimensions (pDev, &mmHeight, &mmWidth, &mmPad);

	if (flags & MM_CENTER)
            xMark = x + ((int) width - (int) mmWidth) / 2;
	else
            xMark = x + width - mmWidth;

	yMark = y + ((int) height - (int) mmHeight) / 2;

	pts [0].x = xMark + (mmWidth >> 1);
	pts [0].y = yMark + mmHeight - 1;
	pts [1].x = xMark;
	pts [1].y = yMark;
	pts [2].x = xMark + mmWidth - 1;
	pts [2].y = yMark;
	pts [3] = pts [0];

	/* Check if the menu mark must be clipped */
	if (xMark < x || yMark < y ||
	    (Position) (xMark + mmWidth) > (Position) (x+width) ||
	    (Position) (yMark + mmHeight) > (Position) (y+height))
	{
	    clip = True;
	}
    }
    else
    {
	rightMMDimensions (pDev, &mmHeight, &mmWidth, &mmPad);

	if (flags & MM_CENTER)
	    xMark = x + ((int) width - (int) mmWidth) / 2;
	else
	    xMark = x + width - mmWidth;

	yMark = y + ((int) height - (int) mmHeight) / 2;

	pts [0].x = xMark;
	pts [0].y = yMark + mmHeight - 1;
	pts [1].x = xMark;
	pts [1].y = yMark;
	pts [2].x = xMark + mmWidth - 1;
	pts [2].y = yMark + (mmHeight >> 1);
	pts [3] = pts [0];

	/* Check if the menu mark must be clipped */
	if (xMark < x || yMark < y ||
	    (Position) (xMark+mmWidth) > (Position) (x+width) ||
	    (Position) (yMark+mmHeight) > (Position) (y+height))
	{
	    clip = True;
	}
    }

    /* Clip if we must */
    if (clip)
    {
	clipRect.x = x;
	clipRect.y = y;
	clipRect.width = width;
	clipRect.height = height;
    }

    /* Draw the wretched thing */
    if (OlgIs3d(scr))
    {
	whiteGC = OlgGetBrightGC (pInfo);
	gc = OlgGetBg3GC (pInfo);

	if (clip)
	{
	    XSetClipRectangles (DisplayOfScreen (scr), whiteGC,
				0, 0, &clipRect, 1, YXBanded);

	    XSetClipRectangles (DisplayOfScreen (scr), gc, 0, 0,
				&clipRect, 1, YXBanded);
	}

	XDrawLines (DisplayOfScreen (scr), win, gc, pts, 3,
		    CoordModeOrigin);
	XDrawLines (DisplayOfScreen (scr), win, whiteGC, &pts [2], 2,
		    CoordModeOrigin);

	if (clip)
	{
	    XSetClipMask (DisplayOfScreen (scr), gc, None);
	    XSetClipMask (DisplayOfScreen (scr), whiteGC, None);
	}
    }
    else
    {
	gc = (flags & MM_INVERT) ? OlgGetBg1GC (pInfo) : OlgGetFgGC (pInfo);
	if (clip)
	    XSetClipRectangles (DisplayOfScreen (scr), gc, 0, 0,
				&clipRect, 1, YXBanded);

	XDrawLines (DisplayOfScreen (scr), win, gc, pts, 4,
		    CoordModeOrigin);

	if (clip)
	    XSetClipMask (DisplayOfScreen (scr), gc, None);
    }
#ifndef	sun	/*OWV3*/
    return ((flags & MM_DOWN) ? pDev->downMenuMWidth : pDev->rightMenuMWidth) +
	pDev->menuMPad;
#else	sun	/*OWV3*/
    return (mmWidth + mmPad);
#endif	sun	/*OWV3*/
}
