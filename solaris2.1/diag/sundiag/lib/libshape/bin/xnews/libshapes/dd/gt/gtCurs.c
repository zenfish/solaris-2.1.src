#ident "@(#)gtCurs.c 1.21 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _SH_NO_GT

/* GT Cursor handling code */

#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "di/fb_render.h"
#include "di/mpg.h"
#include "sh_CURSOR.h"
#include "sh_RAS.h"
#include "gtRas.h"
#include "gt.h"

#ifndef	SH_NO_CURSOR

#ifdef GT_SIM
#ifndef GT_SIMULATE_CURSOR
#define GT_USE_MEM1_CURSOR
#endif
#endif


static  RASTER  curs_ras = NULL;
static  RASTER  curs_e_ras = NULL;
static  RASTER  curs_image_ras = NULL;
static  CONTEXT curs_e_ctx = NULL;  

static	COORD_2D previous_ORG;
static	int	previous_HEIGHT = 0;
static	int	previous_WIDTH = 0;

/*
 * The following are used to communicate between the display_cursor
 * and remove_cursor functions to prevent redundant hardware register setup
 */
static  int	     removing_cursor_before_drawing = 0;
static  int	     cursor_removed_before_drawing = 0;

/* This is initialized the first time a cursor is installed on gt */
static	GT_ctrl_regs *gt_control_regs = NULL;


/****
 *
 * UpdateColors_Cursor(curs)
 * This function recalculates and sets the device representation of the 
 * cursor colors based on the current 24-bit foreground and background 
 * colors.  Since the 
 *
 * The action taken for CG6 depends on the cursor method currently 
 * being used.  
 * 
 
 ****/
