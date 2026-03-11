#ident "@(#)gsave.c	24.8 91/08/20 LIBCSCRIPT SMI"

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
 * Context copying, gsave and grestore.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"
#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>

REF         cv_grestore();
REF         cs_create_copy_of_context();

REF         cs_gsave();
REF         cs_grestoreall();
void        cs_copy_context();
void        cs_kill_context();


/*
 * cs_copy_context()
 */
void
cs_copy_context(gcSrcref, gcDstref)
    REF         gcSrcref;
    REF         gcDstref;
{
    register GRAPHICS_CONTEXT gcSrc;
    register GRAPHICS_CONTEXT gcDst;
    register GRAPHICS_CONTEXT gsaveDst;
    register GRAPHICS_CONTEXT saved;
    void        copy_only_context();

    gcSrc = (GRAPHICS_CONTEXT) (entity_addr(gcSrcref));
    gcDst = (GRAPHICS_CONTEXT) (entity_addr(gcDstref));

    copy_only_context(gcDst, gcSrc);

    /* Copy the gsave/grestore stack.  Walk through the source gsave */
    /* stack, making a copy context by context. */

    gsaveDst = gcDst;

    for (saved = gc_get_gsaved(gcSrc); saved != NULL;
	    saved = gc_get_gsaved(saved)) {
	REF         new;

	new = cs_create_copy_of_context(saved);

	errorif(is_ref_zero(new));
	gc_set_gsaved(gsaveDst, (GRAPHICS_CONTEXT) (entity_addr(new)));
	gsaveDst = (GRAPHICS_CONTEXT) (entity_addr(new));
    }

    gc_set_gsaved(gsaveDst, NULL);
    return;
}

/*
 * cs_create_copy_of_context -
 * REMIND - We can probably do better than this.
 */
REF
cs_create_copy_of_context(gc)
    register GRAPHICS_CONTEXT gc;
{
    REF         newGC;
    extern REF  cv_newcontext();
    void        copy_only_context();

    newGC = cv_newcontext(pnew(NO_POOL, cs_gc_type, 0), NULLREF);
    copy_only_context((GRAPHICS_CONTEXT) (entity_addr(newGC)), gc);
    return newGC;
}

/*
 * cs_gsave (gc)
 *
 */
REF
cs_gsave(gcref)
    REF         gcref;
{
    register GRAPHICS_CONTEXT new_gc,
                gc;
    register CONTEXT copy;
    REF         tmp;
    register RASTER raster;

    /* Allocate a new GRAPHICS_CONTEXT. */

    tmp = pnew(NO_POOL, cs_gc_type, 0);
    new_gc = (GRAPHICS_CONTEXT) (entity_addr(tmp));
    errorif(new_gc == 0);

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));

    /* Incref all the referenced objects we'll be copying. */

    if (!is_ref_zero(gc_get_canvas(gc)))
	incref(gc_get_canvas(gc));
    if (!is_ref_zero(gc_get_font(gc)))
	incref(gc_get_font(gc));
    if (!is_ref_zero(gc_get_transfers(gc)))
	incref(gc_get_transfers(gc));
    if (!is_ref_zero(gc_get_halftone(gc)))
	incref(gc_get_halftone(gc));

    /* Copy the world. */

    *new_gc = *gc;
    new_gc->refcount = 1;	/* Probably not necessary. */

    /* Null out the CTX header so the ref count is OK */
    memset(gc_get_context_hdr(new_gc), 0, sizeof(struct obj_hdr));
    raster = Get_Context(gc_get_context(gc), CTX_RASTER);
    Static_Context(gc_get_context(new_gc), CTX_GENERIC, raster);
    copy = Copy_Context(gc_get_context(gc), gc_get_context(new_gc));
    errorif(copy == 0);

    /* If the currentpath is a SHAPE object, copy it. */

    if (gc_get_pathisshape(gc))
	Use_Obj(gc_get_pathshape(new_gc));

    /* Make the new GRAPHICS_CONTEXT point to the old one. */

    gc_set_gsaved(new_gc, gc);

    /* Return the new gc. */

    assign_ref(gcref, (ENTITY *) new_gc);
    return (gcref);
}

