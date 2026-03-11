#ident "@(#)allplanes.c	1.15 91/07/06 LIBXEXTENT SMI"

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


/*
* allplanes.c - implements the ALLPLANES extension to the X11/NeWS server.
*/

#include <stdio.h>

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <X11/X.h>
#include <X11/Xproto.h>

#include <Xext/Xr4compat.h>	/* eliminate later. */

#include <X11server/misc.h>
#include <X11server/windowstr.h>
#include <X11server/extnsionst.h>
#include <X11server/gcstruct.h>
#include <X11server/dixutil.h>
#include <cscript/cs_canvas.h>

#define _ALLPLANES_SERVER_

#include <Xext/allplanesstr.h>

static RESTYPE ClientType;

static int  ProcAllPlanesDispatch();
static int  SProcAllPlanesDispatch();

#define VALIDATE_DRAWABLE(drawID, pDraw, client)		\
    if (drawID == INVALID)	{				\
	client->errorValue = drawID;				\
	return (BadDrawable);					\
    }								\
    if (client->lastDrawableID != drawID) {			\
	pDraw = REFLookupIDByClass(drawID, RC_DRAWABLE);	\
	if (is_ref_zero(pDraw)) {				\
	    client->errorValue = drawID;			\
	    return (BadDrawable);				\
	}							\
	if (xcs_type(pDraw) == DRAWABLE_WINDOW) {		\
	    client->lastDrawable = pDraw;			\
	    client->lastDrawableID = drawID;			\
	} else {						\
	    client->errorValue = drawID;			\
	    return (BadDrawable);				\
	}							\
    } else							\
	pDraw = client->lastDrawable;



/*ARGSUSED*/
static void
AllPlanesResetProc(extEntry)
    ExtensionEntry *extEntry;
{
}

/*ARGSUSED*/
static int
AllPlanesFreeClient(data, id)
    pointer     data;
    XID         id;
{
}

void
AllPlanesExtensionInit()
{
    ExtensionEntry *extEntry,
               *AddExtension();

    ClientType = CreateNewResourceType(AllPlanesFreeClient);
    extEntry = AddExtension(ALLPLANESNAME, AllPlanesNumberEvents, 0,
			    ProcAllPlanesDispatch, SProcAllPlanesDispatch,
			    AllPlanesResetProc, StandardMinorOpcode);
}

#ifdef DEBUG

static int  debugallplanes = 0;
static char *allplanesdispatchname[] = {
    "QueryVersion",
    "PolyPoint",
    "PolyLine",
    "PolySegment",
    "PolyRectangle",
    "PolyFillRectangle"
};

#endif


static int
ProcAllPlanesQueryVersion(client)
    register ClientPtr client;
{
    REQUEST(xAllPlanesQueryVersionReq);
    xAllPlanesQueryVersionReply rep;
    register int n;

    REQUEST_SIZE_MATCH(xAllPlanesQueryVersionReq);
    rep.type = X_Reply;
    rep.length = 0;
    rep.sequenceNumber = client->sequence;
    rep.majorVersion = ALLPLANES_MAJOR_VERSION;
    rep.minorVersion = ALLPLANES_MINOR_VERSION;
    if (client->swapped) {
	swaps(&rep.sequenceNumber, n);
	swapl(&rep.length, n);
	swaps(&rep.majorVersion, n);
	swaps(&rep.minorVersion, n);
    }
#ifdef DEBUG
    Printf(" %d.%d\n", rep.majorVersion, rep.minorVersion);
#endif				/* DEBUG */
    WriteToClient(client, sizeof(xAllPlanesQueryVersionReply), (char *) &rep);
    return (client->noClientException);
}


