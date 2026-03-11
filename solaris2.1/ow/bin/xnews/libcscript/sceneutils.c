#ident "@(#)sceneutils.c	24.23 92/07/06 LIBCSCRIPT SMI"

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
 * Utility routines for scene.c.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  
#include <cscript/cs_canvas.h>
#include <cscript/cs_screene.h>
#include <palloc/qalloc.h>
#include <cscript/cs_context.h>
#include "cv_common.h"
#include <cscript/cscript.h>
#include <cscript/cs_cmapst.h>
#include <cscript/cs_transform.h>

#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
#endif

extern RCANVAS GlobalRoot;
extern SHAPE cv_figure_visible_part();
 
static CMAP cmap[33] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

    /*************************************************************/
    /*************************************************************/
    /* Public canvas hierarchy utilities -- Note that many	 */
    /* other public canvas hierarchy utility routines are 	 */
    /* defined as macros in cscript.h.				 */
    /*************************************************************/
    /*************************************************************/

#ifdef WINDOWGRABBER
/*
 * Sb is for saveunderaction, 0 == normal case; 1 == a saveunder
 * canvas is going up; 2 == a saveunder canvas is going down.
 */
cv_validatewgclip (cv, sb)
    int sb;
    RCANVAS cv;
{
    RCANVAS i;

    if (Get_Raster(canvas_get_screenpart(cv), RAS_WIN_GRAB) ||
	Get_Raster(canvas_get_screenpart(cv), RAS_DOUBLE_BUFFERED)) {
        for (i = rcanvas_of(cv->parent); i && !is_ref_zero(i->parent);
            i = rcanvas_of(i->parent))
            i->visibleValid = 0;
        cv->visibleValid = 0;
        cv->drawableValid = 0;
        cv_invalidate_clip(cv, 0);
        cv_validate_clip(cv, canvas_get_drawthrough(cv), 0, sb);
    }
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
        cv_validatewgclip(i, sb);
}
#endif

cv_figurevisibility(cv, sendevent, mapops)
    RCANVAS cv;
    int sendevent, mapops;
{
    extern void (*cv_enqueueVisibilityEvent)();
    int lastVstate = cv->visibility;

    if (cv->visinterest) {
        if (cv->mapped) {
	    if (Get_Shape(&cv->visible, SHAPE_EMPTY))
                cv->visibility = Totally_Obscured;
            else {
      	        SHAPE temp = Differ_Shape(&cv->outerclip, &cv->visible, NULL);
                if (Get_Shape(temp, SHAPE_EMPTY))
                    cv->visibility = Unobscured;
                else 
	            cv->visibility = Partially_Obscured;
                Destroy_Shape(temp);
            }
        } else
            cv->visibility = Totally_Obscured;
	if (sendevent) {
            if (lastVstate != cv->visibility) {
	        if (cv->visibility == Totally_Obscured)
                    (*cv_enqueueVisibilityEvent)(cv, totally_obscured);
	        else if (cv->visibility == Unobscured)
                    (*cv_enqueueVisibilityEvent)(cv, unobscured);
                else
	       	    (*cv_enqueueVisibilityEvent)(cv, partially_obscured);
            } else if (mapops && (lastVstate == Totally_Obscured))
                (*cv_enqueueVisibilityEvent)(cv, totally_obscured);
	}
    }
}

/*
 * Return the youngest sibling of cv.
 */
REF 
cs_bottomcanvas(cvref)
    REF cvref;
{
    RCANVAS cv, par;

    if (is_ref_zero(cvref))
        return(cvref);

    cv = rcanvas_of(cvref);
    if (is_ref_zero(cv->parent))
	return(cvref);

    par = rcanvas_of(cv->parent);
    if (par->bottomchild) {
    	assign_ref(cvref, (ENTITY *)par->bottomchild);
	return cvref;
    } else
	return(NULLREF);
}

#ifndef NEWS_ONLY
/*
 * X and y are in screen coordinates.
 */
int
cs_point_in_visiblecanvas(cvref, x, y, inner)
    REF cvref;
    int x, y, inner;
{
    int in;
    RCANVAS cv;
    SHAPE shape;
    CONTEXT scratch;

    cv = rcanvas_of(cvref);
    scratch = cv->screeninfo->scratchgc;
    shape = cv_figure_visible_part(cv, 0, inner, (SHAPE)0);
    x = x - canvas_get_screenposx(cv);
    y = y - canvas_get_screenposy(cv);
    in = cv_pointinshape(shape, x, y);
    Destroy_Shape(shape);
    return in;
}
#endif

