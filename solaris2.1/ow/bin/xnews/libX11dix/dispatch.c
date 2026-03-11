#ident "@(#)dispatch.c	24.68 92/10/08 LIBX11DIX SMI"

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
#define NEED_REPLIES
#define NEED_EVENTS
#include <X11/Xproto.h>
#include <X11server/windowstr.h>
#include <X11server/dixfontstr.h>
#include <X11server/gcstruct.h>
#include <X11server/osstruct.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <cscript/cs_cmapst.h>
#include <X11server/cursorstr.h>
#include <cscript/cscript.h>
#include <X11server/opaque.h>
#include <X11server/input.h>
#include <cscript/servermd.h>
#include <X11server/cache.h>

#include <X11server/xcsmacros.h>
#include <X11server/dixutil.h>
#include <nucleus/time.h>
#include <nucleus/account.h>

int nextFreeClientID = 1;
extern REF WindowTable[];
extern xConnSetupPrefix connSetupPrefix;
extern char *ConnectionInfo;
extern void ProcessInputEvents();
extern Atom MakeAtom();
extern char *NameForAtom();
extern void SaveScreens();
extern void QueryFont();
extern void FreeFontRecord();
extern void NotImplemented();

/* graphics calls */
extern void	xcs_putimage();
extern void	xcs_polylines();
extern void	xcs_polypoints();
extern void	xcs_polysegments();
extern void	xcs_polyrectangle();
extern void	xcs_polyarc();
extern void	xcs_polyfill();
extern void	xcs_imagetext();
extern void	xcs_copyarea();
extern void	xcs_copyplane();
extern void	xcs_clear();

extern int	xcs_text();

extern void	cs_getxfontinfo();

extern TimeStamp ScreenSaverTime;
extern TimeStamp ScreenSaverInterval;
extern int  ScreenSaverBlanking;
extern int  ScreenSaverAllowExposures;
extern TimeStamp defaultScreenSaverTime;
extern TimeStamp defaultScreenSaverInterval;
extern int  defaultScreenSaverBlanking;
extern int  defaultScreenSaverAllowExposures;
extern int connBlockScreenStart;
extern struct execution_environment *grabbingClient;

extern REF	get_nearest_X11_parent();

extern int (* ProcVector[256]) ();
extern int (* SwappedProcVector[256]) ();
extern void (* EventSwapVector[]) ();
extern void (* ReplySwapVector[256]) ();
extern void Swap32Write(), SLHostsExtend(), SQColorsExtend(), WriteSConnectionInfo();
extern void WriteSConnSetupPrefix();
void KillAllClients();
extern int X11();

/* Various of the DIX function interfaces were not designed to allow
 * the client->errorValue to be set on BadValue and other errors.
 * Rather than changing interfaces and breaking untold code we introduce
 * a new global that dispatch can use.
 */
XID clientErrorValue;   /* REMIND this is a kludge */


void 
FlushClientCaches(id)
    XID id;
{
    register int i;
    register ClientPtr client;
    register int maxclients = currentMaxClients;

    if(clients[CLIENT_ID(id)] == NullClient)
        return ;
    for (i=0; i < maxclients; i++) {
        client = clients[i];
	if (client != NullClient) {
            if (client->lastDrawableID == id) {
                client->lastDrawableID = INVALID;
                client->lastDrawable = NULLREF;
            } else if (client->lastGCID == id) {
                client->lastGCID = INVALID;
                client->lastGC = NULLREF;
            }
        }
    }
}

/*ARGSUSED*/
int
ProcBadRequest(client)
    ClientPtr client;
{
    return (BadRequest);
}

extern int Ones();

int
ProcCreateWindow(client)
    register ClientPtr client;
{
    REF pParent, pWin;
    REQUEST(xCreateWindowReq);
    int result = Success;
    int len;
#ifdef SYSV
    Window tmpwid = stuff->wid;
#endif

    REQUEST_AT_LEAST_SIZE(xCreateWindowReq);

    LEGAL_NEW_RESOURCE(stuff->wid, client); 
    pParent = LookupWindow(stuff->parent, client);
    if (is_ref_zero(pParent))
        return BadWindow;
    len = stuff->length -  (sizeof(xCreateWindowReq) >> 2);
    if (Ones(stuff->mask) != len)
        return BadLength;
    if (!stuff->width || !stuff->height) {
        client->errorValue = 0;
        return BadValue;
    }
    pWin = CreateWindow(stuff->wid, pParent, stuff->x,
			      stuff->y, stuff->width, stuff->height, 
			      stuff->borderWidth, (unsigned short)stuff->class,
			      (Mask)stuff->mask, (XID *) &stuff[1], 
			      (int)stuff->depth, 
			      client, stuff->visual, &result);
    if (!is_ref_zero(pWin))
#ifdef SYSV
        if (!AddREFResource(tmpwid, RT_WINDOW, pWin))
                return BadAlloc;
#else
        if (!AddREFResource(stuff->wid, RT_WINDOW, pWin))
                return BadAlloc;
#endif
    if (client->noClientException != Success)
        return(client->noClientException);
    else
        return(result);
}


int
ProcChangeWindowAttributes(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xChangeWindowAttributesReq);
    register int result;
    int len;

    REQUEST_AT_LEAST_SIZE(xChangeWindowAttributesReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    len = stuff->length - (sizeof(xChangeWindowAttributesReq) >> 2);
    if (len != Ones(stuff->valueMask))
        return BadLength;
    result =  ChangeWindowAttributes(pWin, 
				  stuff->valueMask, 
				  (XID *) &stuff[1], 
				  client);
    if (client->noClientException != Success)
        return(client->noClientException);
    else
        return(result);
}