static int
ProcAllPlanesPolyPoint(client)
    register ClientPtr client;
{
    REF         pGC;
    REF         pWin;
    RASTER      ras;
    int         things;
    int         original_vi;
    VISUAL_INFO vinfo;
    SCREENINFO  pScreen;
    PER_VISUAL_INFO pvi;
    int         i;
    REQUEST(xAllPlanesPolyPointReq);

    REQUEST_AT_LEAST_SIZE(xAllPlanesPolyPointReq);
    if ((stuff->coordMode != CoordModeOrigin) &&
	    (stuff->coordMode != CoordModePrevious)) {
	client->errorValue = stuff->coordMode;
	return BadValue;
    }
    VALIDATE_DRAWABLE(stuff->drawable, pWin, client);
    things = ((stuff->length << 2) - sizeof(xAllPlanesPolyPointReq)) >> 2;
    if (things) {
	pScreen = cs_screeninfo(pWin);
	ras = canvas_get_screenpart(rcv_ref(pScreen->canvases));
	vinfo = (VISUAL_INFO) Get_Raster(ras, RAS_VISUAL_INFO);
	original_vi = Get_Raster(ras, RAS_VISUAL_INDEX);

	for (i = 0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
	    if (pvi->allplanes_member) {
		REF         gcScratch;

		Set_Raster(ras, RAS_VISUAL_INDEX, i);
		gcScratch = GetScratchGC(pvi->visual_depth, pScreen);
		cs_setrasteropcode(gcScratch, CTX_ROP_INVERT);
		cs_paintthrough(gcScratch);
		xcs_polypoints(pScreen->canvases, gcScratch, stuff->coordMode,
			       things, (xPoint *) & stuff[1]);
		FreeScratchGC(gcScratch);
	    }
	}
	Set_Raster(ras, RAS_VISUAL_INDEX, original_vi);
    }
    return (client->noClientException);
}

static int
ProcAllPlanesPolyLine(client)
    register ClientPtr client;
{
    REF         pGC;
    REF         pWin;
    RASTER      ras;
    int         things;
    int         original_vi;
    VISUAL_INFO vinfo;
    SCREENINFO  pScreen;
    PER_VISUAL_INFO pvi;
    int         i;
    REQUEST(xAllPlanesPolyLineReq);

    REQUEST_AT_LEAST_SIZE(xAllPlanesPolyLineReq);
    if ((stuff->coordMode != CoordModeOrigin) &&
	    (stuff->coordMode != CoordModePrevious)) {
	client->errorValue = stuff->coordMode;
	return BadValue;
    }
    VALIDATE_DRAWABLE(stuff->drawable, pWin, client);
    things = ((stuff->length << 2) - sizeof(xAllPlanesPolyLineReq)) >> 2;
    if (things > 1) {
	pScreen = cs_screeninfo(pWin);
	ras = canvas_get_screenpart(rcv_ref(pScreen->canvases));
	vinfo = (VISUAL_INFO) Get_Raster(ras, RAS_VISUAL_INFO);
	original_vi = Get_Raster(ras, RAS_VISUAL_INDEX);

	for (i = 0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
	    if (pvi->allplanes_member) {
		REF         gcScratch;

		Set_Raster(ras, RAS_VISUAL_INDEX, i);
		gcScratch = GetScratchGC(pvi->visual_depth, pScreen);
		cs_setrasteropcode(gcScratch, CTX_ROP_INVERT);
		cs_paintthrough(gcScratch);
		xcs_polylines(pScreen->canvases, gcScratch, stuff->coordMode,
			      things, (xPoint *) & stuff[1]);
		FreeScratchGC(gcScratch);
		
		
	    }
	}
	Set_Raster(ras, RAS_VISUAL_INDEX, original_vi);
    }
    return (client->noClientException);
}

