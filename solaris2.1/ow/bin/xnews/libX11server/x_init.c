#ident "@(#)x_init.c	24.3 91/07/06 LIBX11SERVER SMI"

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

#include <X11server/gcstruct.h>
#include <X11/X.h>
#include <nucleus/inputdist.h>
#include <X11server/input.h>

int noop_proc();

/* 
 * NOTE:
 *
 * X GC's do not have a counted reference to their canvas.
 *
 * this is to prevent refcount problems when an X window is
 * destroyed.  without it, the window could survive too long
 * because of a GC pointing to it.
 *
 * this is reflected in xcs_setcanvas() in xcsProcs.c, and
 * cs_xsetcanvas()
 */

/*
 * Destroy an X graphics context.
 */
void
destroy_x_gc_type(ref)
REF	ref;
{
    register GCPtr	pGC;
    register GCInterestPtr pQ, pQInit, pQnext;

    pGC = (GCPtr)(entity_addr(ref));

    if (! pGC->tileIsPixel) {
	assert(!is_ref_zero(pGC->tile));
	decref(pGC->tile.pixmap);
    }
    if (!is_ref_zero(pGC->stipple))
	decref(pGC->stipple);

    if (pGC->gcext)	{
	pQ = pGC->gcext->pNextGCInterest;
	pQInit = (GCInterestPtr) &pGC->gcext->pNextGCInterest;
	do {
            pQnext = pQ->pNextGCInterest;
	    if(pQ->DestroyGC)
	        (*pQ->DestroyGC) (pGC, pQ);
	    pfree(pQ);
	    pQ = pQnext;
	} while(pQ != pQInit);
    }

    /* Clean up the cscript parts */
    if (cs_current_context(ref))
	Destroy_Context(cs_current_context(ref));

    if (!is_ref_zero(cs_currentfont(ref)))
	decref(cs_currentfont(ref));

    if (!is_ref_zero(cs_currenttransfers(ref)))
	decref(cs_currenttransfers(ref));

    if (!is_ref_zero(cs_currenthalftone(ref)))
	decref(cs_currenthalftone(ref));

    pfree((char *)pGC);
    return;
}

void
destroy_x_interest_type(ref)
    REF ref;
{
    XInterest *xin;

    xin = (XInterest *) entity_addr(ref);
    pfree(xin);
    return;
}

initialize_0_x()
{
    /*
     * Build the X11 specific types
     */
    register_type(x_gc_type, "X gc", sizeof(GC),
		NO_POOL, noop_proc, destroy_x_gc_type, noop_proc);
    register_type(x_interest_type, "X interest", sizeof(XInterest),
		CREATE_TYPE_POOL, noop_proc, destroy_x_interest_type, noop_proc);
}
