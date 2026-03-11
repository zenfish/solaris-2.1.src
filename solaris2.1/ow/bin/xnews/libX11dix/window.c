#ident "@(#)window.c	24.67 92/10/09 LIBX11DIX SMI"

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


/****************************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <stdio.h>
#include <NeWS/PostScript.h>
#include <NeWS/visual.h>

#include <X11/X.h>
#define NEED_REPLIES
#define NEED_EVENTS
#include <X11/Xproto.h>
#include <X11server/misc.h>
#include <X11server/os.h>
#include <X11server/pixmapstr.h>
#include <X11server/windowstr.h>
#include <X11server/input.h>
#include <X11server/resource.h>
#include <cscript/cs_cmapst.h>
#include <X11server/cursorstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/gcstruct.h>
#include <cscript/servermd.h>
#include <X11server/cache.h>
#include <X11server/xcsmacros.h>
#include <NeWS/input.h>
#include <nucleus/account.h>
#include <cscript/cscript.h>

/******
 * Window stuff for server
 *
 *    CreateRootWindow, CreateWindow, ChangeWindowAttributes,
 *    GetWindowAttributes, DeleteWindow, DestroySubWindows,
 *    RescueSaveSet, ReparentWindow, MapWindow, MapSubWindows,
 *    UnmapWindow, UnmapSubWindows, ConfigureWindow, CirculateWindow,
 *
 ******/

extern XNCANVAS motionHintCanvas;
extern REF WindowTable[];
extern void (*ReplySwapVector[256])();	/* for WriteReplyToClient */
extern void CheckCursorConfinement();
extern Mask EventMaskForClient();
extern void RecalculateDeliverableEvents();
extern void xcs_putimage();
extern void xcs_initgfx();
extern void destroy_x_interests();
extern REF get_nearest_X11_parent();
extern unsigned core_family;

#define INPUTONLY_LEGAL_MASK \
	(CWWinGravity|CWEventMask|CWDontPropagate|CWOverrideRedirect|CWCursor)

#ifdef DEBUG
extern void NotImplemented();
#endif

/*
** The following routine is closely based on the the corresponding
** MIT R4 routine.
*/

#define PATTERN_DIMENSIONS 4
#define PATTERN_WIDTH	   PATTERN_DIMENSIONS
#define PATTERN_HEIGHT	   PATTERN_DIMENSIONS

static void
MakeRootTile (pWin)
REF         pWin;

{
    static unsigned char _back_lsb[4] = {0x88, 0x22, 0x44, 0x11};
    static unsigned char _back_msb[4] = {0x11, 0x44, 0x22, 0x88};

    SCREENINFO		pScreen = cs_screeninfo(pWin);
    REF			pGC;
    unsigned char 	back[128];
    int 		len = PixmapBytePad(PATTERN_WIDTH, 1);
    unsigned char *from, *to;
    int 	i, j;

    xcs_backmap(pWin) = xcs_createpixmap(pScreen,
				PATTERN_WIDTH, PATTERN_HEIGHT,
				Get_Raster(pScreen->display, RAS_DEPTH),
				pScreen->pRootVisual->visDepth);
    xcs_backgroundstate(pWin) = BackgroundPixmap;
    pGC = GetScratchGC(pScreen->rootDepth, pScreen);

    { CARD32 attributes[2];

      attributes[0] = pScreen->whitePixel;
      attributes[1] = pScreen->blackPixel;
      (void)ChangeGC(pGC, GCForeground | GCBackground, attributes);
    }

   from = (cs_displayinfo()->bitmapBitOrder == LSBFirst) 
		? _back_lsb : _back_msb;
   to = back;

   for (i = PATTERN_HEIGHT; i > 0; i--, from++)
	for (j = len; j > 0; j--)
	    *to++ = *from;

    xcs_putimage(xcs_backmap(pWin), pGC, (CARD8) 1, (short) 0, (short) 0,
		 PATTERN_WIDTH, PATTERN_HEIGHT, 0, XYBitmap, back);

#ifdef	OVERSCAN
    /* Flood outer border - function checks if OScan is on */
    flood_border(pWin, 0, xcs_backmap(pWin));
#endif	OVERSCAN

   FreeScratchGC(pGC);
}


/*
 * CreateRootWindow - Makes a window at init time for specified screen.
 */
int
CreateRootWindow(screen)
    int         screen;
{
    REF		pWin;
    XWindowStuff *data = (XWindowStuff *) palloc(X_server_pool,
						 sizeof(XWindowStuff));
    extern SCREENINFO	cs_get_screen_from_myNum();
    SCREENINFO	pScreen = cs_get_screen_from_myNum(screen);
    pWin = pScreen->canvases;
	
    xcs_initgfx();

    WindowTable[screen] = pWin;

    memset((char *) data, 0, sizeof(XWindowStuff));
    xcs_x(pWin) = data;

    cs_screeninfo(pWin) = pScreen;

    xcs_client(pWin) = serverClient;	/* since belongs to server */
    xcs_wid(pWin) = FakeClientID(0);

    xcs_backgroundstate(pWin) = BackgroundPixel;
    xcs_backpixel(pWin) = pScreen->whitePixel;

    xcs_borderispixel(pWin) = TRUE;
    xcs_borderpixel(pWin) = pScreen->blackPixel;
    xcs_borderwidth(pWin) = 0;

    assert(cs_visual_vid(pScreen->pRootVisual) != UNINITIALIZED);
    xcs_visual(pWin) = pScreen->pRootVisual;

    AddREFResource(xcs_wid(pWin), RT_WINDOW, pWin);

    xcs_cvinresourcedb(pWin) = 1;

    MakeRootTile(pWin);
    MapWindow(pWin, DONT_SEND_NOTIFICATION, serverClient);
    return (Success);
}

/*
 * CreateWindow - Makes a window in response to client request
 */
REF
CreateWindow(wid, pParent, x, y, w, h, bw, class, vmask, vlist,
	     depth, client, visual, error)
    Window      wid;
    REF         pParent;	/* already looked up in table to do error
				 * checking */
    short       x,
                y;
    unsigned short w,
                   h,
                   bw;
    unsigned short class;
    Mask        vmask;
    XID        *vlist;
    int         depth;
    ClientPtr   client;
    VisualID    visual;
    int        *error;
{
    extern void cv_insert();
    REF         pWin;
    SCREENINFO  pScreen;
    xEvent      event;
    int         idepth,
                ivisual;
    int		ras_depth;
    Bool        fOK;
    DEPTH       pDepth;
    VISUAL      pVisual;
    XWindowStuff *data;
    XNCANVAS	parcv, cv;
    int		parentbw;
    int		pardepth;

    parcv = (XNCANVAS) entity_addr(pParent);
    pardepth = cs_visual_depth(pParent);
    if (class == CopyFromParent)
	if (parcv->transparent)
	    class = InputOnly;
        /* hopefully the parent won't be anything else... */
	else
	    class = InputOutput;

    if ((class != InputOutput) && (class != InputOnly)) {
	*error = BadValue;
	client->errorValue = class;
	return NullWindow;
    }
    if ((class != InputOnly) && (parcv->transparent)) {
	*error = BadMatch;
	return NullWindow;
    }
    if ((class == InputOnly) && ((bw != 0) || (depth != 0))) {
	*error = BadMatch;
	return NullWindow;
    }
    pScreen = canvas_get_screeninfo(parcv);
    /* Find out if the depth and visual are acceptable for this Screen */
    fOK = FALSE;
    if ((class == InputOutput) && (depth == 0))
	depth = pardepth;

    if (visual == CopyFromParent) {
	pVisual = parcv->pVisual;
	visual = pVisual->vid;
    } else {
	int i;

        for (i = 0, pVisual = screen_first_visual(pScreen);
	    i < pScreen->numVisuals; i++, pVisual++)
	    if (visual == pVisual->vid) 
		goto GotVisual;
        /* cannot find requested visual ID */
	*error = BadMatch;
	return NullWindow;
    }

GotVisual:
    for (idepth = 0; idepth < pScreen->numDepths && ! fOK; idepth++) {
	pDepth = (DEPTH) & pScreen->allowedDepths[idepth];
	if ((depth == cs_depth_depth(pDepth)) || (depth == 0)) {
	    for (ivisual = 0; ivisual < cs_depth_numVids(pDepth); ivisual++) {
		if (visual == cs_visual_vid(cs_depth_vids(pDepth)[ivisual])) {
		    ras_depth = cs_rasDepth_depth(pDepth);
		    fOK = TRUE;
		    break;
		}
	    }
	}
    }
    if (fOK == FALSE) {
	*error = BadMatch;
	return NullWindow;
    }
    if (((vmask & (CWBorderPixmap | CWBorderPixel)) == 0) &&
	(class != InputOnly) && (depth != pardepth)) {
	*error = BadMatch;
	return NullWindow;
    }
    if (((vmask & CWColormap) == 0) && (class != InputOnly) &&
	((visual != xcs_visual(pParent)->vid) ||
	(xcs_colormap(pParent) == 0))) {
	*error = BadMatch;
	return NullWindow;
    }

#ifndef NEWSHAPE
	if ((int)w > 32767) {
	    w = 32767;
	    bw = 0;
	}
	if ((int)h > 32767) {
	    h = 32767;
	    bw = 0;
	}
	if ((int)(w + 2*bw) > 32767)
	    bw = (short)(32767 - w)>>1;
	if ((int)(h + 2*bw) > 32767)
	    bw = (short)(32767 - h)>>1;
#endif /* NEWSHAPE */

    /* we make it w x h plus room for the borderwidth */
    pWin = pnew(NO_POOL, xn_canvas_type, 0);
    cv = (XNCANVAS) entity_addr(pWin);
    cv_init_canvas(cv, parcv, (int)(w + 2*bw), (int)(h + 2*bw),
	bw, 1);

    cv->eventsconsumed = MatchedEvents;
    cv_insert(pWin, pParent);

    parentbw = parcv->xwindowstuff?parcv->xwindowstuff->borderWidth:0;
    /* move to proper place */
    if (x + parentbw == 0 && y + parentbw == 0)
	cv_set_pos(cv, 0, 0);
    else
	cv_insertcanvasabove(cv, cv, x + parentbw, y + parentbw);

    data = (XWindowStuff *) palloc(X_client_pool, sizeof(XWindowStuff));
    MA_adjust(core_family, xn_canvas_type, sizeof(XWindowStuff));
    memset((char *) data, 0, sizeof(XWindowStuff));
    cv->xwindowstuff = data;

    cv->winGravity = NorthWestGravity;
    cv->background.pixel = pScreen->whitePixel;

    if (class == InputOnly)
	cs_make_transparent(pWin);
    cv->wid = wid;
    data->client = client;

    /* set the canvas depth based on selected visual */
    cv->depth = ras_depth;
    cv->visDepth = depth;

    /* 
    ** set canvas raster to the desired visual.
    **
    ** IMPORTANT NOTE: this must be done before setting the colormap.
    */
    Set_Raster(cv->screenpart,RAS_VISUAL_INDEX,pVisual->vindex);

    cv->colormap = NULL;
    if (class == InputOnly || vmask & CWColormap) 
	/* Note: for InputOutput window, we will set the colormap later */
        cv->pVisual  = pVisual;
    else {
	/* we're inheriting from the parent */
        cv->pVisual  = parcv->pVisual;
        if (!cv_set_colormap(cv, parcv->colormap)) {
	    *error = BadAlloc;
	    goto Bad;
	}
    }

    data->borderWidth = (unsigned short)bw;

    cv->bgState = None;

    /* copy parent border state */
    if (cv->borderIsPixel = parcv->borderIsPixel)	{
	cv->border.pixel = parcv->border.pixel;
    } else {
	cv->border.pixmap = parcv->border.pixmap;
	incref(parcv->border.pixmap);
    }

    newCanvasMasks(pWin);

    if ((vmask & CWEventMask) == 0)
	*error = XEventSelectForWindow(pWin, client, (Mask) 0);
    if (*error != Success) {
	DeleteWindow(pWin, wid);
	return NullWindow;
    }

    if (vmask)
	*error = ChangeWindowAttributes(pWin, vmask, vlist, xcs_client(pWin));
    else
	*error = Success;

Bad:
    if (*error != Success) {
	XEventSelectForWindow(pWin, client, (Mask) 0);
	DeleteWindow(pWin, wid);
	return NullWindow;
    }

    event.u.u.type = CreateNotify;
    event.u.createNotify.window = wid;
    event.u.createNotify.parent = xcs_wid(pParent);
    event.u.createNotify.x = x;
    event.u.createNotify.y = y;
    event.u.createNotify.width = w;
    event.u.createNotify.height = h;
    event.u.createNotify.borderWidth = bw;
    event.u.createNotify.override = xcs_override(pWin);
    DeliverEvents(pWin, &event, 1, NullWindow);

    data->cvInResourceDB = 1;

    return pWin;
}


