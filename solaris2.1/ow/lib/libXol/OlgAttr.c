#pragma ident	"@(#)OlgAttr.c	3.11	92/02/03 lib/libXol SMI"	/* olg:OlgAttr.c 1.6	*/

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
#include <Xol/OpenLookP.h>
#include <Xol/RootShell.h>
#include <Xol/ol_color.h>

#include <X11/IntrinsicP.h>
#include <X11/CoreP.h>
#include <X11/Quarks.h>
#include <X11/Xlib.h>


#if	defined(XtSpecificationRelease) && XtSpecificationRelease >= 5
extern	XrmQuark	_XtQString;
#endif


/* 
 * somewhat arbitrary threshold values for determining if a color is close
 * to black or white.  These values are about .2 and .85, if 0<=intensity<=1
 */
#define DARK_THRESHOLD	13107
#define LIGHT_THRESHOLD	55705

#define NORMAL_COLOR	0
#define DARK_COLOR	1
#define LIGHT_COLOR	2


static OlgAttrs	*attrHead;


static OlColorTuple *
LookupColorTuple (screen, cmap, bg1)
	Screen		*screen;
	Colormap	cmap;
	Pixel		bg1;
{
	static OlColorTupleList	*ctl	= 0;
	Cardinal		i;


	if (!ctl) {
		Display *		display = DisplayOfScreen(screen);
		XrmName			xrm_name[2];
		XrmClass		xrm_class[2];
		XrmRepresentation	type;
		XrmValue		value;
		XrmValue		args[2];

		static XrmValue		to   = {
			sizeof(OlColorTupleList),
			(XtPointer)&ctl
		};

		extern XtTypeConverter	_OlCvtStringToColorTupleList;


		/*
		 * Fetch value for "*colorTupleList" from resource
		 * database.
		 */
		xrm_name[0]  = XrmStringToName("colorTupleList");
		xrm_name[1]  = 0;
		xrm_class[0] = XrmStringToClass("ColorTupleList");
		xrm_class[1] = 0;
		if (!XrmQGetResource(XtDatabase(display), xrm_name, xrm_class,  &type, &value))
			return (0);

		/*
		 * Only type of value we expect is String.
		 */
#if	defined(XtSpecificationRelease) && XtSpecificationRelease >= 5
		if (type != _XtQString)
#else
		if (type != XtQString)
#endif
			return (0);

		args[0].addr = (caddr_t) &screen;
		args[0].size = sizeof(Screen *);
		args[1].addr = (caddr_t) &cmap;
		args[1].size = sizeof(Colormap);
		if (!XtCallConverter(
			display,
			_OlCvtStringToColorTupleList,
			args,
			2,
			&value,
			&to,
			(XtCacheRef *)0
		))
			return (0);
	}

	for (i = 0; i < ctl->size; i++)
		if (bg1 == ctl->list[i].bg1)
			return (&(ctl->list[i]));

	return (0);
}

/* Allocate GCs for attributes structure */