static int
ProcAllPlanesPolySegment(client)
    register ClientPtr client;
{
    REF         pGC;
    REF         pWin;
    RASTER      ras;
    int         things;
    int         original_vi;
    VISUAL_INFO vinfo;
    SCREENINFO  pScreen;
    PER_VISUAL_INFO pvi;
    int         i;
    REQUEST(xAllPlanesPolySegmentReq);

    REQUEST_AT_LEAST_SIZE(xAllPlanesPolySegmentReq);
    VALIDATE_DRAWABLE(stuff->drawable, pWin, client);
    things = (stuff->length << 2) - sizeof(xAllPlanesPolySegmentReq);
    if (things & 4)
	return (BadLength);
    things >>= 3;
    if (things) {
	pScreen = cs_screeninfo(pWin);
	ras = canvas_get_screenpart(rcv_ref(pScreen->canvases));
	vinfo = (VISUAL_INFO) Get_Raster(ras, RAS_VISUAL_INFO);
	original_vi = Get_Raster(ras, RAS_VISUAL_INDEX);

	for (i = 0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
	    if (pvi->allplanes_member) {
		REF         gcScratch;

		Set_Raster(ras, RAS_VISUAL_INDEX, i);
		gcScratch = GetScratchGC(pvi->visual_depth, pScreen);
		cs_setrasteropcode(gcScratch, CTX_ROP_INVERT);
		cs_paintthrough(gcScratch);
		xcs_polysegments(pScreen->canvases, gcScratch, things,
				 (xSegment *) & stuff[1]);
		FreeScratchGC(gcScratch);
	    }
	}
	Set_Raster(ras, RAS_VISUAL_INDEX, original_vi);
    }
    return (client->noClientException);
}

static int
ProcAllPlanesPolyRectangle(client)
    register ClientPtr client;
{
    REF         pGC;
    REF         pWin;
    RASTER      ras;
    int         things;
    int         original_vi;
    VISUAL_INFO vinfo;
    SCREENINFO  pScreen;
    PER_VISUAL_INFO pvi;
    int         i;
    REQUEST(xAllPlanesPolyRectangleReq);

    REQUEST_AT_LEAST_SIZE(xAllPlanesPolyRectangleReq);
    VALIDATE_DRAWABLE(stuff->drawable, pWin, client);
    things = (stuff->length << 2) - sizeof(xAllPlanesPolyRectangleReq);
    if (things & 4)
	return (BadLength);
    things >>= 3;
    if (things) {
	pScreen = cs_screeninfo(pWin);
	ras = canvas_get_screenpart(rcv_ref(pScreen->canvases));
	vinfo = (VISUAL_INFO) Get_Raster(ras, RAS_VISUAL_INFO);
	original_vi = Get_Raster(ras, RAS_VISUAL_INDEX);

	for (i = 0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
	    if (pvi->allplanes_member) {
		REF         gcScratch;

		Set_Raster(ras, RAS_VISUAL_INDEX, i);
		gcScratch = GetScratchGC(pvi->visual_depth, pScreen);
		cs_setrasteropcode(gcScratch, CTX_ROP_INVERT);
		cs_paintthrough(gcScratch);
		xcs_polyrectangle(pScreen->canvases, gcScratch, things,
				  (xRectangle *) & stuff[1], xFalse);
		FreeScratchGC(gcScratch);
		
	    }
	}
	Set_Raster(ras, RAS_VISUAL_INDEX, original_vi);
    }
    return (client->noClientException);
}

static int
ProcAllPlanesPolyFillRectangle(client)
    register ClientPtr client;
{
    REF         pGC;
    REF         pWin;
    RASTER      ras;
    int         things;
    int         original_vi;
    VISUAL_INFO vinfo;
    SCREENINFO  pScreen;
    PER_VISUAL_INFO pvi;
    int         i;
    REQUEST(xAllPlanesPolyFillRectangleReq);

    REQUEST_AT_LEAST_SIZE(xAllPlanesPolyFillRectangleReq);
    VALIDATE_DRAWABLE(stuff->drawable, pWin, client);
    things = (stuff->length << 2) - sizeof(xAllPlanesPolyFillRectangleReq);
    if (things & 4)
	return (BadLength);
    things >>= 3;
    if (things) {
	pScreen = cs_screeninfo(pWin);
	ras = canvas_get_screenpart(rcv_ref(pScreen->canvases));
	vinfo = (VISUAL_INFO) Get_Raster(ras, RAS_VISUAL_INFO);
	original_vi = Get_Raster(ras, RAS_VISUAL_INDEX);

	for (i = 0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
	    if (pvi->allplanes_member) {
		REF         gcScratch;

		Set_Raster(ras, RAS_VISUAL_INDEX, i);
		gcScratch = GetScratchGC(pvi->visual_depth, pScreen);
		cs_setrasteropcode(gcScratch, CTX_ROP_INVERT);
		cs_paintthrough(gcScratch);
		xcs_polyrectangle(pScreen->canvases, gcScratch, things,
				  (xRectangle *) & stuff[1], xTrue);
		FreeScratchGC(gcScratch);
		
	    }
	}
	Set_Raster(ras, RAS_VISUAL_INDEX, original_vi);
    }
    return (client->noClientException);
}

