#ident "@(#)mpg_damage.c	1.8 91/07/06 LIBCSCRIPT SMI"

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
 * routines that handle "optimized" damage
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#ifdef OWGX_OPTO_DAMAGE

#include <cscript/cs_canvas.h>
#include <graphics/sh_class.h>
#include <cscript/cs_context.h>
#include <cscript/cscript.h>
#include <palloc/qalloc.h>
#include <graphics/shapes.h>
#include <graphics/sh_CTX.h>
#include <graphics/di/mpg.h>
#include "cv_common.h"

int minimize_exposure = 1;


/* The following routine exposes all window below cv */
/* "exposed" is the list of planegroup/shapes */
/* that have become available. "not_exposed" */
/* are the shapes of planegroups that are "above" the window */
/* all shapes are in the screen's coordinante system */

mpg_expose_sibs(toDisappear, cv, outer, exposed, not_exposed, saveback)
    RCANVAS toDisappear, cv;
    SHAPE outer, exposed[], not_exposed[];
    int saveback;
{
    /*
     * Damage earlier siblings, more distant relatives, and all their /*
     * decendents
     */
    /* Traverse the tree, going over and up, subtracting out later siblings */
    /* and later siblings of parents and so forth */

    RCANVAS         par,
                    sib,
                    firstsib;
    SHAPE	    vis_exposed;
    int             tx, ty;
    extern RCANVAS  GlobalRoot;

    firstsib = cv;
    par = rcanvas_of(toDisappear->parent);
    vis_exposed = Create_Shape(SHAPE_GENERIC, 0);
    while (par && !cs_isglobalroot(par)) {
	for (sib = firstsib; sib; sib = rcanvas_of(sib->prev)) {
	    if (sib->mapped) {
		tx = canvas_get_screenposx(sib) - canvas_get_x(sib);
		ty = canvas_get_screenposy(sib) - canvas_get_y(sib);
		Translate_Shape(&sib->outerclip, tx, ty);	/* To screen */
		if (Overlap_Shape(outer, &sib->outerclip)) {
		    /* damage sib, subtract out parts, and do same to */
		    /* all of sibs decendents */
		    Translate_Shape(&sib->outerclip, -tx, -ty);
		    mpg_expose_tree(toDisappear, sib, outer, 
				    exposed, not_exposed, saveback,
				    vis_exposed);
		} else {
		    Translate_Shape(&sib->outerclip, -tx, -ty);
		}
	    }
	}
	/* Expose parent, but not its descendents */
	mpg_expose_cv(toDisappear, par, outer, exposed, not_exposed,
			  saveback, vis_exposed);
	firstsib = rcanvas_of(par->prev);
	/* Add childrens' visibly exposed parts to parent's visible */
	tx = -canvas_get_screenposx(par) + canvas_get_x(par);
	ty = -canvas_get_screenposy(par) + canvas_get_y(par);
	Translate_Shape(vis_exposed, tx, ty);
	Union_Shape(&par->visible, vis_exposed, &par->visible);
	Translate_Shape(vis_exposed, -tx, -ty);
	par = rcanvas_of(par->parent);

    }
    Destroy_Shape(vis_exposed);
}

/*
 * expose and area, and send damage, restore from retained, or 
 * simply prepare enable planegroups
 * "exposed" is the list of shapes of planegroups exposed,
 * "not_exposed is the list of planegroups that are not
 * available, and "outer" is the outermost shape of the
 * exposed area. cv is the first canvas in the hierarchy
 * effected by the operation (usuall the previous sibling of the
 * moved or unmapped window
 */
mpg_expose_tree(toDisappear, cv, outer, exposed, not_exposed, saveback,
                vis_exposed)
    RCANVAS toDisappear, cv;
    SHAPE exposed[], not_exposed[];
    int saveback;
    SHAPE vis_exposed;
{
    RCANVAS         child;
    SHAPE	    temp, my_vis_exposed;

    if (!cv->mapped) {
	return;
    }
    
    temp = Create_Shape(SHAPE_GENERIC, 0);
    my_vis_exposed =  Create_Shape(SHAPE_GENERIC, 0);
    Copy_Shape(&cv->outerclip, temp, -canvas_get_x(cv), -canvas_get_y(cv));
    /* Local coords */
    cv_trim_clip(cv, temp);	       /* trim so inside of parent's shape */
    /* screen coords */
    Translate_Shape(temp,
		    canvas_get_screenposx(cv),canvas_get_screenposy(cv)); 

    if (Overlap_Shape(outer, temp)) {
	Intersect_Shape(temp, outer, temp);
	for (child = rcanvas_of(cv->topchild); child;
	    child = rcanvas_of(child->prev)) {
	    mpg_expose_tree(toDisappear, child, temp, exposed, not_exposed,
			    saveback, my_vis_exposed);
	}
	if (!cv->transparent) {
	    mpg_expose_cv(toDisappear, cv, temp, exposed, not_exposed,
			  saveback, my_vis_exposed);
	}
    }
if (vis_exposed) { /* are we interested in visibilty exposure? */
    Union_Shape(vis_exposed, my_vis_exposed, vis_exposed); /* accumulate it */
}
    {
	int tx, ty;
	tx = -canvas_get_screenposx(cv) + canvas_get_x(cv);
	ty = -canvas_get_screenposy(cv) + canvas_get_y(cv);
	Translate_Shape(my_vis_exposed, tx, ty);
	Union_Shape(&cv->visible, my_vis_exposed, &cv->visible);
    }
    Destroy_Shape(temp);
    Destroy_Shape(my_vis_exposed);
}


