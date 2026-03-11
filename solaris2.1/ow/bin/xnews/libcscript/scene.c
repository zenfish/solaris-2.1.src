#ident "@(#)scene.c	24.51 92/10/09 LIBCSCRIPT SMI"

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
 * scene.c - canvas hierarchy routines
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  


#include <cscript/cs_canvas.h>
#include <cscript/cs_screene.h>
#include <graphics/sh_class.h>
#include <graphics/di/mpg.h>
#include <cscript/cs_context.h>
#include <cscript/cscript.h>
#include <X11/X.h>
#include <X11server/misc.h>
#include <X11server/windowstr.h>
#include <palloc/qalloc.h>
#include <graphics/shapes.h>
#include <NeWS/input.h>
#include "cv_common.h"

#define inoutclip(cv) ((cv)->innerclip?(cv)->innerclip:&(cv)->outerclip)
#define cv_has_mpg(cv) ((Get_Raster((cv)->screenpart, RAS_MPG)))

#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
#endif

extern void (*cv_enqueueVisibilityEvent) ();
extern void (*cv_DeleteWindowFromAnyEvents) ();
extern SHAPE cv_currentpathwithrule();
extern int minimize_exposure;

/*
 * This type is used for holding graphics damage, which is only
 * spread during copyarea operations in certain circumstances.
 */
struct graphicsdamagecell {
    SHAPE graphDam;
    struct graphicsdamagecell* next;
};

typedef struct graphicsdamagecell* GRAPHICSDAMAGECELL;

    /*************************************************************/
    /*************************************************************/
    /* This file has several different sections:                 */
    /*                                                           */
    /*     Tree Procedures                                       */
    /*     Damage Procedures                                     */
    /*     Raster Procedures                                     */
    /*     Visible and Drawable Procedures                       */
    /*     MOVE Procedures                                       */
    /*     MAP Procedures                                        */
    /*     UNMAP Procedures                                      */
    /*     RESHAPE Procedures                                    */
    /*************************************************************/
    /*************************************************************/


    /*************************************************************/
    /*************************************************************/
    /* Tree Procedures -- procedures concerned with moving       */
    /*     canvases in and out of the window tree.               */
    /*     Mostly just parent, child, sibling, and other similar */
    /*     pointers are manipulated in these procs.              */
    /*************************************************************/
    /*************************************************************/

/*
 * cs_specialsetparent - 
 *		set the parent canvas, and also do some other 
 *		processing.  This procedure only gets called
 *		from PostScript.  Lots of special error
 *		checking is done.
 */
int 
cs_specialsetparent(cvref, newparref)
    REF cvref, 
	newparref;
{
    extern void cs_setparent();
    RCANVAS cv, newpar, temp;

    cv = rcanvas_of(cvref);
    newpar = rcanvas_of(newparref);

    if (canvas_get_overlay(cv) || 
		(newpar && canvas_get_overlay(newpar)))
        return -1;
    if (equal_ref(cvref, cv->screeninfo->canvases))
        return -1;
    if (cv == newpar)
        return -1;
    if (newpar)
	for (temp = rcanvas_of(newpar->parent); temp;
	    temp = rcanvas_of(temp->parent)) {
	    if (cv == temp)
	        return -1;
        }
    if (newpar && (cv->depth != newpar->depth))
        return -1;
    if (cv->screeninfo == 0)
        return -1;
    cs_setparent(cvref, newparref);
    return 0;
}


/*
 * cs_setparent -
 * 	Make cv the top child of newpar.  cv may be mapped or not.
 *	This proc gets called by the above proc, as well as by X.
 */
void
cs_setparent(cvref, newparref)
    REF cvref;
    REF newparref;
{
    extern void cv_remove();
    extern void cv_unmap();
    extern void cv_map();
    extern void cv_insert();
    RCANVAS cv = rcanvas_of(cvref);
    RCANVAS newpar = rcanvas_of(newparref);
    RCANVAS oldpar = rcanvas_of(cv->parent);
    int isTransparent, isMapped;

    if (oldpar == newpar && oldpar == 0)
	return;

    /*************************************************************/
    /* When the parent are the same, we may be changing the      */
    /* soft/hard state of the reference, so copy the ref anyway. */
    /*************************************************************/

    if (oldpar == newpar) {
	incref(newparref);
	decref(cv->parent);
	cv->parent = newparref;
        return;
    }

    /*************************************************************/
    /* When the new parent is null, take cv out of the tree.     */
    /* This procedure will leave a canvas parentless, although   */
    /* NeWS and X don't allow that.                              */
    /*************************************************************/

    if (newpar == 0) {
        if (cv->mapped) {
	    cv->maprequested = 0;
            cv_unmap(cv, 1, 1, 0, 0); /* send the unmap event */
	}
        cv_remove(cv);
        return;
    }

    /*************************************************************/
    /* If cv is mapped, unmap it, reparent it, and map it.       */
    /*************************************************************/

    isMapped = cv->mapped;
    if (isMapped) {
	cv->maprequested = 0;
        cv_unmap(cv, 1, 0, 0, 0); /* don't send the unmap event */
    }
    isTransparent = cv->transparent;
    if (isTransparent)
	cv_make_opaque(cv);  /* must be opaque before removing */
    cv_remove(cv);
    cv_insert(cvref, newparref);
    cv_set_pos(cv, canvas_get_x(cv), canvas_get_y(cv)); /* move rasters */
    cv_invalidate_clip(cv, 1); /* since raster origins will be moved */
    if (isTransparent)
	cv_make_transparent(cv);
    if (isMapped) {
	cv->maprequested = 1;
        cv_map(cv, 1);
    }
}

/*
 * cv_insert -
 * 	Set the new parent for a canvas by making the canvas the
 *	top child of the parent.  cv_insert and cv_remove complement
 *      each other.
 */
void
cv_insert(cvref, newparref)
    REF cvref;
    REF newparref;
{

    RCANVAS cv = rcanvas_of(cvref);
    RCANVAS newpar = rcanvas_of(newparref);
    newpar->allchildrendisjoint = 0;  /* The new parent's children may */
				      /* no longer be disjoint (they   */
				      /* may not have been anyway).    */
    newpar->allchildrensolid = 0;     /* The state of the new parent's */
				      /* children has changed.         */
    newpar->tryforalldisjoint = 1;    /* The new parent's children     */
				      /* might still be disjoint.      */

    if (!newpar->drawable) {
        newpar->drawable = Copy_Shape(&newpar->visible,
        newpar->drawable, 0, 0);
        if (newpar->innerclip)
            Intersect_Shape(newpar->drawable, newpar->innerclip,
            newpar->drawable);
    }
 
    /* Preserve the soft bit of the parent ref.  */

    cv->parent = newparref;

    if (!is_ref_zero(newpar->topchild)) {
        RCANVAS top = rcanvas_of(newpar->topchild);
        top->next = cvref;
        cv->prev = newpar->topchild;
    } else
	newpar->bottomchild = cv;

    newpar->topchild = cvref;
    /* 
     * Increment the parent's reference count since references
     * from a child to the parent are counted in the parent.
     */
    incref(cv->parent);
    return;
}

/*
 * Remove cv from the tree. cv cannot be mapped.  It is assumed that
 * cv has already been unmapped at this point.
 */
void
cv_remove(cv)
    RCANVAS cv;
{
    RCANVAS par;
    assert (cv->mapped == 0);

    par = rcanvas_of(cv->parent);
    par->allchildrensolid = 0;    /* The state of par's children has */
				  /* changed.                        */
    if (par)
	par->tryforalldisjoint = 1;
    if ( rcanvas_of(par->topchild) == cv ) {
        par->topchild = cv->prev;
        if (!is_ref_zero(cv->prev))
            zero_ref(rcanvas_of(cv->prev)->next);
	else
	    par->childmaybemapped = 0;
    } else {
        rcanvas_of(cv->next)->prev = cv->prev;
        if (!is_ref_zero(cv->prev))
            rcanvas_of(cv->prev)->next = cv->next;
    }
    if (par->bottomchild  == cv)
	par->bottomchild = rcanvas_of(cv->next);
    decref(cv->parent);
    zero_ref(cv->parent);
    zero_ref(cv->next);
    zero_ref(cv->prev);
    return;
}

/*
 * cv_change_sibling_order -
 * 	Change cv's pointers so it's above "after". after may be 0.
 *	This procedure gets called by cv_insertcanvasabove.  All
 *	the appropriate pointers are updated.  Cache flags are
 *	handled in cv_insertcanvasabove.
 */
static void
cv_change_sibling_order(cv, after)
    RCANVAS cv, 
	    after;
{
    RCANVAS par;
    if ((cv == after) || (rcanvas_of(cv->prev) == after))
        return;
    par = rcanvas_of(cv->parent);
    /* Take cv out of the tree */
    if (rcanvas_of(par->topchild) == cv) {
        par->topchild = cv->prev;
        if (!is_ref_zero(cv->prev))
            zero_ref(rcanvas_of(cv->prev)->next);
    } else {
        rcanvas_of(cv->next)->prev = cv->prev;
        if (!is_ref_zero(cv->prev))
            rcanvas_of(cv->prev)->next = cv->next;
    }
    if (par->bottomchild == cv)
	par->bottomchild = rcanvas_of(cv->next);
    /* Put cv back into tree */
    if (after == 0) {
        assert(!is_ref_zero(par->topchild));
	assert(par->bottomchild);
        assign_ref(par->bottomchild->prev, (ENTITY *)cv);
        assign_ref(cv->next, par->bottomchild);
        zero_ref(cv->prev);
	par->bottomchild = cv;
    } else if (rcanvas_of(par->topchild) == after) {
        zero_ref(cv->next);
	assign_ref(cv->prev, (ENTITY *)after);
 	assign_ref(rcanvas_of(cv->prev)->next, (ENTITY *)cv);
	assign_ref(par->topchild, (ENTITY *)cv);
    } else {
        cv->next = after->next;
	assign_ref(cv->prev, (ENTITY *)after);
	assign_ref(rcanvas_of(cv->prev)->next, (ENTITY *)cv);
	assign_ref(rcanvas_of(cv->next)->prev, (ENTITY *)cv);
    }
    return;
}


    /*************************************************************/
    /*************************************************************/
    /* Damage Procedures -- procedures concerned with getting    */
    /*     and clearing damage.  They are all very straight-     */
    /*     forward.                                              */
    /*************************************************************/
    /*************************************************************/

/*
 * Get the damage currently stored with a canvas.
 */
SHAPE 
cs_getdamagearea(cvref)
    REF cvref;
{
    assert(rcanvas_of(cvref)->damage);
    Use_Obj(rcanvas_of(cvref)->damage);
    return(rcanvas_of(cvref)->damage);
}

#ifndef NEWS_ONLY
/*
 * cs_getgraphicsdamagearea -
 *	Use orphan pointer because graphicsDamage is an orphan field.
 *	Get an instance of graphics damage stored with the canvas.
 *	Note that graphics damage is stored in a linked-list of
 *	cells, each cell corresponding to the action that caused
 *	that particular graphics damage.
 */
SHAPE 
cs_getgraphicsdamagearea(cvref)
    REF cvref;
{
    GRAPHICSDAMAGECELL cell;

    assert(ocanvas_of(cvref)->graphicsDamage);
    cell = (GRAPHICSDAMAGECELL)ocanvas_of(cvref)->graphicsDamage;
    Use_Obj(cell->graphDam);
    return cell->graphDam;
}
#endif


/*
 * cv_cleargraphicsdamagearea -
 * 	This proc only clears one cell.
 *	Note that graphicsDamage is an orphan field.
 */
void
cv_cleargraphicsdamagearea(cv)
    OCANVAS cv;
{
    GRAPHICSDAMAGECELL cell;

    assert(cv->graphicsDamage);
    cell = (GRAPHICSDAMAGECELL)cv->graphicsDamage;
    Destroy_Shape(cell->graphDam);
    cv->graphicsDamage = (char *) cell->next;
    pfree(cell);
}

/*
 * This proc returns the part of shape that is in the border area
 * only.
 */
#ifndef NEWS_ONLY
SHAPE
cs_outerpart(shape, cvref, clientShape)
    SHAPE shape;
    REF cvref;
    SHAPE clientShape;
{
    RCANVAS cv;
    SHAPE s;

    cv = rcanvas_of(cvref);
    if (clientShape)
	s = clientShape;
    else
	s = Create_Shape(SHAPE_GENERIC, 0);
    assert(cv->innerclip);
    Differ_Shape(&cv->outerclip, cv->innerclip, s);
    Translate_Shape(s, -canvas_get_x(cv), -canvas_get_y(cv));
    Intersect_Shape(s, shape, s);
    return s;
}

/*
 * This proc returns the part of shape that can be drawn to by a client.
 */
SHAPE 
cs_innerpart(shape, cvref)
    SHAPE shape;
    REF cvref;
{
    RCANVAS cv = rcanvas_of(cvref);
    SHAPE s = Create_Shape(SHAPE_GENERIC, 0);

    Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
    Intersect_Shape(inoutclip(cv), shape, s);
    Translate_Shape(shape, -canvas_get_x(cv), -canvas_get_y(cv));
    Translate_Shape(s, -canvas_get_x(cv), -canvas_get_y(cv));
    return s;
}
#endif

/*
 * This proc adds a cell of graphics damage to the linked list kept
 * in cv->graphicsDamage.
 */
void
cv_extend_graphics_damage(cv, damage)
    OCANVAS cv;
    SHAPE damage;
{
    SHAPE finalDamage;
    GRAPHICSDAMAGECELL cell;

    finalDamage = Copy_Shape(damage, NULL, 0, 0);
    if (cv->type == xn_canvas_type)
	while (cv != ocanvas_of(((RCANVAS)cv)->opaqueparent)) {
	    Translate_Shape(finalDamage,
		((RCANVAS)cv)->position.x,
		((RCANVAS)cv)->position.y);
	    cv = ocanvas_of(((RCANVAS)cv)->parent);
	}
    qtalloc (cell, (GRAPHICSDAMAGECELL));
    cell->next = 0;
    cell->graphDam = finalDamage;
    if (cv->graphicsDamage == 0)
        cv->graphicsDamage = (char *) cell;
    else {
        GRAPHICSDAMAGECELL c;
        c = (GRAPHICSDAMAGECELL) cv->graphicsDamage;
        while (c->next != 0)
            c = c->next;
        c->next = cell;
    }
    if (cv->type == xn_canvas_type)
	cv_invalidate_clip(cv, 0);
}

/*
 * This proc returns all of the damage and graphics damage associated
 * with cv.  A new shape is returned.
 */
/* ARGSUSED */
SHAPE
cv_get_all_damage(cv, clientShape)
    RCANVAS cv;
    SHAPE clientShape;
{
    SHAPE 	shape;
    GRAPHICSDAMAGECELL cell;
    OCANVAS damCV;

    /* no one uses the return value */
    if (cv->type == orphan_canvas_type) return ((SHAPE) NULL);
    damCV = ocanvas_of(cv->opaqueparent);
    if (clientShape == 0)
        shape = Create_Shape(SHAPE_GENERIC, 0);
    else
        shape = clientShape;
    if (damCV->graphicsDamage) {
        cell = (GRAPHICSDAMAGECELL) damCV->graphicsDamage;
	Copy_Shape(cell->graphDam, shape, 0, 0);
        cell = cell->next;
        while (cell) {
	    Union_Shape(shape, cell->graphDam, shape);
            cell = cell->next;
        }
        if (cv->type == xn_canvas_type && ((RCANVAS)damCV)->damage)
            Union_Shape(shape, ((RCANVAS)damCV)->damage, shape);
    } else if (cv->type == xn_canvas_type && ((RCANVAS)damCV)->damage)
	Copy_Shape(((RCANVAS)damCV)->damage, shape, 0, 0);
    
    return shape;
}

    /*************************************************************/
    /*************************************************************/
    /* Raster Procedures -- procedures concerned with manipula-  */
    /*     ting the rasters in a canvas.  There are 2 Shapes     */
    /*     rasters in a canvas: a screenpart and a retainedpart. */
    /*     The RAS_ORG in the screenpart will be the same as the */
    /*     screen x and screen y position of the canvas.  The    */
    /*     RAS_DIMS will be equal to the bounding box for the    */
    /*     canvas.  The RAS_ORG for the retained part will be    */
    /*     (0, 0), unless the canvas is transparent, in which    */
    /*     case x and y will equal the distance between its      */
    /*     origin and the origin of its opaque parent.           */
    /*************************************************************/
    /*************************************************************/

/*
 * This procedure gets called by procedures that result in
 * the canvas being moved in any way (move, resize).
 */
void
cv_set_pos(cv, x, y)
    RCANVAS cv;
    int x, y;
{
    extern void cv_set_transparent_org();
    extern void cv_set_screenpos();
    int isRoot = cv_isroot(cv);
    int parscrX, parscrY;
    int scrX, scrY;
    RCANVAS par;

    if (isRoot)
	return;

    canvas_set_x(cv, x);
    canvas_set_y(cv, y);

    par = (is_ref_zero(cv->parent)?0:rcanvas_of(cv->parent));
    parscrX = par?canvas_get_screenposx(par):0;
    parscrY = par?canvas_get_screenposy(par):0;
    scrX = parscrX + x;
    scrY = parscrY + y;

    if (is_ref_zero(cv->topchild) &&
        is_ref_zero(canvas_get_hasoverlay(cv))) {
        COORD_2D coord;
	canvas_set_screenposx(cv, scrX);
	canvas_set_screenposy(cv, scrY);
        Set_Raster(canvas_get_screenpart(cv), RAS_ORG,
        Coord_2D(&coord, scrX, scrY));
    } else
        cv_set_screenpos(cv, scrX, scrY);
    if (cv->retained && cv->transparent &&
        canvas_get_retainedpart(cv) != 0) {
        int xRel, yRel;
        RCANVAS i;
        RCANVAS par = rcanvas_of(cv->parent);
        RCANVAS opaque = rcanvas_of(cv->opaqueparent);
        xRel = canvas_get_x(cv);
        yRel = canvas_get_y(cv);
        for (i = par; i != opaque; i = rcanvas_of(i->parent)) {
	    xRel = xRel + canvas_get_x(i);
	    yRel = yRel + canvas_get_y(i);
        }
        cv_set_transparent_org(cv, xRel, yRel);
    }
}

/*
 * If cv has a retained part, it is destroyed and recreated.
 * If allocating the retained raster fails, unretain the canvas.
 */
static void
cv_set_width_height(cv, width, height)
    RCANVAS cv;
    int width, height;
{
    extern void cv_create_transmem_rasters();
    extern void cv_destroy_transmem_rasters();
    int isRoot = cv_isroot(cv);
    COORD_2D coord;
    RCANVAS i;

    if (isRoot)
	return;

    canvas_set_width(cv, width);
    canvas_set_height(cv, height);

    if (cv->retained && cv->transparent == 0 &&
   	canvas_get_retainedpart(cv) != 0) {
        RASTER r;
	int shared;

        for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
            cv_destroy_transmem_rasters(i);

	shared = Get_Raster(canvas_get_retainedpart(cv), RAS_SHARED_RETAINED);
	
	if (shared)
	    Set_Raster(canvas_get_retainedpart(cv), RAS_SHARED_RETAINED, 0);
        
	Destroy_Raster(canvas_get_retainedpart(cv));

	(void)Get_Error();
        r = Create_Raster(RAS_MEMORY, (unsigned char *)0);
	if (r) {
	    Set_Raster(r, RAS_DEPTH, canvas_get_depth(cv));
	    Set_Raster(r, RAS_CACHE_SCR_RAS, canvas_get_screenpart(cv));
	    Set_Raster(r, RAS_DIM, Coord_2D(&coord, width, height));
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

	    if (shared) {
		Set_Raster(r, RAS_SHARED_RETAINED, xcs_wid(cv));
		Set_Raster(r, RAS_SHARED_RETAINED_SCR_RAS,
				canvas_get_screenpart(cv));
	    }

	    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
		cv_create_transmem_rasters(i, canvas_get_x(i), canvas_get_y(i));
	}
    } else if (cv->retained && cv->transparent &&
        canvas_get_retainedpart(cv) != 0) {
	(void)Get_Error();
        Set_Raster(canvas_get_retainedpart(cv), RAS_DIM,
        Coord_2D(&coord, width, height));
	if (Get_Error()) {
	    Destroy_Raster(canvas_get_retainedpart(cv));
	    canvas_set_retainedpart(cv, 0);
	    canvas_set_retained(cv, 0);
	}
    }

    if (canvas_get_screenpart(cv))
        Set_Raster(canvas_get_screenpart(cv), RAS_DIM,
        Coord_2D(&coord, width, height));

    if (!is_ref_zero(canvas_get_hasoverlay(cv))) {
        RCANVAS overlay;
        overlay = rcanvas_of(canvas_get_hasoverlay(cv));
        Set_Raster(canvas_get_screenpart(overlay), RAS_DIM,
        Coord_2D(&coord, width, height));
    }
}

static void
cv_set_transparent_org(cv, x, y)
    RCANVAS cv;
    int x, y;
{
    extern void cv_create_transmem_rasters();
    RCANVAS i;
    COORD_2D coord;

    if (cv->retainedpart == 0)
	cv_create_transmem_rasters(cv, x, y);
    else {
        Set_Raster(canvas_get_retainedpart(cv), RAS_ORG, Coord_2D(&coord, x, y));
        for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) 
	    if (i->transparent && i->retained)
                cv_set_transparent_org(i, x + canvas_get_x(i),
		y + canvas_get_y(i));
    }
}

static void
cv_set_screenpos(cv, x, y)
    RCANVAS cv;
    int x, y;
{
    RCANVAS i;
    COORD_2D coord;
    int isRoot = cv_isroot(cv);
    
    if (isRoot)
	return;

    canvas_set_screenposx(cv, x);
    canvas_set_screenposy(cv, y);

    if (canvas_get_screenpart(cv))
        Set_Raster(canvas_get_screenpart(cv), RAS_ORG, Coord_2D(&coord, x, y));
    
    if (!is_ref_zero(canvas_get_hasoverlay(cv))) {
        RCANVAS overlay;
        overlay = rcanvas_of(canvas_get_hasoverlay(cv));
        canvas_set_screenposx(overlay, x);
        canvas_set_screenposy(overlay, y);
        Set_Raster(canvas_get_screenpart(overlay), RAS_ORG,
        Coord_2D(&coord, x, y));
    }
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
         cv_set_screenpos(i, x + canvas_get_x(i), y + canvas_get_y(i));
}

void
cv_create_transmem_rasters(cv, x, y)
    RCANVAS cv;
    int x, y;
{
    RCANVAS i;
    RASTER r;
    COORD_2D coord;
    int max_w, max_h, w, h;

    if (cv->transparent && cv->retained) {
	canvas_set_retainedpart(cv, 0);
	canvas_set_validclips(cv, 0);

	r = Create_Raster(RAS_CHILD, (unsigned char *)
	    canvas_get_retainedpart(rcanvas_of(cv->opaqueparent)));
	Set_Raster(r, RAS_CACHE_SCR_RAS,
	    canvas_get_screenpart(rcanvas_of(cv->opaqueparent)));
	
	/* Get dimensions of opaque ancestor's retained part */
        max_w = Get_Raster(canvas_get_retainedpart(rcanvas_of(cv->opaqueparent)),
	        RAS_WIDTH); 
	
	max_h = Get_Raster(canvas_get_retainedpart(rcanvas_of(cv->opaqueparent)),
	        RAS_HEIGHT);

	w = canvas_get_width(cv);
	h = canvas_get_height(cv);

	/* Make sure that our origin + dimensions do not */
	/* exceed opaque parent's bounds */
	if (w + x > max_w) {
	    if (x >= max_w) {
	        w = 0;
	    } else { 
	        w = max_w - x;
	    }
	}
	if (h + y > max_h) {
	    if (y >= max_h) {
		h = 0;
	    } else {
		h = max_h - y;
	    }
	}
	Set_Raster(r, RAS_ORG, Coord_2D(&coord, x, y));
	Set_Raster(r, RAS_DIM, Coord_2D(&coord, w, h));
	canvas_set_retainedpart(cv, r);
	for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
	    cv_create_transmem_rasters(i, x + canvas_get_x(i),
            y + canvas_get_y(i));
    }
}

