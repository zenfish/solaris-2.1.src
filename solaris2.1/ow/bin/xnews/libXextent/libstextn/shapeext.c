#ident "@(#)shapeext.c	1.15 92/05/11 LIBXEXTENT MIT"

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
* shapeext.c - implements the SHAPE extension to the X11/NeWS server.
*/

/************************************************************
Copyright 1989 by The Massachusetts Institute of Technology

Permission to use, copy, modify, and distribute this
software and its documentation for any purpose and without
fee is hereby granted, provided that the above copyright
no- tice appear in all copies and that both that copyright
no- tice and this permission notice appear in supporting
docu- mentation, and that the name of MIT not be used in
advertising or publicity pertaining to distribution of the
software without specific prior written permission.
M.I.T. makes no representation about the suitability of
this software for any purpose. It is provided "as is"
without any express or implied warranty.

MIT DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FIT-
NESS FOR A PARTICULAR PURPOSE. IN NO EVENT SHALL MIT BE LI-
ABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR
OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH
THE USE OR PERFORMANCE OF THIS SOFTWARE.

********************************************************/

/* $XConsortium: shape.c,v 5.11 90/01/23 10:49:17 rws Exp $ */

#include <stdio.h>

#define NEED_REPLIES
#define NEED_EVENTS

#include <X11/X.h>
#include <X11/Xproto.h>

#include <Xext/Xr4compat.h>	/* eliminate later. */

#include <X11server/misc.h>
#include <X11server/windowstr.h>
#include <X11server/extnsionst.h>
#include <X11server/gcstruct.h>
#include <X11server/dixutil.h>
#include <cscript/cs_canvas.h>
#include <nucleus/time.h>

#define _SHAPE_SERVER_

#include <Xext/shapestr.h>

extern void (*EventSwapVector[]) ();

static int  ShapeFreeClient(), ShapeFreeEvents();
static void SendShapeNotify();

static unsigned char ShapeReqCode = 0;
static int  ShapeEventBase = 0;
static RESTYPE ClientType,
            EventType;		/* resource types for event masks */

/*
 * each window has a list of clients requesting
 * ShapeNotify events.	Each client has a resource
 * for each window it selects ShapeNotify input for,
 * this resource is used to delete the ShapeNotifyRec
 * entry from the per-window queue.
 */

typedef struct _ShapeEvent *ShapeEventPtr;

typedef struct _ShapeEvent {
    ShapeEventPtr next;
    ClientPtr   client;
    REF         window;
    XID         clientResource;
}           ShapeEventRec;

#ifdef DEBUG

static int  shapedebug = 0;

static char *shapedispatchname[] = {
    "QueryVersion ",
    "Rectangles   ",
    "Mask         ",
    "Combine      ",
    "Offset       ",
    "QueryExtents ",
    "SelectInput  ",
    "InputSelected",
    "GetRectangles"
};

static char *shapeopname[] = {
    "Set",
    "Union",
    "Intersect",
    "Subtract",
    "Invert"
};

static char *kindname[] = {
    "Bounding",
    "Clip"
};

#endif				/* DEBUG */

/****************
 * ShapeExtensionInit
 *
 * Called from InitExtensions in main() or from QueryExtension() if the
 * extension is dynamically loaded.
 *
 ****************/
void
ShapeExtensionInit()
{
    ExtensionEntry *extEntry,
               *AddExtension();
    static int  ProcShapeDispatch(),
                SProcShapeDispatch();
    static void ShapeResetProc(),
                SShapeNotifyEvent();

    ClientType = CreateNewResourceType(ShapeFreeClient);
    EventType = CreateNewResourceType(ShapeFreeEvents);
    if (ClientType && EventType &&
	    (extEntry = AddExtension(SHAPENAME, ShapeNumberEvents, 0,
				     ProcShapeDispatch, SProcShapeDispatch,
				     ShapeResetProc, StandardMinorOpcode))) {
	ShapeReqCode = (unsigned char) extEntry->base;
	ShapeEventBase = extEntry->eventBase;
	EventSwapVector[ShapeEventBase] = SShapeNotifyEvent;
    }
}

/*ARGSUSED*/
static void
ShapeResetProc(extEntry)
    ExtensionEntry *extEntry;
{
}

/******
 *
 * SetShape
 *    The window's shapes has changed.  Recompute effective
 *    regions and send appropriate exposure events
 */