mpg_expose_cv(toDisappear, cv, outer, exposed, not_exposed, saveback,
	      vis_exposed)
    RCANVAS toDisappear, cv;
    SHAPE outer, exposed[], not_exposed[];
    int saveback;
    SHAPE vis_exposed;
{
    struct mpg_info *mpg_info;
    SHAPE           temp,
                    total_exposed = NULL,
                    clip_exposed = NULL;
    int  pg, pgm;
    
    if (!cv->mapped) {
	return;
    }
    temp = Create_Shape(SHAPE_GENERIC, 0);
    Copy_Shape(&cv->outerclip, temp, 
	       canvas_get_screenposx(cv) - canvas_get_x(cv),
	       canvas_get_screenposy(cv) - canvas_get_y(cv));
    if (Overlap_Shape(outer, temp)) {
	Intersect_Shape(temp, outer, temp);
	if (!cv->transparent) {
	    /* maybe a list would be better than this  array ? */
	    mpg_info = (struct mpg_info *)
			Get_Raster((cv)->screenpart, RAS_MPG_INFO);
	    assert(mpg_info);
	    for (pg = 0, pgm = 1; pg < MPG_MAX_PLANEGROUPS; pg++, pgm <<= 1) {
		if (MPG_INTERSECT(pgm, mpg_info->mpg_all_planes)) {
		    /* planegroup intersects one of ours */
		    if (exposed[pg]) {
			if (!total_exposed) {
			    total_exposed = Create_Shape(SHAPE_GENERIC, 0);
			    Copy_Shape(exposed[pg], total_exposed, 0, 0);
			} else {
			    Union_Shape(exposed[pg], total_exposed,
					    total_exposed);
			}
			if (MPG_INTERSECT(pgm, mpg_info->mpg_clipping_planes)) {
			    if (!clip_exposed) {
				clip_exposed = Create_Shape(SHAPE_GENERIC, 0);
				Copy_Shape(exposed[pg], clip_exposed, 0, 0);
			    } else {
				Union_Shape(exposed[pg], clip_exposed,
						clip_exposed);
			    }

			}
			/* Subtract our shape from further exposure */
			Differ_Shape(exposed[pg], temp, exposed[pg]);
		    }
		}
	    }
	    /* Now subtract out any shapes that are not available */
	    for (pg = 0, pgm = 1; pg < MPG_MAX_PLANEGROUPS; pg++, pgm <<= 1) {
		if (MPG_INTERSECT(pgm, mpg_info->mpg_all_planes)) {
		    /* planegroup intersects one of ours */
		    if (not_exposed[pg]) {
			if (total_exposed) {
			    Differ_Shape(total_exposed, not_exposed[pg],
					 total_exposed);
			}
			if (MPG_INTERSECT(pgm, mpg_info->mpg_clipping_planes)) {
			    if (clip_exposed) {
				Differ_Shape(clip_exposed, not_exposed[pg],
					     clip_exposed);
			    }
			}
			/* add to our shape to areas not available */
			Union_Shape(not_exposed[pg], temp, not_exposed[pg]);
		    } else {
			not_exposed[pg] = Copy_Shape(temp, NULL, 0, 0);
		    }
		}
	    }
	    if (total_exposed && !Get_Shape(total_exposed, SHAPE_EMPTY)) {
		Intersect_Shape(total_exposed, temp, total_exposed);
		Union_Shape(vis_exposed, total_exposed, vis_exposed);
		Translate_Shape(total_exposed, -canvas_get_screenposx(cv),
				-canvas_get_screenposy(cv)); /* To local */
		mpg_prepare_planegroups(cv, total_exposed, MPG_PREP_ALL);
		Translate_Shape(total_exposed, canvas_get_x(cv),
				canvas_get_y(cv)); /* To parent's */
		Union_Shape(&cv->visible, total_exposed, &cv->visible);
		Compress_Shape(&cv->visible);
		if (cv->drawableValid) {
		    Union_Shape(cv->drawable, total_exposed, cv->drawable);
		    Compress_Shape(cv->drawable);
		}
	    }
	    if (clip_exposed && !Get_Shape(clip_exposed, SHAPE_EMPTY)) {
		int restore = 1;
		Compress_Shape(clip_exposed);
		Intersect_Shape(clip_exposed, temp, clip_exposed);
		/* translate to local */
		Translate_Shape(clip_exposed, -canvas_get_screenposx(cv),
				-canvas_get_screenposy(cv));
		canvas_set_validclips(cv, 0);
		canvas_set_retainedclipnotempty(cv, 1);
		mpg_prepare_planegroups(cv, clip_exposed, MPG_PREP_CLIP_ONLY);
		/* Translate clip_exposed to parent's coordinates*/
		Translate_Shape(clip_exposed,
				canvas_get_x(cv), canvas_get_y(cv));
		if (saveback) {
		    restore = cv_findSaveback(cv, toDisappear, saveback);
		}
		if (restore) {
		    if (cv->retained) {
			cv_restore_from_retained(cv, clip_exposed, 0);
		    } else {
			cv_add_damage(cv, clip_exposed, 0, 1);
		    }
		}
		
	    }
	}
    }
    Destroy_Shape(temp);
    if (clip_exposed) {
	Destroy_Shape(clip_exposed);
    }
    if (total_exposed) {
	Destroy_Shape(total_exposed);
    }
}

mpg_free_shapesplanes(shapesplanes)
    SHAPE shapesplanes[MPG_MAX_PLANEGROUPS];
{
    int i;
    for (i=0; i < MPG_MAX_PLANEGROUPS; i++) {
	if (shapesplanes[i]) {
	   Destroy_Shape(shapesplanes[i]);
	   shapesplanes[i] = NULL;
	}
    }

}    

#endif /* OWGX_OPTO_DAMAGE */
