#ident "@(#)mpg_clip.c	24.14 92/09/02 LIBCSCRIPT SMI"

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
 * multiple planegroup clipping routines.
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
#include <graphics/sh_mpg.h>
#include <graphics/sh_CTX.h>
#include <graphics/di/mpg.h>
#include "cv_common.h"
#ifdef WINDOWGRABBER
    extern char * sh_wg_wlist;
    RCANVAS *wg_list = NULL;
    static int   wg_count = 0;
    int     guess_size = 16;
#endif

#define inoutclip(cv) ((cv)->innerclip?(cv)->innerclip:&(cv)->outerclip)

int mpg_debug=0;

/*
 * Compute canvas's clip shape taking into account planegroups
 */
cv_figure_clip_part(cv,  clipChildren, clipBorder, clip_shape)
    RCANVAS cv;
    int clipChildren, clipBorder;
    SHAPE clip_shape;
{
    int tx, ty;
    RCANVAS par, sib, child;
    struct mpg_info *my_mpg_info;
    MPG_PLANEGROUPS clip_planes;
    extern RCANVAS GlobalRoot;

    if (!Get_Raster(canvas_get_screenpart(cv), RAS_MPG)) {
	if (cv->innerclip) {
	    Copy_Shape(cv->innerclip, clip_shape, 0, 0);
        }
	return;
    }
    if (canvas_get_mapped(cv) == 0) {
	Box_Shape(clip_shape, 0, 0, 0, 0);
        return;
    }
    /* Start with outer clip shape (translated to local coord) */
    Copy_Shape(&cv->outerclip, clip_shape, 0, 0);

    /* Remove border if desired */
    if (clipBorder && cv->innerclip) {
	SHAPE border;

	border = Create_Shape(SHAPE_GENERIC, 0);
	Differ_Shape(clip_shape, cv->innerclip, border);
	Differ_Shape(clip_shape, border, clip_shape);
	Destroy_Shape(border);
    }

    /* Translate to local */
    Translate_Shape(clip_shape, -canvas_get_x(cv), -canvas_get_y(cv));

    /* Trim to parents outer-clips (in case window goes over its parents
     *  edges)
     */

    cv_trim_clip(cv, clip_shape);
    
    /*
     * Subtract out all relatives above us who intersect with our clip planes
     */
    my_mpg_info = (struct mpg_info *) Get_Raster(cv->screenpart, RAS_MPG_INFO);

    assert(my_mpg_info);
    clip_planes = my_mpg_info->mpg_clipping_planes;
    /* Subtract out our chlidren */
    if (clipChildren) {
	for (child = rcanvas_of(cv->topchild);
	     child && !Get_Shape(clip_shape, SHAPE_EMPTY);
             child = rcanvas_of(child->prev)) {
	    Translate_Shape(clip_shape, -canvas_get_x(child),
			    -canvas_get_y(child));
	    cv_subtract_clipshape(clip_shape, child, clip_planes);
	    Translate_Shape(clip_shape,
	                    canvas_get_x(child), canvas_get_y(child));
	}
    }

    if (Get_Shape(clip_shape, SHAPE_EMPTY)) {
	return;
    }
    /* Subtract out later siblings and more distant relatives */
    /* Traverse the tree, going over and up, subtracting out later siblings */
    /* and later siblings of parents and so forth */
    tx = ty = 0;
    par = cv;
    while(!cs_isglobalroot(par->parent) && !Get_Shape(clip_shape, SHAPE_EMPTY)) {
        tx += canvas_get_x(par);
	ty += canvas_get_y(par);
	/* translate to parent coordinates */
	Translate_Shape(clip_shape, canvas_get_x(par), canvas_get_y(par));
	for (sib = rcanvas_of(par->next);
	    sib && !Get_Shape(clip_shape, SHAPE_EMPTY);
	     sib = rcanvas_of(sib->next)) {
	    Translate_Shape(clip_shape,
			    -canvas_get_x(sib), -canvas_get_y(sib));
	    cv_subtract_clipshape(clip_shape, sib, clip_planes);
	    Translate_Shape(clip_shape, canvas_get_x(sib), canvas_get_y(sib));
	}
	par = rcanvas_of(par->parent);
    }
    /* Back to canvas's coordinate system */
    Translate_Shape(clip_shape, -tx, -ty);
}

/*
 * Subtracts cv's (outer) shape from shape if cv is non transparent and uses
 * clipplanes, otherwise it descends down the hierarchy
 */
