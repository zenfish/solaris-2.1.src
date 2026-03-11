#ident "@(#)events.c	24.27 92/01/27 LIBX11DIX SMI"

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


/************************************************************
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

********************************************************/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <X11/X.h>
#define NEED_EVENTS
#define NEED_REPLIES
#include <X11/Xproto.h>
#include <NeWS/PostScript.h>
#include <X11server/misc.h>
#include <X11server/resource.h>
#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/cursorstr.h>
#include <X11server/cache.h>
#include <NeWS/environ.h>
#include <X11server/grabs.h>
#include <X11server/input.h>
#include <nucleus/account.h>

#ifdef DEBUG
RCANVAS
rcanvas_of(ref)
REF ref;
{
	assert((ref).type == xn_canvas_type || (ref).type == null_type);
	return (RCANVAS)(entity_addr((ref)));
}
#else
#define rcanvas_of(ref) 					     \
	((RCANVAS)(entity_addr((ref))))
#endif

/* REMINDRCM -- this should be defined in X11server/input.h */
#define POINTER_ALLFLAGS                0

#define LASTEVENT	OwnerGrabButtonMask		/* Last til X12... */
#define ALLEVENTMASKS 	(LASTEVENT | LASTEVENT - 1)

extern fract lastEventX, lastEventY;
extern short eventq_last_x, eventq_last_y;
extern REF ConstrainCanvas;
extern REF WindowTable[];

extern XNCANVAS motionHintCanvas;

extern struct object redistribute_keyword;
extern struct object mappingnotify_keyword;

extern void (* EventSwapVector[]) ();
extern void (* ReplySwapVector[256]) ();
extern void CopySwap32Write(), SwapTimeCoordWrite();

extern void WriteEventsToClient();
extern Mask EventMaskForClient();
extern void osi_setcursorposition();

/*
 * REMIND this is bad, but how do we find out how
 * many buttons are on the mouse
 */
#define NUM_BUTTONS 3

BYTE PointerMap[NUM_BUTTONS+1];
int ButtonMask[NUM_BUTTONS+1];


/* ARGSUSED */
void
ConfineCursorToWindow(Win, x, y)
    REF  Win;
    int  x, y;
{
    extern int canvas_include_point();

    assert(Win.type == xn_canvas_type || is_ref_zero(Win));
    ConstrainCanvas = Win;
    if (!is_ref_zero(Win) && !canvas_include_point(Win, x, y))
        osi_setcursorposition(cs_screeninfo(Win), x, y);
    return;
}

static int
canvas_include_point(win, x, y)
REF	 win;
int	 x;
int	 y;
{
    int	win_x, win_y; 				

    /*
     * Adjust x and y to screen coordinates.
     */
    x -= cs_xrelpos(cs_screeninfo(win)->canvases);
    y -= cs_yrelpos(cs_screeninfo(win)->canvases);

    win_x = cs_xpos(win);
    win_y = cs_ypos(win);

    if (x >= win_x && y >= win_y && 		
        x < (win_x + cs_width(win)) &&		
	y < (win_y + cs_height(win))) {		
	    return 1;				
    } else {					
	return 0;				
    }						
}


void
DefineInitialRootWindow(win)
    REF win;
{
    return;
}