void
cv_destroy_transmem_rasters(cv)
    RCANVAS cv;
{
    RCANVAS i;

    if (cv->transparent && cv->retained) {
	for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
	    cv_destroy_transmem_rasters(i);
	if (canvas_get_retainedpart(cv))
	    Destroy_Raster(canvas_get_retainedpart(cv));
	canvas_set_retainedpart(cv, 0);
    }
    return;
}

    /*************************************************************/
    /*************************************************************/
    /* Visible and Drawable Procedures -- procedure concerned    */
    /*     with manipulating the visibles, drawables, and raster */
    /*     clips of a canvas                                     */
    /*************************************************************/
    /*************************************************************/

/*
 * Invalidate the clip cache information for canvas cv and its descendants
 *	NOTE that even though the validclips flag is in the orphan_canvas 
 *	structure, it's only legal to pass in a rooted_canvas pointer.
 *	When a canvas is invalidated, it will be "validated" (its
 *	raster clips will be calculated) from its visible and drawable
 *	shapes the next time it is drawn to by the client.
 */
void
cv_invalidate_clip(cv, include_opaque)
    register RCANVAS cv;
    int include_opaque;
{
    register RCANVAS child;

    assert(cv->type != orphan_canvas_type);
    canvas_set_validclips(cv, 0);
    canvas_set_retainedclipnotempty(cv, 1); /* Safety. */
    for (child = rcanvas_of(cv->topchild); child; 
			child = rcanvas_of(child->prev))
	if (child->transparent || include_opaque) {
	    assert (rcanvas_of(child->parent) == cv);
	    cv_invalidate_clip(child, include_opaque);
	}
}

/*
 * This proc subtracts away the children of cv from shape.
 * Note that shape is modified.
 */
static void
cv_subtract_opaque_children(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    RCANVAS child;
    for (child = rcanvas_of(cv->topchild);
	child && !Get_Shape(shape, SHAPE_EMPTY);
	child = rcanvas_of(child->prev)) {

        if (child->mapped) {
            if (child->transparent) { /* only clip out opaque children */
		SHAPE temp = Copy_Shape(&child->outerclip, NULL,
				-canvas_get_x(child), -canvas_get_y(child));
		cv_subtract_opaque_children(child, temp);
		Translate_Shape(temp,
			canvas_get_x(child), canvas_get_y(child));
		Differ_Shape(&child->outerclip, temp, temp);
		Differ_Shape(shape, temp, shape);
		Destroy_Shape(temp);
	    } else
		Differ_Shape(shape, &child->outerclip, shape);
	}
    }
}

/*
 * This procs assumes that cv is transparent.  The opaque children
 * are intersected with shape and that shape is returned.  Note that
 * shape is modified. shape is in cv's coordinate system.
 */
SHAPE
cv_only_opaque_children(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    static Static_Obj(temp, static struct class_SHAPE);
    static int init;

    if (init == 0) {
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	init = 1;
    }
    Copy_Shape(shape, &temp, 0, 0);
    cv_subtract_opaque_children(cv, &temp);
    Differ_Shape(shape, &temp, shape);
    return shape;
}

/*
 * This proc subtracts away the older siblings of cv from shape. shape is
 * returned.  Note that shape is modified.
 */
static SHAPE 
cv_subtract_opaque_siblings(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    int x, y;
    RCANVAS p;

    if (is_ref_zero(cv->parent))
	return shape;
    p = rcanvas_of(cv->parent);
    if (p->allchildrendisjoint)
	return shape;
    Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
    for (p = rcanvas_of(cv->next); p; p = rcanvas_of(p->next)) {
        if (p->mapped) {
            if (p->transparent == 0) {
                if (Overlap_Shape(shape, &p->outerclip))
                    Differ_Shape(shape, &p->outerclip, shape);
            } else {
		static Static_Obj(temp, static struct class_SHAPE);
		static int init;

		if (init == 0) {
		    Static_Shape(&temp, SHAPE_GENERIC, 0);
		    init = 1;
		}

		Copy_Shape(&p->outerclip, &temp,
		     -canvas_get_x(p),
                     -canvas_get_y(p));
		cv_only_opaque_children(p, &temp);
		Translate_Shape(&temp,
		    canvas_get_x(p),
                    canvas_get_y(p));
		if (Overlap_Shape(shape, &temp))
                    Differ_Shape(shape, &temp, shape);
            }
        }
    }
    Translate_Shape(shape, -canvas_get_x(cv), -canvas_get_y(cv));
    return shape;
}

/* 
 * The shape returned is in the canvases's coordinate system.
 * This proc figures the visible part for a canvas.  The canvas
 * may be mapped or not.
 */
SHAPE
cv_figure_visible_part(cv, clipChildren, clipBorder, clientShape)
    RCANVAS cv;
    int clipChildren, clipBorder;
    SHAPE clientShape;
{
    SHAPE shape;

    if (clientShape)
        shape = clientShape;
    else
        shape = Create_Shape(SHAPE_GENERIC, 0);

    /*************************************************************/
    /* If not mapped, return null                                */
    /*************************************************************/

    if (canvas_get_mapped(cv) == 0) {
	Box_Shape(shape, 0, 0, 0, 0);
        return shape;
    }

    /*************************************************************/
    /* If cv->visible isn't cached, cache it                     */
    /*************************************************************/

    if (cv->visibleValid == 0) {
	cv->visibleValid = 1;
	if (!is_ref_zero(cv->parent)) {
	    cv_figure_visible_part(rcanvas_of(cv->parent), 0, 1, &cv->visible);
	    Intersect_Shape(&cv->visible, &cv->outerclip, &cv->visible);
	    Translate_Shape(&cv->visible,
		-canvas_get_x(cv),
		-canvas_get_y(cv));
	    cv_subtract_opaque_siblings(cv, &cv->visible);
	    Translate_Shape(&cv->visible,
		canvas_get_x(cv),
		canvas_get_y(cv));
	} else { /* no need to translate */
	    Copy_Shape(&cv->outerclip, &cv->visible, 0, 0);
	}
    }

    /*************************************************************/
    /* Return visible (translated) if that's what's wanted       */
    /*************************************************************/

    if (clipChildren == 0 || is_ref_zero(cv->topchild)) {
	if (clipBorder && cv->innerclip) {
	    Intersect_Shape(&cv->visible, cv->innerclip, shape);
	    Translate_Shape(shape,
		-canvas_get_x(cv), -canvas_get_y(cv));
	} else {
	    Copy_Shape(&cv->visible, shape,
		-canvas_get_x(cv), -canvas_get_y(cv));
	}
	return shape;
    }

    /*************************************************************/
    /* If cv->drawable isn't cached, cache it                    */
    /*************************************************************/

    if (cv->drawableValid == 0) {
	cv->drawableValid = 1;
	if (cv->drawable == 0)
	    cv->drawable = Create_Shape(SHAPE_GENERIC, 0);
	if (cv->innerclip) {
	    Intersect_Shape(&cv->visible, cv->innerclip, cv->drawable);
	    Translate_Shape(cv->drawable, -canvas_get_x(cv),
		-canvas_get_y(cv));
	} else
	    Copy_Shape(&cv->visible, cv->drawable,
		-canvas_get_x(cv), -canvas_get_y(cv));
	cv_subtract_opaque_children(cv, cv->drawable);
	Translate_Shape(cv->drawable, canvas_get_x(cv), canvas_get_y(cv));
    }

    /*************************************************************/
    /* Return drawable (translated)                              */
    /*************************************************************/

    if (clipBorder || cv->innerclip == 0) {
	return(Copy_Shape(cv->drawable, shape,
	-canvas_get_x(cv), -canvas_get_y(cv)));
    } else {
	Differ_Shape(&cv->outerclip, cv->innerclip, shape);
	Intersect_Shape(shape, &cv->visible, shape);
	Union_Shape(shape, cv->drawable, shape);
	Compress_Shape(shape);
	Translate_Shape(shape, -canvas_get_x(cv),
	-canvas_get_y(cv));
	return shape;
    }
}

/*
 * Add savebackCV to cv's saveback list.  This proc gets called when
 * a SaveBehind window is going up.
 */
void 
cv_addsavebackrecord(cv , savebackCV)
    RCANVAS cv;
    RCANVAS savebackCV;
{
    struct cs_savebacklist* p;
    qtalloc(p, (struct cs_savebacklist*));
    p->next = cv->oldvalidsavebacks;
    assign_ref(p->cv, savebackCV);
    cv->oldvalidsavebacks = p;
    return;
}

/*
 * Blindly save toSave screen bits to the canvas cv.  toSave is in its
 * parent's coordinate system.  it is not guaranteed to be within cv's
 * shape.  This procedure gets called when a retained canvas is covered
 * up for one reason or another.
 */
int
cv_save_to_retained(cv, toSave)
    RCANVAS cv;
    SHAPE toSave;
{
    extern int firsttimethrudamage;
    CONTEXT scratch = cv->screeninfo->scratchgc;
    RASTER screen = cv->screenpart;
    POINT_2D pt;
    static Static_Obj(shape, static struct class_SHAPE);
    static int init;

    firsttimethrudamage = 1; /* reset this flag */
    if (init == 0) {
	Static_Shape(&shape, SHAPE_GENERIC, 0);
	init = 1;
    }

    if (cv->retainedpart == 0)
	cv_create_memoryraster(cv);
    Intersect_Shape(&cv->visible, toSave, &shape);
    Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, (SHAPE)0);
    Set_Context(scratch, CTX_RASTER, canvas_get_retainedpart(cv));
    /* Translate shape to local coordinates */
    Translate_Shape(&shape, -canvas_get_x(cv), -canvas_get_y(cv));
    Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, 0, 0));
    Display_Raster(screen, scratch, &shape);
    Set_Context(scratch, CTX_RASTER, cv->screeninfo->display);
}

/*
 * cv and its children starting with affectedchild are about to
 * be covered up by the shape "shape," of the canvas toAppear.
 * Retained canvases have their bits saved, and all the canvases
 * have their visible and drawable paths updated using the 
 * sibling by sibling method.  This proc alters shape, but does
 * not consume it.  shape doesn't have to be within cv's shape.
 * shape is in cv's coordinate system.  This procedure is typically
 * called by cv_save_sibs.
 */
static void
cv_saveTree(cv, affectedchild, prevCanvas, shape, toAppear, saveback, changeVstate)
    RCANVAS	cv, affectedchild, prevCanvas, toAppear;
    SHAPE 	shape;
    int		saveback, changeVstate; 
{
    RCANVAS child, start, flagCanvas;
    SHAPE original;
    
    child = affectedchild;
    flagCanvas = prevCanvas;
    while (child) {
        for (; child && (child != flagCanvas);child = rcanvas_of(child->prev)) {
            if (child->mapped && child != toAppear &&
                Overlap_Shape(shape, &child->visible)) {
	        if (is_ref_zero(child->topchild)) {
	       	    /* invalidate the canvas */
	            canvas_set_validclips(child, 0);
	            canvas_set_retainedclipnotempty(child, 1);
	       	    /* deal with retained and saveback canvases */
		    if (child->transparent == 0) {
		        if (child->retained)
			    cv_save_to_retained(child, shape);
		        if (saveback)
		    	    cv_addsavebackrecord(child, toAppear);
		    }
		    /* update the visible parts no need to check marked */
		    Differ_Shape(&child->visible, shape, &child->visible);
		    if (changeVstate)
		        cv_figurevisibility(child, 1, 0);
                    else
		        child->mark3 = 1;
		    if (child->drawableValid)
		        Differ_Shape(child->drawable, shape, child->drawable);
	        } else { /* recurse */
	            SHAPE childShape = Copy_Shape(shape, NULL,
		    -canvas_get_x(child), -canvas_get_y(child)); 
 
                    if (child->mark1 == 1) {
                        for (start = rcanvas_of(child->topchild);
                            start && (start->mark1 == 0);
                            start = rcanvas_of(start->prev));
                        if (start && (start == toAppear) && flagCanvas)
                            cv_saveTree(child, start, flagCanvas,
                            childShape, toAppear, saveback, 1);
                        else if (start)
                            cv_saveTree(child, start, flagCanvas,
                            childShape, toAppear, saveback, changeVstate);
                        else
                            cv_saveTree(child, rcanvas_of(child->topchild), flagCanvas,
                            childShape, toAppear, saveback, changeVstate);
                    } else
                        cv_saveTree(child, rcanvas_of(child->topchild), flagCanvas,
                        childShape, toAppear, saveback, changeVstate);
                    
		    Destroy_Shape(childShape);
	        }
	    } else
                child->mark3 = 0;
        }
        if (child) {
            changeVstate = 0;
            flagCanvas = 0; 
        }
    }
    /*  All of the younger siblings have been updated; now get the parent */
    Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
    /* invalidate the canvas */
    canvas_set_validclips(cv, 0);
    canvas_set_retainedclipnotempty(cv, 1);
    /* deal with retained and saveback canvases */
    if (cv->transparent == 0) {
        if (cv->retained) {
           if (cv->drawableValid) {
	       SHAPE toSave = Create_Shape(SHAPE_GENERIC, 0);
	       Intersect_Shape(shape, cv->drawable, toSave);
	       if (cv->innerclip) {
		   SHAPE border = Create_Shape(SHAPE_GENERIC, 0);
		   Intersect_Shape(shape, &cv->visible, border);
		   Differ_Shape(border, cv->innerclip, border);
		   Union_Shape(toSave, border, toSave);
		   Destroy_Shape(border);
	       }
	       cv_save_to_retained(cv, toSave);
	       Destroy_Shape(toSave);
	   } else
	       cv_save_to_retained(cv, shape);
	}
	if (saveback) /* a saveback canvas is being mapped */
	    cv_addsavebackrecord(cv, toAppear);
    }
    /* update the drawable parts */
    if (cv->drawableValid)
        Differ_Shape(cv->drawable, shape, cv->drawable);

    /* Don't update the visible of the parent of the canvas that */
    /* is moving or being mapped or whatever, but update all the */
    /* other visibles.                                           */
    if (cv->mark1 == 0) {
	Differ_Shape(&cv->visible, shape, &cv->visible);
	if (changeVstate)
	    cv_figurevisibility(cv, 1, 0);
        else
            cv->mark3 = 1;
    }
}

/*
 * The canvas cv is about to appear.  cv's younger siblings are
 * about to be covered up by the path, vp.  Retained canvases have
 * their bits saved, and all the canvases have their visible and
 * drawable paths updated.  cv's younger siblings are updated;
 * retained sibs have the right parts saved. parent may be transparent.
 * vp is in its parent's coordinate system.  This procedure is called
 * directly from cv_map and from a few other places.
 */
void
cv_save_sibs(cv, flagCanvas, vp, savebacks, changeVstate)
    RCANVAS cv, flagCanvas;
    SHAPE vp;
    int savebacks, changeVstate;
{
    static SHAPE shape;
    RCANVAS oldpar, parent, affectedchild;

    /*************************************************************/
    /* Set up some variables; give parent a drawable if it       */
    /* doesn't have one.                                         */
    /*************************************************************/

    oldpar = parent = rcanvas_of(cv->parent);
    affectedchild = rcanvas_of(cv->prev);

    /* update parent drawable */
    if (parent->drawableValid == 0) {
        parent->drawableValid = 1;
        if (parent->innerclip) {
            Intersect_Shape(&parent->visible, parent->innerclip,
            parent->drawable);
            Translate_Shape(parent->drawable, -canvas_get_x(parent),
            -canvas_get_y(parent));
        } else
            parent->drawable = Copy_Shape(&parent->visible, parent->drawable,
            -canvas_get_x(parent), -canvas_get_y(parent));
        cv_subtract_opaque_children(parent, parent->drawable);
        Translate_Shape(parent->drawable, canvas_get_x(parent),
        canvas_get_y(parent));
    }

    /*************************************************************/
    /* Find the right starting branch.  Mark parent and          */
    /* transparent ancestors that shouldn't have visible parts   */
    /* updated.  Transparent parents must be visited, since cv   */
    /* could cover up the younger sibling of its transparent     */
    /* parent (if its parent was transparent).                   */
    /*************************************************************/

    if (shape == 0)
	shape = Create_Shape(SHAPE_GENERIC, 0);
    Copy_Shape(vp, shape, 0, 0);
    parent->mark1 = 1;
    cv->mark1 = 1;

    if (parent->transparent) {
	while (parent != rcanvas_of(parent->opaqueparent)) {
	    Translate_Shape(shape,
		canvas_get_x(parent),
		canvas_get_y(parent));
	    affectedchild = parent;
	    parent = rcanvas_of(parent->parent);
	    parent->mark1 = 1;
	}
	changeVstate = 0;
    }

    /*************************************************************/
    /* Save and update the canvases that need it                 */
    /*************************************************************/

    cv_saveTree(parent, affectedchild, flagCanvas, shape, cv, savebacks, changeVstate);

    /*************************************************************/
    /* Unmark marked canvases                                    */
    /*************************************************************/

    cv->mark1 = 0;
    oldpar->mark1 = 0;
    if (oldpar->transparent) {
	while (oldpar != rcanvas_of(oldpar->opaqueparent)) {
	    oldpar = rcanvas_of(oldpar->parent);
	    oldpar->mark1 = 0;
	}
    }
}

/*
 * This procedure gets called when a saveback canvas goes down.
 * 1 in savebackCV->saveback implies a normal saveback restore.
 * -1 in savebackCV->saveback implies a covered-up (the save
 * saveback canvas isn't fully visible) restore.  If the saveback
 * isn't found, the bits must restored another way (by a retained
 * part or by damage).
 */
int 
cv_findSaveback(cv, savebackCV, saveback)
    RCANVAS cv;
    RCANVAS savebackCV;
    int saveback;
{
    int found = 0;
    struct cs_savebacklist *p, *old;
    REF target;

    assign_ref(target, savebackCV);
    for (p = cv->oldvalidsavebacks; p; p = p->next) {
        if (equal_ref(p->cv, target))
	    found = saveback;
    }
    if (found == 1) { /* normal case */
        if (equal_ref(cv->oldvalidsavebacks->cv, target)) {
            p = cv->oldvalidsavebacks;
            cv->oldvalidsavebacks = cv->oldvalidsavebacks->next;
            pfree(p);
        } else {
            for (p = cv->oldvalidsavebacks; p && p->next; p = p->next) {
                if (equal_ref(p->next->cv, target)) {
                    old = p->next;
                    p->next = p->next->next;
                    pfree(old);
                    break;
                }
            }
        }
	return 0; /* normal case; cv needs no further damage */
    }
    if (found == -1) { /* covered-up case */
	cv_clearsavebacks(cv);
	/* cv needs no further damage, but any other savebacks */
	/* that are over this canvas will not be able to       */
	/* simply restore the bits.                             */
	return 0;
    }
    /* The saveback that was being unmapped from over this canvas */
    /* was not found.  This canvas will need damage or a restore  */
    /* from its retained part for it to be repaired normally.     */
    return 1;
}

/*
 * Blindly restore toRestore cv bits to the screen.  toRestore is in cv's
 * parent's coordinate system.  it is not guaranteed to be within cv's
 * shape.
 */
void
cv_restore_from_retained(cv, toRestore, clip)
    RCANVAS cv;
    SHAPE toRestore;
    int clip;
{
    extern int firsttimethrudamage;
    CONTEXT scratch = cv->screeninfo->scratchgc;
    POINT_2D pt;
    static Static_Obj(shape, static struct class_SHAPE);
    static int init;
    int opg;
    RASTER raster;

    firsttimethrudamage = 1;  /* reset this cache flag */
    if (init == 0) {
	Static_Shape(&shape, SHAPE_GENERIC, 0);
	init = 1;
    }

    if (clip) {
        Intersect_Shape(&cv->visible, toRestore, &shape);
    } else {
	Copy_Shape(toRestore, &shape, 0, 0);
    }
    Translate_Shape(&shape, -canvas_get_x(cv), -canvas_get_y(cv));
    if (cv->retainedpart == 0)
	cv_create_memoryraster(cv);
    Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,
	canvas_get_screenposx(cv), canvas_get_screenposy(cv)));
    raster = Get_Context(scratch, CTX_RASTER);
    opg = Get_Raster(raster, RAS_PLNGRP);
    Set_Raster(raster, RAS_PLNGRP, Get_Raster(cv->screenpart, RAS_PLNGRP));
    Display_Raster(canvas_get_retainedpart(cv), scratch, &shape);
    Set_Raster(raster, RAS_PLNGRP, opg);

}

/*
 * Add damage to cv. damage is in cv's parent's coordinate system.
 * It is not guaranteed to be within cv's shape. cv may not be mapped.
 * REMIND:  Calling xcs_paint may result in too deep a call stack
 * (> 5) for SPARCS.  This may need to be fixed.
 */
void
cv_add_damage(cv, damage, clip, trustme)
    RCANVAS cv;
    SHAPE damage;
    int clip, trustme;
{
    extern void (*cv_enqueueDamageEvent) ();
    extern int global_damage_interest;
    extern int cv_interested_in();
    REF	cvref;
    static Static_Obj(temp, static struct class_SHAPE);
    static int init;

    if (init == 0) {
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	init = 1;
    }
    if (Get_Shape(damage, SHAPE_EMPTY))
	return;

    assign_ref(cvref, cv);
    if (clip) {
        Intersect_Shape(&cv->outerclip, damage, &temp);
        if (Get_Shape(&temp, SHAPE_EMPTY))
            return;
        else if (cv->visibleValid) {
            Intersect_Shape(&cv->visible, &temp, &temp);
            if (Get_Shape(&temp, SHAPE_EMPTY)) {
                if (!is_ref_zero(cv->opaqueparent)) {
                    RCANVAS opaque = rcanvas_of(cv->opaqueparent);
                    if (opaque->oldvalidsavebacks)
                        cv_clearsavebacks(opaque);
                } else if (cv->oldvalidsavebacks)
                    cv_clearsavebacks(cv);
                return;
            }
        }
        Translate_Shape(&temp, -canvas_get_x(cv),
        -canvas_get_y(cv));
    } else
        (void)Copy_Shape(damage, &temp, -canvas_get_x(cv),
        -canvas_get_y(cv));

#ifndef NEWS_ONLY
    {
    extern void	xcs_paint();
    if (cv->xwindowstuff) /* paint the background for X windows */
	xcs_paint(cvref, cv, &temp, trustme);
    }
#endif

    if (global_damage_interest || cv_interested_in(cvref, &damage_keyword)
	|| cv->xwindowstuff == 0)
	if (cv->damage == 0) {
            cv->damage = Create_Shape(SHAPE_GENERIC, 0);
	    Copy_Shape(&temp, cv->damage, 0, 0);
            (*cv_enqueueDamageEvent)(cv);
        } else
	    Union_Shape(cv->damage, &temp, cv->damage);
    else if (cv->xwindowstuff && cv->damage) {
	Destroy_Shape(cv->damage);
	cv->damage = 0;
    }
}

static void
cv_recfigvis(cv)
    RCANVAS 	cv;
{
    RCANVAS	i;

    if (cv->mark3) {
        cv->mark3 = 0;
        cv_figurevisibility(cv, 1, 0);
    }
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) {
	 if (i->mark1 || i->mark3)
             cv_recfigvis(i);
    }
}

/*
 * The canvas cv and its children starting with affectedchild are
 * about to be uncovered by the shape "shape," of the canvas
 * toDisappear.  Retained canvases have their bits restored,
 * and all the canvases have their visible and drawable paths updated.
 * This proc consumes shape.  shape is guaranteed to be within cv's shape.
 * shape is in cv's coordinate system.
 */