cv_subtract_clipshape(shape, cv, clip_planes)
    SHAPE shape;
    RCANVAS cv;
    MPG_PLANEGROUPS clip_planes;
{
    MPG_PLANEGROUPS my_planes;
    RCANVAS child;
    int x, y;
    static Static_Obj(temp, static struct class_SHAPE);
    static char init;

    if (!init) {
	Static_Shape(&temp, SHAPE_GENERIC, 0);
	init = 1;
    }
    

    if (!cv->mapped) {
	return;
    }
    my_planes = ((struct mpg_info *)Get_Raster(canvas_get_screenpart(cv),
                 RAS_MPG_INFO))->mpg_all_planes;

    if (cv->transparent || !MPG_INTERSECT(clip_planes, my_planes)) {
	/* Canvas is either transparent or does not intersect our
	/* clip_planes, go down its hierarchy looking for children */
	/* who do. FIXME: check for overlap and get out */
	for (child = rcanvas_of(cv->topchild);
	     child && !Get_Shape(shape, SHAPE_EMPTY);
	     child = rcanvas_of(child->prev)) {
            x = canvas_get_x(child);
	    y = canvas_get_y(child);
	    Translate_Shape(shape, -x, -y);
     	    cv_subtract_clipshape(shape, child, clip_planes);
	    Translate_Shape(shape, x, y);
	}
    } else { /* Intersects and non-transparent */
	Copy_Shape(&cv->outerclip, &temp, -canvas_get_x(cv), -canvas_get_y(cv));
	cv_trim_clip(cv, &temp);
	Differ_Shape(shape, &temp, shape);
    }
}


/*
 * trim shape to cv's ancestors' inner clip shapes 
 */
cv_trim_clip(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    int tx=0, ty=0; /* Total (cumulitive) translation */

    while (rcanvas_of(cv->parent)) {
	tx += canvas_get_x(cv);
	ty += canvas_get_y(cv);
	/* Translate to parent's coordinate system */
	Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
	cv = rcanvas_of(cv->parent);
	/* Translate innerclip to local coordinates */
	Translate_Shape(inoutclip(cv), -canvas_get_x(cv), -canvas_get_y(cv));
	Intersect_Shape(shape, inoutclip(cv), shape);
	Translate_Shape(inoutclip(cv), canvas_get_x(cv), canvas_get_y(cv));
    }
    Translate_Shape(shape, -tx, -ty);
}

/* Invalidates all (possibly) effected canvases of cv's new shape */
cv_invalidate_mpg_clip(cv, shape)
    RCANVAS cv;
    SHAPE shape;
{
    RCANVAS sib;
    struct mpg_info *mpg_info;
    MPG_PLANEGROUPS planes;
    int tx=0, ty=0; /* Total (cumulitive) translation */

    mpg_info = (struct mpg_info *)Get_Raster((cv)->screenpart, RAS_MPG_INFO);
    if (mpg_info) {
	planes = mpg_compute_total_planes(cv, 0, 1);
    } else {
	planes = 1;
    }
#ifdef WINDOWGRABBER
    wg_count = 0;

    if (cv->screeninfo->wgClientNum && sh_wg_wlist) {
        /* First see if the array structure exists 8
        * If not create it
        */
        if (!wg_list) {
            wg_list = palloc(NO_POOL,
                              (sizeof(RCANVAS *) *guess_size));
        }
        /* See if the wg_list is large enough - if not,
        * make it bigger
        */
        if (cv->screeninfo->wgClientNum > guess_size) {
            guess_size = guess_size*2;
            wg_list = prealloc(wg_list,
                                  (sizeof(RCANVAS *) *guess_size));
        }
    }    
#endif 
    while(cv) {
		for (sib = rcanvas_of(cv->prev); sib; sib = rcanvas_of(sib->prev)) {
	    	if (Overlap_Shape(shape, &sib->outerclip)) {
				cv_invalidate_tree(sib, shape, planes);
	    	}
		}
		/* invalidate parent(s) and get out if done */
		if (cv_isroot(cv)) {
            /* Remember to translate it back to the original value */
            Translate_Shape(shape, -tx, -ty);
            return;
     	} else {
       		cv = rcanvas_of(cv->parent);
    	}
        /* Translate shape to be in this new canvas'parent's coord sys */
        tx += canvas_get_x(cv);
        ty += canvas_get_y(cv);
        /* Translate to parent's coordinate system */
        Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
		
		if (!cv->transparent) {
	    	mpg_info = 
	    		(struct mpg_info *)Get_Raster((cv)->screenpart, RAS_MPG_INFO);
	    	if (!mpg_info) {
				canvas_set_validclips(cv, 0);
				canvas_set_retainedclipnotempty(cv, 1); /* Safety. */
				/* Translate to parent's coordinate system */
                Translate_Shape(shape, canvas_get_x(cv), canvas_get_y(cv));
                assert(FALSE);
				return; /* we're done */
	    	} else {
				if (MPG_INTERSECT(planes, mpg_info->mpg_clipping_planes)) {
		    		canvas_set_validclips(cv, 0);
		    		canvas_set_retainedclipnotempty(cv, 1);
				}
				if (MPG_SUBSET(planes, mpg_info->mpg_all_planes)) {
					/* Remember to translate it back to the original value */
                    Translate_Shape(shape, -tx, -ty);
					return;
				}
	    	}
		} 
    }
	assert (FALSE);
}
#ifdef WINDOWGRABBER
mpg_validate_wgclip()
{

    int i;
    RCANVAS pcv;

    for (i=0; i < wg_count; i++) {

        pcv = wg_list[i];
        pcv->visibleValid = 0;
        pcv->drawableValid = 0;
        cv_invalidate_clip(pcv, 0);
        cv_validate_clip(pcv, canvas_get_drawthrough(pcv), 0, 0);
    }
    wg_count = 0;
}
#endif

