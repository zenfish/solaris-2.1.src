#ifndef lint 
static char sccsid[] = "@(#)cg5Cursor.c	23.2 10/5/90	Copyright (c) 1989 Sun Microsystems, Inc.";
#endif 
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	 @@@@  @   @  @@@@    @@@    @@@   @@@@
 *	@      @   @  @   @  @      @   @  @   @
 *	@      @   @  @@@@    @@@   @   @  @@@@
 *	@      @   @  @  @       @  @   @  @  @
 *	 @@@@   @@@   @   @   @@@    @@@   @   @
 *
 *	CURSOR - Common cursor image manipulation routines
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_SHAPE.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_CMAP.h"
#include "sh_scr_dev.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "sh_SHAPE.h"
#include "di/fb_ctx.h"
#include "gpx_misc.h"


#ifndef	SH_NO_CURSOR

static Unsgn8 sh_cg5_gpx_cursor; /* 1=gpx_cursor, 0=dumb_cursor */

/****
 *
 * Install_Cursor(curs)
 * This function determines the device dependent method that will
 * be used for cursor rendering based on certain criteria like
 * screen raster type, cursor image and mask size, etc.  It sets
 * the CURS_NEEDS_CUES attribute based on what method will be used.
 * It also creates and initializes a backing raster if the method
 * will require one.
 * 
 ****/
static
    install_cursor_cg5(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
    /*    --uses--			 */
    extern	CONTEXT	sh_curs_ctx;
    extern	Unsgn32	sh_FB_ROP_TRANS[];
    Sgn32	x, y;
    Unsgn32	i;
    FAST    GPX     sh_gpx;
    
    /*
     * wait until cursor is associated with a screen raster
     */
    if (!curs->CURS_RASTER) return (NULL);
    /*
     * if unable to determine backing store size requirements then error
     */
    if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER)
    {
	Error_Internal(SH_CURS_INIT_RAS,
		       "Set_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	curs->CURS_RASTER = NULL;
	return (NULL);
    }
    /*
     * determine new dimensions
     */
    x = (curs->CURS_IMAGE_RASTER->RAS_DIM.x >
	 curs->CURS_MASK_RASTER->RAS_DIM.x) ?
	     curs->CURS_IMAGE_RASTER->RAS_DIM.x :
		 curs->CURS_MASK_RASTER->RAS_DIM.x;
    y = (curs->CURS_IMAGE_RASTER->RAS_DIM.y >
	 curs->CURS_MASK_RASTER->RAS_DIM.y) ?
	     curs->CURS_IMAGE_RASTER->RAS_DIM.y :
		 curs->CURS_MASK_RASTER->RAS_DIM.y;
    /*
     * determine cursor rendering method. cg5 does *not* support a 
     * hardware cursor. The microcode is able to provide some cursor
     * support but it is still necessary to remove the cursor during
     * drawing operations that might collide.
     * 
     * A check is made in rendering routines using the CHK_CURSOR_*
     * macros as to whether it is necessary to remove the cursor or not.
     * These macros require that the cursor be CURS_GENERIC in order to
     * be considered for removal thus curs_method cannot be used here
     * to differentiate cursor that GPX can or cannot handle.
     *
     * Instead I use a global sh_cg5_gpx_cursor which will be true 
     * if the GPX is handling the cursor and false otherwise.
     */
    Coord_2D(&curs->curs_dim, x, y);
    if ((floorfr(x) > GPX_CURS_MAX_X) || (floorfr(y) > GPX_CURS_MAX_Y))
    {
	curs->curs_method = CURS_GENERIC;
	curs->CURS_NEEDS_CUES = ~0;
	sh_cg5_gpx_cursor = CURS_GENERIC;
	/*
	 * disable firmware cursor 
	 */
	GPX_CURSOR_ENABLE(cg5_curs_context, GPX_CURS_OFF);
	/*
	 * If backing store exists determine if it needs reallocated or resized.
	 */
	if (curs->curs_backing_raster)
	{
	    if (curs->CURS_RASTER->ras_depth_index != 
		curs->curs_backing_raster->ras_depth_index)
		Destroy_Raster(curs->curs_backing_raster);
	}
	/*
	 * create backing raster if necessary
	 */
	if (!(curs->curs_backing_raster))
	{	
	    if (!(curs->curs_backing_raster =
		  Create_Raster(RAS_TYPE_MEMORY, NULL)))
	    {
		Error_Internal(SH_CURS_INIT_BACK_RAS,
			       "Set_Cursor: Can't create backing raster.");
		curs->CURS_RASTER = NULL;
		return (NULL);	/* OOM OK */
	    }
	    Set_Raster(curs->curs_backing_raster, RAS_DEPTH,
		       Get_Raster(curs->CURS_RASTER, RAS_DEPTH));
	}
	/*
	 * redimension backing raster if necessary
	 */
    	Coord_2D(&curs->curs_dim, x, y);
	if ((curs->curs_backing_raster->RAS_DIM.x != x) ||
	    (curs->curs_backing_raster->RAS_DIM.y != y))
#ifndef	ADD_OOM_CHECKS
	    Set_Raster(curs->curs_backing_raster, RAS_DIM,
		       &(curs->curs_dim));
#else
	    { if (!(Set_Raster(curs->curs_backing_raster, RAS_DIM,
		       &(curs->curs_dim)))) return(NULL); }
#endif	ADD_OOM_CHECKS
	Shape_Raster(curs->curs_backing_raster);
	Set_Context(sh_curs_ctx, CTX_RASTER, curs->CURS_RASTER);
    }
    else
    {
	/*
	 * The GPX "hardware" cursor still requires notification
	 * when it might be overwritten by a rendering operation.
	 */
	sh_cg5_gpx_cursor = CURS_HARDWARE;
	curs->curs_method = CURS_GENERIC;
	curs->CURS_NEEDS_CUES = ~0;
	Box_Shape(&(curs->curs_clip_shape),
		  0, 0, GPX_CURS_MAX_X, GPX_CURS_MAX_Y);
	curs->curs_is_valid = 0;  /* invalidate to force reload on display*/
    }
    /*
     * mark backing raster as invalid
     */
    curs->curs_backing_is_valid = 0;
    return (~NULL);
}

