#pragma ident	"@(#)Pixmap.c	1.8	92/01/24 lib/libXol SMI"	/* OLIT	*/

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


#include <Xol/Error.h>
#include <Xol/OpenLookP.h>
#include <Xol/PixmapP.h>
#include <Xol/RootShellP.h>
#include <Xol/ol_color.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>

#include <stdio.h>


/*
 * Convenient macros:
 */

#define CORE_C(wc)	(((WidgetClass)(wc))->core_class)
#define PIXMAP_C(wc)	(((PixmapWidgetClass)wc)->pixmap_class)
#define SUPER_C(wc)	(CORE_C(wc).superclass)

#define CORE_P(w)	((PixmapWidget)(w))->core
#define PRIMITIVE_P(w)	((PixmapWidget)(w))->primitive
#define PIXMAP_P(w)	((PixmapWidget)(w))->pixmap


/*
 * Local routines:
 */

static void		ClassPartInitialize OL_ARGS((
				WidgetClass
));
static void		Initialize OL_ARGS((
				Widget,
				Widget,
				ArgList,
				Cardinal *
));
static void		Destroy OL_ARGS((
				Widget
));
static void		Resize OL_ARGS((
				Widget
));
static void		Redisplay OL_ARGS((
				Widget,
				XEvent *,
				Region
));
static Boolean		SetValues OL_ARGS((
				Widget,
				Widget,
				Widget,
				ArgList,
				Cardinal *
));
static XtGeometryResult	QueryGeometry OL_ARGS((
				Widget,
				XtWidgetGeometry *,
				XtWidgetGeometry *
));
static void		GetNormalGC OL_ARGS((
				Widget
));
static 	void		ComputePixmapGeometry OL_ARGS((
				Widget,
				Boolean
));
static	void		PixmapComputeGeometry OL_ARGS((
				Widget,
				Boolean
));

/*
 * Resources:
 */

static XtResource	resources[] = {
#define offset(F)       XtOffsetOf(PixmapRec,F)

    {
	XtNpixmap, XtCPixmap, XtRPixmap,
	sizeof(Pixmap), offset(pixmap.pixmap),
	XtRImmediate, (XtPointer)XtUnspecifiedPixmap,
    },{
	XtNrecomputeSize, XtCRecomputeSize, XtRBoolean,
	sizeof(Boolean), offset(pixmap.recompute_size),
	XtRString, (XtPointer)"True"
    },{
	XtNtraversalOn, XtCTraversalOn, XtRBoolean,
	sizeof(Boolean), offset(primitive.traversal_on),
	XtRImmediate, (XtPointer)False
    },
#undef	offset
};

/*
 * Class record structure:
 *
 *	(I)	XtInherit'd field
 *	(D)	Chained downward (super-class to sub-class)
 *	(U)	Chained upward (sub-class to super-class)
 */

PixmapClassRec	pixmapClassRec = {
	/*
	 * Core class:
	 */
	{
/* superclass           */ (WidgetClass)         &primitiveClassRec,
/* class_name           */                       "Pixmap",
/* widget_size          */                       sizeof(PixmapRec),
/* class_initialize     */                       NULL,
/* class_part_init   (D)*/                       ClassPartInitialize,
/* class_inited         */                       False,
/* initialize        (D)*/                       Initialize,
/* initialize_hook   (D)*/ (XtInitProc)          NULL,
/* realize           (I)*/                       XtInheritRealize,
/* actions           (U)*/                       NULL,
/* num_actions          */                       0,
/* resources         (D)*/                       resources,
/* num_resources        */                       XtNumber(resources),
/* xrm_class            */                       NULLQUARK,
/* compress_motion      */                       True,
/* compress_exposure    */                       XtExposeCompressSeries,
/* compress_enterleave  */                       True,
/* visible_interest     */                       False,
/* destroy           (U)*/                       Destroy,
/* resize            (I)*/                       Resize,
/* expose            (I)*/                       Redisplay,
/* set_values        (D)*/                       SetValues,
/* set_values_hook   (D)*/ (XtSetValuesFunc)     NULL,
/* set_values_almost (I)*/                       XtInheritSetValuesAlmost,
/* get_values_hook   (D)*/                       NULL,
/* accept_focus      (I)*/                       XtInheritAcceptFocus,
/* version              */                       XtVersion,
/* callback_private     */ (XtPointer)           0,
/* tm_table          (I)*/                       XtInheritTranslations,
/* query_geometry    (I)*/                       QueryGeometry,
/* display_acceler   (I)*/                       _XtInherit,
/* extension            */ (XtPointer)           0
	},
	/*
	 * Primitive class:
	 */
	{
/* reserved             */ (XtPointer)           NULL,
/* highlight_handler (I)*/                       NULL,
/* traversal_handler (I)*/                       NULL,
/* register_focus       */                       NULL,
/* activate          (I)*/                       NULL,
/* event_procs          */                       NULL,
/* num_event_procs      */                       0,
/* version              */                       OlVersion,
/* extension            */ (XtPointer)           0,
/* dyn_data             */ { 0 , 0 },
/* transparent_proc  (I)*/			_OlDefaultTransparentProc,
	},
	/*
	 * Pixmap class:
	 */
	{
/* compute_geometry_proc  (I)*/			ComputePixmapGeometry,
	}
};