int
updatecolors_cursor(curs)
/*    --needs--			 */
    FAST CURSER curs;
{
	unsigned char r[2], g[2], b[2];

	curs->curs_color_frgd = curs->CURS_COLOR;
	curs->curs_color_bkgd = curs->CURS_BACK_COLOR;

	r[0] = curs->curs_color_bkgd.c_rgb.r;
	g[0] = curs->curs_color_bkgd.c_rgb.g;
	b[0] = curs->curs_color_bkgd.c_rgb.b;

	r[1] = curs->curs_color_frgd.c_rgb.r;
	g[1] = curs->curs_color_frgd.c_rgb.g;
	b[1] = curs->curs_color_frgd.c_rgb.b;

	gt_load_clut( Get_Screen(curs_ras->ras_screen, SCR_DEV_FD),
		       GT_CLUT_INDEX_CURSOR, 0, 2, r, g, b); 

        return CURS_NO_UPDATE_IMAGE;
}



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
install_cursor(curs)
	FAST CURSER	curs;
{
  /*    --uses--			 */
  extern	CONTEXT	sh_curs_ctx;
  Sgn32	x, y;
  /*
   * wait until cursor is associated with a screen raster
   */
  if (!curs->CURS_RASTER) return (NULL);
  /*
   * if unable to determine backing store size requirements then error
   */
  if ((!curs->CURS_IMAGE_RASTER) || (!curs->CURS_MASK_RASTER))
    {
      Error_Internal(SH_CURS_INIT_RAS,
		 "Set_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
      curs->CURS_RASTER = NULL;
      return (NULL);
    }

  /* 
   * GT uses a MPG cursor.  The code does very limited checking for cursor  
   * collisions.  The cursor enable plane is cleared as part of WID fills.
   * On the GT its in the same memory bank as the WID's.  The only plane
   * group that needs the collision check is "SOFT_WID_PG".  Other
   * drawable plane groups will not collide with the cursor.
   */

  curs->curs_method = CURS_MPG;
  curs->curs_planegroups = MPG_BIT_ENCODED(SOFT_WID_PG);
  curs->CURS_NEEDS_CUES = TRUE;

  /*
   * create working rasters if necessary. Make the cursor raster be associated
   * with a COPY of the original screen raster because the screen will have it's
   * planegroup switched from time to time.
   */
  if (!curs_ras) {
    curs_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
    Use_Obj(curs_ras);
    curs_e_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
    Use_Obj(curs_e_ras);

    Set_Raster(curs_ras, RAS_PLNGRP, CURS_PG);
    Set_Raster(curs_e_ras, RAS_PLNGRP, CURS_E_PG);

    Shape_Raster(curs_ras);
    Shape_Raster(curs_e_ras);

    /* save a pointer to the gt control registers */
    gt_control_regs = GT_CTRL_REGS_CD_MODE(curs_ras->RAS_DATA);

    if ( !(curs_e_ctx = Create_Context(CTX_GENERIC, curs_e_ras))) {
bad:
      /* TODO: This is the wrong message */
      Error_Internal(SH_CURS_INIT_BACK_RAS,
		     "Set_Cursor: Can't create backing raster.");
      curs->CURS_RASTER = NULL;
      return (NULL);
    }


    /* Clear cursor enable plane */

    Set_Context(curs_e_ctx, CTX_PLANE_ENABLE, 
		Get_Screen(curs_e_ras->ras_screen, SCR_MAX_PLANE_MASK));
    Clear_Raster(curs_e_ras, curs_e_ctx);
    Set_Context(curs_e_ctx, CTX_PLANE_ENABLE,  ~0);


    /*
     * create working image raster if necessary
     */
    if (!curs_image_ras) {
      if (!(curs_image_ras = Create_Raster(RAS_MEMORY, NULL))) {
	goto bad;
      }
      Set_Raster(curs_image_ras, RAS_DEPTH, 1);
    }
  }

  curs_ras->RAS_CURSOR_OVERLAP = 0;
  curs_e_ras->RAS_CURSOR_OVERLAP = 0;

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
   * redimension working rasters if necessary
   */
  Coord_2D(&curs->curs_dim, x, y);

  if ((curs_image_ras->RAS_DIM.x != x) ||
      (curs_image_ras->RAS_DIM.y != y))
    Set_Raster(curs_image_ras, RAS_DIM, &curs->curs_dim);
  Shape_Raster(curs_image_ras);

  Set_Context(sh_curs_ctx, CTX_RASTER, curs_ras);

  /*
   *  Logically AND Cursor image bits with enable bits and store in
   *  our working image raster.  Temporarially use the overlay enable
   *  context for this.
   */

  Set_Context(curs_e_ctx, CTX_RASTER, curs_image_ras);
  Set_Context(curs_e_ctx, CTX_ROP, CTX_ROP_SRC);
  Display_Raster(curs->CURS_MASK_RASTER, curs_e_ctx, (SHAPE)NULL);
  Set_Context(curs_e_ctx, CTX_ROP, CTX_ROP_AND);
  Display_Raster(curs->CURS_IMAGE_RASTER, curs_e_ctx, (SHAPE)NULL);

  Set_Context(curs_e_ctx, CTX_RASTER, curs_e_ras);
  Set_Context(curs_e_ctx, CTX_ROP, CTX_ROP_SRC);
  curs->curs_backing_is_valid = 0; /* invalidate backing */
  return (~0);
}

/****
 *
 * Remove_Cursor(curs)
 * This function clears the enable bits where the cursor was
 * previously positioned thus removing the cursor.
 * 
 ****/
static
remove_cursor(curs)
	FAST	CURSER	curs;
{
/*    --uses--			 */
extern	Unsgn8	sh_cursor_is_visible;
extern	CONTEXT	sh_curs_ctx;
extern	SHAPE	sh_shape_curs_temp;
FAST	RASTER	dst_raster;
FAST	Unsgn8	ras_cursor_overlap;
	SHAPE	shape;
FAST	Sgn32	x, y;
	POINT_B2D p;
	FBATTR	save_attrs;
	CONTEXT	save_ctx;

	if (!sh_cursor_is_visible ||
	    Get_Shape( &(curs->curs_clip_shape), SHAPE_EMPTY))
	   return (NULL);

	save_attrs = *FB_attrs;		/* save rendering attrs */
	save_ctx = FB_ctx;
	Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
	    Point_I2D(&p, curs->curs_prev_org.x, curs->curs_prev_org.y));
	dst_raster = sh_curs_ctx->CTX_RASTER;
/*
 * save raster overlap status and disable possible recursive infinite loop
 */
	ras_cursor_overlap = dst_raster->RAS_CURSOR_OVERLAP;
	dst_raster->RAS_CURSOR_OVERLAP = 0;	

	if (! (Get_Shape(&(dst_raster->RAS_CLIP_AREA), SHAPE_EMPTY)))
	  {
	    FB_disp = sh_curs_ctx->ctx_draw_disp&(FB_ROP_FIELD|FB_DRAW_PLANES);
	    FB_rop = CTX_ROP_SRC;
	    FB_plane_enable = 
		        Get_Screen(curs_e_ras->ras_screen, SCR_MAX_PLANE_MASK);
	    FB_col = 0;
	    /*
	     * remove_cursor doesn't need FB_bcol, but display_cursor does
	     * so store proper value Bug ID: 1058759
	     */
	    FB_bcol = 0;
	    FB_ctx = sh_curs_ctx;
	    FB_fill_style = (int) CTX_FILL_SOLID;
	    FB_pen.x = sh_curs_ctx->CTX_RASTER_PEN.x + 
			fracti(dst_raster->RAS_ORG.x);
	    FB_pen.y = sh_curs_ctx->CTX_RASTER_PEN.y + 
			fracti(dst_raster->RAS_ORG.y);
            x = floorfr(FB_pen.x); y = floorfr(FB_pen.y);
	    /* subtract src */
            FB_pen.x -= fracti(previous_ORG.x);
            FB_pen.y -= fracti(previous_ORG.y);
	    Bound_Shape(sh_shape_curs_temp, x, y,
		    (x + previous_WIDTH), (y + previous_HEIGHT));
	    shape = &(dst_raster->RAS_CLIP_AREA);
	    if (sh_shape_curs_temp->SHAPE_XMIN < shape->SHAPE_XMIN)
		sh_shape_curs_temp->SHAPE_XMIN = shape->SHAPE_XMIN;
	    if (sh_shape_curs_temp->SHAPE_YMIN < shape->SHAPE_YMIN)
		sh_shape_curs_temp->SHAPE_YMIN = shape->SHAPE_YMIN;
	    if (sh_shape_curs_temp->SHAPE_XMAX > shape->SHAPE_XMAX)
		sh_shape_curs_temp->SHAPE_XMAX = shape->SHAPE_XMAX;
	    if (sh_shape_curs_temp->SHAPE_YMAX > shape->SHAPE_YMAX)
		sh_shape_curs_temp->SHAPE_YMAX = shape->SHAPE_YMAX;
	    if ((sh_shape_curs_temp->SHAPE_XMIN <
		    sh_shape_curs_temp->SHAPE_XMAX)
	   	&& (sh_shape_curs_temp->SHAPE_YMIN <
		    sh_shape_curs_temp->SHAPE_YMAX))
	    	  {
		    sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;

		    FB_rnd_shape = ((RND_FUNC **)
		        Get_Screen(curs_e_ras->ras_screen, SCR_FILL_FUN))
		        [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		        [((int) CTX_FILL_SOLID << FB_STYLE_SHIFT)| FB_disp];

		    if (removing_cursor_before_drawing) {
			/*
			 * remember that we did the register setup so
			 * that we don't have to repeat all of it
			 * before drawing the cursor
			 */
			cursor_removed_before_drawing = 1;
		    }
		    Init_GT_for_Rendering(curs_e_ras, FB_attrs);
		    RenderShape(curs_e_ras, FB_attrs, sh_shape_curs_temp);

#ifdef GT_USE_MEM1_CURSOR
		    /* clear the cursor data too */
	    	    FB_plane_enable = 
		        Get_Screen(curs_ras->ras_screen, SCR_MAX_PLANE_MASK);
		    RenderShape(curs_ras, FB_attrs, sh_shape_curs_temp);
#endif
		    /* 
		     * Remove_cursor may be called as result of Cursor/WID
		     * collision check.  Restore previous GT state after
		     * cursor is removed so WID prep or copy will complete
		     * normally unless removing_cursor_before_drawing
		     * is true.
		     * In that case we don't need to restore the state
		     */
		    if (!removing_cursor_before_drawing)
			Init_GT_for_Rendering(curs_e_ras, &save_attrs);
		  }
		else sh_shape_curs_temp->SHAPE_SIZE = 0;
	  }
	FB_ctx = save_ctx;
	*FB_attrs = save_attrs;		/* restore rendering attrs and clip */
	dst_raster->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
	sh_cursor_is_visible = 0;	/* mark cursor as not visible */
}

/****
 *
 * Display_Cursor(curs)
 * This function prepares the cursor for rendering, if necessary, 
 * and displays the cursor at CURS_ORG.
 * 
 ****/
static
display_cursor(curs)
	FAST	CURSER	curs;
{
/*    --uses--			 */
extern	Unsgn8	sh_cursor_is_visible;
extern	SHAPE	sh_shape_curs_temp;
extern	CONTEXT	sh_curs_ctx;
extern	int	sh_FB_ROP_TRANS[];
FAST	Sgn32	x, y;
FAST	Unsgn8	ras_cursor_overlap;
	POINT_B2D p;
	FBATTR	save_attrs;
	CONTEXT	save_ctx;
FAST	SHAPE	shape, cshape;
	int	need_full_setup;
	struct gt_scr_private* scr_priv;


	save_attrs = *FB_attrs;		/* save rendering attrs */
	save_ctx = FB_ctx;

	scr_priv = (struct gt_scr_private*) curs_ras->ras_screen->SCR_PRIVATE;

	cursor_removed_before_drawing = 0;

	removing_cursor_before_drawing = 1;
	Remove_Cursor(curs);
	removing_cursor_before_drawing = 0;

	if (cursor_removed_before_drawing)
	    need_full_setup = 0;
	else
	    need_full_setup = 1;

	cursor_removed_before_drawing = 0;
/*
 * if cursor needs prepared, do it
 */
	if (!curs->curs_is_valid)
	  {
	   if (!curs->CURS_RASTER)
	     {
	      Error_Internal(SH_CURS_RND_RASTER,
		"Render_Cursor: Cursor not associated with a screen raster.");
	      return (NULL);
	     }
	   if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER)
	     {
	      Error_Internal(SH_CURS_RND_IMAGE,
		"Render_Cursor:Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	     return (NULL);
	    }
/*
 * make sure image raster is visible
 */
	   if (! Shape_Raster(curs->CURS_IMAGE_RASTER)) return NULL;
	   curs->curs_is_valid = ~0;	/* mark cursor valid */
	  }
	  
	x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
	y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
	Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
	shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
	cshape = &(curs->curs_clip_shape);
	Bound_Shape(cshape, shape->SHAPE_XMIN, shape->SHAPE_YMIN,
		    shape->SHAPE_XMAX, shape->SHAPE_YMAX);
	shape = &(curs_ras->RAS_CLIP_AREA);
	if (cshape->SHAPE_XMIN < shape->SHAPE_XMIN)
	    cshape->SHAPE_XMIN = shape->SHAPE_XMIN;
	if (cshape->SHAPE_YMIN < shape->SHAPE_YMIN)
	    cshape->SHAPE_YMIN = shape->SHAPE_YMIN;
	if (cshape->SHAPE_XMAX > shape->SHAPE_XMAX)
	    cshape->SHAPE_XMAX = shape->SHAPE_XMAX;
	if (cshape->SHAPE_YMAX > shape->SHAPE_YMAX)
	    cshape->SHAPE_YMAX = shape->SHAPE_YMAX;
	Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), -x, -y);
	if ((cshape->SHAPE_XMIN >= cshape->SHAPE_XMAX)
	   || (cshape->SHAPE_YMIN >= cshape->SHAPE_YMAX))
	  {
	    cshape->SHAPE_SIZE = 0;
	    return(0);
	  }
	else cshape->SHAPE_SIZE = SHAPE_RECT_SIZE;

