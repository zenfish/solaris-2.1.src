#ifndef lint
static char sccsid[] = "@(#)mfbclip.c 24.1 90/08/06";
#endif

/*-
	mfbclip.c - Convert an X11 bitmap clip mask to a NeWS path.

Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved
*/

#include <server/server.h>
#include <portable/portable.h>

#include <palloc/palloc.h>
#include <cscript/cscript.h>
#include <X11/X.h>
#include <X11server/miscstruct.h>
#include <X11server/pixmapstr.h>
#include <X11server/regionstr.h>
#include <X11server/gc.h>
#include "maskbits.h"

void
initialize_mfb()
{
	/* just for the linker... */
}


/* 
 * mfbPixmapToRegion - Convert bitmap clip mask into clipping region. 
 * First, goes through each line and makes boxes by noting the transitions
 * from 0 to 1 and 1 to 0.
 * Then it coalesces the current line with the previous if they have boxes
 * at the same X coordinates.  We have to keep indices to rectangles rather 
 * than pointers because everything may move if we Xrealloc when adding a
 * rectangle.
 * Arg is a REF that references a cscript orphan canvas.
 */
RegionPtr
mfbPixmapToRegion(pPix)
    REF	pPix;
{
    RegionPtr	pReg;
    register unsigned	*pw, *init_pw, w;
    register int	ib;
    int			width, h, base, rx1, crects;
    unsigned int	*pwLineStart;
    int			irectPrevStart, irectLineStart;
    register BoxPtr	prectO, prectN;
    BoxPtr		FirstRect, rects, prectLineStart;
    Bool		fInBox, fSame;

/* XXX
 * assume pixmap has depth 1 - it should have been caught earlier
 * if not
 */

    if((pReg = miRegionCreate((BoxPtr)NULL, 1)) == NullRegion)
	return NullRegion;
    rects = (BoxPtr) palloc(current_pool, sizeof(BoxRec));
    FirstRect = rects;
    width = cs_width(pPix);

    /* allocate sufficent space for the bits */
    pw = init_pw = (unsigned int *) 
	palloc(current_pool, cs_height(pPix)*((cs_width(pPix) + 31) / 32) * 
			   sizeof (unsigned int));
    /* read the image */
    cs_read_from_canvas(pPix, RAS_DEPTH_1 | RAS_ALIGN_32, (char *)pw, ~0);
    irectPrevStart = -1;
    for(h = 0; h < cs_height(pPix); h++)
    {

	irectLineStart = rects - FirstRect;
	pwLineStart = pw;
	/* If the Screen left most bit of the word is set, we're starting in
	 * a box */
	if(*pw & mask[0])
	{
	    fInBox = TRUE;
	    rx1 = 0;
	}
	else
	    fInBox = FALSE;
	/* Process all words which are fully in the pixmap */
	while(pw  < (pwLineStart + width/32))
	{
	    base = (pw - pwLineStart) * 32;
	    w = *pw++;
	    for(ib = 0; ib < 32; ib++)
	    {
	        /* If the Screen left most bit of the word is set, we're
		 * starting a box */
		if(w & mask[0])
		{
		    if(!fInBox)
		    {
			rx1 = base + ib;
			/* start new box */
			fInBox = TRUE;
		    }
		}
		else
		{
		    if(fInBox)
		    {
			/* end box */
			MEMCHECK(pReg, rects, FirstRect);
			ADDRECT(pReg, rects, rx1, h, base + ib, h + 1);
			fInBox = FALSE;
		    }
		}
		/* Shift the word VISUALLY left one. */
		w = SCRLEFT(w, 1);
	    }
	}
	if(width & 0x1F)
	{
	    /* Process final partial word on line */
	    base = (pw - pwLineStart) * 32;
	    w = *pw++;
	    for(ib = 0; ib < width &0x1F; ib++)
	    {
	        /* If the Screen left most bit of the word is set, we're
		 * starting a box */
		if(w & mask[0])
		{
		    if(!fInBox)
		    {
			rx1 = base + ib;
			/* start new box */
			fInBox = TRUE;
		    }
		}
		else
		{
		    if(fInBox)
		    {
			/* end box */
			MEMCHECK(pReg, rects, FirstRect);
			ADDRECT(pReg, rects, rx1, h, base + ib, h + 1);
			fInBox = FALSE;
		    }
		}
		/* Shift the word VISUALLY left one. */
		w = SCRLEFT(w, 1);
	    }
	}
	/* If scanline ended with last bit set, end the box */
	if(fInBox)
	{
	    MEMCHECK(pReg, rects, FirstRect);
	    ADDRECT(pReg, rects, rx1, h, base + ib, h + 1);
	}
	/* if all rectangles on this line have the same x-coords as
	 * those on the previous line, then add 1 to all the previous  y2s and 
	 * throw away all the rectangles from this line 
	 */
	fSame = FALSE;
	if(irectPrevStart != -1)
	{
	    crects = irectLineStart - irectPrevStart;
	    if(crects == ((rects - FirstRect) - irectLineStart))
	    {
	        prectO = FirstRect + irectPrevStart;
	        prectN = prectLineStart = FirstRect + irectLineStart;
		fSame = TRUE;
	        while(prectO < prectLineStart)
		{
		    if((prectO->x1 != prectN->x1) || (prectO->x2 != prectN->x2))
		    {
			  fSame = FALSE;
			  break;
		    }
		    prectO++;
		    prectN++;
		}
		if (fSame)
		{
		    prectO = FirstRect + irectPrevStart;
		    while(prectO < prectLineStart)
		    {
			prectO->y2 += 1;
			prectO++;
		    }
		    rects -= crects;
		    pReg->numRects -= crects;
		}
	    }
	}
	if(!fSame)
	    irectPrevStart = irectLineStart;
    }
    if(pReg->numRects)
    {
	pfree((char *)pReg->rects);
	pReg->size = pReg->numRects;
	pReg->rects = FirstRect;
    }
    else
    {
	pfree((char *) FirstRect);
	pfree((char *) pReg);
	pReg = NullRegion;
    }

    pfree(init_pw);

    return(pReg);
}