int
ProcWarpPointer(client)
    ClientPtr client;
{
    REF		dest;
    int		x, y;
    SCREENINFO newScreen;
    SCREENINFO currentScreen;
    REF cv;

    REQUEST(xWarpPointerReq);

    REQUEST_SIZE_MATCH(xWarpPointerReq);
    dest = NULLREF;
    if (stuff->dstWid != None) {
	dest = LookupWindow(stuff->dstWid, client);
	if (is_ref_zero(dest))
	    return BadWindow;
    }

    /*
     * Get the physical location of the pointer relative
     * to the current screen that it is in.
     */
    x = eventq_last_x;
    y = eventq_last_y;
    cv = cs_locatecanvasinglobalroot(x, y);
    currentScreen = cs_screeninfo(cv);
    x -= cs_xrelpos(currentScreen->canvases);
    y -= cs_yrelpos(currentScreen->canvases);

    if (stuff->srcWid != None) {
        REF source;
	int winX, winY;
	int bw;

	source = LookupWindow(stuff->srcWid, client);
	if (is_ref_zero(source))
	    return BadWindow;
	bw = xcs_x(source) ? xcs_borderwidth(source): 0;
	winX = cs_xpos(source) + bw;
	winY = cs_ypos(source) + bw;

        /*
         * Note: The MIT sample server has a bug where they
	 * don't check to see if the pointer's current screen
	 * is the same as the screen of the source window.
         */
	if (currentScreen != cs_screeninfo(source) ||
	    (x < (winX + stuff->srcX)) ||
	    (y < (winY + stuff->srcY)) ||
	    ((stuff->srcWidth != 0) &&
	     (winX + stuff->srcX + (int)stuff->srcWidth < x)) ||
	    ((stuff->srcHeight != 0) &&
	     (winY + stuff->srcY + (int)stuff->srcHeight < y)) ||
	    (!cs_point_in_visiblecanvas(source, x, y, 0)))
	    return Success;
    }

    if (!is_ref_zero(dest)) {
        int bw;
        
	bw = xcs_x(dest)? xcs_borderwidth(dest): 0;
	x = cs_xpos(dest) + bw;
	y = cs_ypos(dest) + bw;
	newScreen = cs_screeninfo(dest);
    } else
	newScreen = currentScreen;
    x += stuff->dstX;
    y += stuff->dstY;

    if (x < 0)
	x = 0;
    else if (x >= cs_scrn_width(newScreen))
	x = cs_scrn_width(newScreen) - 1;
    if (y < 0)
	y = 0;
    else if (y >= cs_scrn_height(newScreen))
	y = cs_scrn_height(newScreen) - 1;

    if (newScreen == currentScreen) {
	osi_setcursorposition(newScreen, x + cs_xrelpos(newScreen->canvases),
	    y + cs_yrelpos(newScreen->canvases));

    } else if (is_ref_zero(ConstrainCanvas)) {
	osi_setcursorposition(newScreen, x + cs_xrelpos(newScreen->canvases),
	    y + cs_yrelpos(newScreen->canvases));
    }

    return Success;
}


#define AtMostOneClient \
	(SubstructureRedirectMask | ResizeRedirectMask | ButtonPressMask)

void
RecalculateDeliverableEvents(Win)
    REF Win;
{
    XWindowStuff *others;
    register xev_handle_stuff *xevh;

    others = xcs_x(Win);
    others->eventMask = 0;
    for (xevh = others->xevh; xevh; xevh = xevh->next)
	others->eventMask |= xevh->eventMask;
    return;
}

int
OtherClientGone(Win, id)
    REF   Win;
    XID   id;
{
    register xev_handle_stuff **next;
    register xev_handle_stuff *other;
    REF xin;

    for (next = &xcs_xevh(Win); *next; next = &((*next)->next)) {
	if ((other = *next)->resource == id) {
	    *next = other->next;
	    if (other->syncinterest) {
	        remove_old_interest(other->syncinterest, Win, TRUE);
	        assign_ref(xin, other->syncinterest);
	        decref(xin); decref(xin);
	    }
	    remove_old_interest(other->asyncinterest, Win, TRUE);
	    assign_ref(xin, other->asyncinterest);
	    decref(xin); decref(xin);
	    pfree(other);
	    MA_adjust(interpreter_family, x_client, 
		0 - sizeof(xev_handle_stuff));
	    RecalculateDeliverableEvents(Win);
	    return(Success);
	}
    }
    osi_server_shutdown(SHUTDOWN_ABORT, "client not on event list",
					"events.c:OtherClientGone()");
    /*NOTREACHED*/
}