static void
cv_restoreTree(cv, affectedchild, shape, toDisappear, saveback, firstPass, justDamage)
    RCANVAS 	cv;
    RCANVAS	affectedchild;
    RCANVAS	toDisappear;
    SHAPE 	shape;
    int		saveback, firstPass, justDamage;
{
    RCANVAS child, start;
    static SHAPE temp;
    SHAPE border = 0;
    int leaf = 0;

    if (temp == 0)
	temp = Create_Shape(SHAPE_GENERIC, 0);

    /* update the visible parts; check for marked */
    if ((cv->mark1 == 0) && !justDamage) {
        Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
	Union_Shape(&cv->visible, shape, &cv->visible);
	Compress_Shape(&cv->visible);
        cv->mark3 = 0;
        cv_figurevisibility(cv, 1, 0);
        Translate_Shape(shape, -canvas_get_x(cv), -canvas_get_y(cv));
    }
    if (cv->innerclip && affectedchild) { /* add the border in later */
	border = Copy_Shape(cv->innerclip, NULL,
		 -canvas_get_x(cv), -canvas_get_y(cv));
	Differ_Shape(shape, border, border);
	Differ_Shape(shape, border, shape);
    }
    for (child = affectedchild; child; child = rcanvas_of(child->prev)) {
	if (child->mapped && child != toDisappear && 
            !Get_Shape(shape, SHAPE_EMPTY) && Overlap_Shape(shape, &child->outerclip)) {
	    if (is_ref_zero(child->topchild)) {
	        /* invalidate the canvas */
		if (!justDamage) {
    	       	    canvas_set_validclips(child, 0);
		    canvas_set_retainedclipnotempty(child, 1);
	       	    /* update the visible parts no need to check marked */
		    Intersect_Shape(&child->outerclip, shape, temp);
	            Union_Shape(&child->visible, temp, &child->visible);
		    Compress_Shape(&child->visible);
                    child->mark3 = 0;
	            cv_figurevisibility(child, 1, 0);
		    if (child->drawableValid) {
		        Intersect_Shape(shape, inoutclip(child), temp);
		        Union_Shape(child->drawable, temp, child->drawable);
		        Compress_Shape(child->drawable);
		    }
		}
		/* deal with retained and saveback canvases */
		if (child->transparent == 0) {
		    int needTheBits = 1;
		    if (saveback)
		    	needTheBits = cv_findSaveback(child, toDisappear, saveback);
		    if (needTheBits) {
                        mpg_prep_all(child, shape, 1);
		    	if (child->retained && !justDamage)
			    cv_restore_from_retained(child, shape, 1);
			else
			    cv_add_damage(child, shape, 1, 1);
		    }
		}
		leaf = 1;
	    } else {
	        SHAPE childShape = Create_Shape(SHAPE_GENERIC, 0);
	        Intersect_Shape(shape, &child->outerclip, childShape);
	        Translate_Shape(childShape, -canvas_get_x(child), -canvas_get_y(child));
                    
		if (child->mark1 == 1) {
                    for (start = rcanvas_of(child->topchild);
                        start && (start->mark1 == 0); start = rcanvas_of(start->prev));
                    if (start)
                        cv_restoreTree(child, start,
                        childShape, toDisappear, saveback, firstPass, justDamage);
                    else
                        cv_restoreTree(child, rcanvas_of(child->topchild),
                        childShape, toDisappear, saveback, firstPass, justDamage);
                } else
                    cv_restoreTree(child, rcanvas_of(child->topchild),
                    childShape, toDisappear, saveback, firstPass, justDamage);
		  
	    	Destroy_Shape(childShape);
	    }
	    /* update shape */
	    if (child->transparent && !leaf) {
	    	SHAPE chopper = Create_Shape(SHAPE_GENERIC, 0);
	        Intersect_Shape(shape, &child->visible, chopper);
		Translate_Shape(chopper,  -canvas_get_x(child), -canvas_get_y(child));
		cv_only_opaque_children(child, chopper);
		Translate_Shape(chopper, canvas_get_x(child), canvas_get_y(child));
		Differ_Shape(shape, chopper, shape);
		Destroy_Shape(chopper);
	    } else if (!child->transparent)
	    	Differ_Shape(shape, &child->visible, shape);
        } else if (!firstPass && !justDamage && (child->mark1 || child->mark3) &&
	    child->mapped && (child != toDisappear))
            cv_recfigvis(child);
    }

    /* The siblings of toDisappear have been handled; now */
    /* update the parent canvas cv.                       */
    if (!Get_Shape(shape, SHAPE_EMPTY) || border) {
        Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
	/* invalidate the canvas */
	if (!justDamage) {
	    canvas_set_validclips(cv, 0);
	    canvas_set_retainedclipnotempty(cv, 1);
	    if (cv->drawableValid) {
	        Union_Shape(cv->drawable, shape, cv->drawable);
	        Compress_Shape(cv->drawable);
	    }
	}
	/* deal with retained and saveback canvases */
	 if (border) { /* add the border back in; add it to cv */
	    Translate_Shape(border, canvas_get_x(cv), canvas_get_y(cv));
	    Union_Shape(shape, border, shape);
	    Destroy_Shape(border);
	}
	if (cv->transparent == 0) {
	    int needTheBits = 1;
	    if (saveback)
	        needTheBits = cv_findSaveback(cv, toDisappear, saveback);
	    if (needTheBits) {
		mpg_prep_all(cv, shape, 0);
		if (cv->retained && !justDamage)
		    cv_restore_from_retained(cv, shape, 0);
		else
		    cv_add_damage(cv, shape, 0, 1);
	    }
	}
    }
}

/*
 * cv and its children are about to be uncovered by the shape, vp.
 * Retained canvases have their bits restored, and all the canvases
 * have their visible and drawable paths updated using the sibling by
 * sibling method (unions). cv's parent may be transparent.  vp is in
 * cv's parent's coordinate system.
 */
void
cv_restore_sibs(cv, affectedchild, vp, savebacks, firstPass, justDamage)
    RCANVAS cv, affectedchild;
    SHAPE vp;
    int savebacks, firstPass, justDamage;
{
    static SHAPE shape;
    RCANVAS oldpar, parent;

    /*************************************************************/
    /* Set up some variables                                     */
    /*************************************************************/

    oldpar = parent = rcanvas_of(cv->parent);

    /*************************************************************/
    /* Find the right starting branch.  Mark parent and          */
    /* transparent ancestors that shouldn't have visible parts   */
    /* updated.                                                  */
    /*************************************************************/

    if (shape == 0)
	shape = Create_Shape(SHAPE_GENERIC, 0);
    shape = Copy_Shape(vp, shape, 0, 0);
    parent->mark1 = 1;
    cv->mark1 = 1;

    if (parent->transparent) {
	while (parent != rcanvas_of(parent->opaqueparent)) {
	    Translate_Shape(shape,
		canvas_get_x(parent),
		canvas_get_y(parent));
	    affectedchild = parent;
	    parent = rcanvas_of(parent->parent);
	    parent->mark1 = 1;
	}
    }

    /*************************************************************/
    /* Restore and update the canvases that need it.  Note that  */
    /* the saveback code could be a lot smarter by restoring     */
    /* clips.  But there is no need to implement something quite */
    /* that complex and I have not done it.                      */
    /*************************************************************/

    cv_restoreTree(parent, affectedchild, shape, cv, savebacks, firstPass, justDamage);

    /*************************************************************/
    /* Unmark marked canvases                                    */
    /*************************************************************/

    cv->mark1 = 0;
    oldpar->mark1 = 0;
    if (oldpar->transparent) {
	while (oldpar != rcanvas_of(oldpar->opaqueparent)) {
	    oldpar = rcanvas_of(oldpar->parent);
	    oldpar->mark1 = 0;
	}
    }
}

/*
 * This proc returns 1 if shape is a different size than the size
 * of the raster.  Otherwise, it returns 0.  This is used so that
 * it is possible to the RAS_CLIP for some rasters to 0, when
 * the calculated clip shape is the same size as the raster.
 */
static int
cv_meaningfulclip(shape, raster)
    SHAPE shape;
    RASTER raster;
{
    if (!Get_Shape(shape, SHAPE_RECT))
        return 1;
    if (Get_Raster(raster, RAS_WIDTH)
	== (Get_Shape(shape, SHAPE_XMAX) - Get_Shape(shape, SHAPE_XMIN))
        && Get_Raster(raster, RAS_HEIGHT)
	== (Get_Shape(shape, SHAPE_YMAX) - Get_Shape(shape, SHAPE_YMIN)))
        return 0;
    else
        return 1;
}

/*
 * This proc assumes that clip is the clip shape of a Shapes context.
 * Later this proc will compute the nonvisible part of a canvas as
 * being outerclip - vp.  This will be used for retained rasters.
 * Note that for transparent canvases, this should be intersected against
 * the opaque parent's outerclip.
 */
void
cv_validate_clip(cv, gcdrawthrough, gcpaintouter, savesavebacks)
    RCANVAS cv;
    int gcdrawthrough;
    int gcpaintouter;
    int savesavebacks;
{
#ifdef OWGX_OPTO_DAMAGE
    static Static_Obj(cp, static struct class_SHAPE);	/* clip part */
#endif /* OWGX_OPTO_DAMAGE */

    static Static_Obj(vp, static struct class_SHAPE);	/* visible part */
    static int init;

    assert(cv->type != orphan_canvas_type);

    if (cv->retained && canvas_get_retainedpart(cv) == 0)
        cv_create_memoryraster(cv);

    /* Do we even need to validate the raster clips? */

    if (canvas_get_drawthrough(cv) == gcdrawthrough &&
	canvas_get_validclips(cv))
	return;

    /* vp is now created */
    if (init == 0) {
	Static_Shape(&vp, SHAPE_GENERIC, 0);

#ifdef OWGX_OPTO_DAMAGE 
	Static_Shape(&cp, SHAPE_GENERIC, 0);
#endif /*OWGX_OPTO_DAMAGE*/

	init = 1;
    }
    (void)cv_figure_visible_part(cv, ((gcdrawthrough)?0:1),
    ((gcpaintouter)?0:1), &vp);

#ifdef OWGX_OPTO_DAMAGE
    if (minimize_exposure && cv_has_mpg(cv)) {
        cv_figure_clip_part(cv, ((gcdrawthrough)?0:1),
        ((gcpaintouter)?0:1), &cp);
    }
#endif /*OWGX OPTO_DAMAGE*/

    /* look at cv->globalclip */
    if (rcanvas_of(cv->opaqueparent)->globalclip) {
        SHAPE gp = rcanvas_of(cv->opaqueparent)->globalclip;
        if (cv->transparent) {
	    RCANVAS i;
	    int dx = 0;
	    int dy = 0;
	    for (i = cv; i && i != rcanvas_of(cv->opaqueparent);
			 i = rcanvas_of(i->parent)) {
		dx += canvas_get_x(i);
		dy += canvas_get_y(i);
	    }
	    gp = Copy_Shape(gp, NULL, -dx, -dy);
        } else
            Use_Obj(gp);
	Intersect_Shape(&vp, gp, &vp);

#ifdef OWGX_OPTO_DAMAGE
	if (minimize_exposure && cv_has_mpg(cv)) {
	    Intersect_Shape(&cp, gp, &cp);
	}
#endif /* OWGX_OPTO_DAMAGE */

	Destroy_Shape(gp);
    }
    if (canvas_get_screenpart(cv)) {
	SHAPE shapetemp;

#ifdef OWGX_OPTO_DAMAGE
	if (minimize_exposure && cv_has_mpg(cv)) {
	    shapetemp = cv_meaningfulclip(&cp, canvas_get_screenpart(cv))?
	    Copy_Shape(&cp, NULL, canvas_get_screenposx(cv),
	    canvas_get_screenposy(cv)):0;
	} else {
	    shapetemp = cv_meaningfulclip(&vp, canvas_get_screenpart(cv))?
	    Copy_Shape(&vp, NULL, canvas_get_screenposx(cv),
	    canvas_get_screenposy(cv)):0;
	}
#else /* OWGX_OPTO_DAMAGE */
        shapetemp = cv_meaningfulclip(&vp, canvas_get_screenpart(cv))?
        Copy_Shape(&vp, NULL, canvas_get_screenposx(cv),
        canvas_get_screenposy(cv)):0;
#endif /* OWGX_OPTO_DAMAGE */

	Set_Raster(canvas_get_screenpart(cv), RAS_CLIP_AREA, shapetemp);
	
	if (shapetemp)
	    Destroy_Shape(shapetemp);
    }
    if (canvas_get_retainedpart(cv)) {
        SHAPE retainedClip = Create_Shape(SHAPE_GENERIC, 0);
	Translate_Shape(&vp, canvas_get_x(cv), canvas_get_y(cv));
	Differ_Shape((gcpaintouter || cv->innerclip == 0)?
	&cv->outerclip:cv->innerclip, &vp, retainedClip);
	Translate_Shape(retainedClip, -canvas_get_x(cv), -canvas_get_y(cv));
	if (cv->transparent ||
	    cv_meaningfulclip(retainedClip, canvas_get_retainedpart(cv))) {
            if (cv->transparent) { /* must clip against opaque parent */
                RCANVAS i;
                for (i = cv; i && i != rcanvas_of(cv->opaqueparent); 
		    i = rcanvas_of(i->parent)) {
		    Translate_Shape(retainedClip, canvas_get_x(i),
		    canvas_get_y(i));
        	    Intersect_Shape(retainedClip, &i->outerclip,
        	    retainedClip);
                }
                Translate_Shape(retainedClip,
		canvas_get_x(rcanvas_of(cv->opaqueparent)),
		canvas_get_y(rcanvas_of(cv->opaqueparent)));
                
		Intersect_Shape(retainedClip,
	        &rcanvas_of(cv->opaqueparent)->outerclip, retainedClip);
                
                Translate_Shape(retainedClip,
	        -canvas_get_x(rcanvas_of(cv->opaqueparent)),
		-canvas_get_y(rcanvas_of(cv->opaqueparent)));
            } 
	    canvas_set_retainedclipnotempty(cv,
	    !Get_Shape(retainedClip, SHAPE_EMPTY));

            Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, retainedClip);
            Destroy_Shape(retainedClip);
	} else {
	    Destroy_Shape(retainedClip);
	    Set_Raster(canvas_get_retainedpart(cv), RAS_CLIP_AREA, 0);
	    canvas_set_retainedclipnotempty(cv, 1);
	}
    }

    /* Mark this canvas as having valid clips, and update the */
    /* drawthrough state. */
    canvas_set_validclips(cv, 1);
    canvas_set_drawthrough(cv, gcdrawthrough);
    /* savesavebacks will be 0 most of the time.  It will only */
    /* not be 0 when window-grabbed windows are around.        */
    if (savesavebacks == 0 || (savesavebacks == 2 &&
	sh_wg_save_under_need_damage(canvas_get_screenpart(cv))))
	if (!is_ref_zero(cv->opaqueparent)) {
	    RCANVAS opaque = rcanvas_of(cv->opaqueparent);
	    if (opaque->oldvalidsavebacks)
		cv_clearsavebacks(opaque);
	} else if (cv->oldvalidsavebacks)
	    cv_clearsavebacks(cv);
    /* for savesavebacks == 1, don't clear the savebacks */
    /* If this canvas is retained, the retained part might not be valid */
    if (cv->transparent) {
	RCANVAS opaque = rcanvas_of(cv->opaqueparent);
	opaque->complete = 0;
    }
    cv->complete = 0;
}

/*
 * This is a debugging routine called by the PostScript operator
 * verifytree  (cv verifytree -- <true or false>).  If true
 * is returned, everything is ok.  If false is returned, some
 * visible or drawable is wrong.
 *
 * REMINDJDN
 * I'm not real clear on why cv->visible and cv->drawable are
 * changed if this is just a debugging test routine.
 * Since I couldn't assign the new SHAPE directly to cv->visible
 * or cv->drawable, I now copy the shape.
 */
int
cs_treevalid(cv)
    RCANVAS cv;
{
    RCANVAS child;
    SHAPE temp;
    int valid, found;
    int screenx, screeny, x, y;

    valid = 0;
    if (cv->mapped) {
	if (cv->visibleValid == 0)
	    valid = 1;
	if (cv->visibleValid) {
	    SHAPE visible = Copy_Shape(&cv->visible, NULL, 0, 0);
	    cv->visibleValid = 0;
	    temp = cv_figure_visible_part(cv, 0, 0, 0);
	    Differ_Shape(visible, &cv->visible, temp);
	    if (!Get_Shape(temp, SHAPE_EMPTY))
		valid = 2;
	    Differ_Shape(&cv->visible, visible, temp);
	    if (!Get_Shape(temp, SHAPE_EMPTY))
		valid = 3;
#ifdef REMINDJDN
	    Destroy_Shape(&cv->visible);
	    cv->visible = visible;
#else
	    Copy_Shape(visible, &cv->visible, 0, 0);
	    Destroy_Shape(visible);
#endif
	    Destroy_Shape(temp);
	}
	found = 0;
	for (child = rcanvas_of(cv->topchild); child && found == 0;
	    child = rcanvas_of(child->prev))
	    if (child->mapped) {
		found = 1;
		if (cv->drawableValid == 0)
		    valid = 4;
	    }
	if (cv->drawableValid && valid == 0) {
	    SHAPE drawable = Copy_Shape(cv->drawable, NULL, 0, 0);
	    cv->drawableValid = 0;
	    temp = cv_figure_visible_part(cv, 1, 1, 0);
	    if (cv->drawableValid) {
		Differ_Shape(drawable, cv->drawable, temp);
		if (!Get_Shape(temp, SHAPE_EMPTY))
		    valid = 5;
		Differ_Shape(cv->drawable, drawable, temp);
		if (!Get_Shape(temp, SHAPE_EMPTY))
		    valid = 6;
		Destroy_Shape(cv->drawable);
		cv->drawable = drawable;
		Destroy_Shape(temp);
	    } else {
		Translate_Shape(temp, canvas_get_x(cv), canvas_get_y(cv));
		Differ_Shape(temp, drawable, temp);
		if (!Get_Shape(temp, SHAPE_EMPTY))
		    valid = 7;
		temp = cv_figure_visible_part(cv, 1, 1, temp);
		Translate_Shape(temp, canvas_get_x(cv), canvas_get_y(cv));
		Differ_Shape(drawable, temp, temp);
		if (!Get_Shape(temp, SHAPE_EMPTY))
		    valid = 8;
		Destroy_Shape(drawable);
		Destroy_Shape(temp);
	    }
	}
    } else {
	if (cv->visibleValid)
	    valid = 9;
	if (cv->drawableValid)
	    valid = 10;
    }
    if (!cv_isroot(cv)) {
	screenx = canvas_get_screenposx(cv);
	screeny = canvas_get_screenposy(cv);
	x = canvas_get_x(cv);
	y = canvas_get_y(cv);
	for (child = rcanvas_of(cv->parent); child && !cv_isroot(child);
	    child = rcanvas_of(child->parent)) {
	    x = x + canvas_get_x(child);
	    y = y + canvas_get_y(child);
	}
	if (x != screenx || y != screeny)
	    valid = 11;
    }
    if (valid)
	valid = valid;
    if (valid == 0) /* still all valid */
	for (child = rcanvas_of(cv->topchild); valid == 0 && child;
	    child = rcanvas_of(child->prev))
	    valid = cs_treevalid(child);
    return valid;
}

int 
cv_clearsavebacks(cv)
    RCANVAS cv;
{
    struct cs_savebacklist *p, *old;

    for (p = cv->oldvalidsavebacks; p; ) {
        old = p;
        p = p->next;
        pfree(old);
    }
    cv->oldvalidsavebacks = 0;
}

/*
 * This proc is called when a canvas is moved or resized.
 * If such a canvas has a saveback over it, the saveback could render
 * incorrect bits to the younger siblings of canvas that also
 * are partly covered by the saveback.
 */
static void 
cv_clearallsavebacks(cv)
    RCANVAS cv;
{
    struct cs_savebacklist *p, *old;
    RCANVAS sib;

    for (sib = cv; sib; sib = rcanvas_of(sib->prev)) {
	for (p = sib->oldvalidsavebacks; p; ) {
            old = p;
            p = p->next;
            pfree(old);
	}
	sib->oldvalidsavebacks = 0;
	if (!is_ref_zero(sib->topchild))
	    cv_clearallsavebacks(rcanvas_of(sib->topchild));
    }
    return;
}


    /*************************************************************/
    /*************************************************************/
    /* MOVE Procedures -- procedures concerned with moving       */
    /*     canvases on and off the screen                        */
    /*************************************************************/
    /*************************************************************/

/* 
 * This procedure is called by cv_insertcanvasabove when a canvas
 * is moved to or near the top of its sibling stack without its
 * location changing which results in its moving above a previously
 * older transparent sibling.  That transparent sibling (cv in the
 * case below) must have its visible (and drawable if there is one)
 * trimmed by the visible part of the canvas that is being moved
 * (shape).  Children must be handled as well.  This should not be a
 * common operation.
 */
static void
cv_cut_visibles(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    RCANVAS child;
    Differ_Shape(&cv->visible, shape, &cv->visible);
    if (cv->drawable)
	Differ_Shape(cv->drawable, shape, cv->drawable);
    for (child = rcanvas_of(cv->topchild);
	 child;
	 child = rcanvas_of(child->prev))
	if (child->transparent && child->mapped) {
	    SHAPE childShape = Copy_Shape(shape, NULL,
			-canvas_get_x(cv), -canvas_get_y(cv));
	    cv_cut_visibles(child, childShape);
	    Destroy_Shape(childShape);
	}
}

/* 
 * This procedure is called by cv_insertcanvasabove when a canvas
 * is moved to or near the bottom of its sibling stack without its
 * location changing which results in its moving below a previously
 * younger transparent sibling.  That transparent sibling (cv in the
 * case below) must have its visible (and drawable if there is one)
 * supplemented by the visible part of the canvas that is being
 * moved (shape) that intersects the transparent canvas (temp).  Children
 * must be handled as well.  This should not be a common operation.
 */
static void
cv_paste_visibles(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    RCANVAS child;
    SHAPE temp = Create_Shape(SHAPE_GENERIC, 0);
    Intersect_Shape(shape, &cv->outerclip, temp);
    Union_Shape(&cv->visible, temp, &cv->visible);
    Compress_Shape(&cv->visible);
    if (cv->drawable) {
	Union_Shape(cv->drawable, temp, cv->drawable);
	Compress_Shape(cv->drawable);
    }
    for (child = rcanvas_of(cv->topchild); child;
	child = rcanvas_of(child->prev))
	if (child->transparent && child->mapped) {
	    Translate_Shape(temp, -canvas_get_x(cv), -canvas_get_y(cv));
	    cv_paste_visibles(child, temp);
	}
    Destroy_Shape(temp);
}


/*    
 * Move a canvas "cv" from one part of the tree to another above "after"
 * with the same parent as before.  If after = cv, then just the position
 * is changed (may be mapped or not).  If after is 0, then cv becomes
 * the youngest child.
 */
