#ident "@(#)cg6Cursor.c	23.25 91/11/15 SHAPES/CG6 SMI"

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


/****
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
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_CMAP.h"
#include "sh_SHAPE.h"
#include "sh_scr_dev.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "lg_SCR.h"
#include "ras.h"
#include "hwc.h"
/* See include near end of file */

#ifndef	SH_NO_CURSOR

int cursor_really_remove;	/* Out-of-band parameter passing from
				 * cs_cursor in libcscript to remove_cursor.
				 * Should eventually update calling sequence of
				 * Remove_Cursor calling sequence to include. */

extern	RASTER	sh_curs_mask_ras;
static	RASTER	cg6_wg_image_ras = NULL;
static	RASTER	cg6_wg_mask_ras = NULL;
static	SCREEN	cg6_latest_remove_cursor_scr;

static	void	adjust_extern_hot_spot();

/*
 * If we can't get the external cursor image updating lock (if applicable),
 * then we don't want to touch the hardware.
 */
static	int
ok_to_touch_hw(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
	if (!Get_Screen(curs->CURS_RASTER->ras_screen, SCR_EXTERN_CURSOR))
	    return (1);
	Set_Raster(curs->CURS_RASTER, RAS_EXTCUR_IMAGE_LOCK,
		   RAS_EXTCUR_IMAGE_LOCKED);
	return(
	    Get_Screen(curs->CURS_RASTER->ras_screen, SCR_EXTCUR_IMAGE_LOCK));
}

static	void
null_out_hw_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
extern	Unsgn8	sh_cursor_is_visible;
FAST	int i = 0;
FAST	THC_PTR	thc;
	SCREEN	scr;

/*
 * Deal with case when disabling cursor of any kind when installing null
 * CURS_RASTER.
 */
	if (!curs->CURS_RASTER)
	    if (!cg6_latest_remove_cursor_scr)
		return;
	    else
		scr = cg6_latest_remove_cursor_scr;
	else
	    scr = curs->CURS_RASTER->ras_screen;	

/*
 * If we can't get the external cursor image updating lock (if applicable),
 * then we don't want to touch the hardware.
 */
	if (ok_to_touch_hw(curs)) {
/*
 * null out the hardware cursor image
 */
	    thc = SCR_THC(scr);
	    while (i < 32) {
		THC_ST(thc, thc_CURSORB[i], 0);
		THC_ST(thc, thc_CURSORA[i], 0);
		i++;
	    }
	    Set_Raster(curs->CURS_RASTER, RAS_EXTCUR_IMAGE_LOCK,
		       RAS_EXTCUR_IMAGE_UNLOCKED);
	}
/*
 * mark as invalid so will get loaded later when needed
 */
	curs->curs_is_valid = 0;
