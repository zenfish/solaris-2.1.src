/*
 *      Copyright (C) 1990, 1991 Sun Microsystems, Inc
 *                 All rights reserved.
 *       Notice of copyright on this source code 
 *       product does not indicate publication. 
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
 * the U.S. Government is subject to restrictions as set forth 
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
 * and FAR 52.227-19 (c) (June 1987).
 * 
 *   Sun Microsystems, Inc., 2550 Garcia Avenue,
 *   Mountain View, California 94043.
 */ 

#ifndef	NOIDENT
#ident  "@(#)DropTarget.c	1.8 92/07/09 lib/Xol SMI"
#endif

#include "X11/IntrinsicP.h"
#include "X11/StringDefs.h"

#include "Xol/OpenLookP.h"
#include "Xol/DropTargetP.h"
#include "Xol/Dynamic.h"
#include "Xol/OlCursors.h"

/*
 * Convenient macros:
 */

#define CORE_C(wc)	(((WidgetClass)(wc))->core_class)
#define DROPTARGET_C(wc)	(((DropTargetWidgetClass)wc)->droptarget_class)
#define SUPER_C(wc)	(CORE_C(wc).superclass)

#define CORE_P(w)	((DropTargetWidget)(w))->core
#define PRIMITIVE_P(w)	((DropTargetWidget)(w))->primitive
#define PIXMAP_P(w)	((DropTargetWidget)(w))->pixmap
#define DROPTARGET_P(w)	((DropTargetWidget)(w))->drop_target

#define OBSOLETE	NULL

#define	PREVIEW_HINTS(w) \
		(DROPTARGET_P(w).preview_hints \
		| (XtIsSensitive(w) ? \
		0 : OlDnDSitePreviewInsensitive))


/*
 * Local Routines:
 */

