#ident "@(#)mpg_saveback.c	24.9 92/07/06 LIBCSCRIPT SMI"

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
 * saveback routines with multiple planegroup support
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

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


/* Allocates and saves back a canvases area for multi planegroups */
mpg_saveback(cv, vp, shape)
    RCANVAS cv;
    SHAPE vp, shape;
{
    struct mpg_info *mpg_info;
    int pgroups, tmp, allplanes, i, original_pg, pg_count;
    RASTER r;
    CONTEXT scratch;
    RASTER screen; 

    COORD_2D coord;
    POINT_2D pt;
    static struct mpg_saveback mpg_savebacks[MPG_MAX_PLANEGROUPS];
    struct mpg_saveback *new_mpg_sb;

    if (!(mpg_info = (struct mpg_info *)
	  Get_Raster(canvas_get_screenpart(cv), RAS_MPG_INFO))) {
	/* Single planegroup */
	        scratch = cv->screeninfo->scratchgc;
	        screen = cv->screeninfo->display;
	        r = Create_Raster(RAS_MEMORY, (unsigned char *)0);
	        Set_Raster(r, RAS_DEPTH, canvas_get_depth(cv));
		Set_Raster(r, RAS_CACHE_SCR_RAS, canvas_get_screenpart(cv));
	        Set_Raster(r, RAS_DIM, Coord_2D(&coord, canvas_get_width(cv),
		    canvas_get_height(cv)));
	        assert(canvas_get_savebackpart(cv) == 0);
	        canvas_set_savebackpart(cv, r);
		Copy_Shape(vp, shape,
		    canvas_get_screenposx(rcanvas_of(cv->parent)),
                    canvas_get_screenposy(rcanvas_of(cv->parent)));
                Set_Context(scratch, CTX_RASTER, r);
	        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,
			-canvas_get_screenposx(cv), 
			-canvas_get_screenposy(cv)));
                Display_Raster(screen, scratch, shape);
                Set_Context(scratch, CTX_RASTER, screen);
    } else {
	/* Multiple planegroups */
	assert(canvas_get_mpgsavebackpart(cv) == 0);
        scratch = cv->screeninfo->scratchgc;
        screen = cv->screeninfo->display;
	/* Multi planegroups */
	tmp = pgroups = mpg_info->mpg_all_planes;
	original_pg = Get_Raster(screen, RAS_PLNGRP);
	for(i=0, pg_count=0; i<MPG_MAX_PLANEGROUPS && tmp; i++) {
	    if ((1<<i) & pgroups) {	/* planegroup is in our list */
		tmp &= ~(1<<i);	/* AND it out */
		mpg_savebacks[pg_count].plane_group = i;
		r = mpg_savebacks[pg_count].savebackraster = 
		    Create_Raster(RAS_MEMORY, (unsigned char *)0);
		Set_Raster(screen, RAS_PLNGRP, i); 
	        Set_Raster(r, RAS_DEPTH, Get_Raster(screen, RAS_DEPTH));
		Set_Raster(r, RAS_CACHE_SCR_RAS, canvas_get_screenpart(cv));
	        Set_Raster(r, RAS_DIM, Coord_2D(&coord, canvas_get_width(cv),
		    canvas_get_height(cv)));
		Copy_Shape(vp, shape,
		    canvas_get_screenposx(rcanvas_of(cv->parent)),
                    canvas_get_screenposy(rcanvas_of(cv->parent)));
                Set_Context(scratch, CTX_RASTER, r);
	        Set_Context(scratch, CTX_RASTER_PEN, Point_I2D(&pt,
			-canvas_get_screenposx(cv), 
			-canvas_get_screenposy(cv)));
                Display_Raster(screen, scratch, shape);
		pg_count++;
	    }
	}
	Set_Context(scratch, CTX_RASTER, screen);
	Set_Raster(screen, RAS_PLNGRP, original_pg);
	new_mpg_sb = (struct mpg_saveback *)
		     palloc((Pool *) 0,
			    (pg_count + 1) * sizeof(struct mpg_saveback));
	for(i=0; i<pg_count; i++) {
	    new_mpg_sb[i] = mpg_savebacks[i];
	}
	/* Terminate the list with a null raster. */
	new_mpg_sb[pg_count].savebackraster = (RASTER) 0;
	canvas_set_mpgsavebackpart(cv, new_mpg_sb);
    }
}

/* Restore saveback area */
int
mpg_restore_savebacks(cv)
    RCANVAS cv;
{
    CONTEXT scratch;
    POINT_2D pt;
    static SHAPE vp;
    struct mpg_info *mpg_info;
    int i, original_pg;
    RASTER screen;
    extern SHAPE cv_figure_visible_part();

    if (vp == 0) {
	vp = Create_Shape(SHAPE_GENERIC, 0);
    }
    scratch = cv->screeninfo->scratchgc;
    screen = cv->screeninfo->display;

    vp = cv_figure_visible_part(cv, 0, 0, vp);
    if (!(mpg_info = (struct mpg_info *) Get_Raster(canvas_get_screenpart(cv),
						    RAS_MPG_INFO))) {
	Set_Context(scratch, CTX_RASTER_PEN,
		    Point_I2D(&pt, canvas_get_screenposx(cv), 
		    canvas_get_screenposy(cv)));
	Display_Raster(canvas_get_savebackpart(cv), scratch, vp);
	Destroy_Raster(canvas_get_savebackpart(cv));
	canvas_set_savebackpart(cv, 0);
    } else {
	/* Multiple planegroups */
	original_pg = Get_Raster(screen, RAS_PLNGRP);
	Set_Context(scratch, CTX_RASTER_PEN,
		    Point_I2D(&pt, canvas_get_screenposx(cv), 
		    canvas_get_screenposy(cv)));
	Set_Context(scratch, CTX_RASTER, screen);
	for (i=0; canvas_get_mpgsavebackpart(cv)[i].savebackraster; i++) {
	    Set_Raster(screen, RAS_PLNGRP,
			canvas_get_mpgsavebackpart(cv)[i].plane_group);
	    Display_Raster(canvas_get_mpgsavebackpart(cv)[i].savebackraster,
			   scratch, vp);
	    Destroy_Raster(canvas_get_mpgsavebackpart(cv)[i].savebackraster);
	}
	Set_Raster(screen, RAS_PLNGRP, original_pg);
	pfree(canvas_get_mpgsavebackpart(cv));
	canvas_set_mpgsavebackpart(cv, 0);
    }
    Translate_Shape(vp, canvas_get_x(cv), canvas_get_y(cv));
    Differ_Shape(&cv->outerclip, vp, vp);
    if (!Get_Shape(vp, SHAPE_EMPTY)) {
	return(-1);
    } else {
	return(1);
    }
}

/* Frees allocated storage for a saveback */
mpg_free_savebacks(cv)
    RCANVAS cv;
{
    int i;

    if (Get_Raster(canvas_get_screenpart(cv), RAS_MPG_INFO)) {
	for (i=0; canvas_get_mpgsavebackpart(cv)[i].savebackraster; i++) {
	    Destroy_Raster(canvas_get_mpgsavebackpart(cv)[i].savebackraster);
	}
	pfree(canvas_get_mpgsavebackpart(cv));
    } else {
	Destroy_Raster(canvas_get_savebackpart(cv));
    }
    canvas_set_savebackpart(cv, 0);
    
}