void
cv_insertcanvasabove(cv, after, x, y)
    register RCANVAS cv, 
		     after;
    short	     x, y;
{
    extern void cv_saveTree();
    extern void cv_save_sibs();
    extern void cv_save_child();
    extern void cv_restoreTree();
    extern void cv_restore_sibs();
    extern void cv_add_damage();
    extern void cv_cut_visibles();
    extern void cv_paste_visibles();
    extern void cv_clearallsavebacks();
    extern SHAPE cv_figure_visible_part();
    extern void cv_refigurevisibles();
    extern void cv_restore_from_retained();
    extern void cv_restore_and_damage_tree();
    static Static_Obj(temp, static struct class_SHAPE);
    static Static_Obj(limit, static struct class_SHAPE);
    static Static_Obj(oldVis, static struct class_SHAPE);
    static Static_Obj(newVis, static struct class_SHAPE);
    static Static_Obj(oldEntireVis, static struct class_SHAPE);
    static Static_Obj(newEntireVis, static struct class_SHAPE);
    static SHAPE oldshapes[MPG_MAX_PLANEGROUPS];
    static int init;

#ifdef OWGX_OPTO_DAMAGE
    static SHAPE newshapes[MPG_MAX_PLANEGROUPS];
    static SHAPE planes_na[MPG_MAX_PLANEGROUPS];
    static Static_Obj(oldOuter, static struct class_SHAPE);
#endif

    POINT_2D	pt;
    RASTER 	raster;
    CONTEXT	scratch;
    RCANVAS	oldPrev, oldNext, par;
    int		cvhaschildren;
    int         dx, dy, borderW = 0;
    int         isRoot = cv_isroot(cv);
    int 	oldX, oldY, oldW, oldH;
    int		lowX, highX, lowY, highY;
    int		wasCovered, willbeCovered;
    int		semidisjoint, sendVflag = 0;
    MPG_PLANEGROUPS planegroups;

    /*************************************************************/
    /* Make sure you want to be here                             */
    /*************************************************************/
    
    oldX = canvas_get_x(cv);
    oldY = canvas_get_y(cv);
    oldW = canvas_get_width(cv);
    oldH = canvas_get_height(cv);

    if (cv->xwindowstuff)
	borderW = cv->xwindowstuff->borderWidth;
 
    if (isRoot)
        if (cv->tmpDam) {
            oldX = Get_Shape(cv->tmpDam, SHAPE_XMIN);
            oldY = Get_Shape(cv->tmpDam, SHAPE_YMIN);
            oldW = Get_Shape(cv->tmpDam, SHAPE_XMAX)-oldX;
            oldH = Get_Shape(cv->tmpDam, SHAPE_YMAX)-oldY;
        }

    if (canvas_get_overlay(cv) || (after && canvas_get_overlay(after)))
        return;
    if ((cv == after || cv == rcanvas_of(cv->prev)) && oldX == x && oldY == y)
	return;
    cvhaschildren = (!is_ref_zero(cv->topchild));

    /*************************************************************/
    /* Initialize some variables                                 */
    /*************************************************************/

    scratch = cv->screeninfo->scratchgc;
    if (init == 0) {
        Static_Shape(&oldVis, SHAPE_GENERIC, 0);
        Static_Shape(&oldEntireVis, SHAPE_GENERIC, 0);
        Static_Shape(&newVis, SHAPE_GENERIC, 0);
        Static_Shape(&newEntireVis, SHAPE_GENERIC, 0);
        Static_Shape(&temp, SHAPE_GENERIC, 0);
        Static_Shape(&limit, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);

#ifdef OWGX_OPTO_DAMAGE
        Static_Shape(&oldOuter, SHAPE_GENERIC, 0);
#endif

        init = 1;
    }

    par = rcanvas_of(cv->parent);
    if (!isRoot)
	if (par) {
            par->allchildrendisjoint = 0;
            par->tryforalldisjoint = 1;
	    par->allchildrensolid = 0;
        }
    dx = x - oldX;
    dy = y - oldY;

    /*************************************************************/
    /* Move unmapped canvases and return                         */
    /*************************************************************/

    if (!cv->mapped) {
	/* Make sure it's not done at initialization, i.e.: */
	/* when root doesn't have a window id, yet.	    */
	if (isRoot && (cv->wid)) {
	    RCANVAS child;
	    float user_dx, user_dy;

	    if (cv->tmpDam) {
                cv->innerclip = Copy_Shape(cv->tmpDam, cv->innerclip,
		-canvas_get_x(cv) + dx, -canvas_get_y(cv) + dy);

#ifdef SHAPEEXT
 	        if (cv_xstuff(cv)) {
                    if (cv_optional(cv) && cv_boundingshape(cv)) {
                        (void)Copy_Shape(cv_boundingshape(cv), &temp,
    	    	        oldX - canvas_get_x(cv) + dx, oldY - canvas_get_y(cv) + dy);
                        Intersect_Shape(&temp, cv->innerclip, cv->innerclip);
	            }
		    if (borderW) {
	                Box_Shape(&temp, oldX - canvas_get_x(cv) + borderW + dx,
	                oldY - canvas_get_y(cv) + borderW + dy,
	                oldW - 2*borderW, oldH - 2*borderW);
                        Intersect_Shape(&temp, cv->innerclip, cv->innerclip);
	    	    }
                    if (cv_optional(cv) && cv_clipshape(cv)) {
                        (void)Copy_Shape(cv_clipshape(cv), &temp,
	    	        oldX - canvas_get_x(cv) + dx, oldY - canvas_get_y(cv) + dy);
                        Intersect_Shape(&temp, cv->innerclip, cv->innerclip);
	            }
                }
#endif

        	Intersect_Shape(cv->innerclip, cv->screeninfo->maxShape,
		cv->innerclip);
		Translate_Shape(cv->innerclip, canvas_get_x(cv),
		canvas_get_y(cv));
                Translate_Shape(cv->tmpDam, dx, dy);
	    } else {
		cv->tmpDam = Copy_Shape(cv->screeninfo->maxShape, cv->tmpDam,
        	canvas_get_x(cv) + dx, canvas_get_y(cv) + dy);
                cv->innerclip = Copy_Shape(cv->screeninfo->maxShape,
		cv->innerclip, dx, dy);
        	Intersect_Shape(cv->innerclip, cv->screeninfo->maxShape,
		cv->innerclip);
		Translate_Shape(cv->innerclip, canvas_get_x(cv),
		canvas_get_y(cv));
	    }

            for (child = rcanvas_of(cv->topchild); child;
                child = rcanvas_of(child->prev)) {
                cv_set_pos(child, canvas_get_x(child) + dx,
                canvas_get_y(child) + dy);
                Translate_Shape(&child->outerclip, dx, dy);
                if (child->innerclip)
                    Translate_Shape(child->innerclip, dx, dy);
            }
	    Write_3x2_Transform(cv_ScratchFloatTransform,
	    canvas_get_transform(cv));
            cv_idtransform(cv_ScratchFloatTransform, (float)dx, (float)dy,
	    &user_dx, &user_dy);
            cv_mtranslate(canvas_get_transform(cv),
	    user_dx, user_dy);
	} else {
	    if (isRoot) {
                canvas_set_x(cv, x);
                canvas_set_y(cv, y);
	        cv->visibleValid = 0;
	    } else
                cv_set_pos(cv, x, y); /* move the rasters */

	    if (((Get_Shape(&cv->outerclip, SHAPE_XMAX) == 32767) && (dx < 0)) ||
	    	((Get_Shape(&cv->outerclip, SHAPE_YMAX) == 32767) && (dy < 0))) {
    		Box_Shape(&cv->outerclip, 0, 0, oldW, oldH);
    		if (cv->innerclip)
        	    Box_Shape(cv->innerclip, borderW, borderW,
		    oldW - 2*borderW, oldH - 2*borderW);
	 
#ifdef SHAPEEXT
 	        if (cv_xstuff(cv)) {
    		    if (cv_optional(cv) &&
			(cv_boundingshape(cv) || cv_clipshape(cv))) {
        		if (cv_boundingshape(cv))
            		    Intersect_Shape(&cv->outerclip, cv_boundingshape(cv),
			    &cv->outerclip);
        		if (cv_clipshape(cv)) {
			    if (cv->innerclip) 
                	        Intersect_Shape(cv->innerclip, cv_clipshape(cv),
			        cv->innerclip);
			    else
				Copy_Shape(cv_clipshape(cv), cv->innerclip, 0, 0);
            		    Intersect_Shape(cv->innerclip, &cv->outerclip,
			    cv->innerclip);
        		} else if (cv->innerclip)
            		    Intersect_Shape(cv->innerclip, &cv->outerclip,
            		    cv->innerclip);
        	    }
    		}
#endif

		if (((short)(Get_Shape(&cv->outerclip, SHAPE_XMIN) + x) >
        	    (short)(Get_Shape(&cv->outerclip, SHAPE_XMAX) + x)) ||
        	    ((short)(Get_Shape(&cv->outerclip, SHAPE_YMIN) + y) >
        	    (short)(Get_Shape(&cv->outerclip, SHAPE_YMAX) + y))) {
		    if (x < 0)
		    	Bound_Shape(&limit, 0, 0, 32767, 32767 - y);
		    else if (y < 0)
		        Bound_Shape(&limit, 0, 0, 32767 - x, 32767);
		    else
		    	Bound_Shape(&limit, 0, 0, 32767 - x, 32767 - y);
        	    Intersect_Shape(&cv->outerclip, &limit, &cv->outerclip);
                    Translate_Shape(&cv->outerclip, x, y);
	            if (cv->innerclip) {
        	        Intersect_Shape(cv->innerclip, &limit, cv->innerclip);
                        Translate_Shape(cv->innerclip, x, y);
		    }
		} else {
                    Translate_Shape(&cv->outerclip, x, y);
	            if (cv->innerclip)
                        Translate_Shape(cv->innerclip, x, y);
		}
	    } else if (((short)(Get_Shape(&cv->outerclip, SHAPE_XMIN) + dx) >
		(short)(Get_Shape(&cv->outerclip, SHAPE_XMAX) + dx)) ||
	        ((short)(Get_Shape(&cv->outerclip, SHAPE_YMIN) + dy) >
		(short)(Get_Shape(&cv->outerclip, SHAPE_YMAX) + dy))) {
		if (dx < 0)
		    Bound_Shape(&limit, -32768, -32768, 32767, 32767 - dy);
		else if (dy < 0)
		    Bound_Shape(&limit, -32768, -32768, 32767 - dx, 32767);
		else 
		    Bound_Shape(&limit, -32768, -32768, 32767 - dx, 32767 - dy);
        	Intersect_Shape(&cv->outerclip, &limit, &cv->outerclip);
	    	Translate_Shape(&cv->outerclip, dx, dy);
	        if (cv->innerclip) {
        	    Intersect_Shape(cv->innerclip, &limit, cv->innerclip);
	            Translate_Shape(cv->innerclip, dx, dy);
		}
	    } else {
	    	Translate_Shape(&cv->outerclip, dx, dy);
	    	if (cv->innerclip)
	            Translate_Shape(cv->innerclip, dx, dy);
	    }
	}

	if (cv != after)
             cv_change_sibling_order(cv, after); /* change the pointers */
	if (cvhaschildren) {
	    cv_invalidate_clip(cv, 1); /* because of retained canvases */
	} else {
	    canvas_set_validclips(cv, 0);
	    canvas_set_retainedclipnotempty(cv, 1);
	}
        return;
    }

    /*************************************************************/
    /* Lock window-grabbed windows                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_lockall(canvas_get_screenpart(cv));
#endif

    cv_overlaysdown();

    /* If the canvas being moved is a saveback, destroy its */
    /* saveback part so that no attempt will be made to     */
    /* restore bits when the saveback is unmapped.          */
    if (!isRoot && cv->saveback && canvas_get_savebackpart(cv)) {
	mpg_free_savebacks(cv);
    }
    wasCovered = 1;
    /* Determine if the canvas was under another canvas.  Later */
    /* this can help avoid some computation (for performance).  */
    if (Get_Shape(&cv->outerclip, SHAPE_SIZE) == SHAPE_RECT_SIZE &&
        !Get_Shape(&cv->visible, SHAPE_EMPTY))
	wasCovered = (IsRectEqual_Shape(&cv->visible, &cv->outerclip)?0:1);

    /*************************************************************/
    /* Get the visible part of cv                                */
    /*************************************************************/

    /* oldEntireVis represents what is actually visible on the canvas */
    /* oldVis represents what is visible and could cover up other     */
    /* canvases.  For opaque canvases, these shapes are the same, but */
    /* for transparent canvases, they are different.  The transparent */
    /* canvas can have opaque children; the union of those shapes     */
    /* would represent oldVis.                                        */
    Copy_Shape(&cv->visible, &oldEntireVis, 0, 0);
    if (cv->transparent) {
	(void)cv_figure_visible_part(cv, 0, 0, &oldVis);
	cv_only_opaque_children(cv, &oldVis);
	Translate_Shape(&oldVis, canvas_get_x(cv), canvas_get_y(cv));
    } else {
	Copy_Shape(&cv->visible, &oldVis, 0, 0);
    }

    /* For multi-planegroup devices, a window (or family of windows),
    /* may have a different shape in each planegroup. Compute those shapes */
    if (cv_has_mpg(cv)) {
    	planegroups = mpg_compute_total_planes(cv, oldshapes, 0);

#ifdef OWGX_OPTO_DAMAGE
	if (minimize_exposure) {
	    (void)Copy_Shape(&cv->outerclip, &oldOuter,
	    -canvas_get_x(cv), -canvas_get_y(cv));
	    cv_trim_clip(cv, &oldOuter);
	    Translate_Shape(&oldOuter, canvas_get_screenposx(cv),
	    canvas_get_screenposy(cv));
	    /* Compute the shape of each planegroup obscuring this window */
	    compute_planegroups_not_available(cv, &oldOuter, 0, planes_na);
	}
#endif /* OWGX_OPTO_DAMAGE */

    }

    /*************************************************************/
    /* Change cv's pointers and location                         */
    /*************************************************************/

    oldPrev = rcanvas_of(cv->prev);
    oldNext = rcanvas_of(cv->next);

    /* Make sure it's not done at initialization, i.e.: */
    /* when root doesn't have a window id, yet.	        */
    if (isRoot && (cv->wid)) {
	RCANVAS child;
	float user_dx, user_dy;
 
        if (cv->tmpDam) {
            cv->innerclip = Copy_Shape(cv->tmpDam, cv->innerclip, 
            -canvas_get_x(cv) + dx, -canvas_get_y(cv) + dy); 

#ifdef SHAPEEXT
            if (cv_xstuff(cv)) {
                if (cv_optional(cv) && cv_boundingshape(cv)) {
                    (void)Copy_Shape(cv_boundingshape(cv), &temp,
                    oldX - canvas_get_x(cv) + dx, oldY - canvas_get_y(cv) + dy);
                    Intersect_Shape(&temp, cv->innerclip, cv->innerclip);
                }
                if (borderW) {
                    Box_Shape(&temp, oldX - canvas_get_x(cv) + borderW + dx,
                    oldY - canvas_get_y(cv) + borderW + dy,
                    oldW - 2*borderW, oldH - 2*borderW);
                    Intersect_Shape(&temp, cv->innerclip, cv->innerclip);
                } 
                if (cv_optional(cv) && cv_clipshape(cv)) {
                    (void)Copy_Shape(cv_clipshape(cv), &temp,
                    oldX - canvas_get_x(cv) + dx, oldY - canvas_get_y(cv) + dy);
                    Intersect_Shape(&temp, cv->innerclip, cv->innerclip);
                }
            }    
#endif   

            Intersect_Shape(cv->innerclip, cv->screeninfo->maxShape,
            cv->innerclip);
            Translate_Shape(cv->innerclip, canvas_get_x(cv),
            canvas_get_y(cv));
            Translate_Shape(cv->tmpDam, dx, dy);
        } else {
            cv->tmpDam = Copy_Shape(cv->screeninfo->maxShape, cv->tmpDam,
            canvas_get_x(cv) + dx, canvas_get_y(cv) + dy); 
            cv->innerclip = Copy_Shape(cv->screeninfo->maxShape,
            cv->innerclip, dx, dy);   
            Intersect_Shape(cv->innerclip, cv->screeninfo->maxShape,
            cv->innerclip);
            Translate_Shape(cv->innerclip, canvas_get_x(cv),
            canvas_get_y(cv));
        }
               
        for (child = rcanvas_of(cv->topchild); child;
            child = rcanvas_of(child->prev)) {
            cv_save_child(child);
            cv_set_pos(child, canvas_get_x(child) + dx,
            canvas_get_y(child) + dy);
            Translate_Shape(&child->outerclip, dx, dy);
            if (child->innerclip)
                Translate_Shape(child->innerclip, dx, dy);
        }
        Write_3x2_Transform(cv_ScratchFloatTransform,
        canvas_get_transform(cv));
        cv_idtransform(cv_ScratchFloatTransform, (float)dx, (float)dy,
        &user_dx, &user_dy);
        cv_mtranslate(canvas_get_transform(cv),
        user_dx, user_dy);
    } else {
        canvas_set_x(cv, x);
        canvas_set_y(cv, y);
	cv->visibleValid = 0;

        if (((Get_Shape(&cv->outerclip, SHAPE_XMAX) == 32767) && (dx < 0)) ||
            ((Get_Shape(&cv->outerclip, SHAPE_YMAX) == 32767) && (dy < 0))) {
            Box_Shape(&cv->outerclip, 0, 0, oldW, oldH);
            if (cv->innerclip)
                Box_Shape(cv->innerclip, borderW, borderW,
                oldW - 2*borderW, oldH - 2*borderW);
     
#ifdef SHAPEEXT
            if (cv_xstuff(cv)) {
                if (cv_optional(cv) &&
                    (cv_boundingshape(cv) || cv_clipshape(cv))) {
                    if (cv_boundingshape(cv))
                        Intersect_Shape(&cv->outerclip, cv_boundingshape(cv),
                        &cv->outerclip);
                    if (cv_clipshape(cv)) {
                        if (cv->innerclip) 
                            Intersect_Shape(cv->innerclip, cv_clipshape(cv),
                            cv->innerclip);
                        else
                            Copy_Shape(cv_clipshape(cv), cv->innerclip, 0, 0);
                        Intersect_Shape(cv->innerclip, &cv->outerclip,
                        cv->innerclip);
                    } else if (cv->innerclip)
                        Intersect_Shape(cv->innerclip, &cv->outerclip,
                        cv->innerclip);
                }
            }
#endif
            if (((short)(Get_Shape(&cv->outerclip, SHAPE_XMIN) + x) >
                (short)(Get_Shape(&cv->outerclip, SHAPE_XMAX) + x)) ||
                ((short)(Get_Shape(&cv->outerclip, SHAPE_YMIN) + y) >
                (short)(Get_Shape(&cv->outerclip, SHAPE_YMAX) + y))) {
                if (x < 0)
                    Bound_Shape(&limit, 0, 0, 32767, 32767 - y);
                else if (y < 0)
                    Bound_Shape(&limit, 0, 0, 32767 - x, 32767);
                else
                    Bound_Shape(&limit, 0, 0, 32767 - x, 32767 - y);
                Intersect_Shape(&cv->outerclip, &limit, &cv->outerclip);
                Translate_Shape(&cv->outerclip, x, y);
                if (cv->innerclip) {
                    Intersect_Shape(cv->innerclip, &limit, cv->innerclip);
                    Translate_Shape(cv->innerclip, x, y);
                }
            } else {
                Translate_Shape(&cv->outerclip, x, y);
                if (cv->innerclip)
                    Translate_Shape(cv->innerclip, x, y);
            }
        } else if (((short)(Get_Shape(&cv->outerclip, SHAPE_XMIN) + dx) >
            (short)(Get_Shape(&cv->outerclip, SHAPE_XMAX) + dx)) ||
            ((short)(Get_Shape(&cv->outerclip, SHAPE_YMIN) + dy) >
            (short)(Get_Shape(&cv->outerclip, SHAPE_YMAX) + dy))) {
            if (dx < 0)
                Bound_Shape(&limit, -32768, -32768, 32767, 32767 - dy);
            else if (dy < 0)
                Bound_Shape(&limit, -32768, -32768, 32767 - dx, 32767);
            else
                Bound_Shape(&limit, -32768, -32768, 32767 - dx, 32767 - dy);
            Intersect_Shape(&cv->outerclip, &limit, &cv->outerclip);
            Translate_Shape(&cv->outerclip, dx, dy);
            if (cv->innerclip) {
                Intersect_Shape(cv->innerclip, &limit, cv->innerclip);
                Translate_Shape(cv->innerclip, dx, dy);
            }
        } else {
            Translate_Shape(&cv->outerclip, dx, dy);
            if (cv->innerclip)
                Translate_Shape(cv->innerclip, dx, dy);
        }

        if (cv != after) {
            RCANVAS i;
            for (i = rcanvas_of(par->topchild); i != cv;
	        i = rcanvas_of(i->prev))
                if (i == after)
                    sendVflag = 1;
	    cv_change_sibling_order(cv, after);
        }
    }

    /*************************************************************/
    /* Check for disjointness and update the flags               */
    /*************************************************************/

    semidisjoint = isRoot?1:0;
    /* This code gets a bounding box of the old and new positions */
    /* for the canvas and determines if this bounding box covers  */
    /* any siblings below it.  If it doesn't, computation can be  */
    /* avoided (for performance).  The cost of the check is worth */
    /* it.                                                        */
    if (!isRoot && cv == after && !par->transparent) {
	RCANVAS child;
	semidisjoint = 1;
	lowX = (oldX < x ? oldX : x);
	highX = (oldX < x ? x : oldX) + canvas_get_width(cv);
	lowY = (oldY < y ? oldY : y);
	highY = (oldY < y ? y : oldY) + canvas_get_height(cv);
	Box_Shape(&temp, lowX, lowY, highX - lowX, highY - lowY);
	for (child = oldPrev; child; child = rcanvas_of(child->prev))
	    if (child->mapped && Overlap_Shape(&temp, &child->outerclip)) {
		semidisjoint = 0;
		break;
	    }
    }

    if (1) { /* using the sibling by sibling method */

        /*************************************************************/
        /* Get the new visible part                                  */
        /*************************************************************/

	/* newVis and newEntireVis are similar to oldVis and */
	/* oldEntireVis (described above), except that the   */
	/* canvas is in its new position.                    */
	if (isRoot)
	    cv->drawableValid = 0;
        (void)cv_figure_visible_part(cv, 0, 0, &newVis);
	(void)Copy_Shape(&cv->visible, &newEntireVis, 0, 0);
        if (cv->transparent) {
	    cv_only_opaque_children(cv, &newVis);
	    Translate_Shape(&newVis, canvas_get_x(cv), canvas_get_y(cv));
	} else
            (void)Copy_Shape(&cv->visible, &newVis, 0, 0);
	willbeCovered = 1;
	/* This code checks to see if the canvas in its new position */
	/* will be covered by any other canvas.  If not, some        */
	/* computation can be avoided (for performance).             */
	if (Get_Shape(&cv->outerclip, SHAPE_SIZE) == SHAPE_RECT_SIZE &&
	    !Get_Shape(&cv->visible, SHAPE_EMPTY))
	    willbeCovered = (IsRectEqual_Shape(&cv->visible,
	    &cv->outerclip)?0:1);

        /*************************************************************/
        /* Update new siblings' visibles (to be covered)             */
        /*************************************************************/
	if (!isRoot) {
            Differ_Shape(&newVis, &oldVis, &temp);
	    if (!Get_Shape(&temp, SHAPE_EMPTY)) {
	        /* If semidisjoint is true (see above), just cv's parent has */
	        /* to be updated.                                            */
	        if (semidisjoint) {
	    	    Translate_Shape(&temp, canvas_get_x(par), canvas_get_y(par));
		    Differ_Shape(par->drawable, &temp, par->drawable);
		    canvas_set_validclips(par, 0);
		    canvas_set_retainedclipnotempty(par, 1);
		    if (par->retained)
		        cv_save_to_retained(par, &temp);
	        } else
	    	    cv_save_sibs(cv, sendVflag?oldPrev:0, &temp, 0, sendVflag);
	    }
	    /* If cv's sibling relationship is changing, look for */
	    /* transparent siblings that might be covered up (as  */
	    /* described for the proc cv_cut_visibles, above)     */
	    if (oldNext != rcanvas_of(cv->next) && oldNext != 0 &&
	        rcanvas_of(cv->prev) != 0) {
	        int tranSibsFound = 0;
	        int cvAged = 0;
	        RCANVAS sib;
	        RCANVAS newPrev = rcanvas_of(cv->prev);
	        for (sib = oldNext; sib && cvAged == 0;
	    	    sib = rcanvas_of(sib->next)) {
		    if (sib == newPrev)
		        cvAged = 1;
		    if (sib->transparent && sib->mapped)
		        tranSibsFound = 1;
	        }
	        if (tranSibsFound && cvAged)
	    	    for (sib = oldNext; sib != cv; sib = rcanvas_of(sib->next))
		        if (sib->transparent && sib->mapped)
		    	    cv_cut_visibles(sib, &newVis);
	    }
	}

        /*************************************************************/
        /* Update cv's visibles (to be covered)                      */
        /*************************************************************/

	if (!isRoot && willbeCovered) {
            canvas_set_x(cv, oldX);
            canvas_set_y(cv, oldY);
	    (void)Copy_Shape(&newEntireVis, &temp, -dx, -dy);
            Differ_Shape(&oldEntireVis, &temp, &temp);
            Translate_Shape(&temp, -oldX, -oldY); /* cv's coords */
	    Translate_Shape(&cv->outerclip, -dx, -dy);
	    if (cv->innerclip)
	        Translate_Shape(cv->innerclip, -dx, -dy);
	    Copy_Shape(&oldEntireVis, &cv->visible, 0, 0);
            if (!Get_Shape(&temp, SHAPE_EMPTY))
	        cv_saveTree(cv, rcanvas_of(cv->topchild), 0, &temp,
		0, 0, !wasCovered);
	    (void)Copy_Shape(&newEntireVis, &cv->visible, 0, 0);
	    if (cv->innerclip)
	        Translate_Shape(cv->innerclip, dx, dy);
	    Translate_Shape(&cv->outerclip, dx, dy);
	}
	cv_set_pos(cv, x, y);

#ifdef OWGX_OPTO_DAMAGE
	if (minimize_exposure && cv_has_mpg(cv)) {
	    int i;
	    if (cv->drawableValid)
		Translate_Shape(cv->drawable, dx, dy);
	    planegroups |= mpg_compute_total_planes(cv, newshapes, 0);
	    if (cv->drawableValid)
	        Translate_Shape(cv->drawable, -dx, -dy);
	}
#endif /* OWGX_OPTO_DAMAGE */

        /*************************************************************/
	/* Validate Windowgrabber clip                               */
        /*************************************************************/

#ifdef WINDOWGRABBER
        if (cv->screeninfo && canvas_get_screenpart(cv) &&
	    ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
	    Get_Raster(canvas_get_screenpart(cv), RAS_SCR_DB_RAS_COUNT)))
            cv_validatewgclip(par, 0);
#endif

        /*************************************************************/
	/* Move the bits                                             */
        /*************************************************************/
	if (!isRoot) {
            Translate_Shape(&oldVis, 
	    canvas_get_screenposx(par),
            canvas_get_screenposy(par));
            Translate_Shape(&newVis, 
	    canvas_get_screenposx(par),
            canvas_get_screenposy(par));
	    if (cv_has_mpg(cv)) {

#ifdef OWGX_OPTO_DAMAGE
	        if (minimize_exposure) {
	    	    /* Move the bits */
		    mpg_copy_all_planegroups(cv, oldshapes, newshapes,
		    planegroups, dx, dy);
	        } else {
	            mpg_copy_visible_planegroups(cv, oldshapes, &newVis,
	            planegroups, dx, dy);
	        }
#else /* OWGX_OPTO_DAMAGE */
	        mpg_copy_visible_planegroups(cv, oldshapes, &newVis,
	        planegroups, dx, dy);
#endif /* OWGX_OPTO_DAMAGE */

	    } else { /* do it the old way */
	        raster = Get_Context(scratch, CTX_RASTER);
	        Set_Context (scratch, CTX_CLIP_AREA, &newVis);
	        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt, dx, dy));
	        Display_Raster (raster, scratch, &oldVis);
	    }

            Set_Context (scratch, CTX_CLIP_AREA, 0);
            Translate_Shape(&oldVis, 
            -canvas_get_screenposx(par),
            -canvas_get_screenposy(par));
            Translate_Shape(&newVis, 
	    -canvas_get_screenposx(par),
            -canvas_get_screenposy(par));
	}

        /*************************************************************/
        /* Invalidate cv                                             */
        /*************************************************************/

	if (cv->drawableValid)
            Translate_Shape(cv->drawable, dx, dy);
        if (cvhaschildren) {
	    if (isRoot)
                cv_refigurevisibles(cv, &cv->visible);
            cv_invalidate_clip(cv, 1);
	} else {
	    canvas_set_validclips(cv, 0);
	    canvas_set_retainedclipnotempty(cv, 1);
	}
        if (isRoot) {
            Copy_Shape(&cv->outerclip, &temp,
            -canvas_get_x(cv), -canvas_get_y(cv));
            if (cv->retained) {
                cv->retained = 0;
                cv_restore_and_damage_tree(cv, &temp, 0, 0);
                cv->retained = 1;
                (void)cv_figure_visible_part(cv, 1, 0, &temp);
                Translate_Shape(&temp, canvas_get_x(cv), canvas_get_y(cv));
                Differ_Shape(&cv->outerclip, &temp, &temp);
                mpg_prep_all(cv, &cv->visible, 0);
                if (cv->transparent == 0)
                    cv_add_damage(cv, &temp, 0, 0);
            } else
                cv_restore_and_damage_tree(cv, &temp, 0, 0);
        }

        /*************************************************************/
        /* Update cv's visibles (to be uncovered)                    */
        /*************************************************************/

	if (!isRoot && wasCovered) {
	    if (cv_has_mpg(cv) && minimize_exposure) {
	    	int i;
		MPG_PLANEGROUPS tpgs;
		static SHAPE planes_exposed[MPG_MAX_PLANEGROUPS],
	        	     planes_obscured[MPG_MAX_PLANEGROUPS];

		(void)Copy_Shape(&cv->outerclip, &temp,
	        -canvas_get_x(cv), -canvas_get_y(cv));
		cv_trim_clip(cv, &temp);
		Translate_Shape(&temp, canvas_get_screenposx(cv),
		canvas_get_screenposy(cv)); /* To screen !*/
		compute_planegroups_not_available(cv, &temp, 0,
		planes_obscured);
		/* Exposed doesn't really matter here, it is what */
		/* isn't exposed that matters. However we need exposure */
		/* shapes per planegroup, so use the outer shape */
		tpgs = mpg_compute_total_planes(cv, planes_exposed, 1);
		for (i=0; tpgs && (i < MPG_MAX_PLANEGROUPS);
		    i++, tpgs >>= 1) {
		    if (planes_exposed[i]) {
		    	if (oldshapes[i]) {
			    /* Figure what wasn't moved (needs exposure) */
			    Translate_Shape(oldshapes[i], dx, dy);
			    Differ_Shape(planes_exposed[i],
			    oldshapes[i], planes_exposed[i]);
			    Translate_Shape(oldshapes[i],-dx, -dy);
			}
		    }
		}
		mpg_expose_tree(cv, cv, &temp, planes_exposed,
		planes_obscured, 0, NULL);
		mpg_free_shapesplanes(planes_exposed);
		mpg_free_shapesplanes(planes_obscured);
	    } else {
		(void)Copy_Shape(&oldEntireVis, &temp, dx, dy);
	    	Differ_Shape(&newEntireVis, &temp, &temp);
		Translate_Shape(&temp, -x, -y); /* cv's coord system */
		cv_restoreTree(cv, rcanvas_of(cv->topchild), &temp,
		0, 0, 0, 0);
	    }
	}
	    
        /*************************************************************/
        /* Update old siblings' visibles (to be uncovered)           */
        /*************************************************************/
	if (!isRoot) {
            Differ_Shape(&oldVis, &newVis, &temp);
	    if (cv_has_mpg(cv) && minimize_exposure) {
	        int i;
	        for (i=0; i < MPG_MAX_PLANEGROUPS; i++) {
	    	    /* compute what shape for each planegroup is exposed */
		    if (oldshapes[i] && newshapes[i]) {
		        Differ_Shape(oldshapes[i], newshapes[i], oldshapes[i]);
		    }
		    /* and what isn't exposed */
		    if (newshapes[i] && planes_na[i]) {
		        Union_Shape(planes_na[i], newshapes[i], planes_na[i]);
		    }
	        }
	        /* add in ourself to areas not exposed */
	        mpg_compute_total_planes(cv, planes_na, 0);
	        mpg_expose_sibs(cv, oldPrev, &oldOuter, oldshapes,
		planes_na, 0);
	    /* If semidisjoint is true (see above), just cv's parent has */
	    /* to be updated.                                            */
	    } else if (semidisjoint) {
	        if (!Get_Shape(&temp, SHAPE_EMPTY)) {
	            Translate_Shape(&temp, canvas_get_x(par), canvas_get_y(par));
	            Union_Shape(par->drawable, &temp, par->drawable);
	            Compress_Shape(par->drawable);
                    canvas_set_validclips(par, 0);
		    canvas_set_retainedclipnotempty(par, 1);
		    mpg_prep_all(par, &temp, 0);
		    if (par->retained)
		        cv_restore_from_retained(par, &temp, 0);
		    else
		        cv_add_damage(par, &temp, 0, 1);
	        }
	    } else
		/* There is a reason to go ahead even if */
		/* &temp is empty.  Don't ask.		 */
	        cv_restore_sibs(cv, oldPrev, &temp, 0, 0, 0);

	    /* If cv's sibling relationship is changing, look for */
	    /* transparent siblings that might be uncovered (as   */
	    /* described for the proc cv_paste_visibles, above)   */
	    if (oldPrev != rcanvas_of(cv->prev) && oldPrev != 0 &&
	        rcanvas_of(cv->next) != 0) {
	        int tranSibsFound = 0;
	        int cvIsYounger = 0;
	        RCANVAS sib;
	        RCANVAS newNext = rcanvas_of(cv->next);
	        for (sib = oldPrev; sib && cvIsYounger == 0;
	    	    sib = rcanvas_of(sib->prev)) {
		    if (sib == newNext)
		        cvIsYounger = 1;
		    if (sib->transparent && sib->mapped)
		        tranSibsFound = 1;
	        }
	        if (tranSibsFound && cvIsYounger) {
	    	    Intersect_Shape(&oldVis, &newVis, &temp);
		    for (sib = oldPrev; sib != cv; sib = rcanvas_of(sib->prev))
		        if (sib->transparent && sib->mapped)
		    	    cv_paste_visibles(sib, &temp);
	        }
	    }
	}

        /*************************************************************/
        /* Clean up                                                  */
        /*************************************************************/

	if (!isRoot) {
            cv_clearallsavebacks(cv);
	    cv_clearsavebacks(par);
	}
	if (cv_has_mpg(cv)) {
	    mpg_free_shapesplanes(oldshapes);

#ifdef OWGX_OPTO_DAMAGE
	    if (minimize_exposure) {
		mpg_free_shapesplanes(planes_na);
		mpg_free_shapesplanes(newshapes);
	    }
#endif /* OWGX_OPTO_DAMAGE */

	}
    } else {

        /*************************************************************/
        /* Use R4 method.  This has not been implemented since it    */
	/* doesn't appear to be optimal at any time.                 */
        /*************************************************************/

    }

    /*************************************************************/
    /* Unlock window-grabbed windows                             */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_unlockall(canvas_get_screenpart(cv));