static void
allocGCs (scr, cmap, depth, ref, pInfo)
    register Screen	*scr;
	    Colormap	cmap;
    Cardinal		depth;
    Widget		ref;	/* only use this if you have to! */
    OlgAttrs		*pInfo;
{
    unsigned short	luminance;
    XGCValues	values;
    Pixmap	pixmap;
    unsigned	colorType;

    pInfo->bg2 = pInfo->bg3 = pInfo->bg0 = (GC) 0;

    colorType = NORMAL_COLOR;

    pixmap = XCreatePixmap(DisplayOfScreen(scr), RootWindowOfScreen(scr),
                           1, 1, depth);

    /* Allocate the GCs */
    if (pInfo->flags & OLG_BGPIXMAP)
    {
	values.tile = pInfo->bg.pixmap;
	values.fill_style = FillTiled;
	pInfo->bg1 = pInfo->bg2 = XCreateGC (DisplayOfScreen (scr),
						 pixmap, GCFillStyle|GCTile,
						 &values);
	if (!pInfo->bg1)
	    OlError ("Can't allocate background tile GC");

	pInfo->flags |= OLG_ALLOCBG1;
    }
    else
    {
	if (OlgIs3d(scr))
	{
	    XColor	bgColor, newColor;
	    OlColorTuple	*ct;

	    if ((ct = LookupColorTuple(scr, cmap, pInfo->bg.pixel))) {
		values.foreground = ct->bg2;
		pInfo->bg2 = XCreateGC (DisplayOfScreen (scr),
					pixmap, GCForeground, &values);
		if (pInfo->bg2)
			pInfo->flags |= OLG_ALLOCBG2;
		values.foreground = ct->bg3;
		pInfo->bg3 = XCreateGC (DisplayOfScreen (scr),
					pixmap, GCForeground, &values);
		if (pInfo->bg3)
			pInfo->flags |= OLG_ALLOCBG3;

		values.foreground = ct->bg0;
		pInfo->bg0 = XCreateGC (DisplayOfScreen (scr),
					pixmap, GCForeground, &values);
		if (pInfo->bg0)
		    pInfo->flags |= OLG_ALLOCBG0;
	    }
	    else
	    {
		XColor	newBg2, newBg3, newBg0;

		/* get background XColor */
		bgColor.pixel = pInfo->bg.pixel;
		XQueryColor (DisplayOfScreen (scr), cmap, &bgColor);

		olgx_calculate_3Dcolors((XColor *)NULL,
			&bgColor, &newBg2, &newBg3, &newBg0);

		/* attempt to allocate bg2 */
		if (XAllocColor (DisplayOfScreen (scr), cmap, &newBg2))
		{
			values.foreground = newBg2.pixel;
			pInfo->bg2 = XCreateGC (DisplayOfScreen (scr),
				pixmap, GCForeground, &values);
			if (pInfo->bg2)
				pInfo->flags |= OLG_ALLOCBG2;
		}

		/* attempt to allocate bg3 */
		if (XAllocColor (DisplayOfScreen (scr), cmap, &newBg3))
		{
			values.foreground = newBg3.pixel;
			pInfo->bg3 = XCreateGC (DisplayOfScreen (scr),
				pixmap, GCForeground, &values);
			if (pInfo->bg3)
				pInfo->flags |= OLG_ALLOCBG3;
		}

		/* attempt to allocate bg0 */
		if (XAllocColor (DisplayOfScreen (scr), cmap, &newBg0))
		{
			values.foreground = newBg0.pixel;
			pInfo->bg0 = XCreateGC (DisplayOfScreen (scr),
				pixmap, GCForeground, &values);
			if (pInfo->bg0)
				pInfo->flags |= OLG_ALLOCBG0;
		}
	    }
	}
	else	/* 2-D */
	{
	    /* Get the foreground GC */
	    values.foreground = pInfo->fg;
	    if (pInfo->bg2 = XCreateGC (DisplayOfScreen (scr),
				  	pixmap, GCForeground, &values))
		pInfo->flags |= OLG_ALLOCBG2;
	    else
		OlError ("Can't create foreground GC");
	}

	/* Get the background GC */
	values.foreground = pInfo->bg.pixel;
	if (pInfo->bg1 = XCreateGC (DisplayOfScreen (scr),
				      pixmap, GCForeground, &values))
	    pInfo->flags |= OLG_ALLOCBG1;
	else
	    OlError ("Can't create background GC");

	/* If bg2 not allocated, use bg1 */
	if (!pInfo->bg2)
	    pInfo->bg2 = pInfo->bg1;
    }

    XFreePixmap(DisplayOfScreen(scr), pixmap);

    /* If bg3 not allocated, use black (or if DARK_COLOR, a gray).  If bg0
     * was not allocated, use white (or if LIGHT_COLOR, a gray).
     */
    if (OlgIs3d(scr))
    {
	if (!pInfo->bg3)
	    pInfo->bg3 = (colorType == DARK_COLOR) ? pInfo->pDev->grayGC :
		pInfo->pDev->blackGC;

	if (!pInfo->bg0)
	    pInfo->bg0 = (colorType == LIGHT_COLOR) ? pInfo->pDev->grayGC :
		pInfo->pDev->whiteGC;
    }
}

