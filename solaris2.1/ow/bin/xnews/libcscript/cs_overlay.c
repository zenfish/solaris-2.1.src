#ident "@(#)cs_overlay.c	24.9 92/01/27 LIBCSCRIPT SMI"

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
 * overlay canvas display list management.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cscript.h>
#include <cscript/cs_canvas.h>
#include <cscript/cs_context.h>
#include "cv_common.h"
#include <graphics/shapes.h>

int         cv_overlay_state; /* public: used to check before procedure call */

/* Global list of active overlays */
typedef struct ov {
    struct ov  *next;
    struct ov  *prev;
    REF         overlay;
}           Overlay;

static Overlay *cv_active_overlays;
static GRAPHICS_CONTEXT cv_overlay_gc;
static CONTEXT cv_overlay_ctx;

void        cv_init_overlay();
void        cv_renderoverlay();

void
cv_putupoverlays()
{
    register Overlay *op = cv_active_overlays;
    while (op) {
	register RCANVAS cv = rcanvas_of(op->overlay);
	if (canvas_get_overlaydata(cv))
	    cv_renderoverlay(op->overlay);
	op = op->next;
    }
    cv_overlay_state = OVERLAYS_ARE_UP;
}

void
cv_takedownoverlays()
{
    register Overlay *op = cv_active_overlays;
    while (op) {
	register RCANVAS cv = rcanvas_of(op->overlay);
	if (canvas_get_overlaydata(cv))
	    cv_renderoverlay(op->overlay);
	op = op->next;
    }
    cv_overlay_state = OVERLAYS_ARE_DOWN;
}

void
cv_add_overlay_to_active_list(cv)
    RCANVAS     cv;
{
    register Overlay *op;

    assert(canvas_get_overlay(cv) != 0);

    op = (Overlay *) palloc(NO_POOL, sizeof(Overlay));
    assign_ref(op->overlay, (ENTITY *) cv);
    op->prev = 0;
    op->next = cv_active_overlays;
    cv_active_overlays = op;
    if (op->next)
	op->next->prev = op;
}

void
cv_delete_overlay_from_active_list(cv)
    RCANVAS     cv;
{
    register Overlay *op = cv_active_overlays;

    assert(canvas_get_overlay(cv) != 0);

    /* Find cv in active overlay list */
    while (op) {
	if (rcanvas_of(op->overlay) == cv)
	    break;
	op = op->next;
    }
    assert(rcanvas_of(op->overlay) == cv);

    /* Re-weave the list around the soon-to-be-gone cv. */
    if (op->prev != (Overlay *) 0)
	op->prev->next = op->next;
    else
	cv_active_overlays = op->next;
    if (op->next)
	op->next->prev = op->prev;

    /* De-allocate cv's record */
    pfree(op);
}

/*
 * cs_create_overlay(parent) -
 *	 Point the overlay to the parent.
 *	 Return REF that references the new overlay
 */
REF
cs_create_overlay(parentref)
    REF         parentref;
{
    int         width,
                height;
    REF         cvref;
    register RCANVAS cv,
                parent;

    assert(!is_ref_zero(parentref));

    parent = rcanvas_of(parentref);

    /*
     * Only allow one overlay per canvas.
     */
    cvref = canvas_get_hasoverlay(parent);

    if (!is_ref_zero(cvref)) {
	incref(cvref);
	return (cvref);
    }
    /* By definition, overlays have the width and height of their parent */

    width = canvas_get_width(parent);
    height = canvas_get_height(parent);

    cvref = pnew(NO_POOL, xn_canvas_type, 0);
    cv = rcanvas_of(cvref);
    cv_init_canvas(cv, parent, width, height, 0, 0);

    /* set the canvas depth to parent depth */
    cv->depth      = parent->depth;
    cv->visDepth   = parent->visDepth;

    /* set cv's visual and colormap */
    cv->colormap = NULL;
    if (!cv_inherit_visual(cv, parent, 0)) {
	decref(cvref);
	return NULLREF;
    }

    xnewscopy(canvas_get_transform(cv),
	   canvas_get_transform(parent), sizeof(RMATRIX));

    cv_init_overlay(cv, parent);

    return cvref;
}


