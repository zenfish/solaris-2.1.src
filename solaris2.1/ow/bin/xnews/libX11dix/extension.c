#ident "@(#)extension.c	24.12 92/04/01 LIBX11DIX SMI"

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


/***********************************************************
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

#include <X11/X.h>
#define NEED_REPLIES
#define NEED_EVENTS
#include <X11/Xproto.h>
#include <X11server/misc.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/extnsionst.h>
#include <X11server/dlextnst.h>
#include <X11server/gcstruct.h>
#include <cscript/cscript.h>
#include <npsiSun/dlutil.h>

#ifdef USE_DYNAMIC_LOADING 
#include <dlfcn.h>
#endif USE_DYNAMIC_LOADING

#define EXTENSION_BASE  128
#define EXTENSION_EVENT_BASE  64
#define LAST_EVENT  128
#define LAST_ERROR 255

static ExtensionEntry **extensions = (ExtensionEntry **)NULL;
static DlExtensionEntry **dlextensions = (DlExtensionEntry **)NULL;
extern void WriteEventsToClient();

static int NumExtensions = 0;
static int DlNumExtensions = 0;

ScreenProcEntry AuxillaryScreenProcs[MAXSCREENS];

extern int (* ProcVector[]) ();
extern int (* SwappedProcVector[]) ();
extern void (* ReplySwapVector[256]) ();
int lastEvent = EXTENSION_EVENT_BASE;
static int lastError = FirstExtensionError;


ExtensionEntry *AddExtension(name, NumEvents, NumErrors, MainProc, 
			      SwappedMainProc, CloseDownProc, MinorOpcodeProc)
    char *name;
    int NumEvents;
    int NumErrors;
    int (* MainProc)();
    int (* SwappedMainProc)();
    void (* CloseDownProc)();
    unsigned short (* MinorOpcodeProc)();
{
    int i;
    register ExtensionEntry *pExt;
    register ExtensionEntry **new_extensions;

    if (!MainProc || !SwappedMainProc || !CloseDownProc || !MinorOpcodeProc)
        return((ExtensionEntry *) NULL);
    if ((lastEvent + NumEvents > LAST_EVENT) || 
	        (unsigned)(lastError + NumErrors > LAST_ERROR))
        return((ExtensionEntry *) NULL);
    if (!(pExt = (ExtensionEntry *) palloc(server_pool,
					   sizeof(ExtensionEntry))))
        return((ExtensionEntry *) NULL);
    if (!(pExt->name = (char *)	palloc(server_pool, strlen(name) + 1))) {
	pfree(pExt);
        return((ExtensionEntry *) NULL);
    }
    pExt->num_aliases = 0;
    pExt->aliases = (char **)NULL;

    i = NumExtensions;
    NumExtensions += 1;
    if (!(new_extensions = (ExtensionEntry **)
	  prealloc(extensions, NumExtensions * sizeof(ExtensionEntry *)))) {
	NumExtensions -= 1;
	pfree(pExt->name);
	pfree(pExt);
        return((ExtensionEntry *) NULL);
    }
    extensions = new_extensions;
    (void) strcpy(pExt->name,  name);
    pExt->index = i;
    pExt->base = i + EXTENSION_BASE;
    pExt->CloseDown = CloseDownProc;
    pExt->MinorOpcode = MinorOpcodeProc;
    ProcVector[i + EXTENSION_BASE] = MainProc;
    SwappedProcVector[i + EXTENSION_BASE] = SwappedMainProc;
    if (NumEvents)
    {
        pExt->eventBase = lastEvent;
	pExt->eventLast = lastEvent + NumEvents;
	lastEvent += NumEvents;
    }
    else
    {
        pExt->eventBase = 0;
        pExt->eventLast = 0;
    }
    if (NumErrors)
    {
        pExt->errorBase = lastError;
	pExt->errorLast = lastError + NumErrors;
	lastError += NumErrors;
    }
    else
    {
        pExt->errorBase = 0;
        pExt->errorLast = 0;
    }
    extensions[i] = pExt;
    return(pExt);
}

Bool 
AddExtensionAlias(alias, ext)
    char *alias;
    ExtensionEntry *ext;
{
    char *name;
    char **aliases;

    aliases = (char **)prealloc(ext->aliases,
				(ext->num_aliases + 1) * sizeof(char *));
    if (!aliases)
	return FALSE;
    ext->aliases = aliases;
    name = (char *) palloc(server_pool, strlen(alias) + 1);
    if (!name)
	return FALSE;
    strcpy(name,  alias);
    ext->aliases[ext->num_aliases] = name;
    ext->num_aliases++;
    return TRUE;
}

unsigned short
StandardMinorOpcode(client)
    ClientPtr client;
{
    return ((xReq *)client->requestBuffer)->data;
}

unsigned short
MinorOpcodeOfRequest(client)
    ClientPtr client;
{
    unsigned char reqMajor;

    reqMajor = ((xReq *)client->requestBuffer)->reqType;
    if (reqMajor < EXTENSION_BASE)
	return 0;
    reqMajor -= EXTENSION_BASE;
    if ((int)reqMajor >= NumExtensions)
	return 0;
    return (*extensions[reqMajor]->MinorOpcode)(client);
}

CloseDownExtensions()
{
    register int i, j;

    for (i = NumExtensions - 1; i >= 0; i--)
    {
	(* extensions[i]->CloseDown)(extensions[i]);
	NumExtensions = i;
	pfree(extensions[i]->name);
	for (j = extensions[i]->num_aliases; --j >= 0;)
	    pfree(extensions[i]->aliases[j]);
	pfree(extensions[i]->aliases);
	pfree(extensions[i]);
    }
    pfree(extensions);
    extensions = (ExtensionEntry **)NULL;
    lastEvent = EXTENSION_EVENT_BASE;
    lastError = FirstExtensionError;
    if(DlNumExtensions)                  
    {
        for (i = DlNumExtensions - 1; i >= 0; i--)
        {
                if(!(dlextensions[i]->dl_status & DL_ERROR))
                {
                        pfree(dlextensions[i]->dl_name);
                        pfree(dlextensions[i]->dl_so_name);
                        pfree(dlextensions[i]->dl_init_func_name);
#ifdef USE_DYNAMIC_LOADING 
                        if (dlextensions[i]->dl_handle)
                           dlclose(dlextensions[i]->dl_handle);
#endif USE_DYNAMIC_LOADING
                }
                pfree(dlextensions[i]);
                NumExtensions = i;
        }
        pfree(dlextensions);
    }
    for (i=0; i<MAXSCREENS; i++)
    {
	register ScreenProcEntry *spentry = &AuxillaryScreenProcs[i];

	while (spentry->num)
	{
	    spentry->num--;
	    pfree(spentry->procList[spentry->num].name);
	}
	pfree(spentry->procList);
	spentry->procList = (ProcEntryPtr)NULL;
    }
}



int
ProcQueryExtension(client)
    ClientPtr client;
{
    xQueryExtensionReply reply;
    int i, j;
    int BindSoExtension();
    REQUEST(xQueryExtensionReq);

    REQUEST_AT_LEAST_SIZE(xQueryExtensionReq);

    reply.type = X_Reply;
    reply.length = 0;
    reply.major_opcode = 0;
    reply.sequenceNumber = client->sequence;

    if ( ! NumExtensions )
        reply.present = xFalse;
    else
    {
        for (i=0; i<NumExtensions; i++)
	{
            if ((strlen(extensions[i]->name) == stuff->nbytes) &&
                 !strncmp((char *)&stuff[1], extensions[i]->name, (int)stuff->nbytes))
                 break;
	    for (j = extensions[i]->num_aliases; --j >= 0;)
	    {
		if ((strlen(extensions[i]->aliases[j]) == stuff->nbytes) &&
		    !strncmp((char *)&stuff[1], extensions[i]->aliases[j],
			(int)stuff->nbytes))
		    break;
	    }
	    if (j >= 0) break;
	}
        if (i == NumExtensions)
        {
            reply.present = xFalse;
            if(DlNumExtensions)
            {
                for(j = 0; j < DlNumExtensions; j++)
                {
                   if ((strlen(dlextensions[j]->dl_name) == stuff->nbytes)
                        &&
                        (!strncmp((char *)&stuff[1],
                         dlextensions[j]->dl_name, (int)stuff->nbytes))
                        &&
                        (!(dlextensions[j]->dl_status & DL_ERROR )))
 
                    break;
                }
 
                if(j != DlNumExtensions)
                  if((!BindSoExtension(dlextensions[j])) &&(i < NumExtensions))
                  {
                        /* Extension is loaded properly, and NumExtensions
                           must have been incremented by AddExtension() */
 
                        reply.present = xTrue;
                        reply.major_opcode = extensions[i]->base;
                        reply.first_event = extensions[i]->eventBase;
                        reply.first_error = extensions[i]->errorBase;
                  }
                  else
                  {
			DlNumExtensions -= 1;
			for (i=j; i<DlNumExtensions; i++)
			    dlextensions[i] = dlextensions[i+1];
                        dlextensions[j]->dl_status |= DL_ERROR;
                        pfree(dlextensions[j]);
                  }
 
            }
        }
        else
        {            
            reply.present = xTrue;
	    reply.major_opcode = extensions[i]->base;
	    reply.first_event = extensions[i]->eventBase;
	    reply.first_error = extensions[i]->errorBase;
	}
    }
    WriteReplyToClient(client, sizeof(xQueryExtensionReply), &reply);
    return(client->noClientException);
}

