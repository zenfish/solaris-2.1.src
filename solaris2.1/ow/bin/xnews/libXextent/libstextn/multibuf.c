#ident "@(#)multibuf.c	1.24 92/07/06 LIBXEXTENT MIT"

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

MIT DISCLAIMS ALL WARRANTIES WITH REGARD TO  THIS  SOFTWARE,
INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FIT-
NESS FOR A PARTICULAR PURPOSE. IN NO EVENT SHALL MIT BE  LI-
ABLE  FOR  ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE,  DATA  OR
PROFITS,  WHETHER  IN  AN  ACTION OF CONTRACT, NEGLIGENCE OR
OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION  WITH
THE USE OR PERFORMANCE OF THIS SOFTWARE.

********************************************************/

/* $XConsortium: multibuf.c,v 1.7 89/12/10 11:03:48 rws Exp $ */


#define NEED_REPLIES
#define NEED_EVENTS

/* #include <stdio.h> */
#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11server/pixmapstr.h>
#include <Xext/Xr4compat.h>
#include <X11server/misc.h>
#include <X11server/windowstr.h>
#include <X11server/extnsionst.h>
#include <X11server/gcstruct.h>
#include <X11server/dixutil.h>

#define _MULTIBUF_SERVER_	/* don't want Xlib structures */
#include <Xext/multibufst.h>
#include <sys/time.h>
#include <nucleus/time.h>
#include <cscript/cscript.h>
#include <cscript/cs_canvas.h>

/* typedef fract int;		defined several other places */

extern	void			(* EventSwapVector[]) ();

/*
 * per-Multibuffer data
 */
 
typedef struct _Multibuffers	*MultibuffersPtr;

#define SameClient(obj,client) \
	(CLIENT_BITS((obj)->resource) == (client)->clientAsMask)
#define rClient(obj) (clients[CLIENT_ID((obj)->resource)])
#define bClient(b)   (clients[CLIENT_ID(xcs_id(b->pPixmap))])

#define ValidEventMasks (ExposureMask|MultibufferClobberNotifyMask|MultibufferUpdateNotifyMask)

typedef struct _Multibuffer {
    MultibuffersPtr pMultibuffers;  /* associated window data */
    Mask	    eventMask;	    /* MultibufferClobberNotifyMask|ExposureMask|MultibufferUpdateNotifyMask */
    Mask	    otherEventMask; /* mask of all other clients event masks */
    OtherClients    *otherClients;
    int		    number;	    /* index into array */
    int		    side;	    /* alwys Mono */
    int		    clobber;	    /* Unclobbered, PartiallyClobbered, FullClobbered */
    REF		    pPixmap;	    /* associated pixmap */
} MultibufferRec, *MultibufferPtr;

/*
 * per-window data
 */

typedef struct _Multibuffers {
    REF	pWindow;			/* associated window */
    int		numMultibuffer;		/* count of buffers */
    int		displayedMultibuffer;	/* currently active buffer */
    int		updateAction;		/* Undefined, Background, Untouched, Copied */
    int		updateHint;		/* Frequent, Intermittent, Static */
    int		windowMode;		/* always Mono */

    TimeStamp	lastUpdate;		/* time of last update */

    unsigned short	width, height;	/* last known window size */
    short		x, y;		/* for static gravity */

    MultibufferPtr	buffers;
} MultibuffersRec;

/*
 * per display-image-buffers request data.
 */

typedef struct _DisplayRequest {
    struct _DisplayRequest	*next;
    TimeStamp			activateTime;
    ClientPtr			pClient;
    XID				id;
} DisplayRequestRec, *DisplayRequestPtr;

static unsigned char	MultibufferReqCode;
static int		MultibufferEventBase;
static int		MultibufferErrorBase;

static void		PerformDisplayRequest ();
static void		DisposeDisplayRequest ();
static Bool		QueueDisplayRequest ();

static void		MultibufferExpose ();
static void		MultibufferUpdate ();
static void		MultibufferClobber ();
static void		AliasMultibuffer ();
static void		DisposeMultibuffers ();

static void		RecalculateMultibufferOtherEvents ();
static int		EventSelectForMultibuffer();

/*
 * The Pixmap associated with a buffer can be found as a resource
 * with this type
 */
static RESTYPE		MultibufferDrawableResType;
static void		MultibufferDrawableDelete ();
/*
 * The per-buffer data can be found as a resource with this type.
 * the resource id of the per-buffer data is the same as the resource
 * id of the pixmap
 */
static RESTYPE		MultibufferResType;
static void		MultibufferDelete ();
/*
 * The per-window data can be found as a resource with this type,
 * using the window resource id
 */
static RESTYPE		MultibuffersResType;
static void		MultibuffersDelete ();
/*
 * Per display-buffers request is attached to a resource so that
 * it will disappear if the client dies before the request should
 * be processed
 */
static RESTYPE		DisplayRequestResType;
static void		DisplayRequestDelete ();
/*
 * Clients other than the buffer creator attach event masks in
 * OtherClient structures; each has a resource of this type.
 */
static RESTYPE		OtherClientResType;
static void		OtherClientDelete ();

#ifdef DEBUG
void check_pixmap_refcounts();
#define CHECK_PIXMAP_REFCOUNTS(x) check_pixmap_refcounts(x)
#else
#define CHECK_PIXMAP_REFCOUNTS(x)
#endif


/* This stuff should be elsewhere */
#define visual_get_visDepth(xxx) ((xxx)->visDepth)
#define cs_visual_visDepth(visual)						\
	visual_get_visDepth(vis_ref(visual))

/****************
 * MultibufferExtensionInit
 *
 * Called from InitExtensions in initext.c
 *
 ****************/

static int		ProcMultibufferDispatch(), SProcMultibufferDispatch();
static void		MultibufferResetProc();
static void		SClobberNotifyEvent(), SUpdateNotifyEvent();

static void		MultibufferResizeAfter();
static void		GravityTranslate();



void
MultibufferExtensionInit()
{
    ExtensionEntry	    *extEntry;
    struct object obj;
    /*
     * create the resource types
     */
    MultibufferDrawableResType =
      CreateNewResourceType(MultibufferDrawableDelete)
	| RC_CACHED|RC_DRAWABLE | RC_ENTITY;
    MultibufferResType = CreateNewResourceType(MultibufferDelete);
    MultibuffersResType = CreateNewResourceType(MultibuffersDelete);
    DisplayRequestResType = CreateNewResourceType(DisplayRequestDelete);
    OtherClientResType = CreateNewResourceType(OtherClientDelete);
    if (MultibufferDrawableResType && MultibufferResType &&
	MultibuffersResType && DisplayRequestResType &&
	OtherClientResType &&
	(extEntry = AddExtension(MULTIBUFFER_PROTOCOL_NAME,
				 MultibufferNumberEvents, 
				 MultibufferNumberErrors,
				 ProcMultibufferDispatch,
				 SProcMultibufferDispatch,
				 MultibufferResetProc,
				 StandardMinorOpcode)))
      {
	  MultibufferReqCode = (unsigned char)extEntry->base;
	  MultibufferEventBase = extEntry->eventBase;
	  MultibufferErrorBase = extEntry->errorBase;
	  EventSwapVector[MultibufferEventBase + MultibufferClobberNotify] =
	    SClobberNotifyEvent;
	  EventSwapVector[MultibufferEventBase + MultibufferUpdateNotify] =
	    SUpdateNotifyEvent;
      }
}

/*ARGSUSED*/
static void
MultibufferResetProc (extEntry)
ExtensionEntry	*extEntry;
{
  /* Nothing needed here, since we don't use screen privates. */
}


static int
ProcGetBufferVersion (client)
    register ClientPtr	client;
{
    REQUEST(xMbufGetBufferVersionReq);
    xMbufGetBufferVersionReply	rep;
    register int		n;

    REQUEST_SIZE_MATCH (xMbufGetBufferVersionReq);
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.majorVersion = MULTIBUFFER_MAJOR_VERSION;
    rep.minorVersion = MULTIBUFFER_MINOR_VERSION;
    if (client->swapped) {
    	swaps(&rep.sequenceNumber, n);
    	swapl(&rep.length, n);
    }
    WriteToClient(client, sizeof (xMbufGetBufferVersionReply), (char *)&rep);
    return (client->noClientException);
}

/*
 * try_mpg_multibuffering()
 *
 * if the given RASTER supports mpg hardware multibuffering
 * 	for the given Update mode and number of buffers
 *	 Setup the WindowRaster to have the right number of buffers
 *	 return 1
 * else
 *       return 0
 *
 * TODO: should be able to mpg multibufering if
 *   	updateAction == MultibufferUpdateActionUntouched, its disabled now
 *
 */