/*
 * Mark as not visible. May already be so marked, but for hw cursor
 * this is where is really comes down.
 */
	sh_cursor_is_visible = 0;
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
/*    --needs--			 */
FAST	CURSER	curs;
{
/*    --uses--			 */
extern	CONTEXT	sh_curs_ctx;
extern	Unsgn32	sh_FB_ROP_TRANS[];
FAST	Sgn32	x, y;
FAST	Unsgn32	i;
	COORD_2D p;

/*
 * wait until cursor is associated with a screen raster
 */
	if (!curs->CURS_RASTER) {
		if (curs->curs_method != CURS_GENERIC)
			null_out_hw_cursor(curs);
		return (NULL);
	}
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
 * create window grabber rasters
 */
       if (!(cg6_wg_image_ras))
	{	
	  if (!(cg6_wg_image_ras =
		Create_Raster(RAS_MEMORY, NULL)))
	    {
bad:		Error_Internal(SH_CURS_INIT_BACK_RAS,
		    "Set_Cursor: Can't create window grabber raster.");
	     curs->CURS_RASTER = NULL;
	     return (NULL);	/* OOM OK */
	    }
	  Set_Raster(cg6_wg_image_ras, RAS_DEPTH, 1);
	  Set_Raster(cg6_wg_image_ras, RAS_DIM, Coord_2D(&p, 32, 32));
	  Shape_Raster(cg6_wg_image_ras);
	  Box_Shape( &(cg6_wg_image_ras->ras_clip_shape), 0, 0, 32, 32);
	  if (!(cg6_wg_mask_ras =
		Create_Raster(RAS_MEMORY, NULL)))
	     goto bad;	/* OOM OK */
	  Set_Raster(cg6_wg_mask_ras, RAS_DEPTH, 1);
	  Set_Raster(cg6_wg_mask_ras, RAS_DIM, Coord_2D(&p, 32, 32));
	  Shape_Raster(cg6_wg_mask_ras);
	  Box_Shape( &(cg6_wg_mask_ras->ras_clip_shape), 0, 0, 32, 32);
	}
/*
 * create working mask raster if necessary
 */
	if (!sh_curs_mask_ras)
	  {	
	   if (!(sh_curs_mask_ras = Create_Raster(RAS_MEMORY, NULL)))
	     {
	      Error_Internal(SH_CURS_INIT_BACK_RAS,
			     "Set_Cursor: Can't create backing raster.");
	      curs->CURS_RASTER = NULL;
	      return (NULL);	/* OOM OK */
	     }
	   Set_Raster(sh_curs_mask_ras, RAS_DEPTH, 1);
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
 * determine cursor rendering method
 */
	if ((x > 32) || (y > 32))
	  {
	   curs->curs_method = CURS_GENERIC;
	   curs->CURS_NEEDS_CUES = ~0;
	   (void)UpdateColors_Cursor(curs);
/*
 * remove the hardware cursor image, but don't touch position registers
 */
	   null_out_hw_cursor(curs);
/*
 * If backing store exists determine if it needs reallocated or resized.
 */
	   if (curs->curs_backing_raster)
	     {
	      if (curs->CURS_RASTER->ras_depth_index != 
		  curs->curs_backing_raster->ras_depth_index)
		{
		  Destroy_Raster(curs->curs_backing_raster);
		  curs->curs_backing_raster = (RASTER) NULL;
		}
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
	      Set_Raster(curs->curs_backing_raster, RAS_DIM, &curs->curs_dim);
	   Shape_Raster(curs->curs_backing_raster);
	   if ((sh_curs_mask_ras->RAS_DIM.x != x) ||
		(sh_curs_mask_ras->RAS_DIM.y != y))
	      Set_Raster(sh_curs_mask_ras, RAS_DIM, &(curs->curs_dim));
	   Shape_Raster(sh_curs_mask_ras);
	   Set_Context(sh_curs_ctx, CTX_RASTER, curs->CURS_RASTER);
	  }
	else
	  {
	   curs->curs_method = CURS_HARDWARE;
	   curs->CURS_NEEDS_CUES = 0;
	   Box_Shape(&(curs->curs_clip_shape), 0, 0, 32, 32);
	   (void)UpdateColors_Cursor(curs);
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
 * previously positioned thus removing the cursor.  For the hardware
 * cursor, it does nothing, becasue this routine is used just for
 * cursor removal during graphics operations.
 * 
 ****/
static void
remove_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
/*    --uses--			 */
extern	Unsgn8	sh_cursor_is_visible;
extern	CONTEXT	sh_curs_ctx;
	POINT_B2D p;
FAST	Unsgn8	ras_cursor_overlap;
FAST	Sgn16	i;

	if (curs->CURS_RASTER)
	    cg6_latest_remove_cursor_scr = curs->CURS_RASTER->ras_screen;
	if (!sh_cursor_is_visible ||
	    Get_Shape(&(curs->curs_clip_shape), SHAPE_EMPTY))
	   return;
	if (curs->curs_method == CURS_GENERIC)
	  {
	    if (curs->CURS_RASTER)
	      {
		FBC_WAIT_WHILE_BUSY(SCR_FBC(curs->CURS_RASTER->ras_screen));
	      }
	    Call_Class(SCR_DEV_MEM8, CLASS_CURS, CURS_OP_Remove)(curs);
	    if (wg_raster_exists ||
		 Get_Screen(curs->CURS_RASTER->ras_screen, SCR_DB_RAS_COUNT))
	      { 
		curs->curs_method = CURS_FORCED_HARDWARE;
		curs->curs_is_valid = 0;
	        (void)UpdateColors_Cursor(curs);
	      }
	  }
/*
 * don't do anything to the hardware cursor (since it is not in "anybodies"
 * way) unless we are switching cursor methods to GENERIC, at which point,
 * null out the hardware cursor image.
 */
	else
	  {
	   if ((curs->curs_method == CURS_FORCED_HARDWARE) &&
		(!wg_raster_exists) &&
	        (!Get_Screen(curs->CURS_RASTER->ras_screen, SCR_DB_RAS_COUNT)))
	   {
		    null_out_hw_cursor(curs);
		    curs->curs_method = CURS_GENERIC; 
	           (void)UpdateColors_Cursor(curs);
	   } else
		if (cursor_really_remove && (curs->curs_method != CURS_GENERIC))
		    null_out_hw_cursor(curs);
	  }
	/* mark cursor as not_visible, even though hardware cursor might be */
	sh_cursor_is_visible = 0;
}


/****
 *
 * This function updates the hardware cursor color registers.  It
 * has two cases: CG6 generic (Lego, Quadro, etc.) and Jet-specific.
 * 
 ****/
static void
cg6_cursor_dac_update (curs)
/*    --needs--			 */
FAST	CURSER	curs;

{
	SCREEN	scr;
FAST	DAC_PTR	dac;
FAST	Unsgn8	dac_cmd;


	    if (!curs->CURS_RASTER) return;
	    else scr = curs->CURS_RASTER->ras_screen;	
	    dac = SCR_DAC(scr);
	    if (SCR_type(scr) == LG_Jet) {
		Unsgn32 *Jet_dac = (Unsgn32 *)dac;
/*
 * clear overlay color 0
 * load new cursor background color into overlay color 1
 * clear overlay color 2
 * load new cursor foreground color into overlay color 3
 *
 * Jet's colormap RAMDAC is different:
 *	1) access is via 32-bit data transfers, 2) with packed "xbgr" color.
 */
	        assert(Color_Type(&curs->curs_color_frgd) == COL_RGB);
	        assert(Color_Type(&curs->curs_color_bkgd) == COL_RGB);
		*(Jet_dac+0x100) = 0x000000;
		*(Jet_dac+0x101) =  curs->curs_color_bkgd.c_rgb.r |
				    (curs->curs_color_bkgd.c_rgb.g << 8) |
				    (curs->curs_color_bkgd.c_rgb.b << 16) ;
		*(Jet_dac+0x102) = 0x000000;
		*(Jet_dac+0x103) =   curs->curs_color_frgd.c_rgb.r |
				    (curs->curs_color_frgd.c_rgb.g << 8) |
				    (curs->curs_color_frgd.c_rgb.b << 16) ;

/*
 * Enable overlay planes for all 3 DACs.  There are 2 cursor planes and a border
 * plane.   Also, enable and mark cursor valid.
 */
		*(Jet_dac+0x208) = 0x070707;
 		*(SCR_cursor(scr)) = *(SCR_cursor(scr)) | (Unsgn32) 0x10;
	    }
	    else {

/*
 * set dac address to overlay color 0 register address
 */
	      DAC_ST(dac, dac_ADDR, 0);
/*
 * clear overlay color 0
 */
	      DAC_ST(dac, dac_OVERLAY, 0);
	      DAC_ST(dac, dac_OVERLAY, 0);
	      DAC_ST(dac, dac_OVERLAY, 0);
/*
 * load new cursor background color into overlay color 1
 */   
	      DAC_ST(dac, dac_OVERLAY, curs->curs_color_bkgd.c_rgb.r);
	      DAC_ST(dac, dac_OVERLAY, curs->curs_color_bkgd.c_rgb.g);
	      DAC_ST(dac, dac_OVERLAY, curs->curs_color_bkgd.c_rgb.b);

/*
 * clear overlay color 2
 * It is absolutely necessary to clear overlay color 2 to 0 since this color
 * may be used for zero setup video blanking control on future Lego versions.
 */
	      DAC_ST(dac, dac_OVERLAY, 0);
	      DAC_ST(dac, dac_OVERLAY, 0);
	      DAC_ST(dac, dac_OVERLAY, 0);
/*
 * load new cursor foreground color into overlay color 3
 */   
	      DAC_ST(dac, dac_OVERLAY, curs->curs_color_frgd.c_rgb.r);
	      DAC_ST(dac, dac_OVERLAY, curs->curs_color_frgd.c_rgb.g);
	      DAC_ST(dac, dac_OVERLAY, curs->curs_color_frgd.c_rgb.b);

/*
 * set address of dac to command register
 * read current dac command register value
 */
	      DAC_ST(dac, dac_ADDR, 6);
	      dac_cmd = DAC_RD(dac, dac_REGISTER);
	      dac_cmd |= 3;			/* enable overlay planes */
	      DAC_ST(dac, dac_REGISTER, dac_cmd); /* load new dac command */
	     }
}


/****
 *
 * Display_Cursor(curs)
 * This function prepares the cursor for rendering, if necessary, 
 * and displays the cursor at CURS_ORG.
 * 
 ****/
static void
display_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
/*    --uses--			 */
extern	Unsgn8	sh_cursor_is_visible;
extern	SHAPE	sh_shape_curs_temp;
extern	CONTEXT	sh_curs_ctx;
extern	Unsgn32	sh_FB_ROP_TRANS[];
FAST	Sgn32	x, y, scanlines, i, raster_mask;
	POINT_B2D p;
	FBATTR	save_attrs;
	CONTEXT	save_ctx;
	Unsgn8	ras_cursor_overlap;
FAST	THC_PTR	thc;
FAST	Unsgn32	*data_ptr;
FAST	SHAPE	shape, cshape;
	RASTER	srcras, dstras;
	SCREEN	scr = curs->CURS_RASTER->ras_screen;	


	save_attrs = *FB_attrs;		/* save rendering attrs */
	save_ctx = FB_ctx;
/*
 * if cursor needs prepared, do it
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
	   if (!Shape_Raster(curs->CURS_IMAGE_RASTER)) return;
	   FB_fill_style = CTX_FILL_OPAQUE_STIPPLED;
	   FB_fill_raster = curs->CURS_MASK_RASTER;
	   FB_fill_origin.x = 0;
	   FB_fill_origin.y = 0;
	   FB_rop = CTX_ROP_AND;
	   FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	   FB_col = 1;
	   FB_bcol = 0;
	   FB_rnd_shape = ((RND_FUNC **)
	       Get_Screen(curs->CURS_IMAGE_RASTER->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT)| FB_disp];
	   RenderShape(curs->CURS_IMAGE_RASTER, FB_attrs,
		       &(curs->CURS_IMAGE_RASTER->RAS_CLIP_AREA));
/*
 * copy mask raster so it can be trashed
 */
	   FB_rop = CTX_ROP_DRAW;
	   FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	   RenderShape(sh_curs_mask_ras, FB_attrs,
		       &(sh_curs_mask_ras->RAS_CLIP_AREA));
/*
 * use image raster to remove image bits in mask raster
 * (slow updates look better if this is done)
 */
	   FB_fill_raster = curs->CURS_IMAGE_RASTER;
	   FB_rop = CTX_ROP_ERASE;
	   FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	   RenderShape(sh_curs_mask_ras, FB_attrs,
		       &(sh_curs_mask_ras->RAS_CLIP_AREA));
/*
 * initialize window grabber rasters
 */ 	   
	   FB_fill_style = CTX_FILL_SOLID;
	   FB_rop = CTX_ROP_DRAW;
	   FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	   FB_col = 0;
	   FB_rnd_shape = ((RND_FUNC **) 
		Get_Screen(cg6_wg_image_ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape] [FB_disp];
	   RenderShape(cg6_wg_image_ras, FB_attrs,
		&(cg6_wg_image_ras->RAS_CLIP_AREA));
	   RenderShape(cg6_wg_mask_ras, FB_attrs,
		&(cg6_wg_mask_ras->RAS_CLIP_AREA));
	   FB_fill_style = CTX_FILL_OPAQUE_STIPPLED;
	   FB_fill_raster = curs->CURS_IMAGE_RASTER;
	   FB_fill_origin.x = -fracti(curs->CURS_HOT_SPOT.x -
				(curs->CURS_HOT_SPOT.x & 0x1F));
	   FB_fill_origin.y = -fracti(curs->CURS_HOT_SPOT.y -
				(curs->CURS_HOT_SPOT.y & 0x1F));
	   FB_col = 1;
	   FB_bcol = 0;
	   FB_rnd_shape = ((RND_FUNC **) 
		Get_Screen(cg6_wg_image_ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
	   x = curs->CURS_IMAGE_RASTER->RAS_DIM.x;
	   if (x > 32) x = 32;
	   cg6_wg_image_ras->ras_clip_shape.SHAPE_XMAX = x;
	   y = curs->CURS_IMAGE_RASTER->RAS_DIM.y;
	   if (y > 32) y = 32;
	   cg6_wg_image_ras->ras_clip_shape.SHAPE_YMAX = y;
	   RenderShape(cg6_wg_image_ras, FB_attrs,
		&(cg6_wg_image_ras->ras_clip_shape));
	   FB_fill_raster = curs->CURS_MASK_RASTER;
	   x = curs->CURS_MASK_RASTER->RAS_DIM.x;
	   if (x > 32) x = 32;
	   cg6_wg_mask_ras->ras_clip_shape.SHAPE_XMAX = x;
	   y = curs->CURS_MASK_RASTER->RAS_DIM.y;
	   if (y > 32) y = 32;
	   cg6_wg_mask_ras->ras_clip_shape.SHAPE_YMAX = y;
	   RenderShape(cg6_wg_mask_ras, FB_attrs,
		&(cg6_wg_mask_ras->ras_clip_shape));
	  }

	if (curs->curs_method == CURS_GENERIC)
	  {
	   Remove_Cursor(curs);
	   FBC_WAIT_WHILE_BUSY(SCR_FBC(curs->CURS_RASTER->ras_screen));
/*
 * if cursor needs prepared, do it
 */
	   if (curs->curs_method == CURS_GENERIC) /* may be FORCED_HARDWARE */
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
	       x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
	       y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
	       Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
	       shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
	       cshape = &( curs->curs_clip_shape);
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
	       Translate_Shape(&(curs->CURS_MASK_RASTER->RAS_CLIP_AREA),-x, -y);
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
	       srcras = Get_Context(sh_curs_ctx, CTX_RASTER);
	       dstras = curs->curs_backing_raster;
	       if (dstras->ras_clip_area_set &&
			!Get_Shape(&(dstras->RAS_CLIP_AREA), SHAPE_EMPTY))
	         {
		    FB_col = APPLY_CMAP_8(dstras->RAS_CMAP,
				    &(sh_curs_ctx->CTX_COLOR));
		    FB_bcol = APPLY_CMAP_8(dstras->RAS_CMAP,
				    &(sh_curs_ctx->CTX_BACK_COLOR));
		    FB_rop = sh_curs_ctx->CTX_ROP;
		    FB_plane_enable = 255;
		    FB_disp = sh_curs_ctx->ctx_draw_disp & FB_ROP_FIELD;
		    x = sh_curs_ctx->CTX_RASTER_PEN.x +
			  fracti(srcras->RAS_ORG.x);
		    y = sh_curs_ctx->CTX_RASTER_PEN.y +
			  fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen space).
 * This is just the bounding box of the raster (not the clip path).
 */
		    FB_pen.x = x = fracti(dstras->RAS_ORG.x) - x;
		    FB_pen.y = y = fracti(dstras->RAS_ORG.y) - y;
		    x = floorfr(x);
		    y = floorfr(y);
		    Translate_Shape(&(srcras->RAS_CLIP_AREA), x, y);
		    Bound_Shape(sh_shape_curs_temp,
			    srcras->RAS_CLIP_AREA.SHAPE_XMIN,
			    srcras->RAS_CLIP_AREA.SHAPE_YMIN,
			    srcras->RAS_CLIP_AREA.SHAPE_XMAX,
			    srcras->RAS_CLIP_AREA.SHAPE_YMAX);
		    shape = &(dstras->RAS_CLIP_AREA);
		    if (sh_shape_curs_temp->SHAPE_XMIN < shape->SHAPE_XMIN)
			sh_shape_curs_temp->SHAPE_XMIN = shape->SHAPE_XMIN;
		    if (sh_shape_curs_temp->SHAPE_YMIN < shape->SHAPE_YMIN)
			sh_shape_curs_temp->SHAPE_YMIN = shape->SHAPE_YMIN;
		    if (sh_shape_curs_temp->SHAPE_XMAX > shape->SHAPE_XMAX)
			sh_shape_curs_temp->SHAPE_XMAX = shape->SHAPE_XMAX;
		    if (sh_shape_curs_temp->SHAPE_YMAX > shape->SHAPE_YMAX)
			sh_shape_curs_temp->SHAPE_YMAX = shape->SHAPE_YMAX;
		    Translate_Shape(&(srcras->RAS_CLIP_AREA), -x, -y);
		    if ((sh_shape_curs_temp->SHAPE_XMIN <
			    sh_shape_curs_temp->SHAPE_XMAX)
			&& (sh_shape_curs_temp->SHAPE_YMIN <
			    sh_shape_curs_temp->SHAPE_YMAX))
			  {
			    sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
			    FB_rnd_copy = *((RND_FUNC *)
				Get_Screen(dstras->ras_screen,
				    SCR_COPY_FUN)) [FB_disp];
			    RenderCopy(dstras, FB_attrs,
					sh_shape_curs_temp, srcras, &FB_pen);
			  }
			else sh_shape_curs_temp->SHAPE_SIZE = 0;
	         }
	       curs->curs_backing_is_valid = ~0;/* mark backing raster valid */
	       FB_fill_style = CTX_FILL_STIPPLED;
	       FB_fill_raster = sh_curs_mask_ras;
	       FB_fill_origin.x = fracti(curs->CURS_ORG.x);
	       FB_fill_origin.y = fracti(curs->CURS_ORG.y);
	       FB_plane_enable = ~0;
	       FB_bcol = 0;
	       FB_rop = CTX_ROP_DRAW;
	       FB_disp = 0;
	       FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(curs->CURS_RASTER->ras_screen, SCR_FILL_FUN))
		    [FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		    [CTX_FILL_STIPPLED];
               assert(Color_Type(&curs->curs_color_bkgd) == COL_INDEX);
	       FB_col = Get_Col_Index(&curs->curs_color_bkgd);
	       RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	       FB_fill_raster = curs->CURS_IMAGE_RASTER;
               assert(Color_Type(&curs->curs_color_frgd) == COL_INDEX);
	       FB_col = Get_Col_Index(&curs->curs_color_frgd);
	       RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	       FB_ctx = save_ctx;
	       *FB_attrs = save_attrs;	    /* restore rendering attrs */
/*
 * restore raster overlap status
 */
	       curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
	       FBC_WAIT_WHILE_BUSY(SCR_FBC(curs->CURS_RASTER->ras_screen));
	    }  
	  }
	else	/* CURS_HARDWARE || CURS_FORCED_HARDWARE */
	  {
	  thc = SCR_THC(scr);
/*
 * update cursor position registers if there isn't an external agent,
 * like SunWindows, doing so.  If SunWindows is updating the cursor,
 * then we need to register where the hot spot is with it.
 * Do this before adjusting image because the semantics of display_cursor
 * are overloaded with change image AND position.
 */
	  if (!Get_Screen(curs->CURS_RASTER->ras_screen, SCR_EXTERN_CURSOR)) {
	      i = (curs->CURS_ORG.x << 16) | (curs->CURS_ORG.y & 65535);
	      THC_ST(thc, thc_ADDRESS, i);
	      }
/*
 * If we can't get the external cursor image updating lock (if applicable),
 * then we don't want to touch the hardware.
 */
	  if (ok_to_touch_hw(curs)) {
/*
 * if cursor needs prepared, do it
 */
	     if (!curs->curs_is_valid) {
	      if (curs->curs_method == CURS_FORCED_HARDWARE)
		{
		  data_ptr = (Unsgn32 *) cg6_wg_image_ras->RAS_DATA;
		  for (i = 0; i < 32; i++)
		     THC_ST(thc, thc_CURSORB[i], *data_ptr++);
		  data_ptr = (Unsgn32 *) cg6_wg_mask_ras->RAS_DATA;
		  for (i = 0; i < 32; i++)
		     THC_ST(thc, thc_CURSORA[i], *data_ptr++);
		}
	      else
		{
		  raster_mask =
		    31 - (curs->CURS_MASK_RASTER->RAS_DIM.x - 1);
		  raster_mask = -(1 << raster_mask);      		
		  data_ptr = (Unsgn32 *) curs->CURS_IMAGE_RASTER->RAS_DATA;
		  scanlines = curs->CURS_IMAGE_RASTER->RAS_DIM.y;
		  for (i = 0; i < scanlines; i++)
		     THC_ST(thc, thc_CURSORB[i], (*data_ptr++ & raster_mask));
		  while (i < 32)
		    {
		     THC_ST(thc, thc_CURSORB[i], 0);
		     i++;
		    }
		  data_ptr = (Unsgn32 *) curs->CURS_MASK_RASTER->RAS_DATA;
		  scanlines = curs->CURS_MASK_RASTER->RAS_DIM.y;
		  for (i = 0; i < scanlines; i++)
		     THC_ST(thc, thc_CURSORA[i], (*data_ptr++ & raster_mask));
		  while (i < 32)
		    {
		     THC_ST(thc, thc_CURSORA[i], 0);
		     i++;
		    }
		}
/*
 * If SunWindows is updating the cursor, then we need to register where
 * the hot spot is with it.
 */
	      if (Get_Screen(curs->CURS_RASTER->ras_screen, SCR_EXTERN_CURSOR))
		adjust_extern_hot_spot(curs);

	      cg6_cursor_dac_update(curs);
	      curs->curs_is_valid = ~0;	/* mark cursor valid */
	     }
	   Set_Raster(curs->CURS_RASTER, RAS_EXTCUR_IMAGE_LOCK,
		      RAS_EXTCUR_IMAGE_UNLOCKED);
	  }
	  }
	curs->curs_prev_org = curs->CURS_ORG;	/* save cursor position */
	sh_cursor_is_visible = ~0;		/* mark cursor as visible */
	if ((curs->curs_method == CURS_FORCED_HARDWARE) &&
	    (!wg_raster_exists) &&
	    (!Get_Screen(curs->CURS_RASTER->ras_screen, SCR_DB_RAS_COUNT)))
	        Remove_Cursor(curs);
}

/****
 *
 * UpdateColors_Cursor(curs)
 * This function recalculates and sets the device representation of the 
 * cursor colors based on the current 24-bit foreground and background 
 * colors.
 *
 * The action taken for CG6 depends on the cursor method currently 
 * being used.  
 * 
 * If the method is CURS_GENERIC (software cursor), the cursor uses indexed 
 * colors so the MEM8 UpdateColors_Cursor() must be used to calculate the indices 
 * based on the current values in the cursor raster colormap.  In this case, the 
 * device-specific cursor color values will be indexed colors (COL_INDEX).
 *
 * In this case, CURS_UPDATE_IMAGE is returned if the device-dependent color 
 * representation has changed and the screen image needs to be manually redrawn 
 * in order for this change to be visible.  If the device-dependent color
 * representation hasn't changed, CURS_NO_UPDATE_IMAGE is returned.  
 *
 * If the method is CURS_HARDWARE or CURS_FORCED_HARDWARE (hardware cursor), the 
 * cursor uses direct colors, so all we need to do is copy the colors from 
 * the public attributes to the private.  In this case, the  device-specific 
 * cursor color values will be direct colors (COL_RGB).  
 *
 * In the hardware cursor case, the new device-dependent color values are
 * loaded directly into the hardware.  Because of this, CURS_NO_UPDATE_IMAGE 
 * is returned, because the new colors will become visible without redrawing
 * the cursor.
 *
 * This function must be called whenever the foreground or background
 * colors change OR when the cursor method is switched.
 ****/
static int
updatecolors_cursor(curs)
/*    --needs--			 */
    FAST CURSER curs;
{
    switch (curs->curs_method) {

    case CURS_GENERIC:
        return (int)Call_Class(SCR_DEV_MEM8, CLASS_CURS, 
				CURS_OP_UpdateColors)(curs);

    case CURS_HARDWARE:
    case CURS_FORCED_HARDWARE:
	curs->curs_color_frgd = curs->CURS_COLOR;
	curs->curs_color_bkgd = curs->CURS_BACK_COLOR;

        /* update the hardware cursor registers */
        cg6_cursor_dac_update(curs);

	return CURS_NO_UPDATE_IMAGE;

    case CURS_OVERLAY:
    default:
        /* Should never happen */
	assert(0);
    }

    /*NOTREACHED*/
}

/****
 *
 * Dispatch functions for CG6 CURSOR operations
 *
 ****/

CLASS_OPER sh_Ops_Cursor_cg6[] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
(CLASS_OPER)	install_cursor,
(CLASS_OPER)	remove_cursor,
(CLASS_OPER)	display_cursor,
(CLASS_OPER)	updatecolors_cursor,
		NULL,		/* extras */
		NULL,
};

#include <sys/types.h>
#include <sys/ioctl.h>
#ifdef SYSV
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#ifndef	FBIOSCURSOR
/*
 * Include part of 4.1.1 (PIE) fbio.h if not compiling in a PIE or greater
 * environment.
 */

/*
 * hardware cursor control
 */

struct fbcurpos {
	short x, y;
};

struct fbcursor {
	short set;		/* what to set */
#define	FB_CUR_SETCUR	0x01
#define	FB_CUR_SETPOS	0x02
#define	FB_CUR_SETHOT	0x04
#define	FB_CUR_SETCMAP	0x08
#define	FB_CUR_SETSHAPE	0x10
#define	FB_CUR_SETALL	0x1F
	short enable;		/* cursor on/off */
	struct fbcurpos pos;	/* cursor position */
	struct fbcurpos hot;	/* cursor hot spot */
	struct fbcmap cmap;	/* color map info */
	struct fbcurpos size;	/* cursor bit map size */
	caddr_t image;		/* cursor image bits */
	caddr_t mask;		/* cursor mask bits */
};

#ifdef SYSV
/* set/get cursor attributes/shape */
#define FBIOSCURSOR	_IOW('F', 24, struct fbcursor)
#define FBIOGCURSOR	_IOWR('F', 25, struct fbcursor)

/* set/get cursor position */
#define	FBIOSCURPOS	_IOW('F', 26, struct fbcurpos)
#define	FBIOGCURPOS	_IOW('F', 27, struct fbcurpos)

/* get max cursor size */
#define	FBIOGCURMAX	_IOR('F', 28, struct fbcurpos)

#else

/* set/get cursor attributes/shape */
#define FBIOSCURSOR	_IOW(F, 24, struct fbcursor)
#define FBIOGCURSOR	_IOWR(F, 25, struct fbcursor)

/* set/get cursor position */
#define	FBIOSCURPOS	_IOW(F, 26, struct fbcurpos)
#define	FBIOGCURPOS	_IOW(F, 27, struct fbcurpos)

/* get max cursor size */
#define	FBIOGCURMAX	_IOR(F, 28, struct fbcurpos)
#endif /* SYSV */

#endif	!FBIOSCURSOR
/*
 * Since SunWindows is updating the cursor,
 * we need to register where the hot spot is with it.
 */
static	void
adjust_extern_hot_spot(curs)
	CURSER	curs;
{
	struct fbcursor fbc;

	memset((char *)&fbc, 0, sizeof(fbc));
	fbc.set = FB_CUR_SETHOT | FB_CUR_SETCUR;
	fbc.enable = 1;
	fbc.hot.x = curs->CURS_HOT_SPOT.x;
	fbc.hot.y = curs->CURS_HOT_SPOT.y;
	if (ioctl(Get_Screen(curs->CURS_RASTER->ras_screen, SCR_DEV_FD),
	    FBIOSCURSOR, &fbc))
		perror("FBIOSCURSOR");
}


#else	/* SH_NO_CURSOR */

CLASS_OPER sh_Ops_Cursor_cg6[] = {
		NULL,		/* destroy */
		NULL,		/* init */
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* install_cursor */
		NULL,		/* remove_cursor */
		NULL,		/* display_cursor */
		NULL,		/* extras */
		NULL,
		NULL,
};

#endif	/* SH_NO_CURSOR */