xev_handle_stuff *
MakeClientXevStuff(Win, client)
    REF Win;
    ClientPtr client;
{
    register xev_handle_stuff *xevh, *evtmp;

    evtmp = xevh = xcs_xevh(Win);
    while (xevh && xevh->client != client)
	xevh = xevh->next;

    if (!xevh) {
	xevh=(xev_handle_stuff *)palloc(X_server_pool,sizeof(xev_handle_stuff));
	MA_adjust(interpreter_family, x_client, sizeof(xev_handle_stuff));
	memset((char *)xevh, 0, sizeof(xev_handle_stuff));
	xevh->client = client;
	xevh->next = evtmp;
	xcs_xevh(Win) = xevh;
        if (xcs_client(Win) != client) {
	    xevh->resource = FakeClientID(client->index);
	    incref(Win);
	    AddREFResource(xevh->resource, RT_OTHERCLIENT, Win);
        }
	if (client != serverClient)
	    AddClientMessageInt(xevh->client, Win);
    }

    return xevh;
}

int
EventSelectForWindow(Win, client, mask, xevh, oldmask)
	REF 	  Win;
	ClientPtr client;
	Mask 	  mask;
	xev_handle_stuff **xevh;
	Mask	  *oldmask;
{
    Mask check;
    register xev_handle_stuff *others;

    if (mask & (~ALLEVENTMASKS))
	return BadValue;

    check = (mask & AtMostOneClient);
    if (check & xcs_allmask(Win))
    {				       /* It is illegal for two different
				          clients to select on any of the
				          events for AtMostOneClient. However,
				          it is OK, for some client to
				          selecting again on one of those
				          events.  */
	for (others = xcs_xevh(Win); others; others = others->next) {
	    if ((others->client != client) && (check & others->eventMask))
		return BadAccess;
	}
    }

    *xevh = MakeClientXevStuff(Win, client);
    *oldmask = (*xevh)->eventMask;
    (*xevh)->eventMask = mask;

    if (((XNCANVAS) entity_addr(Win) == motionHintCanvas) &&
	(mask & PointerMotionHintMask) &&
	!((*oldmask) & PointerMotionHintMask) &&
	!is_grabbed(PTR_ID))
	motionHintCanvas = (XNCANVAS) 0;
    RecalculateDeliverableEvents(Win);
    return Success;
}

/* ARGSUSED */
int
EventSuppressForWindow(Win, client, mask, oldmask)
    REF			Win;
    ClientPtr		client;
    Mask		mask;
    Mask			*oldmask;
{
    XWindowStuff *xw;

#define DEVICEEVENTS \
    (KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | \
     PointerMotionMask | Button1MotionMask | Button2MotionMask | \
     Button3MotionMask | Button4MotionMask | Button5MotionMask | \
     ButtonMotionMask)

    if (mask & (~DEVICEEVENTS))
	return BadValue;

    xw = xcs_x(Win);
    *oldmask = xw->suppressMask;
    xw->suppressMask = mask;
    return Success;

#undef DEVICEEVENTS
}


int
ProcSetInputFocus(client)
    ClientPtr       client;
{
    extern unsigned keyboard_focus_revert;
    TimeStamp	time;
    REF		focusWin;

    REQUEST(xSetInputFocusReq);

    REQUEST_SIZE_MATCH(xSetInputFocusReq);
    focusWin = NULLREF;
    if ((stuff->revertTo != RevertToParent) &&
	(stuff->revertTo != RevertToPointerRoot) &&
	(stuff->revertTo != RevertToNone)) {
	client->errorValue = stuff->revertTo;
	return BadValue;
    }

    switch (stuff->focus) {
      case None:
	zero_ref(focusWin);
	break;
      case PointerRoot:
	focusWin = getref(&redistribute_keyword);
	break;
      default:
	focusWin = LookupWindow(stuff->focus, client);
	if (is_ref_zero(focusWin))
	    return BadWindow;
	else if (!cs_viewable(focusWin))
	    return (BadMatch);
	break;
    }

    time = (stuff->time == CurrentTime) ? 
			currentTime : ClientTimeToServerTime(stuff->time);

    if (setkeyboardfocus(focusWin, time, FALSE))
	keyboard_focus_revert = stuff->revertTo;

    return Success;
}