/* Create and initialize an attributes structure
 *
 * Look for an existing attributes structure with the same attributes.  If
 * not found, allocate one and get the necessary GCs.  If the colors requested
 * are close to black or white, then use gray.  Do not allow 3-D on
 * monochrome devices.
 */

OlgAttrs *
OlgCreateAttrs (w, fg, bg, bgIsPixmap, scale)
    Widget	w;
    Pixel	fg;
    OlgBG *	bg;
    unsigned	bgIsPixmap;
    unsigned	scale;
{
    register Screen	*scr = XtScreenOfObject(w);
    register OlgAttrs	*current;
    register _OlgDevice	*pDev;

    /* Check for monochrome screen */
    if (OlgIs3d(scr) && DefaultDepthOfScreen(scr) == 1)
	OlgSetStyle3D (XtScreenOfObject(w), False);

    /* Get the device structure for the screen and scale */
    pDev = _OlgGetDeviceData (w, scale);

    /* Look for an existing entry */
    current = attrHead;
    while (current)
    {
	if (current->fg == fg && current->pDev == pDev)
	    if (current->flags & OLG_BGPIXMAP)
	    {
		if (bgIsPixmap && (current->bg.pixmap == bg->pixmap))
		    break;	/* found a match */
	    }
	    else
		if (!bgIsPixmap && (current->bg.pixel == bg->pixel))
		    break;	/* winner! */

	current = current->next;
    }

    /* If we found a match, bump the reference count and return it */
    if (current)
    {
	current->refCnt++;

	current->refWidgets = (Widget *)XtRealloc((char *)current->refWidgets,
					          sizeof(Widget) *
					          current->refCnt);

	current->refWidgets[current->refCnt - 1] = w;

	return current;
    }

    /* No luck.  Create a new one. */

    current = (OlgAttrs *) XtMalloc (sizeof (OlgAttrs));
    current->next = attrHead;
    attrHead = current;

    current->refCnt = 1;
    *(current->refWidgets = (Widget *)XtCalloc(1, sizeof (Widget))) = w;
    current->pDev = pDev;
    current->fg = fg;
    current->bg = *bg;
    current->flags = bgIsPixmap ? OLG_BGPIXMAP : 0;

    allocGCs (XtScreenOfObject(w),
	      OlColormapOfObject(w),
	      OlDepthOfObject(w), w, current);

    return current;
}

/* Destroy Attributes
 *
 * If no one else is using an attributes structure, free all resources
 * associated with the structure and free it.
 */

void
OlgDestroyAttrs (w, pInfo)
    Widget	      w;
    register OlgAttrs *pInfo;
{
    register OlgAttrs *prev, *current;


    if (--pInfo->refCnt > 0) {
	register int i;

	for (i = 0; i <= pInfo->refCnt; i++)
		if (pInfo->refWidgets[i] == w) break;

	if (i < pInfo->refCnt) { /* not at end */
		memcpy((char *)(pInfo->refWidgets + i),
		       (char *)(pInfo->refWidgets + i + 1),
		       (pInfo->refCnt - i) * sizeof(Widget));
	}

	pInfo->refWidgets = (Widget *)XtRealloc((char *)pInfo->refWidgets,
						sizeof(Widget) *
						pInfo->refCnt);

	return;
    }

    /* Free the GCs */
    if (pInfo->flags & OLG_ALLOCBG0)
	XFreeGC (DisplayOfScreen (pInfo->pDev->scr), pInfo->bg0);
    if (pInfo->flags & OLG_ALLOCBG1)
	XFreeGC (DisplayOfScreen (pInfo->pDev->scr), pInfo->bg1);
    if (pInfo->flags & OLG_ALLOCBG2)
	XFreeGC (DisplayOfScreen (pInfo->pDev->scr), pInfo->bg2);
    if (pInfo->flags & OLG_ALLOCBG3)
	XFreeGC (DisplayOfScreen (pInfo->pDev->scr), pInfo->bg3);

    /* Find the element in the list just before this one */
    current = attrHead;
    prev = (OlgAttrs *) 0;
    while (current && current != pInfo)
    {
	prev = current;
	current = current->next;
    }

    if (!current)
	OlError ("Invalid attributes pointer");

    if (prev)
	prev->next = current->next;
    else
	attrHead = current->next;

    XtFree ((char *)current->refWidgets);

    _OlgFreeDeviceDataRef(current->pDev); /* maybe destroy device data */

    XtFree (current);
}