int
ProcListExtensions(client)
    ClientPtr client;
{
    xListExtensionsReply reply;
    char *bufptr, *buffer;
    int total_length = 0;

    REQUEST(xReq);
    REQUEST_SIZE_MATCH(xReq);

    reply.type = X_Reply;
    reply.nExtensions = NumExtensions;
    reply.length = 0;
    reply.sequenceNumber = client->sequence;
    buffer = NULL;

    if ( NumExtensions )
    {
        register int i, j;	

        for (i=0;  i<NumExtensions; i++)
	{
	    total_length += strlen(extensions[i]->name) + 1;
	    reply.nExtensions += extensions[i]->num_aliases;
	    for (j = extensions[i]->num_aliases; --j >= 0;)
		total_length += strlen(extensions[i]->aliases[j]) + 1;
	}

        if(DlNumExtensions)
           for (i=0;  i<DlNumExtensions; i++)
                if(!(dlextensions[i]->dl_status & (DL_LOADED | DL_ERROR))) {
                  total_length += strlen(dlextensions[i]->dl_name) + 1;
                  reply.nExtensions += 1;
 
                }
 
        reply.length = (total_length + 3) >> 2;
	buffer = bufptr = (char *)ALLOCATE_LOCAL(total_length);
	if (!buffer)
	    return(BadAlloc);
        for (i=0;  i<NumExtensions; i++)
        {
	    int len;
            *bufptr++ = len = strlen(extensions[i]->name);
	    xnewscopy(bufptr, extensions[i]->name, len);
	    bufptr += len;
	    for (j = extensions[i]->num_aliases; --j >= 0;)
	    { 
		*bufptr++ = len = strlen(extensions[i]->aliases[j]);
		xnewscopy(bufptr, extensions[i]->aliases[j], len);
		bufptr += len;
	    }
	}

        if(DlNumExtensions)
          for (i=0;  i<DlNumExtensions; i++)
          {
            if(!(dlextensions[i]->dl_status & (DL_LOADED | DL_ERROR))) {
                  int len;
                  *bufptr++ = len = strlen(dlextensions[i]->dl_name);
                  xnewscopy(bufptr, dlextensions[i]->dl_name,  len);
                  bufptr += len;
                }
          }
 
    }
    WriteReplyToClient(client, sizeof(xListExtensionsReply), &reply);
    if (reply.length)
    {
        WriteToClient(client, total_length, buffer);
    	DEALLOCATE_LOCAL(buffer);
    }
    return(client->noClientException);
}