static int
try_mpg_multibuffering(WindowRaster, num_buffers, updateHint, updateAction)
    RASTER	WindowRaster;
    int		num_buffers;
    int		updateHint;
    int		updateAction;
{
    int		use_mpg = 0;

    /* Only MPG devices respond have RAS_BUFFER_INFO > 0 */
    if ((updateHint == MultibufferUpdateHintFrequent) &&
	((updateAction == MultibufferUpdateActionUndefined) ||
	 (updateAction == MultibufferUpdateActionBackground)) && 
        ((int)Get_Raster(WindowRaster, RAS_BUFFER_INFO) >= num_buffers)) {

	/*
	 * Can't use MPG multibuffering on grabbed RASTERS yet
	 * because DGA clients have their own notion of how to switch buffers
	 */
        if (!Get_Raster(WindowRaster, RAS_WIN_GRAB)) {
	    if (Get_Raster(WindowRaster, RAS_DOUBLE_BUFFERED) ==
		     RAS_DOUBLE_BUFFERED_ON) {
		/*
		 * make sure that any previous double buffering is off
		 * This insures that sibling list is clear
		 */
		Set_Raster(WindowRaster, RAS_DOUBLE_BUFFERED,
			     RAS_DOUBLE_BUFFERED_OFF);
	    }

	    Set_Raster(WindowRaster, RAS_DOUBLE_BUFFERED,
		       RAS_DOUBLE_BUFFERED_ON);
	    if (Get_Raster(WindowRaster, RAS_DOUBLE_BUFFERED) ==
		     RAS_DOUBLE_BUFFERED_ON) {
		 /*
		  * RASTER supports MPG multibuffering, 
		  * now try to attach the buffers to the RASTER
		  */
		Set_Raster(WindowRaster, RAS_BUFFER_COUNT, num_buffers);
		if ((int)Get_Raster(WindowRaster, RAS_BUFFER_COUNT) 
							>= num_buffers) {
		    use_mpg = 1;	/* it worked */
		} else {
		    /* couldn't get the buffers */
		    Set_Raster(WindowRaster, RAS_DOUBLE_BUFFERED,
			     RAS_DOUBLE_BUFFERED_OFF);
		}

	    }
	}
    }
    return use_mpg;
}

static int
ProcCreateImageBuffers (client)
    register ClientPtr	client;
{
    REQUEST(xMbufCreateImageBuffersReq);
    xMbufCreateImageBuffersReply	rep;
    register int		n;
    REF			pWin;
    XID				*ids;
    int				len, nbuf;
    int				i;
    MultibuffersPtr			pMultibuffers;
    MultibufferPtr			pMultibuffer;
    SCREENINFO     pScreen;
    int				width, height, depth;
    RASTER 	WindowRaster;
    int		mpg_multibuffering = 0;

    REQUEST_AT_LEAST_SIZE (xMbufCreateImageBuffersReq);
    len = stuff->length - (sizeof(xMbufCreateImageBuffersReq) >> 2);
    if (len == 0)
	return BadLength;
    pWin = LookupWindow (stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    if (cs_transparent(pWin))
	return BadMatch;
    switch (stuff->updateAction)
    {
    case MultibufferUpdateActionUndefined:
    case MultibufferUpdateActionBackground:
    case MultibufferUpdateActionUntouched:
    case MultibufferUpdateActionCopied:
	break;
    default:
	client->errorValue = stuff->updateAction;
	return BadValue;
    }
    switch (stuff->updateHint)
    {
    case MultibufferUpdateHintFrequent:
    case MultibufferUpdateHintIntermittent:
    case MultibufferUpdateHintStatic:
	break;
    default:
	client->errorValue = stuff->updateHint;
	return BadValue;
    }
    nbuf = len;
    ids = (XID *) &stuff[1];
    for (i = 0; i < nbuf; i++) {
	LEGAL_NEW_RESOURCE(ids[i], client);
    }
    /* Construct Multibuffers structure */
    pMultibuffers = (MultibuffersPtr) xalloc (sizeof (MultibuffersRec));
    if (!pMultibuffers)
	return BadAlloc;
    pMultibuffers->pWindow = pWin;
    pMultibuffers->buffers = (MultibufferPtr) xalloc (nbuf * sizeof (MultibufferRec));
    if (!pMultibuffers->buffers) {
	xfree (pMultibuffers);
	return BadAlloc;
    }
    if (!AddResource (xcs_id(pWin), MultibuffersResType,
		      (pointer) pMultibuffers)) {
	xfree (pMultibuffers->buffers);
	xfree (pMultibuffers);
	return BadAlloc;
    }
    width = cs_width(pWin);
    height = cs_height(pWin);
    depth = cs_depth(pWin);
    pScreen = cs_screeninfo(pWin);
    WindowRaster = canvas_get_screenpart(rcv_ref(pWin));
#ifdef WINDOWGRABBER
    sh_wg_lockall(WindowRaster);
#endif

    /* use MPG multibuffering if appropriate */
    if (mpg_multibuffering = try_mpg_multibuffering(WindowRaster,
			 	    nbuf,
				    (int)stuff->updateHint,
				    (int)stuff->updateAction)) {
	/* planegroups used by the RASTER may have changed so.. */
	mpg_prepare_canvas(rcv_ref(pWin));
    }

    /* Set up buffer-specific info */
    for (i = 0; i < nbuf; i++)
    {
	pMultibuffer = &pMultibuffers->buffers[i];
	pMultibuffer->eventMask = 0L;
	pMultibuffer->otherEventMask = 0L;
	pMultibuffer->otherClients = (OtherClientsPtr) NULL;
	pMultibuffer->number = i;
	pMultibuffer->side = MultibufferSideMono;
	pMultibuffer->clobber = MultibufferUnclobbered;
	pMultibuffer->pMultibuffers = pMultibuffers;

	if (!AddResource (ids[i], MultibufferResType, (pointer) pMultibuffer))
	    break;
	pMultibuffer->pPixmap = xcs_createpixmap (pScreen, width, height, depth,
				    cs_visual_visDepth(cs_get_visual(pWin)));
	if (is_ref_zero(pMultibuffer->pPixmap))
	    break;
	if (!AddREFResource (ids[i], MultibufferDrawableResType,
			     pMultibuffer->pPixmap)) {
	    FreeResource (ids[i], MultibufferResType);
	    decref (pMultibuffer->pPixmap);
	    break;
	}
	xcs_id(pMultibuffer->pPixmap) = ids[i];
	/*
	 * Try to use hardware multibuffering or (for now just Quadro) 
	 * cached rasters.
	 */
	if (stuff->updateHint == MultibufferUpdateHintFrequent ) {
	  RASTER PixmapRaster =
	      canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap));
	  /* Try to use hardware double buffering, if available. */
	  if (Get_Raster(WindowRaster, RAS_SCR_HAS_HDB) && nbuf == 2 &&
	    ((stuff->updateAction == MultibufferUpdateActionUndefined) ||
	    (stuff->updateAction == MultibufferUpdateActionBackground))) {
	        /* Non-MPG (Quaddro only) Double Buffering */
	        int visible_buffer;
		if (i == 0) {
      Assign_Obj(&(canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap))),
			WindowRaster);
		    Set_Raster(WindowRaster,
			RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_ON);
		    visible_buffer =
			Get_Raster(WindowRaster, RAS_SCR_VISIBLE_BUFFER);
		    Set_Raster(WindowRaster, RAS_BUFFER, visible_buffer);
		} else {
		    PixmapRaster = Create_Raster(RAS_CHILD, (unsigned char *)
				 (rcv_ref(pWin))->screeninfo->display);
		    Set_Raster(PixmapRaster, RAS_CACHE_SCR_RAS, WindowRaster);
      Assign_Obj(&(canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap))),
			PixmapRaster);
		    Set_Raster(PixmapRaster,
			RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_ON);
		    Set_Raster(PixmapRaster, RAS_DB_SIBLING, WindowRaster);
		    Set_Raster(WindowRaster, RAS_DB_SIBLING, PixmapRaster);
    	            Set_Raster(PixmapRaster, RAS_DIM,
			Get_Raster(WindowRaster, RAS_DIM));
    	            Set_Raster(PixmapRaster, RAS_ORG,
			Get_Raster(WindowRaster, RAS_ORG));
		    visible_buffer =
			Get_Raster(PixmapRaster, RAS_SCR_VISIBLE_BUFFER);
		    Set_Raster(PixmapRaster, RAS_BUFFER, 1 - visible_buffer);
		}					 
	  } else if (mpg_multibuffering) {
	      /* 
	       * mpg multibuffered windows have nbuf + 1 RASTERS
	       * one for the window and one for each buffer
	       */
	      PixmapRaster = Create_Raster(RAS_CHILD, (unsigned char *)
				    (rcv_ref(pWin))->screeninfo->display);
	      Set_Raster(PixmapRaster, RAS_CACHE_SCR_RAS, WindowRaster);
      Assign_Obj(&(canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap))), 
			PixmapRaster);
	      /*
	       * add PixmapRaster to the tail of the list of siblings
	       * This sets up PixmapRaster to be a proper sibling of 
	       * WindowRaster, ie: The visual, buffer count, RAS_DIM, RAS_ORG,
	       * WID,  are updated to match WindowRaster
	       */
	      Set_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED,
			RAS_DOUBLE_BUFFERED_ON);
	      Set_Raster(PixmapRaster, RAS_DB_SIBLING, WindowRaster);
	      Set_Raster(PixmapRaster, RAS_BUFFER_READ, i);
	      Set_Raster(PixmapRaster, RAS_BUFFER_WRITE, i);
	  } else Set_Raster(PixmapRaster,
			RAS_CACHE_REQUESTED, RAS_CACHE_REQUESTED_ON);
	}
    }