static void		Initialize OL_ARGS((
				Widget,
				Widget,
				ArgList,
				Cardinal *
));
static void		Realize OL_ARGS((
				Widget,
				XtValueMask *,
				XSetWindowAttributes *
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
static void		ButtonHandler OL_ARGS((
				Widget,
				OlVirtualEvent
));
static void		SetBusy OL_ARGS((
				Widget,
				Boolean
));
static Boolean		PreviewNotify OL_ARGS((
				Widget,
				Window,
				Position,
				Position,
				int,
				Time,
				OlDnDDropSiteID,
				Boolean,
				XtPointer
));
static void		TriggerNotify OL_ARGS((
				Widget,
				Window,
				Position,
				Position,
				Atom,
				Time,
				OlDnDDropSiteID,
				OlDnDTriggerOperation,
				Boolean,
				Boolean,
				XtPointer
));
static void		AnimateNotify OL_ARGS((
				Widget,
				int,
				Time,
				Boolean,
				XtPointer
));
static void		_SetDefaultMoveCursor OL_ARGS((
				Widget,
				int,
				XrmValue *
));
static void		_SetDefaultCopyCursor OL_ARGS((
				Widget,
				int,
				XrmValue *
));
static void		PixmapComputeGeometry OL_ARGS((
				Widget,
				Boolean
));

/*
 * Event Procs:
 */

static OlEventHandlerRec dt_event_procs[] =
{
        { ButtonPress,  ButtonHandler }
};

/*
 * Resources:
 */

static XtResource	resources[] = {
#define offset(F)       XtOffsetOf(DropTargetRec,F)

    {
	XtNrecomputeSize, XtCRecomputeSize, XtRBoolean,
	sizeof(Boolean), offset(pixmap.recompute_size),
	XtRString, (XtPointer)"False",
    },{
	XtNfull, XtCFull, XtRBoolean,
	sizeof(Boolean), offset(drop_target.full),
	XtRString, (XtPointer)"False",
    },{
	XtNbusyPixmap, XtCBusyPixmap, XtRPixmap,
	sizeof(Pixmap), offset(drop_target.busy_pixmap),
	XtRImmediate, (XtPointer)XtUnspecifiedPixmap,
    },{

/*
 * need to add a String to XtROlDnDSitePreviewHints converter
 */
	XtNdndPreviewHints, XtCDndPreviewHints,
	XtROlDnDSitePreviewHints,
	sizeof(OlDnDSitePreviewHints),
	offset(drop_target.preview_hints),
	XtRImmediate, (XtPointer)OlDnDSitePreviewNone,
    },{
	XtNdndPreviewCallback, XtCCallback, XtRCallback,
	sizeof(XtPointer), offset(drop_target.previewCallback),
	XtRCallback, (XtPointer)NULL,
    },{
	XtNdndTriggerCallback, XtCCallback, XtRCallback,
	sizeof(XtPointer), offset(drop_target.triggerCallback),
	XtRCallback, (XtPointer)NULL,
    },{
	XtNownSelectionCallback, XtCCallback, XtRCallback,
	sizeof(XtPointer), offset(drop_target.ownSelectionCallback),
	XtRCallback, (XtPointer)NULL,
    },{
	XtNselectionAtom, XtCSelectionAtom, XtRAtom,
	sizeof(Atom), offset(drop_target.selectionAtom),
	XtRImmediate, (XtPointer)NULL,
    },{
	XtNdndMoveCursor, XtCCursor, XtRCursor,
	sizeof(Cursor), offset(drop_target.moveCursor),
	XtRCallProc, (XtPointer)_SetDefaultMoveCursor,
    },{
	XtNdndCopyCursor, XtCCursor, XtRCursor,
	sizeof(Cursor), offset(drop_target.copyCursor),
	XtRCallProc, (XtPointer)_SetDefaultCopyCursor,
    },{
	XtNdndAcceptCursor, XtCCursor, XtRCursor,
	sizeof(Cursor), offset(drop_target.acceptCursor),
	XtRImmediate, (XtPointer)NULL,
    },{
	XtNdndRejectCursor, XtCCursor, XtRCursor,
	sizeof(Cursor), offset(drop_target.rejectCursor),
	XtRImmediate, (XtPointer)NULL,
    },{
	XtNdndAnimateCallback, XtCCallback, XtRCallback,
	sizeof(XtPointer), offset(drop_target.animateCallback),
	XtRCallback, (XtPointer)NULL,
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

DropTargetClassRec	dropTargetClassRec = {
	/*
	 * Core class:
	 */
	{
/* superclass           */ (WidgetClass)         &pixmapClassRec,
/* class_name           */                       "DropTarget",
/* widget_size          */                       sizeof(DropTargetRec),
/* class_initialize     */                       NULL,
/* class_part_init   (D)*/                       NULL,
/* class_inited         */                       False,
/* initialize        (D)*/                       Initialize,
/* initialize_hook   (D)*/ (XtArgsProc)          OBSOLETE,
/* realize           (I)*/                       Realize,
/* actions           (U)*/                       NULL,
/* num_actions          */                       0,
/* resources         (D)*/                       resources,
/* num_resources        */                       XtNumber(resources),
/* xrm_class            */                       NULLQUARK,
/* compress_motion      */                       True,
/* compress_exposure    */                       XtExposeCompressSeries,
/* compress_enterleave  */                       True,
/* visible_interest     */                       False,
/* destroy           (U)*/                       NULL,
/* resize            (I)*/                       Resize,
/* expose            (I)*/                       Redisplay,
/* set_values        (D)*/                       SetValues,
/* set_values_hook   (D)*/ (XtArgsFunc)          OBSOLETE,
/* set_values_almost (I)*/                       XtInheritSetValuesAlmost,
/* get_values_hook   (D)*/                       NULL,
/* accept_focus      (I)*/                       XtInheritAcceptFocus,
/* version              */                       XtVersion,
/* callback_private     */ (XtPointer)           0,
/* tm_table          (I)*/                       XtInheritTranslations,
/* query_geometry    (I)*/                       XtInheritQueryGeometry,
/* display_acceler   (I)*/ (XtStringProc)        _XtInherit,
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
/* event_procs          */                       dt_event_procs,
/* num_event_procs      */                       XtNumber(dt_event_procs),
/* version              */                       OlVersion,
/* extension            */ (XtPointer)           0,
/* dyn_data             */ { 0 , 0 },
/* transparent_proc  (I)*/                       _OlDefaultTransparentProc,
	},
	/*
	 * Pixmap class:
	 */
	{
/* compute_pixmap_geometry_proc  (I)*/		XtInheritOlPixmapComputeGeometry,
	},
	/*
	 * DropTarget class:
	 */
	{
/* unused               */                       0
	}
};

WidgetClass dropTargetWidgetClass = (WidgetClass)&dropTargetClassRec;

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
	Boolean recalculate = False;

	/*
	 * get the default pixmap
	 */
	if (PIXMAP_P(new).pixmap == XtUnspecifiedPixmap) {
		OlgGetDropTargetBitmap(XtScreen(new),
			PIXMAP_P(new).pAttrs,
			&(PIXMAP_P(new).pixmap));
		recalculate = True;
	}

	/*
	 * save the normal pixmap
	 */
	DROPTARGET_P(new).normal_pixmap =
		PIXMAP_P(new).pixmap;

	/*
	 * if not recompute_size (resize to size of pixmap)
	 * and no dimensions were specified use the defaults.
	 */
	if ((PIXMAP_P(new).recompute_size == False) &&
	    (CORE_P(request).width == 0 ||
	     CORE_P(request).height == 0)) {
		OlgSizeDropTarget(XtScreen(new),
			PIXMAP_P(new).pAttrs,
			&(CORE_P(new).width),
			&(CORE_P(new).height));

		recalculate = True;
	}

	/*
	 * Compute the widget's size and placement of
	 * the pixmap in the widget.
	 */
	if (recalculate)
		PixmapComputeGeometry(new, True);

	/*
	 * Initial the Drop Site ID
	 */
	DROPTARGET_P(new).dropsite_id =
		(OlDnDDropSiteID)NULL;

} /* Initialize */

/**
 ** Realize()
 **/
static void
Realize OLARGLIST((w, value_mask, attributes))
	OLARG(Widget,			w)
	OLARG(XtValueMask *,		value_mask)
	OLGRA(XSetWindowAttributes *,	attributes)
{
	XtRealizeProc	super_realize;
	OlDnDSiteRect	rect;

	/*
	 * Call super classes realize proc
	 */
	super_realize = dropTargetWidgetClass->core_class.superclass->core_class.realize;

	if (super_realize != (XtRealizeProc)NULL)
		(*super_realize)(w, value_mask, attributes);

	/*
	 * Register the dropsite
	 */
	rect.x = rect.y = 0;
	rect.width = (unsigned int)CORE_P(w).width;
	rect.height = (unsigned int)CORE_P(w).height;

	DROPTARGET_P(w).dropsite_id =
		OlDnDRegisterWidgetDropSite(w,
			PREVIEW_HINTS(w),
			&rect, 1,
			(OlDnDTMNotifyProc)TriggerNotify,
			(OlDnDPMNotifyProc)PreviewNotify,
			True,
			NULL);

} /* Realize */


/**
 ** Resize()
 **/
static void
Resize OLARGLIST((w))
	OLGRA(Widget,	w)
{
	XtWidgetProc	super_resize;

	/*
	 * Call super classes resize proc
	 */
	super_resize = dropTargetWidgetClass->core_class.superclass->core_class.resize;

	if (super_resize != (XtWidgetProc)NULL)
		(*super_resize)(w);

	if (!XtIsRealized(w))
		return;

	/*
	 * Update the Dropsite's Geometry
	 */
	if (DROPTARGET_P(w).dropsite_id) {
		OlDnDSiteRect	rect;

		rect.x = rect.y = 0;
		rect.width = (unsigned int)CORE_P(w).width;
		rect.height = (unsigned int)CORE_P(w).height;

		OlDnDUpdateDropSiteGeometry(
			DROPTARGET_P(w).dropsite_id,
			&rect, 1);
	}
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
	Screen		*screen = XtScreen(w);
	Window		window = XtWindowOfObject(w);
	XtExposeProc	super_expose;

	/*
	 * Draw the Drop Target's Box
	 */
	OlgDrawDropTargetBox(screen, window,
		PIXMAP_P(w).pAttrs, 0, 0,
		CORE_P(w).width, CORE_P(w).height,
		(XtIsSensitive(w) ? 0 : DT_INSENSITIVE));

	/*
	 * If the Drop Target is full and senstive,
	 * call the super class's expose proc to draw
	 * the pixmap.
	 */
	if (DROPTARGET_P(w).full && XtIsSensitive(w)) {
		super_expose = dropTargetWidgetClass->core_class.superclass->core_class.expose;

		if (super_expose != (XtExposeProc)NULL)
			(*super_expose)(w, xevent, region);

		/*
		 * If the Drop Target is busy display
		 * the busy pixmap.  If busy pixmap
		 * exists stipple the entire Drop Target.
		 */
		if (DROPTARGET_P(w).busy &&
		    DROPTARGET_P(w).busy_pixmap ==
		    XtUnspecifiedPixmap)
			OlgStippleBox(screen, window,
				PIXMAP_P(w).pAttrs, 0, 0,
				CORE_P(w).width,
				CORE_P(w).height);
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
	Boolean		redisplay = False;
	Boolean		recalculate = False;

#define	DIFFERENT(F) (((DropTargetWidget)new)->F != ((DropTargetWidget)current)->F)

	if (DIFFERENT(pixmap.pixmap))
		DROPTARGET_P(new).normal_pixmap =
			PIXMAP_P(new).pixmap;

	if (DIFFERENT(drop_target.full))
		redisplay = True;

	if (DROPTARGET_P(new).dropsite_id &&
	    (DIFFERENT(drop_target.preview_hints) ||
	     (XtIsSensitive(new) != XtIsSensitive(current)))) {
		OlDnDChangeDropSitePreviewHints(
			DROPTARGET_P(new).dropsite_id,
			PREVIEW_HINTS(new));

		if (XtIsSensitive(new) !=
		    XtIsSensitive(current))
			redisplay = True;
	}

#undef	DIFFERENT

        return(redisplay);

} /* SetValues */

/**
 ** DragIt()
 **/
static void
DragIt OLARGLIST((w, event, operation))
	OLARG(Widget,			w)
	OLARG(XEvent *,			event)
	OLGRA(OlDnDTriggerOperation,	operation)
{
	Cursor				cursor;
	Window				drop_window;
	Position			x, y;
	OlDnDDragDropInfo		rootinfo;
	XtPointer			closure;
	OlDropTargetCallbackStruct	cbdata;

	/*
	 * Continue only if the user
	 * starts dragging the pointer.
	 */
	if (OlDetermineMouseAction(w, event) != MOUSE_MOVE)
		return;

	/*
	 * Make drop target look busy
	 */
	SetBusy(w, True);

	/*
	 * Change the cursor
	 */
	if (operation == OlDnDTriggerMoveOp) {
		cursor = DROPTARGET_P(w).moveCursor;
	} else {	/* OlDnDTriggerCopyOp */
		cursor = DROPTARGET_P(w).copyCursor;
	}

	DROPTARGET_P(w).dragCursor = cursor;
	OlGrabDragPointer(w, cursor, None);

	if (OlDnDDragAndDrop(w, &drop_window, &x, &y,
		&rootinfo,
		(OlDnDPreviewAnimateCbP)AnimateNotify,
		(XtPointer)operation)) {

		cbdata.reason = OL_REASON_DND_OWNSELECTION;
		cbdata.widget = w;
		cbdata.time = rootinfo.drop_timestamp,

		XtCallCallbackList(w,
			DROPTARGET_P(w).ownSelectionCallback,
			&cbdata);

		/*
		 * If you got the selection
		 * deliver the trigger msg
		 */
		if (DROPTARGET_P(w).selectionAtom &&
		    (XGetSelectionOwner(XtDisplay(w),
		    DROPTARGET_P(w).selectionAtom) ==
		    XtWindow(w)))
			OlDnDDeliverTriggerMessage(w,
				rootinfo.root_window,
				rootinfo.root_x,
				rootinfo.root_y,
				DROPTARGET_P(w).selectionAtom,
				operation,
				rootinfo.drop_timestamp);
	}

	OlUngrabDragPointer(w);

	SetBusy(w, False);

} /* DragIt */

/**
 ** ButtonHandler()
 **/
static void
ButtonHandler OLARGLIST((w, ve))
	OLARG(Widget,		w)
	OLGRA(OlVirtualEvent,	ve)
{
	ve->consumed = False;

	if (DROPTARGET_P(w).full && XtIsSensitive(w)) {
		switch(ve->virtual_name) {
		case OL_SELECT:
			DragIt(w, ve->xevent,
				OlDnDTriggerMoveOp);
			ve->consumed = True;
			break;
		case OL_DUPLICATE:
			DragIt(w, ve->xevent,
				OlDnDTriggerCopyOp);
			ve->consumed = True;
			break;
		default:
			break;
		}
	}

} /* ButtonHandler */


/**
 ** SetBusy()
 **/
static void
SetBusy OLARGLIST((w, state))
	OLARG(Widget,	w)
	OLGRA(Boolean,	state)
{
	/*
	 * if busy set the pixmap to the busy pixmap
	 * else set the pixmap to the normal pixmap.
	 *
	 * if no busy pixmap specified set the pixmap
	 * to the normal pixmap and it will be stippled.
	 */

	if (state) {
		DROPTARGET_P(w).busy = True;
		if (DROPTARGET_P(w).busy_pixmap !=
		    XtUnspecifiedPixmap)
			PIXMAP_P(w).pixmap =
				DROPTARGET_P(w).busy_pixmap;
	} else {
		DROPTARGET_P(w).busy = False;
		PIXMAP_P(w).pixmap =
			DROPTARGET_P(w).normal_pixmap;
	}

	Redisplay(w, (XEvent *)NULL, (Region)NULL);

} /* SetBusy */

/**
 ** PreviewNotify()
 **/
static Boolean
PreviewNotify OLARGLIST((widget, window, root_x,
	root_y, detail, time, dropsiteid, forwarded,
	closure))

	OLARG(Widget,		widget)
	OLARG(Window,		window)
	OLARG(Position,		root_x)
	OLARG(Position,		root_y)
	OLARG(int,		detail)
	OLARG(Time,		time)
	OLARG(OlDnDDropSiteID,	dropsiteid)
	OLARG(Boolean,		forwarded)
	OLGRA(XtPointer,	closure)
{
	OlDropTargetCallbackStruct cbdata;

	cbdata.reason = OL_REASON_DND_PREVIEW;
	cbdata.widget = widget;
	cbdata.window = window;
	cbdata.root_x = root_x;
	cbdata.root_y = root_y;
	cbdata.eventcode = detail;
	cbdata.time = time;
	cbdata.dropsiteid = dropsiteid;
	cbdata.forwarded = forwarded;

	XtCallCallbackList(widget,
		DROPTARGET_P(widget).previewCallback,
		&cbdata);

	return(True);
} /* PreviewNotify */

/**
 ** TriggerNotify()
 **/
static void
TriggerNotify OLARGLIST((widget, window, root_x,
	root_y, selection, time, dropsiteid,
	operation, send_done, forwarded, closure))

	OLARG(Widget,			widget)
	OLARG(Window,			window)
	OLARG(Position,			root_x)
	OLARG(Position,			root_y)
	OLARG(Atom,			selection)
	OLARG(Time,			time)
	OLARG(OlDnDDropSiteID,		dropsiteid)
	OLARG(OlDnDTriggerOperation,	operation)
	OLARG(Boolean,			send_done)
	OLARG(Boolean,			forwarded)
	OLGRA(XtPointer,		closure)
	
{
	OlDropTargetCallbackStruct cbdata;

	cbdata.reason = OL_REASON_DND_TRIGGER;
	cbdata.widget = widget;
	cbdata.window = window;
	cbdata.root_x = root_x;
	cbdata.root_y = root_y;
	cbdata.selection = selection;
	cbdata.time = time;
	cbdata.dropsiteid = dropsiteid;
	cbdata.operation = operation;
	cbdata.send_done = send_done;
	cbdata.forwarded = forwarded;

	XtCallCallbackList(widget,
		DROPTARGET_P(widget).triggerCallback,
		&cbdata);

} /* TriggerNotify */

/**
 ** AnimateNotify()
 **/
static void
AnimateNotify OLARGLIST((widget, eventcode,
	time, insensitivity, closure))

	OLARG(Widget,		widget)
	OLARG(int,		eventcode)
	OLARG(Time,		time)
	OLARG(Boolean,		insensitivity)
	OLGRA(XtPointer,	closure)
	
{
	OlDropTargetCallbackStruct cbdata;
	Cursor cursor;

	cbdata.reason = OL_REASON_DND_ANIMATE;
	cbdata.widget = widget;
	cbdata.eventcode = eventcode;
	cbdata.time = time;
	cbdata.operation = (OlDnDTriggerOperation)closure;
	cbdata.sensitivity = (insensitivity ? False : True);

	/*
	 * If you enter a drop site which is sensitive
	 * change the cursor to an accept cursor.
	 *
	 * If you enter a drop site which is insensitive
	 * change the cursor to reject cursor.
	 */
	if (eventcode == EnterNotify) {
		cursor = (insensitivity ?
			DROPTARGET_P(widget).rejectCursor :
			DROPTARGET_P(widget).acceptCursor);
	} else if (eventcode == LeaveNotify)
		cursor = DROPTARGET_P(widget).dragCursor;

	if (cursor)
		OlChangeGrabbedDragCursor(widget, cursor);

	XtCallCallbackList(widget,
		DROPTARGET_P(widget).animateCallback,
		&cbdata);

} /* AnimateNotify */

/**
 ** _SetDefaultMoveCursor()
 **/
static void
_SetDefaultMoveCursor OLARGLIST((widget, closure, value))
	OLARG(Widget,		widget)
	OLARG(int,		closure)
	OLGRA(XrmValue *,	value)
{
	static	Cursor	cursor;

	cursor = OlGetMoveCursor(widget);

	value->addr = (caddr_t) &cursor;

} /* _SetDefaultMoveCursor */

/**
 ** _SetDefaultCopyCursor()
 **/
static void
_SetDefaultCopyCursor OLARGLIST((widget, closure, value))
	OLARG(Widget,		widget)
	OLARG(int,		closure)
	OLGRA(XrmValue *,	value)
{
	static	Cursor	cursor;

	cursor = OlGetDuplicateCursor(widget);

	value->addr = (caddr_t) &cursor;

} /* _SetDefaultCopyCursor */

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