ExtensionLookupProc 
LookupProc(name, pGC)
    char *name;
    GCPtr pGC;
{
    register int i;
    register ScreenProcEntry *spentry;
    spentry  = &AuxillaryScreenProcs[pGC->pScreen->myNum];
    if (spentry->num)    
    {
        for (i = 0; i < spentry->num; i++)
            if (strcmp(name, spentry->procList[i].name) == 0)
                return(spentry->procList[i].proc);
    }
    return (ExtensionLookupProc)NULL;
}

void
RegisterProc(name, pGC, proc)
    char *name;
    GCPtr pGC;
    ExtensionLookupProc proc;
{
    RegisterScreenProc(name, pGC->pScreen, proc);
}

void
RegisterScreenProc(name, pScreen, proc)
    char *name;
    SCREENINFO pScreen;
    ExtensionLookupProc proc;
{
    register ScreenProcEntry *spentry;
    register ProcEntryPtr procEntry = (ProcEntryPtr)NULL;
    int i;

    spentry = &AuxillaryScreenProcs[pScreen->myNum];
    /* first replace duplicates */
    if (spentry->num)
    {
        for (i = 0; i < spentry->num; i++)
            if (strcmp(name, spentry->procList[i].name) == 0)
	    {
                procEntry = &spentry->procList[i];
		break;
	    }
    }
    if (procEntry)
        procEntry->proc = proc;
    else
    {
	spentry->procList = (ProcEntryPtr)
			    prealloc(spentry->procList,
				     sizeof(ProcEntryRec) * (spentry->num+1));
        procEntry = &spentry->procList[spentry->num];
        procEntry->name = (char *) palloc(server_pool, strlen(name)+1);
        (void) strcpy(procEntry->name, name);
        procEntry->proc = proc;
        spentry->num++;        
    }
}


 /*****************
  * SendErrorToClient
  *    Send an Error back to the client.
  *****************/

 SendErrorToClient (client, reqCode, minorCode, resId, status)
     ClientPtr client;
     char reqCode, minorCode, status;
     XID resId;
 {
     xError rep;

     rep.type = X_Error;
     rep.sequenceNumber = client->sequence;
     rep.errorCode = status;
     rep.majorCode = reqCode;
     rep.minorCode = minorCode;
     rep.resourceID = resId;

#ifdef notdef
     Printf("SendErrorToClient %x\n", client->index);
     Printf("    sequenceNumber = %d\n", rep.sequenceNumber);
     Printf("    rep.errorCode= %d\n", rep.errorCode);
     Printf("    rep.majorCode = %d\n", rep.majorCode);
     Printf("    rep.resourceID = %x\n", rep.resourceID);
#endif

     (void)WriteEventsToClient (client, 1, (xEvent *) &rep);
}