#ifdef WINDOWGRABBER
    sh_wg_unlockall(WindowRaster);
#endif
    pMultibuffers->numMultibuffer = i;
    pMultibuffers->displayedMultibuffer = -1;
    /* Make buffer 0 be displayed */
    if (i > 0)
	AliasMultibuffer (pMultibuffers, 0, WindowRaster);
    pMultibuffers->updateAction = stuff->updateAction;
    pMultibuffers->updateHint = stuff->updateHint;
    pMultibuffers->windowMode = MultibufferModeMono;
    pMultibuffers->lastUpdate = time_0;
    pMultibuffers->width = width;
    pMultibuffers->height = height;

    /* Set up ability to resize. */
    if (!xcs_optional(pWin))
      MakeWindowOptional(pWin);
    xcs_setresizeafter(pWin,MultibufferResizeAfter);

    /* build and send reply to client */
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.numberBuffer = pMultibuffers->numMultibuffer;
    if (client->swapped)
    {
    	swaps(&rep.sequenceNumber, n);
    	swapl(&rep.length, n);
	swaps(&rep.numberBuffer, n);
    }
    WriteToClient(client, sizeof (xMbufCreateImageBuffersReply), (char *)&rep);
    return (client->noClientException);
}


#ifndef NOTDEF

/*
 * Support for delayed multibuffer flipping.  Modified version of the MIT source.
 *
 */


/* Fix to make sure that currentTime is good enough when used here. */

static int		BlockHandlerRegistered;
static void		MultibufferBlockHandler(), MultibufferWakeupHandler();

/* Request queue.  Sorted in time-ascending order. */
static DisplayRequestPtr    pPendingRequests;

/* Remove the given request from the queue */
static void
DisposeDisplayRequest (pRequest)
    DisplayRequestPtr	pRequest;
{
    DisplayRequestPtr	pReq, pPrev;

    pPrev = 0;
    /* Fixes bug in MIT code. */
    for (pReq = pPendingRequests; pReq; pPrev = pReq, pReq = pReq->next)
	if (pReq == pRequest) {
	    if (pPrev)
	      pPrev->next = pReq->next;
	    else
	      pPendingRequests = pReq->next;
	    xfree (pReq);
	    break;
	}
}

/* Try to queue the request for later and deactivate client. */
static Bool
QueueDisplayRequest (client, activateTime)
    ClientPtr	    client;
    TimeStamp	    activateTime;
{
    DisplayRequestPtr	pRequest, pReq, pPrev;

    if (!BlockHandlerRegistered) {
	if (!RegisterBlockAndWakeupHandlers (MultibufferBlockHandler,
					     MultibufferWakeupHandler,
					     (pointer) 0))
	  return FALSE;
	BlockHandlerRegistered = TRUE;
    }
    /* Build the request structure */
    pRequest = (DisplayRequestPtr) xalloc (sizeof (DisplayRequestRec));
    if (!pRequest)
	return FALSE;
    pRequest->pClient = client;
    pRequest->activateTime = activateTime;
    pRequest->id = FakeClientID (client->index);
    if (!AddResource (pRequest->id, DisplayRequestResType, (pointer) pRequest))
    {
	xfree (pRequest);
	return FALSE;
    }

    /* Find insertion point (first queued request timed after the
       given one). */
    pPrev = 0;
    for (pReq = pPendingRequests; pReq; pReq = pReq->next)
    {
	if (CompareTimeStamps (&pReq->activateTime, &activateTime) == LATER)
	    break;
	pPrev = pReq;
    }
    /* ... and do the insertion. */
    if (pPrev)
	pPrev->next = pRequest;
    else
	pPendingRequests = pRequest;
    pRequest->next = pReq;
    if (client->swapped)
    {
    	register int    n;
    	REQUEST (xMbufDisplayImageBuffersReq);
    	
    	SwapRestL(stuff);
    	swaps (&stuff->length, n);
    	swaps (&stuff->minDelay, n);
    	swaps (&stuff->maxDelay, n);
    }
    client->sequence--;
    /* set up for retrying and pause client */
    ResetCurrentRequest (client);
    IgnoreClient (client);
    return TRUE;
}

/* Called before a blocking action (e.g., select).  We get a chance to reduce
 * the amount of time the action is allowed to block.
 */
static void
MultibufferBlockHandler (data, wt, LastSelectMask)
    pointer	    data;		/* unused */
    struct timeval  **wt;		/* wait time */
    long	    *LastSelectMask;
{
    DisplayRequestPtr	    pReq, pNext;
    TimeStamp		    newdelay, olddelay;
    int			    clientWakeup;
    static struct timeval   delay_val;

    if (!pPendingRequests)
	return;

    UpdateCurrentTime();

    /* Reactivate paused windows whose time has already come */
    clientWakeup = FALSE;
    for (pReq = pPendingRequests; pReq; pReq = pNext) {
	pNext = pReq->next;
	if (CompareTimeStamps (&pReq->activateTime, &currentTime) == LATER)
	    break;
	clientWakeup = TRUE;
	AttendClient (pReq->pClient);
	FreeResource (pReq->id, 0);
    }
    pReq = pPendingRequests;
    if (clientWakeup) {
	/*
	 * We woke somebody up, so we don't want to sleep at all
	 */
	newdelay.wsec = 0;
	newdelay.fsec = 0;
    } else {
	/*
	 * See if earliest remaining paused window needs to switch before given
	 * time
	 */
	if (!pReq)
	    return;
	newdelay = SubTimeStamps(&pReq->activateTime, &currentTime);
    }

    if (*wt == NULL)
    {
	delay_val.tv_sec = newdelay.wsec;
	delay_val.tv_usec = newdelay.fsec;
	*wt = &delay_val;
    }
    else
    {
        olddelay.fuzzycmp = 0;
	olddelay.wsec = (*wt)->tv_sec;
	olddelay.fsec = (*wt)->tv_usec;
	if (CompareTimeStamps(&newdelay, &olddelay) == EARLIER) {
	    (*wt)->tv_sec = newdelay.wsec;
	    (*wt)->tv_usec = newdelay.fsec;
	}
    }
}

/* Called after a blocking action */
static void
MultibufferWakeupHandler (data, i, LastSelectMask)
    pointer	    data;
    int		    i;
    long	    *LastSelectMask;
{
    DisplayRequestPtr	pReq, pNext;

    if (!pPendingRequests)
    {
	RemoveBlockAndWakeupHandlers (MultibufferBlockHandler,
				      MultibufferWakeupHandler,
				      (pointer) 0);
	BlockHandlerRegistered = 0;
	return;
    }

    UpdateCurrentTime();		/* update lastCachedCurrentTime */

    for (pReq = pPendingRequests; pReq; pReq = pNext)
    {
	pNext = pReq->next;
        if (CompareTimeStamps (&pReq->activateTime, &currentTime) == LATER)
	    break;
	AttendClient (pReq->pClient);
	FreeResource (pReq->id, 0);
    }
}

#else NOTDEF

/* If deactivated, just fail to set up a delayed flip.  Then we'll get an immediate
 * flip instead. */

static Bool
QueueDisplayRequest(activateTime,ppMultibuffers,ppMultibuffer,nbuf,client)
    TimeStamp activateTime;
    MultibuffersPtr *ppMultibuffers;
    MultibufferPtr *ppMultibuffer;
    int nbuf;
    ClientPtr client;
{
    return FALSE;
}

static void
DisposeDisplayRequest (pRequest)
    DisplayRequestPtr	pRequest;
{
}

#endif NOTDEF