int
ProcGetInputFocus(client)
    ClientPtr       client;
{
    REQUEST(xReq);
    struct object   obj;
    xGetInputFocusReply *reply;
    extern unsigned keyboard_focus_revert;
    extern REF keyboard_focus;

    REQUEST_SIZE_MATCH(xReq);

    GetReply(GetInputFocus, reply);
    reply->type = X_Reply;
    reply->sequenceNumber = client->sequence;
    reply->length = 0;
    reply->revertTo = keyboard_focus_revert;

    switch (keyboard_focus.type) {
        case null_type:
            reply->focus = None;
            break;
        case name_type:
            reply->focus = PointerRoot;
            break;
        case xn_canvas_type:
            reply->focus = x_event_window(keyboard_focus);
            break;
    }

    SwapReply(GetInputFocus, reply);
    return Success;
}


void
InitEvents()
{
    PointerMap[0] = 0;
    PointerMap[1] = 1;
    PointerMap[2] = 2;
    PointerMap[3] = 3;
    ButtonMask[0] = 0;
    ButtonMask[1] = Button1Mask;
    ButtonMask[2] = Button2Mask;
    ButtonMask[3] = Button3Mask;
}

/*
 * n-sqared algorithm. n < 255 and don't want to copy the whole thing and
 * sort it to do the checking. How often is it called? Just being lazy?
 */
static Bool
BadDeviceMap(buff, length, low, high, errval)
    BYTE *buff;
    int length;
    unsigned low, high;
    XID *errval;
{
    int     i, j;

    for (i = 0; i < length; i++)
	if (buff[i])		       /* only check non-zero elements */
	{
	    if ((low > buff[i]) || (high < buff[i]))
	    {
		*errval = buff[i];
		return TRUE;
	    }
	    for (j = i + 1; j < length; j++)
		if (buff[i] == buff[j])
		{
		    *errval = buff[i];
		    return TRUE;
		}
	}
    return FALSE;
}


void
SendMappingNotify(request, firstKeyCode, count)
    CARD8 request, count;
    KeyCode firstKeyCode;
{
    register int i, maxclient;
    xEvent event;
    register ClientPtr client;

    event.u.u.type = MappingNotify;
    event.u.mappingNotify.request = request;

    if (request == MappingKeyboard) {
	event.u.mappingNotify.firstKeyCode = firstKeyCode;
	event.u.mappingNotify.count = count;
    }

    /* 0 is the server client */
    maxclient = currentMaxClients;
    for (i = 1; i < maxclient; i++) {
	struct execution_environment *ip;

	client = clients[i];
	/*
	 * This used to test (client && !client->clientGone)
	 * but it was the only remaining use of clientGone.
	 * So to save space, I zapped clientGone from clientRec.
	 * You can get the same info out of the input agent, it's
	 * just a bit less accessible, but that's what the complicated
	 * test here is about.
	 * There's one other place where this test takes place.
	 * It's in ProcKillClient, but it separates the tests for
	 * priv and ia (correctness) from the tests for ip and zombie_process
	 * (closed in a Retained closedown mode), so it doesn't pay to
	 * macroize yet.
	 */
	if (client && client->clientXInitDone
	&& (ip = (struct execution_environment *)
			entity_addr(client->input_agent))
	&&  ip->process_state != zombie_process) {
	     event.u.u.sequenceNumber = client->sequence;
	     WriteEventsToClient(client, 1, &event);
	}
    }
}


SendNeWSMappingNotify(keyword_ptr)
    struct object *keyword_ptr;
{
    struct object evt;
    struct corpus *ev;

    createevent(&evt);   
    ev = corpus_of(getref(&evt));
    if (!ev) {
	return -1;
    }
    ev->corpus.event.name = mappingnotify_keyword;
    ev->corpus.event.action = *keyword_ptr;
    enqueueEvent(getref(&evt), FALSE);
}