/*
 * The following functions are translations from the cscript return values
 * for GC elements into the appropriate X11 values.
 */

csx_planemask(pGC)
GCPtr	pGC;
{
REF	gc;

	assign_ref(gc, pGC);
	return cs_currentplanemask(gc);
}

csx_fgpixel(pGC)
GCPtr	pGC;
{
REF	gc;

	assign_ref(gc, pGC);
	return cs_currentfgpixel(gc);
}

csx_bgpixel(pGC)
GCPtr	pGC;
{
REF	gc;

	assign_ref(gc, pGC);
	return cs_currentbgpixel(gc);
}

csx_linewidth(pGC)
GCPtr	pGC;
{
REF	gc;

	assign_ref(gc, pGC);
	return cs_currentlinewidth(gc);
}

csx_dashoffset(pGC)
GCPtr	pGC;
{
REF	gc;

	assign_ref(gc, pGC);
	return (int) cs_currentdashoffset(gc);
}

csx_alu(pGC)
GCPtr	pGC;
{
CTX_rop	cs;
REF	gc;

	assign_ref(gc, pGC);
	cs = cs_currentrasteropcode(gc);
	switch (cs) {
	case CTX_ROP_CLEAR:
		return GXclear;
	case CTX_ROP_AND:
		return GXand;
	case CTX_ROP_ERASE_REVERSED:
		return GXandReverse;
	case CTX_ROP_DRAW:
		return GXcopy;
	case CTX_ROP_ERASE:
		return GXandInverted;
	case CTX_ROP_NO_OP:
		return GXnoop;
	case CTX_ROP_XOR:
		return GXxor;
	case CTX_ROP_PAINT:
		return GXor;
	case CTX_ROP_NOR:
		return GXnor;
	case CTX_ROP_EQUIVALENT:
		return GXequiv;
	case CTX_ROP_INVERT:
		return GXinvert;
	case CTX_ROP_PAINT_REVERSED:
		return GXorReverse;
	case CTX_ROP_DRAW_INVERTED:
		return GXcopyInverted;
	case CTX_ROP_PAINT_INVERTED:
		return GXorInverted;
	case CTX_ROP_NAND:
		return GXnand;
	case CTX_ROP_SET:
		return GXset;
	}
        return -1;
}