static int
ProcDisplayImageBuffers (client)
    register ClientPtr	client;
{
    REQUEST(xMbufDisplayImageBuffersReq);
    MultibufferPtr	    *ppMultibuffer;
    MultibuffersPtr	    *ppMultibuffers;
    int		    nbuf;
    XID		    *ids;
    int		    i, j;
    CARD32	    minDelay, maxDelay;
    TimeStamp	    activateTime, bufferTime, t;

    REQUEST_AT_LEAST_SIZE (xMbufDisplayImageBuffersReq);
    nbuf = stuff->length - (sizeof (xMbufDisplayImageBuffersReq) >> 2);
    if (!nbuf)
      return Success;
    minDelay = stuff->minDelay;
    maxDelay = stuff->maxDelay;
    ids = (XID *) &stuff[1];
    ppMultibuffers = (MultibuffersPtr *) xalloc (nbuf * sizeof (MultibuffersPtr));
    ppMultibuffer = (MultibufferPtr *) xalloc (nbuf * sizeof (MultibufferPtr));
    if (!ppMultibuffers || !ppMultibuffer) {
	xfree (ppMultibuffers);
	xfree (ppMultibuffer);
	client->errorValue = 0;
	return BadAlloc;
    }
    activateTime = time_0;
    for (i = 0; i < nbuf; i++) {
	ppMultibuffer[i] = (MultibufferPtr)
	  LookupIDByType (ids[i], MultibufferResType);
	if (!ppMultibuffer[i]) {
	    xfree (ppMultibuffers);
	    xfree (ppMultibuffer);
	    client->errorValue = ids[i];
	    return MultibufferErrorBase + MultibufferBadBuffer;
	}
	ppMultibuffers[i] = ppMultibuffer[i]->pMultibuffers;
	for (j = 0; j < i; j++) {
	    if (ppMultibuffers[i] == ppMultibuffers[j]) {
		xfree (ppMultibuffers);
		xfree (ppMultibuffer);
		client->errorValue = ids[i];
		return BadMatch;
	    }
	}
	/* assert: minDelay is in msecs and fsecs are usecs */
	j = minDelay / 1000;
	t = NormalizeTimeStamp(j, (minDelay - (j * 1000)));
	bufferTime = AddTimeStamps(&ppMultibuffers[i]->lastUpdate, &t);
	  activateTime = bufferTime;
    }

    /* If it's already time to carry out the display request, or
     * if not but we are not able to enqueue it (shouldn't happen),
     * do it.
     */

    if (CompareTimeStamps(&activateTime, &currentTime) != LATER ||
	! QueueDisplayRequest (client, activateTime, client))
      PerformDisplayRequest (ppMultibuffers, ppMultibuffer, nbuf);
    xfree (ppMultibuffers);
    xfree (ppMultibuffer);
    return Success;
}

static int
ProcDestroyImageBuffers (client)
    register ClientPtr	client;
{
    REQUEST (xMbufDestroyImageBuffersReq);
    REF	pWin;
    RASTER WindowRaster;

    REQUEST_SIZE_MATCH (xMbufDestroyImageBuffersReq);
    pWin = LookupWindow (stuff->window,client);
    if (is_ref_zero(pWin))
	return BadWindow;
    WindowRaster = canvas_get_screenpart(rcv_ref(pWin));
    if (Get_Raster(WindowRaster, RAS_DOUBLE_BUFFERED))
        Set_Raster(WindowRaster, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_OFF);
    DisposeMultibuffers (pWin);
    /* Retract ResizeAfter method. */
    xcs_setresizeafter(pWin,NULL);
    return Success;
}

static int
ProcSetMultiBufferAttributes (client)
    register ClientPtr	client;
{
    REQUEST (xMbufSetMultiBufferAttributesReq);
    REF		pWin;
    MultibuffersPtr	pMultibuffers;
    int		len;
    Mask	vmask;
    Mask	index;
    CARD32	updateHint;
    XID		*vlist;

    REQUEST_AT_LEAST_SIZE (xMbufSetMultiBufferAttributesReq);
    pWin = LookupWindow (stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    pMultibuffers = (MultibuffersPtr)
      LookupIDByType (xcs_id(pWin), MultibuffersResType);
    if (!pMultibuffers)
	return BadMatch;
    len = stuff->length - (sizeof (xMbufSetMultiBufferAttributesReq) >> 2);
    vmask = stuff->valueMask;
    if (len != Ones (vmask))
	return BadLength;
    vlist = (XID *) &stuff[1];
    while (vmask)
    {
	index = (Mask) lowbit (vmask);
	vmask &= ~index;
	switch (index)
	{
	case MultibufferWindowUpdateHint:
	    updateHint = (CARD32) *vlist;
	    switch (updateHint)
	    {
	    case MultibufferUpdateHintFrequent:
	    case MultibufferUpdateHintIntermittent:
	    case MultibufferUpdateHintStatic:
		pMultibuffers->updateHint = updateHint;
		break;
	    default:
		client->errorValue = updateHint;
		return BadValue;
	    }
	    vlist++;
	    break;
	default:
	    client->errorValue = stuff->valueMask;
	    return BadValue;
	}
    }
    return Success;
}

static int
ProcGetMultiBufferAttributes (client)
    ClientPtr	client;
{
    REQUEST (xMbufGetMultiBufferAttributesReq);
    REF		pWin;
    MultibuffersPtr	pMultibuffers;
    XID		*ids;
    xMbufGetMultiBufferAttributesReply  rep;
    int		i, n;

    REQUEST_SIZE_MATCH (xMbufGetMultiBufferAttributesReq);
    pWin = LookupWindow (stuff->window, client);
    if (is_ref_zero(pWin))
	return BadWindow;
    pMultibuffers = (MultibuffersPtr)
      LookupIDByType (xcs_id(pWin), MultibuffersResType);
    if (!pMultibuffers)
	return BadAccess;
    ids = (XID *) ALLOCATE_LOCAL (pMultibuffers->numMultibuffer * sizeof (XID));
    if (!ids)
	return BadAlloc;
    for (i = 0; i < pMultibuffers->numMultibuffer; i++)
	ids[i] = xcs_id(pMultibuffers->buffers[i].pPixmap);
    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = pMultibuffers->numMultibuffer;
    rep.displayedBuffer = pMultibuffers->displayedMultibuffer;
    rep.updateAction = pMultibuffers->updateAction;
    rep.updateHint = pMultibuffers->updateHint;
    rep.windowMode = pMultibuffers->windowMode;
    if (client->swapped)
    {
    	swaps(&rep.sequenceNumber, n);
    	swapl(&rep.length, n);
	swaps(&rep.displayedBuffer, n);
	SwapLongs (ids, pMultibuffers->numMultibuffer);
    }
    WriteToClient (client, sizeof (xMbufGetMultiBufferAttributesReply), &rep);
    WriteToClient (client, (int) (pMultibuffers->numMultibuffer * sizeof (XID)), ids);
    DEALLOCATE_LOCAL((pointer) ids);
    return client->noClientException;
}

static int
ProcSetBufferAttributes (client)
    register ClientPtr	client;
{
    REQUEST(xMbufSetBufferAttributesReq);
    MultibufferPtr	pMultibuffer;
    int		len;
    Mask	vmask, index;
    XID		*vlist;
    Mask	eventMask;
    int		result;

    REQUEST_AT_LEAST_SIZE (xMbufSetBufferAttributesReq);
    pMultibuffer = (MultibufferPtr)
      LookupIDByType (stuff->buffer, MultibufferResType);
    if (!pMultibuffer)
	return MultibufferErrorBase + MultibufferBadBuffer;
    len = stuff->length - (sizeof (xMbufSetBufferAttributesReq) >> 2);
    vmask = stuff->valueMask;
    if (len != Ones (vmask))
	return BadLength;
    vlist = (XID *) &stuff[1];
    while (vmask)
    {
	index = (Mask) lowbit (vmask);
	vmask &= ~index;
	switch (index)
	{
	case MultibufferBufferEventMask:
	    eventMask = (Mask) *vlist;
	    vlist++;
	    result = EventSelectForMultibuffer (pMultibuffer, client, eventMask);
	    if (result != Success)
		return result;
	    break;
	default:
	    client->errorValue = stuff->valueMask;
	    return BadValue;
	}
    }
    return Success;
}

ProcGetBufferAttributes (client)
    register ClientPtr	client;
{
    REQUEST(xMbufGetBufferAttributesReq);
    MultibufferPtr	pMultibuffer;
    xMbufGetBufferAttributesReply	rep;
    OtherClientsPtr		other;
    int				n;

    REQUEST_SIZE_MATCH (xMbufGetBufferAttributesReq);
    pMultibuffer = (MultibufferPtr)
      LookupIDByType (stuff->buffer, MultibufferResType);
    if (!pMultibuffer)
	return MultibufferErrorBase + MultibufferBadBuffer;
    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = 0;
    rep.window = xcs_id(pMultibuffer->pMultibuffers->pWindow);
    if (bClient (pMultibuffer) == client)
	rep.eventMask = pMultibuffer->eventMask;
    else
    {
	rep.eventMask = (Mask) 0L;
	for (other = pMultibuffer->otherClients; other; other = other->next)
	    if (SameClient (other, client))
	    {
		rep.eventMask = other->mask;
		break;
	    }
    }
    rep.bufferIndex = pMultibuffer->number;
    rep.side = pMultibuffer->side;
    if (client->swapped)
    {
    	swaps(&rep.sequenceNumber, n);
    	swapl(&rep.length, n);
	swapl(&rep.window, n);
	swapl(&rep.eventMask, n);
	swaps(&rep.bufferIndex, n);
    }
    WriteToClient(client, sizeof (xMbufGetBufferAttributesReply), (char *)&rep);
    return (client->noClientException);
}

static int
ProcGetBufferInfo (client)
    register ClientPtr	client;
{
    REQUEST (xMbufGetBufferInfoReq);
    REF		    pDrawable;
    xMbufGetBufferInfoReply rep;
    SCREENINFO     pScreen;
    int			    i, j, k;
    int			    n;
    xMbufBufferInfo	    *pInfo;
    int			    nInfo;
    DEPTH		    pDepth;

    pDrawable = LookupDrawable (stuff->drawable, client);
    if (is_ref_zero(pDrawable))
	return BadDrawable;
    pScreen = cs_screeninfo(pDrawable);
    nInfo = 0;
    for (i = 0; i < pScreen->numDepths; i++)
    {
	pDepth = &pScreen->allowedDepths[i];
	nInfo += pDepth->numVids;
    }
    pInfo = (xMbufBufferInfo *)
	    ALLOCATE_LOCAL (pScreen->numVisuals * sizeof (xMbufBufferInfo));
    if (!pInfo)
	return BadAlloc;

    rep.type = X_Reply;
    rep.sequenceNumber = client->sequence;
    rep.length = nInfo * (sizeof (xMbufBufferInfo) >> 2);
    rep.normalInfo = nInfo;
    rep.stereoInfo = 0;
    if (client->swapped)
    {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
	swaps(&rep.normalInfo, n);
	swaps(&rep.stereoInfo, n);
    }

    k = 0;
    for (i = 0; i < pScreen->numDepths; i++)
    {
	pDepth = &pScreen->allowedDepths[i];
	for (j = 0; j < pDepth->numVids; j++)
	{
	    pInfo[k].visualID = cs_visual_vid(pDepth->vids[j]);
	    pInfo[k].maxBuffers = 0;
	    pInfo[k].depth = pDepth->depth;
	    if (client->swapped)
	    {
		swapl (&pInfo[k].visualID, n);
		swaps (&pInfo[k].maxBuffers, n);
	    }
	    k++;
	}
    }
    WriteToClient (client, sizeof (xMbufGetBufferInfoReply), (pointer) &rep);
    WriteToClient (client, (int) nInfo * sizeof (xMbufBufferInfo), (pointer) pInfo);
    DEALLOCATE_LOCAL ((pointer) pInfo);
    return client->noClientException;
}

static int
ProcMultibufferDispatch (client)
    register ClientPtr	client;
{
    REQUEST(xReq);
    switch (stuff->data) {
    case X_MbufGetBufferVersion:
	return ProcGetBufferVersion (client);
    case X_MbufCreateImageBuffers:
	return ProcCreateImageBuffers (client);
    case X_MbufDisplayImageBuffers:
	return ProcDisplayImageBuffers (client);
    case X_MbufDestroyImageBuffers:
	return ProcDestroyImageBuffers (client);
    case X_MbufSetMultiBufferAttributes:
	return ProcSetMultiBufferAttributes (client);
    case X_MbufGetMultiBufferAttributes:
	return ProcGetMultiBufferAttributes (client);
    case X_MbufSetBufferAttributes:
	return ProcSetBufferAttributes (client);
    case X_MbufGetBufferAttributes:
	return ProcGetBufferAttributes (client);
    case X_MbufGetBufferInfo:
	return ProcGetBufferInfo (client);
    default:
	return BadRequest;
    }
}



static int
SProcGetBufferVersion (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufGetBufferVersionReq);

    swaps (&stuff->length, n);
    return ProcGetBufferVersion (client);
}

