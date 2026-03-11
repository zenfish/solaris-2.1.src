#ident "@(#)xcsInit.c	24.6 91/07/06 LIBX11SERVER SMI"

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
 * xcsInit.c - Initialization of X screens from NeWS canvases.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <palloc/palloc.h>
#include <X11/X.h>
#include <X11/Xmd.h>
#include <X11server/gcstruct.h>
#include <cscript/cscript.h>
#include <cscript/cs_cmapst.h>

static	Use_Extensions = 0;

extern void  ext_fillspans();
extern void  ext_setspans();
extern void  ext_putimage();
extern void  ext_copyarea();
extern void  ext_copyplane();

extern void  ext_polypoints();
extern void  ext_polylines();
extern void  ext_polysegments();
extern void  ext_polyrectangle();
extern void  ext_polyarc();
extern void  ext_polyfill();
extern int   ext_polytext8();
extern int   ext_polytext16();
extern void  ext_imagetext8();
extern void  ext_imagetext16();

extern void  ext_fillarc();
extern void  ext_fillrectangle();

extern void  ext_polyglyphblt();
extern void  ext_imageglyphblt();
extern void  ext_pushpixels();


extern void  ValidateGC();

/*
 * called from the extension init code to be sure the things are 
 * actually used
 */
InitGCExtensions()
{
    Use_Extensions = 1;
}

/*-
 * xcsCreateGC()
 * Creates a new GC in the queue.
 */
Bool
xcsCreateGC(gc)
    REF gc;
{
    register GCPtr pGC;
    register GCInterestPtr pQ;
    register GCExtension *pext;

    pGC = (GC *)entity_addr(gc);
    pGC->clientClipType = CT_NONE;

    if (Use_Extensions)	{
	pext = (GCExtension *) palloc(pool_of(pGC), sizeof(GCExtension));
	if (!pext) return(FALSE);
	pGC->gcext = pext;

	pext->FillSpans = ext_fillspans;
	pext->SetSpans = ext_setspans;

	pext->PutImage = ext_putimage;
	pext->CopyArea = ext_copyarea;
	pext->CopyPlane = ext_copyplane;

	pext->PolyPoint = ext_polypoints;
	pext->Polylines = ext_polylines;
	pext->PolySegment = ext_polysegments;
	pext->PolyRectangle = ext_polyrectangle;
	pext->PolyArc = ext_polyarc;
	pext->FillPolygon = ext_polyfill;
	pext->PolyFillRect = ext_fillrectangle;
	pext->PolyFillArc = ext_fillarc;
	pext->PolyText8 = ext_polytext8;
	pext->ImageText8 = ext_imagetext8;
	pext->PolyText16 = ext_polytext16;
	pext->ImageText16 = ext_imagetext16;

	pext->ImageGlyphBlt = ext_imageglyphblt;
	pext->PolyGlyphBlt = ext_polyglyphblt;
	pext->PushPixels = ext_pushpixels;

	pQ = (GCInterestPtr) palloc(pool_of(pGC), sizeof(GCInterestRec));
	if (!pQ)	{
	    pfree(pext);
	    return(FALSE);
	}

	/* Now link this device into the GCqueue */
	pext->pNextGCInterest = pQ;
	pext->pLastGCInterest = pQ;
	pQ->pNextGCInterest = (GCInterestPtr) & pext->pNextGCInterest;
	pQ->pLastGCInterest = (GCInterestPtr) & pext->pNextGCInterest;
	pQ->length = sizeof(GCInterestRec);
	pQ->owner = 0;		/* server owns this */
	pQ->ValInterestMask = ~0;	/* interested in everything at validate time */
	pQ->ChangeInterestMask = 0;	/* interested in nothing at change time */
	pQ->ValidateGC = (void (*) ()) NULL;
	pQ->ChangeGC = (int (*) ()) NULL;
	pQ->CopyGCSource = (void (*) ()) NULL;
	pQ->CopyGCDest = (void (*) ()) NULL;
	pQ->DestroyGC = (void (*) ()) NULL;
    } else	{
	pGC->gcext = (GCExtension *) NULL;
    }
    return(TRUE);
}