/****
 *
 * Remove_Cursor(curs)
 * This function restores the screen image where the cursor was
 * previously positioned thus removing the cursor.
 * 
 ****/
static void
    remove_cursor_cg5(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
    /*    --uses--			 */
    extern	Unsgn8	sh_cursor_is_visible;
    extern	CONTEXT	sh_curs_ctx;
    POINT_B2D p;
    FBATTR	save_attrs;
    Unsgn8	ras_cursor_overlap;
    Sgn16	i;
    
    if (!sh_cursor_is_visible || Get_Shape(&(curs->curs_clip_shape), SHAPE_EMPTY))
	return;
    if (sh_cg5_gpx_cursor == CURS_GENERIC)
    {
	Call_Class(SCR_DEV_MEM8, CLASS_CURS, CURS_OP_Remove)(curs);
    }
    /*
     * position hardware cursor off screen
     */
    else
    {
	GPX_CURSOR_ENABLE(cg5_curs_context, GPX_CURS_OFF);
	curs->curs_is_valid = 0;
    }
    sh_cursor_is_visible = 0;	/* mark cursor as not_visible */
}



/****
 *
 * Display_Cursor(curs)
 * This function prepares the cursor for rendering, if necessary, 
 * and displays the cursor at CURS_ORG.
 * 
 ****/
