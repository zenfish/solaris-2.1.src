#ident "@(#)gc.c	24.20 91/07/06 LIBX11DIX SMI"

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

#include	<stdio.h>

#include <X11/X.h>
#include <X11/Xmd.h>
#include <X11/Xproto.h>
#include <X11server/misc.h>
#include <X11server/resource.h>
#include <X11server/gcstruct.h>
#include <X11server/pixmapstr.h>
#include <X11server/dixfontstr.h>
#include <cscript/cscript.h>

#include <X11server/dix.h>
#include <X11server/scrnintstr.h>

#include <NeWS/PostScript.h>


extern XID  clientErrorValue;
extern Bool xcsCreateGC();

#ifdef DEBUG
extern void NotImplemented();

#endif

static Bool CreateDefaultTile();

extern void xcs_polyrectangle();
extern SHAPE xcs_rectstoshape();
extern void cs_setclip();

extern SCREENINFO cs_get_screen_from_myNum();
extern int cs_createdefaultdash();
extern PATTERN DefaultDash;
extern void cs_setdefaultdash();
extern int cs_isdefaultdash();
extern int cs_setdash();
extern void cs_xnewcontext();

/* Publically defined entry to ChangeGC.  Just calls DoChangeGC and tells
 * it that all of the entries are constants or IDs */
ChangeGC(gc, mask, pval)
    REF         gc;
    register BITS32 mask;
    XID        *pval;
{
    return (DoChangeGC(gc, mask, pval, 0));
}

/* DoChangeGC(pGC, mask, pval, fPointer)
   mask is a set of bits indicating which values to change.
   pval contains an appropriate value for each mask.
   fPointer is true if the values for tiles, stipples, fonts or clipmasks
   are pointers instead of IDs.
   if there is an error, the value is marked as changed
   anyway, which is probably wrong, but infrequent.

NOTE:
	all values sent over the protocol for ChangeGC requests are
32 bits long
*/