/*
 * REMINDJDN
 * The next few functions that free window resources
 * are rather baroque and need to be commented.
 */

static void
FreeWindowResources(pWin)
    REF         pWin;
{
    xcs_cvinresourcedb(pWin) = FALSE;
}

void
xcs_destroy_window(data, cv)
    XWindowStuff *data;
    REF         cv;
{

    FreeWindowResources(cv);
    if (xcs_properties(cv))
	DeleteAllWindowProperties(cv);

    if (xcs_backgroundstate(cv) == BackgroundPixmap)
	decref(xcs_backmap(cv));
    if (xcs_borderispixel(cv) == FALSE)
	decref(xcs_bordermap(cv));

    cs_destroyshape(xcs_lastdamarea(cv));

    (void)DeleteWindowFromAnySaveSet(cv);

    DeleteWindowFromAnyEvents(cv, TRUE);

    if (xcs_optional(cv))
	DisposeWindowOptional(cv);
    assert(data->xevh == 0);

    pfree(data);
    MA_adjust(core_family, xn_canvas_type, 0 - sizeof(XWindowStuff));
}




#define SubSend(pWin) \
    (cv_xstuff(pWin)?(cv_allmask(pWin) & SubstructureNotifyMask):0)

#define StrSend(pWin) \
    (cv_xstuff(pWin)?(cv_allmask(pWin) & StructureNotifyMask):0)

#define SubStrSend(pWin,pParent) (StrSend(pWin) || SubSend(pParent))


xcs_crushtree(parent)
    XNCANVAS	parent;
{
    REF		cv, cv2;
    XNCANVAS	rcv;

    for (cv = parent->topchild; !is_ref_zero(cv);) {
        rcv = (XNCANVAS) entity_addr(cv);
        if (!is_ref_zero(rcv->topchild))
	    xcs_crushtree(rcv);

	cv2 = rcv->prev;

	/*
	 * Delete all properties.  This has to be done here because we are
	 * going to be sending out lots of PropertyNotify events (signaling
	 * that the properties have been deleted from the dying canvas) that
	 * will reference the canvas.  If we wait until the xncanvas code
	 * calls the XWindowStuff destroy proc (this would be when the
	 * canvases refcnt drops to zero), then we get a smash as the canvas
	 * gets deleted out from under the PropertyNotify events.
	 */
	if (rcv->xwindowstuff) {
	    if (SubStrSend(rcv, parent)) {
		xEvent event;
		event.u.u.type = DestroyNotify;
		event.u.destroyNotify.window = rcv->wid;
		DeliverEvents(cv, &event, 1, NullWindow);
	    }

	    if (xcs_properties(cv))
		DeleteAllWindowProperties(cv);

            (void)DeleteWindowFromAnySaveSet(cv);

	    /* clean out interest handles */
	    DeleteWindowFromAnyEvents(cv, TRUE);

	    if (xcs_optional(cv))
		DisposeWindowOptional(cv);

	    /*
	     * RT_WINDOW free means we simply remove it w/o calling any
	     * destruction procs, so we have to do all that kind of work here.
	     */
	    rcv->xwindowstuff->cvInResourceDB = FALSE;
	    FreeResource(rcv->wid, RT_WINDOW);
	}
	cv = cv2;
    }
}

/*
 * UnmapWindow
 *    If the window is already unmapped, this request has no effect.
 *    Otherwise, the window is unmapped and an UnMapNotify event is
 *    generated.  Cannot unmap a root window.
 */
void
UnmapWindow(pWin)
    REF         pWin;
{
    extern REF  keyboard_focus;
    Bool        WasMapped = (Bool) cs_ismapped(pWin);
    XNCANVAS	cv = (XNCANVAS) entity_addr(pWin);

    if (!cv->maprequested || cv_isroot((OCANVAS) cv))
	return;
    cv_unmap(cv, 1, 1, 0, 0);
    cv->maprequested = 0;

    if (WasMapped)
        CheckCrossings(lastEventTime);

    if (equal_ref(pWin, keyboard_focus))
#ifdef XINPUT
        {
        DeviceRevertFocus(pWin, 1 /* CORE_FOCUS_INVALID */);
#endif  XINPUT
        focus_invalid(pWin);
#ifdef XINPUT
        } else
                DeviceRevertFocus(pWin, 0);
#endif  XINPUT
}

/*
 *  DeleteWindow - Deletes child of window then window itself
 */
DeleteWindow(pWin, wid)
    REF         pWin;
    Window      wid;
{
    XNCANVAS cv = (XNCANVAS) entity_addr(pWin);

    if (!cv->xwindowstuff)
	return;

    UnmapWindow(pWin);
    if (!is_ref_zero(cv->topchild))
	xcs_crushtree(cv);

    if (SubStrSend(cv, rcv_ref(cs_parent(pWin)))) {
	xEvent event;
	event.u.u.type = DestroyNotify;
	event.u.destroyNotify.window = cv->wid;
	DeliverEvents(pWin, &event, 1, NullWindow);
    }

    /*
     * Delete all properties.  This has to be done here because we are going
     * to be sending out lots of PropertyNotify events (signaling that the
     * properties have been deleted from the dying canvas) that will reference
     * the canvas.  If we wait until the xncanvas code calls the destroy
     * proc (this would be when the canvases refcnt drops to zero), then we
     * get a smash as the canvas gets deleted out from under the
     * PropertyNotify events by cv_destroy_canvas.
     */
    if (xcs_properties(pWin))
	DeleteAllWindowProperties(pWin);

    (void)DeleteWindowFromAnySaveSet(pWin);

    /* clean out interest handles */
    DeleteWindowFromAnyEvents(pWin, TRUE);

    if (xcs_optional(pWin))
	DisposeWindowOptional(pWin);

    xcs_cvinresourcedb(pWin) = FALSE;

    return;
}

DestroySubwindows(pWin)
    REF         pWin;
{
    REF         pChild,
                pHead,
                pSib;

    pHead = NullWindow;
    for (pChild = cs_bottomcanvas(cs_topchild(pWin));
	    !equal_ref(pChild, pHead);
	    pChild = pSib) {
	pSib = cs_canvasabove(pChild);
/*
 * REMIND
 *
 * this is going to be a bit messy, since we'll immediatly
 * get the exposures - need some way to optimize this
 *
 * REMIND
 */
	UnmapWindow(pChild);
	FreeResource(xcs_wid(pChild), RT_NONE);
    }

}