#endif

}

    /*************************************************************/
    /*************************************************************/
    /* MAP Procedures -- procedures concerned with mapping       */
    /*     canvases                                              */
    /*************************************************************/
    /*************************************************************/

/*
 *  This procedure corresponds to the XMapSubwindows call.  It
 *  calls cv_mapsubwindows to do the real work.  It doesn't do
 *  as much caching as cv_map does when it calls cv_mapsubwindows.
 */
cs_mapsubwindows(ref, F, data)
    REF ref;
    int (*F) ();
    char *data;
{
    RCANVAS cv, i;
    extern int oktocachedamage;
    extern int firsttimethrudamage;

    cv = rcanvas_of(ref);

    /*************************************************************/
    /* Set the children's maprequested bits                      */
    /*************************************************************/

    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) {
	if (canvas_get_maprequested(i) == 0) {
	    canvas_set_maprequested(i, 1);
	    if (cv->mapped == 0) {
		REF childref;
		assign_ref(childref, i);
		if ((*F) (childref, data) == 0)
		    i->maprequested = 0;
	    }
	}
    }
    if (cv->mapped == 0)
	return;

    /*************************************************************/
    /* Lock window-grabbed windows                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_lockall(canvas_get_screenpart(cv));
#endif
    cv_overlaysdown();
    Lock_Cursor;
    oktocachedamage = 1;
    firsttimethrudamage = 1;

    /*************************************************************/
    /* Map the children                                          */
    /*************************************************************/

    cv_mapsubwindows(cv, F, data, 0, 0);

    /*************************************************************/
    /* Unlock window-grabbed windows                             */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_unlockall(canvas_get_screenpart(cv));
#endif
    Unlock_Cursor;
    oktocachedamage = 0;
}

/*
 * This proc gets called from cs_mapsubwindows and from cv_map.
 * REMIND Assume for now events can be MAP, MAP, MAP, etc.
 * followed by EXPOSE, EXPOSE, EXPOSE, when called from
 * cs_mapsubwindows.
 */
static int
cv_mapsubwindows(cv, F, data, visibleIsValid, oldDrawable)
    RCANVAS cv;
    int (*F) ();
    char *data;
    int visibleIsValid;
    SHAPE oldDrawable; /* only meaningful if visibleIsValid and 
			  cv->allchildrenunmapped are true */
{
    extern void cv_mapchild();
    RCANVAS i, j;
    int mapall, allopaque, allchildrenweredisjoint;
    static Static_Obj(temp, static struct class_SHAPE);
    static Static_Obj(temp2, static struct class_SHAPE);
    static Static_Obj(temp3, static struct class_SHAPE);
    static Static_Obj(allChildren, static struct class_SHAPE);
    static int init;
    int numChildren;
    int completelyvisible;

    /*************************************************************/
    /* Make sure you want to be here                             */
    /*************************************************************/

    if (init == 0) {
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	Static_Shape(&temp2, SHAPE_GENERIC, 0);
	Static_Shape(&temp3, SHAPE_GENERIC, 0);
	Static_Shape(&allChildren, SHAPE_GENERIC, 0);
	init = 1;
    }
    if (rcanvas_of(cv->topchild) == 0)
	return;

    /*************************************************************/
    /* Send Map events for children to be mapped.                */
    /* F will be a function if this proc is called from          */
    /* cs_mapsubwindows, and events needs to be sent. Otherwise, */
    /* the windows to be mapped will simply be marked (mark1 bit */
    /* will be set), so that the canvases can be easily          */
    /* recognized later.                                         */
    /*************************************************************/

    /* Count the children; determine if all the children are     */
    /* going to be mapped.  If so, some performance gains can    */
    /* be made.                                                  */
    allchildrenweredisjoint = cv->allchildrendisjoint;
    mapall = 1;
    allopaque = 1;
    numChildren = 0;
    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) {
	numChildren++;
	if (i->mapped == 0 && i->maprequested) {
	    if (F) {
	        REF childref;
	        assign_ref(childref, i);
	        if ((*F) (childref, data))
		    i->mark1 = 1;
		else
		    mapall = 0;
	    }
	    else
		i->mark1 = 1;
	} else if (i->mapped) {
	    i->mark2 = 1;
	    mapall = 0;
	} else
	    mapall = 0;
	if (i->transparent)
	    allopaque = 0;
    }

    /*************************************************************/
    /* If children aren't disjoint, see if they are              */
    /*************************************************************/

     if (cv->allchildrendisjoint == 0 && cv->tryforalldisjoint) {
	static int numKids;
	static SHAPE *shapeList;
	int cnt, result;
	if (numKids < numChildren) {
	    /*
	     * REMINDJDN
	     * This code should use prealloc() instead of pfree
	     * and then palloc.
	     */
	    if (numKids != 0)
		pfree(shapeList);
	    numKids = numChildren;
	    shapeList = palloc((Pool *) 0, numChildren * sizeof(SHAPE));
	}
	cnt = 0;
	for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) {
	    shapeList[cnt] = &i->outerclip;
	    cnt++;
	}
	
	result = UnionN_Shape(shapeList, numChildren, &allChildren);
	assert(result != -1);

	cv->allchildrendisjoint = (result == 0);
	cv->tryforalldisjoint = 0;
    }

    /*************************************************************/
    /* If cv is retained, save the bits                          */
    /*************************************************************/

    if (cv->retained) {
	(void)cv_figure_visible_part(cv, 1, 0, &temp);
        cv_save_to_retained(cv, &temp);
    }

    /*************************************************************/
    /* If all children are disjoint OR all children are solid,   */
    /* being mapped, were all unmapped, and have a parent with   */
    /* an already valid visible                                  */
    /*************************************************************/

    if (cv->allchildrendisjoint || (cv->allchildrensolid && mapall &&
        visibleIsValid && cv->allchildrenunmapped)) {

	/*************************************************************/
	/* Update cv's drawable                                      */
	/*************************************************************/

	if ((cv->allchildrensolid || allchildrenweredisjoint) && mapall &&
	    visibleIsValid && cv->allchildrenunmapped) {
	    Copy_Shape(oldDrawable, cv->drawable, 0, 0);
	    cv->drawableValid = 1;
	} else if (mapall && allopaque && !allchildrenweredisjoint) {
	    if (cv->drawable == 0)
		cv->drawable = Create_Shape(SHAPE_GENERIC, 0);
	    cv->drawableValid = 1;	
	    Copy_Shape(&allChildren, &temp,
		canvas_get_x(cv), canvas_get_y(cv));
	    Differ_Shape(&cv->visible, &temp, cv->drawable);
	    if (cv->innerclip)
		Intersect_Shape(cv->drawable, cv->innerclip, cv->drawable);
	} else { /* children must be disjoint to get here */
	    if (cv->drawableValid == 0) {
		if (cv->drawable == 0)
		    cv->drawable = Create_Shape(SHAPE_GENERIC, 0);
		cv->drawableValid = 1;
		if (cv->innerclip)
		    Intersect_Shape(&cv->visible, cv->innerclip, cv->drawable);
		else
		    cv->drawable = Copy_Shape(&cv->visible, cv->drawable, 0, 0);
	    }
	    Translate_Shape(cv->drawable,
		-canvas_get_x(cv), -canvas_get_y(cv));
	    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
		if (i->mark1 && i->transparent == 0)
		    Differ_Shape(cv->drawable, &i->outerclip, cv->drawable);
	    Translate_Shape(cv->drawable, canvas_get_x(cv), canvas_get_y(cv));
	}

	/*************************************************************/
	/* Figure visibles of marked (1) children                    */
	/*************************************************************/

	if (visibleIsValid && cv->allchildrenunmapped && ((cv->allchildrensolid &&
	    mapall ) || allchildrenweredisjoint)) {
	    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
	        if (i->mark1)
		    i->visibleValid = 1;
	} else { /* children must be disjoint to get here */
	    if (cv->innerclip) {
	        Intersect_Shape(&cv->visible, cv->innerclip, &temp);
		Translate_Shape(&temp, -canvas_get_x(cv), -canvas_get_y(cv));
	    } else
		Copy_Shape(&cv->visible, &temp,
			   -canvas_get_x(cv), -canvas_get_y(cv));
	    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
	        if (i->mark1) {
		    /* Determine some caching for i's children */
		    if (i->allchildrensolid || i->allchildrendisjoint) {
			completelyvisible = 0;
			if (Get_Shape(&i->outerclip, SHAPE_SIZE) ==
			    SHAPE_RECT_SIZE)
			    completelyvisible =
				IsRectEqual_Shape(&i->visible,
				    &i->outerclip)?1:0;
			if (!completelyvisible)
			    Copy_Shape(&i->visible, &temp2, 0, 0);
		    }
		    
		    i->visibleValid = 1;
		    Intersect_Shape(&temp, &i->outerclip, &i->visible);
		    
		    /* Determine some caching for i's children */
		    if (i->allchildrensolid || i->allchildrendisjoint) {
			i->visiblewasValid = 1;
			if (completelyvisible) /* the window is rectangular*/
			    i->visiblewasValid =
	    	    	        IsRectEqual_Shape(&i->visible,
	    	    	            &i->outerclip)?1:0;
			else {
			    Differ_Shape(&temp2, &i->visible, &temp3);
			    if (!Get_Shape(&temp3, SHAPE_EMPTY))
				i->visiblewasValid = 0;
			    else {
				Differ_Shape(&i->visible, &temp2, &temp3);
				if (!Get_Shape(&temp3, SHAPE_EMPTY))
				    i->visiblewasValid = 0;
			    }
			}
		    }
	        }
	}

    /*************************************************************/
    /* Children aren't disjoint; use R4 method                   */
    /*************************************************************/

    } else {
	if (cv->innerclip)  {
	    Intersect_Shape(&cv->visible, cv->innerclip, &temp);
	    Translate_Shape(&temp, -canvas_get_x(cv), -canvas_get_y(cv));
	} else
	    Copy_Shape(&cv->visible, &temp,
		       -canvas_get_x(cv), -canvas_get_y(cv));
	for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev))
	    if (i->mark1) {
	    
		/* Determine some caching for i's children */
		if (i->allchildrensolid || i->allchildrendisjoint) {
		    completelyvisible = 0;
		    if (Get_Shape(&i->outerclip, SHAPE_SIZE) ==
		        SHAPE_RECT_SIZE)
			completelyvisible = IsRectEqual_Shape(&i->visible,
			    &i->outerclip)?1:0;
		    if (!completelyvisible)
			Copy_Shape(&i->visible, &temp2, 0, 0);
		    }
		    
		i->visibleValid = 1;
		Intersect_Shape(&temp, &i->outerclip, &i->visible);

		/* Determine some caching for i's children */
		if (i->allchildrensolid || i->allchildrendisjoint) {
		    i->visiblewasValid = 1;
		    if (completelyvisible) /* the window is rectangular */
			i->visiblewasValid = IsRectEqual_Shape(&i->visible,
			    &i->outerclip)?1:0;
		    else {
			Differ_Shape(&temp2, &i->visible, &temp3);
			if (!Get_Shape(&temp3, SHAPE_EMPTY))
			    i->visiblewasValid = 0;
			else {
			    Differ_Shape(&i->visible, &temp2, &temp3);
			    if (!Get_Shape(&temp3, SHAPE_EMPTY))
				i->visiblewasValid = 0;
			}
		    }
		}

		if (i->transparent == 0)
		    Differ_Shape(&temp, &i->outerclip, &temp);
	    } else if (i->mark2) {
		SHAPE toBeCovered = Create_Shape(SHAPE_GENERIC, 0);
		Intersect_Shape(&temp, &i->outerclip, toBeCovered);
		Differ_Shape(&i->visible, toBeCovered, toBeCovered);
		Translate_Shape(toBeCovered,
		    -canvas_get_x(i), -canvas_get_y(i));
                if (!Get_Shape(toBeCovered, SHAPE_EMPTY))
		    cv_saveTree(i, rcanvas_of(i->topchild), 0, toBeCovered, 0, 0, 0);
		Destroy_Shape(toBeCovered);
		if (i->transparent == 0)
		    Differ_Shape(&temp, &i->outerclip, &temp);
		else {
		    Copy_Shape(&i->outerclip, &temp2,
			-canvas_get_x(cv), -canvas_get_y(cv));
		    cv_only_opaque_children(i, &temp2);
		    Translate_Shape(&temp2, canvas_get_x(cv), canvas_get_y(cv));
		    Differ_Shape(&temp, &temp2, &temp);
		}
		
	    }
	Translate_Shape(&temp, canvas_get_x(cv), canvas_get_y(cv));
        if (cv->drawable == 0)
            cv->drawable = Create_Shape(SHAPE_GENERIC, 0);
	cv->drawableValid = 1;
	cv->drawable = Copy_Shape(&temp, cv->drawable, 0, 0);
    }

    /*************************************************************/
    /* For children to be mapped                                 */
    /*************************************************************/

    for (i = rcanvas_of(cv->topchild); i; i = rcanvas_of(i->prev)) {
	if (i->mark1) {

	    /*************************************************************/
	    /* Invalidate the clip and set the mapped bit                */
	    /*************************************************************/

	    canvas_set_validclips(i, 0);
	    canvas_set_retainedclipnotempty(i, 1);
	    i->mapped = 1;
	    if (i->transparent == 0) {

	        /*********************************************************/
	        /* Deal with visibility                                  */
	        /*********************************************************/
         
                cv_figurevisibility(i, 1, 1);

        	/*********************************************************/
		/* Validate Windowgrabber clip                           */
        	/*********************************************************/

#ifdef WINDOWGRABBER
        	if (cv->screeninfo && canvas_get_screenpart(cv) &&
           	    ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
                 	Get_Raster(canvas_get_screenpart(cv),
RAS_SCR_DB_RAS_COUNT))){
                   if (minimize_exposure && cv_has_mpg(i)) {
                       cv_validate_clip(i, canvas_get_drawthrough(i), 0, 0);
                               mpg_validate_wgclip();
                    } else {
                       cv_validatewgclip(i, 0);
                    }
               }
#endif
	        /*********************************************************/
	        /* Restore or damage visible parts                       */
	        /*********************************************************/

	        if (i->retained && canvas_get_retainedpart(i) == 0)
	            cv_create_memoryraster(i);
		if (i->drawable && ((visibleIsValid && cv->allchildrenunmapped && 
		    ((cv->allchildrensolid && mapall) || allchildrenweredisjoint)) ||
		    i->visiblewasValid)) {
		    Copy_Shape(i->drawable, &temp2, 0, 0);
		}
		mpg_prep_all(i, &i->visible, 0);
		if (i->retained) {
		    if (i->whenmapped == 0)
			cv_restore_from_retained(i, &i->visible, 0);
		    else
			cv_add_damage(i, &i->outerclip, 0, 0);
		} else {
	            cv_add_damage(i, &i->visible, 0, 1);
		}

	        /*********************************************************/
	        /* Map the children                                      */
	        /*********************************************************/

		/* Make use of that cache information calculated above */
	        if (!is_ref_zero(i->topchild)) {
		    cv_mapsubwindows(i, F, data, (visibleIsValid && cv->allchildrenunmapped &&
		        ((cv->allchildrensolid && mapall) || allchildrenweredisjoint))
		        || i->visiblewasValid,
		        &temp2);
		    i->visiblewasValid = 0;
		}
	   } else
		for (j = rcanvas_of(i->topchild); j;
		    j = rcanvas_of(j->prev))
		    cv_mapchild(j, 1);
	    i->mark1 = 0;
	} else if (i->mark2) {
	    i->mark2 = 0;
	    canvas_set_validclips(i, 0);
	    canvas_set_retainedclipnotempty(i, 1);
	}
    }
    canvas_set_validclips(cv, 0);
    canvas_set_retainedclipnotempty(cv, 1);
    cv->childmaybemapped = 1;

    return;
}