csx_linestyle(pGC)
GCPtr	pGC;
{
CTX_line_style	cs;
REF	gc;

	assign_ref(gc, pGC);
	cs = cs_currentlinestyle(gc);
	switch (cs) {
	case CTX_LINE_SOLID:
		return LineSolid;
	case CTX_LINE_DASHED:
		return LineOnOffDash;
	case CTX_LINE_DOUBLE_DASHED:
		return LineDoubleDash;
	}
        return -1;
}

csx_capstyle(pGC)
GCPtr	pGC;
{
enum cs_linecap	cs;
REF	gc;

	assign_ref(gc, pGC);
	cs = cs_currentlinecap(gc);
	switch (cs) {
	case cs_notlast:
		return CapNotLast;
	case cs_buttcap:
		return CapButt;
	case cs_roundcap:
		return CapRound;
	case cs_squarecap:
		return CapProjecting;
	}
        return -1;
}

csx_joinstyle(pGC)
GCPtr	pGC;
{
enum cs_linejoin	cs;
REF	gc;

	assign_ref(gc, pGC);
	cs = cs_currentlinejoin(gc);
	switch (cs) {
	case cs_miterjoin:
		return JoinMiter;
	case cs_beveljoin:
		return JoinBevel;
	case cs_roundjoin:
		return JoinRound;
	}
        return -1;
}

csx_fillstyle(pGC)
GCPtr	pGC;
{
CTX_fill_style	cs;
REF	gc;

	assign_ref(gc, pGC);
	cs = cs_currentfillstyle(gc);
	switch (cs) {
	case CTX_FILL_SOLID:
		return FillSolid;
	case CTX_FILL_TEXTURED:
		return FillTiled;
	case CTX_FILL_STIPPLED:
		return FillStippled;
	case CTX_FILL_OPAQUE_STIPPLED:
		return FillOpaqueStippled;
	}
        return -1;
}

csx_fillrule(pGC)
GCPtr	pGC;
{
REF	gc;
CTX_area_style	cs;

	assign_ref(gc, pGC);
	cs = cs_currentfillrule(gc);
	switch (cs) {
	case CTX_FILL_EVENODD:
		return EvenOddRule;
	case CTX_FILL_NONZERO:
		return WindingRule;
	}
        return -1;
}

/*
 * This function constitutes a memory leak.  Every time an extension wants
 * the dash array, we have to construct it from the cscript equivalent.
 * This means allocating memory that will very likely never get freed.
 * Sorry.
 */
unsigned char *
csx_dash(pGC)
GCPtr	pGC;
{
	register int	patternlength,
			i;
	register float	*pattern;
	unsigned char	*dash;
	REF		gc;

	assign_ref(gc, pGC);
	patternlength = cs_currentdashlength(gc);
	if (patternlength == 0)
		return (unsigned char *) 0;

	pattern = (float *) palloc(current_pool,
				   patternlength * sizeof (float));
	cs_currentdashpattern(gc, pattern);

	dash = (unsigned char *)
	    palloc(current_pool, patternlength * sizeof (unsigned char));
	for (i = 0; i < patternlength; i++)
		dash[i] = (unsigned char) pattern[i];
	pfree((char *) pattern);

	return dash;
}

