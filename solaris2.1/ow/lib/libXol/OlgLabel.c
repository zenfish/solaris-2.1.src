#pragma ident	"@(#)OlgLabel.c	3.4	92/01/20 lib/libXol SMI"	/* olg:OlgLabel.c 1.6	*/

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


#include <ctype.h>
#include <string.h>

#include <X11/Intrinsic.h>

#include <Xol/Olg.h>
#include <Xol/OpenLook.h>
#include <Xol/RootShell.h>


static char	mnemonicString [] = "(x)";


/* Determine the width and height in pixels of each of the component parts
 * of a label.  All parts are assumed to have the same height.
 */

static void
sizeLabelParts (scr, labeldata, labelWidth, mnemonicWidth, popupWidth,
		padWidth, acceleratorWidth, height)
    Screen	*scr;
    OlgTextLbl	*labeldata;
    Dimension	*labelWidth, *mnemonicWidth, *popupWidth, *padWidth,
		*acceleratorWidth, *height;
{
    int	dir, ascent, descent;
    XCharStruct	overall;

    XTextExtents (labeldata->font, labeldata->label, strlen (labeldata->label),
		  &dir, &ascent, &descent, &overall);
    *labelWidth = overall.width;
    *height = ascent + descent;

    *mnemonicWidth = 0;
    if (labeldata->mnemonic)
    {
	OlDefine	displayStyle;

	displayStyle = OlQueryMnemonicDisplay (_OlGetScreenShellOfScreen(scr));
	if (displayStyle == OL_HIGHLIGHT || displayStyle == OL_UNDERLINE)
	{
	    if (!strchr (labeldata->label, labeldata->mnemonic))
	    {
		char	mnemonic;
		Boolean	found = False;

		if (isalpha (labeldata->mnemonic))
		{
		    mnemonic = islower (labeldata->mnemonic) ?
			toupper (labeldata->mnemonic) :
			tolower (labeldata->mnemonic);

		    if (strchr (labeldata->label, mnemonic))
		    {
			found = True;
			labeldata->mnemonic = mnemonic;
		    }
		}

		if (!found)
		{
		    mnemonicString [1] = labeldata->mnemonic;
		    *mnemonicWidth = XTextWidth (labeldata->font,
						 mnemonicString, 3);
		}
	    }
	}
    }

    if (labeldata->flags & TL_POPUP)
	*popupWidth = XTextWidth (labeldata->font, "...", 3);
    else
	*popupWidth = 0;

    if (labeldata->accelerator &&
	OlQueryAcceleratorDisplay (_OlGetScreenShellOfScreen(scr)) == OL_DISPLAY)
    {
	*acceleratorWidth = XTextWidth (labeldata->font,
					labeldata->accelerator,
					strlen (labeldata->accelerator));
	*padWidth = XTextWidth (labeldata->font, " ", 1);
    }
    else
    {
	*acceleratorWidth = 0;
	*padWidth = 0;
    }
}

/* Draw a text label in the given box.  Clip to the box, if necessary. */