void
cv_map(cv, savebits)
    RCANVAS cv;
{
    extern void cv_mapchild();
    static Static_Obj(vp, static struct class_SHAPE);
    static Static_Obj(temp, static struct class_SHAPE);
    static Static_Obj(temp2, static struct class_SHAPE);
    static int init;
#ifdef OWGX_OPTO_DAMAGE
    static Static_Obj(cp, static struct class_SHAPE);
    static int mpg_invalidate = 1;
#endif
    COORD_2D coord;
    int visibleIsValid = 0;
    RCANVAS child, par;
    int completelyvisible;
    extern int oktocachedamage;
    extern int firsttimethrudamage;

    /*************************************************************/
    /* Make sure you want to be here                             */
    /*************************************************************/

    assert(!is_ref_zero(cv->parent));
    assert(cv->type != orphan_canvas_type);
    if (cv->mapped || !cv->maprequested || !rcanvas_of(cv->parent)->mapped
	|| canvas_get_overlay(cv))
	return;
    if (init == 0) {
	Static_Shape(&vp, SHAPE_GENERIC, 0);
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	Static_Shape(&temp2, SHAPE_GENERIC, 0);
#ifdef OWGX_OPTO_DAMAGE
	Static_Shape(&cp, SHAPE_GENERIC, 0);
#endif /* OWGX_OPTO_DAMAGE */
	init = 1;
    }
    par = rcanvas_of(cv->parent);
    par->childmaybemapped = 1;

    /*************************************************************/
    /* Lock window-grabbed windows                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist) {
        sh_wg_lockall(canvas_get_screenpart(cv));
	if (cv->saveback)
	    sh_wg_save_under_up_begin(canvas_get_screenpart(cv));
    }
#endif
    cv_overlaysdown();
    Lock_Cursor;

    /* The following two variables are magic variables used in */
    /* xcs_paint.  oktocachedamage means it's ok to cache some */
    /* global Shapes variables in multiple calls to xcs_paint  */
    /* AFTER the first time through xcs_paint                  */
    /* (firsttimethrudamage).                                  */

    oktocachedamage = 1;       
    firsttimethrudamage = 1;

    /*************************************************************/
    /* Mark this window as mapped                                */
    /*************************************************************/

    cv->mapped = 1;

    if (1) { /* various things */

        /*************************************************************/
        /* Update cv's visible part                                  */
        /*************************************************************/

	/* Check and see if cv was completely visible before it */
	/* was last unmapped.  If it was completely visible and */
	/* it will be completely visible then the visible       */
	/* obviously hasn't changed.  If cv's visible hasn't    */
	/* changed and if cv has children and those children    */
	/* either haven't changed since cv was last unmapped or */
	/* the children are disjoint, then the opportunity      */
	/* might exist later to simply declare the children's   */
	/* visibles valid (when they are mapped) without having */
	/* to calculate them.                                   */

	if (cv->allchildrensolid || cv->allchildrendisjoint) {
	    completelyvisible = 0;
	    if (Get_Shape(&cv->outerclip, SHAPE_SIZE) == SHAPE_RECT_SIZE)
		/* Note that the second argument of IsRectEqual_Shape */
		/* is assumed to be a rectangle.                      */
		completelyvisible =
		    IsRectEqual_Shape(&cv->visible, &cv->outerclip)?1:0;
	    if (!completelyvisible)
		/* cv's visible still might not have changed. */
		/* Copy it (this is slower) and compare it to */
		/* the new visible.                           */
		Copy_Shape(&cv->visible, &temp, 0, 0);
	}
        (void)cv_figure_visible_part(cv, 0, 0, &vp);
#ifdef OWGX_OPTO_DAMAGE
	if (minimize_exposure && cv_has_mpg(cv)) {
	    cv_figure_clip_part(cv, 0,  0, &cp);
	}
#endif
	if (cv->allchildrensolid || cv->allchildrendisjoint) {
	    visibleIsValid = 1;
	    if (completelyvisible) { /* the window is rectangular */
		/* easy case */
		visibleIsValid =
	    	IsRectEqual_Shape(&cv->visible, &cv->outerclip)?1:0;
	    } else { /* Directly compare (slower) the old and new visible */
		     /* Do this by differing each shape from the other    */
		     /* and see if anything is left.                      */
		Differ_Shape(&temp, &cv->visible, &temp2);
		if (!Get_Shape(&temp2, SHAPE_EMPTY)) {
		    visibleIsValid = 0;
		} else {
		    Differ_Shape(&cv->visible, &temp, &temp2);
		    if (!Get_Shape(&temp2, SHAPE_EMPTY))
			visibleIsValid = 0;
		}
	    }
	    if (visibleIsValid && cv->allchildrenunmapped)
	    	/* aha! child visibles might already be right. */
		/* Save away cv's drawable into temp2. temp2   */
		/* will be passed to cv_mapsubwindows where it */
		/* might be assigned back to cv->drawable.     */
		/* cv->drawable could change between here and  */
		/* there (I forget where, but I remember the   */
		/* bug.					       */
		Copy_Shape(cv->drawable, &temp2, 0, 0);
	}

        if (cv->transparent == 0) {

            /*************************************************************/
            /* Update affected younger siblings' drawables and parent    */
	    /* drawable                                                  */
            /*************************************************************/
#ifdef OWGX_OPTO_DAMAGE
	    Translate_Shape(&vp, canvas_get_x(cv), canvas_get_y(cv));
	    
	    if (cv_has_mpg(cv) && minimize_exposure) {
		if (par->allchildrendisjoint && !par->transparent &&
		    par->drawableValid && !par->retained) {
		    /* Do the translation for savebacks */
		    Translate_Shape(&vp, canvas_get_x(par), canvas_get_y(par));
		}
		/* invalidate all possibly effected windows */
		if (mpg_invalidate) { /* eventually we should not do this */
		    cv_invalidate_mpg_clip(cv, &cv->outerclip);
                if (!Get_Shape(&vp, SHAPE_EMPTY))
                    cv_save_sibs(cv, 0, &vp, cv->saveback, 1);
		} else {
		    SHAPE newshape, v_shape;
		    newshape = Copy_Shape(&cv->outerclip, NULL, 0, 0);
		    v_shape = Copy_Shape(&vp, NULL, 0, 0);
		    cv_trim_clip(cv, newshape);
		    mpg_save_sibs(cv, newshape, v_shape,  cv->saveback);
		    Destroy_Shape(newshape);
		    Destroy_Shape(v_shape);
		}
	    } else { /* no mpg case, (same as #else ) */
                if (!Get_Shape(&vp, SHAPE_EMPTY))
                    if (par->allchildrendisjoint && !par->transparent && par->drawableValid &&
                        !par->retained) { /* easy case */
                        Translate_Shape(&vp, canvas_get_x(par), canvas_get_y(par));
                        canvas_set_validclips(par, 0);
                        canvas_set_retainedclipnotempty(par, 1);
                        Differ_Shape(par->drawable, &vp, par->drawable);
                        if (cv->saveback)
                            cv_addsavebackrecord(par, cv);
                    } else
                        cv_save_sibs(cv, 0, &vp, cv->saveback, 1);
	    }
#else /* OWGX_OPTO_DAMAGE */
	    Translate_Shape(&vp, canvas_get_x(cv), canvas_get_y(cv));
            if (!Get_Shape(&vp, SHAPE_EMPTY))
                if (par->allchildrendisjoint && !par->transparent && par->drawableValid &&
                    !par->retained) { /* easy case */
                    Translate_Shape(&vp, canvas_get_x(par), canvas_get_y(par));
                    canvas_set_validclips(par, 0);
                    canvas_set_retainedclipnotempty(par, 1);
                    Differ_Shape(par->drawable, &vp, par->drawable);
                    if (cv->saveback)
                        cv_addsavebackrecord(par, cv);
                } else
                    cv_save_sibs(cv, 0, &vp, cv->saveback, 1);
#endif	/* OWGX_OPTO_DAMAGE */
	} else if (!par->drawableValid) {
    	    /* update parent drawable */
            par->drawableValid = 1;
            if (par->innerclip) {
            	Intersect_Shape(&par->visible, par->innerclip,
            	par->drawable);
            	Translate_Shape(par->drawable, -canvas_get_x(par),
            	-canvas_get_y(par));
            } else
                par->drawable = Copy_Shape(&par->visible, par->drawable,
                -canvas_get_x(par), -canvas_get_y(par));
            cv_subtract_opaque_children(par, par->drawable);
            Translate_Shape(par->drawable, canvas_get_x(par),
            canvas_get_y(par));
    	}
    } else {

        /*************************************************************/
        /* Update affected siblings' drawables and parent drawable   */
	/* and cv's visible part using R4 union method.  I didn't    */
	/* get around to this since R4 union method didn't give any  */
	/* good performance for any common case.		     */
        /*************************************************************/

    }

    /* cv's visible and drawable are not valid, cv's raster clips */
    /* will need to be recalculated.                              */
    canvas_set_validclips(cv, 0);
    canvas_set_retainedclipnotempty(cv, 1);

    if (cv->transparent == 0) {

        /*************************************************************/
        /* Deal with savebacks                                       */
        /*************************************************************/

	if (cv->saveback) {
	    static Static_Obj(shape, static struct class_SHAPE);
	    static int init;
	    if (init == 0) {
		Static_Shape(&shape, SHAPE_GENERIC, 0);
		init = 1;
	    }
	    Differ_Shape(&cv->outerclip, &vp, &shape);
	    /* The following if statement is now always executed. */
	    /* This way, saveback canvases that are partially     */
	    /* obscured when they are mapped will still work.     */
	    /* This fixes a Cadence complaint where their pop-up  */
	    /* menus would not restore when the pop-up was        */
	    /* partially off the screen.  However this also       */
	    /* introduces a bug.  If a saveback is mapped under   */
	    /* another canvas and that other canvas is moved or   */
	    /* unmapped, the saveback canvas will not restore the */
	    /* proper bits when it is unmapped.  This should be   */
	    /* an infrequent occurrence.                          */
	    if /*(Get_Shape(&shape, SHAPE_EMPTY))*/ (1) {
	        RASTER r;
	        CONTEXT scratch;
	        RASTER screen;
	        COORD_2D coord;
	        POINT_2D pt;
		mpg_saveback(cv, &vp, &shape);
	    }
	}

        /*************************************************************/
        /* Deal with visibility for this window (before damage)      */
        /*************************************************************/

        cv_figurevisibility(cv, 1, 1);

        /*************************************************************/
	/* Restore or damage visible parts of cv                     */
        /*************************************************************/

	if (cv->retained && canvas_get_retainedpart(cv) == 0)
	    cv_create_memoryraster(cv);
	mpg_prep_all(cv, &cv->visible, 0);
	
	if (cv->retained)
	    if (cv->whenmapped == 0 && savebits)
		cv_restore_from_retained(cv, &cv->visible, 0);
	    else
		cv_add_damage(cv, &cv->outerclip, 0, 0);
	else {
            cv_add_damage(cv, &cv->visible, 0, 1);
	}
    }

    /*************************************************************/
    /* Validate Windowgrabber clip                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo && canvas_get_screenpart(cv) &&
        ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
        Get_Raster(canvas_get_screenpart(cv), RAS_SCR_DB_RAS_COUNT)))
        cv_validatewgclip(par, cv->saveback?1:0);
#endif

    /*************************************************************/
    /* Map cv's children                                         */
    /*************************************************************/

    if (cv->transparent)
	for (child = rcanvas_of(cv->topchild); child;
	    child = rcanvas_of(child->prev)) {
	    cv_mapchild(child, 1);
	    cv->childmaybemapped = 1;
	}
    else
	cv_mapsubwindows(cv, 0, 0, visibleIsValid, &temp2);

    /*************************************************************/
    /* Unlock window-grabbed windows                             */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist) {
	if (cv->saveback)
	    sh_wg_save_under_up_end(canvas_get_screenpart(cv));
        sh_wg_unlockall(canvas_get_screenpart(cv));
    }
#endif
    oktocachedamage = 0;
    Unlock_Cursor;
}

static void
cv_mapchild(cv, savebits)
    RCANVAS cv;
{
    static Static_Obj(vp, static struct class_SHAPE);
    static int init;

    /*************************************************************/
    /* Make sure you want to be here                             */
    /*************************************************************/

    assert(cv->type != orphan_canvas_type);
    if (cv->mapped || !cv->maprequested)
	return;
    if (init == 0) {
	Static_Shape(&vp, SHAPE_GENERIC, 0);
	init = 1;
    }

    /*************************************************************/
    /* Mark this window as mapped                                */
    /*************************************************************/

    cv->mapped = 1;
    (void)cv_figure_visible_part(cv, 0, 0, &vp);

    canvas_set_validclips(cv, 0);
    canvas_set_retainedclipnotempty(cv, 1);

    if (cv->transparent == 0) {

        /*************************************************************/
        /* Update cv's visible part and affected younger siblings'   */
	/* drawables and parent drawable                             */
        /*************************************************************/

	Translate_Shape(&vp, canvas_get_x(cv), canvas_get_y(cv));
        if (!Get_Shape(&vp, SHAPE_EMPTY))
	    cv_save_sibs(cv, 0, &vp, 0, 1);

        /*************************************************************/
        /* Deal with visibility for this window (before damage)      */
        /*************************************************************/

        cv_figurevisibility(cv, 1, 1);

        /*************************************************************/
	/* Restore or damage visible parts of cv                     */
        /*************************************************************/

	if (cv->retained && canvas_get_retainedpart(cv) == 0)
	    cv_create_memoryraster(cv);
	mpg_prep_all(cv, &vp, 0);
	if (cv->retained)
	    if (cv->whenmapped == 0 && savebits)
		cv_restore_from_retained(cv, &cv->visible, 0);
	    else
		cv_add_damage(cv, &cv->outerclip, 0, 0);
	else {
            cv_add_damage(cv, &vp, 0, 1);
	}
    }

    /*************************************************************/
    /* Map cv's children                                         */
    /*************************************************************/

    for (cv = rcanvas_of(cv->topchild); cv; cv = rcanvas_of(cv->prev))
	cv_mapchild(cv, 1);

    return;
}


    /*************************************************************/
    /*************************************************************/
    /* UNMAP Procedures -- procedures concerned with unmapping   */
    /*     canvases                                              */
    /*************************************************************/
    /*************************************************************/

void
cv_unmap(cv, savebits, sendevent, from_configure, recursed)
    RCANVAS cv;
    int savebits, sendevent;
    int from_configure;
    int recursed;
{
    extern void (*cv_enqueueUnmapEvent) ();
    extern void cv_unmapchildren();
    RCANVAS p;
    COORD_2D coord;
    RCANVAS parent;
    int savebacks = 0;
    extern int oktocachedamage;
    extern int firsttimethrudamage;
#ifdef OWGX_OPTO_DAMAGE
    SHAPE planes_exposed[MPG_MAX_PLANEGROUPS];
#endif
    /*************************************************************/
    /* Make sure you want to be here                             */
    /*************************************************************/

    assert(!is_ref_zero(cv->parent));
    assert(cv->type != orphan_canvas_type);
    if (canvas_get_overlay(cv))
        return;
    if (!cv->mapped && sendevent && cv->maprequested)
        (*cv_enqueueUnmapEvent) (cv, from_configure, 0);
    if (!cv->mapped)
        return;

    /*************************************************************/
    /* Lock window-grabbed windows                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist) {
        sh_wg_lockall(canvas_get_screenpart(cv));
	if (cv->saveback)
	    sh_wg_save_under_down_begin(canvas_get_screenpart(cv));
    }
#endif
#ifdef OWGX_OPTO_DAMAGE
    /* Compute windows shape per each planegroup */
    if (cv_has_mpg(cv) && minimize_exposure) {
	memset(planes_exposed, 0, sizeof(SHAPE)*MPG_MAX_PLANEGROUPS);
	mpg_compute_total_planes(cv, planes_exposed, 1);
    }
#endif

    if (recursed == 0) {
	cv_overlaysdown();
	Lock_Cursor;
    }
    oktocachedamage = 1;
    firsttimethrudamage = 1;

    /*************************************************************/
    /* If cv is retained, save its visible parts to memory       */
    /*************************************************************/

    if (cv->transparent == 0 && savebits && cv->retained &&
	cv->complete == 0 && cv->whenmapped == 0) {
	SHAPE vp;
        vp = cv_figure_visible_part(cv, 1, 0, 0);
	Translate_Shape(vp, canvas_get_x(cv), canvas_get_y(cv));
	cv_save_to_retained(cv, vp);
	cv->complete = 1;
	Destroy_Shape(vp);
    }

    /*************************************************************/
    /* Unmap the children                                        */
    /*************************************************************/

    if (!is_ref_zero(cv->topchild) && cv->transparent == 0)
        cv_unmapchildren(cv, 1, sendevent);
    else if (!is_ref_zero(cv->topchild)) {
	for (p = cv->bottomchild; p; p = rcanvas_of(p->next))
	    cv_unmap(p, 1, 0, from_configure, 1);
    }

    /*************************************************************/
    /* Send the Unmap event                                      */
    /*************************************************************/

    if (sendevent) {
	cv->mapped = 0; /* so event distribution will work right */
        (*cv_enqueueUnmapEvent) (cv, from_configure, 0);
	cv->mapped = 1;

	/*
         * Do any checks needed when an X window becomes "unviewable".
	 */
	if (cv->xwindowstuff) {
	    REF cvref;

	    assign_ref(cvref, cv);
	    (*cv_DeleteWindowFromAnyEvents)(cvref, FALSE);
	}
    }

    if (cv->visinterest)
        cv->visibility = Totally_Obscured; /* send no event for cv */
    parent = rcanvas_of(cv->parent);

    /*************************************************************/
    /* Validate Windowgrabber clip                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo && canvas_get_screenpart(cv) &&
        ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
        Get_Raster(canvas_get_screenpart(cv), RAS_SCR_DB_RAS_COUNT))) {
	cv->mapped = 0;	/* So the validate will work */
        cv_validatewgclip(parent,  cv->saveback?2:0);
	cv->mapped = 1;
    }
#endif

    if (cv->transparent == 0) {
	static SHAPE vp;
	if (vp == 0)
	    vp = Create_Shape(SHAPE_GENERIC, 0);

        /*************************************************************/
        /* Get the visible part of cv                                */
        /*************************************************************/

	/* it's in cv->visible cv_figure_visible_part(cv, 0, 0, vp) */

        /*************************************************************/
        /* Deal with savebacks                                       */
        /*************************************************************/

	if (cv->saveback == 0 && canvas_get_savebackpart(cv)) {
	    mpg_free_savebacks(cv);
	}
        if (cv->saveback && canvas_get_savebackpart(cv)) {
	    CONTEXT scratch;
	    static SHAPE shape;
	    POINT_2D pt;
	    savebacks = mpg_restore_savebacks(cv);
        }

	cv->mapped = 0;

        /*************************************************************/
        /* Updated affected younger siblings' drawables              */
        /*************************************************************/
#ifdef OWGX_OPTO_DAMAGE
	if (!cv_has_mpg(cv) && savebacks == 0 &&
	    rcanvas_of(parent->topchild) == cv &&
	    is_ref_zero(cv->prev) && parent->retained == 0 &&
	    parent->innerclip == 0 && parent->transparent == 0) { /* x11perf */
	    Copy_Shape(&cv->visible, vp,
		       canvas_get_x(parent), canvas_get_y(parent));
	    canvas_set_validclips(parent, 0);
	    canvas_set_retainedclipnotempty(parent, 1);
	    Copy_Shape(&parent->visible, parent->drawable, 0, 0);
	    mpg_prep_all(parent, vp, 0);
	    cv_add_damage(parent, vp, 0, 1);
	} else if (!cv_has_mpg(cv) || !minimize_exposure) {
	    cv_restore_sibs(cv, rcanvas_of(cv->prev), &cv->visible, savebacks, 1, 0);
	} else { /* MPG "optimized" case */
	    SHAPE temp;
	    static SHAPE planes_not_exposed[MPG_MAX_PLANEGROUPS];
	    /* Get a copy of the outer clip, translated to local coords */
	    temp = Copy_Shape(&cv->outerclip, NULL, -canvas_get_x(cv),
					 -canvas_get_y(cv));
	    cv_trim_clip(cv, temp); /* Trim to parent's edges */
	    /* to screen */
	    Translate_Shape(temp, canvas_get_screenposx(cv),
				canvas_get_screenposy(cv));
	    compute_planegroups_not_available(cv, temp, 0, planes_not_exposed);
	    mpg_expose_sibs(cv, rcanvas_of(cv->prev), temp, planes_exposed,
			    planes_not_exposed, savebacks);
	    mpg_free_shapesplanes(planes_not_exposed);
	    Destroy_Shape(temp);
	}

#else
	if (savebacks == 0 && rcanvas_of(parent->topchild) == cv &&
	    is_ref_zero(cv->prev) && parent->retained == 0 &&
	    parent->innerclip == 0 && parent->transparent == 0) { /* x11perf */
	    Copy_Shape(&cv->visible, vp,
		       canvas_get_x(parent), canvas_get_y(parent));
	    canvas_set_validclips(parent, 0);
	    canvas_set_retainedclipnotempty(parent, 1);
	    Copy_Shape(&parent->visible, parent->drawable, 0, 0);
	    mpg_prep_all(parent, vp, 0);
	    cv_add_damage(parent, vp, 0, 1);
	} else
	    cv_restore_sibs(cv, rcanvas_of(cv->prev), &cv->visible, savebacks, 1, 0);
#endif
	if (!cv_isroot(cv)) {
            cv_clearallsavebacks(cv);
	    cv_clearsavebacks(parent);
	}
    }
    cv->visibleValid = 0;
    cv->drawableValid = 0;
    canvas_set_validclips(cv, 0);
    canvas_set_retainedclipnotempty(cv, 1);
    cv->mapped = 0;

    /*************************************************************/
    /* Unlock window-grabbed windows                             */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist) {
	if (cv->saveback)
	    sh_wg_save_under_down_end(canvas_get_screenpart(cv));
        sh_wg_unlockall(canvas_get_screenpart(cv));
    }
#endif
#ifdef OWGX_OPTO_DAMAGE
    if (cv_has_mpg(cv) && minimize_exposure) {
	mpg_free_shapesplanes(planes_exposed);
    }
#endif
    oktocachedamage = 0;
    if (recursed == 0)
	Unlock_Cursor;
}

static void
cv_unmapchildren(par, savebits, sendevent)
    RCANVAS par;
    int savebits;
    int sendevent;
{
    RCANVAS cv;

    par->allchildrenunmapped = 1;
    par->childmaybemapped = 0;
    par->allchildrensolid = 1;
    for (cv = rcanvas_of(par->topchild); cv; cv = rcanvas_of(cv->prev))
	if (cv->mapped) {
	    if (cv->transparent == 0) {
	        if (savebits && cv->retained && cv->complete == 0 &&
            	cv->whenmapped == 0) {
		    SHAPE vp;
	            vp = cv_figure_visible_part(cv, 1, 0, 0);
		    Translate_Shape(vp, canvas_get_x(cv), canvas_get_y(cv));
		    cv_save_to_retained(cv, vp);
		    cv->complete = 1;
		    Destroy_Shape(vp);
		}
		if (cv->visinterest)
		    cv->visibility = Totally_Obscured;
                if (canvas_get_savebackpart(cv))
                    mpg_free_savebacks(cv);
		if (cv->oldvalidsavebacks)
	            cv_clearsavebacks(cv);
	    }
	    cv->visibleValid = 0;
	    cv->drawableValid = 0;
	    if (!is_ref_zero(cv->topchild))
		cv_unmapchildren(cv, 1, sendevent);
	    canvas_set_validclips(cv, 0);
	    canvas_set_retainedclipnotempty(cv, 1);
	    cv->mapped = 0;
	    if (sendevent && cv->xwindowstuff) {
		REF cvref;

		/*
		 * Do any checks needed when an X window becomes "unviewable".
		 */
		assign_ref(cvref, cv);
		(*cv_DeleteWindowFromAnyEvents)(cvref, FALSE);
	    }
	} else
	    par->allchildrenunmapped = 0;
}


    /*************************************************************/
    /*************************************************************/
    /* RESHAPE Procedures -- procedures concerned with reshaping */
    /*     canvases in and out of the window tree                */
    /*************************************************************/
    /*************************************************************/

/*
 * cs_canvasshape -
 * 	NOTE that the outer clip shape is in the orphan_canvas struct.
 */