REF
cs_locatecanvasinglobalroot(x, y)
    int x, y;
{
    RCANVAS cv;
    REF destCV;

    cv = rcanvas_of(GlobalRoot->topchild);
    destCV = GlobalRoot->topchild;
    if (!cv)
	return (GlobalRoot->opaqueparent);

#ifdef	OVERSCAN
    /* add screen offset for non 0,0 origin */
    x -= canvas_get_screenposx(cv);
    y -= canvas_get_screenposy(cv);
#endif	OVERSCAN

    while (cv) {
        if (cv->mapped && !cv->overlay) {
	    if (PointIn_Shape(&cv->outerclip, x, y)) {
                assign_ref(destCV, (ENTITY *)cv);
                x = x - canvas_get_x(cv);
                y = y - canvas_get_y(cv);
                cv = rcanvas_of(cv->topchild);
            } else
                cv = rcanvas_of(cv->prev);
        } else
            cv = rcanvas_of(cv->prev);
    }
    /*
     * If this canvas is obsolete, hand back a soft reference.
     */
    if (refcount_of(destCV) == softcount_of(destCV))
	destCV.soft = TRUE;
    return destCV;
}

/*
 * Find the canvas below "canvas" in which x and y lie.
 */
REF 
cs_nextcanvasforpoint(cvref, x, y)
    int x, y;
    REF cvref;
{
    RCANVAS cv, lcv;
    int offsetx = 0, offsety = 0;
    SHAPE shape = Create_Shape(SHAPE_GENERIC, 0);

    if (is_ref_zero(cvref))
	return(cvref);

    cv = rcanvas_of(cvref);
    lcv = cv;
    while (!is_ref_zero(lcv->parent)) {
	lcv = rcanvas_of(lcv->parent);
	offsetx += canvas_get_x(lcv);
	offsety += canvas_get_y(lcv);
    }
    while (cv) {
	if (!is_ref_zero(cv->prev)) {
	    cv = rcanvas_of(cv->prev);
	    while (!is_ref_zero(cv->topchild)) {
		offsetx += canvas_get_x(cv);
		offsety += canvas_get_y(cv);
		cv = rcanvas_of(cv->topchild);
	    }
	} else if (!is_ref_zero(cv->parent)) {
	    cv = rcanvas_of(cv->parent);
	    offsetx -= canvas_get_x(cv);
	    offsety -= canvas_get_y(cv);
	} else
	    return(NULLREF);
	if (cv->mapped) {
	    int lx = x - offsetx - canvas_get_x(cv);
	    int ly = y - offsety - canvas_get_y(cv);
	    shape = Copy_Shape(&cv->outerclip, shape,
	    canvas_get_x(cv), canvas_get_y(cv));
	    if (PointIn_Shape(shape, lx, ly))
		break;
	}
    }
    Destroy_Shape(shape);
    assign_ref(cvref, (ENTITY *)cv);
    return(cvref);
}

int
cv_create_memoryraster(cv)
    RCANVAS cv;
{
    RASTER r;
    COORD_2D coord;

    (void) Get_Error();
    r = Create_Raster(RAS_MEMORY, (unsigned char *)0);
    if (r) {
	Set_Raster(r, RAS_DEPTH, canvas_get_depth(cv));
	Set_Raster(r, RAS_CACHE_SCR_RAS, canvas_get_screenpart(cv));
	Set_Raster(r, RAS_DIM, Coord_2D(&coord,
	canvas_get_width(cv), canvas_get_height(cv)));
    }
    if (Get_Error()) {
	if (r)
	    Destroy_Raster(r);
	canvas_set_retainedpart(cv, 0);
	canvas_set_retained(cv, 0);
    } else {
	Set_Context(cv_the_scratch_context(), CTX_RASTER, r);
	Clear_Context(cv_the_scratch_context());
	Set_Context(cv_the_scratch_context(), CTX_RASTER,
	cv_the_empty_raster());
	canvas_set_retainedpart(cv, r);
    }
}

void
cv_propagate_transparency(cv)
    RCANVAS cv;
{
    if (cv->transparent) {
        cv->retained = rcanvas_of(cv->parent)->retained;
        cv->opaqueparent = rcanvas_of(cv->parent)->opaqueparent;
        for (cv = rcanvas_of(cv->topchild); cv; cv = rcanvas_of(cv->prev))
            cv_propagate_transparency(cv);
    }
}