/*
 * wrapper functions for GC function vectors
 */

void
ext_polypoints(pDraw, pGC, mode, npt, pptInit)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		mode;
    int		npt;
    xPoint	*pptInit;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polypoints(cv, gc, mode, npt, pptInit);
}

void
ext_polylines(pDraw, pGC, mode, npt, pptInit)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		mode;
    int		npt;
    xPoint	*pptInit;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polylines(cv, gc, mode, npt, pptInit);
}

void
ext_polysegments(pDraw, pGC, nseg, pSegs)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		nseg;
    xSegment	*pSegs;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polysegments(cv, gc, nseg, pSegs);
}

void
ext_polyrectangle(pDraw, pGC, nrects, pRects)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		nrects;
    xRectangle	*pRects;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polyrectangle(cv, gc, nrects, pRects, 0);
}

void
ext_fillrectangle(pDraw, pGC, nrects, pRects)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		nrects;
    xRectangle	*pRects;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polyrectangle(cv, gc, nrects, pRects, 1);
}

void
ext_polyarc(pDraw, pGC, narcs, pArcs)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		narcs;
    xArc	*pArcs;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polyarc(cv, gc, narcs, pArcs, 0);
}

void
ext_fillarc(pDraw, pGC, narcs, pArcs)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		narcs;
    xArc	*pArcs;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polyarc(cv, gc, narcs, pArcs, 1);
}

void
ext_polyfill(pDraw, pGC, shape, mode, count, pPts)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		shape, mode;
    int		count;
    xPoint	*pPts;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_polyfill(cv, gc, shape, mode, count, pPts);
}

int
ext_polytext8(pDraw, pGC, x, y, count, chars)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		x, y;
    int		count;
    char	*chars;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    return xcs_text(cv, gc, x, y, count, chars, 1);
}

int
ext_polytext16(pDraw, pGC, x, y, count, chars)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		x, y;
    int		count;
    unsigned short	*chars;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    return xcs_text(cv, gc, x, y, count, chars, 2);
}

void
ext_imagetext8(pDraw, pGC, x, y, count, chars)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		x, y;
    int		count;
    char	*chars;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_imagetext(cv, gc, x, y, count, chars, 1);
}

void
ext_imagetext16(pDraw, pGC, x, y, count, chars)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		x, y;
    int		count;
    unsigned short	*chars;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_imagetext(cv, gc, x, y, count, chars, 2);
}


void
ext_imageglyphblt(pDraw, pGC, x, y, nglyph, ppci, pglyphBase)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		x, y;
    unsigned int	nglyph;
    CharInfoPtr	*ppci;
    unsigned char	*pglyphBase;
{
}

void
ext_polyglyphblt(pDraw, pGC, x, y, nglyph, ppci, pglyphBase)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		x, y;
    unsigned int	nglyph;
    CharInfoPtr	*ppci;
    unsigned char	*pglyphBase;
{
}

void
ext_pushpixels(pDraw, pBitmap, pGC, dx, dy, xOrg, yOrg)
    DrawablePtr	pDraw;
    PixmapPtr	pBitmap;
    GCPtr	pGC;
    int		dx, dy, xOrg, yOrg;
{
}

void
ext_copyarea(pSrcDrawable, pDstDrawable, pGC, srcx, srcy, width, height,
	dstx, dsty)
    DrawablePtr	pSrcDrawable, pDstDrawable;
    GCPtr	pGC;
    int		srcx, srcy;
    int		width, height;
    int		dstx, dsty;
{
REF	src, dst, gc;

    assign_ref(src, (ENTITY *) pSrcDrawable);
    assign_ref(dst, (ENTITY *) pDstDrawable);
    assign_ref(gc, pGC);

    xcs_copyarea(src, dst, gc, srcx, srcy, width, height, dstx, dsty);
}