static int
SProcCreateImageBuffers (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufCreateImageBuffersReq);

    swaps (&stuff->length, n);
    REQUEST_AT_LEAST_SIZE (xMbufCreateImageBuffersReq);
    swapl (&stuff->window, n);
    SwapRestL(stuff);
    return ProcCreateImageBuffers (client);
}

static int
SProcDisplayImageBuffers (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufDisplayImageBuffersReq);
    
    swaps (&stuff->length, n);
    REQUEST_AT_LEAST_SIZE (xMbufDisplayImageBuffersReq);
    swaps (&stuff->minDelay, n);
    swaps (&stuff->maxDelay, n);
    SwapRestL(stuff);
    return ProcDisplayImageBuffers (client);
}

static int
SProcDestroyImageBuffers (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufDestroyImageBuffersReq);
    
    swaps (&stuff->length, n);
    REQUEST_SIZE_MATCH (xMbufDestroyImageBuffersReq);
    swapl (&stuff->window, n);
    return ProcDestroyImageBuffers (client);
}

static int
SProcSetMultiBufferAttributes (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufSetMultiBufferAttributesReq);

    swaps (&stuff->length, n);
    REQUEST_AT_LEAST_SIZE(xMbufSetMultiBufferAttributesReq);
    swapl (&stuff->window, n);
    swapl (&stuff->valueMask, n);
    SwapRestL(stuff);
    return ProcSetMultiBufferAttributes (client);
}

static int
SProcGetMultiBufferAttributes (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufGetMultiBufferAttributesReq);

    swaps (&stuff->length, n);
    REQUEST_AT_LEAST_SIZE(xMbufGetMultiBufferAttributesReq);
    swapl (&stuff->window, n);
    return ProcGetMultiBufferAttributes (client);
}

static int
SProcSetBufferAttributes (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufSetBufferAttributesReq);

    swaps (&stuff->length, n);
    REQUEST_AT_LEAST_SIZE(xMbufSetBufferAttributesReq);
    swapl (&stuff->buffer, n);
    swapl (&stuff->valueMask, n);
    SwapRestL(stuff);
    return ProcSetBufferAttributes (client);
}

static int
SProcGetBufferAttributes (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufGetBufferAttributesReq);

    swaps (&stuff->length, n);
    REQUEST_AT_LEAST_SIZE(xMbufGetBufferAttributesReq);
    swapl (&stuff->buffer, n);
    return ProcGetBufferAttributes (client);
}

static int
SProcGetBufferInfo (client)
    register ClientPtr	client;
{
    register int    n;
    REQUEST (xMbufGetBufferInfoReq);

    swaps (&stuff->length, n);
    REQUEST_SIZE_MATCH (xMbufGetBufferInfoReq);
    swapl (&stuff->drawable, n);
    return ProcGetBufferInfo (client);
}

static int
SProcMultibufferDispatch (client)
    register ClientPtr	client;
{
    REQUEST(xReq);
    switch (stuff->data) {
    case X_MbufGetBufferVersion:
	return SProcGetBufferVersion (client);
    case X_MbufCreateImageBuffers:
	return SProcCreateImageBuffers (client);
    case X_MbufDisplayImageBuffers:
	return SProcDisplayImageBuffers (client);
    case X_MbufDestroyImageBuffers:
	return SProcDestroyImageBuffers (client);
    case X_MbufSetMultiBufferAttributes:
	return SProcSetMultiBufferAttributes (client);
    case X_MbufGetMultiBufferAttributes:
	return SProcGetMultiBufferAttributes (client);
    case X_MbufSetBufferAttributes:
	return SProcSetBufferAttributes (client);
    case X_MbufGetBufferAttributes:
	return SProcGetBufferAttributes (client);
    case X_MbufGetBufferInfo:
	return SProcGetBufferInfo (client);
    default:
	return BadRequest;
    }
}

static void
SUpdateNotifyEvent (from, to)
    xMbufUpdateNotifyEvent	*from, *to;
{
    to->type = from->type;
    cpswaps (from->sequenceNumber, to->sequenceNumber);
    cpswapl (from->buffer, to->buffer);
    cpswapl (from->timeStamp, to->timeStamp);
}

static void
SClobberNotifyEvent (from, to)
    xMbufClobberNotifyEvent	*from, *to;
{
    to->type = from->type;
    cpswaps (from->sequenceNumber, to->sequenceNumber);
    cpswapl (from->buffer, to->buffer);
    to->state = from->state;
}