SHAPE 
cs_canvasshape(cvref)
    REF cvref;
{
    if (cvref.type == xn_canvas_type) {
	RCANVAS cv = rcanvas_of(cvref);
	SHAPE shape = Copy_Shape(&cv->outerclip, NULL,
				 -canvas_get_x(cv), -canvas_get_y(cv));
	return shape;
    } else {
	OCANVAS cvptr = ocanvas_of(cvref);
	Use_Obj(&cvptr->outerclip);
	return &cvptr->outerclip;
    }
}

/*
 * cv and its retained descendents have their visible parts saved.
 */
static void
cv_save_child(cv)
    RCANVAS cv;
{
    extern SHAPE cv_figure_visible_part();
    RCANVAS child;
    COORD_2D coord;
    static Static_Obj(toSave, static struct class_SHAPE);
    static int init;

    if (init == 0) {
	Static_Shape(&toSave, SHAPE_GENERIC, 0);
	init = 1;
    }
    if (cv->mapped && cv->retained && cv->transparent == 0) {
        if (cv->retained && cv->retainedpart == 0)
	    cv_create_memoryraster(cv);
	(void)cv_figure_visible_part(cv, 1, 0, &toSave);
	Translate_Shape(&toSave, canvas_get_x(cv), canvas_get_y(cv));
	cv_save_to_retained(cv, &toSave);
    }
    if (cv->mapped)
	for (child = rcanvas_of(cv->topchild); child;
	    child = rcanvas_of(child->prev))
            cv_save_child(child);
}

/*
 * visible is in it's parent's coordinate system.  All cv's descendants
 * visibles and drawables are recalculated as well as cv's drawable
 * if it has children.
 */
static void
cv_refigurevisibles(cv, visible)
    RCANVAS cv;
    SHAPE visible;
{
    RCANVAS child;
    SHAPE universe = Copy_Shape(visible, NULL, 0, 0);
    if (cv->innerclip)
	Intersect_Shape(universe, cv->innerclip, universe);
    Translate_Shape(universe, -canvas_get_x(cv), -canvas_get_y(cv));
    for (child = rcanvas_of(cv->topchild); child;
	child = rcanvas_of(child->prev)) {
	if (child->mapped) {
	    Intersect_Shape(&child->outerclip, universe, &child->visible);
            cv_figurevisibility(child, 1, 0);
	    cv_refigurevisibles(child, &child->visible);
	    if (!child->transparent)
		Differ_Shape(universe, &child->outerclip, universe);
	    else {
		SHAPE chopper = Copy_Shape(&child->outerclip, NULL,
		-canvas_get_x(child), -canvas_get_y(child));
		cv_only_opaque_children(child, chopper);
		Translate_Shape(chopper,
		canvas_get_x(child), canvas_get_y(child));
		Differ_Shape(universe, chopper, universe);
		Destroy_Shape(chopper);
	    }
	}
    }
    if (rcanvas_of(cv->topchild)) {
	Translate_Shape(universe, canvas_get_x(cv), canvas_get_y(cv));
	if (cv->drawable == 0) {
	    cv->drawable = universe;
	    cv->drawableValid = 1;
	} else {
	    Copy_Shape(universe, cv->drawable, 0, 0);
	    Destroy_Shape(universe);
	    cv->drawableValid = 1;
	}
    } else {
	cv->drawableValid = 0;
	Destroy_Shape(universe);
    }
}

/*
 * shape is in cv's coordinate system.  All the visibles are
 * already valid.  Simply restore or send damage.  shape is
 * modified, but it is not destroyed.
 */
void
cv_restore_and_damage_tree(cv, shape, alwaysDamage, extendDamage)
    RCANVAS cv;
    SHAPE shape; /* the visible damage */
    int alwaysDamage, extendDamage;
{
    extern void cv_restore_from_retained();
    extern void cv_add_damage();
    SHAPE border = 0;
    RCANVAS child;
    int leaf = 0;

    if (cv->innerclip && rcanvas_of(cv->topchild)) {
	border = Copy_Shape(cv->innerclip, NULL,
	-canvas_get_x(cv), -canvas_get_y(cv));
	Differ_Shape(shape, border, border);
	Differ_Shape(shape, border, shape);
    }
    for (child = rcanvas_of(cv->topchild);
	child && !Get_Shape(shape, SHAPE_EMPTY);
	child = rcanvas_of(child->prev)) {
	if (child->mapped && Overlap_Shape(shape, &child->outerclip)) {
	    if (is_ref_zero(child->topchild)) {
	        /* child is a leaf */
		if (child->transparent == 0) {
		    mpg_prep_all(child, shape, 1);
		    if (child->retained && alwaysDamage == 0)
			cv_restore_from_retained(child, shape, 1);
		    else
			cv_add_damage(child, shape, 1, 1);
		} else if (extendDamage) {
		    SHAPE tranShape = Create_Shape(SHAPE_GENERIC, 0);
	            Intersect_Shape(shape, &child->visible, tranShape);
		    cv_restore_sibs(child, rcanvas_of(child->prev), tranShape, 0, 1, 1);
		    Destroy_Shape(tranShape);
		}
		leaf = 1;
	    /* recurse */
	    } else {
		SHAPE childShape = Create_Shape(SHAPE_GENERIC, 0);
	        Intersect_Shape(shape, &child->visible, childShape);
	        Translate_Shape(childShape, -canvas_get_x(child), -canvas_get_y(child));
		cv_restore_and_damage_tree(child, childShape, alwaysDamage, extendDamage);
		Destroy_Shape(childShape);
	    }
	    /* update shape */
	    if (child->transparent && !extendDamage && !leaf) {
		SHAPE chopper = Create_Shape(SHAPE_GENERIC, 0);
	        Intersect_Shape(shape, &child->visible, chopper);
		Translate_Shape(chopper, -canvas_get_x(child), -canvas_get_y(child));
		cv_only_opaque_children(child, chopper);
		Translate_Shape(chopper, canvas_get_x(child), canvas_get_y(child));
		    
		Differ_Shape(shape, chopper, shape);
		Destroy_Shape(chopper);
	    } else if (!child->transparent || extendDamage)
		Differ_Shape(shape, &child->visible, shape);
	}
    }
    /* the children are done, now do cv */
    if (!Get_Shape(shape, SHAPE_EMPTY) || border) {
        Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
	/* deal with retained and saveback canvases */
	if (border) {
	    Translate_Shape(border, canvas_get_x(cv), canvas_get_y(cv));
	    Union_Shape(shape, border, shape);
	    Destroy_Shape(border);
	}
	if (cv->transparent == 0) {
	    mpg_prep_all(cv, shape, 1);
	    if (cv->retained && alwaysDamage == 0)
		cv_restore_from_retained(cv, shape, 1);
	    else
		cv_add_damage(cv, shape, 1, 1);
	} else if (extendDamage)
    	    cv_restore_sibs(cv, rcanvas_of(cv->prev), shape, 0, 1, 1);
    }
}

/*
 * cv_setcanvasshapewithrule(gc, cv, rule, Shape, deltaBW)
 *
 * Sets the shape of cv to a copy of the current path of gc
 * cv_newpath(gc) is then called.  Note that after this procedure is
 * called, any other contexts that point to cv will have a bad
 * transformation. Takes a pointer to rooted_canvas ONLY.
 *
 */
void
cv_setcanvasshapewithrule(gc, cv, rule, Shape, deltaBW)
    GRAPHICS_CONTEXT gc;
    RCANVAS cv;
    CTX_area_style rule;
    SHAPE Shape;
    int deltaBW;
{
    extern void cv_setcanvasshape();
    extern Bool MakeWindowOptional();
    static Static_Obj(outerclip, static struct class_SHAPE);
    static Static_Obj(innerclip, static struct class_SHAPE);
    static int init;

    REF		cvref;
    RMATRIX	matrix;
    SHAPE 	curshape;
    int		newX, newY, newW, newH,
		oldX, oldY, oldW, oldH,
     	        scrX, scrY, shapeX, shapeY;
    float	user_dx, user_dy;
    int		gccvscrX, gccvscrY;
    int		newCoord, isgccvRoot, isRoot = cv_isroot(cv);
    int	        rectshape, emptyshape, noinner = 0, borderW = 0;
    RCANVAS 	gccv, par = is_ref_zero(cv->parent)?0:rcanvas_of(cv->parent);

    /*************************************************************/
    /* Make sure you want to be here                             */
    /*************************************************************/
    assign_ref(cvref, cv);
 
    if (canvas_get_overlay(cv))
        return;

    if (cv->xwindowstuff) 
        borderW = cv->xwindowstuff->borderWidth; 

    /*************************************************************/
    /* Initialize some variables                                 */
    /*************************************************************/

    assert(cv->type == xn_canvas_type);
    if (!init) {
	Static_Shape(&innerclip, SHAPE_GENERIC, 0);
	Static_Shape(&outerclip, SHAPE_GENERIC, 0);
	init = 1;
    }

    gccv = rcanvas_of(gc_get_canvas(gc));
    isgccvRoot = cv_isroot(gccv);

    oldX = canvas_get_x(cv);
    oldY = canvas_get_y(cv);
    oldW = canvas_get_width(cv);
    oldH = canvas_get_height(cv);

    /* Save the actual new root shape in tmpDam, and put the clipped  */
    /* root shape in innerclip, since root never uses them normally.  */

    if (isRoot)
	if (cv->tmpDam) {
    	    oldX = Get_Shape(cv->tmpDam, SHAPE_XMIN);
    	    oldY = Get_Shape(cv->tmpDam, SHAPE_YMIN);
    	    oldW = Get_Shape(cv->tmpDam, SHAPE_XMAX)-oldX;
    	    oldH = Get_Shape(cv->tmpDam, SHAPE_YMAX)-oldY;
        }

    gccvscrX = canvas_get_screenposx(gccv);
    gccvscrY = canvas_get_screenposy(gccv);

    if (isgccvRoot)
	if (gccv->tmpDam) {
    	    gccvscrX = Get_Shape(gccv->tmpDam, SHAPE_XMIN) - canvas_get_x(gccv);
    	    gccvscrY = Get_Shape(gccv->tmpDam, SHAPE_YMIN) - canvas_get_y(gccv);
	}
    
    /*************************************************************/
    /* Get the current path                                      */
    /*************************************************************/

    curshape = cv_currentpathwithrule(gc, rule);
    rectshape = Get_Shape(curshape, SHAPE_RECT);
    emptyshape = Get_Shape(curshape, SHAPE_EMPTY);
    cv_newpath(gc);

    /*************************************************************/
    /* Non-empty current path                                    */
    /*************************************************************/
    if (!emptyshape) {
        shapeX = Get_Shape(curshape, SHAPE_XMIN);
        shapeY = Get_Shape(curshape, SHAPE_YMIN);
        newW = Get_Shape(curshape, SHAPE_XMAX) - shapeX;
        newH = Get_Shape(curshape, SHAPE_YMAX) - shapeY;
        scrX = (isgccvRoot?canvas_get_screenposx(gccv):gccvscrX) + shapeX;
        scrY = (isgccvRoot?canvas_get_screenposy(gccv):gccvscrY) + shapeY;
        newX = scrX - (isRoot?-canvas_get_x(cv):canvas_get_screenposx(par));
        newY = scrY - (isRoot?-canvas_get_y(cv):canvas_get_screenposy(par));
 
        /*************************************************************/
        /* Deal with the transform                                   */
        /*************************************************************/
 
        user_dx = 0.0;
        user_dy = 0.0;
	newCoord = (matrix[1][1] < 0) && (newH != oldH);
        Read_3x2_Transform(gc_get_transform(gc), matrix);
        if (gccv == cv) {
	    if (isRoot || newCoord)
                cv_idtransform (gc_get_transform(gc),
                isRoot?(float)(scrX-gccvscrX):0.0,
                isRoot?(float)(scrY-gccvscrY + newCoord?(newH-oldH):0):
	        (float)(newCoord?(newH-oldH):0),
                &user_dx, &user_dy);
	    if (deltaBW || (int)user_dx || (int)user_dy)
                cv_mtranslate(matrix, user_dx + (float)deltaBW,
                user_dy + (float)deltaBW);
        } else {
            cv_idtransform (gc_get_transform(gc),
            (float) ((isgccvRoot?canvas_get_screenposx(gccv):gccvscrX)-
            (isRoot?canvas_get_screenposx(cv):scrX)),
            (float) ((isgccvRoot?canvas_get_screenposy(gccv):gccvscrY)-
            (isRoot?canvas_get_screenposy(cv):scrY)),
            &user_dx, &user_dy);
            cv_mtranslate(matrix, user_dx, user_dy);
        }
	/* regular NeWS canvases */
        (void)Copy_Shape(curshape, &outerclip, 0, 0);
        (void)Copy_Shape(curshape, &innerclip, 0, 0);

#ifdef SHAPEEXT
	if (cv_xstuff(cv)) {
	    if (Shape) {
                Box_Shape(&outerclip, oldX, oldY, oldW, oldH);
                Box_Shape(&innerclip, oldX + borderW, oldY + borderW,
                oldW - 2*borderW, oldH - 2*borderW);
        	xnewscopy((char *)matrix,
        	(char *)canvas_get_transform(cv), sizeof(RMATRIX));
        	if (deltaBW)
           	    cv_mtranslate(matrix, (float)deltaBW, (float)deltaBW);
	    } else {
                Box_Shape(&outerclip, shapeX, shapeY, newW, newH);
                Box_Shape(&innerclip, shapeX + borderW, shapeY + borderW,
                newW - 2*borderW, newH - 2*borderW);
	    }
            if (Shape) { /* update bound shape */
                if (Get_Shape(Shape, SHAPE_EMPTY)) { /* clear bound shape */
                    if (cv_optional(cv) && cv_boundingshape(cv)) {
                        Destroy_Shape(cv_boundingshape(cv));
			cv_setboundingshape(cv, NULL);
		    }
                } else { /* assign bound shape */
                    if (!cv_optional(cv))
                        MakeWindowOptional(cvref);
                    cv_setboundingshape(cv, Copy_Shape(Shape, cv_boundingshape(cv),
                    (isgccvRoot?canvas_get_screenposx(gccv):gccvscrX) -
                    (isRoot?(oldX-canvas_get_x(cv)):canvas_get_screenposx(cv)),
                    (isgccvRoot?canvas_get_screenposy(gccv):gccvscrY) -
                    (isRoot?(oldY-canvas_get_y(cv)):canvas_get_screenposy(cv))));
                    (void)Copy_Shape(cv_boundingshape(cv), curshape, oldX, oldY);
                    Intersect_Shape(curshape, &outerclip, &outerclip);
                }
                if (cv_optional(cv) && cv_clipshape(cv)) {
		    if (deltaBW)
                        Translate_Shape(cv_clipshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_clipshape(cv), curshape, oldX, oldY);
                    Intersect_Shape(curshape, &innerclip, &innerclip);
		}
            } else if (!rectshape) { /* assign bound shape */
                if (!cv_optional(cv))
                    MakeWindowOptional(cvref);   
                cv_setboundingshape(cv, Copy_Shape(curshape,
		cv_boundingshape(cv), -shapeX, -shapeY));
                (void)Copy_Shape(curshape, &outerclip, 0, 0);
                if (cv_optional(cv) && cv_clipshape(cv)) {
		    if (deltaBW)
                        Translate_Shape(cv_clipshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_clipshape(cv), curshape, shapeX, shapeY);
                    Intersect_Shape(curshape, &innerclip, &innerclip);
		}
            } else { /* curshape rectangular */
                if (cv_optional(cv) && cv_boundingshape(cv)) {
		    if (deltaBW)
		        Translate_Shape(cv_boundingshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_boundingshape(cv), curshape, shapeX, shapeY);
                    Intersect_Shape(curshape, &outerclip, &outerclip);
		}
                if (cv_optional(cv) && cv_clipshape(cv)) {
		    if (deltaBW)
                        Translate_Shape(cv_clipshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_clipshape(cv), curshape, shapeX, shapeY);
                    Intersect_Shape(curshape, &innerclip, &innerclip);
		}
	    }
            Intersect_Shape(&outerclip, &innerclip, &innerclip);
	    if (isRoot) {
	        if (Shape)
                    Box_Shape(&outerclip, oldX, oldY, oldW, oldH);
                else
		    Box_Shape(&outerclip, shapeX, shapeY, newW, newH);
	    }
	}
#endif

	if (isRoot) {
	    if (!Shape) {
    	        Translate_Shape(&outerclip,
	        isgccvRoot?canvas_get_screenposx(gccv):gccvscrX,
	        isgccvRoot?canvas_get_screenposy(gccv):gccvscrY);
    	        Translate_Shape(&innerclip,
	        isgccvRoot?canvas_get_screenposx(gccv):gccvscrX,
	        isgccvRoot?canvas_get_screenposy(gccv):gccvscrY);
	    } else {
                Translate_Shape(&outerclip, -canvas_get_x(cv), -canvas_get_y(cv));
                Translate_Shape(&innerclip, -canvas_get_x(cv), -canvas_get_y(cv));
	    }
        } else {
	    if (!Shape) {
                Translate_Shape(&outerclip, newX - shapeX, newY - shapeY);
                Translate_Shape(&innerclip, newX - shapeX, newY - shapeY);
	    }
	    Differ_Shape(&outerclip, &innerclip, curshape);
    	    noinner = Get_Shape(curshape, SHAPE_EMPTY);
	}

    /*************************************************************/
    /* Empty current path                                        */
    /*************************************************************/
    } else { 
	xnewscopy((char *)matrix,
	(char *)canvas_get_transform(cv), sizeof(RMATRIX));
        if (deltaBW)
            cv_mtranslate(matrix, (float)deltaBW, (float)deltaBW);
        /* regular NeWS canvases */
        if (isRoot) {
	    if (cv->innerclip) {
                (void)Copy_Shape(cv->tmpDam, &outerclip, 0, 0);
                (void)Copy_Shape(cv->innerclip, &innerclip, 0, 0);
	    } else {
                (void)Copy_Shape(&cv->outerclip, &outerclip, 0, 0);
                (void)Copy_Shape(&cv->outerclip, &innerclip, 0, 0);
	    }
        } else {
            (void)Copy_Shape(&cv->outerclip, &outerclip, 0, 0);
	    if (cv->innerclip)
                (void)Copy_Shape(cv->innerclip, &innerclip, 0, 0);
	    else
                (void)Copy_Shape(&cv->outerclip, &innerclip, 0, 0);
        }

#ifdef SHAPEEXT
	if (cv_xstuff(cv)) {
            Box_Shape(&outerclip, oldX, oldY, oldW, oldH);
            Box_Shape(&innerclip, oldX + borderW, oldY + borderW,
            oldW - 2*borderW, oldH - 2*borderW);
            if (Shape) { /* update clip shape */
                if (Get_Shape(Shape, SHAPE_EMPTY)) { /* clear clip shape */
                    if (cv_optional(cv) && cv_clipshape(cv)) {
                        Destroy_Shape(cv_clipshape(cv));
                        cv_setclipshape(cv, NULL);
                    }
                } else { /* assign clip shape */
                    if (!cv_optional(cv))
                        MakeWindowOptional(cvref);
                    cv_setclipshape(cv, Copy_Shape(Shape, cv_clipshape(cv),
                    (isgccvRoot?canvas_get_screenposx(gccv):gccvscrX) -
                    (isRoot?(oldX-canvas_get_x(cv)):canvas_get_screenposx(cv)),
                    (isgccvRoot?canvas_get_screenposy(gccv):gccvscrY) -
                    (isRoot?(oldY-canvas_get_y(cv)):canvas_get_screenposy(cv))));
                    (void)Copy_Shape(cv_clipshape(cv), curshape, oldX, oldY);
                    Intersect_Shape(curshape, &innerclip, &innerclip);
                }
                if (cv_optional(cv) && cv_boundingshape(cv)) {
		    if (deltaBW)
                        Translate_Shape(cv_boundingshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_boundingshape(cv), curshape, oldX, oldY);
                    Intersect_Shape(curshape, &outerclip, &outerclip);
		}
            } else {
                if (cv_optional(cv) && cv_boundingshape(cv)) {
		    if (deltaBW)
                        Translate_Shape(cv_boundingshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_boundingshape(cv), curshape, oldX, oldY);
                    Intersect_Shape(curshape, &outerclip, &outerclip);
		}
                if (cv_optional(cv) && cv_clipshape(cv)) {
		    if (deltaBW)
                        Translate_Shape(cv_clipshape(cv), deltaBW, deltaBW);
                    (void)Copy_Shape(cv_clipshape(cv), curshape, oldX, oldY);
                    Intersect_Shape(curshape, &innerclip, &innerclip);
		}
	    }
            Intersect_Shape(&outerclip, &innerclip, &innerclip);
            if (isRoot)
                Box_Shape(&outerclip, oldX, oldY, oldW, oldH);
	}
#endif
    
        if (isRoot) {
            Translate_Shape(&outerclip, -canvas_get_x(cv), -canvas_get_y(cv));
            Translate_Shape(&innerclip, -canvas_get_x(cv), -canvas_get_y(cv));
	} else {
	    Differ_Shape(&outerclip, &innerclip, curshape);
    	    noinner = Get_Shape(curshape, SHAPE_EMPTY);
	}
    }

    /*************************************************************/
    /* Set the shape                                             */
    /*************************************************************/

    if (emptyshape || Shape)
        cv_setcanvasshape(cv, &outerclip, noinner?0:&innerclip,
	oldX, oldY, oldW, oldH, matrix, deltaBW);
    else
        cv_setcanvasshape(cv, &outerclip, noinner?0:&innerclip,
        newX, newY, newW, newH, matrix, deltaBW);

    /*************************************************************/
    /* Deal with the overlay (if any)                            */
    /*************************************************************/

    if (!isRoot && !is_ref_zero(canvas_get_hasoverlay(cv))) {
	RCANVAS overlay;
        overlay = rcanvas_of(canvas_get_hasoverlay(cv));
        (void)Copy_Shape(&cv->outerclip, &overlay->outerclip, 0, 0);
        xnewscopy((char *)canvas_get_transform(overlay),
        (char *)matrix, sizeof(RMATRIX));
    }

    /*************************************************************/
    /* Clean up                                                  */
    /*************************************************************/

    if (gccv == cv) {
        cv_initmatrix(gc);
	cv_initclip(gc);
    }
    Destroy_Shape(curshape);
}

/*
 * cv_setcanvasshape(cv, outer, inner, x, y, w, h, matrix, deltaBW)
 * 
 * Outer and inner (if any) are in their parent's coordinate
 * system, ready to be assigned.
 */