ProcSetPointerMapping(client)
    ClientPtr client;
{
    REQUEST(xSetPointerMappingReq);
    BYTE *map;
    xSetPointerMappingReply rep;
    register int i;

    REQUEST_AT_LEAST_SIZE(xSetPointerMappingReq);
    if (stuff->length != (sizeof(xSetPointerMappingReq) + stuff->nElts + 3)>>2)
        return BadLength;
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.success = MappingSuccess;
    map = (BYTE *)&stuff[1];

    if (stuff->nElts != NUM_BUTTONS)
        return BadValue;

    if (BadDeviceMap(&map[0], (int)stuff->nElts, 1, 255, &client->errorValue))
        return BadValue;
    for (i=0; i < (int)stuff->nElts; i++)
        if ((PointerMap[i + 1] != map[i]) &&
                get_mod_mask((struct object *) 0) & ButtonMask[i+1])
        {
            rep.success = MappingBusy;
            WriteReplyToClient(client, sizeof(xSetPointerMappingReply), &rep);
            return Success;
        }

    for (i = 0; i < (int)stuff->nElts; i++)
        PointerMap[i + 1] = map[i];
    SendMappingNotify(MappingPointer, 0, 0);
    WriteReplyToClientViaEvent(client, sizeof(xSetPointerMappingReply), &rep);
    return Success;
}     

int
ProcGetPointerMapping(client)
    ClientPtr client;
{
    xGetPointerMappingReply rep;
    REQUEST(xReq);

    REQUEST_SIZE_MATCH(xReq);
    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.nElts = NUM_BUTTONS;
    rep.length = (CARD32)(rep.nElts + (4-1))/4;
    WriteReplyToClient(client, sizeof(xGetPointerMappingReply), &rep);
    WriteToClient(client, rep.nElts, (char *)&PointerMap[1]);
    return Success;
}     

int
Ones(mask)                /* HACKMEM 169 */
    Mask mask;
{
    Mask y;

    y = (mask >> 1) &033333333333;
    y = mask - y - ((y >>1) & 033333333333);
    return (((y + (y >> 3)) & 030707070707) % 077);
}

int
ProcChangePointerControl(client)
    ClientPtr client;
{
    int mouse;
    int num,denom,thresh;
    REQUEST(xChangePointerControlReq);

    REQUEST_SIZE_MATCH(xChangePointerControlReq);
    if (stuff->doAccel) {
	if (stuff->accelNum == -1)
            num = DEFAULT_ACCEL_NUM;
	else if (stuff->accelNum < 0) {
	    client->errorValue = stuff->accelNum;
	    return BadValue;
	} else
            num = stuff->accelNum;

	if (stuff->accelDenum == -1)
            denom = DEFAULT_ACCEL_DENOM;
	else if (stuff->accelDenum <= 0) {
	    client->errorValue = stuff->accelDenum;
	    return BadValue;
	} else
            denom = stuff->accelDenum;
    }
    if (stuff->doThresh) {
	if (stuff->threshold == -1)
            thresh = DEFAULT_THRESHOLD;
	else if (stuff->threshold <= 0) {
	    client->errorValue = stuff->threshold;
	    return BadValue;
	} else
            thresh = stuff->threshold;
    }

    if ((mouse = findfirstenvironment(pointer_type)) < 0)
        return(BadValue);                       /* not the correct error */

    currentenvironment[mouse].env.ptr.accelNum = num;
    currentenvironment[mouse].env.ptr.accelDenom = denom;
    currentenvironment[mouse].env.ptr.threshold = thresh;

    osi_devicecontrol(mouse, POINTER_ALLFLAGS);

    return Success;
} 

int
ProcGetPointerControl(client)
    ClientPtr client;
{
    register int mouse;
    REQUEST(xReq);
    xGetPointerControlReply rep;

    REQUEST_SIZE_MATCH(xReq);
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;

    mouse = findfirstenvironment(pointer_type);
    if (mouse < 0)
        return BadValue;                /* not the correct thing to return */

    rep.threshold = currentenvironment[mouse].env.ptr.threshold;
    rep.accelNumerator = currentenvironment[mouse].env.ptr.accelNum;
    rep.accelDenominator = currentenvironment[mouse].env.ptr.accelDenom;

    WriteReplyToClient(client, sizeof(xGenericReply), &rep);
    return Success;
}

