#ident "@(#)mpg_prep.c	24.12 91/07/06 LIBCSCRIPT SMI"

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

#include <cscript/cs_canvas.h>
#include <graphics/sh_class.h>
#include <cscript/cs_context.h>
#include <cscript/cscript.h>
#include <palloc/qalloc.h>
#include <graphics/shapes.h>
#include <graphics/sh_mpg.h>
#include <graphics/sh_CTX.h>
#include <graphics/di/mpg.h>
#include <graphics/di/sh_WID.h>

#define cv_has_mpg(cv) ((Get_Raster((cv)->screenpart, RAS_MPG)))

void
mpg_prep_all(cv, area, clip)
    RCANVAS cv;
    SHAPE area;
    int clip;
{
    static SHAPE temp;

    if (!cv_has_mpg(cv)) {
	return;
    }
    
    if (!clip) {
	Translate_Shape(area, -canvas_get_x(cv), -canvas_get_y(cv));
	mpg_prepare_planegroups(cv, area, MPG_PREP_ALL);
	Translate_Shape(area, canvas_get_x(cv), canvas_get_y(cv));
    } else {
	if (!temp) {
	    temp = Create_Shape(SHAPE_GENERIC, 0);
	}
	Intersect_Shape(cv->visibleValid?&cv->visible:&cv->outerclip, area,
			temp);
	Translate_Shape(temp, -canvas_get_x(cv), -canvas_get_y(cv));
	mpg_prepare_planegroups(cv, temp, MPG_PREP_ALL);
	
    }
}

/* prepare the canvas's planegroups so that the drawing planegroup will be */
/* visible or just drawable */

mpg_prepare_planegroups(cv, area, prep_type)
    RCANVAS cv;
    SHAPE area;
    enum mpg_prep_type prep_type;
{
    COLOR color;
    static CONTEXT ctx = 0;
    static SHAPE shp;
    static RASTER tempRaster;	
    static struct mpg_info *mpg_info;
    static struct mpg_planesnode *pg_list;
    static int planes, original_pg;
    static RASTER cv_raster;
    MPG mpg;
    
    extern struct mpg_planesnode *mpg_next_planegroup();

    if (canvas_get_mapped(cv) == 0) {
	return;
    }
    mpg = Get_Raster(canvas_get_screenpart(cv), RAS_MPG);

    if (!mpg || !(mpg_info = (struct mpg_info *)mpg->mpg_info)) {
      return(0);
    }
    if (ctx == 0) { /* Allocate local shape  and context */
	COORD_2D coord;
	tempRaster = Create_Raster(RAS_MEMORY, 0);
	Set_Raster(tempRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
        Set_Raster(tempRaster, RAS_DEPTH, 1);
        ctx = Create_Context(CTX_GENERIC,  tempRaster);
	shp = Create_Shape(SHAPE_GENERIC, 0);
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
    }
    Copy_Shape(area, shp, 0, 0);
    pg_list = mpg_info->mpg_list;
    switch (prep_type) {
      case MPG_PREP_ALL:
	planes = mpg_info->mpg_all_planes;
	break;
      case MPG_PREP_CLIP_ONLY:
	planes = mpg_info->mpg_clipping_planes;
        break;
      case MPG_PREP_VIS_ONLY:
	planes = MPG_SUBTRACT(mpg_info->mpg_all_planes,
			      mpg_info->mpg_clipping_planes);
	break;
#ifdef DEBUG
      default:
	planes = mpg_info->mpg_all_planes;
	Printf("mpg_prepare: invalid type of prep.\n");
#endif /*DEBUG*/
    }
    cv_raster = canvas_get_screenpart(cv);
    Set_Context(ctx, CTX_RASTER, cv_raster);

    original_pg = Get_Raster(cv_raster, RAS_PLNGRP);
    while (planes && (pg_list = mpg_next_planegroup(&planes, pg_list))) {
      switch (pg_list->mpg_op) {
      case MPG_FILL:
	Set_Raster(cv_raster, RAS_PLNGRP, pg_list->mpg_pg);
	Set_Context(ctx, CTX_COLOR, Color_Index(&color,pg_list->mpg_args[0]));
	Display_Shape(shp, ctx, SHAPE_NOCLIP);
	break;

      case MPG_FILL_WID:
	Set_Raster(cv_raster, RAS_PLNGRP, pg_list->mpg_pg);
	Set_Context(ctx, CTX_COLOR,
		    Color_Index(&color,Get_Wid(mpg->wid,WID_VALUE)));
	Display_Shape(shp, ctx, SHAPE_NOCLIP);
	break;
    
      }
    }
    Set_Raster(cv_raster, RAS_PLNGRP, original_pg);
    Set_Context(ctx, CTX_RASTER, tempRaster);
}

void
mpg_prepare_canvas(cv)
    RCANVAS cv;
{
    SHAPE area;
    extern SHAPE cv_figure_visible_part();

    area = cv_figure_visible_part(cv, 1, 1, 0);
    mpg_prepare_planegroups(cv, area, MPG_PREP_ALL);
    Destroy_Shape(area);
}