static void
SetShape(pWin)
    REF         pWin;
{
    XNCANVAS    cv;
    int bw;

    if (cs_isroot(pWin))	/* if this is a root window, can't be resized */
	return;

    cv = xncv_ref(pWin);
    bw = cv_xstuff(cv)->borderWidth;
    xcs_shapecanvas(cv,
    canvas_get_x(cv), canvas_get_y(cv),
    canvas_get_width(cv) - 2*bw, canvas_get_height(cv) - 2*bw, bw, bw);
		    
}

static
RegionOperate(client, pWin, kind, destRgnp, srcRgn, op, xoff, yoff, create)
    ClientPtr   client;
    REF         pWin;
    int         kind;
    SHAPE      *destRgnp;
    SHAPE       srcRgn;
    int         op;
    int         xoff,
                yoff;
    SHAPE     (*create)();		/* creates a reasonable *destRgnp */
{
    RCANVAS     cv = rcv_ref(pWin);

#ifdef DEBUG
    if (shapedebug)
	Printf(" %s %s (%d,%d)\n", shapeopname[op], kindname[kind], xoff, yoff);
#endif				/* DEBUG */

    if (cv_isroot(cv)) {
	if (srcRgn)
	    Destroy_Shape(srcRgn);
	return Success;
    }
    if (srcRgn && (xoff || yoff))
	Translate_Shape(srcRgn, xoff, yoff);

    switch (op) {
    case ShapeSet:
	if (*destRgnp)
	    Destroy_Shape(*destRgnp);
	*destRgnp = srcRgn;
	srcRgn = 0;
	break;
    case ShapeUnion:
	if (*destRgnp)
	    Union_Shape(*destRgnp, srcRgn, *destRgnp);
	break;
    case ShapeIntersect:
	if (*destRgnp)
	    Intersect_Shape(*destRgnp, srcRgn, *destRgnp);
	else {
	    *destRgnp = srcRgn;
	    srcRgn = 0;
	}
	break;
    case ShapeSubtract:
	if (!*destRgnp)
	    *destRgnp = (*create) (pWin);
	Differ_Shape(*destRgnp, srcRgn, *destRgnp);
	break;
    case ShapeInvert:
	if (!*destRgnp)
	    *destRgnp = Create_Shape(SHAPE_GENERIC, 0);
	else
	    Differ_Shape(srcRgn, *destRgnp, *destRgnp);
	break;
    default:
	client->errorValue = op;
	return BadValue;
    }
    if (srcRgn)
	Destroy_Shape(srcRgn);
    SetShape(pWin);
    SendShapeNotify(pWin, kind);
    return Success;
}

static      SHAPE
CreateBoundingShape(pWin)
    REF         pWin;
{
    return Box_Shape(Create_Shape(SHAPE_GENERIC, 0),
    0, 0, cs_width(pWin), cs_height(pWin));
}

static      SHAPE
CreateClipShape(pWin)
    REF         pWin;
{
    int         bw = xcs_borderwidth(pWin);

    return Box_Shape(Create_Shape(SHAPE_GENERIC, 0),
    bw, bw, cs_width(pWin) - 2*bw, cs_height(pWin) - 2*bw);
}

static int
ProcShapeQueryVersion(client)
    register ClientPtr client;
{
    REQUEST(xShapeQueryVersionReq);
    xShapeQueryVersionReply rep;
    register int n;

    REQUEST_SIZE_MATCH(xShapeQueryVersionReq);
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.majorVersion = SHAPE_MAJOR_VERSION;
    rep.minorVersion = SHAPE_MINOR_VERSION;
    if (client->swapped) {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
	swaps(&rep.majorVersion, n);
	swaps(&rep.minorVersion, n);
    }
#ifdef DEBUG
    if (shapedebug)
	Printf(" %d.%d\n", rep.majorVersion, rep.minorVersion);
#endif				/* DEBUG */
    WriteToClient(client, sizeof(xShapeQueryVersionReply), (char *) &rep);
    return (client->noClientException);
}

/*****************
 * ProcShapeRectangles
 *
 *****************/

extern SHAPE xcs_rectstoshape();

