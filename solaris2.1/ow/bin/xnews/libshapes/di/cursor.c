#ident "@(#)cursor.c	23.22 92/01/27 LIBSHAPES_DI SMI"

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

/****
 *
 * >>>>>>>>>>>>>>>>>>     WARNING!! WARNING!! 	  <<<<<<<<<<<<<<<<<
 * >>>>>>>>>>>>>>>>>>     WARNING!! WARNING!!     <<<<<<<<<<<<<<<<<
 *
 * 
 * This file contains functions, Remove_Cursor() and Display_Cursor(), which 
 * are sometimes driven by interrupt routines in X11/NeWS and therefore can
 * be executed asynchronously with respect to the rest of the server process.
 * IT IS EXTREMELY IMPORTANT THAT NO CODE BE ADDED OR MODIFIED IN THIS FILE
 * WHICH COULD CAUSE REENTRANCY IN CODE WHICH HAS NOT BEEN WRITTEN TO
 * SUPPORT REENTRANCY.  FOR EXAMPLE, NOTHING SHOULD BE EXECUTED OR CALLED
 * WHICH MAY DIRECTLY OR INDIRECTLY CALL malloc(), OR ANY OTHER
 * NON-REENTRANT SYSTEM LEVEL ROUTINE.
 *
 *****/


#include "di/shapes.h"
#include "sh_SHAPE.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "sh_win_grab.h"
#include <math.h>

#ifndef	SH_NO_CURSOR

	RASTER	sh_curs_mask_ras = NULL;
static	RASTER	sh_curs_grabber_ras = NULL;

#endif	/* SH_NO_CURSOR */

#ifdef NEWSHAPE
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(x) ((int)(x))
#endif
extern	CURSER	sh_cursor;

/* Forward references */
static void validate_cursor_grabber_ras();
static void copy_to_cursor_grabber();


/****
 *
 * Create_Cursor()
 * Temp_Cursor()
 * Create a CURSOR object. These are macro calls to Create_Obj/Temp_Obj.
 *
 * Init_Obj(curs)
 * Initialize a CURSOR. Init_Obj always calls the generic
 * CURSOR initialization routine in this module - init_cursor.
 *
 * returns:
 *   CURSOR object (successful creation/initialization
 *   NULL on error
 *
 ****/
static CURSER
init_cursor(curs)
/*    --needs--		 */
FAST	CURSER	curs;	/* cursor object to initialize */
{
	memset(curs, 0, Get_Class(Get_Obj(curs, OBJ_CLASS), CLASS_SIZE));
        Static_Shape(&(curs->curs_clip_shape), SHAPE_FIXSIZE, 0);
	return (curs);
}

/****
 *
 * Destroy_Cursor(curs)
 * Destroy cursor and all storage associated with it.
 *
 ****/
static void
destroy_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;		/* cursor to destroy */
{
/*    --uses--			 */

	Lock_Cursor;
 	if (sh_cursor == curs) sh_cursor = NULL;
	Destroy_Obj(curs->CURS_RASTER);
	Destroy_Obj(curs->CURS_IMAGE_RASTER);
	Destroy_Obj(curs->CURS_MASK_RASTER);
	Destroy_Obj(curs->curs_backing_raster);
        Destroy_Shape_Data( &(curs->curs_clip_shape));
	curs->CURS_GRAB_PAGE = NULL;
	Unlock_Cursor;
}

#ifndef	SH_NO_CURSOR


/****
 *
 * Get_Cursor(curs, attr)
 * Get cursor attribute.
 *
 * Set_Cursor(curs, attr, val)
 *
 * Cursor Attributes are:
 *   CURS_RASTER	screen raster associated with cursor
 *   CURS_COLORS	foreground and background colors
 *   CURS_ORG		cursor position on screen raster
 *   CURS_HOT_SPOT	cursor hot spot
 *   CURS_IMAGE_RASTER	raster containing cursor image
 *   CURS_MASK_RASTER	raster containing cursor 2D clip mask
 *   CURS_NEEDS_CUES	(read only) set if cursor needs raster overlap cues
 *   CURS_GRAB_PAGE	pointer to cursor grabber page for fb (if needed)
 *
 ****/
static int
get_cursor(curs, attr)
/*    --needs--			 */
FAST	CURSER	curs;
	CURS_attr attr;
{
/*    --uses--			 */
	switch (attr)
	  {
	   case CURS_RASTER: return ((int) curs->CURS_RASTER);
	   case CURS_ORG: return ((int) &(curs->CURS_ORG));
	   case CURS_HOT_SPOT: return ((int) &(curs->CURS_HOT_SPOT));
	   case CURS_IMAGE_RASTER: return ((int) curs->CURS_IMAGE_RASTER);
	   case CURS_MASK_RASTER: return ((int) curs->CURS_MASK_RASTER);
	   case CURS_NEEDS_CUES: return ((int) curs->CURS_NEEDS_CUES);
	   case CURS_GRAB_PAGE: return ((int) curs->CURS_GRAB_PAGE);

	   case CURS_COLORS: {
		static COLOR colors[2];

		colors[0] = curs->CURS_COLOR;
		colors[1] = curs->CURS_BACK_COLOR;

		return (int)colors;
           }
		
	   default:
	   Error_Internal(SH_CURS_ATTR,
			"Get_Cursor: Illegal cursor attribute.");
	   return (NULL);
	  }
}