cv_invalidate_tree(cv, shape, planes)
    RCANVAS cv;
    SHAPE shape;
    MPG_PLANEGROUPS planes;
{
    RCANVAS child;
    struct mpg_info *mpg_info;
    MPG_PLANEGROUPS clip_planes;

    assert(cv->type != orphan_canvas_type);
    if (cv->transparent) {
	mpg_info = (struct mpg_info *)0;
    } else {
	mpg_info = 
	    (struct mpg_info *)Get_Raster((cv)->screenpart, RAS_MPG_INFO);
    }
    if (!mpg_info || MPG_INTERSECT(planes, mpg_info->mpg_clipping_planes)) {
	canvas_set_validclips(cv, 0);
	canvas_set_retainedclipnotempty(cv, 1); /* Safety. */
#ifdef WINDOWGRABBER
    	if (cv->screeninfo->wgClientNum && sh_wg_wlist) {
        	if (Get_Raster(canvas_get_screenpart(cv), RAS_WIN_GRAB)) {
       	 		wg_list[wg_count] = cv;
        		wg_count++;
        	}
    	}
#endif

    }
    for (child = rcanvas_of(cv->topchild); child; 
			child = rcanvas_of(child->prev)) {
	cv_invalidate_tree(child, shape, planes);
    }
}

/* Save all canvases effected by cv's new shape */
/* shape is in cv's parent coordinate system */
mpg_save_sibs(cv, shape, v_shape, saveback)
    RCANVAS cv;
    SHAPE shape, v_shape;
    int saveback;
{
    RCANVAS sib, par;
    struct mpg_info *mpg_info;
    MPG_PLANEGROUPS planes;
    
    mpg_info = (struct mpg_info *)Get_Raster((cv)->screenpart, RAS_MPG_INFO);
    if (mpg_info) {
	planes = mpg_info->mpg_all_planes;
    } else {
	planes = 1;
    }
    par = cv;
    while(par) {
	/* Save older siblings and their decendents */
	for (sib = rcanvas_of(par->prev); sib; sib = rcanvas_of(sib->prev)) {
	    if (Overlap_Shape(shape, &sib->outerclip)) {
		mpg_save_tree(sib, cv, shape, v_shape, planes, saveback);
	    }
	}
	/* invalidate parent(s) and get out if done */
	/* Translate to parent's parent's */
	Translate_Shape(shape, canvas_get_x(par), canvas_get_y(par));
	Translate_Shape(v_shape, canvas_get_x(par), canvas_get_y(par));
	if (!(par = rcanvas_of(par->parent))) {
	    return;
	}

	if (!par->transparent) {
	    mpg_info = 
	    (struct mpg_info *)Get_Raster((par)->screenpart, RAS_MPG_INFO);
	    if (!mpg_info) {
		canvas_set_validclips(par, 0);
		canvas_set_retainedclipnotempty(par, 1); /* Safety. */
		return; /* we're done */
	    } else {
		if (MPG_INTERSECT(planes, mpg_info->mpg_clipping_planes)) {
		    /* We intersect, invalidate the windows clip */
		    /* and save to retained etc. */
		    canvas_set_validclips(par, 0);
		    canvas_set_retainedclipnotempty(par, 1);
		    if (par->retained) {
			cv_save_to_retained(par, shape);
		    }
		    if (saveback) {
			cv_addsavebackrecord(par, cv);
		    }
		    if (par->drawableValid)
			Differ_Shape(par->drawable, shape, par->drawable);
		    Differ_Shape(&par->visible, v_shape, &par->visible);
		}
		if (MPG_SUBSET(planes, mpg_info->mpg_all_planes)) {
			/* We intersected completely */
			/* No need to asccend further */
			return;
		}
	    }
	} 
    }
}