WidgetClass	pixmapWidgetClass = (WidgetClass)&pixmapClassRec;

/**
 ** ClassPartInitialize()
 **/
static void
ClassPartInitialize OLARGLIST((widget_class))
	OLGRA(WidgetClass,	widget_class)
{
	PixmapWidgetClass wc = (PixmapWidgetClass)
					widget_class;
	PixmapWidgetClass super = (PixmapWidgetClass)
				wc->core_class.superclass;

	if (wc->pixmap_class.compute_geometry ==
		XtInheritOlPixmapComputeGeometry) {
		wc->pixmap_class.compute_geometry =
			super->pixmap_class.compute_geometry;
	}

} /* ClassPartInitialize */

/**
 ** Initialize()
 **/
static void
Initialize OLARGLIST((request, new, args, num_args))
	OLARG(Widget,		request)
	OLARG(Widget,		new)
	OLARG(ArgList,		args)
	OLGRA(Cardinal *,	num_args)
{
	if (!CORE_P(new).width)
		CORE_P(new).width = 1;

	if (!CORE_P(new).height)
		CORE_P(new).height = 1;

	PixmapComputeGeometry(new, True);

	PIXMAP_P(new).pAttrs = (OlgAttrs *)NULL;

	GetNormalGC(new);

} /* Initialize */

/**
 ** Destroy()
 **/
static void
Destroy OLARGLIST((w))
	OLGRA(Widget,	w)
{
	OlgDestroyAttrs(w, PIXMAP_P(w).pAttrs);
} /* Destroy */

/**
 ** Resize()
 **/
static void
Resize OLARGLIST((w))
	OLGRA(Widget,	w)
{
	PixmapComputeGeometry(w, False);
} /* Resize */

/**
 ** Redisplay()
 **/
static void
Redisplay OLARGLIST((w, xevent, region))
	OLARG(Widget,	w)
	OLARG(XEvent *,	xevent)
	OLGRA(Region,	region)
{
	Display	*display	= XtDisplayOfObject(w);
	Window	window		= XtWindowOfObject(w);
	GC	gc;

	/*
	 * If valid pixmap ... draw it
	 */
	if (PIXMAP_P(w).pixmap != XtUnspecifiedPixmap) {
		if (OlgIs3d(XtScreen(w)))
			gc = OlgGetBg3GC(PIXMAP_P(w).pAttrs);
		else
			gc = OlgGetBg2GC(PIXMAP_P(w).pAttrs);

		if (PIXMAP_P(w).is_bitmap) {
			/*
			 * modify the gc for stippling
			 */
			XSetStipple(display, gc, PIXMAP_P(w).pixmap);

			XSetFillStyle(display, gc,
				FillStippled);

			XSetTSOrigin(display,
				gc,
				PIXMAP_P(w).pixmap_geometry.x,
				PIXMAP_P(w).pixmap_geometry.y);

			XFillRectangle (
				display,
				window,
				gc,
				PIXMAP_P(w).pixmap_geometry.x,
				PIXMAP_P(w).pixmap_geometry.y,
				PIXMAP_P(w).pixmap_geometry.width,
				PIXMAP_P(w).pixmap_geometry.height
			);

			/*
			 * reset the gc
			 */
			XSetFillStyle(display, gc, FillSolid);

			XSetTSOrigin(display, gc, 0, 0);

		} else {
			XCopyArea (
				display,
				PIXMAP_P(w).pixmap,
				window,
				gc,
				0,
				0,
				PIXMAP_P(w).pixmap_geometry.width,
				PIXMAP_P(w).pixmap_geometry.height,
				PIXMAP_P(w).pixmap_geometry.x,
				PIXMAP_P(w).pixmap_geometry.y
			);
		}
	}

} /* Redisplay */

/**
 ** SetValues()
 **/
static Boolean
SetValues OLARGLIST((current, request, new, args, num_args))
	OLARG(Widget,		current)
	OLARG(Widget,		request)
	OLARG(Widget,		new)
	OLARG(ArgList,		args)
	OLGRA(Cardinal *,	num_args)
{
	Boolean	redisplay	= False;

#define DIFFERENT(F) (((PixmapWidget)new)->F != ((PixmapWidget)current)->F)

	if (DIFFERENT(pixmap.pixmap) ||
	    DIFFERENT(pixmap.recompute_size) ||
	    DIFFERENT(core.width) ||
	    DIFFERENT(core.height)) {
		PixmapComputeGeometry(new, True);
		redisplay = True;
	}

	if (DIFFERENT(primitive.foreground) ||
	    DIFFERENT(core.background_pixel)) {
		GetNormalGC(new);
		redisplay = True;
	}

#undef	DIFFERENT
	return (redisplay);
} /* SetValues */