void
cv_setcanvasshape(cv, outer, inner, newX, newY, newW, newH, matrix, deltaBW)
    RCANVAS cv;
    SHAPE outer;
    SHAPE inner;
    RMATRIX matrix;
    int deltaBW, newX, newY, newW, newH;
{
    extern void (*cv_enqueueGravityEvent) ();
    extern void cv_set_width_height();
    extern SHAPE cv_figure_visible_part();
    extern void cv_clearallsavebacks();
    extern void cv_add_damage();
    extern void cv_restore_sibs();
    extern void cv_save_sibs();

    static Static_Obj(oldVis, static struct class_SHAPE);
    static Static_Obj(newVis, static struct class_SHAPE);
    static Static_Obj(newVisLocal, static struct class_SHAPE);
    static Static_Obj(temp, static struct class_SHAPE);
    static Static_Obj(oldVisNoBorder, static struct class_SHAPE);
    static Static_Obj(newVisNoBorder, static struct class_SHAPE);
    static Static_Obj(old_outer, static struct class_SHAPE);
    static SHAPE old_shapes[MPG_MAX_PLANEGROUPS];
    static SHAPE planes_na[MPG_MAX_PLANEGROUPS];
    static int init;


    RCANVAS 	child, par; 
    int 	bdeltaX, bdeltaY, deltaX, deltaY, deltaW, deltaH,
    		oldX, oldY, oldW, oldH, lowX, highX, lowY, highY;
    int		gravity, semidisjoint;
    int		isRoot = cv_isroot(cv);
    int		cvhaschildren = (!is_ref_zero(cv->topchild));

    if (init == 0) {
	Static_Shape(&oldVis, SHAPE_GENERIC, 0);
	Static_Shape(&newVis, SHAPE_GENERIC, 0);
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	Static_Shape(&newVisLocal, SHAPE_GENERIC, 0);
	Static_Shape(&oldVisNoBorder, SHAPE_GENERIC, 0);
	Static_Shape(&newVisNoBorder, SHAPE_GENERIC, 0);
	Static_Shape(&old_outer, SHAPE_GENERIC, 0);
	init = 1;
    }
 
    /*************************************************************/
    /* Clear most of the hint flags                              */
    /*************************************************************/
 
    cv->allchildrendisjoint = 0;
    cv->tryforalldisjoint = 1;
    cv->allchildrensolid = 0;
    par = rcanvas_of(cv->parent);
    if (!isRoot)
	if (par) { /* for now, optimize later */
            par->allchildrendisjoint = 0;
            par->tryforalldisjoint = 1;
            par->allchildrensolid = 0;
        }

    /*************************************************************/
    /* Figure out oldX and oldY and oldW and oldH                */
    /*************************************************************/

    oldX = canvas_get_x(cv);
    oldY = canvas_get_y(cv);
    oldW = canvas_get_width(cv);
    oldH = canvas_get_height(cv);

    /* Save the actual new root shape in tmpDam, and put the clipped  */
    /* root shape in innerclip, since root never uses them normally   */

    if (isRoot)
	if (inner) {
            if (cv->tmpDam) {
                oldX = Get_Shape(cv->tmpDam, SHAPE_XMIN);
                oldY = Get_Shape(cv->tmpDam, SHAPE_YMIN);
                oldW = Get_Shape(cv->tmpDam, SHAPE_XMAX)-oldX;
                oldH = Get_Shape(cv->tmpDam, SHAPE_YMAX)-oldY;
            }
            cv->tmpDam = Copy_Shape(outer, cv->tmpDam,
            canvas_get_x(cv), canvas_get_y(cv));
            Intersect_Shape(inner, cv->screeninfo->maxShape, inner);
            Translate_Shape(inner, canvas_get_x(cv),
            canvas_get_y(cv));
	}
 
    deltaX = newX - oldX;
    deltaY = newY - oldY;
    deltaW = newW - oldW;
    deltaH = newH - oldH;
    
    /*************************************************************/
    /* Reshape unmapped canvases and return                      */
    /*************************************************************/

    if (!cv->mapped) {

        /*************************************************************/
        /* Copy the new outerclip and innerclip (if any)             */
        /*************************************************************/

	if (isRoot) {
	    if (!inner)
	        (void)Copy_Shape(outer, &cv->outerclip, 0, 0);
	} else
	    (void)Copy_Shape(outer, &cv->outerclip, 0, 0);
        if (!inner) {
            if (!isRoot && cv->innerclip) {
                Destroy_Shape(cv->innerclip);
                cv->innerclip = 0;
            }
        } else
            cv->innerclip = Copy_Shape(inner, cv->innerclip, 0, 0);
 
        /*************************************************************/
        /* Set the new raster origins and dimensions                 */
        /*************************************************************/
 
        if (newX != oldX || newY != oldY)
            cv_set_pos(cv, newX, newY);
        if (deltaW || deltaH)
            cv_set_width_height(cv, newW, newH);
 
        /*************************************************************/
        /* Move the canvas children according to their window        */
        /* gravities.                                                */
        /*************************************************************/
 
        for (child = rcanvas_of(cv->topchild); child;
            child = rcanvas_of(child->prev)) {
            int dx, dy, sendgravity = 0;
	    dx = dy = deltaBW;
	    if (isRoot)
		if (inner) {
		    dx += deltaX;
		    dy += deltaY;
		}
            switch (child->winGravity) {
                case NorthWestGravity:
                    break;
                case NorthGravity:
                    dx += deltaW/2;
		    sendgravity = 1;
                    break;
                case NorthEastGravity:
                    dx += deltaW;
		    sendgravity = 1;
                    break;
                case EastGravity:
                    dx += deltaW;
                    dy += deltaH/2;
		    sendgravity = 1;
                    break;
                case SouthEastGravity:
                    dx += deltaW;
                    dy += deltaH;
		    sendgravity = 1;
                    break;
                case SouthGravity:
                    dx += deltaW/2;
                    dy += deltaH;
		    sendgravity = 1;
                    break;
                case SouthWestGravity:
                    dy += deltaH;
		    sendgravity = 1;
                    break;
                case WestGravity:
                    dy += deltaH/2;
		    sendgravity = 1;
                    break;
                case CenterGravity:
                    dx += deltaW/2;
                    dy += deltaH/2;
		    sendgravity = 1;
                    break;
                case StaticGravity:
                    dx = -deltaW;
                    dy = -deltaH;
		    sendgravity = 1;
                    break;
                default:
                    break;
            }
            if (dx || dy ) {
                cv_set_pos(child, canvas_get_x(child) + dx,
                canvas_get_y(child) + dy);
                Translate_Shape(&child->outerclip, dx, dy);
                if (child->innerclip)
                    Translate_Shape(child->innerclip, dx, dy);
		if (sendgravity)
                    (*cv_enqueueGravityEvent)(child);
            }
        }

	/*************************************************************/
	/* Invalidate cv and clean up                                */
	/*************************************************************/

	if (cvhaschildren) {
	    cv_invalidate_clip(cv, 1);
	} else {
	    canvas_set_validclips(cv, 0);
	    canvas_set_retainedclipnotempty(cv, 1);
	}

	/*************************************************************/
	/* Damage retained canvases                                  */
	/*************************************************************/

	if (cv->retained && !cv->whenmapped && !cv->transparent)
            cv_add_damage(cv, &cv->outerclip, 0, 0);

	/*************************************************************/
	/* Deal with the transform (if any)                          */
	/*************************************************************/

	if (matrix) {
	    xnewscopy((char *)canvas_get_transform(cv),
	    (char *)matrix, sizeof(RMATRIX));
	}
	return;
    }

    /*************************************************************/
    /* Lock window-grabbed windows                               */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_lockall(canvas_get_screenpart(cv));
#endif

    cv_overlaysdown();

    /*************************************************************/
    /* Initialize some variables and deal with savebacks         */
    /*************************************************************/

    assert(cv->type == xn_canvas_type);
    if (!isRoot && cv->saveback && canvas_get_savebackpart(cv)) {
	mpg_free_savebacks(cv);
    }

    gravity = ForgetGravity;
    if (!cvhaschildren)
        gravity = cv->bitGravity;
    else for (child = rcanvas_of(cv->topchild); child; 
	child = rcanvas_of(child->prev)) {

        /*************************************************************/
        /* Unmap any children with the window gravity "Unmap"        */
        /*************************************************************/

        if (child->winGravity == UnmapGravity) {
            cv_unmap(child, 1, 1, 1, 1);
            canvas_set_maprequested(child, 0);
        }

        /*************************************************************/
        /* Figure out the gravity that will be used to blt           */
        /*************************************************************/

	if (gravity == ForgetGravity
	    && child->mapped && child->winGravity != ForgetGravity
	    && child->winGravity != OtherGravity
	    && child->winGravity != UnmapGravity)
	    gravity = child->winGravity;

        /*************************************************************/
        /* Save what's visible in opaque retained children and       */
        /* descendants                                               */
        /*************************************************************/

	if (!isRoot || inner)
	    cv_save_child(child);
    }
    
    /*************************************************************/
    /* Get the old visible part                                  */
    /*************************************************************/

    if (cv->transparent) {
	(void)cv_figure_visible_part(cv, 0, 0, &oldVis);
	cv_only_opaque_children(cv, &oldVis);
	Translate_Shape(&oldVis, canvas_get_x(cv), canvas_get_y(cv));
    } else
	(void)Copy_Shape(&cv->visible, &oldVis, 0, 0);

    /*************************************************************/
    /* Get old outer part					 */
    /* Only used for mimimized exposure				 */
    /*************************************************************/
    if (cv_has_mpg(cv) && minimize_exposure) {
	(void)Copy_Shape(&cv->outerclip, &old_outer, 0, 0);
	/* Get a shape for each planegroup */
	mpg_compute_total_planes(cv, old_shapes, 0);
	compute_planegroups_not_available(cv, &old_outer, 0, planes_na);
    }

    /*************************************************************/
    /* Get the bltable old visible part                          */
    /*************************************************************/

    if (!cv->transparent && cv->bitGravity == gravity && !cvhaschildren) {
	(void)Copy_Shape(&oldVis, &oldVisNoBorder, 0, 0);
	if (cv->innerclip)
            Intersect_Shape(&oldVisNoBorder, cv->innerclip, &oldVisNoBorder);
    } else {
	(void)cv_figure_visible_part(cv, 0, 1, &oldVisNoBorder);

	if (cv->bitGravity != gravity || cv->transparent)
	    cv_only_opaque_children(cv, &oldVisNoBorder);

	for (child = rcanvas_of(cv->topchild); child; 
	    child = rcanvas_of(child->prev))
	    if (child->mapped && child->winGravity != gravity)
		Differ_Shape(&oldVisNoBorder, &child->visible,
	        &oldVisNoBorder);

	Translate_Shape(&oldVisNoBorder, canvas_get_x(cv), 
	canvas_get_y(cv));
    }

    /*************************************************************/
    /* Find the deltas with which to blt.                        */
    /*************************************************************/

    bdeltaX = deltaX;
    bdeltaY = deltaY;
    switch (gravity) {
        case NorthWestGravity:
            bdeltaX += deltaBW;
            bdeltaY += deltaBW;
            break;
        case NorthGravity:
            bdeltaX += deltaW/2;
            bdeltaY += deltaBW;
            break;
        case NorthEastGravity:
            bdeltaX += deltaW - deltaBW;
            bdeltaY += deltaBW;
            break;
        case EastGravity:
            bdeltaX += deltaW - deltaBW;
            bdeltaY += deltaH/2;
            break;
        case SouthEastGravity:
            bdeltaX += deltaW - deltaBW;
            bdeltaY += deltaH - deltaBW;
            break;
        case SouthGravity:
            bdeltaX += deltaW/2;
            bdeltaY += deltaH - deltaBW;
            break;
        case SouthWestGravity:
            bdeltaX += deltaBW;
            bdeltaY += deltaH - deltaBW;
            break;
        case WestGravity:
            bdeltaX += deltaBW;
            bdeltaY += deltaH/2;
            break;
        case CenterGravity:
            bdeltaX += deltaW/2;
            bdeltaY += deltaH/2;
            break;
        case StaticGravity:
            bdeltaX = 0;
            bdeltaY = 0;
        default:
            bdeltaX += deltaBW;
            bdeltaY += deltaBW;
            break;
    }

    /*************************************************************/
    /* Copy the new outerclip and innerclip (if any)             */
    /*************************************************************/
    if (isRoot) { 
        if (!inner) 
            (void)Copy_Shape(outer, &cv->outerclip, 0, 0);
    } else 
        (void)Copy_Shape(outer, &cv->outerclip, 0, 0);
    if (!inner) {
        if (!isRoot && cv->innerclip) {
            Destroy_Shape(cv->innerclip);
            cv->innerclip = 0;
        }
    } else
        cv->innerclip = Copy_Shape(inner, cv->innerclip, 0, 0);

    /*************************************************************/
    /* Set the new raster origins and dimensions                 */
    /*************************************************************/

    if (newX != oldX || newY != oldY)
        cv_set_pos(cv, newX, newY);
    if (deltaW || deltaH)
        cv_set_width_height(cv, newW, newH);

    /*************************************************************/
    /* Move the canvas children according to their window        */
    /* gravities.                                                */
    /*************************************************************/
 
    for (child = rcanvas_of(cv->topchild); child;
        child = rcanvas_of(child->prev)) {
        int dx, dy, sendgravity = 0;
        dx = dy = deltaBW; 
        if (isRoot) 
            if (inner) { 
                dx += deltaX; 
                dy += deltaY; 
            } 
        switch (child->winGravity) {
            case NorthWestGravity:
                break;
            case NorthGravity:
                dx += deltaW/2;
		sendgravity = 1;
                break;
            case NorthEastGravity:
                dx += deltaW;
		sendgravity = 1;
                break;
            case EastGravity:
                dx += deltaW;
                dy += deltaH/2;
		sendgravity = 1;
                break;
            case SouthEastGravity:
                dx += deltaW;
                dy += deltaH;
		sendgravity = 1;
                break;
            case SouthGravity:
                dx += deltaW/2;
                dy += deltaH;
		sendgravity = 1;
                break;
            case SouthWestGravity:
                dy += deltaH;
		sendgravity = 1;
                break;
            case WestGravity:
                dy += deltaH/2;
		sendgravity = 1;
                break;
            case CenterGravity:
                dx += deltaW/2;
                dy += deltaH/2;
		sendgravity = 1;
                break;
            case StaticGravity:
                dx = -deltaW;
                dy = -deltaH;
		sendgravity = 1;
                break;
            default:
                break;
        }
        if (dx || dy ) {
            cv_set_pos(child, canvas_get_x(child) + dx,
            canvas_get_y(child) + dy);
            Translate_Shape(&child->outerclip, dx, dy);
            if (child->innerclip)
                Translate_Shape(child->innerclip, dx, dy);
	    if (sendgravity) 
	        (*cv_enqueueGravityEvent)(child);
        }
    }

    /*************************************************************/
    /* If using sibling by sibling method                        */
    /*************************************************************/

    if (1) {

        /*************************************************************/
        /* Get the new visible part                                  */
        /*************************************************************/

        cv->visibleValid = 0;
	cv->drawableValid = 0;
        (void)cv_figure_visible_part(cv, 0, 0, &newVis);
        if (cv->transparent)
	    cv_only_opaque_children(cv, &newVis);
	Translate_Shape(&newVis, canvas_get_x(cv), canvas_get_y(cv));
 
        /*************************************************************/
        /* Recalculate the visibles and drawables                    */  
        /*************************************************************/
        cv_figurevisibility(cv, 1, 0);
        if (cvhaschildren) {
            cv_refigurevisibles(cv, &cv->visible);
            cv_invalidate_clip(cv, 1);
        } else {
            canvas_set_validclips(cv, 0);
            canvas_set_retainedclipnotempty(cv, 1);
        }
 
        /*************************************************************/
        /* Get the bltable new visible part                          */
        /*************************************************************/

	if (!cv->transparent && cv->bitGravity == gravity && !cvhaschildren) {
	    (void)Copy_Shape(&newVis, &newVisNoBorder, 0, 0);
	    if (cv->innerclip)
		Intersect_Shape(&newVisNoBorder,
		cv->innerclip, &newVisNoBorder);
	} else {
            (void)cv_figure_visible_part(cv, 0, 1, &newVisNoBorder);

            if (cv->bitGravity != gravity || cv->transparent)
		cv_only_opaque_children(cv, &newVisNoBorder);

            for (child = rcanvas_of(cv->topchild); child; 
	        child = rcanvas_of(child->prev))
	        if (child->mapped && child->winGravity != gravity)
	            Differ_Shape(&newVisNoBorder, &child->visible, 
		    &newVisNoBorder);

            Translate_Shape(&newVisNoBorder, canvas_get_x(cv),
	    canvas_get_y(cv));
	}

	/*************************************************************/
	/* Check for semidisjointness                                */
	/*************************************************************/

	semidisjoint = 0;
	if (!isRoot && !par->transparent) {
	    RCANVAS child;
	    semidisjoint = 1;
	    lowX = (oldX < newX ? oldX : newX);
	    highX = (oldX + oldW > newX + newW ? oldX + oldW : newX + newW);
	    lowY = (oldY < newY ? oldY : newY);
	    highY = (oldY + oldH > newY + newH ? oldY + oldH : newY + newH);
	    Box_Shape(&temp, lowX, lowY, highX - lowX, highY - lowY);
	    for (child = rcanvas_of(cv->prev); child;
		child = rcanvas_of(child->prev))
	        if (child->mapped && Overlap_Shape(&temp, &child->outerclip)) {
		    semidisjoint = 0;
		    break;
		}
	}

        /*************************************************************/
        /* Update siblings' visibles (to be covered)                 */
        /*************************************************************/

        if (!isRoot) {
            Differ_Shape(&newVis, &oldVis, &temp);
            if (!Get_Shape(&temp, SHAPE_EMPTY)) {
	        /* If semidisjoint is true (see above), just cv's parent has */
	        /* to be updated.                                            */
                if (semidisjoint) {
 	            Translate_Shape(&temp,
		    canvas_get_x(par),canvas_get_y(par));
	            Differ_Shape(par->drawable, &temp, par->drawable);
	            canvas_set_validclips(par, 0);
		    canvas_set_retainedclipnotempty(par, 1);
	    	    if (par->retained)
		        cv_save_to_retained(par, &temp);
                } else
	            cv_save_sibs(cv, 0, &temp, 0, 0);
	    }
	}

        /*************************************************************/
        /* Validate Windowgrabber clip                               */
        /*************************************************************/

#ifdef WINDOWGRABBER
        if (cv->screeninfo && canvas_get_screenpart(cv) &&
            ((cv->screeninfo->wgClientNum && sh_wg_wlist) ||
            Get_Raster(canvas_get_screenpart(cv), RAS_SCR_DB_RAS_COUNT)))
            if (!isRoot)
                cv_validatewgclip(rcanvas_of(cv->parent), 0);
            else
                cv_validatewgclip(cv, 0);
#endif

        /*************************************************************/
        /* Move the visible parts and/or damage as appropriate       */
        /*************************************************************/

        if (isRoot || (gravity == ForgetGravity)) { /* root or just damage */
	    if (isRoot && !inner) {
		Differ_Shape(&newVis, &oldVis, &temp);
            	Translate_Shape(&temp, -canvas_get_x(cv),
		-canvas_get_y(cv));
	    } else
	        (void)Copy_Shape(&cv->outerclip, &temp, -canvas_get_x(cv),
	        -canvas_get_y(cv));
	    if (isRoot && !inner)
	        cv_restore_and_damage_tree(cv, &temp, 1, 0);
	    else if (cv->retained) {
                cv->retained = 0;
                cv_restore_and_damage_tree(cv, &temp, 0, 0);
                cv->retained = 1;
	        (void)cv_figure_visible_part(cv, 1, 0, &temp);
	        Translate_Shape(&temp, canvas_get_x(cv), canvas_get_y(cv));
	        Differ_Shape(&cv->outerclip, &temp, &temp);
		if (cv->transparent == 0)  {
		    mpg_prep_all(cv, &cv->visible, 0);
	            cv_add_damage(cv, &temp, 0, 0);
		}
	    } else
	        cv_restore_and_damage_tree(cv, &temp, 0, 0);
        } else if (gravity != ForgetGravity) {  /* all other canvases */
            CONTEXT scratch;
            RASTER screen;
            POINT pt;
	    if (bdeltaX || bdeltaY) {
                scratch = cv->screeninfo->scratchgc;
                screen = Get_Context(scratch, CTX_RASTER);

	        Translate_Shape(&oldVisNoBorder,
		canvas_get_screenposx(par),
            	canvas_get_screenposy(par));
	        Translate_Shape(&newVisNoBorder, 
		canvas_get_screenposx(par),
            	canvas_get_screenposy(par));

		mpg_copy_tree(cv, &oldVisNoBorder, &newVisNoBorder,
		bdeltaX, bdeltaY);
                Set_Context(scratch, CTX_CLIP_AREA, 0);

	        Translate_Shape(&oldVisNoBorder,
		-canvas_get_screenposx(par),
            	-canvas_get_screenposy(par));
	        Translate_Shape(&newVisNoBorder, 
		-canvas_get_screenposx(par),
            	-canvas_get_screenposy(par));
	    }
	    (void)Copy_Shape(&oldVisNoBorder, &temp, bdeltaX, bdeltaY);
            Intersect_Shape(&temp, &newVisNoBorder, &temp);
            if (cv->retained) {
                Differ_Shape(&cv->outerclip, &temp, &temp);
		Translate_Shape(&temp, -canvas_get_x(cv), -canvas_get_y(cv));
            } else {
		Differ_Shape(&newVis, &temp, &temp);
		Translate_Shape(&temp, -canvas_get_x(cv), -canvas_get_y(cv));
            }
	    if (cv->retained) {
                cv->retained = 0;
                cv_restore_and_damage_tree(cv, &temp, 0, 0);
                cv->retained = 1;
	        (void)cv_figure_visible_part(cv, 1, 0, &temp);
		Translate_Shape(&temp, canvas_get_x(cv), canvas_get_y(cv));
		Differ_Shape(&cv->outerclip, &temp, &temp);
		if (cv->transparent == 0) {
		    mpg_prep_all(cv, &cv->visible, 0);
	            cv_add_damage(cv, &temp, 0, 0);
		}
	    } else
	        cv_restore_and_damage_tree(cv, &temp, 0, 0);
        }

        /*************************************************************/
        /* Update sibling's visibles (to be uncovered)               */
        /*************************************************************/

	if (!isRoot) {
	    Differ_Shape(&oldVis, &newVis, &temp);
	    if (cv_has_mpg(cv) && minimize_exposure) {
    	     /* MPG optimized case */
	        Differ_Shape(&old_outer, &cv->outerclip, &old_outer);
	        Translate_Shape(&old_outer,
	        canvas_get_screenposx(cv) - canvas_get_x(cv),
	        canvas_get_screenposy(cv) - canvas_get_y(cv));
	        mpg_expose_sibs(cv, rcanvas_of(cv->prev), &old_outer, 
		old_shapes, planes_na, 0);
	        mpg_free_shapesplanes(planes_na);
	        mpg_free_shapesplanes(old_shapes);
	    /* If semidisjoint is true (see above), just cv's parent has */
	    /* to be updated.                                            */
	    } else if (semidisjoint) {
	        if (!Get_Shape(&temp, SHAPE_EMPTY)) {
	            Translate_Shape(&temp, canvas_get_x(par),
	            canvas_get_y(par));
	            Union_Shape(par->drawable, &temp, par->drawable);
	            Compress_Shape(par->drawable);
		    canvas_set_validclips(par, 0);
		    canvas_set_retainedclipnotempty(par, 1);
	            mpg_prep_all(par, &temp, 0);
	            if (par->retained)
	                cv_restore_from_retained(par, &temp, 0);
		    else
		        cv_add_damage(par, &temp, 0, 1);
	        }
	    } else
                /* There is a reason to go ahead even if */      
                /* &temp is empty.  Don't ask.           */
	        cv_restore_sibs(cv, rcanvas_of(cv->prev), &temp, 0, 0, 0);
	}
    } else {

    /*************************************************************/
    /* Use R4 method                                             */
    /*************************************************************/

    }

    /*************************************************************/
    /* Deal with the transform (if any)                          */
    /*************************************************************/

    if (matrix) {
	xnewscopy((char *)canvas_get_transform(cv),
	(char *)matrix, sizeof(RMATRIX));
    }
	

    /*************************************************************/
    /* Clean up                                                  */
    /*************************************************************/

    if (!isRoot && cv->oldvalidsavebacks) {
	cv_clearallsavebacks(cv);
        cv_clearsavebacks(par);
    }

    /*************************************************************/
    /* Unlock window-grabbed windows                             */
    /*************************************************************/

#ifdef WINDOWGRABBER
    if (cv->screeninfo->wgClientNum && sh_wg_wlist)
        sh_wg_unlockall(canvas_get_screenpart(cv));
#endif
}

/* obsolete routine - milind */
#ifndef NEWS_ONLY
void
cs_setsizetransform(gcref, cvref)
    REF gcref;
    REF cvref;
{

    register OCANVAS gccv,
		     cv;
    register GRAPHICS_CONTEXT gc;
    float user_dx, user_dy;
    int gccvx, gccvy, cvx, cvy;

    cv = ocanvas_of(cvref);
    gc = (GRAPHICS_CONTEXT)(entity_addr(gcref));
    gccv = ocanvas_of(gc_get_canvas(gc));

    Read_3x2_Transform(gc_get_transform(gc), canvas_get_transform(cv));
    gccvx = gccvy = cvx = cvy = 0;
    if (gccv->type == xn_canvas_type) {
        gccvx = canvas_get_screenposx((RCANVAS)gccv);
        gccvy = canvas_get_screenposy((RCANVAS)gccv);
    }
    if (cv->type == xn_canvas_type) {
        cvx = canvas_get_screenposx((RCANVAS)cv);
        cvy = canvas_get_screenposy((RCANVAS)cv);
    }
    cv_idtransform(gc_get_transform(gc),
		   (float) (gccvx - cvx), (float) (gccvy - cvy),
		   &user_dx, &user_dy);
    cv_mtranslate(canvas_get_transform(cv), user_dx, user_dy);
    if (gccv == cv)
        cv_initmatrix(gc);

}
#endif