static void
    display_cursor_cg5(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
    /*    --uses--			 */
    extern	Unsgn8	sh_cursor_is_visible;
    extern	SHAPE	sh_shape_curs_temp1;
    extern	CONTEXT	sh_curs_ctx;
    extern	Unsgn32	sh_FB_ROP_TRANS[];
    Sgn32	x, y, scanlines, i, raster_mask;
    POINT_B2D p;
    FBATTR	save_attrs;
    CONTEXT	save_ctx;
    Unsgn8	ras_cursor_overlap;
    Unsgn32	*data_ptr;
    FAST    SHAPE   shape, cshape;
    
    save_attrs = *FB_attrs;		/* save rendering attrs */
    save_ctx   =  FB_ctx;		/* save context */
    /*
     * if cursor needs to be prepared, do it
     */
    if (!curs->curs_is_valid)
    {
	if (!curs->CURS_RASTER)
	{
	    Error_Internal(SH_CURS_RND_RASTER,
			   "Render_Cursor: Cursor not associated with a screen raster.");
	    return;
	}
	if ((!(curs->CURS_IMAGE_RASTER))||(!(curs->CURS_MASK_RASTER)))
	{
	    Error_Internal(SH_CURS_RND_IMAGE,
			   "Render_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	    return;
	}
	/*
	 * use mask raster to remove masked bits in image raster
	 */
	if (!Shape_Raster(curs->CURS_IMAGE_RASTER))
	{
	    return;
	}
	FB_fill_style = CTX_FILL_OPAQUE_STIPPLED;
	FB_fill_raster = curs->CURS_MASK_RASTER;
	FB_fill_origin.x = 0;
	FB_fill_origin.y = 0;
	FB_rop = CTX_ROP_AND;
	FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	FB_col = 1;
	FB_bcol = 0;
	
	/* XXX - should this specify mem8 */
	FB_rnd_shape = ((RND_FUNC **)
			Get_Screen(curs->CURS_IMAGE_RASTER->ras_screen,
				   SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
	RenderShape(curs->CURS_IMAGE_RASTER, FB_attrs,
		    &(curs->CURS_IMAGE_RASTER->RAS_CLIP_AREA));
    }
    
    if (sh_cg5_gpx_cursor == CURS_GENERIC)
    {
	Remove_Cursor(curs);
	/*
	 * if cursor needs to be prepared, do it
	 */
	if (sh_cg5_gpx_cursor == CURS_GENERIC) /* may be FORCED_HARDWARE */
	{
	    if (!curs->curs_is_valid)
		curs->curs_is_valid = ~0;	/* mark cursor as valid */
	    /*
	     * screen raster may have changed shape (Sunview 1 may be active)
	     */
	    if (!Shape_Raster(curs->CURS_RASTER))
	    {
		FB_ctx = save_ctx;
		*FB_attrs = save_attrs;	/* restore rendering attrs */
		return;
	    }
	    /* bja
	       x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
	       y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
	       */
	    x = curs->CURS_ORG.x;
	    y = curs->CURS_ORG.y;
	    Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
	    shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
	    cshape = &(curs->curs_clip_shape);
	    Bound_Shape(cshape, shape->SHAPE_XMIN, shape->SHAPE_YMIN,
			shape->SHAPE_XMAX, shape->SHAPE_YMAX);
	    
	    shape = &(curs->CURS_RASTER->RAS_CLIP_AREA);
	    if (cshape->SHAPE_XMIN < shape->SHAPE_XMIN)
		cshape->SHAPE_XMIN = shape->SHAPE_XMIN;
	    if (cshape->SHAPE_YMIN < shape->SHAPE_YMIN)
		cshape->SHAPE_YMIN = shape->SHAPE_YMIN;
	    if (cshape->SHAPE_XMAX > shape->SHAPE_XMAX)
		cshape->SHAPE_XMAX = shape->SHAPE_XMAX;
	    if (cshape->SHAPE_YMAX > shape->SHAPE_YMAX)
		cshape->SHAPE_YMAX = shape->SHAPE_YMAX;
	    
	    Translate_Shape( &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), -x, -y);
	    if ((cshape->SHAPE_XMIN >= cshape->SHAPE_XMAX)
		|| (cshape->SHAPE_YMIN >= cshape->SHAPE_YMAX))
	    {
		cshape->SHAPE_SIZE = 0;
		return;
	    }
	    else cshape->SHAPE_SIZE = SHAPE_RECT_SIZE;
	    
	    /*
	     * save raster overlap status
	     */
	    ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
	    /*
	     * disable possible recursive infinite loop
	     */
	    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;
	    Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
			Point_I2D(&p, curs->CURS_ORG.x, curs->CURS_ORG.y));
	    /*
	     * save cursor raster in backing raster
	     */
	    Store_Raster(curs->curs_backing_raster, sh_curs_ctx);
	    curs->curs_backing_is_valid = ~0;/* mark backing raster valid */
	    FB_fill_style = CTX_FILL_STIPPLED;
	    FB_fill_raster = curs->CURS_MASK_RASTER;
	    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
	    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
	    FB_plane_enable = ~0;
	    FB_col = Get_Col_Index(&curs->CURS_BACK_COLOR);
	    FB_bcol = 0;
	    FB_rop = CTX_ROP_DRAW;
	    FB_disp = 0;
	    init_rnd_attrs_cg5(curs->CURS_RASTER, sh_curs_ctx, FB_attrs, 
			       GPX_ATTR_MASK | GPX_VP_SCREEN,
			       curs->curs_clip_shape);
	    FB_rnd_shape = ((RND_FUNC **)
			    Get_Screen(curs->CURS_RASTER->ras_screen,
				       SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		    [CTX_FILL_STIPPLED];
	    RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	    FB_fill_raster = curs->CURS_IMAGE_RASTER;
	    FB_col = Get_Col_Index(&curs->CURS_COLOR);
	    init_rnd_attrs_cg5(curs->CURS_RASTER, sh_curs_ctx, FB_attrs, 
			       GPX_COL | GPX_FRASTER | GPX_VP_SCREEN,
			       curs->curs_clip_shape);
	    RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	    FB_ctx = save_ctx;
	    *FB_attrs = save_attrs;	    /* restore rendering attrs */
	    /*
	     * restore raster overlap status
	     */
	    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
	}  
    }
    else	/* CURS_HARDWARE */
    {
	/*
	 * if cursor needs preparation (loading into GPX) then do it..
	 */
	if (!curs->curs_is_valid)
	{
	    GPX_CURSOR_LOAD(cg5_curs_context,
			    curs->CURS_MASK_RASTER->RAS_DIM.x,
			    curs->CURS_MASK_RASTER->RAS_DIM.y,
			    curs->CURS_MASK_RASTER->RAS_LINEBYTES >> 1,
			    (Unsgn32 *) curs->CURS_IMAGE_RASTER->RAS_DATA,
			    (Unsgn32 *) curs->CURS_MASK_RASTER->RAS_DATA);
	    
	    GPX_CURSOR_COLOR(cg5_curs_context,
			     Get_Col_Index(&curs->CURS_COLOR),
			     Get_Col_Index(&curs->CURS_BACK_COLOR));
	    
	    GPX_CURSOR_ENABLE(cg5_curs_context, GPX_CURS_ON);
	    
	    curs->curs_is_valid = ~0;	/* mark cursor valid */
	}
	/*
	 * update cursor position. CURS_HOT_SPOT is just a hint in case we
	 * cannot display the full cursor in hardware. It is up to clients
	 * of Shapes to adjust CURS_ORG by the offset from the hotspot
	 * to the upperleft corner of the cursor glyph.
	 */
	
	GPX_CURSOR_POSITION(cg5_curs_context, curs->CURS_ORG.x, curs->CURS_ORG.y);
    }
    curs->curs_prev_org = curs->CURS_ORG;	/* save cursor position */
    sh_cursor_is_visible = ~0;		/* mark cursor as visible */
}

/****
 *
 * Dispatch functions for CG5 CURSOR operations
 *
 ****/

CLASS_OPER sh_Ops_Cursor_cg5[] = {
    NULL,		/* destroy */
    NULL,		/* init */
    NULL,		/* get */
    NULL,		/* set */
    (CLASS_OPER)	install_cursor_cg5,
    (CLASS_OPER)	remove_cursor_cg5,
    (CLASS_OPER)	display_cursor_cg5,
    NULL,		/* extras */
    NULL,
    NULL,
};

#else	/* SH_NO_CURSOR */

CLASS_OPER sh_Ops_Cursor_cg5[] = {
    NULL,		/* destroy */
    NULL,		/* init_cursor_cg5 */
    NULL,		/* get */
    NULL,		/* set */
    NULL,		/* install_cursor_cg5 */
    NULL,		/* remove_cursor_cg5 */
    NULL,		/* display_cursor_cg5 */
    NULL,		/* extras */
    NULL,
    NULL,
};

#endif	/* SH_NO_CURSOR */