/*****
 *  ChangeWindowAttributes
 *
 *  The value-mask specifies which attributes are to be changed; the
 *  value-list contains one value for each one bit in the mask, from least
 *  to most significant bit in the mask.
 *****/

int
ChangeWindowAttributes(pWin, vmask, vlist, client)
    REF         pWin;
    Mask        vmask;
    XID        *vlist;
    ClientPtr   client;
{
    Mask        index;
    XID        *pVlist;
    REF         pPixmap;
    Pixmap      pixID;
    REF         pCursor;
    Cursor      cursorID;
    int         result;
    SCREENINFO     pScreen;
    Mask        vmaskCopy = 0;
    Mask tmask;
    unsigned int val;
    int         error;
    Bool	checkOptional = 0;
    unsigned int newBackingStore;
    Bool        backingStoreChanged = FALSE;

    if ((cs_transparent(pWin)) && (vmask & (~INPUTONLY_LEGAL_MASK)))
	return BadMatch;
    if (!xcs_x(pWin))
	return BadWindow;

    error = Success;
    pScreen = cs_screeninfo(pWin);
    pVlist = vlist;
    tmask = vmask;
    while (tmask) {
	index = (Mask) 1 << (ffs((int) tmask) - 1);
	tmask &= ~index;
	switch (index) {
	case CWBackPixmap:
	    pixID = (Pixmap) * pVlist;
	    pVlist++;
	    if (pixID == None) {
		if (xcs_backgroundstate(pWin) == BackgroundPixmap)
		    decref(xcs_backmap(pWin));
		if (cs_isroot(pWin))
		    MakeRootTile(pWin);
		else
		    xcs_backgroundstate(pWin) = None;
	    } else if (pixID == ParentRelative) {
		if (!cs_isroot(pWin) && 
		     (cs_visual_depth(pWin) != cs_visual_depth(cs_parent(pWin)))) {
		    error = BadMatch;
		    goto PatchUp;
		}
		if (xcs_backgroundstate(pWin) == BackgroundPixmap)
		    decref(xcs_backmap(pWin));
		if (cs_isroot(pWin))
		    MakeRootTile(pWin);
		else
		    xcs_backgroundstate(pWin) = ParentRelative;
		/*
		 * Note that the parent's backgroundTile's refcnt is NOT
		 * incremented because we aren't actually using it.
		 */
	    } else {
		pPixmap = REFLookupIDByType(pixID, RT_PIXMAP);
		if (!is_ref_zero(pPixmap)) {
		    if ((cs_visual_depth(pPixmap) != cs_visual_depth(pWin)) ||
			    (cs_screeninfo(pPixmap) != pScreen)) {
			error = BadMatch;
			goto PatchUp;
		    }
		    if (xcs_backgroundstate(pWin) == BackgroundPixmap)
			decref(xcs_backmap(pWin));
		    xcs_backmap(pWin) = pPixmap;
		    incref(pPixmap);
		    xcs_backgroundstate(pWin) = BackgroundPixmap;
		} else {
		    error = BadPixmap;
		    client->errorValue = pixID;
		    goto PatchUp;
		}
	    }
#ifdef	OVERSCAN
	    /* Flood outer border - function checks if OScan is on */
	    if (cs_isroot(pWin))
	      flood_border(pWin, 0, xcs_backmap(pWin));
#endif	OVERSCAN
	    break;
	case CWBackPixel:
	    if (xcs_backgroundstate(pWin) == BackgroundPixmap)
		decref(xcs_backmap(pWin));
	    xcs_backpixel(pWin) = (CARD32) *pVlist;
	    xcs_backgroundstate(pWin) = BackgroundPixel;
	    /*
	     * background pixel overrides background pixmap, so don't let the
	     * ddx layer see both bits
	     */
	    vmaskCopy &= ~CWBackPixmap;
	    pVlist++;
#ifdef	OVERSCAN
	    /* Flood outer border - function checks if OScan is on */
	    if (cs_isroot(pWin))
	      flood_border(pWin, xcs_backpixel(pWin), NullWindow);
#endif	OVERSCAN
	    break;
	case CWBorderPixmap:
	    pixID = (Pixmap) * pVlist;
	    pVlist++;
	    if (pixID == CopyFromParent) {
		REF         parentPixmap;

		if ((cs_isroot(pWin)) ||
			(cs_visual_depth(pWin) != cs_visual_depth(cs_parent(pWin)))) {
		    error = BadMatch;
		    goto PatchUp;
		}
		if (xcs_borderispixel(pWin) == FALSE)
		    decref(xcs_bordermap(pWin));
		if ((xcs_borderispixel(pWin) = xcs_borderispixel(cs_parent(pWin)))
		     == TRUE){
		    xcs_borderpixel(pWin) = xcs_borderpixel(cs_parent(pWin));
		    index = CWBorderPixel;
		} else {
		    parentPixmap =  xcs_bordermap(cs_parent(pWin));
		    xcs_bordermap(pWin) = parentPixmap;
		    incref(parentPixmap);
		}
	    } else {
		pPixmap = REFLookupIDByType(pixID, RT_PIXMAP);
		if (!is_ref_zero(pPixmap)) {
		    if ((cs_visual_depth(pPixmap) != cs_visual_depth(pWin)) ||
			    (cs_screeninfo(pPixmap) != pScreen)) {
			error = BadMatch;
			goto PatchUp;
		    }
		    if (xcs_borderispixel(pWin) == FALSE)
			decref(xcs_bordermap(pWin));
		    xcs_bordermap(pWin) = pPixmap;
		    xcs_borderispixel(pWin) = FALSE;
		    incref(pPixmap);
		} else {
		    error = BadPixmap;
		    client->errorValue = pixID;
		    goto PatchUp;
		}
	    }
	    break;
	case CWBorderPixel:
	    if (xcs_borderispixel(pWin) == FALSE)
		decref(xcs_bordermap(pWin));
	    xcs_borderpixel(pWin) = (CARD32) *pVlist;
	    xcs_borderispixel(pWin) = TRUE;
	    /*
	     * border pixel overrides border pixmap, so don't let the ddx
	     * layer see both bits
	     */
	    vmaskCopy &= ~CWBorderPixmap;
	    pVlist++;
	    break;
	case CWBitGravity:
	    val = (CARD8) * pVlist;
	    pVlist++;
	    if (val > StaticGravity) {
		error = BadValue;
		client->errorValue = val;
		goto PatchUp;
	    }
	    cs_set_bitGravity(pWin, val);
	    break;
	case CWWinGravity:
	    val = (CARD8) * pVlist;
	    pVlist++;
	    if (val > StaticGravity) {
		error = BadValue;
		client->errorValue = val;
		goto PatchUp;
	    }
	    cs_set_winGravity(pWin, val);
	    break;
	case CWBackingStore:
	    val = (CARD8) * pVlist;
	    pVlist++;
	    if ((val != NotUseful) && (val != WhenMapped) && (val != Always)) {
		error = BadValue;
		client->errorValue = val;
		goto PatchUp;
	    }
            if (xcs_backstore(pWin) != val) {
	        backingStoreChanged = TRUE;
	        newBackingStore = val;
	        xcs_backstore(pWin) = val;
            }
	    break;
	case CWBackingPlanes:
	    if (xcs_optional(pWin) || ((CARD32) *pVlist != ~0L))	{
		if (!xcs_optional(pWin) && !MakeWindowOptional(pWin))	{
		    error = BadAlloc;
		    goto PatchUp;
		}
		xcs_setbackingbitplanes(pWin, (CARD32) *pVlist);
		/* if set to default, see if we can lose the opt */
		if ((CARD32)*pVlist == ~0L)
		    checkOptional = TRUE;
	    }
	    pVlist++;
	    break;
	case CWBackingPixel:
	    if (xcs_optional(pWin) || ((CARD32) *pVlist != 0))	{
		if (!xcs_optional(pWin) && !MakeWindowOptional(pWin))	{
		    error = BadAlloc;
		    goto PatchUp;
		}
		xcs_setbackingpixel(pWin, (CARD32) *pVlist);
		/* if set to default, see if we can lose the opt */
		if ((CARD32)*pVlist == 0)
		    checkOptional = TRUE;
	    }
	    pVlist++;
	    break;
	case CWSaveUnder:
	    val = (BOOL) * pVlist;
	    pVlist++;
	    if ((val != xTrue) && (val != xFalse)) {
		error = BadValue;
		client->errorValue = val;
		goto PatchUp;
	    }
	    if (val == xTrue)
		cs_make_saveback(pWin);
	    else
		cs_make_nonsaveback(pWin);
	    break;
	case CWEventMask:
	    result = XEventSelectForWindow(pWin, client, (Mask) * pVlist);
	    if (result) {
		error = result;
		goto PatchUp;
	    }
	    pVlist++;
	    break;
	case CWDontPropagate:
	    result = XEventSuppressForWindow(pWin, client, (Mask) * pVlist);
	    if (result) {
		error = result;
		goto PatchUp;
	    }
	    pVlist++;
	    break;
	case CWOverrideRedirect:
	    val = (BOOL) * pVlist;
	    pVlist++;
	    if ((val != xTrue) && (val != xFalse)) {
		error = BadValue;
		client->errorValue = val;
		goto PatchUp;
	    }
	    xcs_override(pWin) = val;
	    break;
	case CWColormap:
	    {
 		COLORMAP    pCmap;
		Colormap    cmap;

		cmap = (Colormap) * pVlist;
		if (cmap == CopyFromParent) {
		    if (!is_ref_zero(cs_parent(pWin)) &&
			xcs_colormap(cs_parent(pWin)) &&
			xcs_visual(pWin) == xcs_visual(cs_parent(pWin))) {
			    cmap = xcs_colormap(cs_parent(pWin))->mid;
		    } else {
			cmap = None;
		    }
		}
		if (cmap == None) {
		    error = BadMatch;
		    goto PatchUp;
		}
		pCmap = (COLORMAP) LookupIDByType(cmap, RT_COLORMAP);
		if (!is_ref_zero(pCmap)) {
		    if (pCmap->pVisual->vid != xcs_visual(pWin)->vid) {
			error = BadMatch;
			goto PatchUp;
		    } else {
                	if (!equal_ref(xcs_colormap(pWin), pCmap)) {
			    extern void enqueueColormapEvent();

			    if (cv_set_colormap(entity_addr(pWin), pCmap)) {
			        enqueueColormapEvent(entity_addr(pWin),
						     cmap, xTrue, 
						     IsMapInstalled(cmap, 
								cs_screeninfo(pWin)));
			    } else {
			        error = BadAlloc;
		                goto PatchUp;
			    } 
		        }
		    }
		} else {
		    error = BadColor;
		    client->errorValue = cmap;
		    goto PatchUp;
		}
		pVlist++;
		break;
	    }
	case CWCursor:

	    cursorID = (Cursor) * pVlist;
	    pVlist++;
	    /*
	     * install the new
	     */
	    if (cursorID == None) {
		/* note that None == NULL for CScript */
		cs_setcanvascursor(pWin, NullWindow);
	    } else {
		pCursor = REFLookupIDByType(cursorID, RT_CURSOR);
		if (!is_ref_zero(pCursor)) {
		    cs_setcanvascursor(pWin, pCursor);
		} else {
		    error = BadCursor;
		    client->errorValue = cursorID;
		    goto PatchUp;
		}
	    }
	    break;
	default:
	    error = BadValue;
	    client->errorValue = vmask;
	    goto PatchUp;
	}
	vmaskCopy |= index;
    }
PatchUp:
    if (checkOptional)
	CheckWindowOptionalNeed(pWin);

    /*
     * We need to do this down here because we may
     * want to generate an Expose event on the window and
     * because of the order of evaluating the value mask
     * above, we would end up processing CWBackingStore
     * before getting to CWEventMask which might be expressing
     * a new interest in Expose events.
     */
    if (backingStoreChanged == TRUE) {
	if (newBackingStore == NotUseful) {
	    XNCANVAS cv = (XNCANVAS) entity_addr(pWin);
	    cv->whenmapped = 0;
	    cs_make_nonretained(pWin);
	} else if (newBackingStore == WhenMapped) {
	    cs_setwhenmapped(pWin);
	    cs_make_retained(pWin);
	} else /* newBackingStore == Always */ {
	    cs_clrwhenmapped(pWin);
	    cs_make_retained(pWin);
	}
    }

    /*
     * If the border pixel changed, redraw the border. 
     */
    if ((vmaskCopy & (CWBorderPixel | CWBorderPixmap))
	    && cs_viewable(pWin) && xcs_borderwidth(pWin)) {
	REF pGC;
	CONTEXT	ctx;
	GRAPHICS_CONTEXT gcont;
	int bw = xcs_borderwidth(pWin);
	int w = cs_width(pWin);
	int h = cs_height(pWin);
	static Static_Obj(border, static struct class_SHAPE);
	static Static_Obj(inner, static struct class_SHAPE);
	static int init;

	if (init == 0) {
	    Static_Shape(&border, SHAPE_GENERIC, 0);
	    Static_Shape(&inner, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	    init = 1;
	}

	/*
	 * can't force the whole border to be damaged for repaint, as this
	 * causes a damage event.  so we have to do it the hard way...  this
	 * is pretty much the same code as what's in xcs_paint.
	 */
	pGC = GetScratchGC(cs_visual_depth(pWin), pScreen);
	xcs_setdrawableonly(pGC, gcont, ctx, pWin);
	cs_initouterclip(pGC);
	cs_paintouter(pGC);

#ifdef SHAPEEXT
	/*
	 * assumptions were made...
	 * if it's a shaped xwindow, then we can use the boundingshape 
	 * as the border, rather than just making a rectangular one
	 */
	if (
	    xcs_x(pWin) &&
	    xcs_optional(pWin) &&
	    xcs_boundingshape(pWin)) {
	    Copy_Shape(xcs_boundingshape(pWin), &border, 0, 0);
	} else /* just make a nice square one */
#endif SHAPEEXT
	{
	    Box_Shape(&border, 0, 0, w, h);
	    Bound_Shape(&inner, bw, bw, w - bw, h - bw);
	    Differ_Shape(&border, &inner, &border);
	}

	if (xcs_borderispixel(pWin) == FALSE) {
	    cs_setfillstyle(pGC, CTX_FILL_TEXTURED);
	    cs_setfillcanvas(pGC, xcs_bordermap(pWin));
	} else {
	    COLOR color;
	    cs_setfillstyle(pGC, CTX_FILL_SOLID);
	    Set_Context(ctx, CTX_COLOR, 
		Color_Index(&color, xcs_borderpixel(pWin)));
	}
	xcs_validate_and_drop(pWin, gcont);
	xcs_rendershape(pWin, ctx, &border);

	cs_paintinner(pGC);
	FreeScratchGC(pGC);
    }
    return error;
}


/*****
 * GetWindowAttributes
 *    Notice that this is different than ChangeWindowAttributes
 *****/

GetWindowAttributes(pWin, client)
    REF         pWin;
    ClientPtr   client;
{
    xGetWindowAttributesReply wa;

    wa.type = X_Reply;
    wa.bitGravity = cs_bitGravity(pWin);
    /* don't return bogus win gravity if they find a NeWS window */
    wa.winGravity = (cs_winGravity(pWin) == OtherGravity) ? 
		NorthWestGravity : cs_winGravity(pWin);

    if (xcs_x(pWin)) {
	wa.backingStore = xcs_backstore(pWin);
	wa.backingBitPlanes = xcs_backingbitplanes(pWin);
	wa.backingPixel = xcs_backingpixel(pWin);
	wa.saveUnder = xcs_saveback(pWin);
	wa.doNotPropagateMask = xcs_suppmask(pWin);
	if (cs_transparent(pWin))
	    wa.colormap = None;
	else
	    wa.colormap = (xcs_colormap(pWin) != 0)
		? xcs_colormap(pWin)->mid
		: None;
	wa.mapInstalled = (wa.colormap == None)
	    ? xFalse
	    : IsMapInstalled(wa.colormap, xcs_colormap(pWin)->pScreen);
	wa.yourEventMask =
	    EventMaskForClient(pWin, client, &wa.allEventMasks);
    } else {
	wa.backingStore = NotUseful;
	wa.backingBitPlanes = ~0;
	wa.backingPixel = 0;
	wa.saveUnder = xFalse;
	wa.doNotPropagateMask = 0;
	wa.colormap = None;
	wa.mapInstalled = xFalse;
	wa.yourEventMask = 0;
	wa.allEventMasks = 0;
    }

    wa.length = (sizeof(xGetWindowAttributesReply) -
		 sizeof(xGenericReply)) >> 2;
    wa.sequenceNumber = client->sequence;
    wa.override = xcs_override(pWin);

    if (!cs_mapped(pWin))
	wa.mapState = IsUnmapped;
    else if (cs_viewable(pWin))
	wa.mapState = IsViewable;
    else
	wa.mapState = IsUnviewable;

    wa.class = (cs_transparent(pWin) ? InputOnly : InputOutput);
    wa.visualID = xcs_visual(pWin)->vid;

    WriteReplyToClient(client, sizeof(xGetWindowAttributesReply), &wa);
}

MoveWindow(pWin, x, y)
    REF         pWin;
    short       x,
                y;
{
    unsigned short pbw;
    XNCANVAS cv, parent;

    /* if this is a root window, (silently) can't be moved */
    if (cs_isroot(pWin))
	return;
    cv = (XNCANVAS) entity_addr(pWin);
    parent = (XNCANVAS) entity_addr(cv->parent);
    /* add parent's border in here */
    pbw = (parent->xwindowstuff ? parent->xwindowstuff->borderWidth : 0);
    cv_insertcanvasabove(cv, cv, x + pbw, y + pbw);

    if (cv->mapped)
	CheckCrossings(lastEventTime);
}

/*
 * width and height are the interior numbers
 */
static void
SlideAndSizeWindow(pWin, x, y, w, h)
    REF         pWin;
    short       x,
                y;
    unsigned short w,
                h;
{
    unsigned short pbw;
    XNCANVAS	cv;
    XNCANVAS	parent;

    /* if this is a root window, can't be resized */
    if (cs_isroot(pWin))
	return;

    cv = (XNCANVAS) entity_addr(pWin);
    parent = (XNCANVAS) entity_addr(cv->parent);
    /* add parent's border in here */
    pbw = (parent->xwindowstuff ? parent->xwindowstuff->borderWidth : 0);
    xcs_shapecanvas(cv, x+pbw, y+pbw, w, h,
	cv->xwindowstuff->borderWidth,
	cv->xwindowstuff->borderWidth);
#ifdef MULTIBUF
    if (xcs_resizeafter(pWin))
      (*xcs_resizeafter(pWin))(pWin);
#endif MULTIBUF
}

/* Keeps the same inside(!) origin */

static void
ChangeBorderWidth(pWin, width)
    REF         pWin;
    unsigned short width;
{
    unsigned short oldwidth;

    oldwidth = xcs_borderwidth(pWin);
    if (oldwidth == width)
	return;

    xcs_borderwidth(pWin) = width;
    xcs_shapecanvas(xncv_ref(pWin),
		    cs_xrelpos(pWin), cs_yrelpos(pWin),
		    (cs_width(pWin) - 2 * oldwidth),
		    (cs_height(pWin) - 2 * oldwidth),
		    width, oldwidth);
}


#define GET_INT16(m, f) \
  	if (m & mask) \
          { \
             f = (INT16) *pVlist;\
 	    pVlist++; \
         }
#define GET_CARD16(m, f) \
 	if (m & mask) \
         { \
            f = (CARD16) *pVlist;\
 	    pVlist++;\
         }

#define GET_CARD8(m, f) \
 	if (m & mask) \
         { \
            f = (CARD8) *pVlist;\
 	    pVlist++;\
         }

#define ChangeMask ((Mask)(CWX | CWY | CWWidth | CWHeight))

#define IllegalInputOnlyConfigureMask (CWBorderWidth)

/*
 *   WhereDoIGoInTheStack()
 *        Given pWin and pSib and the relationshipe smode, return
 *        the window that pWin should go ABOVE.  Note that NullWindow
 *	  is returned when pWin should be placed at the bottom of
 *	  the window stack.
 *
 *        If a pSib is specified:
 *            Above:  pWin is placed just above pSib
 *            Below:  pWin is placed just below pSib
 *            TopIf:  if pSib occludes pWin, then pWin is placed
 *                    at the top of the stack
 *            BottomIf:  if pWin occludes pSib, then pWin is
 *                       placed at the bottom of the stack
 *            Opposite: if pSib occludes pWin, then pWin is placed at the
 *                      top of the stack, else if pWin occludes pSib, then
 *                      pWin is placed at the bottom of the stack
 *
 *        If pSib is NULL:
 *            Above:  pWin is placed at the top of the stack
 *            Below:  pWin is placed at the bottom of the stack
 *            TopIf:  if any sibling occludes pWin, then pWin is placed at
 *                    the top of the stack
 *            BottomIf: if pWin occludes any sibline, then pWin is placed at
 *                      the bottom of the stack
 *            Opposite: if any sibling occludes pWin, then pWin is placed at
 *                      the top of the stack, else if pWin occludes any
 *                      sibling, then pWin is placed at the bottom of the stack *
 */

static REF
WhereDoIGoInTheStack(pWin, pSib, x, y, w, h, smode)
    REF pWin, pSib;
    short x, y;
    unsigned short w, h;
    int smode;
{
    SCREENINFO pScreen;
    REF pFirst, pLast;

    pFirst = cs_topchild(cs_parent(pWin));
    pLast = cs_bottomcanvas(cs_parent(pWin));
    pScreen = cs_screeninfo(pWin);

    if (equal_ref(pWin, pFirst) && equal_ref(pWin, pLast))
        return(NullWindow);

    switch (smode) {
      case Above:
        if (! is_ref_zero(pSib))
           return(pSib);
        else if (equal_ref(pWin, pFirst))
            return(cs_prev(pWin));
        else
            return(pFirst);

      case Below:
        if (! is_ref_zero(pSib))
            if (! equal_ref(cs_prev(pSib), pWin))
                return(cs_prev(pSib));
            else
                return(cs_prev(pWin));
        else
            return NullWindow;

      case TopIf:
        if (! is_ref_zero(pSib)) {
	    if (cs_obscuresyoungersib(pSib, pWin))
                return(pFirst);
	    else
                return(cs_prev(pWin));
	} else if (cv_obscuredbysiblings(entity_addr(pWin)))
            return(pFirst);
	else
            return(cs_prev(pWin));

      case BottomIf:
        if (! is_ref_zero(pSib)) {
	    if (cs_obscuresyoungersib(pWin, pSib))
                return NullWindow;
            else
                return(cs_prev(pWin));
        }
        else if (cv_obscuressiblings(entity_addr(pWin)))
            return NullWindow;
        else
            return(cs_prev(pWin));

      case Opposite:
	if (! is_ref_zero(pSib)) {
	    if (cs_obscuresyoungersib(pSib, pWin))
		return(pFirst);
	    else if (cs_obscuresyoungersib(pWin, pSib))
		return NullWindow;
	    else
		return(cs_prev(pWin));
	} else if (cv_obscuredbysiblings(entity_addr(pWin)))
	    return(pFirst);
	else if (cv_obscuressiblings(entity_addr(pWin)))
	    return NullWindow;
	else
	    return(cs_prev(pWin));

      default:
        osi_server_message(MESSAGE_WARNING, "Internal error in ConfigureWindow, smode == 0x%x\n", smode);
        return(cs_prev(pWin));
    }
}

static void
ReflectStackChange(pWin, pSib)
    REF pWin, pSib;
{
    cs_insertcanvasabove(pWin, pSib, cs_xrelpos(pWin), cs_yrelpos(pWin));

    if (cs_ismapped(pWin))
	CheckCrossings(lastEventTime);
}

/*****
 * ConfigureWindow
 *****/


int
ConfigureWindow(pWin, mask, vlist, client)
    REF         pWin;
    Mask        mask;
    XID        *vlist;
    ClientPtr   client;
{
#define RESTACK_WIN    0
#define MOVE_WIN       1
#define RESIZE_WIN     2
#define REBORDER_WIN   3
    REF         pSib;
    Window      sibwid;
    Mask        index,
                tmask;
    XID        *pVlist;
    short       x,
                y,
                beforeX,
                beforeY;
    unsigned short bw = xcs_x(pWin)?xcs_borderwidth(pWin):0;
    unsigned short w = cs_width(pWin)-2*bw, h = cs_height(pWin)-2*bw;
    int         smode = Above,
		action;
    xEvent      event;
    REF         tmp;

    pSib = NullWindow;
    if (cs_transparent(pWin) && (mask & IllegalInputOnlyConfigureMask))
	return (BadMatch);

    if ((mask & CWSibling) && !(mask & CWStackMode))
	return (BadMatch);

    if (!xcs_x(pWin))
	return (BadWindow);

    pVlist = vlist;

    /* adjust for parent's border */

    /*
     * we have to protect ourselves here.  ConfigureWindow lies and says it
     * did things for the Root w/o doing anything, but we do have to check all
     * the args to be sure they're valid before returning
     */
    if (!cs_isroot(pWin)) {
	x = cs_xrelpos(pWin) - (unsigned short)
	    (xcs_x(cs_parent(pWin))?xcs_borderwidth(cs_parent(pWin)):0);
	y = cs_yrelpos(pWin) - (unsigned short)
	    (xcs_x(cs_parent(pWin))?xcs_borderwidth(cs_parent(pWin)):0);
    } else {
	x = y = 0;
    }
    beforeX = x;
    beforeY = y;
    action = RESTACK_WIN;
    if ((mask & (CWX | CWY)) && (!(mask & (CWHeight | CWWidth)))) {
	GET_INT16(CWX, x);
	GET_INT16(CWY, y);
	action = MOVE_WIN;
    }
    /* or should be resized */
    else if (mask & (CWX | CWY | CWWidth | CWHeight)) {
	GET_INT16(CWX, x);
	GET_INT16(CWY, y);
	GET_CARD16(CWWidth, w);
	GET_CARD16(CWHeight, h);
	if (!w || !h) {
	    client->errorValue = 0;
	    return BadValue;
	}
	action = RESIZE_WIN;
    }
    tmask = mask & ~ChangeMask;
    while (tmask) {
	index = (Mask) 1 << (ffs((int) tmask) - 1);
	tmask &= ~index;
	switch (index) {
	case CWBorderWidth:
	    GET_CARD16(CWBorderWidth, bw);
	    break;
	case CWSibling:
	    sibwid = (Window) * pVlist;
	    pVlist++;
	    pSib = REFLookupIDByType(sibwid, RT_WINDOW);
	    if (is_ref_zero(pSib)) {
		client->errorValue = sibwid;
		return (BadWindow);
	    }
	    if (!equal_ref(cs_parent(pSib), cs_parent(pWin)))
		return (BadMatch);
	    if (equal_ref(pSib, pWin))
		return (BadMatch);
	    break;
	case CWStackMode:
	    GET_CARD8(CWStackMode, smode);
	    if ((smode != TopIf) && (smode != BottomIf) &&
		 (smode != Opposite) && (smode != Above) && (smode != Below))
		return (BadMatch);
	    break;
	default:
	    client->errorValue = mask;
	    return(BadValue);
	}
    }
    /* root really can't be reconfigured, so just return */
    if (cs_isroot(pWin))
	return Success;
       
#ifndef NEWSHAPE
        if ((int)(w + 2*bw) > 32767) {
	    int	newWidth = 32767 - 2*bw;
	    w = newWidth >= 0 ? (short) newWidth : 0;
	}
        if ((int)(h + 2*bw) > 32767) {
	    int	newHeight = 32767 - 2*bw;
	    h = newHeight >= 0 ? (short) newHeight : 0;
	}
#endif /* NEWSHAPE */

    /*
     * Figure out if the window should be moved.  Doesn't
     * make the changes to the window if event sent
     */

    if (mask & CWStackMode)
        pSib = WhereDoIGoInTheStack(pWin, pSib, x, y,
        w + (bw << 1), h + (bw << 1), smode);
    else
        pSib = cs_prev(pWin);


    /*
     * move the actual stack manipulations down to after any
     * resizing/moving has been done
     */
    if (!xcs_override(pWin)) {
	event.u.u.type = ConfigureRequest;
	event.u.configureRequest.window = xcs_wid(pWin);
	tmp = get_nearest_X11_parent(pWin);
	event.u.configureRequest.parent = xcs_wid(tmp);

	if (mask & CWSibling)
	    event.u.configureRequest.sibling = sibwid;
	else
	    event.u.configureRequest.sibling = None;
	if (mask & CWStackMode)
	    event.u.u.detail = smode;
	else
	    event.u.u.detail = Above;
	event.u.configureRequest.x = x;
	event.u.configureRequest.y = y;
	event.u.configureRequest.width = w;
	event.u.configureRequest.height = h;
	event.u.configureRequest.borderWidth = bw;
	event.u.configureRequest.valueMask = mask;
	if (MaySendEvent(cs_parent(pWin), &event,
	    SubstructureRedirectMask, client) == 1)
	    return (Success);
    }
    if (action == RESIZE_WIN) {
	/*
	 * have to compare all old size - since it hasn't changed yet,
	 * pull it out of the canvas
	 */
	Bool size_change= ((w != cs_width(pWin)-2*xcs_borderwidth(pWin)) ||
			   (h != cs_height(pWin)-2*xcs_borderwidth(pWin)));

	if (size_change) {
	    xEvent      eventT;

	    eventT.u.u.type = ResizeRequest;
	    eventT.u.resizeRequest.window = xcs_wid(pWin);
	    eventT.u.resizeRequest.width = w;
	    eventT.u.resizeRequest.height = h;
	    if (MaySendEvent(pWin, &eventT,
	        ResizeRedirectMask, client) == 1) {
		/*
		 * if event is delivered, leave the actual size alone.
		 */
		w = cs_width(pWin)-2*bw;
		h = cs_height(pWin)-2*bw;
		size_change = FALSE;
	    }
	}
	if (!size_change) {
	    if (mask & (CWX | CWY))
		action = MOVE_WIN;
	    else if (mask & (CWStackMode | CWBorderWidth))
		action = RESTACK_WIN;
	    else /* really nothing to do */
		return (Success);
	}
    }
    if (action == RESIZE_WIN)
	/* we've already checked whether there's really a size change */
	goto ActuallyDoSomething;
    if ((mask & CWX) && (x != beforeX))
	goto ActuallyDoSomething;
    if ((mask & CWY) && (y != beforeY))
	goto ActuallyDoSomething;
    if ((mask & CWBorderWidth) && (bw != xcs_borderwidth(pWin)))
	goto ActuallyDoSomething;
    if (mask & CWStackMode) {
        if (!equal_ref(cs_prev(pWin), pSib))
            goto ActuallyDoSomething;
    }
    return (Success);

ActuallyDoSomething:
    event.u.u.type = ConfigureNotify;
    event.u.configureNotify.window = xcs_wid(pWin);
    if (!is_ref_zero(pSib))
	event.u.configureNotify.aboveSibling = xcs_wid(pSib);
    else
	event.u.configureNotify.aboveSibling = None;
    event.u.configureNotify.x = x;
    event.u.configureNotify.y = y;
    event.u.configureNotify.width = w;
    event.u.configureNotify.height = h;
    event.u.configureNotify.borderWidth = bw;
    event.u.configureNotify.override = xcs_override(pWin);
    DeliverEvents(pWin, &event, 1, NullWindow);

    if (mask & CWBorderWidth) {
	if (action == RESTACK_WIN)
	    action = MOVE_WIN;
	else if ((action == MOVE_WIN) &&
	    ((int) bw == (x - beforeX)) && ((int) bw == (y - beforeY)))
	    action = REBORDER_WIN;
	ChangeBorderWidth(pWin, bw);
    }
    if (action == MOVE_WIN)
	MoveWindow(pWin, x, y);
    else if (action == RESIZE_WIN)
	SlideAndSizeWindow(pWin, x, y, w, h);
    else if (mask & CWStackMode)
	ReflectStackChange(pWin, pSib);

    if (action != RESTACK_WIN)
	CheckCursorConfinement(pWin);

    return (Success);
#undef RESTACK_WIN
#undef MOVE_WIN
#undef RESIZE_WIN
#undef REBORDER_WIN
}


/******
 *
 * CirculateWindow
 *    For RaiseLowest, raises the lowest mapped child (if any) that is
 *    obscured by another child to the top of the stack.  For LowerHighest,
 *    lowers the highest mapped child (if any) that is obscuring another
 *    child to the bottom of the stack.  Exposure processing is performed
 *
 ******/

int
CirculateWindow(pParent, direction, client)
    REF         pParent;
    int         direction;
    ClientPtr   client;
{
    REF         pChild;
    REF         tmp;
    xEvent      event;
    XNCANVAS	cv, cvpar = (XNCANVAS) entity_addr(pParent);

    /*
     * NOTE:  this changed radically between R1 and merge time - the code
     * being used is from R1 - we may want to rewrite to use the new code
     */

    event.u.circulate.parent = xcs_wid(pParent);
    event.u.circulate.event = xcs_wid(pParent);
    event.u.u.type = CirculateRequest;

    if (direction == RaiseLowest) {

	if (!cvpar->childmaybemapped)
	    return (Success);

	cv = (XNCANVAS) cvpar->bottomchild;
	assign_ref(pChild, cvpar->bottomchild);

	/* find bottommost canvas that's obscured by anything above it */
	while (cv && (!cv->mapped || !cv_obscuredbysiblings(cv))) {
	    pChild = cv->next;
	    cv = (XNCANVAS) entity_addr(pChild);
	}

	if (!cv)
	    return (Success);

	event.u.circulate.place = PlaceOnTop;
	event.u.circulate.window = cv->xwindowstuff ? cv->wid : 0;
	if (MaySendEvent(pParent, &event,
	    SubstructureRedirectMask, client) == 1)
	    return (Success);

    	event.u.u.type = CirculateNotify;
    	DeliverEvents(pChild, &event, 1, NullWindow);

	cv_insertcanvasabove(cv, entity_addr(cvpar->topchild),
        canvas_get_x(cv), canvas_get_y(cv));

    } else if (direction == LowerHighest) {

	if (!cvpar->childmaybemapped)
	    return (Success);

	pChild = cvpar->topchild;
	cv = (XNCANVAS) entity_addr(pChild);

	/* find the topmost child that obscures anyone else */
	while (cv && (!cv->mapped || !cv_obscuressiblings(cv))) {
	    pChild = cv->prev;
	    cv = (XNCANVAS) entity_addr(pChild);
	}
	if (!cv)
	    return (Success);

	event.u.circulate.place = PlaceOnBottom;
	event.u.circulate.window = cv->xwindowstuff ? cv->wid : 0;
	if (MaySendEvent(pParent, &event,
	    SubstructureRedirectMask, client) == 1)
	    return (Success);

    	event.u.u.type = CirculateNotify;
    	DeliverEvents(pChild, &event, 1, NullWindow);

	cv_insertcanvasabove(cv, 0, canvas_get_x(cv), canvas_get_y(cv));

    } else
	return (BadValue);

    return (Success);
}

/*****
 *  ReparentWindow
 *****/

int
ReparentWindow(pWin, pParent, x, y, client)
    REF         pWin,
                pParent;
    short       x,
                y;
    ClientPtr   client;
{
    Bool        WasMapped = (Bool) cs_mapped(pWin);
    xEvent      event;
    SCREENINFO pScreen;
    REF         oldParent;
    unsigned    dummy,
                eventMask;

    oldParent = cs_parent(pWin);
    pScreen = cs_screeninfo(pWin);
    if (pScreen != cs_screeninfo(pParent))
	return (BadMatch);

    if (WasMapped)
	UnmapWindow(pWin);

    event.u.u.type = ReparentNotify;
    event.u.reparent.window = xcs_wid(pWin);
    event.u.reparent.parent = xcs_wid(pParent);
    event.u.reparent.x = x;
    event.u.reparent.y = y;
    event.u.reparent.override = xcs_override(pWin);
    DeliverEvents(pWin, &event, 1, pParent);

    cs_setparent(pWin, pParent);
    cs_insertcanvasabove(pWin, pWin,
			 x + xcs_borderwidth(pParent),
			 y + xcs_borderwidth(pParent));

    if (WasMapped) {
	(void) MapWindow(pWin, SEND_NOTIFICATION, client);
    }
    RecalculateDeliverableEvents(pParent);
    reparentCanvasMasks(pWin, oldParent);
    return (Success);
}

/*****
 * MapWindow
 *    If some other client has selected SubStructureReDirect on the parent
 *    and override-redirect is xFalse, then a MapRequest event is generated,
 *    but the window remains unmapped.  Otherwise, the window is mapped and a
 *    MapNotify event is generated.
 *****/

/*
 * sends out map events
 *
 * returns 0 if it wanted MapRequest, and nothing else should happen,
 * 1 otherwise
 */
send_mapevent(pWin, client)
    REF         pWin;
    ClientPtr   client;
{
    xEvent      event;
    REF         pParent;


    /*
     * have to check if its an X window - could have been hit by a
     * MapSubwindows
     */
    if (xcs_x(pWin) && !xcs_override(pWin)) {
	event.u.u.type = MapRequest;
	event.u.mapRequest.window = xcs_wid(pWin);
	pParent = cs_parent(pWin);
	event.u.mapRequest.parent = xcs_wid(pParent);

	if (MaySendEvent(pParent, &event,
			 SubstructureRedirectMask, client) == 1)
	    return 0;
    }
    event.u.u.type = MapNotify;
    if (xcs_x(pWin)) {
	event.u.mapNotify.window = xcs_wid(pWin);
	event.u.mapNotify.override = xcs_override(pWin);
    }
    DeliverEvents(pWin, &event, 1, NullWindow);

    return 1;
}

int
MapWindow(pWin, SendNotification, client)
    REF         pWin;
    ClientPtr   client;
{
    REF         pParent;

    if (cs_mapped(pWin))
	return (Success);

    /*
     * X root windows should always be mapped.
     */
    assert(!cs_isroot(pWin));

    /*
     * REMINDJDN
     * What does this dangerous looking comment below mean?
     */
    /* HELP  missing some of the event processing to parent */

    if (SendNotification) {
	if (send_mapevent(pWin, client) == 0)
	    return Success;
    }
    cs_map(pWin, 1);

    if (cs_ismapped(pWin))
	CheckCrossings(lastEventTime);

    return (Success);
}


/*****
 * MapSubwindows
 *    Performs a MapWindow all unmapped children of the window, in top
 *    to bottom stacking order.
 *****/

MapSubwindows(pWin, client)
    REF         pWin;
    ClientPtr   client;
{
    cs_mapsubwindows(pWin, send_mapevent, client);
}

/*****
 * UnmapSubwindows
 *    Performs an UnMapWindow request with the specified mode on all mapped
 *    children of the window, in bottom to top stacking order.
 *
 *    XXX: Should use the validation function, not mess with the clip lists
 *    directly, though this way is faster.
 *****/

UnmapSubwindows(pWin)
    REF         pWin;
{
    REF         pChild;
    extern REF  keyboard_focus;

    pChild = cs_bottomcanvas(cs_topchild(pWin));

    while (!is_ref_zero(pChild)) {

	if (cs_mapped(pChild))
	    cs_unmap(pChild, 1);

	if (equal_ref(pChild, keyboard_focus))
	    focus_invalid(pChild);

	pChild = cs_canvasabove(pChild);
    }
}

/*
 * if the window is inferior to a window owned by client_index
 *     reparent it to the closest ancestor such that it is not
 *     inferior to a window owned by client_index.
 * if the window is unmapped, map it.
 * See X Protocol Spec, chapter 11 (Connection Close).
 */
static void
DoRescue(client_index, pWin)
    int         client_index;
    REF         pWin;
{
    REF         pParent,
                pTmp;
    ClientPtr   client;

    client = xcs_client(pWin);
    zero_ref(pParent);
    /*
     * Find the closest ancestor pParent of pWin such that pParent is not
     * inferior to a window owned by client_index.
     */
    for (pTmp = cs_parent(pWin);
	    !is_ref_zero(pTmp);
	    pTmp = cs_parent(pTmp)) {
	if (CLIENT_ID(xcs_wid(pTmp)) == client_index)
	    zero_ref(pParent);
	else if (is_ref_zero(pParent))
	    pParent = pTmp;
    }
    if (!is_ref_zero(pParent) && !equal_ref(pParent, cs_parent(pWin))) {
	(void) ReparentWindow(pWin, pParent,
			      cs_xpos(pWin) - cs_xpos(pParent),
			      cs_ypos(pWin) - cs_ypos(pParent), client);
    }
    (void) MapWindow(pWin, SEND_NOTIFICATION, client);
}

/*
 * Resources for client whose index is client_index are being destroyed.
 * ClientPtr has already been freed.
 * For each window in its save set, do rescue.
 * See X Protocol Spec, chapter 11 (Connection Close).
 */
void
RescueSaveSet(client_index)
    int         client_index;
{

     ClientPtr client;
     REF pWin;
     int j;
     int numnow;

    client = clients[client_index];
    numnow = client->numSaved;

    for (j=0; j < numnow; j++) {
        pWin = client->saveSet[j];
        decref(pWin);
	DoRescue(client_index, pWin);
	}
    if (client->saveSet)
	xfree(client->saveSet);

    client->numSaved = 0;
    client->saveSet = (REF *)NULL;
}

/*
 * xcs_shapecanvas - reshapes canvas
 *
 * (called from CreateWindow, SlideAndSizeWindow and the SHAPE extension)
 */

xcs_shapecanvas(cv, x, y, w, h, bw, oldbw)
    XNCANVAS	cv;
    short       x,	/* top left corner of exterior part */
                y;	/* window relative to its parent */	
    unsigned short	w,	/* interior width & height */
                	h,
                	bw,
                	oldbw;
{
    extern void cv_mtranslate();
    static int init;
    static Static_Obj(limit, static struct class_SHAPE);
    static Static_Obj(innerbox, static struct class_SHAPE);
    static Static_Obj(outerbox, static struct class_SHAPE);
    static Static_Obj(innershape, static struct class_SHAPE);
    static Static_Obj(outershape, static struct class_SHAPE);
    RMATRIX matrix;
    int deltabw = bw - oldbw;
    int unmap_while_reshaping;
    SHAPE innerclip, outerclip;
    int oldw = canvas_get_width(cv), neww = w + 2*bw;
    int oldh = canvas_get_height(cv), newh = h + 2*bw;

    if (init == 0) {
	Static_Shape(&innerbox, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	Static_Shape(&outerbox, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	Static_Shape(&limit, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	Static_Shape(&innershape, SHAPE_GENERIC, 0);
	Static_Shape(&outershape, SHAPE_GENERIC, 0);
	init = 1;
    }
    if ((char *)canvas_get_transform(cv)) {
        float user_dx = 0.0, user_dy = 0.0;
        xnewscopy((char *)matrix, (char *)canvas_get_transform(cv),
        sizeof(RMATRIX));
	if ((matrix[1][1] < 0) && (newh != oldh)) {
            Write_3x2_Transform(cv_ScratchFloatTransform, matrix);
            cv_idtransform(cv_ScratchFloatTransform, 0.0,
	    (float)(newh-oldh), &user_dx, &user_dy);
        }
	if (deltabw || (int)user_dx || (int)user_dy)
            cv_mtranslate(matrix, user_dx + (float)deltabw,
            user_dy + (float)deltabw);
    } else {
        matrix[0][0] = 1;
        matrix[0][1] = 0;
        matrix[1][0] = 0;
        matrix[1][1] = 1;
        matrix[2][0] = bw;
        matrix[2][1] = bw;
    }

    Bound_Shape(&outerbox, 0, 0, neww, newh);
    outerclip = &outerbox;
    if (bw) {
	Bound_Shape(&innerbox, bw, bw, bw + w, bw + h);
	innerclip = &innerbox;
    } else
	innerclip = 0;

/*
 * outerclip and innerclip point at the default window shapes.
 */

#ifdef SHAPEEXT
    if (cv_optional(cv) && (cv_boundingshape(cv) || cv_clipshape(cv))) {
       /*
        * Make outerclip point at the right thing.
        */
	if (cv_boundingshape(cv)) {
            if (deltabw)
	        Translate_Shape(cv_boundingshape(cv), deltabw, deltabw);
	    Copy_Shape(cv_boundingshape(cv), &outershape, 0, 0);
	    Intersect_Shape(&outershape, &outerbox, &outershape);
	    outerclip = &outershape;
	}
	/*
	 * Make innerclip point at the right thing.
	 */
	if (cv_clipshape(cv)) {
            if (deltabw)
	        Translate_Shape(cv_clipshape(cv), deltabw, deltabw);
	    Copy_Shape(cv_clipshape(cv), &innershape, 0, 0);
	    if (innerclip)
		Intersect_Shape(&innershape, innerclip, &innershape);
	    Intersect_Shape(&innershape, outerclip, &innershape);
	    innerclip = &innershape;
	} else if (innerclip) {
	    Intersect_Shape(outerclip, innerclip, &innershape);
	    innerclip = &innershape;
	}
    }
#endif

    if (((short)(Get_Shape(outerclip, SHAPE_XMIN) + x) >
        (short)(Get_Shape(outerclip, SHAPE_XMAX) + x)) ||
        ((short)(Get_Shape(outerclip, SHAPE_YMIN) + y) >
        (short)(Get_Shape(outerclip, SHAPE_YMAX) + y))) {
        if (x < 0)
            Bound_Shape(&limit, 0, 0, 32767, 32767 - y);
        else if (y < 0)
            Bound_Shape(&limit, 0, 0, 32767 - x, 32767);
        else
            Bound_Shape(&limit, 0, 0, 32767 - x, 32767 - y);
        Intersect_Shape(outerclip, &limit, outerclip);
        Translate_Shape(outerclip, x, y);
        if (innerclip) {
            Intersect_Shape(innerclip, &limit, innerclip);
            Translate_Shape(innerclip, x, y);
	}
    } else {
        Translate_Shape(outerclip, x, y);
        if (innerclip)
            Translate_Shape(innerclip, x, y);
    }

    /*
     * hack for MOTIF (Cadence) Menus which invalidate their
     * savebehind when you move them...
     */
    unmap_while_reshaping = (cv->mapped && cv->saveback);

    if (unmap_while_reshaping)
	cv_unmap(cv, 1, 0, 0, 0);

    cv_setcanvasshape(cv, outerclip, innerclip,
    x, y, neww, newh, matrix, deltabw);

    if (unmap_while_reshaping)
	cv_map(cv, 1);

    if (cv->mapped)
	CheckCrossings(lastEventTime);
}


REF
xcs_createpixmap(pScreen, w, h, depth, visDepth)
    SCREENINFO     pScreen;
    int         w,
                h,
                depth,		/* raster depth */
                visDepth;	/* visual depth */
{
    REF         pMap;
    REF         pGC;
    GRAPHICS_CONTEXT	gcont;
    CONTEXT	ctx;

    pGC = GetScratchGC(visDepth, pScreen);
    if (is_ref_zero(pGC)) {
       zero_ref(pMap);
    }
    else {
      pMap = cs_create_orphan_canvas(depth, visDepth, w, h, pScreen);

      if (!is_ref_zero(pMap)) { 
          xcs_setdrawableonly(pGC, gcont, ctx, pMap);
      }

      FreeScratchGC(pGC);
    }

    return pMap;
}


#ifdef DEBUG
/* static vars - useful for counters in dbx */

static long win_counter0,
            win_counter1,
            win_counter2,
            wincounter3;

/* X debugging routines for calling from dbx */
xcs_dump_pixmap(pWin)
    REF         pWin;
{
    Printf("type: %s\n", (xcs_type(pWin) == DRAWABLE_WINDOW)
		? "Window"
		: "Pixmap (other)");
    Printf("screen: 0x%x\n", cs_screeninfo(pWin));
}

xcs_dump_window(pWin)
    REF         pWin;
{
    Printf( "Id: %d\n", xcs_wid(pWin));
    Printf( "BorderWidth: %d\n", xcs_borderwidth(pWin));
    Printf( "Backpixel: %d\n", xcs_backpixel(pWin));
    Printf( "BorderPixel: %d\n", xcs_borderpixel(pWin));
    Printf( "BackMap: 0x%x\n", xcs_backmap(pWin));
    Printf( "BorderMap: 0x%x\n", xcs_bordermap(pWin));
}

#endif	/* DEBUG */

/*
 * builds and inits the optional window struct
 */
Bool
MakeWindowOptional(cv)
    REF	cv;
{
    WindowOpt	*opt;

    assert (!xcs_optional(cv));

    if (xcs_optional(cv))
	return TRUE;
    opt = (WindowOpt *) palloc(NO_POOL, sizeof(WindowOpt));
    MA_create(interpreter_family, x_window_optional, sizeof(WindowOpt));
    if (!opt)
	return FALSE;
    xcs_optional(cv) = opt;
    xcs_setbackingbitplanes(cv, ~0L);
    xcs_setbackingpixel(cv, 0);
    xcs_setproperties(cv, NULL);
    xcs_setpassivegrabs(cv, NULL);
#ifdef XINPUT
	xcs_setinputmasks(cv, 0);
	xcs_setothereventmasks(cv, NULL);
#endif XINPUT
#ifdef MULTIBUF
    xcs_setresizeafter(cv, NULL);
#endif MULTIBUF
#ifdef SHAPEEXT
    xcs_setboundingshape(cv, NULL);
    xcs_setclipshape(cv, NULL);
#endif SHAPEEXT
    return TRUE;
}

/*
 * see if the optional is still needed.  if not, free it
 */
CheckWindowOptionalNeed(cv)
    REF	cv;
{
    WindowOpt	*opt;

    if (cs_isroot(cv))
	return;

    /* we avoid the macros since we know these fields are here,
     * and there's no reason to keep checking
     * (it also makes debugging far simpler)
     */
    opt = xcs_optional(cv);

    assert(opt);

    if (opt->backingBitPlanes != ~0L)
	return;
    if (opt->backingPixel != 0)
	return;
    if (opt->userProps != NULL)
	return;
    if (opt->passiveGrabs != NULL)
	return;
#ifdef XINPUT
    if (opt->inputMasks != NULL)
        return;
#endif
    /* if we got this far, we don't need it */
    DisposeWindowOptional(cv);
}

/*
 * get rid of optional struct
 */
DisposeWindowOptional(cv)
    REF	cv;
{
    assert(xcs_optional(cv));
    /*
     * Assert that all memory pointed to by this optional
     * structure has been freed.  This list should be added too
     * as other structures are linked into WindowOptional.
     */
    assert(!xcs_properties(cv) && !xcs_passivegrabs(cv));

    if (!xcs_optional(cv))
	return;

#ifdef SHAPEEXT
    /*
     * Clean up SHAPE data
     */
    if (xcs_boundingshape(cv)) {
	cs_destroyshape(xcs_boundingshape(cv));
    }
    if (xcs_clipshape(cv)) {
	cs_destroyshape(xcs_clipshape(cv));
    }
#endif
    pfree(xcs_optional(cv));
    MA_destroy(interpreter_family, x_window_optional, sizeof(WindowOpt));
    xcs_optional(cv) = NULL;
}

static int
setxrootpattern_prim(ee)
    struct execution_environment *ee;
{
    struct object *bool;
    REF pWin;
    DISPLAYINFO displayinfo;
    extern SCREENINFO cs_get_screen_from_myNum();
    SCREENINFO pScreen;
    int i;	

    /* bool => - */

    check_ostackunderflow(1);

    bool = &ee->ostack_ptr[-1];

    if (bool->type != boolean_type) {
	declare_error(typecheck);
    }

    displayinfo = cs_displayinfo();
    for (i = 0; i < displayinfo->numScreens; i++) {
	pScreen = cs_get_screen_from_myNum(i);
	pWin = pScreen->canvases;

        if (xcs_backgroundstate(pWin) == BackgroundPixmap)
	    decref(xcs_backmap(pWin));

	if (bool->value.boolean) {
	    MakeRootTile(pWin);
	} else {
	    xcs_backgroundstate(pWin) = None;
        }
    }

    adj_ostack(-1);
    JUMP_OLD;
}


/* parent resourceid inputagent /newXcavnas Xcanvas */
/* parent colormap resourceid inputagent /newXcavnas Xcanvas */

static int
newXcanvas_prim(ee)
    struct execution_environment *ee;
{
    int		argcount;
    Window      wid;
    REF         pParent, pWin;
    RCANVAS	parent;
    int		result;
    int         depth;
    ClientPtr   client, NewClient();
    struct object	*client_ref;
    DICT	*id;
    XID		vList[2];
    COLORMAP	cmap;
    struct execution_environment *input_agent;
    VisualID    visualid = CopyFromParent;

    /* canvastype              integertype processtype => canvastype */
    /* canvastype colormaptype integertype processtype => canvastype */

    check_ostackunderflow(3);
    if (ee->ostack_ptr[-1].type != process_type) {
	declare_error(typecheck);
    }
    if (ee->ostack_ptr[-2].type != integer_type) {
	declare_error(typecheck);
    }
    if (ee->ostack_ptr[-3].type == colormap_type) {
	check_ostackunderflow(4);
	if (ee->ostack_ptr[-4].type != xn_canvas_type) {
	    declare_error(typecheck);
	}
	argcount = -4;
	cmap = cmap_ref(getref(&ee->ostack_ptr[-3]));   
	if (CMAP_IS_ZOMBIE(cmap)) {
	    declare_error(typecheck);
	}
        visualid = cmap->pVisual->vid;
    } else if (ee->ostack_ptr[-3].type == xn_canvas_type) {
	argcount = -3;
	cmap = NULL;
    } else {
	declare_error(typecheck);
    }

    input_agent = (struct execution_environment *)
	entity_addr(ee->ostack_ptr[-1]);
    wid = ee->ostack_ptr[-2].value.integer;
    pParent = getref(&ee->ostack_ptr[argcount]);

    if (input_agent->process_state == zombie_process) {
	declare_error(invalidaccess);
    }
    if (input_agent->xcid == 0) {
	declare_error(invalidaccess);
    }

    client = clients[input_agent->xcid];
    assert(client);
    assert(equal_ref(client->input_agent, getref(&ee->ostack_ptr[-1])));

    if (!LegalNewID(wid, client)) {
	declare_error(invalidaccess);
    }

    parent = rcv_ref(pParent);

    if (cmap == NULL)  {
      depth = canvas_get_visDepth(parent);

      if (depth == 4) {
	if (!getenv("ALLOW_NEWS_4BIT_CANVASES")) {  /* for testing */
	  declare_error(typecheck);
	}
      }
      *vList = None;
      pWin = CreateWindow(wid, pParent, 0, 0, 1, 1, 0, InputOutput,
	   CWBackPixmap, vList, depth, client, visualid, &result);
    } else {
      depth = visual_get_visDepth(cmap->pVisual);

      if (depth == 4) {
	if (!getenv("ALLOW_NEWS_4BIT_CANVASES")) {  /* for testing */
	  declare_error(typecheck);
	}
      }

      vList[0] = 0;
      vList[1] = cmap->mid;

      pWin = CreateWindow(wid, pParent, 0, 0, 1, 1, 0, InputOutput,
             CWBorderPixel|CWColormap, vList, depth, client, visualid,&result);
    }

    if (!is_ref_zero(pWin)) {
	xev_handle_stuff *xevh;
	REF r;
	XNCANVAS xcv;

	xcv = (XNCANVAS)entity_addr(pWin);
	xcv->from_newXcanvas = 1;

        incref(pWin);
	r = pWin;
	soften(&r);
	AddREFResource(wid, RT_WINDOW, r);

	xevh = xcs_xevh(pWin);
	M_ZEROALL(&xevh->asyncinterest->nameMask);
	M_ZEROALL(&xevh->asyncinterest->actionMask);
	buildCanvasMasks(pWin, FALSE, xevh->asyncinterest);
    } else {
	if (result == BadAlloc) {
	    declare_error(VMerror);
	} else {
	    declare_error(invalidaccess);
	}
    }

    object_decref(&ee->ostack_ptr[-1]);		/* decref process */
    object_decref(&ee->ostack_ptr[argcount]);	/* decref parent */
    if (cmap)
	object_decref(&ee->ostack_ptr[-3]);	/* decref cmap */
    adj_ostack(argcount + 1);
    set_object_from_ref(&ee->ostack_ptr[-1], pWin);
    JUMP_OLD;
}


void
initialize_x_window()
{
    define_X_operator("setxrootpattern", setxrootpattern_prim);
    define_X_operator("newXcanvas", newXcanvas_prim);
}