void
cv_init_overlay(cv, parent)
    register RCANVAS cv,
                parent;
{
    REF         cvref;
    REF         tmp,
                r_tmp;

    assign_ref(cvref, (ENTITY *) cv);

    canvas_set_overlay(cv, 1);
    canvas_set_overlaydata(cv, 0);
    canvas_set_mapped(cv, 1);	/* to make cv_figure_visible_part happy */
    canvas_set_transparent(cv, 1);

    /*
     * Make the cv->parent point to parent.  This will do the right thing for
     * visible path calculations, but overlays will be ignored in damage
     * calculations.  They are very invisible.  Overlays cannot be moved (but
     * their parents can).
     */

    assign_ref(cv->parent, (ENTITY *) parent);
    canvas_set_hasoverlay(parent, cvref);
    incref(cv->parent);
    cv_set_pos(cv, 0, 0);

    cv_add_overlay_to_active_list(cv);
    if (cv_overlay_state == OVERLAYS_ARE_NULL)
	cv_overlay_state = OVERLAYS_ARE_DOWN;

    /*
     * We need a gc to draw to the overlays. If it isn't here yet, create it
     * now.
     */
    if (cv_overlay_gc == (GRAPHICS_CONTEXT) 0) {
	COLOR       color;

	tmp = pnew(NO_POOL, cs_gc_type, 0);
	r_tmp = cv_newcontext(tmp, cvref);
	cv_overlay_gc = (GRAPHICS_CONTEXT)
	    entity_addr(r_tmp);
	cv_overlay_ctx = gc_get_context(cv_overlay_gc);
	/* Set Drawing mode to xor, pixel to "all planes". */
	Set_Context(cv_overlay_ctx, CTX_ROP, CTX_ROP_XOR);
	Set_Context(cv_overlay_ctx, CTX_SHADE, CTX_SHADE_HOLLOW);
	Set_Context(cv_overlay_ctx, CTX_LINE_SIZE, 0);
	    Set_Context(cv_overlay_ctx, CTX_COLOR, Color_Index(&color, ~0));
    }
}

/*
 * cv_drawtooverlay -
 *	Since overlays only apply to rooted canvases, this should
 *	never be called with a GC that references an orphan canvas.
 */
void
cv_drawtooverlay(gc)
    register GRAPHICS_CONTEXT gc;
{
    register CONTEXT ctx = gc_get_context(gc);
    register RCANVAS cv = rcanvas_of(gc_get_canvas(gc));
    register PATH curpath = Get_Context(ctx, CTX_PATH);
    register struct overlayDL *pDL;
#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
#endif

    assert(canvas_get_overlay(cv) != 0);

    /* create new record for display list */
    pDL = (struct overlayDL *) palloc(NO_POOL, sizeof(struct overlayDL));

    pDL->type = DLPATH;

    /* Copy current path into it. */
    pDL->pr.path = Copy_Path(curpath, Create_Path(PATH_GENERIC, 0));

    /* Link it into the display list for this overlay */
    pDL->next = canvas_get_overlaydata(cv);
#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist &&
        cs_isroot(cv->parent) &&
        (canvas_get_overlaydata(cv) == 0))
            sh_wg_lockall(canvas_get_screenpart(cv));
#endif
    canvas_set_overlaydata(cv, pDL);
}


/*
 * cv_showinoverlay -
 *	Since overlays only apply to rooted canvases, this should
 *	never be called with a GC that references an orphan canvas.
 */