int
ProcGetWindowAttributes(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow(stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    GetWindowAttributes(pWin, client);
    return(client->noClientException);
}

int
ProcDestroyWindow(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow(stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    if (!cs_isroot(pWin))
	FreeResource(stuff->id, RT_NONE);
    return(client->noClientException);
}

int
ProcDestroySubwindows(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow(stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    DestroySubwindows(pWin);
    return(client->noClientException);
}

int
ProcChangeSaveSet(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xChangeSaveSetReq);
    register result;

    REQUEST_SIZE_MATCH(xChangeSaveSetReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    if (client->clientAsMask == (CLIENT_BITS(xcs_wid(pWin))))
        return BadMatch;
    if ((stuff->mode == SetModeInsert) || (stuff->mode == SetModeDelete)) {
        result = AlterSaveSetForClient(client, pWin, stuff->mode);
	if (client->noClientException != Success)
	    return(client->noClientException);
	else
            return(result);
    } else {
        client->errorValue = stuff->mode;
	return( BadValue );
    }
}

int
ParentInferior(pWin, pParent)
    REF pWin, pParent;
{
    if (entity_addr(pWin) == NULL)
	return(FALSE);
    else if ((entity_addr(pWin) == entity_addr(pParent)) ||
	ParentInferior(cs_prev(pWin), pParent) ||
	ParentInferior(cs_topchild(pWin), pParent))
	return(TRUE);
    else
	return(FALSE);
}

int
ProcReparentWindow(client)
    register ClientPtr client;
{
    REF pWin, pParent;
    REQUEST(xReparentWindowReq);
    register int result;

    REQUEST_SIZE_MATCH(xReparentWindowReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    pParent = LookupWindow(stuff->parent, client);
    if (is_ref_zero(pParent))
        return(BadWindow);
    if (entity_addr(pWin) == entity_addr(pParent))
	return(BadMatch);
    if (ParentInferior(cs_topchild(pWin), pParent))
	return(BadMatch);
    if (cs_screeninfo(pWin) != cs_screeninfo(pParent))
        return (BadMatch);
    if ((xcs_backgroundstate(pWin) == ParentRelative) &&
	(cs_visual_depth(pParent) != cs_visual_depth(pWin)))
	return (BadMatch);

    result = ReparentWindow(pWin, pParent, 
	(short)stuff->x, (short)stuff->y, client);
    if (client->noClientException != Success)
	return(client->noClientException);
    else
	return(result);
}

int
ProcMapWindow(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow(stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    (void) MapWindow(pWin, SEND_NOTIFICATION, client);
           /* update cache to say it is mapped */
    return(client->noClientException);
}

int
ProcMapSubwindows(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow( stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    MapSubwindows(pWin, client);
           /* update cache to say it is mapped */
    return(client->noClientException);
}

int
ProcUnmapWindow(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow( stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    (void) UnmapWindow(pWin);
           /* update cache to say it is unmapped */
    return(client->noClientException);
}

int
ProcUnmapSubwindows(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow( stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    UnmapSubwindows(pWin);
    return(client->noClientException);
}

int
ProcConfigureWindow(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xConfigureWindowReq);
    register int result;
    int len;

    REQUEST_AT_LEAST_SIZE(xConfigureWindowReq);
    pWin = LookupWindow( stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    len = stuff->length - (sizeof(xConfigureWindowReq) >> 2);
    if (Ones((Mask)stuff->mask) != len)
        return BadLength;
    result =  ConfigureWindow(pWin, (Mask)stuff->mask, (XID *) &stuff[1], 
			      client);
    if (client->noClientException != Success)
        return(client->noClientException);
    else
        return(result);
}

int
ProcCirculateWindow(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xCirculateWindowReq);
    int	err;

    REQUEST_SIZE_MATCH(xCirculateWindowReq);
    if ((stuff->direction != RaiseLowest) &&
	(stuff->direction != LowerHighest)) {
        client->errorValue = stuff->direction;
        return BadValue;
    }
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    err = CirculateWindow(pWin, (int)stuff->direction, client);
    if (err != Success)
	return err;
    else
	return(client->noClientException);
}

int
ProcGetGeometry(client)
    register ClientPtr client;
{
    xGetGeometryReply *rep;
    REF pDraw;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pDraw = LOOKUP_DRAWABLE(stuff->id, client);
    if (is_ref_zero(pDraw)) {                /* can be inputonly */
	pDraw = LookupWindow(stuff->id, client);
        if (is_ref_zero(pDraw))
            return (BadDrawable);
    }

    GetReply(GetGeometry, rep);
    rep->type = X_Reply;
    rep->length = 0;
    rep->sequenceNumber = client->sequence;
    rep->root = xcs_wid(WindowTable[cs_screeninfo(pDraw)->myNum]);

    if (xcs_type(pDraw) == DRAWABLE_PIXMAP) {
	REF pPixmap;

	pPixmap = pDraw;
	rep->x = rep->y = rep->borderWidth = 0;
	rep->width = cs_width(pPixmap);
	rep->height = cs_height(pPixmap);
	rep->depth = cs_visual_depth(pPixmap);
    } else {
        rep->borderWidth = xcs_x(pDraw) ? xcs_borderwidth(pDraw) : 0;
	if (!cs_isroot(pDraw))	{
            rep->x = cs_xrelpos(pDraw) -
	        (xcs_x(cs_parent(pDraw)) ? 
		    xcs_borderwidth(cs_parent(pDraw)) : 0);
            rep->y = cs_yrelpos(pDraw) -
	        (xcs_x(cs_parent(pDraw)) ? 
		    xcs_borderwidth(cs_parent(pDraw)) : 0);
	} else	{
	    rep->x = rep->y = 0;
	}
        rep->width = cs_width(pDraw) - 2 * rep->borderWidth;
        rep->height = cs_height(pDraw) - 2 * rep->borderWidth;
	if (cs_transparent(pDraw))
	    rep->depth = 0;
	else
	    rep->depth = cs_visual_depth(pDraw);
    }
    SwapReply(GetGeometry, rep);
    return(client->noClientException);
}

int
ProcQueryTree(client)
    register ClientPtr client;
{

    xQueryTreeReply *reply;
    unsigned int numChildren = 0;
    REF pChild, pWin;
    /* note that this is Window, not WindowRec - these are XIDs */
    Window  *childIDs = (Window *)NULL;
    REQUEST(xResourceReq);
    REF tmp;
    pointer data;

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = LookupWindow(stuff->id, client);
    if (is_ref_zero(pWin))
        return(BadWindow);

/*
 * count only windows that still have an ID.  they can be in the
 * tree, and 'complete', but if they're officially removed, they won't
 * be found in the resource table, and any actions performed on them
 * by a client after a QueryTree will fail.
 */
    for (pChild = cs_topchild(pWin); !is_ref_zero(pChild);
					pChild = cs_canvasbelow(pChild))
	if (xcs_realwid(pChild))
            numChildren++;


    GetReplyWithData(QueryTree, reply, (numChildren * sizeof(Window)), data);
    childIDs = (Window *) data;
    reply->type = X_Reply;
    reply->root = xcs_wid(WindowTable[cs_screeninfo(pWin)->myNum]);
    reply->sequenceNumber = client->sequence;
    if (!cs_isroot(pWin)) {
	tmp = get_nearest_X11_parent(pWin);
	reply->parent = xcs_wid(tmp);
    } else
        reply->parent = (Window)None;

    if (numChildren) {
	int curChild = 0;

        for (pChild = cs_bottomcanvas(cs_topchild(pWin)); !is_ref_zero(pChild); 
	  pChild = cs_canvasabove(pChild))
	    if (xcs_realwid(pChild))
		childIDs[curChild++] = xcs_wid(pChild);
    }

    reply->nChildren = numChildren;
    reply->length = (numChildren * sizeof(Window)) >> 2;

    SwapReply(QueryTree, reply);
    if (numChildren && client->swapped)
	Swap32(client, numChildren * sizeof(Window), childIDs);

    return(client->noClientException);
}

int
ProcInternAtom(client)
    register ClientPtr client;
{
    Atom atom;
    char *tchar;
    REQUEST(xInternAtomReq);

    REQUEST_FIXED_SIZE(xInternAtomReq, stuff->nbytes);
    /* bool check */
    if (stuff->onlyIfExists != xTrue && stuff->onlyIfExists != xFalse) {
	client->errorValue = stuff->onlyIfExists;
	return BadValue;
    }
    tchar = (char *) &stuff[1];
    atom = MakeAtom(tchar, (int)stuff->nbytes, !stuff->onlyIfExists);
    if (atom != BAD_RESOURCE) {
	xInternAtomReply *reply;

	GetReply(InternAtom, reply);
	reply->type = X_Reply;
	reply->length = 0;
	reply->sequenceNumber = client->sequence;
	reply->atom = atom;
	SwapReply(InternAtom, reply);
	return(client->noClientException);
    } else
	return (BadAlloc);
}

int
ProcGetAtomName(client)
    register ClientPtr client;
{
    char *str;
    pointer data;
    xGetAtomNameReply *reply;
    int len;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    if (str = (char *)NameForAtom(stuff->id)) {
	len = strlen(str);
	GetReplyWithData(GetAtomName, reply, len, data);

	reply->type = X_Reply;
	reply->length = (len + 3) >> 2;
	reply->sequenceNumber = client->sequence;
	reply->nameLength = len;
	xnewscopy(data, str, len);
	SwapReply(GetAtomName, reply);
	return(client->noClientException);
    } else { 
	client->errorValue = stuff->id;
	return (BadAtom);
    }
}

int 
ProcDeleteProperty(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xDeletePropertyReq);
    int result;

    REQUEST_SIZE_MATCH(xDeletePropertyReq);
    pWin = LookupWindow(stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    if (ValidAtom(stuff->property)) {
	result = DeleteProperty(pWin, stuff->property);
        if (client->noClientException != Success)
            return(client->noClientException);
	else
	    return(result);
    } else {   
        client->errorValue = stuff->property;
	return (BadAtom);
    }
}


int
ProcSetSelectionOwner(client)
    register ClientPtr client;
{
    REF pWin;
    REQUEST(xSetSelectionOwnerReq);
    register struct object *optop;
    TimeStamp time;

    REQUEST_SIZE_MATCH(xSetSelectionOwnerReq);

    time = (stuff->time == CurrentTime) ? GetCurrentTime() : 
					ClientTimeToServerTime(stuff->time);
    /* If the client's time stamp is in the future relative to the server's
        time stamp, do not set the selection, just return success. */
    if (CompareTimeStamps(&time, &currentTime) == LATER)
        return Success;
    if (stuff->window != None) {
        pWin = LookupWindow(stuff->window, client);
        if (is_ref_zero(pWin))
            return(BadWindow);
    } else
        pWin = NULLREF;
    if (!ValidAtom(stuff->selection)) {
        client->errorValue = stuff->selection;
        return (BadAtom);
    }

    if (overflow_check(current_process, 3))
	return BadAlloc;

    optop = current_process->ostack_ptr;

    if (TimeStampToTimeObj(optop, &time) == VMerror_error_code)
	 return BadAlloc;

    set_object_from_ref(optop + 1, pWin);
    incref(pWin);

    set_integer_object(optop + 2, stuff->selection);
    current_process->ostack_ptr += 3;

    setselection_keyword.executable = TRUE;
    if (!ExecuteDoIt(current_process, &setselection_keyword))
	return BadImplementation;

    return (client->noClientException);
}

int
ProcGetSelectionOwner(client)
    register ClientPtr client;
{
    REQUEST(xResourceReq);
    xGetSelectionOwnerReply reply;
    register struct object *optop;

    REQUEST_SIZE_MATCH(xResourceReq);

    if (!ValidAtom(stuff->id)) {
        client->errorValue = stuff->id;
        return (BadAtom); 
    }

    if (overflow_check(current_process, 1))
	return BadAlloc;

    optop = current_process->ostack_ptr;

    set_integer_object(optop, stuff->id);
    current_process->ostack_ptr++;

    getselection_keyword.executable = TRUE;
    if (!ExecuteDoIt(current_process, &getselection_keyword))
	return BadImplementation;

    reply.type = X_Reply;
    reply.sequenceNumber = client->sequence;
    reply.length = 0;

    if (underflow_check(current_process, 1)) {
        /* BUG FIXED: ProcGetSelectionOwner didn't check ostack underflow */
        return BadImplementation;
    }

    optop = current_process->ostack_ptr;

    if (optop[-1].type == null_type)
	reply.owner = None;
    else if (optop[-1].type == xn_canvas_type) {
	assert(xcs_x(optop[-1]));
	reply.owner = xcs_wid(optop[-1]);
    } else {
        /* BUG FIXED: ProcGetSelectionOwner didn't handle all types of result */
        return BadImplementation;
    }

    object_decref(&optop[-1]);
    current_process->ostack_ptr--;

    WriteReplyToClient(client, sizeof(xGetSelectionOwnerReply), &reply);
    return Success;
}

int
ProcConvertSelection(client)
    register ClientPtr client;
{
    Bool paramsOkay = TRUE;
    REF pWin;
    REQUEST(xConvertSelectionReq);
    register struct object *optop;
    TimeStamp time;

    REQUEST_SIZE_MATCH(xConvertSelectionReq);
    pWin = LookupWindow(stuff->requestor, client);
    if (is_ref_zero(pWin))
        return(BadWindow);

    paramsOkay = (ValidAtom(stuff->selection) && ValidAtom(stuff->target));
    if (stuff->property != None)
	paramsOkay &= ValidAtom(stuff->property);

    if (!paramsOkay) {
        client->errorValue = stuff->property;
        return (BadAtom);
    }

    if (overflow_check(current_process, 5))
	return BadAlloc;

    optop = current_process->ostack_ptr;

    if( stuff->time == CurrentTime )
        time.wsec = time.fsec = 0;
    else
        time = ClientTimeToServerTime(stuff->time);

    if (TimeStampToTimeObj(optop, &time) == VMerror_error_code)
        return BadAlloc;

    set_object_from_ref(optop + 1, pWin);
    incref(pWin);
    set_integer_object(optop + 2, stuff->property);
    set_integer_object(optop + 3, stuff->target);
    set_integer_object(optop + 4, stuff->selection);
    current_process->ostack_ptr += 5;

    convertselection_keyword.executable = TRUE;
    if (!ExecuteDoIt(current_process, &convertselection_keyword))
	return BadImplementation;

    return Success;
}

int
ProcGrabServer(client)
    register ClientPtr client;
{
#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;

    if (sh_wg_wlist)
        sh_wg_lockall((RASTER) 0);
#endif
    set_server_run_priority(system_priority);
    grabbingClient =
	(struct execution_environment *) entity_addr(client->input_agent);
    return(client->noClientException);
}

int
ProcUngrabServer(client)
    register ClientPtr client;
{
#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
#endif
    REQUEST(xReq);
    REQUEST_SIZE_MATCH(xReq);
#ifdef WINDOWGRABBER
    if (sh_wg_wlist)
        sh_wg_unlockall((RASTER) 0);
#endif
    set_server_run_priority(user_priority);
    grabbingClient = (struct execution_environment *) 0;
    return(client->noClientException);
}

int
ProcTranslateCoords(client)
    register ClientPtr client;
{
    REQUEST(xTranslateCoordsReq);

    REF pWin, pDst;
    xTranslateCoordsReply *rep;

    REQUEST_SIZE_MATCH(xTranslateCoordsReq);
    pWin = LookupWindow(stuff->srcWid, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    pDst = LookupWindow(stuff->dstWid, client);
    if (is_ref_zero(pDst))
        return(BadWindow);

    GetReply(TranslateCoords, rep);
    rep->type = X_Reply;
    rep->length = 0;
    rep->sequenceNumber = client->sequence;
    if (cs_screeninfo(pWin) != cs_screeninfo(pDst)) {
	rep->sameScreen = xFalse;
        rep->child = None;
	rep->dstX = rep->dstY = 0;
    } else {
	INT16 x, y;
	int bw;

	rep->sameScreen = xTrue;
	rep->child = None;
	/* computing absolute coordinates -- adjust to destination later */
	bw = xcs_x(pWin) ? xcs_borderwidth(pWin): 0;
	x = (cs_xpos(pWin) + bw) + stuff->srcX;
        y = (cs_ypos(pWin) + bw) + stuff->srcY;
        pWin = cs_topchild(pDst);
	/*
	 * see if the point is within a child window
	 */
	while (!is_ref_zero(pWin)) {
	    int cx = cs_xpos(pWin);
	    int cy = cs_ypos(pWin);
	    if (cs_mapped(pWin)
	    && (x >= cx)
            && (x < cx + cs_width(pWin))
            && (y >= cy)
            && (y < cy + cs_height(pWin))

#ifdef SHAPEEXT
	       /*
		* an extra check is done to see if the point is within
		* the bounds of a shaped canvas
		*/
	    && (!isshapedcanvas(pWin) ||
		PointIn_Shape(canvas_get_outerclip(rcv_ref(pWin)),
		x - cx, y - cy))
#endif

	    ) {
		rep->child = xcs_wid(pWin);
		pWin = NULLREF;
	    } else
		pWin = cs_canvasbelow(pWin);
	}
	/* adjust to destination coordinates */
	bw = xcs_x(pDst) ? xcs_borderwidth(pDst): 0;
        rep->dstX = x - (cs_xpos(pDst) + bw);
        rep->dstY = y - (cs_ypos(pDst) + bw);
    }
    SwapReply(TranslateCoords, rep);
    return(client->noClientException);
}

int
ProcOpenFont(client)
    register ClientPtr client;
{
    REF pFont;
    REQUEST(xOpenFontReq);

    REQUEST_FIXED_SIZE(xOpenFontReq, stuff->nbytes);
    client->errorValue = stuff->fid;
    LEGAL_NEW_RESOURCE(stuff->fid, client);

    pFont = OpenFont(stuff->nbytes, (char *)&stuff[1]);
    if (!is_ref_zero(pFont)) {
	assert(refcount_of(pFont) > 0);
	if (!AddREFResource(stuff->fid, RT_FONT, pFont))
	    return (BadAlloc);
	return(client->noClientException);
    } else
	return (BadName);
}

int
ProcCloseFont(client)
    register ClientPtr client;
{
    REF pFont;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pFont = REFLookupIDByType(stuff->id, RT_FONT);
    if (!is_ref_zero(pFont))		/* id was valid */ {
        FreeResource(stuff->id, RT_NONE);
	return(client->noClientException);
    } else {
        client->errorValue = stuff->id;
        return (BadFont);
    }
}

int
ProcQueryFont(client)
    register ClientPtr client;
{
    xQueryFontReply	*reply;
    REF pFont;
    REF pGC;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    client->errorValue = stuff->id;		/* EITHER font or gc */
    pFont = REFLookupIDByType(stuff->id, RT_FONT);
    if (is_ref_zero(pFont)) {
	  /* can't use VERIFY_GC because it might return BadGC */
	pGC = REFLookupIDByType(stuff->id, RT_GC);
        if (is_ref_zero(pGC)) {
            client->errorValue = stuff->id;
            return(BadFont);     /* procotol spec says only error is BadFont */
        }
	pFont = cs_currentfont(pGC);
	assert(refcount_of(pFont) > 1); /* gc and fontdict refer to it */
    }
    {
	XFONT_INFO	fInfo;
	int		nprotoxcistructs = 0;
	int		rlength;
	cs_getxfontinfo(pFont, &fInfo);
        nprotoxcistructs = (
           fInfo.maxBounds.rightSideBearing == 
	       fInfo.minBounds.rightSideBearing &&
           fInfo.maxBounds.leftSideBearing == 
	       fInfo.minBounds.leftSideBearing &&
           fInfo.maxBounds.descent == 
	       fInfo.minBounds.descent &&
           fInfo.maxBounds.ascent == 
	       fInfo.minBounds.ascent &&
           fInfo.maxBounds.characterWidth == 
	       fInfo.minBounds.characterWidth) ?
                0 : fInfo.nCharsInfo;

	rlength = sizeof(xQueryFontReply) +
	             fInfo.nFontProps * sizeof(xFontProp)  +
		     nprotoxcistructs * sizeof(xCharInfo);

	reply = (xQueryFontReply *)ALLOCATE_LOCAL(rlength);
	if(!reply)
	    return(BadAlloc);

	reply->type = X_Reply;
	reply->length = (rlength - sizeof(xGenericReply)) >> 2;
	reply->sequenceNumber = client->sequence;
	QueryFont( pFont, reply, nprotoxcistructs);
        WriteReplyToClient(client, rlength, reply);
	DEALLOCATE_LOCAL(reply);
	return(client->noClientException);
    }
}

int
ProcQueryTextExtents(client)
    register ClientPtr client;
{
    REQUEST(xQueryTextExtentsReq);
    xQueryTextExtentsReply *reply;
    REF pFont;
    REF pGC;
    TEXTEXTENT_INFO	info;
    short length;

    REQUEST_AT_LEAST_SIZE(xQueryTextExtentsReq);

    pFont = REFLookupIDByType(stuff->fid, RT_FONT);
    if (is_ref_zero(pFont)) {
        pGC = REFLookupIDByType(stuff->fid, RT_GC);
        if (is_ref_zero(pGC)) {
            client->errorValue = stuff->fid;
            return(BadFont);
  	}
	pFont = cs_currentfont(pGC);
    }
    length = stuff->length - (sizeof(xQueryTextExtentsReq) >> 2);
    length = length << 1;
    if (stuff->oddLength)	{
	if (length == 0)
	    return(BadLength);
        length--;
    }
    cs_ctextextent(pFont, (char *)&stuff[1], length, &info);

    GetReply(QueryTextExtents, reply);
    reply->type = X_Reply;
    reply->length = 0;
    reply->sequenceNumber = client->sequence;
    reply->drawDirection = info.drawDirection;
    reply->fontAscent = info.fontAscent;
    reply->fontDescent = info.fontDescent;
    reply->overallAscent = info.overallAscent;
    reply->overallDescent = info.overallDescent;
    reply->overallWidth = info.overallWidth;
    reply->overallLeft = info.overallLeft;
    reply->overallRight = info.overallRight;
    SwapReply(QueryTextExtents, reply);
    return(client->noClientException);
}

int
ProcListFonts(client)
    register ClientPtr client;
{
    xListFontsReply *reply; 
    FontPathPtr fpr;
    int stringLens, i;
    char *bufptr, *bufferStart;
    pointer data;
    int length;
    REQUEST(xListFontsReq);

    REQUEST_FIXED_SIZE(xListFontsReq, stuff->nbytes);

    if (!(fpr = ExpandFontNamePattern( current_pool, (int)stuff->nbytes, 
			      (char *)&stuff[1], (int)stuff->maxNames)))
	return BadAlloc;
    stringLens = 0;
    for (i=0; i<fpr->npaths; i++)
        stringLens += fpr->length[i];

    length = (stringLens + fpr->npaths + 3) >> 2;
    GetReplyWithData(ListFonts, reply, (length << 2), data);
    bufptr = (char *) data;
    reply->type = X_Reply;
    reply->length = length;
    reply->nFonts = fpr->npaths;
    reply->sequenceNumber = client->sequence;

    if (fpr->npaths > 0) {
	for (i=0; i<fpr->npaths; i++) {
            *bufptr++ = fpr->length[i];
            xnewscopy(bufptr, fpr->paths[i], fpr->length[i]);
            bufptr += fpr->length[i];
	}
    }
    SwapReply(ListFonts, reply);
    FreeFontRecord(fpr);
    return(client->noClientException);
}

int
ProcListFontsWithInfo(client)
    register ClientPtr client;
{
    register xListFontsWithInfoReply *reply;
    xListFontsWithInfoReply last_reply;
    REF pfont;
    XFONT_INFO finfo;
    register FontPathPtr fpaths;
    register char **path;
    register int n, *length;
    int rlength;
    pointer buffer;
    REQUEST(xListFontsWithInfoReq);

    REQUEST_FIXED_SIZE(xListFontsWithInfoReq, stuff->nbytes);

    zero_ref(pfont);

    if (!(fpaths = ExpandFontNamePattern( current_pool, (int)stuff->nbytes,
			(char *)&stuff[1], (int)stuff->maxNames)))
	return BadAlloc;
    for (n = fpaths->npaths, path = fpaths->paths, length = fpaths->length;
	 --n >= 0;
	 path++, length++) {
	pfont = OpenFont(*length, *path);
	if (is_ref_zero(pfont))
		continue;

	cs_getxfontinfo(pfont, &finfo);
	rlength = finfo.nFontProps * sizeof(xFontProp);

	GetReplyWithData(ListFontsWithInfo, reply, (rlength + *length), buffer);
	reply->type = X_Reply;
	reply->sequenceNumber = client->sequence;
	reply->length = (sizeof(xListFontsWithInfoReply) + rlength
	                 - sizeof(xGenericReply) + *length + 3) >> 2;
	/*
	 * QueryFont doesn't tell us anything we don't already know,
	 * so why bother calling it?
         *
	 * QueryFont(pfont, (xQueryFontReply *) reply, 0);
	 */
        reply->minCharOrByte2 = finfo.minCharOrByte2;
        reply->defaultChar = finfo.defaultChar;
        reply->maxCharOrByte2 = finfo.maxCharOrByte2;
        reply->drawDirection = finfo.drawDirection;
        reply->allCharsExist = finfo.allCharsExist;
        reply->minByte1 = finfo.minByte1;
        reply->maxByte1 = finfo.maxByte1;
 
    /* REMIND - this is a hack to get NeWS fonts working.  may not be necessary
     * later.. */
        reply->fontAscent = abs(finfo.fontAscent);
        reply->fontDescent = abs(finfo.fontDescent);
 
    /* REMIND GACK!!  this would be a lot cleaner if i could cast things.. */
    /* SHOULD BE:
        reply->minBounds = finfo.minBounds;
        reply->maxBounds = finfo.maxBounds;
    */
        xnewscopy((char *) &(reply->minBounds), (char *) &(finfo.minBounds),
              sizeof(xCharInfo));
        xnewscopy((char *) &(reply->maxBounds), (char *) &(finfo.maxBounds),
              sizeof(xCharInfo));
        reply->nFontProps = finfo.nFontProps;
 
        cs_getxfontprops(pfont, (XFONT_PROP *) (&reply[1]));
 
	reply->nameLength = *length;
	reply->nReplies = n;
	SwapReply(ListFontsWithInfo, reply);
	xnewscopy((char *)buffer + rlength, *path, *length);
    }
    FreeFontRecord(fpaths);
    decref(pfont);
    GetReply(ListFontsWithInfo, reply);
    memset((char *)reply, 0, sizeof(xListFontsWithInfoReply));
    reply->type = X_Reply;
    reply->sequenceNumber = client->sequence;
    reply->length = (sizeof(xListFontsWithInfoReply)
			  - sizeof(xGenericReply)) >> 2;
    SwapReply(ListFontsWithInfo, reply);
    return(client->noClientException);
}

int
ProcCreatePixmap(client)
    register ClientPtr client;
{
    REF pMap;
    REF pDraw;
    REQUEST(xCreatePixmapReq);
    DEPTH pDepth;
    register int i;
    int	ras_depth;

    REQUEST_AT_LEAST_SIZE(xCreatePixmapReq);
    client->errorValue = stuff->pid;
    LEGAL_NEW_RESOURCE(stuff->pid, client);
    pDraw = LOOKUP_DRAWABLE(stuff->drawable, client);
    if (is_ref_zero(pDraw)) {
    /* can be inputonly */
        pDraw = LookupWindow(stuff->drawable, client); 
        if (is_ref_zero(pDraw)) 
            return (BadDrawable);
    }

    if (!stuff->width || !stuff->height) {
	client->errorValue = 0;
        return BadValue;
    }
    if (stuff->depth != 1) {
        pDepth = cs_screeninfo(pDraw)->allowedDepths;
        for (i=0; i< cs_screeninfo(pDraw)->numDepths; i++, pDepth++)
	   if (cs_depth_depth(pDepth) == stuff->depth) {
		ras_depth = pDepth->rasDepth;
                goto CreatePmap;
	   }
	client->errorValue = stuff->depth;
        return BadValue;
    } 
    else
	ras_depth = 1;

CreatePmap:
    pMap = xcs_createpixmap(cs_screeninfo(pDraw), (int) stuff->width, 
	(int) stuff->height, ras_depth, stuff->depth);
    if (!is_ref_zero(pMap)) {
	/* save the pixmap id */
	xcs_id(pMap) = stuff->pid;
	if (AddREFResource(stuff->pid, RT_PIXMAP, pMap))
	    return(client->noClientException);
    }
    return (BadAlloc);
}

int
ProcFreePixmap(client)
    register ClientPtr client;
{
    REF pMap;

    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pMap = REFLookupIDByType(stuff->id, RT_PIXMAP);
    if (!is_ref_zero(pMap)) {
	FreeResource(stuff->id, RT_NONE);
	return(client->noClientException);
    } else {
	client->errorValue = stuff->id;
	return (BadPixmap);
    }
}

int
ProcCreateGC(client)
    register ClientPtr client;
{
    int error;
    REF pGC;
    REF pDraw;
    unsigned len;
    REQUEST(xCreateGCReq);

    REQUEST_AT_LEAST_SIZE(xCreateGCReq);
    client->errorValue = stuff->gc;
    LEGAL_NEW_RESOURCE(stuff->gc, client);
    pDraw = LOOKUP_DRAWABLE( stuff->drawable, client);
    if (is_ref_zero(pDraw)) { /* Could it be an InputOnly window ? */
	pDraw = LookupWindow(stuff->drawable, client);
        client->errorValue = stuff->drawable;
        if (is_ref_zero(pDraw))
            return (BadDrawable);
        return(BadMatch); /* InputOnly window */
    } 
    len = stuff->length -  (sizeof(xCreateGCReq) >> 2);
    if (len != Ones(stuff->mask))
        return BadLength;
    pGC = CreateGC(pDraw, stuff->mask, (XID *) &stuff[1], &error);
    if (error != Success)
        return error;
    if (!AddREFResource((XID)stuff->gc, RT_GC, pGC))
        return (BadAlloc);
    return(client->noClientException);
}

int
ProcChangeGC(client)
    register ClientPtr client;
{
    REF pGC;
    REQUEST(xChangeGCReq);
    unsigned len;
    int result;

    REQUEST_AT_LEAST_SIZE(xChangeGCReq);
    VERIFY_GC(pGC, stuff->gc, client);
    len = stuff->length -  (sizeof(xChangeGCReq) >> 2);
    if (len != Ones(stuff->mask))
        return BadLength;
    result = DoChangeGC(pGC, stuff->mask, (XID *) &stuff[1], 0);
    if (client->noClientException != Success)
        return(client->noClientException);
    else {   
        client->errorValue = clientErrorValue;
        return(result);
    }
}

int
ProcCopyGC(client)
    register ClientPtr client;
{
    REF dstGC;
    REF pGC;
    register GCPtr pgc, pdstgc;
    int result;
    REQUEST(xCopyGCReq);

    REQUEST_SIZE_MATCH(xCopyGCReq);
    VERIFY_GC( pGC, stuff->srcGC, client);
    VERIFY_GC( dstGC, stuff->dstGC, client);
    pgc = (GCPtr) (entity_addr(pGC));
    pdstgc = (GCPtr) (entity_addr(dstGC));
    if ((pdstgc->pScreen!=pgc->pScreen) || (pdstgc->depth!=pgc->depth))
        return (BadMatch);    
    result = CopyGC(pGC, dstGC, stuff->mask);
    if (client->noClientException != Success)
        return (client->noClientException);
    else {
	client->errorValue = clientErrorValue;
	return(result);
    }
}

int
ProcSetDashes(client)
    register ClientPtr client;
{
    REF pGC;
    int result;
    REQUEST(xSetDashesReq);

    REQUEST_FIXED_SIZE(xSetDashesReq, stuff->nDashes);
    if (stuff->nDashes == 0)	{
         client->errorValue = 0;
         return BadValue;
    }

    VERIFY_GC(pGC,stuff->gc, client);

    result = SetDashes(pGC, stuff->dashOffset, stuff->nDashes, 
	(unsigned char *)&stuff[1]);
    if (client->noClientException != Success)
        return(client->noClientException);
    else {   
        client->errorValue = clientErrorValue;
        return(result);
    }
}

int
ProcSetClipRectangles(client)
    register ClientPtr client;
{
    int	nr;
    int result;
    REF pGC;
    REQUEST(xSetClipRectanglesReq);

    REQUEST_AT_LEAST_SIZE(xSetClipRectanglesReq);
    if ((stuff->ordering != Unsorted) && (stuff->ordering != YSorted) &&
	(stuff->ordering != YXSorted) && (stuff->ordering != YXBanded)) {
        client->errorValue = stuff->ordering;
        return BadValue;
    }
    VERIFY_GC(pGC,stuff->gc, client);

    nr = (stuff->length  << 2) - sizeof(xSetClipRectanglesReq);
    if (nr & 4)
	return (BadLength);
    nr >>= 3;
    result = SetClipRects(pGC, stuff->xOrigin, stuff->yOrigin,
			nr, (xRectangle *)&stuff[1], (int)stuff->ordering);
    if (client->noClientException != Success)
        return(client->noClientException);
    else
        return(result);
}

int
ProcFreeGC(client)
    register ClientPtr client;
{
    REF pGC;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    VERIFY_GC(pGC,stuff->id,client);
    FreeResource(stuff->id, RT_NONE);
    return(client->noClientException);
}

int
ProcClearToBackground(client)
    register ClientPtr client;
{
    REQUEST(xClearAreaReq);
    REF pWin;

    REQUEST_SIZE_MATCH(xClearAreaReq);
    pWin = LookupWindow( stuff->window, client);
    if (is_ref_zero(pWin))
        return(BadWindow);
    if (cs_transparent(pWin)) {
	client->errorValue = stuff->window;
	return (BadMatch);
    }		    
    if ((stuff->exposures != xTrue) && (stuff->exposures != xFalse)) {
        client->errorValue = stuff->exposures;
        return(BadValue);
    }
    xcs_clear(pWin, stuff->x, stuff->y, stuff->width, stuff->height,
                (Bool) stuff->exposures);
    return(client->noClientException);
}

int
ProcCopyArea(client)
    register ClientPtr client;
{
    REF pDst;
    REF pSrc;
    REF pGC;
    REQUEST(xCopyAreaReq);

    REQUEST_SIZE_MATCH(xCopyAreaReq);

    VALIDATE_DRAWABLE_AND_GC(stuff->dstDrawable, pDst, pGC, client); 
    if (stuff->dstDrawable != stuff->srcDrawable) {
        pSrc = LOOKUP_DRAWABLE(stuff->srcDrawable, client);
        if (is_ref_zero(pSrc)) { /* Could it be an InputOnly window ? */
	    pSrc = LookupWindow(stuff->srcDrawable, client);
            client->errorValue = stuff->srcDrawable;
            if (is_ref_zero(pSrc))
                return (BadDrawable);
            return(BadMatch); /* InputOnly window */
	} 
	if ((cs_screeninfo(pDst) != cs_screeninfo(pSrc)) || 
		(cs_visual_depth(pDst) != cs_visual_depth(pSrc))) {
	    client->errorValue = stuff->dstDrawable;
	    return (BadMatch);
	}
    } else
        pSrc = pDst;
    xcs_copyarea(pSrc, pDst, pGC, stuff->srcX, stuff->srcY,
				 stuff->width, stuff->height, 
				 stuff->dstX, stuff->dstY);

    return(client->noClientException);
}

int
ProcCopyPlane(client)
    register ClientPtr client;
{
    REF psrcDraw, pdstDraw;
    REF pGC;
    REQUEST(xCopyPlaneReq);

    REQUEST_SIZE_MATCH(xCopyPlaneReq);

    VALIDATE_DRAWABLE_AND_GC(stuff->dstDrawable, pdstDraw, pGC, client);
    if (stuff->dstDrawable != stuff->srcDrawable) {
        psrcDraw=LOOKUP_DRAWABLE(stuff->srcDrawable, client);
        if (is_ref_zero(psrcDraw)) { /* Could it be an InputOnly window ? */
	    psrcDraw = LookupWindow(stuff->srcDrawable, client);
            client->errorValue = stuff->srcDrawable;
            if (is_ref_zero(psrcDraw))
                return (BadDrawable);
            return(BadMatch); /* InputOnly window */
	} 
	if (cs_screeninfo(pdstDraw) != cs_screeninfo(psrcDraw)) {
	    client->errorValue = stuff->dstDrawable;
	    return (BadMatch);
	}
    } else
        psrcDraw = pdstDraw;

   /* Check to see if stuff->bitPlane has exactly ONE good bit set */
   if (stuff->bitPlane == 0 || (stuff->bitPlane & (stuff->bitPlane - 1)) ||
      (stuff->bitPlane > (1L << (cs_visual_depth(psrcDraw)-1))))
   {
       client->errorValue = stuff->bitPlane;
       return(BadValue);
   }

    xcs_copyplane(psrcDraw, pdstDraw, pGC, stuff->srcX, stuff->srcY,
				 stuff->width, stuff->height, 
				 stuff->dstX, stuff->dstY, stuff->bitPlane);
    return(client->noClientException);
}

int
ProcPolyPoint(client)
    register ClientPtr client;
{
    int npoint;
    REF pGC;
    REF pDraw;
    REQUEST(xPolyPointReq);

    REQUEST_AT_LEAST_SIZE(xPolyPointReq);
    if ((stuff->coordMode != CoordModeOrigin) && 
	(stuff->coordMode != CoordModePrevious)) {
        client->errorValue = stuff->coordMode;
        return BadValue;
    }
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client); 
    npoint = ((stuff->length << 2) - sizeof(xPolyPointReq)) >> 2;
    if (npoint)
	xcs_polypoints(pDraw, pGC, stuff->coordMode, npoint, 
		(xPoint *) &stuff[1]);
    return (client->noClientException);
}

int
ProcPolyLine(client)
    register ClientPtr client;
{
    int npoint;
    REF pGC;
    REF pDraw;
    REQUEST(xPolyLineReq);

    REQUEST_AT_LEAST_SIZE(xPolyLineReq);
    if ((stuff->coordMode != CoordModeOrigin) && 
	(stuff->coordMode != CoordModePrevious)) {
        client->errorValue = stuff->coordMode;
        return BadValue;
    }
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    npoint = ((stuff->length << 2) - sizeof(xPolyLineReq)) >> 2;
    if (npoint > 1)
	xcs_polylines(pDraw, pGC, stuff->coordMode, npoint, 
			  (xPoint *) &stuff[1]);
    return(client->noClientException);
}

int
ProcPolySegment(client)
    register ClientPtr client;
{
    int nsegs;
    REF pGC;
    REF pDraw;
    REQUEST(xPolySegmentReq);

    REQUEST_AT_LEAST_SIZE(xPolySegmentReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    nsegs = (stuff->length << 2) - sizeof(xPolySegmentReq);
    if(nsegs & 4)
	return(BadLength);
    nsegs >>= 3;
    if (nsegs)
        xcs_polysegments(pDraw, pGC, nsegs, (xSegment *) &stuff[1]);
    return (client->noClientException);
}

int
ProcPolyRectangle (client)
    register ClientPtr client;
{
    int nrects;
    REF pGC;
    REF pDraw;
    REQUEST(xPolyRectangleReq);

    REQUEST_AT_LEAST_SIZE(xPolyRectangleReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    nrects = ((stuff->length << 2) - sizeof(xPolyRectangleReq));
    if (nrects & 4)
	return (BadLength);
    nrects >>= 3;
    if (nrects)
        xcs_polyrectangle(pDraw, pGC, nrects, (xRectangle *) &stuff[1],
		xFalse);
    return(client->noClientException);
}


int
ProcPolyArc(client)
    register ClientPtr client;
{
    int		i, narcs;
    REF pGC;
    REF pDraw;
    xArc * pXArc;
    REQUEST(xPolyArcReq);

    REQUEST_AT_LEAST_SIZE(xPolyArcReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    narcs = (stuff->length << 2) - sizeof(xPolyArcReq);
    if (narcs % sizeof(xArc))
	return (BadLength);
    narcs /= sizeof(xArc);
    pXArc = (xArc *) &stuff[1];
    for (i = 0; i < narcs; i++) {
	if ((abs((int) pXArc->x + (int)pXArc->width) > 32000) ||
		(abs( (int) pXArc->y + (int)pXArc->height) > 32000))
    		return (client->noClientException);
		/* this is the wrong thing to do; but
		r5 also silently truncates large arcs -
		just not here; but in the scanline conv, 
		and also somewhat larger - around 70k
		this would be better but is incompatible -> return(BadAlloc); */
    }
    if (narcs)
        xcs_polyarc(pDraw, pGC, narcs, (xArc *) &stuff[1], xFalse);
    return (client->noClientException);
}
int
ProcFillPoly(client)
    register ClientPtr client;
{
    int          things;
    REF pGC;
    REF pDraw;
    REQUEST(xFillPolyReq);

    REQUEST_AT_LEAST_SIZE(xFillPolyReq);
    if ((stuff->shape != Complex) && (stuff->shape != Nonconvex) &&
        (stuff->shape != Convex)) {
        client->errorValue = stuff->shape;
        return BadValue;
    }
    if ((stuff->coordMode != CoordModeOrigin) &&
        (stuff->coordMode != CoordModePrevious)) {
        client->errorValue = stuff->coordMode;
        return BadValue;
    }

    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    things = ((stuff->length << 2) - sizeof(xFillPolyReq)) >> 2;
    if (things)
        xcs_polyfill(pDraw, pGC, stuff->shape, stuff->coordMode, things,
			 (DDXPointPtr) &stuff[1]);
    return(client->noClientException);
}

int
ProcPolyFillRectangle(client)
    register ClientPtr client;
{
    REF pGC, pDraw;
    int             things;
    REQUEST(xPolyFillRectangleReq);

    REQUEST_AT_LEAST_SIZE(xPolyFillRectangleReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    things = (stuff->length << 2) - sizeof(xPolyFillRectangleReq);
    if (things & 4)
	return (BadLength);
    things >>= 3;
    if (things)
        xcs_polyrectangle(pDraw, pGC, things, (xRectangle *) &stuff[1], xTrue);
    return (client->noClientException);
}

int
ProcPolyFillArc               (client)
    register ClientPtr client;
{
    int		narcs;
    REF pGC;
    REF pDraw;
    REQUEST(xPolyFillArcReq);

    REQUEST_AT_LEAST_SIZE(xPolyFillArcReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    narcs = (stuff->length << 2) - sizeof(xPolyFillArcReq);
    if (narcs % sizeof(xArc))
	return (BadLength);
    narcs /= sizeof(xArc);
    if (narcs)
        xcs_polyarc(pDraw, pGC, narcs, (xArc *) &stuff[1], xTrue);
    return (client->noClientException);
}

int
ProcPutImage(client)
    register ClientPtr client;
{
    REF pGC;
    REF pDraw;
    long length;
    DISPLAYINFO displayinfo;
    REQUEST(xPutImageReq);

    REQUEST_AT_LEAST_SIZE(xPutImageReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);
    displayinfo = cs_displayinfo();
    if (stuff->format == XYBitmap) {
        if ((stuff->depth != 1) || 
	    ((CARD32)stuff->leftPad >= (CARD32)displayinfo->bitmapScanlinePad))
           return BadMatch;
	length = PixmapBytePad((int)(stuff->width + stuff->leftPad), 1);
    } else if (stuff->format == XYPixmap) {
        if ((cs_visual_depth(pDraw) != stuff->depth) || 
	    ((CARD32)stuff->leftPad >= (CARD32)displayinfo->bitmapScanlinePad))
           return BadMatch;
	length = PixmapBytePad((int)(stuff->width + stuff->leftPad), 1);
	length *= stuff->depth;
    } else if (stuff->format == ZPixmap) {
        if ((cs_visual_depth(pDraw) != stuff->depth) || (stuff->leftPad != 0))
           return BadMatch;
	length = PixmapBytePad((int)stuff->width, stuff->depth);
    } else {
        client->errorValue = stuff->format;
        return BadValue;
    }
    length *= stuff->height;
    if ((((length + 3) >> 2) + (sizeof(xPutImageReq) >> 2)) != stuff->length)
	return BadLength;

    xcs_putimage (pDraw, pGC, stuff->depth, stuff->dstX, stuff->dstY,
		  stuff->width, stuff->height, 
		  stuff->leftPad, stuff->format, 
		  (char *) &stuff[1]);
    return (client->noClientException);
}

int
ProcGetImage(client)
    register ClientPtr	client;
{
    REF	pDraw;
    int nlines, linesPerBuf;
    int height, linesDone;
    long widthBytesLine, length, lengthToAlloc;
    Mask plane;
    unsigned char *pBuf;
    xGetImageReply *xgi;
    int bw = 0;
    int depth, bitsPerPixel;
    XID visual;

    REQUEST(xGetImageReq);

    height = stuff->height;
    REQUEST_SIZE_MATCH(xGetImageReq);
    if ((stuff->format != XYPixmap) && (stuff->format != ZPixmap)) {
        client->errorValue = stuff->format;
        return(BadValue);
    }
    pDraw = LOOKUP_DRAWABLE(stuff->drawable, client);
    if (is_ref_zero(pDraw)) { /* Could it be an InputOnly window ? */
	pDraw = LookupWindow(stuff->drawable, client);
        client->errorValue = stuff->drawable;
        if (is_ref_zero(pDraw))
            return (BadDrawable);
        return(BadMatch); /* InputOnly window */
    } 
    if(xcs_type(pDraw) == DRAWABLE_WINDOW) {
	/*
	bw = xcs_x(pDraw)?xcs_borderwidth(pDraw):0;
	*/
	bw = (int)(xcs_borderwidth(pDraw));
        if ( /* check for being viewable */
	 !(cs_viewable(pDraw)) ||
	     /* check for being on screen */
	 ((int)cs_xpos(pDraw) + bw) + stuff->x < 0 ||
	 ((int)cs_xpos(pDraw) + bw) + stuff->x + (int)stuff->width >
	     (int)cs_screeninfo(pDraw)->width ||
	 ((int)cs_ypos(pDraw) + bw) + stuff->y < 0 ||
	 ((int)cs_ypos(pDraw) + bw) + stuff->y + (int)stuff->height >
	     (int)cs_screeninfo(pDraw)->height ||
	     /* check for being inside of border */
	 stuff->x < -bw || 
	 stuff->x + (int)stuff->width + bw > (int)cs_width(pDraw) ||
	 stuff->y < -bw ||
	 stuff->y + height + bw > (int)cs_height(pDraw))
	    return(BadMatch);
	visual = cs_visual_vid(xcs_visual(pDraw));
    } 
    else {
	if ((stuff->x < 0) ||
	  (stuff->x+(int)stuff->width > (int)cs_width(pDraw)) ||
	  (stuff->y < 0) ||
	  (stuff->y+height > (int)cs_height(pDraw)))
	    return(BadMatch);
	visual = None;
    }

    depth = cs_visual_depth(pDraw);
    bitsPerPixel = cs_depth(pDraw);

    plane = ((Mask)1) << (depth - 1);
    plane |= plane-1;
    if (stuff->format == ZPixmap) {
	widthBytesLine = PixmapBytePad((int)stuff->width, depth);
	length = widthBytesLine * height;

	/* Send back the data in IMAGE_BUFSIZE packets */
	if (widthBytesLine == 0 || height == 0)
	    linesPerBuf = 0;
	else if (widthBytesLine >= IMAGE_BUFSIZE)
	    linesPerBuf = 1;
	else {
	    linesPerBuf = IMAGE_BUFSIZE / widthBytesLine;
	    if (linesPerBuf > height)
		linesPerBuf = height;
	}
	lengthToAlloc = linesPerBuf * widthBytesLine;
	if (linesPerBuf < height) {
	    /* we have to make sure intermediate buffers don't need padding */
	    while ((linesPerBuf > 1) && (lengthToAlloc & 3)) {
		linesPerBuf--;
		lengthToAlloc -= widthBytesLine;
	    }
	    while (lengthToAlloc & 3) {
		linesPerBuf++;
		lengthToAlloc += widthBytesLine;
	    }
	}
    } else { /* XYPixmap */
	widthBytesLine = PixmapBytePad((int)stuff->width, 1);
	/* only planes asked for */
	length = widthBytesLine * height *
		 Ones(stuff->planeMask & plane);
	lengthToAlloc = length;
    }

    /* drop any overlays */
    if (cs_get_screenpart(pDraw) && cs_ismapped(pDraw)) {
	cs_overlaysdown();
    }

    GetReply(GetImage, xgi);
    xgi->type = X_Reply;
    xgi->sequenceNumber = client->sequence;
    xgi->depth = depth;
    xgi->visual = visual;
    xgi->length = (length + 3) >> 2;

    SwapReply(GetImage, xgi);	/* Don't swap data */

    if (length == 0) {
      /* nothing to do */
    }
    else if (stuff->format == ZPixmap) {
      unsigned char *rasdata;
      RASTER rast;
      /* Check if we can read the bits directly out of the framebuffer */
      /* Non-memory mapped framebuffers are expected to have a RAS_DATA
	 value of NULL */
      if (cs_isroot(pDraw) && (bitsPerPixel%8==0) && 
	  (plane==(stuff->planeMask&plane)) &&
          ((rast = canvas_get_screenpart((RCANVAS)(entity_addr(pDraw)))) != NULL) && 
	  ((rasdata = Get_Raster(rast, RAS_DATA)) != NULL)
	  ) {
	  /* speed hack .. */

	unsigned char *p;
	int linebytes, sline;
	char *outaddr;

	/* since we cheat, we have to pull the cursor oursleves */
	cv_cursorout();

        /* Inform source framebuffer its about to be copied. */
        Dispatch_Raster(rast, 0, -1);
	linebytes = Get_Raster(rast, RAS_LINEBYTES);
	
	p = rasdata+(int)((stuff->x*(bitsPerPixel/8))+stuff->y*linebytes);
	linesDone = 0;
	while (height - linesDone > 0) {
	  nlines = min(linesPerBuf, height - linesDone);
	  pBuf = (unsigned char *) _GetReply(client, nlines * widthBytesLine);
          outaddr = (char *) pBuf;
	  for (sline = 0; sline < nlines; sline++, p += linebytes,
					  outaddr += widthBytesLine) {
	    xnewscopy(outaddr, (char *)p, widthBytesLine);
	  }
	  linesDone += nlines;
	}
      } else { /* the slower way */
	    REF Fakecv;
	    REF pGC;
	    GRAPHICS_CONTEXT gcont;
	    CONTEXT ctx;

	    Fakecv = cs_create_orphan_canvas(bitsPerPixel, depth,
			 stuff->width, linesPerBuf, cs_screeninfo(pDraw));
	    pGC = GetScratchGC(depth, cs_screeninfo(Fakecv));
	    /*
	     * cs_xcopyarea does not handle the case where the
	     * src drawable is retained *and* is obscured by an inferior, *and*
	     * subwindowMode is IncludeInferiors. In this case, the
	     * correct behavior would be to get the bits from the screen
	     * for the part of the image that's obscured by the inferior,
	     * and get the part of the image that's obscured by a noninferior
	     * from the backing-store. Since this is not implemented, the
	     * following if statement will effectively cause GetImage to  
	     * ClipByChildren in case the drawable is a window with BackingStore
	     * turned on.
	    */
	    if (!canvas_get_retainedpart(ocanvas_of(pDraw)))
	        cs_paintthrough(pGC);	/* Have to be able to get inferiors */
	    cs_paintouter(pGC);		/* Get borders */
	    xcs_setdrawableonly(pGC, gcont, ctx, pDraw);
	    if (xcs_type(pDraw) == DRAWABLE_WINDOW)
	        cv_validate_clip(rcanvas_of(pDraw), gcont->drawthrough, 
			         gcont->paintouter, 0);
	    stuff->x += bw;		/* adjust for borders */
	    stuff->y += bw;

	    linesDone = 0;
	    while (height - linesDone > 0) {
		nlines = min(linesPerBuf, height - linesDone);
		(void) cs_xcopyarea(pGC, Fakecv, 0, 0, stuff->x,
			   stuff->y+linesDone, (int)(stuff->x+stuff->width),
			   (int) (stuff->y+linesDone+nlines), 0);

	/* Note that this only works for some Depths & scanlinePads */
	/* This will work for all Sun fbs known by 09/18/90. Future 
	   fbs may have to REVISIT this code */

	/* REMINDMMP Does cs_read_from_canvas return 0s for masked out 
	 planes ? it had better, we assume it does ! */

	 /* Portability alert --- The depth below defaults to 8 for anything
	  unknown !!!! Careful, now. Also, The scanlinePad is always 
	  assumed to be RAS_ALIGN_32, whereas it should get the visual's
	  scanlinePad, and set it accordingly ! */

		pBuf = (unsigned char *) _GetReply(client,
			(int)(lengthToAlloc));
		cs_read_from_canvas(Fakecv,
		    ((bitsPerPixel == 1) ? RAS_DEPTH_1 :
		     (bitsPerPixel == 32) ? RAS_DEPTH_32 : RAS_DEPTH_8)
		     | RAS_ALIGN_32, pBuf, stuff->planeMask);
		if (nlines != linesPerBuf) { /* Oops, too many */
		    _UngetReply(client,
			       (int)((linesPerBuf-nlines)*widthBytesLine));
		}

		linesDone += nlines;
	    }
	    decref(Fakecv);
	    FreeScratchGC(pGC);
	}
    }
    else { /* XYPixmap */
        pBuf = (unsigned char *) _GetReply(client, lengthToAlloc);
        /* clear the bits, as we are going to OR in the real stuff */
        memset(pBuf, 0, lengthToAlloc);
        stuff->x += bw;		/* adjust for borders */
        stuff->y += bw;
        xcs_getXYimage (pDraw,
		      stuff->x,
		      stuff->y,
		      stuff->width, 
		      height,
		      stuff->planeMask,
		      pBuf);
    }
    return (client->noClientException);
}

int
ProcPolyText(client)
    register ClientPtr client;
{
    int		xorg;
    REQUEST(xPolyTextReq);
    REF pDraw;
    REF pGC;
    REF pFont;

    register unsigned char *pElt;
    unsigned char *pNextElt;
    unsigned char *endReq;
    int		itemSize;

#define TextEltHeader 2
#define FontShiftSize 5

    REQUEST_AT_LEAST_SIZE(xPolyTextReq);
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);

    pElt = (unsigned char *)&stuff[1];
    endReq = ((unsigned char *) stuff) + (stuff->length <<2);
    xorg = stuff->x;
    if (stuff->reqType == X_PolyText8) {
	itemSize = 1;
    } else {
	itemSize = 2;
    }

    while (endReq - pElt > TextEltHeader) {
	if (*pElt == FontChange) {
	    Font	fid;

	    if (endReq - pElt < FontShiftSize)
		 return (BadLength);
            fid =  ((Font)*(pElt+4))            /* big-endian */
                 | ((Font)*(pElt+3)) << 8
                 | ((Font)*(pElt+2)) << 16
                 | ((Font)*(pElt+1)) << 24;
	    pFont = REFLookupIDByType(fid, RT_FONT);
	    if (is_ref_zero(pFont)) {
		client->errorValue = fid;
		return (BadFont);
	    }
	    if (!equal_ref(pFont, cs_currentfont(pGC))) {
		(void) DoChangeGC( pGC, GCFont, &fid, 0);
	    }
	    pElt += FontShiftSize;
	} else	/* print a string */ {
	    pNextElt = pElt + TextEltHeader + (*pElt)*itemSize;
	    if ( pNextElt > endReq)
		return( BadLength);
	    xorg += *((char *)(pElt + 1));	/* must be signed */
	    xorg = xcs_text(pDraw, pGC, xorg, stuff->y, *pElt,
		pElt + TextEltHeader, itemSize);
	    pElt = pNextElt;
	}
    }
    return (client->noClientException);
#undef TextEltHeader
#undef FontShiftSize
}

int
ProcImageText(client)
    register ClientPtr client;
{
    REF pDraw;
    REF pGC;

    REQUEST(xImageTextReq);

    REQUEST_FIXED_SIZE(xImageTextReq, 
	(stuff->reqType == X_ImageText8 ? stuff->nChars : stuff->nChars << 1));
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, pDraw, pGC, client);

    xcs_imagetext(pDraw, pGC, stuff->x, stuff->y, stuff->nChars, &stuff[1],
		  stuff->reqType == X_ImageText8 ? 1 : 2);
    return (client->noClientException);
}


/*
** Colormap Request Dispatch Routines.
** Transfered from MIT X11R4 Sample Server source server/dix/dispatch.c.
** 
** 	CreateColormap
** 	FreeColormap
** 	CopyColormapAndFree
** 	InstallColormap
** 	UninstallColormap
** 	ListInstalledColormaps
** 	AllocColor
** 	AllocNamedColor
** 	AllocColorCells
** 	AllocColorPlanes
** 	FreeColors
** 	StoreColors
** 	StoreNamedColor
** 	QueryColors
** 	LookupColor
**
** This code is the same as that of the Sample Server, with the following
** exceptions:
** 
** 	1. CreateColormap, ListInstalledColormap: the window field of a 
**	   screen structure has a different name.
**
**	2. CreateColormap: the visual list in the screen structure consists 
**	   REF's, not pointers.
**
** 	3. FreeColormap: in xnews, more than one colormap is pre-defined and
**	   therefore cannot be freed.
**	
**	4. UninstallColormap: the default colormap field in the screen structure
**	   has a different name and type.
**	
** These exceptions are marked with '#ifdef XNEWS'.
**
** We hide several code differences with the following compatibility
** definitions.
*/


/******************** COMPATIBILITY PROLOGUE   ********************/

typedef SCREENINFO	ScreenPtr;
typedef RCANVAS		WindowPtr;
typedef VISUAL		VisualPtr;
typedef COLORMAP	ColormapPtr;

static REF (*LookupWindowRefFunc)() = LookupWindow;

static WindowPtr
PTRLookupWindow (wid, client)
XID		wid;
ClientPtr	client;

{
	REF	winref;

	winref = (*LookupWindowRefFunc)(wid, client);
	return is_ref_zero(winref) 
		? NULL
		: (WindowPtr)entity_addr(winref);
}


#define LookupWindow(wid, client)\
	PTRLookupWindow((wid), (client))


/******************** BEGIN SAMPLE SERVER CODE ********************/

/*
** Warning to people who change the code between the "beginning of
** sample server" and "end ..." comments: all changes you make
** should be enclosed in #ifdef XNEWS.
*/

int
ProcCreateColormap(client)
    register ClientPtr client;
{
    VisualPtr	pVisual;
    ColormapPtr	pmap;
    Colormap	mid;
    register WindowPtr   pWin;
    ScreenPtr pScreen;
    REQUEST(xCreateColormapReq);
    int i, result;

    REQUEST_SIZE_MATCH(xCreateColormapReq);

    if ((stuff->alloc != AllocNone) && (stuff->alloc != AllocAll))
    {
	client->errorValue = stuff->alloc;
        return(BadValue);
    }
    mid = stuff->mid;
    LEGAL_NEW_RESOURCE(mid, client);
    pWin = (WindowPtr)LookupWindow(stuff->window, client);
    if (!pWin)
        return(BadWindow);

#ifdef XNEWS
    pScreen = pWin->screeninfo;
    for (i = 0, pVisual = screen_first_visual(pScreen);
#else
    pScreen = pWin->drawable.pScreen;
    for (i = 0, pVisual = pScreen->visuals;
#endif /*XNEWS*/
	 i < pScreen->numVisuals;
	 i++, pVisual++)
    {
	if (pVisual->vid != stuff->visual)
	    continue;
	result =  CreateColormap(mid, pScreen, pVisual, &pmap,
				 (int)stuff->alloc, client->index);
	if (client->noClientException != Success)
	    return(client->noClientException);
	else
	    return(result);
    }
    client->errorValue = stuff->visual;
    return(BadValue);
}

int
ProcFreeColormap(client)
    register ClientPtr client;
{
    ColormapPtr pmap;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pmap = (ColormapPtr )LookupIDByType(stuff->id, RT_COLORMAP);
    if (pmap) 
    {
#ifdef XNEWS
	/* Freeing a server-created colormap is a no-op */
	if (!(pmap->flags & PredefinedColormap))
#else
	/* Freeing a default colormap is a no-op */
	if (!(pmap->flags & IsDefault))
#endif /*XNEWS*/
	    FreeResource(stuff->id, RT_NONE);
	return (client->noClientException);
    }
    else 
    {
	client->errorValue = stuff->id;
	return (BadColor);
    }
}


int
ProcCopyColormapAndFree(client)
    register ClientPtr client;
{
    Colormap	mid;
    ColormapPtr	pSrcMap;
    REQUEST(xCopyColormapAndFreeReq);
    int result;

    REQUEST_SIZE_MATCH(xCopyColormapAndFreeReq);
    mid = stuff->mid;
    LEGAL_NEW_RESOURCE(mid, client);
    if(pSrcMap = (ColormapPtr )LookupIDByType(stuff->srcCmap, RT_COLORMAP))
    {
	result = CopyColormapAndFree(mid, pSrcMap, client->index);
	if (client->noClientException != Success)
            return(client->noClientException);
	else
            return(result);
    }
    else
    {
	client->errorValue = stuff->srcCmap;
	return(BadColor);
    }
}

int
ProcInstallColormap(client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pcmp = (ColormapPtr  )LookupIDByType(stuff->id, RT_COLORMAP);
    if (pcmp)
    {
        (*(pcmp->pScreen->InstallColormap)) (pcmp);
        return (client->noClientException);        
    }
    else
    {
        client->errorValue = stuff->id;
        return (BadColor);
    }
}

int
ProcUninstallColormap(client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pcmp = (ColormapPtr )LookupIDByType(stuff->id, RT_COLORMAP);
    if (pcmp)
    {
#ifdef XNEWS
	if(pcmp->mid != pcmp->pScreen->defaultmap->mid)
#else
	if(pcmp->mid != pcmp->pScreen->defColormap)
#endif /*XNEWS*/
            (*(pcmp->pScreen->UninstallColormap)) (pcmp);
        return (client->noClientException);        
    }
    else
    {
        client->errorValue = stuff->id;
        return (BadColor);
    }
}

int
ProcListInstalledColormaps(client)
    register ClientPtr client;
{
    xListInstalledColormapsReply *preply; 
    int nummaps;
    WindowPtr pWin;
#ifdef XNEWS
    ScreenPtr pScreen;
#endif XNEWS
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pWin = (WindowPtr)LookupWindow(stuff->id, client);

    if (!pWin)
        return(BadWindow);

#ifdef XNEWS
    pScreen = pWin->screeninfo;
#endif /*XNEWS*/

    preply = (xListInstalledColormapsReply *) 
		ALLOCATE_LOCAL(sizeof(xListInstalledColormapsReply) +
		     pScreen->maxInstalledCmaps *
		     sizeof(Colormap));
    if(!preply)
        return(BadAlloc);
    preply->type = X_Reply;
    preply->sequenceNumber = client->sequence;
#ifdef XNEWS
    nummaps = (*pScreen->ListInstalledColormaps)
        (pScreen, (Colormap *)&preply[1]);
#else
    nummaps = (*pWin->drawable.pScreen->ListInstalledColormaps)
        (pWin->drawable.pScreen, (Colormap *)&preply[1]);
#endif /*XNEWS*/
    preply->nColormaps = nummaps;
    preply->length = nummaps;

    WriteReplyToClient(client, sizeof (xListInstalledColormapsReply), preply);
    client->pSwapReplyFunc = Swap32Write;
    WriteSwappedDataToClient(client, nummaps * sizeof(Colormap), &preply[1]);
    DEALLOCATE_LOCAL(preply);
    return(client->noClientException);
}

int
ProcAllocColor                (client)
    register ClientPtr client;
{
    ColormapPtr pmap;
    int	retval;
    xAllocColorReply acr;
    REQUEST(xAllocColorReq);

    REQUEST_SIZE_MATCH(xAllocColorReq);
    pmap = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pmap)
    {
	acr.type = X_Reply;
	acr.length = 0;
	acr.sequenceNumber = client->sequence;
	acr.red = stuff->red;
	acr.green = stuff->green;
	acr.blue = stuff->blue;
	acr.pixel = 0;
	if(retval = AllocColor(pmap, &acr.red, &acr.green, &acr.blue,
	                       &acr.pixel, client->index))
	{
            if (client->noClientException != Success)
                return(client->noClientException);
	    else
	        return (retval);
	}
        WriteReplyToClient(client, sizeof(xAllocColorReply), &acr);
	return (client->noClientException);

    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcAllocNamedColor           (client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xAllocNamedColorReq);

    REQUEST_FIXED_SIZE(xAllocNamedColorReq, stuff->nbytes);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	int		retval;

	xAllocNamedColorReply ancr;

	ancr.type = X_Reply;
	ancr.length = 0;
	ancr.sequenceNumber = client->sequence;

	if(OsLookupColor(pcmp->pScreen->myNum, (char *)&stuff[1], stuff->nbytes,
	                 &ancr.exactRed, &ancr.exactGreen, &ancr.exactBlue))
	{
	    ancr.screenRed = ancr.exactRed;
	    ancr.screenGreen = ancr.exactGreen;
	    ancr.screenBlue = ancr.exactBlue;
	    ancr.pixel = 0;
	    if(retval = AllocColor(pcmp,
	                 &ancr.screenRed, &ancr.screenGreen, &ancr.screenBlue,
			 &ancr.pixel, client->index))
	    {
                if (client->noClientException != Success)
                    return(client->noClientException);
                else
    	            return(retval);
	    }
            WriteReplyToClient(client, sizeof (xAllocNamedColorReply), &ancr);
	    return (client->noClientException);
	}
	else
	    return(BadName);
	
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcAllocColorCells           (client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xAllocColorCellsReq);

    REQUEST_SIZE_MATCH(xAllocColorCellsReq);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	xAllocColorCellsReply	accr;
	int			npixels, nmasks, retval;
	long			length;
	unsigned long		*ppixels, *pmasks;

	npixels = stuff->colors;
	if (!npixels)
	{
	    client->errorValue = npixels;
	    return (BadValue);
	}
	nmasks = stuff->planes;
	length = ((long)npixels + (long)nmasks) * sizeof(Pixel);
	ppixels = (Pixel *)ALLOCATE_LOCAL(length);
	if(!ppixels)
            return(BadAlloc);
  
	pmasks = ppixels + npixels;

	if(retval = AllocColorCells(client->index, pcmp, npixels, nmasks, 
				    (Bool)stuff->contiguous, ppixels, pmasks))
	{
	    DEALLOCATE_LOCAL(ppixels);
            if (client->noClientException != Success)
                return(client->noClientException);
	    else
	        return(retval);
	}
	accr.type = X_Reply;
	accr.length = length >> 2;
	accr.sequenceNumber = client->sequence;
	accr.nPixels = npixels;
	accr.nMasks = nmasks;
        WriteReplyToClient(client, sizeof (xAllocColorCellsReply), &accr);
	client->pSwapReplyFunc = Swap32Write;
	WriteSwappedDataToClient(client, length, ppixels);
	DEALLOCATE_LOCAL(ppixels);
        return (client->noClientException);        
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcAllocColorPlanes(client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xAllocColorPlanesReq);

    REQUEST_SIZE_MATCH(xAllocColorPlanesReq);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	xAllocColorPlanesReply	acpr;
	int			npixels, retval;
	long			length;
	unsigned long		*ppixels;

	npixels = stuff->colors;
	if (!npixels)
	{
	    client->errorValue = npixels;
	    return (BadValue);
	}
	acpr.type = X_Reply;
	acpr.sequenceNumber = client->sequence;
	acpr.nPixels = npixels;
	length = (long)npixels * sizeof(Pixel);
	ppixels = (Pixel *)ALLOCATE_LOCAL(length);
	if(!ppixels)
            return(BadAlloc);
	if(retval = AllocColorPlanes(client->index, pcmp, npixels,
	    (int)stuff->red, (int)stuff->green, (int)stuff->blue,
	    (int)stuff->contiguous, ppixels,
	    &acpr.redMask, &acpr.greenMask, &acpr.blueMask))
	{
            DEALLOCATE_LOCAL(ppixels);
            if (client->noClientException != Success)
                return(client->noClientException);
	    else
	        return(retval);
	}
	acpr.length = length >> 2;
	WriteReplyToClient(client, sizeof(xAllocColorPlanesReply), &acpr);
	client->pSwapReplyFunc = Swap32Write;
	WriteSwappedDataToClient(client, length, ppixels);
	DEALLOCATE_LOCAL(ppixels);
        return (client->noClientException);        
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcFreeColors          (client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xFreeColorsReq);

    REQUEST_AT_LEAST_SIZE(xFreeColorsReq);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	int	count;
        int     retval;

	if(pcmp->flags & AllAllocated)
	    return(BadAccess);
	count = ((stuff->length << 2)- sizeof(xFreeColorsReq)) >> 2;
	retval =  FreeColors(pcmp, client->index, count,
	    (unsigned long *)&stuff[1], stuff->planeMask);
        if (client->noClientException != Success)
            return(client->noClientException);
        else
	{
	    client->errorValue = clientErrorValue;
            return(retval);
	}

    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcStoreColors               (client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xStoreColorsReq);

    REQUEST_AT_LEAST_SIZE(xStoreColorsReq);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	int	count;
        int     retval;

        count = (stuff->length << 2) - sizeof(xStoreColorsReq);
	if (count % sizeof(xColorItem))
	    return(BadLength);
	count /= sizeof(xColorItem);
	retval = StoreColors(pcmp, count, (xColorItem *)&stuff[1]);
        if (client->noClientException != Success)
            return(client->noClientException);
        else
	{
	    client->errorValue = clientErrorValue;
            return(retval);
	}
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcStoreNamedColor           (client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xStoreNamedColorReq);

    REQUEST_FIXED_SIZE(xStoreNamedColorReq, stuff->nbytes);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	xColorItem	def;
        int             retval;

	if(OsLookupColor(pcmp->pScreen->myNum, (char *)&stuff[1],
	                 stuff->nbytes, &def.red, &def.green, &def.blue))
	{
	    def.flags = stuff->flags;
	    def.pixel = stuff->pixel;
	    retval = StoreColors(pcmp, 1, &def);
            if (client->noClientException != Success)
                return(client->noClientException);
	    else
		return(retval);
	}
        return (BadName);        
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

int
ProcQueryColors(client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xQueryColorsReq);

    REQUEST_AT_LEAST_SIZE(xQueryColorsReq);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	int			count, retval;
	xrgb 			*prgbs;
	xQueryColorsReply	qcr;

	count = ((stuff->length << 2) - sizeof(xQueryColorsReq)) >> 2;
	prgbs = (xrgb *)ALLOCATE_LOCAL(count * sizeof(xrgb));
	if(!prgbs && count)
            return(BadAlloc);
	if(retval = QueryColors(pcmp, count, (unsigned long *)&stuff[1], prgbs))
	{
   	    if (prgbs) DEALLOCATE_LOCAL(prgbs);
	    if (client->noClientException != Success)
                return(client->noClientException);
	    else
	    {
		client->errorValue = clientErrorValue;
	        return (retval);
	    }
	}
	qcr.type = X_Reply;
	qcr.length = (count * sizeof(xrgb)) >> 2;
	qcr.sequenceNumber = client->sequence;
	qcr.nColors = count;
	WriteReplyToClient(client, sizeof(xQueryColorsReply), &qcr);
	if (count)
	{
	    client->pSwapReplyFunc = SQColorsExtend;
	    WriteSwappedDataToClient(client, count * sizeof(xrgb), prgbs);
	}
	if (prgbs) DEALLOCATE_LOCAL(prgbs);
	return(client->noClientException);
	
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
} 

int
ProcLookupColor(client)
    register ClientPtr client;
{
    ColormapPtr pcmp;
    REQUEST(xLookupColorReq);

    REQUEST_FIXED_SIZE(xLookupColorReq, stuff->nbytes);
    pcmp = (ColormapPtr )LookupIDByType(stuff->cmap, RT_COLORMAP);
    if (pcmp)
    {
	xLookupColorReply lcr;

	if(OsLookupColor(pcmp->pScreen->myNum, (char *)&stuff[1], stuff->nbytes,
	                 &lcr.exactRed, &lcr.exactGreen, &lcr.exactBlue))
	{
	    lcr.type = X_Reply;
	    lcr.length = 0;
	    lcr.sequenceNumber = client->sequence;
	    lcr.screenRed = lcr.exactRed;
	    lcr.screenGreen = lcr.exactGreen;
	    lcr.screenBlue = lcr.exactBlue;
	    (*pcmp->pScreen->ResolveColor)(&lcr.screenRed,
	                                   &lcr.screenGreen,
					   &lcr.screenBlue,
					   pcmp->pVisual);
	    WriteReplyToClient(client, sizeof(xLookupColorReply), &lcr);
	    return(client->noClientException);
	}
        return (BadName);        
    }
    else
    {
        client->errorValue = stuff->cmap;
        return (BadColor);
    }
}

#undef LookupWindow
#undef LookupIDByType
/******************** END SAMPLE SERVER CODE ********************/


int
ProcCreateCursor(client)
    register ClientPtr client;
{
    extern REF	cs_createrastercursor();
    REF 	src;
    REF 	msk, t;
    int		width, height;
    REF	cursor;
    struct packedcolor foregrnd;
    struct packedcolor backgrnd;


    REQUEST(xCreateCursorReq);

    REQUEST_SIZE_MATCH(xCreateCursorReq);
    LEGAL_NEW_RESOURCE(stuff->cid, client);

    t = NULLREF;
    src = REFLookupIDByType(stuff->source, RT_PIXMAP);
    msk = REFLookupIDByType(stuff->mask, RT_PIXMAP);

    if (equal_ref(src, NULLREF)) {
        client->errorValue = stuff->source;
	return (BadPixmap);
    }

    width = cs_width(src);
    height = cs_height(src);

    if (equal_ref(msk, NULLREF)) {
	if (stuff->mask != None) {
	    client->errorValue = stuff->mask;
	    return (BadPixmap);
	} else {
	    REF		pGC;
	    CONTEXT	ctx;
	    GRAPHICS_CONTEXT	gcont;
	    COLOR	color;
	    RASTER	raster;
	    SCREENINFO screen = cs_screeninfo(src);
	    static Static_Obj(shape, static struct class_SHAPE);
	    static int init;

	    if (init == 0) {
		Static_Shape(&shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
		init = 1;
	    }
	    Bound_Shape(&shape, 0, 0, width, height);

	    t = cs_create_orphan_canvas(1, 1, width, height, screen);
	    raster = canvas_get_retainedpart(ocanvas_of(t));
	    pGC = GetScratchGC(1, screen);
	    xcs_setdrawableonly(pGC, gcont, ctx, t);
	    Set_Context(ctx, CTX_COLOR, Color_Index(&color, 1));
	    Set_Context(ctx, CTX_SHADE, CTX_FILL_SOLID);
	    Set_Context(ctx, CTX_RASTER, raster);
	    Display_Shape(&shape, ctx, 0);

	    FreeScratchGC(pGC);
	    msk = t;
	}
    } 
    if (cs_width(src) != cs_width(msk) 
	|| cs_height(src) != cs_height(msk)
       	|| cs_visual_depth(src) != 1 
	|| cs_visual_depth(msk) != 1)
      return BadMatch;

    if ((int)stuff->x > width || (int)stuff->y > height)
	return (BadMatch);

    foregrnd.type = 0;
    foregrnd.red = (unsigned char) (stuff->foreRed >> 8);
    foregrnd.green = (unsigned char) (stuff->foreGreen >> 8);
    foregrnd.blue = (unsigned char) (stuff->foreBlue >> 8);

    backgrnd.type = 0;
    backgrnd.red = (unsigned char) (stuff->backRed >> 8);
    backgrnd.green = (unsigned char) (stuff->backGreen >> 8);
    backgrnd.blue = (unsigned char) (stuff->backBlue >> 8);

    cursor = cs_createrastercursor(src, msk, &foregrnd, &backgrnd,
	(int) stuff->x, (int) stuff->y, cs_width(src), cs_height(src));

    if (!is_ref_zero(t))
        decref(t);

    if (!is_ref_zero(cursor) && AddREFResource(stuff->cid, RT_CURSOR, cursor))
        return (client->noClientException);
    return BadAlloc;
}

/*
 * REMIND protocol requires positioning of glyphs so hot-spots are coincident
 */
int
ProcCreateGlyphCursor( client)
    register ClientPtr client;
{
    REF  sourcefont;
    REF  maskfont;
    REF pCursor;
    struct packedcolor	foregrnd;
    struct packedcolor	backgrnd;

    REQUEST(xCreateGlyphCursorReq);

    REQUEST_SIZE_MATCH(xCreateGlyphCursorReq);
    LEGAL_NEW_RESOURCE(stuff->cid, client);

    sourcefont = REFLookupIDByType(stuff->source, RT_FONT);
    maskfont = REFLookupIDByType(stuff->mask, RT_FONT);

    if (equal_ref(sourcefont, NULLREF)) {
	client->errorValue = stuff->source;
	return(BadFont);
    }

    /* if there is no maskfont, there's no mask, and all the src
     * is shown..  the easy way to do this is to make the mask == src.
     *   
     * at least, i *think* thats right....
     */  
    if (is_ref_zero(maskfont) || (stuff->maskChar == NULL)) {
        maskfont = sourcefont;
        stuff->maskChar = stuff->sourceChar;
    }

    foregrnd.type = 0;
    foregrnd.red = (unsigned char) (stuff->foreRed >> 8);
    foregrnd.green = (unsigned char) (stuff->foreGreen >> 8);
    foregrnd.blue = (unsigned char) (stuff->foreBlue >> 8);

    backgrnd.type = 0;
    backgrnd.red = (unsigned char) (stuff->backRed >> 8);
    backgrnd.green = (unsigned char) (stuff->backGreen >> 8);
    backgrnd.blue = (unsigned char) (stuff->backBlue >> 8);

    pCursor = cs_createglyphcursor(NULLREF, sourcefont, maskfont,
		stuff->sourceChar, stuff->maskChar, &foregrnd, &backgrnd);
    if (is_ref_zero(pCursor))
	return(BadValue);
    if (AddREFResource(stuff->cid, RT_CURSOR, pCursor))
        return client->noClientException;
    return BadAlloc;
}


int
ProcFreeCursor(client)
    register ClientPtr client;
{
    REF pCursor;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);
    pCursor = REFLookupIDByType(stuff->id, RT_CURSOR);
    if (!is_ref_zero(pCursor)) {
	FreeResource( stuff->id, RT_NONE);
	return (client->noClientException);
    } else {
        client->errorValue = stuff->id;
	return (BadCursor);
    }
}

int
ProcQueryBestSize   (client)
    register ClientPtr client;
{
    xQueryBestSizeReply	*reply;
    REF pDraw;
    unsigned short width, height;
    REQUEST(xQueryBestSizeReq);

    REQUEST_SIZE_MATCH(xQueryBestSizeReq);
    if ((stuff->class != CursorShape) && 
	(stuff->class != TileShape) && 
	(stuff->class != StippleShape)) {

        client->errorValue = stuff->class;
        return(BadValue);
    }

    pDraw = LOOKUP_DRAWABLE(stuff->drawable, client);
    if (is_ref_zero(pDraw)) {                /* can be inputonly */
	pDraw = LookupWindow(stuff->drawable, client);
        if (is_ref_zero(pDraw))
            return (BadDrawable);
    }

    /* can't query a stipple or tile with a InputOnly window */
    if ((stuff->class != CursorShape) && cs_transparent(pDraw)) {
        client->errorValue = stuff->drawable;
        return (BadMatch);
        }

    width = stuff->width;
    height = stuff->height;
    (* cs_screeninfo(pDraw)->QueryBestSize)(stuff->class, &width,
			       &height, (cs_screeninfo(pDraw)->display));

    GetReply(QueryBestSize, reply);
    reply->type = X_Reply;
    reply->length = 0;
    reply->sequenceNumber = client->sequence;
    reply->width = width;
    reply->height = height;
    SwapReply(QueryBestSize, reply);
    return (client->noClientException);
}


int
ProcSetScreenSaver            (client)
    register ClientPtr client;
{
    int blankingOption, exposureOption;
    REQUEST(xSetScreenSaverReq);

    REQUEST_SIZE_MATCH(xSetScreenSaverReq);

    blankingOption = stuff->preferBlank;
    if ((blankingOption != DontPreferBlanking) &&
        (blankingOption != PreferBlanking) &&
        (blankingOption != DefaultBlanking))
        return BadMatch;

    exposureOption = stuff->allowExpose;
    if ((exposureOption != DontAllowExposures) &&
        (exposureOption != AllowExposures) &&
        (exposureOption != DefaultExposures))
        return BadMatch;

    if ((stuff->timeout < -1) || (stuff->interval < -1))
        return BadValue;

    if (blankingOption == DefaultBlanking)
        ScreenSaverBlanking = defaultScreenSaverBlanking;
    else
        ScreenSaverBlanking = blankingOption;

    if (exposureOption == DefaultExposures)
        ScreenSaverAllowExposures = defaultScreenSaverAllowExposures;
    else
        ScreenSaverAllowExposures = exposureOption;

    if (stuff->timeout >= 0)
	ScreenSaverTime = NormalizeTimeStamp(stuff->timeout, 0);
    else 
	ScreenSaverTime = defaultScreenSaverTime;

    if (stuff->interval >= 0)
	ScreenSaverInterval = NormalizeTimeStamp(stuff->interval, 0);
    else
	ScreenSaverInterval = defaultScreenSaverInterval;

    return (client->noClientException);
}

int
ProcGetScreenSaver(client)
    register ClientPtr client;
{
    xGetScreenSaverReply *rep;

    GetReply(GetScreenSaver, rep);

    rep->type = X_Reply;
    rep->length = 0;
    rep->sequenceNumber = client->sequence;
    rep->timeout = ScreenSaverTime.wsec;
    rep->interval = ScreenSaverInterval.wsec;
    rep->preferBlanking = ScreenSaverBlanking;
    rep->allowExposures = ScreenSaverAllowExposures;
    SwapReply(GetScreenSaver, rep);
    return (client->noClientException);
}

int
ProcChangeHosts(client)
    register ClientPtr client;
{
    REQUEST(xChangeHostsReq);
    int result;

    REQUEST_FIXED_SIZE(xChangeHostsReq, stuff->hostLength);

    if(stuff->mode == HostInsert)
	result = AddHost(client, (int)stuff->hostFamily, stuff->hostLength, 
		(pointer)&stuff[1]);
    else if (stuff->mode == HostDelete)
	result = RemoveHost(client, (int)stuff->hostFamily, 
			    stuff->hostLength,  (pointer)&stuff[1]);  
    else {   
        client->errorValue = stuff->mode;
        return BadValue;
    }
    if (!result)
        result = client->noClientException;
    return (result);
}

int
ProcListHosts(client)
    register ClientPtr client;
{
    struct object obj;
    struct object *optop;
    struct object *hosts;
    int i;
    xListHostsReply     reply;
    char                name[128];
    int                 hlength, hfamily;
    unsigned char       *haddress;
    pointer             datap = NULL;
    register pointer    ptr;
    register int        nbytes = 0;
    register int        obytes;
    register int        len;
    int                 bogusName = 0;
    REQUEST(xListHostsReq);

    REQUEST_SIZE_MATCH(xListHostsReq);

    obj = get_cache(listhosts_keyword);
    obj.executable = TRUE;
    if (!ExecuteDoIt(current_process, &obj))
	return BadImplementation;
    /*
     * optop[-2] has AccessEnabled?
     * optop[-1] has [host host host ...]
     */
    if (underflow_check(current_process, 2)) {
        /* BUG FIXED: ProcListHosts didn't check ostack underflow */
        return BadImplementation;
    }

    optop = current_process->ostack_ptr;
    if (!is_array_type(optop[-1].type) || optop[-2].type != boolean_type)
	return BadImplementation;

    reply.type = X_Reply;
    reply.sequenceNumber = client->sequence;
    reply.nHosts = optop[-1].value.subarray.length;

    reply.enabled = (optop[-2].value.boolean != FALSE);
    hosts = corpus_of(optop[-1])->corpus.array.objects
       + optop[-1].value.subarray.start;

    for (i = 0; i < (int)reply.nHosts; i++) {
	struct name_data *kwd;

	if (hosts->type != name_type)
	    continue;

	kwd = (struct name_data *) entity_addr(*hosts);
        assert(kwd->namelen < 128);
	strncpy(name, kwd->name, kwd->namelen);
	name[kwd->namelen] = '\0';

	if (!get_hostaddress(name, &hfamily, &hlength, &haddress)) {
	  hosts++;
	  bogusName++;
	  continue;
	}
	len = (((hlength+3) >> 2) << 2);
	obytes = nbytes;
	nbytes += len + sizeof(xHostEntry);
	datap = (pointer) prealloc((char *)datap, nbytes);
	ptr = datap + obytes;
	((xHostEntry *)ptr)->family = hfamily;
	((xHostEntry *)ptr)->length = len;
	ptr += sizeof(xHostEntry);
	xnewscopy((char *)ptr, (char *)haddress, len);
	hosts++;
    }
    reply.nHosts -= bogusName;
    reply.length = nbytes >> 2;

    WriteReplyToClient(client, sizeof(xListHostsReply), &reply);
    client->pSwapReplyFunc = SLHostsExtend;
    WriteSwappedDataToClient(client, nbytes, datap);
    if (datap)
        pfree((char *)datap);

    object_decref(&optop[-1]);
    current_process->ostack_ptr -= 2;
    return Success;
}

int
ProcChangeAccessControl(client)
    register ClientPtr client;
{
    struct object obj;
    REQUEST(xSetAccessControlReq);
    register struct object *optop;

    REQUEST_SIZE_MATCH(xSetAccessControlReq);

    if (overflow_check(current_process, 1))
	return BadAlloc;

    optop = current_process->ostack_ptr;
    if (stuff->mode == EnableAccess) {
	set_boolean_object(optop, TRUE);
    } else if (stuff->mode == DisableAccess) {
	set_boolean_object(optop, FALSE);
    } else {
        client->errorValue = stuff->mode;
        return BadValue;
    }

    current_process->ostack_ptr++;

    obj = new_name_from_str("XSetAccessControl");
    obj.executable = TRUE;

    if (!ExecuteDoIt(current_process, &obj))
	return BadImplementation;

    return Success;
}

/*
 * Kill the client who owns the resource specified in the request,
 * not the client argument, which merely holds the request buffer.
 */
int
ProcKillClient(client)
    register ClientPtr client;
{
    extern int time_to_yield;
    REQUEST(xResourceReq);

    REQUEST_SIZE_MATCH(xResourceReq);

    /*
     * still a legitimate client
     * This is to keep the X11_exec loop from thinking that we are
     */
    if (client->index == CLIENT_ID(stuff->id)) {
	MarkClientException(client);
    } else if (do_ProcKillClient(stuff->id) == BadValue) {
        client->errorValue = stuff->id;
	return BadValue;
    }
    time_to_yield = 1;
    return (client->noClientException);
}


int
do_ProcKillClient(id)
    XID id;
{
    register int clientIndex, i;
    register struct execution_environment *ia;
    register ClientPtr doomedClient;
    REF pResource;

    /*
     * AllTemporary means clean up the resources of all clients that
     * have closed with closedown mode RetainedTemporary.
     */
    if (id == AllTemporary) {
	clientIndex = currentMaxClients;
	for (i = 0; i < clientIndex; i++)	{
	    doomedClient = clients[i];
	    if (doomedClient && 
		doomedClient->closeDownMode == RetainTemporary) {
		ia = (struct execution_environment *) 
			entity_addr(doomedClient->input_agent);
		/* make sure it goes away this time */
		if (ia) {
		    doomedClient->closeDownMode = DestroyAll;
		    x_kill_one_process(ia);
		} else {
		    RescueSaveSet(i);
		    CloseDownConnection(doomedClient);
		}
	    }
	}
        return (Success);
    }
    pResource = REFLookupIDByClass(id, RC_ANY);

    clientIndex = CLIENT_ID(id);

    /*
     * clientIndex indicates the client to kill.
     * pResource indicates whether stuff->id maps to a valid resource.
     * doomedClient is the client indexed by clientIndex.
     * priv is the OSprivate of doomedClient, should never be null.
     * ia is the doomedClient's input agent, should never be null.
     */
    if (clientIndex && !is_ref_zero(pResource)
	&& (doomedClient = clients[clientIndex])) {

	ia = (struct execution_environment *)
		entity_addr(doomedClient->input_agent);
    	/*
    	 * If the client is gone,
    	 * clean up its resources; otherwise, just close the connection.
    	 */
    	if (ia) {
	    doomedClient->closeDownMode = DestroyAll;
            x_kill_one_process(ia);
	} else {
	    RescueSaveSet(clientIndex);
	    CloseDownConnection(doomedClient);
	}
	return (Success);
    } else   /* can't kill client 0, which is server */ {
	return (BadValue);
    }
}

int
ProcSetFontPath(client)
    register ClientPtr client;
{
    unsigned char	*ptr;
    unsigned long	total;
    long		nfonts;
    int			n, result;
    REQUEST(xSetFontPathReq);

    REQUEST_AT_LEAST_SIZE(xSetFontPathReq);

    total = (stuff->length << 2) - sizeof(xSetFontPathReq);
    ptr = (unsigned char *)&stuff[1];
    nfonts = stuff->nFonts;
    while (--nfonts >= 0)
    {
        if ((total == 0) || (total < (n = (*ptr + 1))))
            return(BadLength);
        total -= n;
        ptr += n;
    }
    if (total >= 4)
        return(BadLength);
    result = SetFontPath((long)stuff->nFonts, (char *)&stuff[1]);
    if (!result)
	result = client->noClientException;
    return (result);
}

int
ProcGetFontPath(client)
    register ClientPtr client;
{
    xGetFontPathReply reply;
    unsigned char *fontpath;
    unsigned char *buffer, *buf, *len;
    unsigned char *raw, *start;
    register int num_paths = 1, full_length, rep_length;
    unsigned char *GetFontPath();
    REQUEST (xReq);

    REQUEST_SIZE_MATCH(xReq);

    if (!(fontpath = GetFontPath()))
        return BadImplementation;

    reply.type = X_Reply;
    reply.sequenceNumber = client->sequence;

    /* decompose path */
    /* Xlib wants the reply as a single long sequence of chars,
     * with a leading single char as the length of each directory
     * name followed by a string of that length (the name itself).  
     */
    full_length = strlen(fontpath);
    buffer = buf = (unsigned char *) ALLOCATE_LOCAL(full_length + 1);
    if (!buffer && full_length)
	return(BadAlloc);
    raw = start = fontpath;

    /* skip this one, since that's where the length will land */
    len = buf++;
    while (full_length-- > 0) {
        if (*raw == ':') {
                /* once it's counted, put it's size at the head */
                *len = (unsigned char) (raw - start);
                start = ++raw;
                len = buf++;
                num_paths++;
        } else
                *buf++ = *raw++;
    }

    *len = (unsigned char) (raw - start);
    /* round to multiple of 4 */
    rep_length = (buf - buffer + 3) & ~3;
    reply.length = rep_length >> 2;
    reply.nPaths = num_paths;

    WriteReplyToClient(client, sizeof reply, (unsigned char *) &reply);
    WriteToClient(client, rep_length, buffer);

    DEALLOCATE_LOCAL(buffer);

    return(client->noClientException);
}


int
ProcChangeCloseDownMode(client)
    register ClientPtr client;
{
    REQUEST(xSetCloseDownModeReq);

    REQUEST_SIZE_MATCH(xSetCloseDownModeReq);

    if ((stuff->mode == AllTemporary) ||
        (stuff->mode == RetainPermanent) ||
        (stuff->mode == RetainTemporary)) {
        client->closeDownMode = stuff->mode;
        return (client->noClientException);
    } else   {
	client->errorValue = stuff->mode;
	return (BadValue);
    }
}

int
ProcForceScreenSaver(client)
    register ClientPtr client;
{    
    REQUEST(xForceScreenSaverReq);

    REQUEST_SIZE_MATCH(xForceScreenSaverReq);

    if ((stuff->mode != ScreenSaverReset) && 
	(stuff->mode != ScreenSaverActive)) {
        client->errorValue = stuff->mode;
        return BadValue;
    }
    SaveScreens(SCREEN_SAVER_FORCER, stuff->mode);
    return client->noClientException;
}

int ProcNoOperation(client)
    register ClientPtr client;
{
    REQUEST(xReq);

    REQUEST_AT_LEAST_SIZE(xReq);

    /* noop -- don't do anything */
    return(client->noClientException);
}

void
InitProcVectors()
{
    int i;
    for (i = 0; i<256; i++) {
	if(!ProcVector[i]) {
            ProcVector[i] = SwappedProcVector[i] = ProcBadRequest;
	    ReplySwapVector[i] = NotImplemented;
	}
    }
    for(i = LASTEvent; i < 128; i++) {
	EventSwapVector[i] = NotImplemented;
    }

}

  /*
   * Return the index of an available slot in the clients array. 
   */
int
NextAvailableClient()
{
    register int i;

    if ((i = nextFreeClientID) == MAXCLIENTS)
       return -1;

    /*
     * Processes may want resources only, but are
     * otherwise not treated as X clients
     */

    while ((++nextFreeClientID < MAXCLIENTS)
		&& (clients[nextFreeClientID]
			|| isClientResourceTaken(nextFreeClientID)));
        /* nothing */;

    return i;
}

/************************
 * ClientPtr NewClient()
 *
 * OS depedent portion can't assign client id's because of CloseDownModes.
 * Returns NULL if the there are no free clients.
 *************************/

ClientPtr
NewClient(pool, i)
    Pool *pool;
    register int i;	/* Free index in clients table */
{
    register ClientPtr client;

    if (!(client = (ClientPtr) palloc(pool, sizeof(ClientRec))))
	return NullClient;
    MA_create(interpreter_family, x_client, sizeof(ClientRec));
    memset(client, 0, sizeof(ClientRec));
    client->index = i;
    client->sequence = 0; 
    client->clientAsMask = i << CLIENTOFFSET;
    client->closeDownMode = DestroyAll;
    client->lastDrawable = NULLREF;
    client->lastDrawableID = INVALID;
    client->lastGC = NULLREF;
    client->lastGCID = INVALID;
    client->noClientException = Success;
    client->numSaved = 0;
    client->saveSet = (REF *)NULL;
    client->clientXInitDone = FALSE;
    clients[i] = client;		/* Handles the server (0) case too */

    if (i >= currentMaxClients)
	currentMaxClients = i + 1;

    return(client);
}

SendConnectionSetupInfo(client)
    ClientPtr client;
{
    xWindowRoot *root;
    xDepth	*depth;
    int i, j;
    int offset, depths;
    DISPLAYINFO displayinfo;

    ((xConnSetup *)ConnectionInfo)->ridBase = client->clientAsMask;
    ((xConnSetup *)ConnectionInfo)->ridMask = 0xfffff;

    /* fill in the "currentInputMask" */
    root = (xWindowRoot *)(ConnectionInfo + connBlockScreenStart);
    displayinfo = cs_displayinfo();

    for (i = 0; i < displayinfo->numScreens; i++) 	{
        root->currentInputMask = xcs_allmask(WindowTable[i]);
	/* Take into account the depths and their visuals */
	offset = sizeof(xWindowRoot);
	for (j = 0; j < (int)root->nDepths; j++)	{
	    depth = (xDepth *) ((int) root + offset);
	    offset += (depth->nVisuals * sizeof(xVisualType));
	    offset += sizeof(xDepth);
	}
	root = (xWindowRoot *) ((int) root + offset);
    }

    if (client->swapped) {
	WriteSConnSetupPrefix(client, &connSetupPrefix);
        WriteSConnectionInfo(client, 
		(unsigned long)(connSetupPrefix.length << 2), ConnectionInfo);
    } else {
        WriteToClient(client, sizeof(xConnSetupPrefix), 
		(char *) &connSetupPrefix);
        WriteToClient(client, connSetupPrefix.length << 2, ConnectionInfo);
    }
}

/*****************
 * Oops
 *    Send an Error back to the client. 
 *****************/

/* JW
Oops (client, reqCode, minorCode, status)
    ClientPtr client;
    unsigned  reqCode, minorCode;
    int status;
{
    xError rep;

    rep.type = X_Error;
    rep.sequenceNumber = client->sequence;
    rep.errorCode = status;
    rep.majorCode = reqCode;
    rep.minorCode = minorCode;
    rep.resourceID = client->errorValue;

    WriteEventsToClient (client, 1, (xEvent *) &rep); 
}
*/

/*
 * There is a similar macro in the server that does not return
 * a value. Because calls to the PostScript interpreter are relatively rare
 * from X11 we take a slight performance hit by having this be a function.
 */

int
overflow_check(ee, n) 
    register struct execution_environment *ee;
    register int n;
{
    if (ee->ostack_ptr + n > ee->ostack_limit)
        return grow_ostack(ee, n);
    return FALSE;
}

int
underflow_check(ee, n)
    register struct execution_environment *ee;
    register int n;
{
    if (ee->ostack_ptr - n < ee->ostack_base)
	return TRUE;
    return FALSE;
}