static int
ProcAllPlanesDispatch(client)
    register ClientPtr client;
{
    REQUEST(xReq);
#ifdef DEBUG
    if (debugallplanes)
	Printf( "AllPlanes%s\n", allplanesdispatchname[stuff->data]);
#endif				/* DEBUG */
    switch (stuff->data) {
    case X_AllPlanesQueryVersion:
	return ProcAllPlanesQueryVersion(client);
    case X_AllPlanesPolyPoint:
	return ProcAllPlanesPolyPoint(client);
    case X_AllPlanesPolyLine:
	return ProcAllPlanesPolyLine(client);
    case X_AllPlanesPolySegment:
	return ProcAllPlanesPolySegment(client);
    case X_AllPlanesPolyRectangle:
	return ProcAllPlanesPolyRectangle(client);
    case X_AllPlanesPolyFillRectangle:
	return ProcAllPlanesPolyFillRectangle(client);
    default:
	return BadRequest;
    }
}

/*
 * Swapped dispatch routines...
 */

static int
SProcAllPlanesQueryVersion(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xAllPlanesQueryVersionReq);

    swaps(&stuff->length, n);
    return ProcAllPlanesQueryVersion(client);
}

static int
SProcAllPlanesPolyPoint(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xAllPlanesPolyPointReq);

    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    SwapRestS(stuff);
    return ProcAllPlanesPolyPoint(client);
}

static int
SProcAllPlanesPolyLine(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xAllPlanesPolyLineReq);

    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    SwapRestS(stuff);
    return ProcAllPlanesPolyLine(client);
}

static int
SProcAllPlanesPolySegment(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xAllPlanesPolySegmentReq);

    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    SwapRestS(stuff);
    return ProcAllPlanesPolySegment(client);
}

static int
SProcAllPlanesPolyRectangle(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xAllPlanesPolyRectangleReq);

    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    SwapRestS(stuff);
    return ProcAllPlanesPolyRectangle(client);
}

static int
SProcAllPlanesPolyFillRectangle(client)
    register ClientPtr client;
{
    register int n;
    REQUEST(xAllPlanesPolyFillRectangleReq);

    swaps(&stuff->length, n);
    swapl(&stuff->drawable, n);
    SwapRestS(stuff);
    return ProcAllPlanesPolyFillRectangle(client);
}


static int
SProcAllPlanesDispatch(client)
    register ClientPtr client;
{
    REQUEST(xReq);
#ifdef DEBUG
    if (debugallplanes)
	Printf( "AllPlanes%s\n", allplanesdispatchname[stuff->data]);
#endif				/* DEBUG */
    switch (stuff->data) {
    case X_AllPlanesQueryVersion:
	return SProcAllPlanesQueryVersion(client);
    case X_AllPlanesPolyPoint:
	return SProcAllPlanesPolyPoint(client);
    case X_AllPlanesPolyLine:
	return SProcAllPlanesPolyLine(client);
    case X_AllPlanesPolySegment:
	return SProcAllPlanesPolySegment(client);
    case X_AllPlanesPolyRectangle:
	return SProcAllPlanesPolyRectangle(client);
    case X_AllPlanesPolyFillRectangle:
	return SProcAllPlanesPolyFillRectangle(client);
    default:
	return BadRequest;
    }
}