static int
ProcShapeRectangles(client)
    register ClientPtr client;
{
    REF         pWin;
    REQUEST(xShapeRectanglesReq);
    xRectangle *prects;
    int         nrects;
    SHAPE       srcRgn;
    SHAPE      *destRgn;
    SHAPE(*createDefault) ();
    int         destBounding;
    int 	bw = 0;

    REQUEST_AT_LEAST_SIZE(xShapeRectanglesReq);
    pWin = LookupWindow(stuff->dest, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    switch (stuff->destKind) {
    case ShapeBounding:
	destBounding = 1;
	createDefault = CreateBoundingShape;
	break;
    case ShapeClip:
	destBounding = 0;
	createDefault = CreateClipShape;
	break;
    default:
	client->errorValue = stuff->destKind;
	return BadValue;
    }
    if ((stuff->ordering != Unsorted) && (stuff->ordering != YSorted) &&
	    (stuff->ordering != YXSorted) && (stuff->ordering != YXBanded)) {
	client->errorValue = stuff->ordering;
	return BadValue;
    }
    nrects = ((stuff->length << 2) - sizeof(xShapeRectanglesReq));
    if (nrects & 4)
	return BadLength;
    nrects >>= 3;
    prects = (xRectangle *) & stuff[1];

    if (!(srcRgn = xcs_rectstoshape(prects, nrects, stuff->ordering)))
	return BadAlloc;

    if (!xcs_optional(pWin))
	MakeWindowOptional(pWin);

    bw = xcs_borderwidth(pWin);

    if (bw)
	Translate_Shape(srcRgn, bw, bw);

    destRgn = (destBounding)
	? &xcs_boundingshape(pWin)
	: &xcs_clipshape(pWin);

    return RegionOperate(client, pWin, (int) stuff->destKind,
			 destRgn, srcRgn, (int) stuff->op,
			 stuff->xOff, stuff->yOff, createDefault);
}

/**************
 * ProcShapeMask
 **************/

static int
ProcShapeMask(client)
    register ClientPtr client;
{
    REF         pWin;
    SCREENINFO  pScreen;
    REQUEST(xShapeMaskReq);
    SHAPE       srcRgn;
    SHAPE      *destRgn;
    REF         pPixmap;
    SHAPE(*createDefault) ();
    int         destBounding;
    RASTER      ras;
    extern SHAPE sh_Mask_Shape();
    int 	bw = 0;

    REQUEST_SIZE_MATCH(xShapeMaskReq);
    pWin = LookupWindow(stuff->dest, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    switch (stuff->destKind) {
    case ShapeBounding:
	destBounding = 1;
	createDefault = CreateBoundingShape;
	break;
    case ShapeClip:
	destBounding = 0;
	createDefault = CreateClipShape;
	break;
    default:
	client->errorValue = stuff->destKind;
	return BadValue;
    }

    pScreen = cs_screeninfo(pWin);

    if (stuff->src == None)
	srcRgn = NULL;
    else {
	pPixmap = REFLookupIDByType(stuff->src, RT_PIXMAP);
	if (is_ref_zero(pPixmap))
	    return BadPixmap;
	if (cs_screeninfo(pPixmap) != pScreen)
	    return BadMatch;
	ras = canvas_get_retainedpart(ocv_ref(pPixmap));
	if (Get_Raster(ras, RAS_DEPTH) != 1)
	    return BadMatch;
	srcRgn = sh_Mask_Shape(
			       Get_Raster(ras, RAS_DATA),
			       Get_Raster(ras, RAS_WIDTH),
			       Get_Raster(ras, RAS_HEIGHT),
			       Get_Raster(ras, RAS_LINEBYTES),
			       Get_Raster(ras, RAS_DEPTH),
			       0);
    }

    if (!xcs_optional(pWin))
	MakeWindowOptional(pWin);

    destRgn = (destBounding)
	? &xcs_boundingshape(pWin)
	: &xcs_clipshape(pWin);

    bw = xcs_borderwidth(pWin);

    if (bw && (srcRgn != NULL))
	Translate_Shape(srcRgn, bw, bw);

    return RegionOperate(client, pWin, (int) stuff->destKind,
			 destRgn, srcRgn, (int) stuff->op,
			 stuff->xOff, stuff->yOff, createDefault);
}

/************
 * ProcShapeCombine
 ************/

static int
ProcShapeCombine(client)
    register ClientPtr client;
{
    REF         pSrcWin;
    REF         pDestWin;

    REQUEST(xShapeCombineReq);
    SHAPE       srcRgn;
    SHAPE	*destRgn;
    SHAPE	(*createSrc)();
    SHAPE	(*createDefault)();
    int         destBounding, deltabw = 0;


    REQUEST_SIZE_MATCH(xShapeCombineReq);

    pDestWin = LookupWindow(stuff->dest, client);
    if (is_ref_zero(pDestWin))
	return BadWindow;

    if (!xcs_optional(pDestWin))
	MakeWindowOptional(pDestWin);

    switch (stuff->destKind) {
    case ShapeBounding:
	destBounding = 1;
	createDefault = CreateBoundingShape;
	break;
    case ShapeClip:
	destBounding = 0;
	createDefault = CreateClipShape;
	break;
    default:
	client->errorValue = stuff->destKind;
	return BadValue;
    }

   /*
    * Get the SHAPE from the source window.
    */

    pSrcWin = LookupWindow(stuff->src, client);
    if (is_ref_zero(pSrcWin))
	return BadWindow;
    else {
	XNCANVAS    srccv = xncv_ref(pSrcWin);

	deltabw = xcs_borderwidth(pDestWin)-xcs_borderwidth(pSrcWin);

	if (canvas_get_screeninfo(srccv) != cs_screeninfo(pDestWin))
	    return BadMatch;

	switch (stuff->srcKind) {
	  case ShapeBounding:
	    createSrc = CreateBoundingShape;
	    if (cv_optional(srccv))
		srcRgn = cv_boundingshape(srccv);
	    else
		srcRgn = canvas_get_outerclip(srccv);
	    break;
	  case ShapeClip:
	    createSrc = CreateClipShape;
	    if (cv_optional(srccv))
		srcRgn = cv_clipshape(srccv);
	    else
		srcRgn = canvas_get_innerclip(srccv);
	    break;
	  default:
	    client->errorValue = stuff->srcKind;
	    return BadValue;
	}
    }


    if (srcRgn)
        srcRgn = Copy_Shape(srcRgn, NULL, 0, 0);
    else
        srcRgn = (*createSrc)(pSrcWin);

    if (srcRgn == NULL)
	return BadAlloc;

    if (deltabw)
        Translate_Shape(srcRgn, deltabw, deltabw);

    destRgn = (destBounding)?
    &xcs_boundingshape(pDestWin):&xcs_clipshape(pDestWin);

    return RegionOperate(client, pDestWin,
    (int)stuff->destKind, destRgn, srcRgn, (int)stuff->op,
    stuff->xOff, stuff->yOff, createDefault);
}

/*************
 * ProcShapeOffset
 *************/

static int
ProcShapeOffset(client)
    register ClientPtr client;
{
    REF         pWin;		/* window to operate on */
    SHAPE       srcRgn;		/* SHAPE object to move */
    REQUEST(xShapeOffsetReq);

    REQUEST_SIZE_MATCH(xShapeOffsetReq);

    pWin = LookupWindow(stuff->dest, client);
    if (is_ref_zero(pWin))
	return BadWindow;

    if (! xcs_optional(pWin))
	return BadWindow;

    switch (stuff->destKind) {
    case ShapeBounding:
	srcRgn = xcs_boundingshape(pWin);
	break;
    case ShapeClip:
	srcRgn = xcs_clipshape(pWin);
	break;
    default:
	client->errorValue = stuff->destKind;
	return BadValue;
    }
    if (srcRgn) {
	Translate_Shape(srcRgn, stuff->xOff, stuff->yOff);
	SetShape(pWin);
    }
#ifdef DEBUG
    if (shapedebug)
	Printf(" %s (%d,%d)\n",
		kindname[stuff->destKind], stuff->xOff, stuff->yOff);
#endif				/* DEBUG */
    SendShapeNotify(pWin, (int) stuff->destKind);
    return Success;
}

static int
ProcShapeQueryExtents(client)
    register ClientPtr client;
{
    REQUEST(xShapeQueryExtentsReq);
    REF         pWin;
    xShapeQueryExtentsReply rep;
    register int n;
    SHAPE       innerclip;
    SHAPE       outerclip;
    int         bw;

    REQUEST_SIZE_MATCH(xShapeQueryExtentsReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;

    if (xcs_optional(pWin)) {
	innerclip = xcs_clipshape(pWin);
	outerclip = xcs_boundingshape(pWin);
    } else {
	innerclip = NULL;
	outerclip = NULL;
    }

    bw = xcs_borderwidth(pWin);

    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.boundingShaped = (outerclip != (SHAPE) 0);
    rep.clipShaped = (innerclip != (SHAPE) 0);

    if (outerclip) {
	rep.xBoundingShape = outerclip->SHAPE_XMIN;
	rep.yBoundingShape = outerclip->SHAPE_YMIN;
	rep.widthBoundingShape = outerclip->SHAPE_XMAX - outerclip->SHAPE_XMIN;
	rep.heightBoundingShape = outerclip->SHAPE_YMAX - outerclip->SHAPE_YMIN;
    } else {
	rep.xBoundingShape = -bw;
	rep.yBoundingShape = -bw;
	rep.widthBoundingShape = cs_width(pWin) + bw;
	rep.heightBoundingShape = cs_height(pWin) + bw;
    }

    if (innerclip) {
	rep.xClipShape = innerclip->SHAPE_XMIN;
	rep.yClipShape = innerclip->SHAPE_YMIN;
	rep.widthClipShape = innerclip->SHAPE_XMAX - innerclip->SHAPE_XMIN;
	rep.heightClipShape = innerclip->SHAPE_YMAX - innerclip->SHAPE_YMIN;
    } else {
	rep.xClipShape = 0;
	rep.yClipShape = 0;
	rep.widthClipShape = cs_width(pWin);
	rep.heightClipShape = cs_height(pWin);
    }
    if (client->swapped) {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
	swaps(&rep.xBoundingShape, n);
	swaps(&rep.yBoundingShape, n);
	swaps(&rep.widthBoundingShape, n);
	swaps(&rep.heightBoundingShape, n);
	swaps(&rep.xClipShape, n);
	swaps(&rep.yClipShape, n);
	swaps(&rep.widthClipShape, n);
	swaps(&rep.heightClipShape, n);
    }
#ifdef DEBUG
    if (shapedebug)
	Printf(" bounding (%d,%d %d,%d) clip (%d,%d %d,%d)\n",
		rep.xBoundingShape, rep.yBoundingShape,
		rep.widthBoundingShape, rep.heightBoundingShape,
		rep.xClipShape, rep.yClipShape,
		rep.widthClipShape, rep.heightClipShape);

#endif				/* DEBUG */
    WriteToClient(client, sizeof(xShapeQueryExtentsReply), (char *) &rep);
    return (client->noClientException);
}


/*ARGSUSED*/
static int
ShapeFreeClient(data, id)
    pointer     data;
    XID         id;
{
    ShapeEventPtr pShapeEvent;
    REF         pWin;
    ShapeEventPtr *pHead,
                pCur,
                pPrev;

    pShapeEvent = (ShapeEventPtr) data;
    pWin = pShapeEvent->window;
    pHead = (ShapeEventPtr *) LookupIDByType(xcs_wid(pWin), EventType);
    if (pHead) {
	pPrev = 0;
	for (pCur = *pHead; pCur && pCur != pShapeEvent; pCur = pCur->next)
	    pPrev = pCur;
	if (pPrev)
	    pPrev->next = pShapeEvent->next;
	else
	    *pHead = pShapeEvent->next;
    }
    xfree((pointer) pShapeEvent);
}

/*ARGSUSED*/
static int
ShapeFreeEvents(data, id)
    pointer     data;
    XID         id;
{
    ShapeEventPtr *pHead,
                pCur,
                pNext;

    pHead = (ShapeEventPtr *) data;
    for (pCur = *pHead; pCur; pCur = pNext) {
	pNext = pCur->next;
	FreeResource(pCur->clientResource, ClientType);
	xfree((pointer) pCur);
    }
    xfree((pointer) pHead);
}

static int
ProcShapeSelectInput(client)
    register ClientPtr client;
{
    REQUEST(xShapeSelectInputReq);
    REF         pWin;
    ShapeEventPtr pShapeEvent,
                pNewShapeEvent,
               *pHead;
    XID         clientResource;

    REQUEST_SIZE_MATCH(xShapeSelectInputReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    pHead = (ShapeEventPtr *) LookupIDByType(xcs_wid(pWin), EventType);


#ifdef DEBUG
    if (shapedebug)
	Printf(" %s\n", (stuff->enable == xTrue) ? "True" : "False");
#endif				/* DEBUG */

    switch (stuff->enable) {
    case xTrue:
	if (pHead) {

	    /* check for existing entry. */
	    for (pShapeEvent = *pHead;
		    pShapeEvent;
		    pShapeEvent = pShapeEvent->next) {
		if (pShapeEvent->client == client)
		    return Success;
	    }
	}
	/* build the entry */
	pNewShapeEvent = (ShapeEventPtr)
	    xalloc(sizeof(ShapeEventRec));
	if (!pNewShapeEvent)
	    return BadAlloc;
	pNewShapeEvent->next = 0;
	pNewShapeEvent->client = client;
	pNewShapeEvent->window = pWin;
	/*
	 * add a resource that will be deleted when the client goes away
	 */
	clientResource = FakeClientID(client->index);
	pNewShapeEvent->clientResource = clientResource;
	if (!AddResource(clientResource, ClientType, (pointer) pNewShapeEvent)) {
	    xfree(pNewShapeEvent);
	    return BadAlloc;
	}
	/*
	 * create a resource to contain a pointer to the list of clients
	 * selecting input.	This must be indirect as the list may be
	 * arbitrarily rearranged which cannot be done through the resource
	 * database.
	 */
	if (!pHead) {
	    pHead = (ShapeEventPtr *) xalloc(sizeof(ShapeEventPtr));
	    if (!pHead ||
		    !AddResource(xcs_wid(pWin), EventType, (pointer) pHead)) {
		FreeResource(clientResource, ClientType);
		xfree(pHead);
		xfree(pNewShapeEvent);
		return BadAlloc;
	    }
	    *pHead = 0;
	}
	pNewShapeEvent->next = *pHead;
	*pHead = pNewShapeEvent;
	break;
    case xFalse:
	/* delete the interest */
	if (pHead) {
	    pNewShapeEvent = 0;
	    for (pShapeEvent = *pHead; pShapeEvent; pShapeEvent = pShapeEvent->next) {
		if (pShapeEvent->client == client)
		    break;
		pNewShapeEvent = 0;
	    }
	    if (pShapeEvent) {
		FreeResource(pShapeEvent->clientResource, ClientType);
		if (pNewShapeEvent)
		    pNewShapeEvent->next = pShapeEvent->next;
		else
		    *pHead = pShapeEvent->next;
		xfree(pShapeEvent);
	    }
	}
	break;
    default:
	client->errorValue = stuff->enable;
	return BadValue;
    }
    return Success;
}

/*
 * deliver the event
 */

static void
SendShapeNotify(pWin, which)
    REF         pWin;
    int         which;
{
    ShapeEventPtr *pHead,
                pShapeEvent;
    ClientPtr   client;
    xShapeNotifyEvent se;
    BoxRec      extents;
    SHAPE       region;
    BYTE        shaped;
    int         bw;

    pHead = (ShapeEventPtr *) LookupIDByType(xcs_wid(pWin), EventType);
    if (!pHead)
	return;
    bw = xcs_borderwidth(pWin);
    if (which == ShapeBounding) {
	region = xcs_boundingshape(pWin);
	if (region) {
	    extents.x1 = region->SHAPE_XMIN;
	    extents.y1 = region->SHAPE_YMIN;
	    extents.x2 = region->SHAPE_XMAX;
	    extents.y2 = region->SHAPE_YMAX;
	    shaped = xTrue;
	} else {
	    extents.x1 = -bw;
	    extents.y1 = -bw;
	    extents.x2 = cs_width(pWin) + bw;
	    extents.y2 = cs_height(pWin) + bw;
	    shaped = xFalse;
	}
    } else {
	region = xcs_clipshape(pWin);
	if (region) {
	    extents.x1 = region->SHAPE_XMIN;
	    extents.y1 = region->SHAPE_YMIN;
	    extents.x2 = region->SHAPE_XMAX;
	    extents.y2 = region->SHAPE_YMAX;
	    shaped = xTrue;
	} else {
	    extents.x1 = 0;
	    extents.y1 = 0;
	    extents.x2 = cs_width(pWin);
	    extents.y2 = cs_height(pWin);
	    shaped = xFalse;
	}
    }
    for (pShapeEvent = *pHead; pShapeEvent; pShapeEvent = pShapeEvent->next) {
	client = pShapeEvent->client;
	if (client == serverClient /* || client->clientGone */ )
	    continue;
	se.type = ShapeNotify + ShapeEventBase;
	se.kind = which;
	se.window = xcs_wid(pWin);
	se.sequenceNumber = client->sequence;
	se.x = extents.x1;
	se.y = extents.y1;
	se.width = extents.x2 - extents.x1;
	se.height = extents.y2 - extents.y1;
	se.time = TSTOMILLI(currentTime);
	se.shaped = shaped;
	WriteEventsToClient(client, 1, (xEvent *) & se);
    }
}

static int
ProcShapeInputSelected(client)
    register ClientPtr client;
{
    REQUEST(xShapeInputSelectedReq);
    REF         pWin;
    ShapeEventPtr pShapeEvent,
               *pHead;
    int         enabled;
    xShapeInputSelectedReply rep;
    register int n;

    REQUEST_SIZE_MATCH(xShapeSelectInputReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    pHead = (ShapeEventPtr *) LookupIDByType(xcs_wid(pWin), EventType);
    enabled = xFalse;
    if (pHead) {
	for (pShapeEvent = *pHead;
		pShapeEvent;
		pShapeEvent = pShapeEvent->next) {
	    if (pShapeEvent->client == client) {
		enabled = xTrue;
		break;
	    }
	}
    }
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.enabled = enabled;
    if (client->swapped) {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
    }
    WriteToClient(client, sizeof(xShapeInputSelectedReply), (char *) &rep);
    return (client->noClientException);
}

static int
ProcShapeGetRectangles(client)
    register ClientPtr client;
{
    REQUEST(xShapeGetRectanglesReq);
    REF         pWin;
    xShapeGetRectanglesReply rep;
    xRectangle *rects;
    int         nrects;
    SHAPE       region;
    register int n;
    int         bw;

    REQUEST_SIZE_MATCH(xShapeGetRectanglesReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    bw = xcs_borderwidth(pWin);

    if (! xcs_optional(pWin))	/* it's not specified, but we could do the right thing */
	return BadWindow;	/* and return the default */

    switch (stuff->kind) {
    case ShapeBounding:
	region = xcs_boundingshape(pWin);
	break;
    case ShapeClip:
	region = xcs_clipshape(pWin);
	break;
    default:
	client->errorValue = stuff->kind;
	return BadValue;
    }
    if (!region) {
	nrects = 1;
	rects = (xRectangle *) ALLOCATE_LOCAL(sizeof(xRectangle));
	if (!rects)
	    return BadAlloc;
	switch (stuff->kind) {
	case ShapeBounding:
	    rects->x = -bw;
	    rects->y = -bw;
	    rects->width = cs_width(pWin) + bw;
	    rects->height = cs_height(pWin) + bw;
	    break;
	case ShapeClip:
	    rects->x = 0;
	    rects->y = 0;
	    rects->width = cs_width(pWin);
	    rects->height = cs_height(pWin);
	    break;
	}
    } else {
	nrects = (int) Get_Shape(region, SHAPE_SIZE) / 2;
	rects = (xRectangle *) ALLOCATE_LOCAL(nrects * sizeof(xRectangle));
	if (!rects && nrects)
	    return BadAlloc;
	nrects = (int) Read_Shape(region, rects, nrects);
	if (!nrects)
	    nrects = 1;
    }
    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = (nrects * sizeof(xRectangle)) >> 2;
    rep.ordering = YXBanded;
    rep.nrects = nrects;
    if (client->swapped) {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
	swapl(&rep.nrects, n);
	SwapShorts((short *) rects, (unsigned long) nrects * 4);
    }
    WriteToClient(client, sizeof(rep), (char *) &rep);
    WriteToClient(client, nrects * sizeof(xRectangle), (char *) rects);
    DEALLOCATE_LOCAL(rects);
    return client->noClientException;
}

void
ConfineToShapedCanvas(cv, px, py)
    REF cv;
    short *px, *py;
{
    SHAPE outerclip;
    int x = *px, y = *py;
    int incx = 1, incy = 1;
    int xpos, ypos;
    BoxRec box;

    outerclip = xcs_boundingshape(cv);

    if (outerclip == NULL)
	return;

    cs_abscanvaslocation(cv, &xpos, &ypos);

    x -= xpos;
    y -= ypos;

    if (! PointIn_Shape(outerclip, x, y)) {
	box.x1 = outerclip->SHAPE_XMIN;
	box.y1 = outerclip->SHAPE_YMIN;
	box.x2 = outerclip->SHAPE_XMAX;
	box.y2 = outerclip->SHAPE_YMAX;

	do {
	    x += incx;
	    if (x >= box.x2) {
		incx = -1;
		x = box.x2-1;
	    } else if (x < box.x1) {
		incx = 1;
		x = box.x1;
	    } else
		incx = 0;

	    y += incy;
	    if (y >= box.y2) {
		incy = -1;
		y = box.y2 - 1;
	    } else if (y < box.y1) {
		incy = 1;
		y = box.y1;
	    }
	} while (! PointIn_Shape(outerclip, x, y));

	*px = xpos + x;
	*py = ypos + y;
    }
}

int
isshapedcanvas(cv)
    REF cv;
{
    if (xcs_x(cv) && xcs_optional(cv) &&
	(xcs_boundingshape(cv) || xcs_clipshape(cv)))
        return(1);
    else
        return(0);
}

static int
ProcShapeDispatch(client)
    register ClientPtr client;
{
    REQUEST(xReq);
#ifdef DEBUG
    if (shapedebug)
	Printf("%s ", shapedispatchname[stuff->data]);
#endif				/* DEBUG */
    switch (stuff->data) {
    case X_ShapeQueryVersion:
	return ProcShapeQueryVersion(client);
    case X_ShapeRectangles:
	return ProcShapeRectangles(client);
    case X_ShapeMask:
	return ProcShapeMask(client);
    case X_ShapeCombine:
	return ProcShapeCombine(client);
    case X_ShapeOffset:
	return ProcShapeOffset(client);
    case X_ShapeQueryExtents:
	return ProcShapeQueryExtents(client);
    case X_ShapeSelectInput:
	return ProcShapeSelectInput(client);
    case X_ShapeInputSelected:
	return ProcShapeInputSelected(client);
    case X_ShapeGetRectangles:
	return ProcShapeGetRectangles(client);
    default:
	return BadRequest;
    }
}

static void
SShapeNotifyEvent(from, to)
    xShapeNotifyEvent *from,
               *to;
{
    to->type = from->type;
    to->kind = from->kind;
    cpswapl(from->window, to->window);
    cpswaps(from->sequenceNumber, to->sequenceNumber);
    cpswaps(from->x, to->x);
    cpswaps(from->y, to->y);
    cpswaps(from->width, to->width);
    cpswaps(from->height, to->height);
    cpswapl(from->time, to->time);
    to->shaped = from->shaped;
}

static int
SProcShapeQueryVersion(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xShapeQueryVersionReq);

    swaps(&stuff->length, n);
    return ProcShapeQueryVersion(client);
}

static int
SProcShapeRectangles(client)
    register ClientPtr client;
{
    register char n;
    REQUEST(xShapeRectanglesReq);

    swaps(&stuff->length, n);
    swapl(&stuff->dest, n);
    swaps(&stuff->xOff, n);
    swaps(&stuff->yOff, n);
    SwapRestS(stuff);
    return ProcShapeRectangles(client);
}

static int
SProcShapeMask(client)
    register ClientPtr client;
{
    register char n;
    REQUEST(xShapeMaskReq);

    swaps(&stuff->length, n);
    swapl(&stuff->dest, n);
    swaps(&stuff->xOff, n);
    swaps(&stuff->yOff, n);
    swapl(&stuff->src, n);
    return ProcShapeMask(client);
}

static int
SProcShapeCombine(client)
    register ClientPtr client;
{
    register char n;
    REQUEST(xShapeCombineReq);

    swaps(&stuff->length, n);
    swapl(&stuff->dest, n);
    swaps(&stuff->xOff, n);
    swaps(&stuff->yOff, n);
    swapl(&stuff->src, n);
    return ProcShapeCombine(client);
}

static int
SProcShapeOffset(client)
    register ClientPtr client;
{
    register char n;
    REQUEST(xShapeOffsetReq);

    swaps(&stuff->length, n);
    swapl(&stuff->dest, n);
    swaps(&stuff->xOff, n);
    swaps(&stuff->yOff, n);
    return ProcShapeOffset(client);
}

static int
SProcShapeQueryExtents(client)
    register ClientPtr client;
{
    register char n;
    REQUEST(xShapeQueryExtentsReq);

    swaps(&stuff->length, n);
    swapl(&stuff->window, n);
    return ProcShapeQueryExtents(client);
}

static int
SProcShapeSelectInput(client)
    register ClientPtr client;
{
    register char n;
    REQUEST(xShapeSelectInputReq);

    swaps(&stuff->length, n);
    swapl(&stuff->window, n);
    return ProcShapeSelectInput(client);
}

static int
SProcShapeInputSelected(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xShapeInputSelectedReq);

    swaps(&stuff->length, n);
    swapl(&stuff->window, n);
    return ProcShapeInputSelected(client);
}

static int
SProcShapeGetRectangles(client)
    register ClientPtr client;
{
    REQUEST(xShapeGetRectanglesReq);
    register char n;

    swaps(&stuff->length, n);
    swapl(&stuff->window, n);
    return ProcShapeGetRectangles(client);
}

static int
SProcShapeDispatch(client)
    register ClientPtr client;
{
    REQUEST(xReq);
#ifdef DEBUG
    if (shapedebug)
	Printf("%s ", shapedispatchname[stuff->data]);
#endif				/* DEBUG */
    switch (stuff->data) {
    case X_ShapeQueryVersion:
	return SProcShapeQueryVersion(client);
    case X_ShapeRectangles:
	return SProcShapeRectangles(client);
    case X_ShapeMask:
	return SProcShapeMask(client);
    case X_ShapeCombine:
	return SProcShapeCombine(client);
    case X_ShapeOffset:
	return SProcShapeOffset(client);
    case X_ShapeQueryExtents:
	return SProcShapeQueryExtents(client);
    case X_ShapeSelectInput:
	return SProcShapeSelectInput(client);
    case X_ShapeInputSelected:
	return SProcShapeInputSelected(client);
    case X_ShapeGetRectangles:
	return SProcShapeGetRectangles(client);
    default:
	return BadRequest;
    }
}