int
DoChangeGC(gc, mask, pval, fPointer)
    REF         gc;
    register BITS32 mask;
    XID        *pval;
    int         fPointer;
{
    register BITS32 index;
    register int error = 0;
    REF         pixmap;

    BITS32      maskQ;
    GCInterestPtr pQ,
                pQInit;

    DDXPointRec oldClipOrg;
    SHAPE       clipShape;
    GCPtr       pGC;
    COLOR       color;
    CONTEXT     ctx;

    /* This func should never be called with fPointer TRUE,
       as this will cause ref count bugs. All the
       cases below where we fall into the fPointer TRUE
       case have a ref count bug. The fPointer part is
       being ifdef'd out. */
       
    assert((fPointer == FALSE));

    pGC = (GCPtr) (entity_addr(gc));
    ctx = gc_get_context((GRAPHICS_CONTEXT) pGC);

    pGC->serialNumber |= GC_CHANGE_SERIAL_BIT;

    maskQ = mask;		/* save these for when we walk the GCque */

    while (mask && !error) {
	index = (BITS32) 1 << (ffs((int) mask) - 1);
	mask &= ~index;

	pGC->stateChanges |= index;

	switch (index) {
	case GCFunction:
	    switch (*pval) {
	    case GXclear:
		cs_setrasteropcode(gc, CTX_ROP_CLEAR);
		break;
	    case GXand:
		cs_setrasteropcode(gc, CTX_ROP_AND);
		break;
	    case GXandReverse:
		cs_setrasteropcode(gc, CTX_ROP_ERASE_REVERSED);
		break;
	    case GXcopy:
		cs_setrasteropcode(gc, CTX_ROP_DRAW);
		break;
	    case GXandInverted:
		cs_setrasteropcode(gc, CTX_ROP_ERASE);
		break;
	    case GXnoop:
		cs_setrasteropcode(gc, CTX_ROP_NO_OP);

#ifdef DEBUG
		Printf("Bogus client warning - setting rop to NOOP\n");
#endif

		break;
	    case GXxor:
		cs_setrasteropcode(gc, CTX_ROP_XOR);
		break;
	    case GXor:
		cs_setrasteropcode(gc, CTX_ROP_PAINT);
		break;
	    case GXnor:
		cs_setrasteropcode(gc, CTX_ROP_NOR);
		break;
	    case GXequiv:
		cs_setrasteropcode(gc, CTX_ROP_EQUIVALENT);
		break;
	    case GXinvert:
		cs_setrasteropcode(gc, CTX_ROP_INVERT);
		break;
	    case GXorReverse:
		cs_setrasteropcode(gc, CTX_ROP_PAINT_REVERSED);
		break;
	    case GXcopyInverted:
		cs_setrasteropcode(gc, CTX_ROP_DRAW_INVERTED);
		break;
	    case GXorInverted:
		cs_setrasteropcode(gc, CTX_ROP_PAINT_INVERTED);
		break;
	    case GXnand:
		cs_setrasteropcode(gc, CTX_ROP_NAND);
		break;
	    case GXset:
		cs_setrasteropcode(gc, CTX_ROP_SET);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCPlaneMask:
	    cs_setplanemask(gc, *pval);
	    pval++;
	    break;
	case GCForeground:
	    Set_Context(ctx, CTX_COLOR, Color_Index(&color, *pval));

	    /* Save the original foreground color */

	    if (!pGC->tileIsPixel && is_ref_zero(pGC->tile.pixmap))
	    {
		pGC->tileIsPixel = TRUE;
		pGC->tile.pixel =
		    Get_Col_Index(Get_Context(gc_get_context(pGC), CTX_COLOR));
	    }
	    pval++;
	    break;
	case GCBackground:
	    Set_Context(ctx, CTX_BACK_COLOR, Color_Index(&color, *pval));
	    pval++;
	    break;
	case GCLineWidth:	/* ??? line width is a CARD16 */
	    cs_setlinewidth(gc, (double) ((CARD16) * pval));
	    pval++;
	    break;
	case GCLineStyle:
	    switch (*pval) {
	    case LineSolid:
		cs_setlinestyle(gc, CTX_LINE_SOLID);
		break;
	    case LineOnOffDash:
		cs_setlinestyle(gc, CTX_LINE_DASHED);
		break;
	    case LineDoubleDash:
		cs_setlinestyle(gc, CTX_LINE_DOUBLE_DASHED);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCCapStyle:
	    switch (*pval) {
	    case CapNotLast:
		cs_setlinecap(gc, cs_notlast);
		break;
	    case CapButt:
		cs_setlinecap(gc, cs_buttcap);
		break;
	    case CapRound:
		cs_setlinecap(gc, cs_roundcap);
		break;
	    case CapProjecting:
		cs_setlinecap(gc, cs_squarecap);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCJoinStyle:
	    switch (*pval) {
	    case JoinMiter:
		cs_setlinejoin(gc, cs_miterjoin);
		break;
	    case JoinBevel:
		cs_setlinejoin(gc, cs_beveljoin);
		break;
	    case JoinRound:
		cs_setlinejoin(gc, cs_roundjoin);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCFillStyle:
	    switch (*pval) {
	    case FillSolid:
		cs_setfillstyle(gc, CTX_FILL_SOLID);
		break;
	    case FillTiled:
		if(pGC->tileIsPixel) {
		    if(!CreateDefaultTile(pGC)) {
			cs_setfillstyle(gc, CTX_FILL_SOLID);
			error = BadAlloc;
			break;
		    }
		}
		cs_setfillstyle(gc, CTX_FILL_TEXTURED);
		cs_setfillcanvas(gc, pGC->tile.pixmap);
		break;
	    case FillStippled:
		cs_setfillstyle(gc, CTX_FILL_STIPPLED);
		cs_setfillcanvas(gc, pGC->stipple);
		break;
	    case FillOpaqueStippled:
		cs_setfillstyle(gc, CTX_FILL_OPAQUE_STIPPLED);
		cs_setfillcanvas(gc, pGC->stipple);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCFillRule:
	    switch (*pval) {
	    case EvenOddRule:
		cs_setfillrule(gc, CTX_FILL_EVENODD);
		break;
	    case WindingRule:
		cs_setfillrule(gc, CTX_FILL_NONZERO);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCTile:
#ifdef notdef
	    if (fPointer)
		assign_ref(pixmap, (ENTITY *) pval);
	    else
#endif
		pixmap = REFLookupIDByType((CARD32) * pval, RT_PIXMAP);
	    if (!is_ref_zero(pixmap)) {
		if ((cs_visual_depth(pixmap) != pGC->depth) ||
			(cs_screeninfo(pixmap) != pGC->pScreen)) {
		    error = BadMatch;
		} else {
		    if (!pGC->tileIsPixel) {
			assert(! is_ref_zero(pGC->tile.pixmap));
			decref(pGC->tile.pixmap);
		    }
		    pGC->tileIsPixel = FALSE;
		    pGC->tile.pixmap = pixmap;
		    incref(pixmap);
		    if (cs_currentfillstyle(gc) == CTX_FILL_TEXTURED)
			cs_setfillcanvas(gc, pGC->tile.pixmap);
		}
	    } else {
		clientErrorValue = (CARD32) * pval;
		error = BadPixmap;
	    }
	    pval++;
	    break;
	case GCStipple:
#ifdef notdef
	    if (fPointer)
		assign_ref(pixmap, (ENTITY *) pval);
	    else
#endif
		pixmap = REFLookupIDByType((CARD32) * pval, RT_PIXMAP);
	    if (!is_ref_zero(pixmap)) {
		if ((cs_visual_depth(pixmap) != 1) ||
			(cs_screeninfo(pixmap) != pGC->pScreen)) {
		    error = BadMatch;
		} else {
		    if (!is_ref_zero(pGC->stipple))
			decref(pGC->stipple);
		    pGC->stipple = pixmap;
		    incref(pixmap);
		    if (cs_currentfillstyle(gc) == CTX_FILL_STIPPLED ||
			 cs_currentfillstyle(gc) == CTX_FILL_OPAQUE_STIPPLED)
			cs_setfillcanvas(gc, pGC->stipple);
		}
	    } else {
		clientErrorValue = (CARD32) * pval;
		error = BadPixmap;
	    }
	    pval++;
	    break;
	case GCTileStipXOrigin:
	    pGC->patOrg.x = (INT16) * pval;
	    cs_setfillorigin(gc, (INT16) * pval, pGC->patOrg.y);
	    pval++;
	    break;
	case GCTileStipYOrigin:
	    pGC->patOrg.y = (INT16) * pval;
	    cs_setfillorigin(gc, pGC->patOrg.x, (INT16) * pval);
	    pval++;
	    break;
	case GCFont:
	    {
		REF         pFont;

#ifdef notdef
		if (fPointer)
		    assign_ref(pFont, (ENTITY *) * pval);
		else
#endif
		    pFont = REFLookupIDByType((CARD32) * pval, RT_FONT);

		if (!is_ref_zero(pFont)) {
		    cs_setfont(gc, pFont);
		} else {
		    clientErrorValue = *pval;
		    error = BadFont;
		}
		pval++;
		break;
	    }
	case GCSubwindowMode:
	    switch (*pval) {
	    case ClipByChildren:
		cs_dontpaintthrough(gc);
		break;
	    case IncludeInferiors:
		cs_paintthrough(gc);
		break;
	    default:
		clientErrorValue = *pval;
		error = BadValue;
		break;
	    }
	    pval++;
	    break;
	case GCGraphicsExposures:
	    if (*pval == xFalse)
		pGC->graphicsExposures = FALSE;
	    else if (*pval == xTrue)
		pGC->graphicsExposures = TRUE;
	    else {
		clientErrorValue = *pval;
		error = BadValue;
	    }
	    pval++;
	    break;
	case GCClipXOrigin:
	    oldClipOrg = pGC->clipOrg;
	    pGC->clipOrg.x = (INT16) (*pval);
	    cs_translateclip(gc, pGC->clipOrg.x - oldClipOrg.x, 0);
	    pval++;
	    break;
	case GCClipYOrigin:
	    oldClipOrg = pGC->clipOrg;
	    pGC->clipOrg.y = (INT16) (*pval);
	    cs_translateclip(gc, 0, pGC->clipOrg.y - oldClipOrg.y);
	    pval++;
	    break;
	case GCClipMask:
	    /* Assume that this code runs AFTER a possible new */
	    /* origin has been set. */
	    {
		Pixmap      pid;
		int         clipType;

		pid = *pval;
		if (pid == None)
		    clipType = CT_NONE;
		else {
#ifdef notdef
		    if (fPointer)
			assign_ref(pixmap, (ENTITY *) pval);
		    else
#endif
			pixmap = REFLookupIDByType(pid, RT_PIXMAP);
		    /*
		     * Don't incref pixmap - it's created only for use here.
		     * It will be decref'ed and destroyed when the process
		     * dies.
		     */
		    if (!is_ref_zero(pixmap)) {
		        if ((cs_visual_depth(pixmap) != 1) ||
			    (cs_screeninfo(pixmap) != pGC->pScreen)) {
			    error = BadMatch;
			} else {
			    clipType = CT_PIXMAP;
			}
		    } else {
			clientErrorValue = pid;
			error = BadPixmap;
		    }
		}
		pval++;
		if ((error == Success) && (clipType == CT_PIXMAP)) {
		    cs_setclipfromcanvas(gc, pixmap,
					 pGC->clipOrg.x, pGC->clipOrg.y, 0);

		    pGC->clientClipType = CT_REGION;
		    pGC->lastBorderWidth = 0;
		} else if ((error == Success) && (clipType == CT_NONE)) {
		    /* set to no clip */
		    pGC->clientClipType = clipType;
		    cs_setclip(gc, (SHAPE) 0);
		    pGC->lastBorderWidth = 0;
		}
		break;
	    }
	case GCDashOffset:
	    cs_setdashoffset(gc, (double) *pval);
	    pval++;
	    break;

	case GCDashList:
	    if ((CARD8) (*pval) == 4) {
	      cs_setdefaultdash(gc);
	    }
	    else if ((CARD8) (*pval) != 0) {
	      if (!cs_setdash(gc, (CARD8)*pval))
		error = BadAlloc;
	    }
	    else {
	      clientErrorValue = (CARD8) *pval;
	      error = BadValue;
	    }
	    pval++;
	    break;

	case GCArcMode:
	    /* handle this at the lower levels */
	    if (*pval == ArcChord || *pval == ArcPieSlice)
		pGC->arcMode = *pval;
	    else {
		clientErrorValue = *pval;
		error = BadValue;
	    }
	    pval++;
	    break;
	default:
	    break;
	}
    }

    if (pGC->gcext) {
	pQ = pGC->gcext->pNextGCInterest;
	pQInit = (GCInterestPtr) & pGC->gcext->pNextGCInterest;
	do {
	    /*
	     * I assume that if you've set a change interest mask, you've set
	     * a changeGC function
	     */
	    if (pQ->ChangeInterestMask & maskQ)
		(*pQ->ChangeGC) (pGC, pQ, maskQ);
	    pQ = pQ->pNextGCInterest;
	}
	while (pQ != pQInit);
    }

    return error;
}

/* CreateGC(Drawable, mask, pval, pStatus)
   Creates a default GC for the given drawable, using mask to fill
   in any non-default values.
   Returns a REF that is either NULL (failure) or references the new GC.
   Returns status of non-default fields in pStatus
*/

REF
CreateGC(drawable, mask, pval, pStatus)
    REF         drawable;
    BITS32      mask;
    XID        *pval;
    int        *pStatus;
{
    REF         gc;
    register GCPtr pGC;
    extern REF  defaultFont;
    COLOR       color;
    CONTEXT     ctx;


#ifdef DEBUG
    void        (**j) ();

#endif				/* DEBUG */

    gc = pnew(current_pool, x_gc_type, 0);	/* Get a new X GC */
    if (is_ref_zero(gc)) {
	*pStatus = BadAlloc;
	return (NULLREF);
    }

    pGC = (GCPtr) (entity_addr(gc));

/* REMIND -- need these for a while so we can set the matrix for a canvas */

    cs_xnewcontext(gc);

    ctx = gc_get_context((GRAPHICS_CONTEXT) pGC);
    /*
     * spec says default is 0 & 1, but gives no guarantee (?) of what these
     * really are
     */
    Set_Context(ctx, CTX_COLOR, Color_Index(&color, 0));
    Set_Context(ctx, CTX_BACK_COLOR, Color_Index(&color, 1));

    cs_setfont(gc, defaultFont);
    cs_setfillrule(gc, CTX_FILL_EVENODD);
    pGC->pScreen = cs_screeninfo(drawable);
    pGC->depth = cs_visual_depth(drawable);

    pGC->serialNumber = GC_CHANGE_SERIAL_BIT;

    pGC->arcMode = ArcPieSlice;
    if (mask & GCForeground) {
	/*
	 * magic special case -- ChangeGC checks for this condition
	 * and snags the Foreground value to create a pseudo default-tile
	 */
	pGC->tileIsPixel = FALSE;
	pGC->tile.pixmap = NULLREF;
    } else {
	pGC->tileIsPixel = TRUE;
	pGC->tile.pixel = 0;
    }

    /* use the default stipple */
    pGC->stipple = pGC->pScreen->PixmapPerDepth[0];
    incref(pGC->stipple);

    pGC->graphicsExposures = TRUE;

    pGC->clipOrg.x = 0;
    pGC->clipOrg.y = 0;
    pGC->clientClipType = CT_NONE;
    pGC->lastBorderWidth = 0;
    cs_setclip(gc, (SHAPE) NULL);

    cs_setdefaultdash(gc);

    pGC->stateChanges = (1 << GCLastBit + 1) - 1;

    if (!xcsCreateGC(gc))
	*pStatus = BadAlloc;
    else if (mask)
	*pStatus = ChangeGC(gc, mask, (CARD32 *) pval);
    else
	*pStatus = Success;
    if (*pStatus != Success) {
        if (!pGC->tileIsPixel && is_ref_zero(pGC->tile.pixmap))
	    pGC->tileIsPixel = TRUE; /* undo special magic case */
	decref(gc);
	gc = NULLREF;
    }

    return (gc);
}

static Bool
CreateDefaultTile (pGC)
    GCPtr   pGC;
{
    XID		tmpval[3];
    REF 	Tile;
    REF		gcScratch;
    xRectangle	rect;
    short	w, h;
    DEPTH       pDepth;
    unsigned char rasDepth;
    register int i;

    w = 1;			/* arbitrary, so make it small... */
    h = 1;

    /* Do a sidestep to find the rasDepth for the pixmap */
    pDepth = pGC->pScreen->allowedDepths;
    for (i = 0; i < pGC->pScreen->numDepths; i++, pDepth++) {
	if (pGC->depth == cs_depth_depth(pDepth)) {
	    rasDepth = cs_rasDepth_depth(pDepth);
	    break;
	}
    }
    Tile = xcs_createpixmap(pGC->pScreen, w, h, rasDepth, pGC->depth);
    gcScratch = GetScratchGC(pGC->depth, pGC->pScreen);
    if (is_ref_zero(Tile) || is_ref_zero(gcScratch)) {
	if (!is_ref_zero(Tile))
	  decref(Tile);
	if (!is_ref_zero(gcScratch))
	  decref(gcScratch);
	return FALSE;
    }

    tmpval[0] = GXcopy;
    tmpval[1] = pGC->tile.pixel;
    tmpval[2] = FillSolid;

    (void) ChangeGC(gcScratch, GCFunction | GCForeground | GCFillStyle,
		    tmpval);
    rect.x = 0;
    rect.y = 0;
    rect.width = w;
    rect.height = h;
    xcs_polyrectangle(Tile, gcScratch, 1, &rect, xTrue);
    /* Always remember to free the scratch graphics context after use. */
    FreeScratchGC(gcScratch);
    
    pGC->tileIsPixel = FALSE;
    pGC->tile.pixmap = Tile;
    return TRUE;
}


int
CopyGC(gcSrc, gcDst, mask)
    REF         gcSrc;
    REF         gcDst;
    register BITS32 mask;
{
    register BITS32 index;

    BITS32      maskQ;
    GCInterestPtr pQ,
                pQInit;

    SHAPE clipShape;
    extern SHAPE cs_getclip();
    register GCPtr pgcSrc,
                pgcDst;
    COLOR       color;
    CONTEXT     srcctx,
                dstctx;
    register int error = 0;

    if (equal_ref(gcSrc, gcDst))
	return Success;
    pgcSrc = (GCPtr) (entity_addr(gcSrc));
    srcctx = gc_get_context((GRAPHICS_CONTEXT) pgcSrc);
    pgcDst = (GCPtr) (entity_addr(gcDst));
    dstctx = gc_get_context((GRAPHICS_CONTEXT) pgcDst);

    pgcDst->serialNumber |= GC_CHANGE_SERIAL_BIT;
    pgcDst->stateChanges |= mask;
    maskQ = mask;

    while (mask) {
	index = (BITS32) 1 << (ffs((int) mask) - 1);
	mask &= ~index;
	switch (index) {
	case GCFunction:
	    cs_setrasteropcode(gcDst, cs_currentrasteropcode(gcSrc));
	    break;
	case GCPlaneMask:
	    cs_setplanemask(gcDst, cs_currentplanemask(gcSrc));
	    break;
	case GCForeground:
	    Set_Context(dstctx, CTX_COLOR, Get_Context(srcctx, CTX_COLOR));
	    break;
	case GCBackground:
	    Set_Context(dstctx, CTX_BACK_COLOR, Get_Context(srcctx, CTX_BACK_COLOR));
	    break;
	case GCLineWidth:
	    cs_setlinewidth(gcDst, cs_currentlinewidth(gcSrc));
	    break;
	case GCLineStyle:
	    cs_setlinestyle(gcDst, cs_currentlinestyle(gcSrc));
	    break;
	case GCCapStyle:
	    cs_setlinecap(gcDst, cs_currentlinecap(gcSrc));
	    break;
	case GCJoinStyle:
	    cs_setlinejoin(gcDst, cs_currentlinejoin(gcSrc));
	    break;
	case GCFillStyle:
	    cs_setfillstyle(gcDst, cs_currentfillstyle(gcSrc));
	    break;
	case GCFillRule:
	    cs_setfillrule(gcDst, cs_currentfillrule(gcSrc));
	    break;
	case GCTile:
	    {
		if (EqualPixUnion(pgcDst->tileIsPixel,
				  pgcDst->tile,
				  pgcSrc->tileIsPixel,
				  pgcSrc->tile)) {
		    break;
		}
		if (!(pgcDst->tileIsPixel))
		    decref(pgcDst->tile.pixmap);
		pgcDst->tileIsPixel = pgcSrc->tileIsPixel;
		pgcDst->tile = pgcSrc->tile;
		if (!pgcDst->tileIsPixel)
		    incref(pgcDst->tile.pixmap);
		break;
	    }
	case GCStipple:
	    {
		if (equal_ref(pgcDst->stipple, pgcSrc->stipple))
		    break;
		if (!is_ref_zero(pgcDst->stipple))
		    decref(pgcDst->stipple);
		pgcDst->stipple = pgcSrc->stipple;
		if (!is_ref_zero(pgcDst->stipple))
		    incref(pgcDst->stipple);
		break;
	    }
	case GCTileStipXOrigin:
	    pgcDst->patOrg.x = pgcSrc->patOrg.x;
	    break;
	case GCTileStipYOrigin:
	    pgcDst->patOrg.y = pgcSrc->patOrg.y;
	    break;
	case GCFont:
	    cs_setfont(gcDst, cs_currentfont(gcSrc));
	    break;
	case GCSubwindowMode:
	    if (cs_currentpaintthrough(gcSrc))
		cs_paintthrough(gcDst);
	    else
		cs_dontpaintthrough(gcDst);
	    break;
	case GCGraphicsExposures:
	    pgcDst->graphicsExposures = pgcSrc->graphicsExposures;
	    break;
	case GCClipXOrigin:
	    pgcDst->clipOrg.x = pgcSrc->clipOrg.x;
	    cs_translateclip(gcDst,
			     pgcDst->clipOrg.x - pgcSrc->clipOrg.x, 0);
	    break;
	case GCClipYOrigin:
	    pgcDst->clipOrg.y = pgcSrc->clipOrg.y;
	    cs_translateclip(gcDst, 0,
			     pgcDst->clipOrg.y - pgcSrc->clipOrg.y);
	    break;
	case GCClipMask:
	    if (clipShape = cs_getclip(gcSrc)) {
		cs_translate_shape(clipShape,
				   pgcDst->clipOrg.x -
				   pgcSrc->clipOrg.x -
				   pgcSrc->lastBorderWidth,
				   pgcDst->clipOrg.y -
				   pgcSrc->clipOrg.y -
				   pgcSrc->lastBorderWidth);
		cs_setclip(gcDst, clipShape);
		cs_destroyshape(clipShape);
	    } else
		cs_setclip(gcDst, (SHAPE) NULL);
	    pgcDst->lastBorderWidth = 0;
	    pgcDst->clientClipType = pgcSrc->clientClipType;
	    break;
	case GCDashOffset:
	    cs_setdashoffset(gcDst, cs_currentdashoffset(gcSrc));
	    break;

	case GCDashList:
	    if (cs_isdefaultdash(gcSrc)) {
	      cs_setdefaultdash(gcDst);
	    }
	    else {
		register int patternLength = cs_currentdashlength(gcSrc);

		if (patternLength == 0)
		    cs_setdashpattern(gcDst, (float *) 0, 0,
							CS_PATSPACE_DEVICE);
		else {
		    register float *pattern =
		    (float *) ALLOCATE_LOCAL(patternLength * sizeof(float));

		    cs_currentdashpattern(gcSrc, pattern);
		    cs_setdashpattern(gcDst, pattern, patternLength,
							CS_PATSPACE_DEVICE);
		    DEALLOCATE_LOCAL((char *) pattern);
		}
	    }
	    break;
	case GCArcMode:
	    pgcDst->arcMode = pgcSrc->arcMode;
	    break;
	default:
	    clientErrorValue = maskQ;
	    error = BadValue;
	    break;
	}
    }
    /* update the fill raster */
    switch (cs_currentfillstyle(gcDst)) {
    default:
    case FillSolid:
	break;
    case FillTiled:
	if(pgcDst->tileIsPixel) {
	    if (!CreateDefaultTile(pgcDst)) {
		cs_setfillstyle(gcDst, CTX_FILL_SOLID);
		error = BadAlloc;
		break;
	    }
	}
	cs_setfillcanvas(gcDst, pgcDst->tile.pixmap);
	break;
    case FillStippled:
    case FillOpaqueStippled:
	cs_setfillcanvas(gcDst, pgcDst->stipple);
	break;
    }

    if (pgcSrc->gcext) {
	pQ = pgcSrc->gcext->pNextGCInterest;
	pQInit = (GCInterestPtr) & pgcSrc->gcext->pNextGCInterest;
	do {
	    if (pQ->CopyGCSource)
		(*pQ->CopyGCSource) (pgcSrc, pQ, maskQ, pgcDst);
	    pQ = pQ->pNextGCInterest;
	}
	while (pQ != pQInit);
    }
    if (pgcDst->gcext) {
	pQ = pgcDst->gcext->pNextGCInterest;
	pQInit = (GCInterestPtr) & pgcDst->gcext->pNextGCInterest;
	do {
	    if (pQ->CopyGCDest)
		(*pQ->CopyGCDest) (pgcDst, pQ, maskQ, pgcSrc);
	    pQ = pQ->pNextGCInterest;
	}
	while (pQ != pQInit);
    }
    return error;
}

/* CreateScratchGC(pScreen, depth)
    like CreateGC, but doesn't do the default tile or stipple,
since we can't create them without already having a GC.  any code
using the tile or stipple has to set them explicitly anyway,
since the state of the scratch gc is unknown.  This is OK
because ChangeGC() has to be able to deal with NULL tiles and
stipples anyway (in case the CreateGC() call has provided a
value for them -- we can't set the default tile until the
client-supplied attributes are installed, since the fgPixel
is what fills the default tile.  (maybe this comment should
go with CreateGC() or ChangeGC().)
*/

/* MERGE notes
 *
 * this is needed both for extensions and for the merged server.
 *
 * i use it for X ops that need no GC, but who's CScript counterparts do.
 */

REF
CreateScratchGC(pScreen, depth)
    SCREENINFO     pScreen;
    int         depth;
{
    register GCPtr pGC;
    REF         gc;
    extern REF  defaultFont;
    COLOR       color;
    CONTEXT     ctx;

    gc = pnew(current_pool, x_gc_type, 0);
    if (is_ref_zero(gc))
	return (NULLREF);
    pGC = (GCPtr) entity_addr(gc);

/* REMIND -- need these for a while so we can set the matrix for a canvas */

    cs_xnewcontext(gc);

    ctx = gc_get_context((GRAPHICS_CONTEXT) pGC);

    pGC->pScreen = pScreen;

    pGC->depth = depth;

    pGC->serialNumber = 0;

    Set_Context(ctx, CTX_COLOR, Color_Index(&color, 0));
    Set_Context(ctx, CTX_BACK_COLOR, Color_Index(&color, 1));
    pGC->arcMode = ArcPieSlice;
    cs_setfont(gc, defaultFont);
    cs_setfillrule(gc, CTX_FILL_EVENODD);
    pGC->tileIsPixel = TRUE;
    pGC->tile.pixel = 0;
    pGC->stipple = NULLREF;
    pGC->patOrg.x = 0;
    pGC->patOrg.y = 0;
    pGC->graphicsExposures = TRUE;
    pGC->clipOrg.x = 0;
    pGC->clipOrg.y = 0;
    pGC->clientClipType = CT_NONE;
    pGC->lastBorderWidth = 0;

    cs_setdefaultdash(gc);

    pGC->stateChanges = (1 << GCLastBit + 1) - 1;

    if (!xcsCreateGC(gc)) {
	decref(gc);
	gc = NULLREF;
    }
    return (gc);
}

FreeGCperDepth(screenNum)
    int         screenNum;
{
    register int i;
    register REF *sGC;

    register SCREENINFO pScreen;

    pScreen = cs_get_screen_from_myNum(screenNum);
    sGC = pScreen->GCperDepth;

    for (i = 0; i <= pScreen->numDepths; i++) {
	decref(sGC[i]);
    }
    pScreen->rgf = ~0L;
}

void
CreateGCperDepthArray(screenNum)
    int         screenNum;
{
    register int 	i;
    DEPTH 		pDepth;
    register REF	*sGC;
    REF			ref;
    register SCREENINFO 	pScreen;

    /*
     * This is as good a place as any to create the
     * default dash pattern
    */
    if (!cs_createdefaultdash()) {
      osi_server_shutdown(SHUTDOWN_FATAL,"couldn't create defaultdash pattern",
					 "gc.c:CreateGCperDepthArray()");
    }
    pScreen = cs_get_screen_from_myNum(screenNum);
    pScreen->rgf = 0;
    sGC = pScreen->GCperDepth;
    /* do depth 1 seperately because it's not included in list */
    ref = CreateScratchGC(pScreen, 1);
    if (is_ref_zero(ref)) {
      osi_server_shutdown(SHUTDOWN_FATAL,"failed to create depth 1 scratch GCs",
					"gc.c:CreateGCperDepthArray()");
    }
    sGC[0] = ref;
    ((GCPtr) (entity_addr(ref)))->graphicsExposures = FALSE;

    pDepth = pScreen->allowedDepths;
    for (i = 0; i < pScreen->numDepths; i++, pDepth++) {
	ref = CreateScratchGC(pScreen, cs_depth_depth(pDepth));
	if (is_ref_zero(ref)) {
	    for (; i >=0; i--)
	        decref(sGC[i]);
	    osi_server_shutdown(SHUTDOWN_FATAL, "failed to create scratch GCs",
					"gc.c:CreateGCperDepthArray()");
	}
	sGC[i + 1] = ref;
	((GCPtr) (entity_addr(ref)))->graphicsExposures = FALSE;
    }
    return;
}

void
CreateDefaultStipple(screenNum)
    int         screenNum;
{
    XID 	tmpval[3];
    xRectangle 	rect;
    short 	w, h;
    REF 	gcScratch;
    REF Stipple;
    register SCREENINFO 	pScreen;

    pScreen = cs_get_screen_from_myNum(screenNum);

    w = 32;
    h = 32;

    pScreen->PixmapPerDepth[0]=Stipple=xcs_createpixmap(pScreen, w, h, 1, 1);
    gcScratch = GetScratchGC(1, pScreen);

    if (is_ref_zero(Stipple) || is_ref_zero(gcScratch)) {
	if (!is_ref_zero(Stipple))
	    decref(Stipple);
	if (!is_ref_zero(gcScratch))
	    decref(gcScratch);
	osi_server_shutdown(SHUTDOWN_FATAL, "failed to create default stipple",
					"gc.c:CreateDefaultStipple()");
    }

    /* fill stipple with 1 */
    tmpval[0] = GXcopy;
    tmpval[1] = 1;
    tmpval[2] = FillSolid;
    (void) ChangeGC(gcScratch, GCFunction | GCForeground | GCFillStyle,
		    (CARD32 *) tmpval);
    rect.x = 0;
    rect.y = 0;
    rect.width = w;
    rect.height = h;
    xcs_polyrectangle(pScreen->PixmapPerDepth[0], gcScratch,
		      1, &rect, xTrue);
    FreeScratchGC(gcScratch);
}

void
FreeDefaultStipple(screenNum)
    int         screenNum;
{
    SCREENINFO pScreen;

    pScreen = cs_get_screen_from_myNum(screenNum);
    decref(pScreen->PixmapPerDepth[0]);
    return;
}

int
SetDashes(gc, offset, ndash, pdash)
    REF         gc;
    unsigned    offset;
    register unsigned ndash;
    register unsigned char *pdash;
{
    register GCPtr pGC;
    register long i;
    register unsigned char *p, *indash;
    GCInterestPtr pQ, pQInit;
    BITS32      maskQ = 0;
    register float *arr, *parr;
    register unsigned n;

    pGC = (GCPtr) (entity_addr(gc));

    i = ndash;
    p = pdash;
    while (i--) {
	if (!*p++) {
	    /* dash segment must be > 0 */
	    clientErrorValue = 0;
	    return BadValue;
	}
    }

    n = (ndash & 1) ? ndash * 2 : ndash;
    parr = arr = (float *) ALLOCATE_LOCAL(n * sizeof(float));
    if (!arr)
	return BadAlloc;

    pGC->serialNumber |= GC_CHANGE_SERIAL_BIT;
    if (offset != (unsigned)cs_currentdashoffset(gc)) {
	pGC->stateChanges |= GCDashOffset;
	maskQ |= GCDashOffset;
    }

    if (ndash & 1) {
	indash = pdash;
	i = ndash;
	while (i--)
	    *arr++ = *indash++;
    }
    while (ndash--)
      *arr++ = *pdash++;
    cs_setdashpattern(gc, parr, n, CS_PATSPACE_DEVICE);
    cs_setdashoffset(gc, (double) offset);
    DEALLOCATE_LOCAL(parr);

    pGC->stateChanges |= GCDashList;
    maskQ |= GCDashList;

    if (pGC->gcext) {
	pQ = pGC->gcext->pNextGCInterest;
	pQInit = (GCInterestPtr) & pGC->gcext->pNextGCInterest;
	do {
	    if (pQ->ChangeInterestMask & maskQ)
		(*pQ->ChangeGC) (pGC, pQ, maskQ);
	    pQ = pQ->pNextGCInterest;
	} while (pQ != pQInit);
    }

    return Success;
}


int
SetClipRects(gc, xOrigin, yOrigin, nrects, prects, ordering)
    REF         gc;
    int         xOrigin,
                yOrigin;
    int         nrects;
    xRectangle *prects;
    int         ordering;
{
    SHAPE       clipShape;
    GCPtr       pGC;

#ifdef notdef
/*
 * REMIND -- we don't use the sorting info at all, and the Protocol says
 * that we don't have to give an error if we don't use the info.
 * We'll leave this code here in case someday Shapes can take advantage of
 * the sorting hint.
 */
    if (ordering != Unsorted) {
    register xRectangle *prectP,
               *prectN;
    register int i;

    switch (ordering) {
    case YSorted:
	if (nrects > 1) {
	    for (i = 1, prectP = prects, prectN = prects + 1;
		    i < nrects;
		    i++, prectP++, prectN++)
		if (prectN->y < prectP->y)
		    return (BadMatch);
	}
	break;
    case YXSorted:
	if (nrects > 1) {
	    for (i = 1, prectP = prects, prectN = prects + 1;
		    i < nrects;
		    i++, prectP++, prectN++)
		if ((prectN->y < prectP->y) ||
			((prectN->y == prectP->y) &&
			 (prectN->x < prectP->x)))
		    return (BadMatch);
	}
	break;
    case YXBanded:
	if (nrects > 1) {
	    for (i = 1, prectP = prects, prectN = prects + 1;
		    i < nrects;
		    i++, prectP++, prectN++)
		if ((prectN->y < prectP->y) ||
			((prectN->y == prectP->y) &&
			 ((prectN->x < prectP->x) ||
			  (prectN->height != prectP->height))))
		    return (BadMatch);
	}
	break;
    }
#endif

    pGC = (GCPtr) (entity_addr(gc));

    pGC->serialNumber |= GC_CHANGE_SERIAL_BIT;
    pGC->stateChanges |= GCClipXOrigin;
    pGC->stateChanges |= GCClipYOrigin;

    pGC->clipOrg.x = xOrigin;
    pGC->clipOrg.y = yOrigin;

    if (!(clipShape = xcs_rectstoshape(prects, nrects, ordering)))
	return BadAlloc;
    if (pGC->clipOrg.x != 0 || pGC->clipOrg.y != 0)
	cs_translate_shape(clipShape, pGC->clipOrg.x, pGC->clipOrg.y);
    cs_setclip(gc, clipShape);
    cs_destroyshape(clipShape);
    pGC->lastBorderWidth = 0;
    pGC->clientClipType = CT_REGION;

    if (pGC->gcext) {
	GCInterestPtr pQ, pQInit;

	pQ = pGC->gcext->pNextGCInterest;
	pQInit = (GCInterestPtr) & pGC->gcext->pNextGCInterest;
	do {
	    if (pQ->ChangeInterestMask 
		& (GCClipXOrigin | GCClipYOrigin | GCClipMask))
		(*pQ->ChangeGC) (pGC, pQ,
		  (GCClipXOrigin | GCClipYOrigin | GCClipMask));
	    pQ = pQ->pNextGCInterest;
	} while (pQ != pQInit);
    }
    return Success;
}


/*
 *  sets reasonable defaults
 *  if we can get a pre-allocated one, use it and mark it as used.
 *  if we can't, create one out of whole cloth (The Velveteen GC -- if
 *  you use it often enough it will become real.)
 */
REF
GetScratchGC(depth, pScreen)
    register int depth;
    register SCREENINFO pScreen;
{
    register int i;
    REF         gc,
               *sGC;
    register GCPtr pGC;
    COLOR       color;
    CONTEXT     ctx;

    sGC = pScreen->GCperDepth;
    for (i = 0; i <= pScreen->numDepths; i++) {
	assert(!is_ref_zero(sGC[i])); /* Was the GCperDepthArray created */
	if ((((GCPtr) (entity_addr(sGC[i])))->depth == depth) &&
		!(pScreen->rgf & (1L << (i + 1)))) {

	    pScreen->rgf |= (1L << (i + 1));

	    gc = sGC[i];
	    pGC = (GCPtr) (entity_addr(gc));
	    ctx = gc_get_context((GRAPHICS_CONTEXT) pGC);

	    cs_setrasteropcode(gc, CTX_ROP_DRAW);
	    cs_setplanemask(gc, (unsigned long) ~0);

	    pGC->serialNumber = 0;
	    pGC->stateChanges = (1 << GCLastBit + 1) - 1;

	    Set_Context(ctx, CTX_COLOR, Color_Index(&color, 0));
	    Set_Context(ctx, CTX_BACK_COLOR, Color_Index(&color, 1));
	    cs_setlinewidth(gc, (double) 0.0);
	    cs_setlinestyle(gc, CTX_LINE_SOLID);
	    cs_setlinecap(gc, cs_buttcap);
	    cs_setlinejoin(gc, cs_miterjoin);
	    cs_setfillstyle(gc, CTX_FILL_SOLID);
	    cs_setfillrule(gc, CTX_FILL_EVENODD);
	    pGC->arcMode = ArcChord;
	    pGC->patOrg.x = 0;
	    pGC->patOrg.y = 0;
	    cs_setfillorigin(gc, 0, 0);
	    cs_dontpaintthrough(gc);
	    pGC->graphicsExposures = FALSE;

	    pGC->clipOrg.x = 0;
	    pGC->clipOrg.y = 0;
	    pGC->lastBorderWidth = 0;
	    pGC->clientClipType = CT_NONE;
	    cs_setclip(gc, (SHAPE)NULL);
	    /* make sure paintinner is on */
	    gc_set_paintouter((GRAPHICS_CONTEXT) entity_addr(gc), 0);
	    cs_newpath(gc);

	    return gc;
	}
    }
    /* if we make it this far, need to roll our own */
    gc = CreateScratchGC(pScreen, depth);
    if (!is_ref_zero(gc)) {
	register GCPtr pGC;

	pGC = (GCPtr) (entity_addr(gc));
	pGC->graphicsExposures = FALSE;
    }
    return gc;
}

/*
 * if the gc to free is in the table of pre-existing ones, mark it as available.
 * if not, free it for real
 */
void
FreeScratchGC(gc)
    REF         gc;
{
    register SCREENINFO 	pScreen;
    register int i;
    register REF *sGC;
    register GCPtr pGC;

    pGC = (GCPtr) (entity_addr(gc));
    pScreen = pGC->pScreen;

    sGC = pScreen->GCperDepth;
    for (i = 0; i <= pScreen->numDepths; i++) {
	if (equal_ref(sGC[i], gc)) {
	    pScreen->rgf &= ~(1L << (i + 1));
	    /* NOTE -- X gc's have no canvas refs to remove */
	    gc_set_canvas((GRAPHICS_CONTEXT) (entity_addr(gc)), NULLREF);
	    return;
	}
    }
    decref(gc);
    return;
}
