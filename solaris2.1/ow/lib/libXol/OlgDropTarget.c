#pragma ident	"@(#)OlgDropTarget.c	1.5	92/01/20 lib/libXol SMI"	/* OLIT	*/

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

#include <X11/Intrinsic.h>
#include <X11/Xlib.h>

#include <Xol/Olg.h>
#include <Xol/OpenLook.h>


void
OlgDrawDropTargetBox(Screen*  scr, Drawable win,
	OlgAttrs*  pInfo, Position x, Position y, Dimension width,
	Dimension height, unsigned flags)
{
	Dimension		ignoreWidth, ignoreHeight;
	register _OlgDevice	*pDev = pInfo->pDev;

	OlgSizeDropTarget(scr, pInfo,
		&ignoreWidth, &ignoreHeight);

	if (OlgIs3d(scr)) {
		/*
		 * Draw the box's background
		 */
		XFillRectangle (DisplayOfScreen (scr), win,
			OlgGetBg2GC (pInfo),
			x, y, width, height);

		/*
		 * If insensitive, set the GCs
		 */
		if (flags & DT_INSENSITIVE) {
			XSetStipple (DisplayOfScreen (scr),
				OlgGetBrightGC (pInfo),
				pDev->inactiveStipple);
			XSetFillStyle (DisplayOfScreen (scr),
				OlgGetBrightGC (pInfo),
				FillStippled);
			XSetStipple (DisplayOfScreen (scr),
				OlgGetBg3GC (pInfo),
				pDev->inactiveStipple);
			XSetFillStyle (DisplayOfScreen (scr),
				OlgGetBg3GC (pInfo),
				FillStippled);
		}

		/*
		 * Draw a variable size box
		 */
		OlgDrawVariableBorderBox (scr, win, pInfo,
			x, y, width, height,
			OlScreenPointToPixel(
				OL_HORIZONTAL,
				pDev->strokeDropTarget,
				scr),
			OlScreenPointToPixel(
				OL_VERTICAL,
				pDev->strokeDropTarget,
				scr),
			True);

		/*
		 * If insensitive, restore the GCs
		 */
		if (flags & DT_INSENSITIVE) {
			XSetFillStyle (DisplayOfScreen (scr),
				OlgGetBrightGC (pInfo),
				FillSolid);
			XSetFillStyle (DisplayOfScreen (scr),
				OlgGetBg3GC (pInfo),
				FillSolid);
		}
	} else {
		/*
		 * Draw the box's background
		 */
		XFillRectangle (DisplayOfScreen (scr), win,
			OlgGetBg1GC (pInfo),
			x, y, width, height);

		/*
		 * If insensitive, set the GCs
		 */
		if (flags & DT_INSENSITIVE) {
			XSetStipple (DisplayOfScreen (scr),
				OlgGetFgGC (pInfo),
				pDev->inactiveStipple);
			XSetFillStyle (DisplayOfScreen (scr),
				OlgGetFgGC (pInfo),
				FillStippled);
		}

		/*
		 * Draw a variable size box
		 */
		OlgDrawVariableBorderBox (scr, win, pInfo,
			x, y, width, height,
			OlScreenPointToPixel(
				OL_HORIZONTAL,
				pDev->strokeDropTarget,
				scr),
			OlScreenPointToPixel(
				OL_VERTICAL,
				pDev->strokeDropTarget,
				scr),
			True);

		/*
		 * If insensitive, restore the GCs
		 */
		if (flags & DT_INSENSITIVE) {
			XSetFillStyle (DisplayOfScreen (scr),
				OlgGetFgGC (pInfo),
				FillSolid);
		}
	}
}

/*
 * Get the Default Drop Target Bitmap
 */
void
OlgGetDropTargetBitmap(scr, pInfo, pixmap)
	Screen		*scr;
	OlgAttrs	*pInfo;
	Pixmap		*pixmap;
{
	_OlgDevice	*pDev = pInfo->pDev;

	/*
	 * Load the bitmaps, if we haven't already.
	 */
	if (!pDev->dropTarget)
		_OlgGetBitmaps(scr, pInfo, OLG_DROPTARGET);

	*pixmap = pDev->dropTarget;
}

void
OlgSizeDropTarget(scr, pInfo, width, height)
	Screen		*scr;
	OlgAttrs	*pInfo;
	Dimension	*width, *height;
{
	*width = (Dimension)OlScreenPointToPixel(
		OL_HORIZONTAL, pInfo->pDev->widthDropTarget,
		scr);

	*height = (Dimension)OlScreenPointToPixel(
		OL_VERTICAL, pInfo->pDev->heightDropTarget,
		scr);
}