/*
 * REMINDJDN
 * Need to take a closer look at this for multi-screen.
 * It *may* be broken.
 */
int
ProcQueryPointer(client)
    ClientPtr client;
{
    xQueryPointerReply *rep;
    REF 	Win;
    REF 	cv;
    int 	x,y;
    int		bw;

    REQUEST(xResourceReq);	 /* do error checking */

    REQUEST_SIZE_MATCH(xResourceReq);
    Win = LookupWindow(stuff->id, client);
    if (is_ref_zero(Win))
	return BadWindow;

    motionHintCanvas = (XNCANVAS) 0;

    GetReply(QueryPointer, rep);
    rep->type = X_Reply;
    rep->sequenceNumber = client->sequence;
    rep->length = 0;
    rep->child = None;
    rep->mask = get_mod_mask((struct object *) 0);


    /*
     * Get the logical position of the mouse and
     * convert x and y into root window coordinates.
     */
    x = floorfr(lastEventX);
    y = floorfr(lastEventY);
    cv = CanvasUnderMouse;
    rep->root = xcs_wid(WindowTable[cs_screeninfo(cv)->myNum]);
    x -= cs_xrelpos(cs_screeninfo(cv)->canvases);
    y -= cs_yrelpos(cs_screeninfo(cv)->canvases);
    rep->rootX = x;
    rep->rootY = y;

    if (cs_screeninfo(cv) == cs_screeninfo(Win)) {
        rep->sameScreen = xTrue;
	bw = xcs_x(Win) ? xcs_borderwidth(Win): 0;
	rep->winX = x - (cs_xpos(Win) + bw);
	rep->winY = y - (cs_ypos(Win) + bw);
        for (; !is_ref_zero(cv); cv = cs_parent(cv))
            if (equal_ref(cs_parent(cv), Win)) {
                rep->child = xcs_wid(cv);
                break;
            }
    } else {
	rep->sameScreen = xFalse;
	rep->winX = 0;
	rep->winY = 0;
    }
    SwapReply(QueryPointer, rep);
    return(Success);    
}

/* This define is taken from extension.c and must be consistent with it.
	This is probably not the best programming practice. PRH */

#define EXTENSION_EVENT_BASE  64
int
ProcSendEvent(client)
    ClientPtr client;
{
    extern int lastEvent; 		/* Defined in extension.c */
    extern REF	CanvasUnderMouse;
    extern int disableSynthetic;
    REF 	Win, tWin, focus, get_currentinputfocus();
    REQUEST(xSendEventReq);

    REQUEST_SIZE_MATCH(xSendEventReq);

    /* The client's event type must be a core event type or one defined by an
	extension. */

    if ( ! ((stuff->event.u.u.type < LASTEvent) || 
	((EXTENSION_EVENT_BASE  <= stuff->event.u.u.type) &&
	((int)stuff->event.u.u.type < lastEvent))) ) {
        client->errorValue = stuff->event.u.u.type;
	return BadValue;
    }

    if ((stuff->eventMask & ~ALLEVENTMASKS)) {
	client->errorValue = stuff->eventMask;
	return BadValue;
    }

    zero_ref(focus);
    if (stuff->destination == PointerWindow)
	Win = CanvasUnderMouse;
    else if (stuff->destination == InputFocus) {
	Win = get_currentinputfocus();
	if (is_ref_zero(Win))			/* None */
	    return Success;
	else if (Win.type == name_type) {	/* PointerRoot */
	    assert(equal_ref(redistribute_keyword, Win));
	    Win = CanvasUnderMouse;
	} else {				/* Window */
	    /*
	     * If the Focus window contains the pointer,
	     * send to the pointer window.
	     */
	    focus = Win;
	    tWin = CanvasUnderMouse;
	    while (!is_ref_zero(tWin)) {
		if (equal_ref(tWin, Win)) {
		    Win = CanvasUnderMouse;
		    break;
		}
		tWin = cs_parent(tWin);
	    }
	}
    } else
	Win = LookupWindow(stuff->destination, client);
    if (is_ref_zero(Win)) {
	client->errorValue = stuff->destination;
	return BadWindow;
    }
    if (!disableSynthetic)
	stuff->event.u.u.type |= SYNTHETIC_BIT;
    for (;!is_ref_zero(Win); Win = cs_parent(Win))
    {
	if (x_send_client_message(Win, stuff->eventMask,
	    stuff->destination == InputFocus, &stuff->event))
	    break;
	if (!stuff->propagate
	||  (stuff->destination == InputFocus && equal_ref(focus, Win))
	||  !xcs_x(Win)	/* probably a NeWS client */
	|| (stuff->eventMask && !(stuff->eventMask &= ~xcs_suppmask(Win))))
	    break;
    }
    return Success;
}