/* Should (?) be in windowstr.h, along with xcs_backmap and xcs_backpixel */
#define	xcs_background(cv) \
	(((XNCANVAS) entity_addr(cv))->background)

static void
SetupBackgroundPainter (pWin, pGC)
    REF	pWin;
    REF	pGC;
{
    XID		    gcvalues[4];
    int		    ts_x_origin, ts_y_origin;
    PixUnion	    background;
    int		    bgState;
    Mask	    gcmask;

    /*
     * set up the gc to clear the pixmaps;
     */
    ts_x_origin = ts_y_origin = 0;

    bgState = xcs_backgroundstate(pWin);
    background = xcs_background(pWin);
    if (bgState == ParentRelative) {
	REF	pParent;

	pParent = pWin;
	while (xcs_backgroundstate(pParent) == ParentRelative) {
	    ts_x_origin -= cs_xrelpos(pParent);
	    ts_y_origin -= cs_yrelpos(pParent);
	    pParent = cs_parent(pParent);
	}
	bgState = xcs_backgroundstate(pParent);
	background = xcs_background(pParent);
    }

    /*
     * First take care of any ParentRelative stuff by altering the
     * tile/stipple origin to match the coordinates of the upper-left
     * corner of the first ancestor without a ParentRelative background.
     * This coordinate is, of course, negative.
     */

    if (bgState == BackgroundPixel)
    {
	gcvalues[0] = (XID) background.pixel;
	gcvalues[1] = FillSolid;
	gcmask = GCForeground|GCFillStyle;
    }
    else
    {
	gcvalues[0] = FillTiled;
	gcvalues[1] = (XID) refword(&(background.pixmap));
	gcvalues[2] = ts_x_origin;
	gcvalues[3] = ts_y_origin;
	gcmask = GCFillStyle|GCTile|GCTileStipXOrigin|GCTileStipYOrigin;
    }
    DoChangeGC(pGC, gcmask, gcvalues, FALSE);
}

/* These next two functions really belong elsewhere. */

/* The macro "gc_ref" gives a GRAPHICS_CONTEXT, which is a supertype of (fewer
   fields than) GCPtr. */
  
#define xgc_ref(ref)	((GCPtr)(entity_addr((ref))))

void
ValidateGCref(pDraw, pGC)
    REF	pDraw;
    REF		pGC;
{
  ValidateGC(ocv_ref(pDraw), xgc_ref(pGC));
}

/*
 * Actually carry out the display request.
 */
static void
PerformDisplayRequest (ppMultibuffers, ppMultibuffer, nbuf)
    MultibuffersPtr	    *ppMultibuffers;
    MultibufferPtr	    *ppMultibuffer;
    int		    nbuf;
{
    REF	    pGC;
    REF	    pPrevPixmap, pNewPixmap;
    xRectangle	    clearRect;
    REF	    pWin;
    /* RegionPtr	    pExposed; */
    int		    i;
    MultibufferPtr	    pPrevMultibuffer;
    XID		    bool;
    int height, width, depth;
    int sync_retval;
    int visible_buffer;
    RASTER PixmapRaster;
    RASTER WindowRaster;

    UpdateCurrentTime();

    for (i = 0; i < nbuf; i++)
    {
	height = ppMultibuffers[i]->height;
	width = ppMultibuffers[i]->width;
	pWin = ppMultibuffers[i]->pWindow;
	depth = cs_depth(pWin);
	pGC = GetScratchGC (depth, cs_screeninfo(pWin));
	pPrevMultibuffer = &ppMultibuffers[i]->buffers[ppMultibuffers[i]->displayedMultibuffer];
	pPrevPixmap = pPrevMultibuffer->pPixmap;
	pNewPixmap = ppMultibuffer[i]->pPixmap;
	switch (ppMultibuffers[i]->updateAction)
	{
	case MultibufferUpdateActionUndefined:
	    break;

	case MultibufferUpdateActionUntouched:
	    if (pPrevMultibuffer->eventMask & ExposureMask) {
	      bool = TRUE;
	      DoChangeGC (pGC, GCGraphicsExposures, &bool, FALSE);
	    }
	    ValidateGCref (pPrevPixmap, pGC);
	    xcs_copyarea (pWin, pPrevPixmap, pGC, 0, 0, width, height, 0, 0);
	    if (pPrevMultibuffer->eventMask & ExposureMask) {
	      bool = FALSE;
	      DoChangeGC (pGC, GCGraphicsExposures, &bool, FALSE);
	    }
	    break;
	}

	/* change the displayed buffer */
	WindowRaster = canvas_get_screenpart(rcv_ref(pWin));
	if (Get_Raster(WindowRaster, RAS_DOUBLE_BUFFERED) &&
	    ((int)Get_Raster(WindowRaster, RAS_BUFFER_COUNT) > 1)) {
	    /* MPG Hardware Double Buffering */
	    Set_Raster(WindowRaster, RAS_BUFFER_DISPLAY,
			  ppMultibuffer[i] - ppMultibuffers[i]->buffers);
	} else {
	    ValidateGCref (pWin, pGC);
	    xcs_copyarea (pNewPixmap, pWin, pGC, 0, 0, width, height, 0, 0);
	}

	ppMultibuffers[i]->lastUpdate = currentTime;
	MultibufferUpdate (ppMultibuffer[i], ppMultibuffers[i]->lastUpdate);
	switch (ppMultibuffers[i]->updateAction)
	{
	case MultibufferUpdateActionBackground:
	    PixmapRaster = canvas_get_retainedpart(ocv_ref(pPrevPixmap));
	    if (Get_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED) &&
	        Get_Raster(PixmapRaster, RAS_SCR_HAS_HDB) &&
	        (Get_Raster(PixmapRaster, RAS_SCR_DB_RAS_COUNT) > 0)) {
		visible_buffer =
			Get_Raster(PixmapRaster, RAS_SCR_VISIBLE_BUFFER);
		Set_Raster(PixmapRaster, RAS_BUFFER, 1 - visible_buffer);
	    }
	    SetupBackgroundPainter (pWin, pGC);
	    clearRect.x = 0;
	    clearRect.y = 0;
	    clearRect.width = width;
	    clearRect.height = height;
	    ValidateGCref (pPrevPixmap, pGC);
	    xcs_polyrectangle (pPrevPixmap, pGC, 1, &clearRect, 1); 
	    break;

	case MultibufferUpdateActionCopied:
	    ValidateGCref (pPrevPixmap, pGC);
	    xcs_copyarea(pNewPixmap, pPrevPixmap, pGC,
			 0, 0, width, height, 0, 0);
	    break;
	}
	AliasMultibuffer (ppMultibuffers[i],
			  ppMultibuffer[i] - ppMultibuffers[i]->buffers,
			  WindowRaster);
	FreeScratchGC (pGC);
    }
    return;
}

/*
 * Deliver events to a buffer
 */
/* Reworked to be just what's needed in multibuf.c. */

int
TryClientUpdateNotifyEvents (client, pEvents, count, mask, filter)
    ClientPtr client;
    xEvent *pEvents;
    int count;
    Mask mask, filter;
{
    int i;

    if ((client) && (client != serverClient) && (mask & filter)) {
	assert(pEvents->u.u.type == MultibufferEventBase + MultibufferUpdateNotify);
	/* all extension events must have a sequence number */
	for (i = 0; i < count; i++)
	  pEvents[i].u.u.sequenceNumber = client->sequence;
	WriteEventsToClient(client, count, pEvents);
	return 1;
    }
    else return 0;
}

static int
DeliverEventsToMultibuffer (pMultibuffer, pEvents, count, filter)
    MultibufferPtr	pMultibuffer;
    xEvent	*pEvents;
    int		count;
{
    int deliveries = 0, nondeliveries = 0;
    int attempt;
    OtherClients *other;

    if (!((pMultibuffer->otherEventMask|pMultibuffer->eventMask) & filter))
      return 0;
    if (attempt =
	TryClientUpdateNotifyEvents(bClient(pMultibuffer),
				    pEvents, count,
				    pMultibuffer->eventMask, filter)) {
	if (attempt > 0)
	  deliveries++;
	else
	  nondeliveries--;
    }
    for (other = pMultibuffer->otherClients; other; other=other->next) {
	if (attempt =
	    TryClientUpdateNotifyEvents(rClient(other),
					pEvents, count, other->mask, filter)) {
	    if (attempt > 0)
	      deliveries++;
	    else
	      nondeliveries--;
	}
    }
    if (deliveries)
      return deliveries;
    return nondeliveries;
}