void
ext_copyplane(pSrcDrawable, pDstDrawable, pGC, srcx, srcy, width, height,
	dstx, dsty, plane)
    DrawablePtr	pSrcDrawable, pDstDrawable;
    GCPtr	pGC;
    int		srcx, srcy;
    int		width, height;
    int		dstx, dsty;
    unsigned int	plane;
{
REF	src, dst, gc;

    assign_ref(src, (ENTITY *) pSrcDrawable);
    assign_ref(dst, (ENTITY *) pDstDrawable);
    assign_ref(gc, pGC);

    xcs_copyplane(src, dst, gc, srcx, srcy, width, height, dstx, dsty, plane);
}

void
ext_putimage(pDraw, pGC, depth, x, y, w, h, leftPad, format, pImage)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int	depth, x, y, w, h;
    int	leftPad;
    unsigned int	format;
    int		*pImage;
{
REF	cv, gc;

    assign_ref(cv, (ENTITY *) pDraw);
    assign_ref(gc, pGC);

    xcs_putimage(cv, gc, depth, x, y, w, h, leftPad, format, (char *)pImage);
}

void
ext_fillspans(pDraw, pGC, nInit, pptInit, pwidthInit, fSorted)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		nInit;
    xPoint	*pptInit;
    int		*pwidthInit;
    int		fSorted;
{
}

void
ext_setspans(pDraw, pGC, psrc, ppt, pwidth, nspans, fSorted)
    DrawablePtr	pDraw;
    GCPtr	pGC;
    int		*psrc;
    xPoint	*ppt;
    int		*pwidth;
    int		nspans;
    int		fSorted;
{
}


/*
 * REMIND -- this is bogus -- it'll revalidate even if the 
 * canvas hasn't changed.  we should probably revisit this
 * soon...
 */

void
ValidateGC(pDraw, pGC)
    DrawablePtr	pDraw;
    GC		*pGC;
{
    GCInterestPtr	pQ, pQInit;

    if (pGC->gcext)	{
        pQ = pGC->gcext->pNextGCInterest;
        pQInit = (GCInterestPtr) &pGC->gcext->pNextGCInterest;
/*
        if (pGC->serialNumber != pDraw->serialNumber)
*/
            pGC->stateChanges |= GC_CALL_VALIDATE_BIT;
        do
        {
	    if (pQ->ValInterestMask & pGC->stateChanges)
	        if (pQ->ValidateGC)
		    (* pQ->ValidateGC) (pGC, pQ, pGC->stateChanges, pDraw);
	    pQ = pQ->pNextGCInterest;
        }
        while(pQ != pQInit);
        pGC->stateChanges = 0;
/*
        pGC->serialNumber = pDraw->serialNumber;
*/
    }
}
#ifdef undef

void
SetGCMask(pGC, selectMask, newDataMask)
    GCPtr pGC;
    Mask selectMask;
    Mask newDataMask;
{
    pGC->stateChanges = (~selectMask & pGC->stateChanges) |
		        (selectMask & newDataMask);
    if (selectMask & newDataMask)
        pGC->serialNumber |= GC_CHANGE_SERIAL_BIT;        
}


void
GCI_FIRST(pGC,pGCI,dummy) 
    REF	pGC;
    GCInterestPtr	pGCI, dummy;
{
    GCPtr	gc = (GCPtr) entity_addr(pGC);

    pGCI->pNextGCInterest = gc->pNextGCInterest;
    pGCI->pLastGCInterest = (GCInterestPtr)&gc->pNextGCInterest;
    gc->pNextGCInterest->pLastGCInterest = pGCI;
    gc->pNextGCInterest=pGCI;
}					    

void
GCI_MIDDLE(pGC,pGCI,pPrevGCI) 
    REF	pGC;
    GCInterestPtr	pGCI, pPrevGCI;
{
    GCPtr	gc = (GCPtr) entity_addr(pGC);

    pGCI->pNextGCInterest = pPrevGCI->pNextGCInterest;
    pGCI->pLastGCInterest = (GCInterestPtr)&pPrevGCI->pNextGCInterest;
    pPrevGCI->pNextGCInterest->pLastGCInterest = pGCI;
    pPrevGCI->pNextGCInterest=pGCI;
}