/*
 * cv_grestore (gc)
 *
 *	Restore any saved graphics state of `gc'.
 */
REF
cv_grestore(gc)
    register GRAPHICS_CONTEXT gc;
{
    REF         saved;
    register GRAPHICS_CONTEXT tmpgc = gc_get_gsaved(gc);


    assert(tmpgc != 0);
    assign_ref(saved, (ENTITY *) (tmpgc));

    /* Blow this context away. */

    cv_kill_only_context(gc);

    /* Return the saved context */

    return saved;
}

/*
 * cs_grestoreall()
 *
 * REMIND: This can be fixed to be a bit smarter.
 */

REF
cs_grestoreall(gc)
    REF         gc;
{
    register GRAPHICS_CONTEXT realgc;

    realgc = (GRAPHICS_CONTEXT) (entity_addr(gc));
    while (gc_get_gsaved(realgc)) {
	gc = cv_grestore(realgc);
	realgc = (GRAPHICS_CONTEXT) (entity_addr(gc));
    }

    return gc;
}


/*
 * Copy the gcSrc into gcDst, but don't copy the gsave/grestore stack.
 */

static void
copy_only_context(gcDst, gcSrc)
    register GRAPHICS_CONTEXT gcDst;
    register GRAPHICS_CONTEXT gcSrc;
{
    register CONTEXT ctxDst = gc_get_context(gcDst);
    register CONTEXT ctxSrc = gc_get_context(gcSrc);
    register unsigned oldrefcount;
    /* NOTE: It's OK to alloc this on the stack, as we don't use it as an
     object handle to Shapes. It's only used as a temp store. */
    Static_Obj(tmpctx, struct class_CTX);	/* temporary CTX store */

    /* Incref/decref the referenced objects.  */

    if (!is_ref_zero(gc_get_canvas(gcSrc)))
	incref(gc_get_canvas(gcSrc));
    if (!is_ref_zero(gc_get_canvas(gcDst)))
	decref(gc_get_canvas(gcDst));

    if (!is_ref_zero(gc_get_font(gcSrc)))
	incref(gc_get_font(gcSrc));
    if (!is_ref_zero(gc_get_font(gcDst)))
	decref(gc_get_font(gcDst));

    if (!is_ref_zero(gc_get_transfers(gcSrc)))
	incref(gc_get_transfers(gcSrc));
    if (!is_ref_zero(gc_get_transfers(gcDst)))
	decref(gc_get_transfers(gcDst));

    if (!is_ref_zero(gc_get_halftone(gcSrc)))
	incref(gc_get_halftone(gcSrc));
    if (!is_ref_zero(gc_get_halftone(gcDst)))
	decref(gc_get_halftone(gcDst));

    if (gc_get_pathisshape(gcSrc))
	Use_Obj(gc_get_pathshape(gcSrc));
    if (gc_get_pathisshape(gcDst))
	Destroy_Obj(gc_get_pathshape(gcDst));

    /* Copy the world.  Careful with refcounts. */

    oldrefcount = gcDst->refcount;
    /* Make a copy of the (static) CONTEXT object, before it's clobbered */
    tmpctx = *gc_get_context(gcDst);
    tmpctx_hdr = *gc_get_context_hdr(gcDst);

    *gcDst = *gcSrc;
    gcDst->refcount = oldrefcount;

    *gc_get_context(gcDst) = tmpctx;
    *gc_get_context_hdr(gcDst) = tmpctx_hdr;

    /* Copy the shapes context. */

    Copy_Context(ctxSrc, ctxDst);

    gc_set_gsaved(gcDst, 0);
    return;
}