static void
MultibufferUpdate (pMultibuffer, time)
    MultibufferPtr	pMultibuffer;
    TimeStamp	time;
{
    xMbufUpdateNotifyEvent	event;

    event.type = MultibufferEventBase + MultibufferUpdateNotify;
    event.buffer = xcs_id(pMultibuffer->pPixmap);
    event.timeStamp = TSTOMILLI(time);
    (void) DeliverEventsToMultibuffer (pMultibuffer, (xEvent *)&event,
				       1, MultibufferUpdateNotifyMask);
}

static void
MultibufferClobber (pMultibuffer)
    MultibufferPtr	pMultibuffer;
{
    xMbufClobberNotifyEvent	event;

    event.type = MultibufferEventBase + MultibufferClobberNotify;
    event.buffer = xcs_id(pMultibuffer->pPixmap);
    event.state = pMultibuffer->clobber;
    (void) DeliverEventsToMultibuffer (pMultibuffer, (xEvent *)&event,
				       1, MultibufferClobberNotifyMask);
}

/*
 * Multibuffer pixmap REFcounting policy: keep every pixmap's refcount==1.  To
 * do this, a refcount must be added before the second ChangeResourceREF call
 * below (which causes a decref), to prevent reclaiming, and after the
 * association is dropped by the first ChangeResourceREF call below (which
 * causes an incref).
 */

/*
 * make the resource id for buffer i refer to the window
 * drawable instead of the pixmap;
 */

static void
AliasMultibuffer (pMultibuffers, i, WindowRaster)
    MultibuffersPtr	pMultibuffers;
    int		i;
    RASTER	WindowRaster;
{
    MultibufferPtr	pMultibuffer;
    RASTER		PixmapRaster;
    int 		visible_buffer;

    CHECK_PIXMAP_REFCOUNTS(pMultibuffers);

    if (i == pMultibuffers->displayedMultibuffer)
	return;
    /*
     * sh_wg_lockall should be unnecessary here since no asynchronous video
     * state transitions should be possible during this period, they all occur
     * at CreateImageBuffers and DestroyImageBuffers time.
     */

    /*
     * remove the old association
     */
    if (pMultibuffers->displayedMultibuffer >= 0)
    {
	pMultibuffer =
	    &pMultibuffers->buffers[pMultibuffers->displayedMultibuffer];
	ChangeResourceREF (xcs_id(pMultibuffer->pPixmap),
			   MultibufferDrawableResType,
			   pMultibuffer->pPixmap);
	decref(pMultibuffer->pPixmap);
	PixmapRaster =
	    canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap));
	if (Get_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED) &&
	    Get_Raster(PixmapRaster, RAS_SCR_HAS_HDB) &&
	    (Get_Raster(PixmapRaster, RAS_SCR_DB_RAS_COUNT) > 0)) {
	    visible_buffer = Get_Raster(PixmapRaster, RAS_SCR_VISIBLE_BUFFER);
	    Set_Raster(PixmapRaster, RAS_BUFFER, 1 - visible_buffer);
	}
    }
    /*
     * make the new association
     */
    pMultibuffer = &pMultibuffers->buffers[i];
    incref(pMultibuffer->pPixmap);
    ChangeResourceREF (xcs_id(pMultibuffer->pPixmap),
		       MultibufferDrawableResType,
		       pMultibuffers->pWindow);
    PixmapRaster = canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap));
    if (Get_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED)) {
        if (Get_Raster(WindowRaster, RAS_SCR_HAS_HDB)) {
	    visible_buffer = Get_Raster(PixmapRaster, RAS_SCR_VISIBLE_BUFFER);
	    Set_Raster(PixmapRaster, RAS_BUFFER, visible_buffer);
	} else {
	    Set_Raster(WindowRaster, RAS_BUFFER_READ, i);
	    Set_Raster(WindowRaster, RAS_BUFFER_WRITE, i);
	}
    }

    pMultibuffers->displayedMultibuffer = i;

    CHECK_PIXMAP_REFCOUNTS(pMultibuffers);
}

/*
 * free everything associated with multibuffering for this
 * window
 */

static void
DisposeMultibuffers (pWin)
    REF	pWin;
{
    FreeResourceByType (xcs_id(pWin), MultibuffersResType, FALSE);
}


/*
 * ResizeAfter method for multibuffered windows.  We have to reallocate the
 * buffer pixmaps.
 *
 */

static void
MultibufferResizeAfter (pWin)
     REF pWin;
{
  SCREENINFO     pScreen;
  MultibuffersPtr	    pMultibuffers;
  MultibufferPtr	    pMultibuffer;
  int		    width, height;
  int		    i;
  int		    dx, dy, dw, dh;
  int		    sourcex, sourcey;
  int		    destx, desty;
  REF		    pPixmap;
  REF		    pGC;
  int		    savewidth, saveheight;
  xRectangle	    clearRect;
  Bool	    	clear;
  RASTER 	WindowRaster, PixmapRaster;
  int		mpg_multibuffering = 0;

  pScreen = cs_screeninfo(pWin);
  pMultibuffers = (MultibuffersPtr)
    LookupIDByType (xcs_id(pWin),MultibuffersResType);
  /* This better be there. */
  assert (pMultibuffers);
  CHECK_PIXMAP_REFCOUNTS(pMultibuffers);

  width = cs_width(pWin);
  height = cs_height(pWin);
  dw = width - pMultibuffers->width;
  dh = height - pMultibuffers->height;
  GravityTranslate (0, 0, -dx, -dy, dw, dh,
		    cs_bitGravity(pWin), &destx, &desty);

  clear = pMultibuffers->width < (unsigned) width || 
		pMultibuffers->height < (unsigned) height ||
		cs_bitGravity(pWin) == ForgetGravity;

  sourcex = 0;
  sourcey = 0;
  savewidth = pMultibuffers->width;
  saveheight = pMultibuffers->height;
  /* clip rectangle to source and destination */
  if (destx < 0)
    {
      savewidth += destx;
      sourcex -= destx;
      destx = 0;
    }
  if (destx + savewidth > width)
    savewidth = width - destx;
  if (desty < 0)
    {
      saveheight += desty;
      sourcey -= desty;
      desty = 0;
    }
  if (desty + saveheight > height)
    saveheight = height - desty;

  pMultibuffers->width = width;
  pMultibuffers->height = height;
  pMultibuffers->x = cs_xrelpos(pWin);
  pMultibuffers->y = cs_yrelpos(pWin);
  pGC = GetScratchGC (cs_depth(pWin), pScreen);
  if (clear)
    {
      SetupBackgroundPainter (pWin, pGC);
      clearRect.x = 0;
      clearRect.y = 0;
      clearRect.width = width;
      clearRect.height = height;
    }
  WindowRaster = canvas_get_screenpart(rcv_ref(pWin));
#ifdef WINDOWGRABBER
  sh_wg_lockall(WindowRaster);
#endif

  for (i = 0; i < pMultibuffers->numMultibuffer; i++)
    {
      pMultibuffer = &pMultibuffers->buffers[i];
      pPixmap =	xcs_createpixmap (pScreen, width, height, cs_depth(pWin),
			    cs_visual_visDepth(cs_get_visual(pWin)));
      if (is_ref_zero(pPixmap))
	{
	  DisposeMultibuffers (pWin);
	  break;
	}
      ValidateGCref (pPixmap, pGC);
      /*
       * I suppose this could avoid quite a bit of work if
       * it computed the minimal area required.
       */
      if (clear)
	xcs_polyrectangle (pPixmap, pGC, 1, &clearRect, 1);
      if (cs_bitGravity(pWin) != ForgetGravity) {
	  xcs_copyarea (pMultibuffer->pPixmap, pPixmap, pGC,
			sourcex, sourcey, savewidth, saveheight,
			destx, desty);
      }

      xcs_id(pPixmap) = xcs_id(pMultibuffer->pPixmap);

      PixmapRaster =
          canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap));

      if (i == 0) {
         if(Get_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED))
	      Set_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED,
					RAS_DOUBLE_BUFFERED_OFF);
	 if (mpg_multibuffering = try_mpg_multibuffering(WindowRaster,
					pMultibuffers->numMultibuffer,
					pMultibuffers->updateHint,
					pMultibuffers->updateAction)) {
	     /* planegroups used by the RASTER may have changed so.. */
	    mpg_prepare_canvas(rcv_ref(pWin));
	  }
      }



      if (i == pMultibuffers->displayedMultibuffer) {
	  decref (pMultibuffer->pPixmap); /* Free it */
      }
      else {
	/* ChangeResourceREF will decref (and free) the old pixmap for us, but
	   incref the new one, which we don't want, so we decref afterwards. */
	  ChangeResourceREF (xcs_id(pPixmap),
			     MultibufferDrawableResType, 
			     pPixmap);
	  decref(pPixmap);
      }
      pMultibuffer->pPixmap = pPixmap;
      /* Try to use (for now just Quadro) cached rasters. */
      if (pMultibuffers->updateHint == MultibufferUpdateHintFrequent) {
	  int visible_buffer;
	  PixmapRaster =
	    canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap));
	  /* Try to use hardware double buffering, if available. */
	  if (Get_Raster(WindowRaster, RAS_SCR_HAS_HDB) &&
	      /* Try to use hardware double buffering, if available. */
	     pMultibuffers->numMultibuffer == 2 &&
	    ((pMultibuffers->updateAction==MultibufferUpdateActionUndefined) ||
	    (pMultibuffers->updateAction==MultibufferUpdateActionBackground))){
		if (i == 0) {
      Assign_Obj(&(canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap))),
			WindowRaster);
		    Set_Raster(WindowRaster,
			RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_ON);
		    visible_buffer =
			Get_Raster(WindowRaster, RAS_SCR_VISIBLE_BUFFER);
		    Set_Raster(WindowRaster, RAS_BUFFER, visible_buffer);
      		    if (clear)
			xcs_polyrectangle(pMultibuffer->pPixmap, pGC, 1,
					  &clearRect, 1);
		} else {
		    PixmapRaster = Create_Raster(RAS_CHILD, (unsigned char *)
				 (rcv_ref(pWin))->screeninfo->display);
		    Set_Raster(PixmapRaster, RAS_CACHE_SCR_RAS, WindowRaster);
      Assign_Obj(&(canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap))),
			PixmapRaster);
		    Set_Raster(PixmapRaster,
			RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_ON);
		    Set_Raster(PixmapRaster, RAS_DB_SIBLING, WindowRaster);
		    Set_Raster(WindowRaster, RAS_DB_SIBLING, PixmapRaster);
    	            Set_Raster(PixmapRaster, RAS_DIM,
			Get_Raster(WindowRaster, RAS_DIM));
    	            Set_Raster(PixmapRaster, RAS_ORG,
			Get_Raster(WindowRaster, RAS_ORG));
		    visible_buffer =
			Get_Raster(PixmapRaster, RAS_SCR_VISIBLE_BUFFER);
		    Set_Raster(PixmapRaster, RAS_BUFFER, 1 - visible_buffer);
		    Set_Raster(PixmapRaster, RAS_CLIP_AREA,
			Get_Raster(WindowRaster, RAS_CLIP_AREA));
      		    if (clear)
			xcs_polyrectangle(pMultibuffer->pPixmap, pGC, 1,
					  &clearRect, 1);
		}					 
	  } else if (mpg_multibuffering) {
	      PixmapRaster = Create_Raster(RAS_CHILD, (unsigned char *)
				      (rcv_ref(pWin))->screeninfo->display);
	      Set_Raster(PixmapRaster, RAS_CACHE_SCR_RAS, WindowRaster);
      Assign_Obj(&(canvas_get_retainedpart(ocv_ref(pMultibuffer->pPixmap))), 
			PixmapRaster);
	      Set_Raster(PixmapRaster, RAS_DOUBLE_BUFFERED,
		    RAS_DOUBLE_BUFFERED_ON);
	      Set_Raster(PixmapRaster, RAS_DB_SIBLING, WindowRaster);
	      Set_Raster(PixmapRaster, RAS_BUFFER_READ, i);
	      Set_Raster(PixmapRaster, RAS_BUFFER_WRITE, i);
	      if (clear)
		  xcs_polyrectangle(pMultibuffer->pPixmap, pGC, 1,
					  &clearRect, 1);
	  } else Set_Raster(PixmapRaster,
      			RAS_CACHE_REQUESTED, RAS_CACHE_REQUESTED_ON);
      }
    }