/**
 ** QueryGeometry()
 **/
static XtGeometryResult
QueryGeometry OLARGLIST((w, request, preferred))
	OLARG(Widget,			w)
	OLARG(XtWidgetGeometry *,	request)
	OLGRA(XtWidgetGeometry *,	preferred)
{
	/*
	 * We don't care about our position or border,
	 * but we will suggest a best size.
	 *
	 * The current size which is the
	 * size returned from PixmapComputeGeometry()
	 *
	 * Set the optimum size to the size of the pixmap.
	 */

	preferred->width  = CORE_P(w).width;
	preferred->height  = CORE_P(w).height;
	preferred->request_mode = CWWidth|CWHeight;

#define CHECK(BIT, F) ((request->request_mode & BIT) && \
			preferred->F == request->F)

	if (CHECK(CWWidth, width) && CHECK(CWHeight, height))
		return(XtGeometryYes);

#undef	CHECK

	return(XtGeometryNo);
} /* QueryGeometry */

/**
 ** PixmapComputeGeometry()
 **/
static void
PixmapComputeGeometry OLARGLIST((w, resizable))
	OLARG(Widget,	w)
	OLGRA(Boolean,	resizable)
{
	XtCheckSubclass(w, pixmapWidgetClass, NULL);

	(*((PixmapWidgetClass) XtClass(w))->pixmap_class.compute_geometry)(w, resizable);
}

/**
 ** ComputePixmapGeometry()
 **/
static void
ComputePixmapGeometry OLARGLIST((w, resizable))
	OLARG(Widget,	w)
	OLGRA(Boolean,	resizable)
{
	Dimension	original_width	= CORE_P(w).width;
	Dimension	original_height	= CORE_P(w).height;

	/*
	 * Be vewy vewy careful about types here, wascally wabbit!
	 */
	Window		ignore_root;
	int		ignore_x, ignore_y;
	unsigned int	width;
	unsigned int	height;
	unsigned int	ignore_border_width;
	unsigned int	depth;

	Display *	display	= XtDisplayOfObject(w);
	Screen *	screen	= XtScreenOfObject(w);

	/*
	 * If it's not a legal pixmap set the pixmap size to 1 
	 */
	if (PIXMAP_P(w).pixmap == XtUnspecifiedPixmap)
		width = height = 1U;
	else {
		/*
		 * Get the depth of the pixmap
		 */
		XGetGeometry (
			display,
			PIXMAP_P(w).pixmap,
			&ignore_root,
			&ignore_x, &ignore_y,
			&width, &height,
			&ignore_border_width,
			&depth
		);

		if (depth == 1)
			PIXMAP_P(w).is_bitmap = True;
		else if (depth == CORE_P(w).depth)
			PIXMAP_P(w).is_bitmap = False;
		else {
			OlVaDisplayWarningMsg (
				XtDisplayOfObject(w),
				"invalidPixmap",
				"illegalDepth",
				OleCOlToolkitWarning,
"Widget %s: Depth of the pixmap (%d) doesn't match widget's depth (%d)",
				XtName(w),
				depth,
				CORE_P(w).depth
			);
			PIXMAP_P(w).pixmap = XtUnspecifiedPixmap;
			width = height = 1U;
		}
	}

	/*
	 * If recompute flag is on resize widget to size of pixmap.
	 *
	 * If recompute flag is off and the size of the widget is
	 * larger than the pixmap center the pixmap within the widget,
	 */

#define COMPUTE(POS,DIM) \
	if (PIXMAP_P(w).recompute_size && resizable) {			\
		CORE_P(w).DIM = (Dimension)DIM;				\
		PIXMAP_P(w).pixmap_geometry.POS = 0;			\
	} else {							\
		if ((Dimension)DIM > CORE_P(w).DIM)			\
			DIM = (unsigned int)CORE_P(w).DIM;		\
		PIXMAP_P(w).pixmap_geometry.POS = (CORE_P(w).DIM - DIM) / 2U;	\
	}								\
	PIXMAP_P(w).pixmap_geometry.DIM = (Dimension)DIM

	COMPUTE (x, width);
	COMPUTE (y, height);
#undef	COMPUTE

} /* ComputePixmapGeometry */

/**
 ** GetPixmapGC()
 **/
static void
GetNormalGC OLARGLIST((w))
	OLGRA(Widget,	w)
{
	/*
	 * Destroy existing GC
	 */
	if (PIXMAP_P(w).pAttrs != (OlgAttrs *)NULL)
		OlgDestroyAttrs(w, PIXMAP_P(w).pAttrs);

	/*
	 * Alloc new GC
	 */
	PIXMAP_P(w).pAttrs = OlgCreateAttrs(w,
		PRIMITIVE_P(w).foreground,
		&(CORE_P(w).background_pixel),
		False, _OlGetScale(XtScreen(w)));

} /* GetNormalGC */