void
OlgDrawTextLabel(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, OlgTextLbl*  labeldata)
{
    Position	xLbl, yLbl;	/* baseline position of text */
    Position	acceleratorPos;	/* left position of accelerator text */
    Dimension	lblWidth, lblHeight;	/* dimensions of label in pixels */
    Dimension	mnemonicWidth, popupWidth, padWidth, acceleratorWidth;
    Dimension	totalWidth;
    int		lblLen;		/* length of string in chars */
    GC		gc, inverseGC;
    OlDefine	displayStyle;
    unsigned	clip = False;

    /* Get the size of the label, mnemonic, elipses, and accelerator, if any */
    sizeLabelParts (scr, labeldata, &lblWidth, &mnemonicWidth, &popupWidth,
		    &padWidth, &acceleratorWidth, &lblHeight);

    totalWidth = lblWidth + mnemonicWidth + popupWidth + padWidth +
	acceleratorWidth;
    if (totalWidth > width)
    {
	/* Label is too wide.  Do not draw the accelerator. */
	totalWidth -= padWidth + acceleratorWidth;
	acceleratorWidth = 0;
    }

    /* Position the text. */
    acceleratorPos = x + width - acceleratorWidth;
    if (labeldata->justification == TL_LEFT_JUSTIFY || totalWidth > width)
	xLbl = x;
    else
    {
	if (labeldata->justification == TL_CENTER_JUSTIFY)
	{
	    xLbl = x + (int) (width - totalWidth) / 2;
	    acceleratorPos = xLbl + totalWidth - acceleratorWidth;
	}
	else
	    xLbl = x + width - totalWidth;
    }

    yLbl = y + (int) (height - lblHeight) / 2 + labeldata->font->ascent;

    /* If the text is too wide to fit in the box, throw out the mnemonic
     * and see if there's room.  If not, discard characters
     * at the end until it will fit (leave room for the arrow).
     */
    if ((Dimension) (lblWidth+popupWidth) > width)
    {
	register char	*pC;
	register int	len;

	len = width - pInfo->pDev->arrowText.width * 2;
	pC = labeldata->label;

	while (*pC)
	{
	    len -= XTextWidth (labeldata->font, pC, 1);
	    if (len < 0)
		break;

	    pC++;
	}
	lblLen = pC - labeldata->label;
    }
    else
	lblLen = strlen (labeldata->label);

    /* Clip if must */
    if (height < lblHeight)
    {
	XRectangle	clipRect;

	clip = True;
	clipRect.x = x;
	clipRect.y = y;
	clipRect.width = width;
	clipRect.height = height;

	XSetClipRectangles (DisplayOfScreen (scr), labeldata->normalGC,
			    0, 0, &clipRect, 1, YXBanded);
	XSetClipRectangles (DisplayOfScreen (scr), labeldata->inverseGC,
			    0, 0, &clipRect, 1, YXBanded);
    }

    gc = ((labeldata->flags & TL_SELECTED) && !OlgIs3d(scr)) ?
	labeldata->inverseGC : labeldata->normalGC;

    /* Draw the label */
    if (lblLen > 0)
    {
	XDrawString (DisplayOfScreen (scr), win, gc, xLbl, yLbl,
		     labeldata->label, lblLen);
	xLbl += lblWidth;
    }

    /* Draw the mnemonic, if there is one and there's room */
    displayStyle = OlQueryMnemonicDisplay (_OlGetScreenShellOfScreen(scr));
    if (labeldata->mnemonic && totalWidth <= width &&
	(displayStyle == OL_HIGHLIGHT || displayStyle == OL_UNDERLINE))
    {
	char		*pMnemonic;
	Position	highlightPos;
	Dimension	highlightWidth;

	pMnemonic = strchr (labeldata->label, labeldata->mnemonic);
	if (pMnemonic)
	{
	    int		mnemonicPos;

	    /* The mnemonic is included in the label */
	    mnemonicPos = pMnemonic - labeldata->label;
	    highlightPos = xLbl - lblWidth + XTextWidth (labeldata->font,
					     labeldata->label, mnemonicPos);
	    highlightWidth = XTextWidth (labeldata->font,
					 labeldata->label + mnemonicPos, 1);
	}
	else
	{
	    /* The mnemonic is not part of the label. */
	    mnemonicString [1] = labeldata->mnemonic;
	    XDrawString (DisplayOfScreen (scr), win, gc, xLbl, yLbl,
			 mnemonicString, 3);
	    highlightPos = xLbl + XTextWidth (labeldata->font,
					     mnemonicString, 1);
	    highlightWidth = XTextWidth (labeldata->font,
					mnemonicString + 1, 1);
	    xLbl += mnemonicWidth;
	}

	/* Either underline it or reverse the fg and bg */
	if (displayStyle == OL_HIGHLIGHT)
	{
	    GC	textGC;

	    textGC = (gc == labeldata->normalGC) ? labeldata->inverseGC :
		labeldata->normalGC;

	    XFillRectangle (DisplayOfScreen (scr), win, gc,
			    highlightPos, yLbl - labeldata->font->ascent,
			    highlightWidth, lblHeight);
	    XDrawString (DisplayOfScreen (scr), win, textGC,
			 highlightPos, yLbl, &labeldata->mnemonic, 1);
	}
	else
	{
	    XFillRectangle (DisplayOfScreen (scr), win, gc,
			    highlightPos, yLbl+OlgGetVerticalStroke(pInfo)+1,
			    highlightWidth, OlgGetVerticalStroke (pInfo));
	}
    }

    /* If the label was truncated, draw the arrow.  If it wasn't, draw
     * the elipses, if any.
     */
    if ((Dimension) (lblWidth+popupWidth) > width)
	OlgDrawObject (scr, win, gc, &pInfo->pDev->arrowText,
		       x + width - pInfo->pDev->arrowText.width / 2,
		       y + height / 2);
    else
	if (labeldata->flags & TL_POPUP)
	    XDrawString (DisplayOfScreen (scr), win, gc, xLbl, yLbl, "...", 3);

    /* Draw the accelerator, if there's room. */
    if (acceleratorWidth > 0)
    {
	XDrawString (DisplayOfScreen (scr), win, gc, acceleratorPos, yLbl,
		     labeldata->accelerator, strlen (labeldata->accelerator));
    }

    if (clip)
    {
	XSetClipMask (DisplayOfScreen (scr), labeldata->normalGC, None);
	XSetClipMask (DisplayOfScreen (scr), labeldata->inverseGC, None);
    }
}

/* Calculate size of text label.  Size is the bounding box of the text. */

void
OlgSizeTextLabel (scr, pInfo, labeldata, pWidth, pHeight)
    Screen	*scr;
    OlgAttrs	*pInfo;
    register OlgTextLbl	*labeldata;
    Dimension	*pWidth, *pHeight;
{
    Dimension	labelWidth, mnemonicWidth, popupWidth, padWidth,
		acceleratorWidth;

    sizeLabelParts (scr, labeldata, &labelWidth, &mnemonicWidth, &popupWidth,
		    &padWidth, &acceleratorWidth, pHeight);
    *pWidth = labelWidth + mnemonicWidth + popupWidth + padWidth +
	acceleratorWidth;
}