/*
 * record raster overlap status and disable possible recursive infinite loop
 */
	ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
	curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;

	Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
		    Point_I2D(&p, curs->CURS_ORG.x, curs->CURS_ORG.y));
/*
 * save previous information  
 */
        previous_HEIGHT = Get_Raster(curs->CURS_MASK_RASTER, RAS_HEIGHT);
        previous_WIDTH = Get_Raster(curs->CURS_MASK_RASTER, RAS_WIDTH);
	previous_ORG = curs->CURS_MASK_RASTER->RAS_ORG;
/* 
 * Draw cursor data
 */
	FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
	FB_fill_origin.x = fracti(curs->CURS_ORG.x);
	FB_fill_origin.y = fracti(curs->CURS_ORG.y);
	FB_plane_enable = Get_Screen(curs_ras->ras_screen, SCR_MAX_PLANE_MASK);
	FB_fill_raster = curs_image_ras; /* Use pre-trimmed raster */
        FB_rop = CTX_ROP_SRC;
        FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	FB_col = ~0;
	FB_bcol = 0;
	FB_rnd_shape = ((RND_FUNC **)
	    Get_Screen(curs_ras->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	    [((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
	

	if (need_full_setup) {
	    Init_GT_for_Rendering(curs_ras, FB_attrs);
	} else {
	    /* cursor was removed up above, so we can do optimized setup */

	    gt_set_window_write_mask( gt_control_regs, 
				      FB_plane_enable, 
				      scr_priv);

	    gt_set_foreground_color(gt_control_regs, FB_col, scr_priv); 
	}
	RenderShape(curs_ras, FB_attrs, cshape);

/*
 * Punch hole in enable plane
 */
	FB_fill_raster = curs->CURS_MASK_RASTER;
	FB_plane_enable = 
		Get_Screen(curs_e_ras->ras_screen, SCR_MAX_PLANE_MASK);
	FB_rnd_shape = ((RND_FUNC **)
	    Get_Screen(curs_e_ras->ras_screen, SCR_FILL_FUN))
	    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	    [((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];

	/* This is the only difference in setup between CD and CE */

	gt_set_window_write_mask(gt_control_regs, FB_plane_enable, scr_priv);

	RenderShape(curs_e_ras, FB_attrs, cshape);
	FB_ctx = save_ctx;
	*FB_attrs = save_attrs;		/* restore rendering attributes */
	curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
	sh_cursor_is_visible = ~0;	/* mark cursor as visible */
	curs->curs_prev_org = curs->CURS_ORG; /* save cursor position */
	return(~0);
}

#endif	/* SH_NO_CURSOR */
/****
 *
 * Dispatch functions CURSOR operations
 *
 ****/
CLASS_OPER gt_ops_cursor[CURS_OPERS] = {
    NULL,			/* destroy */
    NULL,			/* init */
    NULL,                      	/* get */
#ifndef SH_NO_CURSOR
    NULL,			/* set */
    (CLASS_OPER) install_cursor,
    (CLASS_OPER) remove_cursor,
    (CLASS_OPER) display_cursor,
    (CLASS_OPER) updatecolors_cursor,
#endif  /* SH_NO_CURSOR */
};

#endif /* ~SH_NO_GT */