static void
set_cursor(curs, attr, val)
/*    --needs--			 */
FAST	CURSER	curs;
	CURS_attr attr;
FAST	int	val;
{
/*    --uses--			 */
extern	CURSER	sh_cursor;
extern	Unsgn8	sh_cursor_is_visible;

	switch (attr)
       {
/*
 * CURS_RASTER
 * Set cursor raster
 */
	case CURS_RASTER:
	Lock_Cursor;
	if (val && (((RASTER) val)->RAS_TYPE != RAS_SCREEN))
	  {
	   Error_Internal(SH_CURS_RASTER,
			  "Set_Cursor: Cursor raster is not a screen raster.");
	   Unlock_Cursor;
	   return;
	  }
	Remove_Cursor(curs);		/* restore backing image */
	curs->curs_backing_is_valid = 0; /* mark backing invalid */
	Assign_Obj(&(curs->CURS_RASTER), (RASTER) val);
	if (curs->CURS_RASTER)
	  {
/*
 * select new cursor operators
 */
	   Set_Obj(curs, OBJ_CLASS_TYPE,
		   Get_Obj(curs->CURS_RASTER, OBJ_CLASS_TYPE));
/*
 * initialize cursor for use with new screen raster
 */
	   if (!Install_Cursor(curs))
	     {
		Unlock_Cursor;
		return;
	     }
	  }
/*
 * let Shapes know which cursor is active
 */
	if (curs->CURS_RASTER) sh_cursor = curs;
	curs->curs_is_valid = 0;	/* mark cursor as invalid */
	Unlock_Cursor;
	break;

/*
 * CURS_COLORS
 * Set both cursor foreground and background colors at the same time
 * and update the screen image of the cursor to correspond to the
 * best approximation of these colors.
 */
	case CURS_COLORS: {
	    COLOR *colors = (COLOR *) val;

	    curs->CURS_COLOR      = colors[0];
	    curs->CURS_BACK_COLOR = colors[1];

            if (UpdateColors_Cursor(curs) == CURS_UPDATE_IMAGE) {

	        /* 
	        ** force cursor to be reloaded if device representation changed.  
	        ** this will update the colors of the cursor screen image.
                */
                if (sh_cursor_is_visible && curs->curs_is_valid) {
	            Lock_Cursor;
	            curs->curs_is_valid = 0;
	            Display_Cursor(curs);
	            Unlock_Cursor;
                } else 
	            curs->curs_is_valid = 0;
	    }
	    break;
        }

/*
 * CURS_ORG
 * Set cursor position
 */
	case CURS_ORG:
	if (!sh_cursor_lock)
	  {
	    Lock_Cursor;
	    curs->CURS_ORG.x = ((COORD_2D *) val)->x;
	    curs->CURS_ORG.y = ((COORD_2D *) val)->y;
	    if ((!sh_cursor_is_visible)
	        || (curs->curs_prev_org.x != curs->CURS_ORG.x)
	        || (curs->curs_prev_org.y != curs->CURS_ORG.y))
		    Display_Cursor(curs);
	    else if (sh_err_no == 0) sh_err_no = SH_CURS_UPDATE_REJECTED;
	    Unlock_Cursor;
	  }
	else if (sh_err_no == 0) sh_err_no = SH_CURS_UPDATE_REJECTED;
	break;

/*
 * CURS_UPDATE
 * Update cursor position (for interrupt driven cursor updates)
 */
	case CURS_UPDATE:
	if ((sh_cursor_lock) || (!sh_cursor_is_visible)
	  || (!curs->curs_is_valid) || (curs->CURS_GRAB_PAGE))
					/* Note: Don't do interrupt cursor
					 * tracking when cursor grabber is
					 * active, until we guarantee
					 * reentrancy of wg_lock/unlock macros
					 * and sh_wg_lockall/unlockall and
					 * sh_curg_lockall/unlockall routines
					 */
	  {
	    if (sh_err_no == 0) sh_err_no = SH_CURS_UPDATE_REJECTED;
	  }
	else
	  {
	    Lock_Cursor;
	    curs->CURS_ORG.x = ((COORD_2D *) val)->x;
	    curs->CURS_ORG.y = ((COORD_2D *) val)->y;
	    if ((curs->curs_prev_org.x != curs->CURS_ORG.x)
	        || (curs->curs_prev_org.y != curs->CURS_ORG.y))
		    Display_Cursor(curs);
	    else if (sh_err_no == 0) sh_err_no = SH_CURS_UPDATE_REJECTED;
	    Unlock_Cursor;
	  }
	break;

/*
 * CURS_HOT_SPOT
 * Set cursor hot spot
 */
	case CURS_HOT_SPOT:
	curs->CURS_HOT_SPOT.x = ((COORD_2D *) val)->x;
	curs->CURS_HOT_SPOT.y = ((COORD_2D *) val)->y;
	break;

/*
 * CURS_IMAGE_RASTER
 * Set cursor image raster
 */
	case CURS_IMAGE_RASTER:
	Lock_Cursor;
	if (((RASTER) val)->ras_depth_index != RAS_DEPTH_1)
	  {
	   Error_Internal(SH_CURS_IMAGE_RASTER,
		    "Set_Cursor: Image Raster pixel depth not equal to 1.");
	   Unlock_Cursor;
	   return;
	  }
/*
 * invalidate cursor image
 */
	curs->curs_is_valid = 0;
	Assign_Obj(&(curs->CURS_IMAGE_RASTER), (RASTER) val);
/*
 * generate a bounding box clip shape
 */
	if ( !(Shape_Raster(curs->CURS_IMAGE_RASTER)))
	  {
	    Unlock_Cursor;
	    return;
	  }
	Remove_Cursor(curs);
/*
 * if we have a mask raster, go initialize backing store
 */
	if (curs->CURS_MASK_RASTER && !Install_Cursor(curs))
	  {
	    Unlock_Cursor;
	    return;
	  }
	Unlock_Cursor;
	break;

/*
 * CURS_MASK_RASTER
 * Set cursor mask raster
 */
	case CURS_MASK_RASTER:
	Lock_Cursor;
	if (((RASTER)val)->ras_depth_index != RAS_DEPTH_1)
	  {
	   Error_Internal(SH_CURS_MASK_RASTER,
		    "Set_Cursor: Mask Raster pixel depth not equal to 1.");
	   Unlock_Cursor;
	   return;
	  }
/*
 * invalidate cursor image
 */
	curs->curs_is_valid = 0;
	Assign_Obj(&(curs->CURS_MASK_RASTER), (RASTER) val);
/*
 * generate a bounding box clip shape
 */
	if (!Shape_Raster(curs->CURS_MASK_RASTER))
	  {
	    Unlock_Cursor;
	    return;
	  }
	Remove_Cursor(curs);
/*
 * if we have an image raster, go initialize backing store
 */
	if (curs->CURS_IMAGE_RASTER && !Install_Cursor(curs))
	  {
	    Unlock_Cursor;
	    return;
	  }
	Unlock_Cursor;
	break;

/* CURS_GRAB_PAGE - if it is DGA, this is a pointer to a
 * shared cursor grabber page for the current framebuffer
 * set from init routines and dd/winGrab.c
 */
	case CURS_GRAB_PAGE:
	    Lock_Cursor;
	    if ((curs->CURS_RASTER) && (sh_cursor == curs)) {
		Remove_Cursor(curs);
		curs->CURS_GRAB_PAGE = (int * )val;
		if (val)
		    validate_cursor_grabber_ras(curs);
		Display_Cursor(curs);
		}
	    else {
		curs->CURS_GRAB_PAGE = (int * )val;
		}
	    Unlock_Cursor;
	    return;

	default:
	Error_Internal(SH_CURS_ATTR,
		       "Set_Cursor: Illegal cursor attribute.");
	}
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
FAST	Sgn32	x, y;
CURGINFO    *new_curginfo = NULL;	/* cursor grabber page info struct */

/*
 * wait until cursor is associated with a screen raster
 */
	if (!curs->CURS_RASTER) return (NULL);
/*
 * memory like screen rasters always need cues to remove cursor
 */
	curs->CURS_NEEDS_CUES = ~0;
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
 * if backing store exists determine if needs reallocated or resized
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
	if (!curs->curs_backing_raster)
	  {	
	   if (!(curs->curs_backing_raster =
		    Create_Raster(RAS_MEMORY, NULL)))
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
 * create cursor grabber raster if necessary
 */
	if (!sh_curs_grabber_ras)
	  {	
	   if (!(sh_curs_grabber_ras =
		    Create_Raster(RAS_MEMORY, RAS_PRIVATEDATA)))
	     {
	      Error_Internal(SH_CURS_INIT_BACK_RAS,
			     "Set_Cursor: Can't create grabber raster.");
	      curs->CURS_RASTER = NULL;
	      return (NULL);	/* OOM OK */
	     }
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
	      return (NULL);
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
 * redimension backing raster if necessary
 */
        Coord_2D(&curs->curs_dim, x, y);
	if ((curs->curs_backing_raster->RAS_DIM.x != x) ||
	    (curs->curs_backing_raster->RAS_DIM.y != y))
           Set_Raster(curs->curs_backing_raster, RAS_DIM, &(curs->curs_dim));
	Shape_Raster(curs->curs_backing_raster);
	if ((sh_curs_mask_ras->RAS_DIM.x != x) ||
	    (sh_curs_mask_ras->RAS_DIM.y != y))
	   Set_Raster(sh_curs_mask_ras, RAS_DIM, &(curs->curs_dim));
	Shape_Raster(sh_curs_mask_ras);
	curs->curs_backing_is_valid = 0; /* mark backing raster invalid */
	Set_Context(sh_curs_ctx, CTX_RASTER, curs->CURS_RASTER);
	curs->curs_method = CURS_GENERIC;


	/* If the current screen has a cursor grabber, point to it
	 * in the cursor structure
	 */

	if (curs->CURS_RASTER) {
		new_curginfo = (CURGINFO *)
		    sh_curg_screen_search((curs->CURS_RASTER)->ras_screen);
		}

	if (new_curginfo) {
		curs->CURS_GRAB_PAGE = (int *)new_curginfo;
		validate_cursor_grabber_ras(curs);
		}
	else {
		curs->CURS_GRAB_PAGE = (int *)NULL;
		}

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
remove_cursor(curs)
/*    --needs--			 */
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
	POINT_2D p;
	FBATTR	save_attrs;
	CONTEXT save_ctx;
	CURGINFO *curginfo = NULL;

	if (!sh_cursor_is_visible ||
	    !curs->curs_backing_raster ||
	    !curs->curs_backing_is_valid ||
	    Get_Shape( &(curs->curs_clip_shape), SHAPE_EMPTY))
	   return;
/*
 * save raster overlap status
 */
	ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
/*
 * disable possible recursive infinite loop
 */
	curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;
	save_attrs = *FB_attrs;		/* save rendering attrs */
	save_ctx = FB_ctx;
	Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
		  Point_I2D(&p, curs->curs_prev_org.x, curs->curs_prev_org.y));
	dst_raster = sh_curs_ctx->CTX_RASTER;
	if ( (dst_raster->ras_clip_area_set)
	    && !Get_Shape( &(dst_raster->RAS_CLIP_AREA), SHAPE_EMPTY))
	  {
	    FB_disp = sh_curs_ctx->ctx_draw_disp&(FB_ROP_FIELD|FB_DRAW_PLANES);
	    FB_rop = sh_curs_ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) sh_curs_ctx->CTX_PLANE_ENABLE;
	    switch(dst_raster->ras_depth_index)
	      {
	        case RAS_DEPTH_1:
	   	FB_col = APPLY_CMAP_1(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = APPLY_CMAP_1(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_8:
	   	FB_col = APPLY_CMAP_8(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = APPLY_CMAP_8(dst_raster->RAS_CMAP,
			    	&(sh_curs_ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_32:
	   	FB_col = APPLY_CMAP_32(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = APPLY_CMAP_32(dst_raster->RAS_CMAP,
			    	&(sh_curs_ctx->CTX_BACK_COLOR));
		break;

		default:
	   	FB_col = Apply_Cmap(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = Apply_Cmap(dst_raster->RAS_CMAP,
				&(sh_curs_ctx->CTX_BACK_COLOR));
	      }
	    FB_ctx = sh_curs_ctx;
            FB_pen.x = sh_curs_ctx->CTX_RASTER_PEN.x + fracti(dst_raster->RAS_ORG.x);
            FB_pen.y = sh_curs_ctx->CTX_RASTER_PEN.y + fracti(dst_raster->RAS_ORG.y);
            x = floorfr(FB_pen.x); y = floorfr(FB_pen.y);
            FB_pen.x -= fracti(curs->curs_backing_raster->RAS_ORG.x);
            FB_pen.y -= fracti(curs->curs_backing_raster->RAS_ORG.y);
	    Bound_Shape(sh_shape_curs_temp, x, y,
		    (x + Get_Raster(curs->curs_backing_raster, RAS_WIDTH)),
		    (y + Get_Raster(curs->curs_backing_raster, RAS_HEIGHT)));

	    if (curs->CURS_GRAB_PAGE) {
		int w, h;

		/* backing size is limited to cursor grabber size */

		w = sh_shape_curs_temp->SHAPE_XMAX -
		    sh_shape_curs_temp->SHAPE_XMIN;
		h = sh_shape_curs_temp->SHAPE_YMAX -
		    sh_shape_curs_temp->SHAPE_YMIN;
		if (w > sh_curs_grabber_ras->RAS_DIM.x)
		    sh_shape_curs_temp->SHAPE_XMAX =
			sh_shape_curs_temp->SHAPE_XMIN +
			sh_curs_grabber_ras->RAS_DIM.x;
		if (h > sh_curs_grabber_ras->RAS_DIM.y)
		    sh_shape_curs_temp->SHAPE_YMAX =
			sh_shape_curs_temp->SHAPE_YMIN +
			sh_curs_grabber_ras->RAS_DIM.y;
		}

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
	    	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dst_raster->ras_screen, SCR_COPY_FUN))
			[FB_disp];

		    /* If no grab page, OR grabpage and cursor is up, then
		       take it down */
		    curginfo = (CURGINFO *)curs->CURS_GRAB_PAGE;
		    if (!curginfo)
			{
			RenderCopy(dst_raster, FB_attrs, sh_shape_curs_temp,
			    curs->curs_backing_raster, &FB_pen);
			}
		    else
			{
			/* lock all windows */
			sh_curg_lockall(curs->CURS_RASTER);
	
			if (curginfo->c_state_flag == CURSOR_UP)
			    {
			    RenderCopy(dst_raster, FB_attrs, sh_shape_curs_temp,
				curs->curs_backing_raster, &FB_pen);

			    /* Update the relevent info in the shared page */
			    curginfo->c_state_flag = CURSOR_DOWN;
			    curginfo->c_chng_cnt++;
			    sh_curg_bump_w_chng_cnt(curginfo);
			    }

			/* Release lock */
			sh_curg_unlockall(curs->CURS_RASTER);
			}
		  }
		else sh_shape_curs_temp->SHAPE_SIZE = 0;
	  }
	FB_ctx = save_ctx;
	*FB_attrs = save_attrs;		/* restore rendering attrs */
/*
 * restore raster overlap status
 */
	curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
	sh_cursor_is_visible = 0;	/* mark cursor as not visible */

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
FAST	Sgn32	x, y;
FAST	Unsgn8	ras_cursor_overlap;
	POINT_2D p;
	FBATTR	save_attrs;
	CONTEXT	save_ctx;
FAST	SHAPE	shape, cshape;
	RASTER	srcras, dstras;
	CURGINFO    *curginfo = NULL;

	Remove_Cursor(curs);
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
	   if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER)
	     {
	      Error_Internal(SH_CURS_RND_IMAGE,
	      "Render_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	      return;
	     }
/*
 * use mask raster to remove masked bits in image raster
 */
	   if (!Shape_Raster(curs->CURS_IMAGE_RASTER)) return;
	   FB_fill_style = (int) CTX_FILL_OPAQUE_STIPPLED;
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
		[((int) CTX_FILL_OPAQUE_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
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

	   curs->curs_is_valid = ~0;	/* mark cursor valid */
	  }


/*
 * screen raster may have changed shape (Sunview 1 may be active)
 */
	if (!Shape_Raster(curs->CURS_RASTER))
	  {
	   FB_ctx = save_ctx;
	   *FB_attrs = save_attrs;	    /* restore rendering attrs */
	   return;
	  }
	x = curs->CURS_ORG.x + curs->CURS_RASTER->RAS_ORG.x;
	y = curs->CURS_ORG.y + curs->CURS_RASTER->RAS_ORG.y;
	Translate_Shape( &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA), x, y);
	shape = &(curs->CURS_MASK_RASTER->RAS_CLIP_AREA);
	cshape = &(curs->curs_clip_shape);
	Bound_Shape(cshape, shape->SHAPE_XMIN, shape->SHAPE_YMIN,
		    shape->SHAPE_XMAX, shape->SHAPE_YMAX);

	if (curs->CURS_GRAB_PAGE) {
	    int w, h;

	    /* backing size is limited to cursor grabber size */

	    w = cshape->SHAPE_XMAX - cshape->SHAPE_XMIN;
	    h = cshape->SHAPE_YMAX - cshape->SHAPE_YMIN;
	    if (w > sh_curs_grabber_ras->RAS_DIM.x)
		cshape->SHAPE_XMAX = cshape->SHAPE_XMIN +
		    sh_curs_grabber_ras->RAS_DIM.x;
	    if (h > sh_curs_grabber_ras->RAS_DIM.y)
		cshape->SHAPE_YMAX = cshape->SHAPE_YMIN +
		    sh_curs_grabber_ras->RAS_DIM.y;
	    }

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
 * record raster overlap status
 */
	ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
/*
 * disable possible recursive infinite loop
 */
	curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;
	Set_Context(sh_curs_ctx, CTX_RASTER_PEN,
		    Point_I2D(&p, curs->CURS_ORG.x, curs->CURS_ORG.y));
/*
 * source raster may need prepared (CG2) so go do it
 */
	Dispatch_Raster(sh_curs_ctx->CTX_RASTER, 0, -1);


/*
 * lock cursor grabber if necessary
 */

	if (curs->CURS_GRAB_PAGE)
		sh_curg_lockall(curs->CURS_RASTER);


/*
 * save cursor raster in backing raster
 */

	srcras = Get_Context(sh_curs_ctx, CTX_RASTER);
	dstras = curs->curs_backing_raster;
	if (dstras->ras_clip_area_set &&
		!Get_Shape(&(dstras->RAS_CLIP_AREA), SHAPE_EMPTY))
	  {
	    switch(dstras->ras_depth_index)
	      {
	        case RAS_DEPTH_1:
	   	FB_col = APPLY_CMAP_1(dstras->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = APPLY_CMAP_1(dstras->RAS_CMAP,
				&(sh_curs_ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_8:
	   	FB_col = APPLY_CMAP_8(dstras->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = APPLY_CMAP_8(dstras->RAS_CMAP,
			    	&(sh_curs_ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_32:
	   	FB_col = APPLY_CMAP_32(dstras->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = APPLY_CMAP_32(dstras->RAS_CMAP,
			    	&(sh_curs_ctx->CTX_BACK_COLOR));
		break;

		default:
	   	FB_col = Apply_Cmap(dstras->RAS_CMAP,
				&(sh_curs_ctx->CTX_COLOR));
	   	FB_bcol = Apply_Cmap(dstras->RAS_CMAP,
				&(sh_curs_ctx->CTX_BACK_COLOR));
	      }
	    FB_rop = sh_curs_ctx->CTX_ROP;
	    FB_plane_enable = ~0;
	    FB_disp = sh_curs_ctx->ctx_draw_disp & FB_ROP_FIELD;
	    FB_pen.x = sh_curs_ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	    FB_pen.y = sh_curs_ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen space).
 * This is just the bounding box of the raster (not the clip path).
 */
            FB_pen.x = fracti(dstras->RAS_ORG.x) - FB_pen.x;
            FB_pen.y = fracti(dstras->RAS_ORG.y) - FB_pen.y;
	    x = floorfr(FB_pen.x);
	    y = floorfr(FB_pen.y);
	    Translate_Shape( &(srcras->RAS_CLIP_AREA), x, y);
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
	    Translate_Shape( &(srcras->RAS_CLIP_AREA), -x, -y);

	    if (curs->CURS_GRAB_PAGE) {
		int w, h;

		/* backing size is limited to cursor grabber size */

		w = sh_shape_curs_temp->SHAPE_XMAX -
		    sh_shape_curs_temp->SHAPE_XMIN;
		h = sh_shape_curs_temp->SHAPE_YMAX -
		    sh_shape_curs_temp->SHAPE_YMIN;
		if (w > sh_curs_grabber_ras->RAS_DIM.x)
		    sh_shape_curs_temp->SHAPE_XMAX =
			sh_shape_curs_temp->SHAPE_XMIN +
			sh_curs_grabber_ras->RAS_DIM.x;
		if (h > sh_curs_grabber_ras->RAS_DIM.y)
		    sh_shape_curs_temp->SHAPE_YMAX =
			sh_shape_curs_temp->SHAPE_YMIN +
			sh_curs_grabber_ras->RAS_DIM.y;
		}

	    if ((sh_shape_curs_temp->SHAPE_XMIN <
		    sh_shape_curs_temp->SHAPE_XMAX)
	   	&& (sh_shape_curs_temp->SHAPE_YMIN <
		    sh_shape_curs_temp->SHAPE_YMAX))
	    	  {
		    sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
	    	    FB_rnd_copy = *((RND_FUNC *) Get_Screen(dstras->ras_screen,
			    SCR_COPY_FUN)) [FB_disp];
	    	    RenderCopy(dstras, FB_attrs,
				sh_shape_curs_temp, srcras, &FB_pen);
		  }
	    else sh_shape_curs_temp->SHAPE_SIZE = 0;

	    /* Note: cursor grabber code below depends on the values of
	     * sh_shape_curs_temp and the variables x and y just computed
	     */
	  }

	curs->curs_backing_is_valid = ~0; /* mark backing raster valid */
	FB_fill_style = (int) CTX_FILL_STIPPLED;
	FB_fill_raster = sh_curs_mask_ras;
	FB_fill_origin.x = fracti(curs->CURS_ORG.x);
	FB_fill_origin.y = fracti(curs->CURS_ORG.y);
	FB_plane_enable = ~0;
	FB_bcol = 0;
	FB_rop = CTX_ROP_DRAW;
	FB_disp = 0;
	if (curs->CURS_RASTER->ras_depth_index == RAS_DEPTH_1)
	  {
	   if ((FB_col = Get_Col_Index(&curs->curs_color_bkgd)) == 0)
	     {
	      FB_rop = CTX_ROP_DRAW_INVERTED;
	      FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	     }
	   FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(curs->CURS_RASTER->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[((int) CTX_FILL_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
	   RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	   FB_fill_raster = curs->CURS_IMAGE_RASTER;
	   if ((FB_col = Get_Col_Index(&curs->curs_color_frgd)) == 0)
	     {
	      FB_rop = CTX_ROP_DRAW_INVERTED;
	      FB_disp = sh_FB_ROP_TRANS[(int)FB_rop] << FB_ROP_SHIFT;
	     }
	   else
	     {
	      FB_rop = CTX_ROP_DRAW;
	      FB_disp = 0;
	     }
	   RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	  }
	else
	  {
	   FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(curs->CURS_RASTER->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[((int) CTX_FILL_STIPPLED << FB_STYLE_SHIFT) | FB_disp];
	   FB_col = Get_Col_Index(&curs->curs_color_bkgd);
	   RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	   FB_fill_raster = curs->CURS_IMAGE_RASTER;
	   FB_col = Get_Col_Index(&curs->curs_color_frgd);
	   RenderShape(curs->CURS_RASTER, FB_attrs, cshape);
	  }
/*
 * restore raster overlap status
 */
	curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
	curs->curs_prev_org = curs->CURS_ORG; /* save cursor position */
	sh_cursor_is_visible = ~0;		/* mark cursor as in */

    /* Cursor grabber stuff */
    if (curs->CURS_GRAB_PAGE) {

	CURGINFO    *curginfo;
	int	    bx, by, w, h;


	/* Note: sh_shape_curs_temp must have been set above when backing
	 * raster was filled.  We depend on it for width and height info.
	 * Also, if min >= max for either x or y, SHAPE_SIZE must be 0
	 */
	if (sh_shape_curs_temp->SHAPE_SIZE == 0) {
	    w = h = 0;
	    }
	else {
	    bx = sh_shape_curs_temp->SHAPE_XMIN;
	    by = sh_shape_curs_temp->SHAPE_YMIN;
	    w = sh_shape_curs_temp->SHAPE_XMAX - sh_shape_curs_temp->SHAPE_XMIN;
	    h = sh_shape_curs_temp->SHAPE_YMAX - sh_shape_curs_temp->SHAPE_YMIN;
	    copy_to_cursor_grabber(curs, bx, by, w, h);
	    }

	curginfo = (CURGINFO *)curs->CURS_GRAB_PAGE;

	/* Update all the relevant material in the shared page */
	curginfo->c_state_flag = CURSOR_UP;
	curginfo->c_chng_cnt++;
	sh_curg_bump_w_chng_cnt(curginfo);
	curginfo->c_org.x = bx - x;
	curginfo->c_org.y = by - y;
	curginfo->c_hot_spot = curs->CURS_HOT_SPOT; /* meaningless to client */
	curginfo->c_saved_under.curg_dim.x = w;
	curginfo->c_saved_under.curg_dim.y = h;

	/* Release lock */
	sh_curg_unlockall(curs->CURS_RASTER);
    }

	FB_ctx = save_ctx;
	*FB_attrs = save_attrs;		/* restore rendering attrs */
}


static void
validate_cursor_grabber_ras(curs)
FAST	CURSER	curs;
{
extern	SCREEN	    sh_Scr_Virt[];
	CURGINFO    *curginfo;
	RASTER	    b_ras;
	int	    maxdim, memindex;

	curginfo = (CURGINFO *)curs->CURS_GRAB_PAGE;
	b_ras = curs->curs_backing_raster;

	if (b_ras == NULL)
		return;

	if (curginfo->c_saved_under.curg_depth == Get_Raster(b_ras, RAS_DEPTH))
		return;

	/* lock all windows */
	sh_curg_lockall(curs->CURS_RASTER);

	curginfo->c_saved_under.curg_depth = Get_Raster(b_ras, RAS_DEPTH);
	sh_curs_grabber_ras->RAS_DEPTH = Get_Raster(b_ras, RAS_DEPTH);

	switch (b_ras->ras_depth_index)
		{
				/* current implementation: make a square
				 * raster
				 */
		case RAS_DEPTH_1:
		sh_curs_grabber_ras->ras_depth_index = RAS_DEPTH_1;
		maxdim = ((int) sqrt((double) curginfo->c_smemsize * 8.0))
		    & (~31);
		curginfo->c_saved_under.curg_linebytes =
		sh_curs_grabber_ras->RAS_LINEBYTES = maxdim / 8;
		memindex = SCR_DEV_MEM1;
		break;

		case RAS_DEPTH_8:
		sh_curs_grabber_ras->ras_depth_index = RAS_DEPTH_8;
		maxdim = ((int) sqrt((double) curginfo->c_smemsize)) & (~3);
		curginfo->c_saved_under.curg_linebytes =
		sh_curs_grabber_ras->RAS_LINEBYTES = maxdim;
		memindex = SCR_DEV_MEM8;
		break;

		case RAS_DEPTH_32:
		sh_curs_grabber_ras->ras_depth_index = RAS_DEPTH_32;
		maxdim = ((int) sqrt((double) curginfo->c_smemsize / 4.0));
		curginfo->c_saved_under.curg_linebytes =
		sh_curs_grabber_ras->RAS_LINEBYTES = maxdim * 4;
		memindex = SCR_DEV_MEM32;
		break;
		}

	sh_curs_grabber_ras->RAS_DIM.x = maxdim;
	sh_curs_grabber_ras->RAS_DIM.y = maxdim;

	sh_curs_grabber_ras->RAS_DATA =
	    ((unsigned char *)curginfo->c_sptr)+sizeof(CURG_MPR);

	Assign_Obj(&(sh_curs_grabber_ras->ras_screen), sh_Scr_Virt[memindex]);

	/* Just to be safe, update the relevent info in the shared page */ 
	curginfo->c_state_flag = CURSOR_DOWN;
	curginfo->c_chng_cnt++;
	sh_curg_bump_w_chng_cnt(curginfo);

	/* Release lock */
	sh_curg_unlockall(curs->CURS_RASTER);

}


static void
copy_to_cursor_grabber(curs, x, y, w, h)
FAST    CURSER  curs;
	int	x, y, w, h;
{
	/* Assumes cursor grabber already locked */

extern	SHAPE	sh_shape_curs_temp1;
	POINT_2D    copy_org;
	SHAPE	    copy_shape;
	RASTER	    b_ras;


	FB_disp = 0;
	FB_rop = CTX_ROP_DRAW;
	FB_col = 1;
	FB_bcol = 0;
	FB_plane_enable = ~0;
	FB_ctx = NULL;

	copy_org.x = -fracti(x);
	copy_org.y = -fracti(y);
	copy_shape = sh_shape_curs_temp1;
	Bound_Shape(copy_shape, 0, 0, w, h);

	b_ras = curs->curs_backing_raster;
	FB_rnd_copy = *((RND_FUNC *)
	    Get_Screen(sh_curs_grabber_ras->ras_screen, SCR_COPY_FUN))
	    [FB_disp];
	Dispatch_Raster(b_ras, 0, -1);
	RenderCopy(sh_curs_grabber_ras, FB_attrs, copy_shape, b_ras,
	    &copy_org);

}



/*
 * Finds the pixel in the given colormap that is closest to the input color.
 */
Unsgn32
cursor_find_best_index(cmap, color)
CMAP	cmap;
COLOR	*color;

{
    FAST Unsgn8		*pred, *pgreen, *pblue;
    FAST Unsgn8		red, green, blue;
    FAST int		i;
    FAST Unsgn32 	final, minval, diff, sum;
    FAST Unsgn32	dr, dg, db;
    
    assert(Color_Type(color) == COL_RGB);

    red   = color->c_rgb.r;
    green = color->c_rgb.g;
    blue  = color->c_rgb.b;

    pred   = (Unsgn8 *) cmap->cmap_data;	
    pgreen = pred + cmap->CMAP_SIZE;
    pblue  = pgreen + cmap->CMAP_SIZE;

    final = 0;
    minval = ~0;

    /* look for minimal difference */
    for (i = 0; i < cmap->CMAP_SIZE; i++, pred++, pgreen++, pblue++) {
	dr = dg = db = 0;
	dr = *pred - red;
	dg = *pgreen - green;
	db = *pblue - blue;
	diff = dr * dr;
	if (diff > minval)	/* want to skip last match */
	    continue;
	sum = diff + dg * dg;
	if (sum < diff || sum > minval)	/* catch overflow */
	    continue;
	diff = sum + db * db;
	if ((diff >= sum) && (diff <= minval)) {
	    final = i;
	    minval = diff;
	}
    }

    return (final);
}


/****
 *
 * Updatecolors_Cursor(curs)
 * This function recalculates and sets the device representation of the 
 * cursor colors based on the current 24-bit foreground and background 
 * colors.
 *
 * This generic function only handles indexed color cursors.  It should
 * be specialized to be device-specific for devices with monochrome and 
 * direct color cursors.
 *
 * CURS_UPDATE_IMAGE is returned if the device-dependent color representation
 * has changed and the screen image needs to be manually redrawn in order for 
 * this change to be visible.  If the device-dependent color representation
 * hasn't changed, CURS_NO_UPDATE_IMAGE is returned.  Since this routine
 * supports the indexed cursor color case (in which the cursor has actual
 * display memory bits devoted to it), it can return either value, depending
 * on whether the foreground or background pixel has changed.
 ****/
static int
updatecolors_cursor(curs)
/*    --needs--			 */
FAST	CURSER	curs;
{
/*    --uses--			 */
    RASTER		ras;
    CMAP		cmap;
    Unsgn32		pixel;
    int			status = CURS_NO_UPDATE_IMAGE;

    /* 
    ** We don't print an internal warning message because it is a common 
    ** occurence when switching between the screens of multiple servers.
    */
    if (!(ras = curs->CURS_RASTER)) 
	return status;

    if (!(cmap = Get_Raster(ras, RAS_CMAP))) {
	Error_Internal(SH_CURS_RAS_CMAP,
			  "UpdateColors_Cursor: Cursor raster has no color map.");
	return status;
    }

    /* find pixel which is closest to foreground color */
    pixel = cursor_find_best_index(cmap, &curs->CURS_COLOR);

    /* change device representation if different from current */
    if (Get_Col_Index(&curs->curs_color_frgd) != pixel) {
	Color_Index(&curs->curs_color_frgd, pixel);
	status = CURS_UPDATE_IMAGE;
    }

    /* find pixel which is closest to background color */
    pixel = cursor_find_best_index(cmap, &curs->CURS_BACK_COLOR);

    /* change device representation if different from current */
    if (Get_Col_Index(&curs->curs_color_bkgd) != pixel) {
	Color_Index(&curs->curs_color_bkgd, pixel);
	status = CURS_UPDATE_IMAGE;
    }

    return status;
}


/*
 * Cursor function dispatch tables
 */
CLASS_OPER  sh_Ops_Cursor[] = {
(CLASS_OPER)	destroy_cursor,
(CLASS_OPER)	init_cursor,
(CLASS_OPER)	get_cursor,
(CLASS_OPER)	set_cursor,
(CLASS_OPER)	install_cursor,
(CLASS_OPER)	remove_cursor,
(CLASS_OPER)	display_cursor,
(CLASS_OPER)	updatecolors_cursor,
		NULL,
};

#else	/* SH_NO_CURSOR */

CLASS_OPER  sh_Ops_Cursor[] = {
(CLASS_OPER)	destroy_cursor,
(CLASS_OPER)	init_cursor,
		NULL,		/* get */
		NULL,		/* set */
		NULL,		/* install */
		NULL,		/* remove */
		NULL,		/* display */
		NULL,		/* updatecolors */
		NULL,		/* extras */
		NULL,
};

#endif	/* SH_NO_CURSOR */