void
GCI_LAST(pGC,pGCI,dummy)
    REF	pGC;
    GCInterestPtr	pGCI, dummy;
{
    GCPtr	gc = (GCPtr) entity_addr(pGC);

    pGCI->pNextGCInterest = (GCInterestPtr)&gc->pNextGCInterest;
    pGCI->pLastGCInterest = gc->pLastGCInterest;
    gc->pLastGCInterest->pNextGCInterest = pGCI;
    gc->pLastGCInterest=pGCI;
}

#endif

/*
 * REMIND -- everything below here is stuff that seems to be required
 * even though its not defined in the doc
 */
extern char	*malloc();

char	*
Xalloc(size)
    int	size;
{
	return malloc(size);
}

Xfree(ptr)
    char	*ptr;
{
	free(ptr);
}


/* DlInitExtensions() is invoked during initialization.
   It returns
        0 for Success
        1 for Failure
*/
 
int
DlInitExtensions()
{
   FILE *fp = NULL;
   char line[DL_LINESIZE];
   char demandload[8];
   int  i = 0,
	stat = 0;
   register DlExtensionEntry *pDlExt;
   register DlExtensionEntry **new_dlextensions;

   extern char *fgets();
   extern char *getenv();
   int BindSoExtension();
 
   if(!(fp  =  osi_opentbl(DL_TBL_NAME)))
       	return(1);

   while(fgets(line, DL_LINESIZE, fp) != (char *)NULL) {
	if (line[0] == '#')	/* all lines starting with # are ignored */
		continue;
 
       	if (!(pDlExt = (DlExtensionEntry *) palloc(server_pool,
                                               sizeof(DlExtensionEntry)))) {
       		fclose(fp);
                return(1);
        }
 
	/* prepend the init function with an underscore, used by dlsym() */
        pDlExt->dl_init_func_name[0] = '_';

	if (sscanf(line, "%s%s%s%s",
	 pDlExt->dl_name,
	 pDlExt->dl_so_name,
#ifdef SYSV
	 &pDlExt->dl_init_func_name[0],	/* don't insert underscore */
#else
	 &pDlExt->dl_init_func_name[1],
#endif
	 demandload) < DL_NUM_FIELDS) {
	    osi_server_message(MESSAGE_WARNING, "Problem reading %s entry from %s\n",
	     pDlExt->dl_name, DL_TBL_NAME);
	    pfree (pDlExt);
	    continue;
	}

	if (strcmp(demandload, DL_ON_STR))
	    stat = DL_STARTUP_LOAD;
	else
	    stat = DL_DEMAND_LOAD;

       	if((pDlExt->dl_status = stat) == DL_STARTUP_LOAD)
		if(BindSoExtension(pDlExt)) {
                        pfree(pDlExt); /* this one's no good */
			continue;
                }

        i = DlNumExtensions;
        DlNumExtensions += 1;
             
        if (!(new_dlextensions = (DlExtensionEntry **) prealloc(dlextensions,
                    DlNumExtensions * sizeof(DlExtensionEntry *)))) {
 
                DlNumExtensions -= 1;
                pfree(pDlExt);
                break;	/* if no more room, return with what we have */
       	}

        dlextensions = new_dlextensions;
        dlextensions[i] = pDlExt;
             
   } /* while */
 
        fclose(fp);
        return(0);
}
 


/*

BindSoExtension() calls the Init function of the extension
specified in pDlExt

*/

int
BindSoExtension(pDlExt)
   DlExtensionEntry *pDlExt;
{
   void  *handle = NULL;
   void  (*p)();

#ifdef USE_DYNAMIC_LOADING 
   if(!(handle = osi_dlopen(pDlExt->dl_so_name, RTLD_LAZY))) {
  	pDlExt->dl_status |= DL_ERROR;
        return(1);
   }

   if(!(p = osi_dlsym(handle, pDlExt->dl_init_func_name))) {
   	pDlExt->dl_status |= DL_ERROR;
        return(1);
   }
        
   (*p)();
   pDlExt->dl_handle = handle;
   pDlExt->dl_status |= DL_LOADED;
#endif USE_DYNAMIC_LOADING 

   return(0);
}