#ifdef WINDOWGRABBER
    sh_wg_unlockall(WindowRaster);
#endif
  FreeScratchGC (pGC);
  return;
}


/* Resource delete func for MultibufferDrawableResType */
static void
MultibufferDrawableDelete (pDrawable, id)
     REF pDrawable;
     XID id;
{
  /* If the drawable is a window, decref its currently displayed buffer's
   * pixmap.
   */
  if (xcs_type(pDrawable) == DRAWABLE_WINDOW) {
      MultibufferPtr pMultibuffer;
      pMultibuffer = (MultibufferPtr) LookupIDByType (id,MultibufferResType);
      /* This better be there. */
      assert (pMultibuffer);
      decref(pMultibuffer->pPixmap);
  }
}


/* Resource delete func for MultibufferResType.  */
static void
MultibufferDelete (pMultibuffer, id)
    MultibufferPtr	pMultibuffer;
    XID		id;
{
    return;
}

/* Resource delete func for MultibuffersResType */
static void
MultibuffersDelete (pMultibuffers, id)
    MultibuffersPtr	pMultibuffers;
    XID		id;
{
  int	i;

  for (i = 0; i < pMultibuffers->numMultibuffer; i++)
    FreeResource (xcs_id(pMultibuffers->buffers[i].pPixmap), 0);
  xfree (pMultibuffers->buffers);
  xfree (pMultibuffers);
}

/* Resource delete func for DisplayRequestResType */
static void
DisplayRequestDelete (pRequest, id)
    DisplayRequestPtr	pRequest;
    XID			id;
{
    DisposeDisplayRequest (pRequest);
    return;
}

/* Resource delete func for OtherClientResType */
static void
OtherClientDelete (pMultibuffer, id)
    MultibufferPtr	pMultibuffer;
    XID		id;
{
  return;
}

static int
EventSelectForMultibuffer (pMultibuffer, client, mask)
    MultibufferPtr	pMultibuffer;
    ClientPtr	client;
    Mask	mask;
{
  OtherClientsPtr	other;

  if (mask & ~ValidEventMasks) {
    client->errorValue = mask;
    return BadValue;
  }
  if (bClient (pMultibuffer) == client) {
    pMultibuffer->eventMask = mask;
  }
  else {
    for (other = pMultibuffer->otherClients; other; other = other->next) {
      if (SameClient (other, client)) {
	if (mask == 0) {
	  FreeResource (other->resource, RT_NONE);
	  break;
	}
	other->mask = mask;
	break;
      }
    }
    if (!other) {
      other = (OtherClients *) xalloc (sizeof (OtherClients));
      if (!other)
	return BadAlloc;
      other->mask = mask;
      other->resource = FakeClientID (client->index);
      if (!AddResource (other->resource, OtherClientResType, (pointer) pMultibuffer)) {
	xfree (other);
	return BadAlloc;
      }
      other->next = pMultibuffer->otherClients;
      pMultibuffer->otherClients = other;
    }
    RecalculateMultibufferOtherEvents (pMultibuffer);
  }
  return Success;
}

static void
RecalculateMultibufferOtherEvents (pMultibuffer)
    MultibufferPtr	pMultibuffer;
{
    Mask	    otherEventMask;
    OtherClients    *other;

    otherEventMask = 0L;
    for (other = pMultibuffer->otherClients; other; other = other->next)
	otherEventMask |= other->mask;
    pMultibuffer->otherEventMask = otherEventMask;
}


/* Borrowed from MIT's window.c */

static void
GravityTranslate (x, y, oldx, oldy, dw, dh, gravity, destx, desty)
    int		x, y;		/* new window position */
    int		oldx, oldy;	/* old window position */
    int		dw, dh;
    unsigned	gravity;
    int *destx, *desty;		/* position relative to gravity */
{
    switch (gravity) {
    case NorthGravity:
	*destx = x + (dw >> 1);
	*desty = y;
	break;
    case NorthEastGravity:
	*destx = x + dw;
	*desty = y;
	break;
    case WestGravity:
	*destx = x;
	*desty = y + (dh >> 1);
	break;
    case CenterGravity:
	*destx = x + (dw >> 1);
	*desty = y + (dh >> 1);
	break;
    case EastGravity:
	*destx = x + dw;
	*desty = y + (dh >> 1);
	break;
    case SouthWestGravity:
	*destx = x;
	*desty = y + dh;
	break;
    case SouthGravity:
	*destx = x + (dw >> 1);
	*desty = y + dh;
	break;
    case SouthEastGravity:
	*destx = x + dw;
	*desty = y + dh;
	break;
    case StaticGravity:
	*destx = oldx;
	*desty = oldy;
	break;
    default:
	*destx = x;
	*desty = y;
	break;
    }
}

#ifdef DEBUG
/* Check that the pixmap refcount policy holds. */
void
check_pixmap_refcounts(pMultibuffers)
    MultibuffersPtr pMultibuffers;
{
    int i;
    for (i = 0; i < pMultibuffers->numMultibuffer; i++) {
      REF pPixmap;
      pPixmap = pMultibuffers->buffers[i].pPixmap;
      assert (refcount_of(pPixmap)==1);
  }
}
#endif DEBUG