/* Draw a pixmap label in the given box.  Clip to the box, if necessary.
 * The flags member of the labeldata structure contains additional information
 * on how to draw the label.  If the tile flag is set, then the label image is
 * assumed to be a tile or stipple in lblGC; the label is not used here.  If
 * the insensitive flag is set, then the image is stippled with a 50% gray
 * using the stippleColor member.  Label images can be pixmaps, bitmaps, or
 * X Images, indicated by the type member.
 */

void
OlgDrawPixmapLabel(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, OlgPixmapLbl*  labeldata)
{
    Position	xLbl, yLbl;		/* position in widow to draw label */
    Position	xSrc, ySrc;		/* origin of visible label */
    Dimension	widthLbl, heightLbl;	/* dimensions of visible label */
    Dimension	lblWidth, lblHeight;	/* desired dimensions of label */

    OlgSizePixmapLabel (scr, pInfo, labeldata, &lblWidth, &lblHeight);

    /* If the label is not tiled, then figure out where to draw it and put
     * it there.
     */
    if (!(labeldata->flags & PL_TILED))
    {
	/* label is always centered vertically.  x position depends on
	 * justification.
	 */
	yLbl = y + (Position) (height - lblHeight) / 2;
	switch (labeldata->justification) {
	case TL_LEFT_JUSTIFY:
	    xLbl = x;
	    break;

	case TL_RIGHT_JUSTIFY:
	    xLbl = x + (Position) (width - lblWidth);
	    break;

	default:
	case TL_CENTER_JUSTIFY:
	    xLbl = x + (Position) (width - lblWidth) / 2;
	    break;
	}

	/* clip to the label bounding box */
	xSrc = ySrc = 0;
	widthLbl = lblWidth;
	heightLbl = lblHeight;

	if (xLbl < x)
	{
	    widthLbl -= (xSrc = x - xLbl);
	    xLbl = x;
	}

	if (widthLbl > width)
	    widthLbl = width;

	if (yLbl < y)
	{
	    heightLbl -= (ySrc = y - yLbl);
	    yLbl = y;
	}

	if (heightLbl > height)
	    heightLbl = height;

	/* Draw the label */
	switch (labeldata->type) {
	case PL_IMAGE:
	    XPutImage (DisplayOfScreen (scr), win, labeldata->normalGC,
		       labeldata->label.image, xSrc, ySrc, xLbl, yLbl,
		       widthLbl, heightLbl);
	    break;

	case PL_PIXMAP:
	    XCopyArea (DisplayOfScreen (scr), labeldata->label.pixmap, win,
		       labeldata->normalGC, xSrc, ySrc, widthLbl, heightLbl,
		       xLbl, yLbl);
	    break;

	case PL_BITMAP:
	    XCopyPlane (DisplayOfScreen (scr), labeldata->label.pixmap, win,
			labeldata->normalGC, xSrc, ySrc, widthLbl, heightLbl,
			xLbl, yLbl, 1);
	    break;
	}
    }
    else	/* label is tiled */
    {
	/* Just fill the area.  The gc is assumed to have the proper fill
	 * style and tile or stipple
	 */
	XFillRectangle (DisplayOfScreen (scr), win, labeldata->normalGC,
			x, y, width, height);
    }

    /* If the label is insensitive, create a stipple gc and stipple the area */
    if (labeldata->flags & PL_INSENSITIVE)
    {
	GC	gc;

	gc = pInfo->pDev->scratchGC;
	XSetFillStyle (DisplayOfScreen (scr), gc, FillStippled);
	XSetStipple (DisplayOfScreen (scr), gc,
		     pInfo->pDev->inactiveStipple);
	XSetForeground (DisplayOfScreen (scr), gc,
		     labeldata->stippleColor);

	if (labeldata->flags & PL_TILED)
	    XFillRectangle (DisplayOfScreen (scr), win, gc, xLbl, yLbl,
			    widthLbl, heightLbl);
	else
	    XFillRectangle (DisplayOfScreen (scr), win, gc, x, y,
			    width, height);
    }
}

/* Calculate size of an image label. */

void
OlgSizePixmapLabel (scr, pInfo, labeldata, pWidth, pHeight)
    Screen	*scr;
    OlgAttrs	*pInfo;
    register OlgPixmapLbl	*labeldata;
    Dimension	*pWidth, *pHeight;
{
    unsigned	pix_width, pix_height;
    unsigned	ignore_value;
    Drawable	ignore_window;

    switch (labeldata->type) {
    case PL_IMAGE:
	*pWidth = labeldata->label.image->width;
	*pHeight = labeldata->label.image->height;
	break;

    case PL_PIXMAP:
    case PL_BITMAP:
	(void) XGetGeometry(DisplayOfScreen (scr), labeldata->label.pixmap,
			    &ignore_window, (int *) &ignore_value,
			    (int *) &ignore_value,
			    &pix_width, &pix_height, &ignore_value,
			    &ignore_value);
	*pWidth = pix_width;
	*pHeight = pix_height;
	break;
    }
}