/* Save root and all of its descendents where they intersect with shape */
/* shape is assumed to be in root's parent coordinate system */
mpg_save_tree(root, cv, shape, v_shape, planes, saveback)
    RCANVAS root;
    RCANVAS cv;
    SHAPE shape, v_shape;
    MPG_PLANEGROUPS planes;
    int saveback;
{
    RCANVAS child;
    struct mpg_info *mpg_info;
    MPG_PLANEGROUPS clip_planes;

    assert(root->type != orphan_canvas_type);
    if (root->transparent) {
	mpg_info = (struct mpg_info *)0;
    } else {
	mpg_info = 
	    (struct mpg_info *)Get_Raster((root)->screenpart, RAS_MPG_INFO);
    }
    if ((!mpg_info || MPG_INTERSECT(planes, mpg_info->mpg_clipping_planes)) &&
	Overlap_Shape(shape, &root->outerclip)) {
	/* Shape overlaps and intersects with clipping planes. */
	/* invalidate clip etc. */
	canvas_set_validclips(root, 0);
	canvas_set_retainedclipnotempty(root, 1); /* Safety. */
	if (root->retained) {
	    cv_save_to_retained(root, shape);
	}
	if (saveback) {
	    cv_addsavebackrecord(root, cv);
	}
	
	Differ_Shape(&root->visible, v_shape, &root->visible);
	if (root->drawableValid)
	    Differ_Shape(root->drawable, shape, root->drawable);
    }
    /* Translate to local coordinates (so we are in our children's parent */
    /* coordinates when we recurse */
    Translate_Shape(shape, -canvas_get_x(root), -canvas_get_y(root));
    Translate_Shape(v_shape, -canvas_get_x(root), -canvas_get_y(root));
    for (child = rcanvas_of(root->topchild); child; 
	 child = rcanvas_of(child->prev)) {
	mpg_save_tree(child, cv, shape, v_shape, planes, saveback);
    }
    Translate_Shape(shape, canvas_get_x(root), canvas_get_y(root));
    Translate_Shape(v_shape, canvas_get_x(root), canvas_get_y(root));
    
}


/* Compute the shapes (per planegroup) of all canvases "above" cv */
compute_planegroups_not_available(cv, shape, clipchildren, unavailable)
    RCANVAS cv;
    SHAPE shape;
    int clipchildren;
    SHAPE unavailable[]; 
{
    RCANVAS child, sib, par;
    int pg;
    /* this is bacically the same operation as computing a canvas's */
    /* clip shape, but instead of having shapes subtracted cv, clipshape */
    /* the shapes are added up */
    
    if (clipchildren) {
	for (child = rcanvas_of(cv->topchild); child; 
	     child = rcanvas_of(child->prev)) {
	    if (child->mapped) {
		mpg_compute_total_planes(child, unavailable, 1);
	    }
        }
    }
    /* That takes care of children, now do younger siblings and more */
    /* distant younger relatives */
    par = cv;
    
    while(!cs_isglobalroot(par->parent)) {
	/* Translate shape to sib's parent's coord so we can check easily */
	Translate_Shape(shape,
			canvas_get_x(par)-canvas_get_screenposx(par),
			canvas_get_y(par)-canvas_get_screenposy(par));
	for (sib = rcanvas_of(par->next); sib; sib = rcanvas_of(sib->next)) {
	    if (sib->mapped && Overlap_Shape(shape, &sib->outerclip)) {
		mpg_compute_total_planes(sib, unavailable, 1);
	    }
	}
	/* Translate shape back to device(screen) coordinates */
	Translate_Shape(shape,
			canvas_get_screenposx(par) - canvas_get_x(par),
			canvas_get_screenposy(par) - canvas_get_y(par));

	par = rcanvas_of(par->parent);
    }
    /* We now have a shape for each planegroup of every window */
    /* above us in the hierarchy. Trim it down */ 
    /* As an optimization, the shape should be passed along when computing */
    /* the shapes as it could speed things up a bit by eliminating */
    /* unnecessary traversals */
      
    for(pg=0; pg < MPG_MAX_PLANEGROUPS; pg++) {
	if (unavailable[pg]) {
	    Intersect_Shape(unavailable[pg], shape, unavailable[pg]);
	}
    }
}

#endif /* OWGX_OPTO_DAMAGE */