void
cv_showinoverlay(gc, ri)
    register GRAPHICS_CONTEXT gc;
    register RENDERING_INFO *ri;
{
    register CONTEXT ctx = gc_get_context(gc);
    register RCANVAS cv = rcanvas_of(gc_get_canvas(gc));
    register struct overlayDL *pDL;
#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
#endif

    assert(canvas_get_overlay(cv) != 0);

    /* create new record for display list */
    pDL = (struct overlayDL *) palloc(NO_POOL, sizeof(struct overlayDL));

    pDL->type = DLTEXT;

    pDL->pr.text = (RENDERING_INFO *) palloc(NO_POOL, sizeof(RENDERING_INFO));
    xnewscopy(pDL->pr.text, ri, sizeof(RENDERING_INFO));
    pDL->pr.text->ri_glyph_refs = (GLYPH_REF *) palloc(NO_POOL,
					 ri->ri_nglyphs * sizeof(GLYPH_REF));
    xnewscopy(pDL->pr.text->ri_glyph_refs, ri->ri_glyph_refs,
	   ri->ri_nglyphs * sizeof(GLYPH_REF));

    /* Link it into the display list for this overlay */
    pDL->next = canvas_get_overlaydata(cv);
#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist &&
        cs_isroot(cv->parent) &&
        (canvas_get_overlaydata(cv) == 0))
            sh_wg_lockall(canvas_get_screenpart(cv));
#endif
    canvas_set_overlaydata(cv, pDL);
}


/*
 * cv_wipeoverlaydata(cv)
 * Free the display list for overlay canvas.
 */
void
cv_wipeoverlaydata(cv)
    register RCANVAS cv;
{
    register struct overlayDL *pDL,
               *pNext;
#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
#endif

    assert(canvas_get_overlay(cv) != 0);

    pDL = canvas_get_overlaydata(cv);
    while (pDL != 0) {
	assert(pDL->type == DLPATH || pDL->type == DLTEXT);
	if (pDL->type == DLPATH)
	    Destroy_Path(pDL->pr.path);
	else {
	    pfree(pDL->pr.text->ri_glyph_refs);
	    pfree(pDL->pr.text);
	}
	pNext = pDL->next;
	pfree(pDL);
	pDL = pNext;
    }
#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist &&
        cs_isroot(cv->parent) &&
        (canvas_get_overlaydata(cv) != 0))
            sh_wg_unlockall(canvas_get_screenpart(cv));
#endif
    canvas_set_overlaydata(cv, 0);
}

/*
 * cv_renderoverlay(cvref)
 * 	Draw cv's display list in XOR
 */
void
cv_renderoverlay(cvref)
    REF         cvref;
{
    extern SHAPE cv_figure_visible_part();
    register RASTER screenRaster;
    register struct overlayDL *pDL;
    register RCANVAS cv = rcanvas_of(cvref);

    screenRaster = canvas_get_screenpart(cv);
    pDL = canvas_get_overlaydata(cv);

    assert(canvas_get_overlay(cv) != 0);

    if (screenRaster && pDL && (rcanvas_of(cv->parent)->mapped)) {
	SHAPE	clip = cv_figure_visible_part(cv, 0, 0, (SHAPE) 0);
	SHAPE	rasclip = Create_Shape(SHAPE_GENERIC, 0);

	Copy_Shape(clip, rasclip,
		   canvas_get_screenposx(cv), canvas_get_screenposy(cv));
	Set_Raster(screenRaster, RAS_CLIP_AREA, rasclip);
	Set_Context(cv_overlay_ctx, CTX_RASTER, screenRaster);
	Set_Context(cv_overlay_ctx, CTX_CLIP_AREA, clip);
	while (pDL) {
	    assert(pDL->type == DLPATH || pDL->type == DLTEXT);
	    if (pDL->type == DLPATH) {
		Display_Path(pDL->pr.path, cv_overlay_ctx);
		Display_Context(cv_overlay_ctx, CTX_FLUSH);
	    } else {
		Poly_Glyph(cv_overlay_ctx,
			   ri_get_glyph_refs(pDL->pr.text),
			   ri_get_nglyphs(pDL->pr.text),
			   ri_get_origin(pDL->pr.text),
			   ri_get_dimensions(pDL->pr.text),
			   (int) ri_get_optimizations(pDL->pr.text));
	    }
	    pDL = pDL->next;
	}
	Destroy_Shape(rasclip);
	Destroy_Shape(clip);
    }
}


void
cs_init_overlays()
{
    cv_overlay_state = OVERLAYS_ARE_NULL;
    cv_active_overlays = (Overlay *) 0;
    cv_overlay_gc = (GRAPHICS_CONTEXT) 0;
    cv_overlay_ctx = (CONTEXT) 0;
}