void
cv_make_retained(cv)
    RCANVAS cv;
{
    extern void cv_create_transmem_rasters();
    SHAPE shape;
    RCANVAS i;
    RASTER r;
    POINT p;

    r = canvas_get_screenpart(cv);
    if (cv->retained || canvas_get_overlay(cv))
        return;

    /* if cv is transparent: "bad advice" */
    if (cv->transparent)
        return;

    if (!is_ref_zero(cv->topchild))
        cv_create_memoryraster(cv);
    else
        canvas_set_retainedpart(cv, 0);
    if (cv->screeninfo) {
        CONTEXT scratch = cv->screeninfo->scratchgc;
        shape = cv_figure_visible_part(cv, 1, 0, (SHAPE)0);
	Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
        Differ_Shape(&cv->outerclip, shape, shape);
    } else
	shape = Copy_Shape(&cv->outerclip, NULL, 0, 0);
    canvas_set_retained(cv, 1);
    if (cv->mapped || cv->whenmapped == 0)
        cv_add_damage(cv, shape, 0, 0);
    Destroy_Shape(shape);
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
        cv_propagate_transparency(i);
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
        cv_create_transmem_rasters(i, canvas_get_x(i), canvas_get_y(i));
    cv_invalidate_clip(cv, 1);
}

void
cv_make_nonretained(cv)
    RCANVAS cv;
{
    extern void cv_destroy_transmem_rasters();
    RCANVAS i;

    if (cv->retained == 0 || canvas_get_overlay(cv))
        return;

    if (cv->transparent)
        return;

    /* The code could make the opaque parent nonretained. */
    canvas_set_retained(cv, 0);
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) {
	cv_destroy_transmem_rasters(i);
	cv_propagate_transparency(i);
    }
    if (canvas_get_retainedpart(cv))
	Destroy_Raster(canvas_get_retainedpart(cv));
    canvas_set_retainedpart(cv, 0);
    cv_invalidate_clip(cv, 1);
}

void
cv_make_transparent(cv)
    RCANVAS cv;
{
    extern void cv_destroy_transmem_rasters();
    extern void cv_create_transmem_rasters();
    SHAPE shape;

    assert(cv);
    assert(cv->visinterest == 0);
    assert(!is_ref_zero(cv->parent));
    canvas_set_whenmapped(cv, 0);
    if (cv->transparent || canvas_get_overlay(cv))
        return;

    canvas_set_transparent(cv, 1);
    if (cv->mapped) { /* only damage if mapped */
        CONTEXT scratch;
        scratch = cv->screeninfo->scratchgc;
        shape = cv_figure_visible_part(cv, 1, 0, (SHAPE)0);
        Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
	cv_restore_sibs(cv, rcanvas_of(cv->prev), shape, 0, 1, 0);
        Destroy_Shape(shape);
    }
    cv_invalidate_clip(cv, 1); /* because of retained parts */
    if (cv->retained || (rcanvas_of(cv->parent)->retained)) {
        RCANVAS i;
        int xRel, yRel;
        cv->retained = 1;
        if (canvas_get_retainedpart(cv))
            cv_destroy_transmem_rasters(cv);
	/* needed for cv_create_transmem_rasters */
        cv->opaqueparent = rcanvas_of(cv->parent)->opaqueparent; 
        if (canvas_get_retainedpart(rcanvas_of(cv->opaqueparent)) == 0 &&
            rcanvas_of(cv->opaqueparent)->retained)
            cv_create_memoryraster(rcanvas_of(cv->opaqueparent));
        xRel = canvas_get_x(cv);
        yRel = canvas_get_y(cv);
        for (i = rcanvas_of(cv->parent); i != rcanvas_of(cv->opaqueparent); 
	    i = rcanvas_of(i->parent) ) {
            xRel = xRel + canvas_get_x(i);
            yRel = yRel + canvas_get_y(i);
        }
        cv_propagate_transparency(cv);
        cv_create_transmem_rasters(cv, xRel, yRel);
    } else
	cv_propagate_transparency(cv);

#ifdef WINDOWGRABBER
    if (cv->screeninfo && canvas_get_screenpart(cv) &&
        ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
        Get_Raster(canvas_get_screenpart(cv), RAS_SCR_DB_RAS_COUNT)))
        cv_validatewgclip(rcanvas_of(cv->opaqueparent), 0);
#endif

}