/* Call this whenever some window at or below pWin has changed geometry */

/*ARGSUSED*/
void
CheckCursorConfinement(Win)
    REF Win;
{
    RCANVAS confineto_cv, screen_cv;
    SHAPE confineto_shape, screen_shape;
    int	x, y, onscreen;

    /*
     * if (is_pointer_grabbed && is_pointer_confined_to_a_window)
     *     if (is_off_the_screen(Win))
     *        release_grab(POINTER_GRAB)
     *     else if (is_pointer_confined_to(Win) OR
     *              is_pointer_confined_to_descendant_of(Win, ConfineToWindow)
     *         warp the cursor into ConfineToWindow
     */

    confineto_cv = rcanvas_of(ConstrainCanvas);
    if ( /* is_grabbed(PTR_ID) && */
		confineto_cv) {
	screen_cv = rcanvas_of(confineto_cv->screeninfo->canvases);
	screen_shape = &screen_cv->outerclip;

	/* get coordinates of confineto canvas relative to screen */
	confineto_shape = &confineto_cv->outerclip;
	x = canvas_get_x(screen_cv) + canvas_get_screenposx(confineto_cv)
				    - canvas_get_x(confineto_cv);
	y = canvas_get_y(screen_cv) + canvas_get_screenposy(confineto_cv)
				    - canvas_get_y(confineto_cv);
	Translate_Shape(confineto_shape, x, y);
	onscreen = (int)Overlap_Shape(confineto_shape, screen_shape);
	Translate_Shape(confineto_shape, -x, -y);

	if (! onscreen)
	    deactivate_grab(PTR_ID, lastEventTime);
        else if (equal_ref(Win, ConstrainCanvas) ||
		 IsParent(Win, ConstrainCanvas)) {
	    x = floorfr(lastEventX);
	    y = floorfr(lastEventY);
	    osi_setcursorposition(cs_screeninfo(Win), x, y);
        }
    }
}

static int
IsParent(win1, win2)
    REF win1, win2;
{
    RCANVAS cv1, cv2, p;

    /* if win1 is an ancestor of win2 return 1 else return 0 */

    cv1 = rcanvas_of(win1);
    cv2 = rcanvas_of(win2);

    if (! cv2)
	return 0;

    for (p=rcanvas_of(cv2->parent); p; p=rcanvas_of(p->parent)) {
	if (p == cv1)
	    return 1;
    }
    return 0;
}

Mask
EventMaskForClient(win, client, allMask)
    REF		win;
    ClientPtr	client;
    Mask	*allMask;
{
    xev_handle_stuff	*other;

    *allMask = xcs_allmask(win);
    for (other = xcs_xevh(win); other; other = other->next) {
	if (other->client == client)
	    return other->eventMask;
    }
    return 0;
}