/* Set Visuals Mode
 *
 * Set the visuals mode to 2- or 3-D drawing mode.  All previously allocated
 * GCs are freed and re-allocated in the new style.
 */

static void
_expose(w)
	register Widget	w;
{
	if (!(XtIsRealized(w)					       &&
		((XtIsWidget((w))				       &&
		 (((w)->core.widget_class->core_class.visible_interest &&
		  (w)->core.visible)				       ||
		 (XtIsManaged(w) && (w)->core.mapped_when_managed)))   ||
		XtIsManaged(w)))) return;

	if (XtIsComposite(w)) {
		int		i;
		CompositeWidget	cw = (CompositeWidget)w;

		for (i = cw->composite.num_children - 1; i >= 0; i--)
			_expose(cw->composite.children[i]);
	}

	if (XtIsWidget(w)) {
		XClearArea(XtDisplay(w), XtWindow(w),
			   0, 0,
			   (unsigned int)w->core.width,
			   (unsigned int)w->core.height,
			   True);
	} else {
		XClearArea(XtDisplayOfObject(w),
			   XtWindowOfObject(w),
			   w->core.x - w->core.border_width,
			   w->core.y - w->core.border_width,
			   (unsigned int)w->core.width +
					 w->core.border_width,
			   (unsigned int)w->core.height +
					 w->core.border_width,
			   True);
	}
}

void
OlgSetStyle3D (scr, draw3d)
    Screen	*scr;
    unsigned	draw3d;
{
    register OlgAttrs	*current;

    if (DefaultDepthOfScreen(scr) == 1)
		draw3d = False;

    /* For each attributes structure in the system, free the existing GCs
     * and get fresh ones.
     */
    for (current = attrHead; current; current = current->next) {
	if (current->pDev->scr == scr) {
		int 	i;

		if (OlgIs3d(scr) != current->pDev->threed ||
		    current->pDev->threed != draw3d) {
			if (current->flags & OLG_ALLOCBG0)
			    XFreeGC (DisplayOfScreen(scr), current->bg0);
			if (current->flags & OLG_ALLOCBG1)
			    XFreeGC (DisplayOfScreen(scr), current->bg1);
			if (current->flags & OLG_ALLOCBG2)
			    XFreeGC (DisplayOfScreen(scr), current->bg2);
			if (current->flags & OLG_ALLOCBG3)
			    XFreeGC (DisplayOfScreen(scr), current->bg3);
			current->flags &= ~(OLG_ALLOCBG0 | OLG_ALLOCBG1 |
					    OLG_ALLOCBG2 | OLG_ALLOCBG3);

			allocGCs (current->pDev->scr,
				  current->pDev->cmap,
				  current->pDev->depth,
				  current->refWidgets[0], current);

			current->pDev->threed = draw3d;
		}

		for (i = 0; i < current->refCnt; i++) {
			_expose(current->refWidgets[i]);
		}
	}
    }

	_OlgUpdateSizes();
}