void
cv_make_opaque(cv)
    RCANVAS cv;
{
    extern void cv_destroy_transmem_rasters();
    extern int cv_obscuringcanvas();
    RCANVAS child;
    REF cvref;

    assert(cv);
    assert(!is_ref_zero(cv->parent));
    assign_ref(cvref, (ENTITY *)cv);
    if (cv->transparent == 0 || canvas_get_overlay(cv))
        return;

    if (cv->retained) {
        cv_destroy_transmem_rasters(cv);
        cv->retained = 0;
    }
    canvas_set_transparent(cv, 0);
    cv->opaqueparent = cvref;
    for (child = rcanvas_of(cv->topchild); child; 
	child = rcanvas_of(child->prev))
        cv_propagate_transparency(child);
    if (cv->mapped) {
        SHAPE vp = cv_figure_visible_part(cv, 1, 0, (SHAPE)0);
        Translate_Shape(vp, canvas_get_x(cv), canvas_get_y(cv));
	if (!Get_Shape(vp, SHAPE_EMPTY))
	    cv_save_sibs(cv, 0, vp, 0, 1);
	Destroy_Shape(vp);
	cv_add_damage(cv, &cv->outerclip, 0, 0);
    }
    cv_invalidate_clip(cv, 1);

#ifdef WINDOWGRABBER
    if (cv->screeninfo && canvas_get_screenpart(cv) &&
        ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
        Get_Raster(canvas_get_screenpart(cv), RAS_SCR_DB_RAS_COUNT)))
        cv_validatewgclip(rcanvas_of(cv->opaqueparent), 0);
#endif

}

SCREENINFO
cs_currentscreeninfo(gcref)
    REF gcref;
{
    return ocv_ref(gcref)->screeninfo;
}

SHAPE 
cs_currentcanvasshape(gcref)
    REF gcref;
{
    OCANVAS cv = ocv_ref(gc_get_canvas(gc_ref(gcref)));

    return ((cv->type == xn_canvas_type)?
    Copy_Shape(&cv->outerclip, NULL, -canvas_get_x((RCANVAS)cv),
    -canvas_get_y((RCANVAS)cv)):
    Copy_Shape(&cv->outerclip, NULL, 0, 0));
}

SHAPE 
cv_currentpathwithrule(gc, rule)
    GRAPHICS_CONTEXT gc;
{
    SHAPE shape;

    if (gc_get_pathisshape(gc))
	shape = Copy_Shape(gc_get_pathshape(gc), NULL, 0, 0);
    else {
	shape = Create_Shape(SHAPE_GENERIC, 0);
	Path_Shape(shape, path_gc(gc), rule);
    }
    return shape;
}

SHAPE
cs_currentpath(gcref)
    REF gcref;
{
    return (SHAPE)cv_currentpathwithrule(gc_ref(gcref), CTX_FILL_NONZERO);
}

SHAPE 
cs_eocurrentpath(gcref)
    REF gcref;
{
    return (SHAPE)cv_currentpathwithrule(gc_ref(gcref), CTX_FILL_EVENODD);
}

/*
 * PostScript operator 'extenddamage'.
 */
void
cv_extenddamage(gcref, all, fillrule)
    int all;
    REF gcref;
    CTX_area_style fillrule;
{
    SHAPE shape;
    GRAPHICS_CONTEXT gc = gc_ref(gcref);
    RCANVAS cv = rcv_ref(gc_get_canvas(gc));

    if (canvas_get_overlay(cv) || (cv->type == orphan_canvas_type))
        return;

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_lockall(canvas_get_screenpart(cv));
#endif

    shape = cv_currentpathwithrule(gc, fillrule);
    cv_newpath(gc);
    Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
    Intersect_Shape(shape, &cv->visible, shape);
    if (all) {
	Translate_Shape(shape, -canvas_get_x(cv), -canvas_get_y(cv));
	cv_restore_and_damage_tree(cv, shape, 1, 1);
    } else if (cv->transparent)
	cv_restore_sibs(cv, rcanvas_of(cv->prev), shape, 0, 1, 1);
    else
	cv_add_damage(cv, shape, 0, 0);
    Destroy_Shape(shape);

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_unlockall(canvas_get_screenpart(cv));
#endif

}

#ifndef NEWS_ONLY
int
cv_obscuredbysiblings(cv)
    RCANVAS cv;
{
    RCANVAS p;
    int obscured;

    if (!cv->maprequested)
	return 0;

    obscured = 0;
    for (p = rcanvas_of(cv->next); p && obscured == 0; 
	p = rcanvas_of(p->next))
        if (p->maprequested && Overlap_Shape(&cv->outerclip, &p->outerclip))
            obscured = 1;
    return obscured;
}

int
cv_obscuressiblings(cv)
    RCANVAS cv;
{
    RCANVAS p;
    int obscures;

    if (!cv->maprequested)
	return 0;

    obscures = 0;
    for (p = rcanvas_of(cv->prev); p && obscures == 0; 
	p = rcanvas_of(p->prev))
        if (p->maprequested && Overlap_Shape(&cv->outerclip, &p->outerclip))
            obscures = 1;
    return obscures;
}