int
ProcRecolorCursor(client)
    ClientPtr client;
{
    REF 	cursor;
    REQUEST(xRecolorCursorReq);
    struct packedcolor	fg, bg;

    REQUEST_SIZE_MATCH(xRecolorCursorReq);
    cursor = REFLookupIDByType(stuff->cursor, RT_CURSOR);
    if (is_ref_zero(cursor)) {
	client->errorValue = stuff->cursor;
	return (BadCursor);
    }

    /* Convert from X11 16-bit color space to CScript 8-bit color space. */

    fg.type = 0;
    fg.red = stuff->foreRed >> 8;
    fg.green = stuff->foreGreen >> 8;
    fg.blue = stuff->foreBlue >> 8;

    bg.type = 0;
    bg.red = stuff->backRed >> 8;
    bg.green = stuff->backGreen >> 8;
    bg.blue = stuff->backBlue >> 8;

    cs_recolorcursor(cursor, &fg, &bg);
    return (Success);
}

int
ProcGetMotionEvents(client)
    ClientPtr client;
{
    REF pWin;
    register MotionBuf *mbuf;
    xTimecoord *coords;
    extern MotionBuf motion_buf[];
    extern int motion_head;
    xGetMotionEventsReply *rep;
    int i, xmin, xmax, ymin, ymax;
    int cv_x, cv_y;
    unsigned long nEvents;
    TimeStamp start, stop;
    unsigned short border;
    REQUEST(xGetMotionEventsReq);

    REQUEST_SIZE_MATCH(xGetMotionEventsReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
        return BadWindow;

    start = (stuff->start == CurrentTime) ?
			currentTime : ClientTimeToServerTime(stuff->start);

    stop = (stuff->stop == CurrentTime) ?
			currentTime : ClientTimeToServerTime(stuff->stop);

    if (CompareTimeStamps(&start, &stop) == LATER)
        return Success;
    if (CompareTimeStamps(&start, &currentTime) == LATER)
        return Success;
    if (CompareTimeStamps(&stop, &currentTime) == LATER)
        stop = currentTime;

    motionHintCanvas = (XNCANVAS) 0;

    border = xcs_borderwidth(pWin);
    mbuf = (MotionBuf *) ALLOCATE_LOCAL(MOTIONBUFFERSIZE * sizeof(MotionBuf));
    coords =
	(xTimecoord *) ALLOCATE_LOCAL(MOTIONBUFFERSIZE * sizeof(xTimecoord));
    if (!mbuf || !coords)
	return BadAlloc;

    xnewscopy(mbuf, &motion_buf[motion_head],
	(MOTIONBUFFERSIZE - motion_head) * sizeof(MotionBuf));
    xnewscopy(&mbuf[MOTIONBUFFERSIZE - motion_head], &motion_buf[0],
	motion_head * sizeof(MotionBuf));

    xmin = cs_xpos(pWin);
    ymin = cs_ypos(pWin);
    xmax = xmin + cs_width(pWin);
    ymax = ymin + cs_height(pWin);

    nEvents = 0;
    for (i = 0; i < MOTIONBUFFERSIZE; i++) {
	if (CompareTimeStamps(&mbuf[i].time, &start) != EARLIER
	    		&&  CompareTimeStamps(&mbuf[i].time, &stop) != LATER) {

	    cs_screentocanvas(pWin, mbuf[i].x, mbuf[i].y, &cv_x, &cv_y);
            if ((xmin <= cv_x) && (cv_x < xmax) &&
                    (ymin <= cv_y) && (cv_y < ymax)) {
		coords[nEvents].x = (short) cv_x - border;
		coords[nEvents].y = (short) cv_y - border;
		coords[nEvents].time = TSTOMILLI(mbuf[i].time);
		nEvents++;
	    }
	}
    }

    GetReply(GetMotionEvents, rep);
    rep->type = X_Reply;
    rep->sequenceNumber = client->sequence;
    rep->nEvents = 0;
    rep->length = (nEvents * sizeof(MotionBuf)) >> 2;
    rep->nEvents = nEvents;
    SwapReply(GetMotionEvents, rep);
    if (nEvents)
    {
        client->pSwapReplyFunc = SwapTimeCoordWrite;
        WriteSwappedDataToClient(client, nEvents * sizeof(xTimecoord),
                                 (char *)coords);
    }
    DEALLOCATE_LOCAL(coords);
    DEALLOCATE_LOCAL(mbuf);
    return Success;
}