int
cs_obscuresyoungersib(cvref, ycvref)
    REF cvref, ycvref;
{
    int isYounger, overlaps;
    RCANVAS i, cv, youngerCV;

    cv = rcanvas_of(cvref);
    youngerCV = rcanvas_of(ycvref);
    assert(equal_ref(cv->parent, youngerCV->parent));
    if (cv == youngerCV)
        return 0;

    isYounger = 0;
    for (i = rcanvas_of(cv->prev); i; i = rcanvas_of(i->prev))
        if (i == youngerCV)
            isYounger = 1;
    if (isYounger == 0)
        return 0;

    overlaps = 0;
    if (Overlap_Shape(&cv->outerclip, &youngerCV->outerclip))
        overlaps = 1;
    return overlaps;
}
#endif

void
cv_abscanvaslocation(cv, x, y)
  RCANVAS  cv;
  int  *x, *y;
{
    int     pos_x, pos_y;

    pos_x = canvas_get_x(cv);
    pos_y = canvas_get_y(cv);
    while (cv = rcanvas_of(cv->parent)) {
	pos_x += canvas_get_x(cv);
	pos_y += canvas_get_y(cv);
    }
    *x = pos_x;
    *y = pos_y;
}

void 
cs_clrvisinterest(cvref)
    REF cvref;
{
    RCANVAS cv = rcanvas_of(cvref);

    cv->visinterest = 0;
}

void 
cs_setvisinterest(cvref)
    REF cvref;
{
    RCANVAS cv = rcanvas_of(cvref);

    cv->visinterest = 1;
    cv_figurevisibility(cv, 0, 0);
}

int
cs_canvasesundershape(cvref, shape, clientData, allocateProc, enumProc)
    REF cvref;
    SHAPE shape;
    char *clientData;
    int (*enumProc)(), (*allocateProc)();
{
    int marked, retval;
    RCANVAS cv, child;
    SHAPE fullShape;
    REF childref;

    cv = rcanvas_of(cvref);
    fullShape = Copy_Shape(shape, NULL, 0, 0);
    marked = 0;
    for (child = rcanvas_of(cv->topchild); child;
        child = rcanvas_of(child->prev)) {
        if (child->mapped) {
            if (Overlap_Shape(fullShape, &child->outerclip)) {
                SHAPE damageInChild, restOfDamage, temp;
                RCANVAS par;
                int borders;
                borders = 0;
                damageInChild = Create_Shape(SHAPE_GENERIC, 0);
                restOfDamage = Create_Shape(SHAPE_GENERIC, 0);
                temp = Create_Shape(SHAPE_GENERIC, 0);
                for (par = rcanvas_of(child->parent); par;
		    par = rcanvas_of(par->parent)) {
                    if (par->innerclip) {
                        borders = 1;
                        break;
                    }
		}
		Copy_Shape(&child->outerclip, restOfDamage, 0, 0);
                if (borders) {
                    for (par = rcanvas_of(child->parent); par; 
			par = rcanvas_of(par->parent)) {
			Copy_Shape(((par->innerclip)?par->innerclip:
                        &par->outerclip), temp, canvas_get_screenposx(par)-
                        canvas_get_screenposx(child),
                        canvas_get_screenposy(par)-
                        canvas_get_screenposy(child));
                        Intersect_Shape(restOfDamage, temp, restOfDamage);
                    }
		}
                Intersect_Shape(fullShape, restOfDamage, damageInChild);
                if (child->transparent) {
		    Copy_Shape(damageInChild, temp,
		    -canvas_get_x(child), -canvas_get_y(child));
                    cv_only_opaque_children(child, temp);
		    Translate_Shape(temp, canvas_get_x(child),
		    canvas_get_y(child));
                    Differ_Shape(fullShape, temp, restOfDamage);
                } else
                    Differ_Shape(fullShape, damageInChild, restOfDamage);
                child->tmpDam = damageInChild;
                Destroy_Shape(fullShape);
                Destroy_Shape(temp);
                fullShape = restOfDamage;
                marked++;
            }
	}
    }
    retval = 1;
    if (marked && (allocateProc(cvref, marked, clientData) == 0))
    	retval = 0;
    for (childref = cv->topchild; child = rcanvas_of(childref);
        childref = child->prev) {
        if (child->tmpDam && child->mapped) {
            marked--;
	    Translate_Shape(child->tmpDam,
	    -canvas_get_x(child), -canvas_get_y(child));
	    if (enumProc(childref, child->tmpDam, marked, clientData) == 0)
		retval = 0;
	    Destroy_Shape(child->tmpDam);
	    child->tmpDam = 0;
        }
    }
    Destroy_Shape(fullShape);
    return retval;
}
