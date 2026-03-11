#ident "@(#)raster.c	23.51 92/10/09 LIBSHAPES_DI SMI"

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
 *	@@@@    @@@    @@@   @@@@@  @@@@@  @@@@
 *	@   @  @   @  @        @    @      @   @
 *	@@@@   @@@@@   @@@     @    @@@@   @@@@
 *	@  @   @   @      @    @    @      @  @
 *	@   @  @   @   @@@     @    @@@@@  @   @
 *
 *	RASTER - Common raster image manipulation routines
 *
 ****/

#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CURSOR.h"
#include "sh_TRANS.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_draw.h"
#include "sh_glyph.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/fb_render.h"
#include "di/path.h"
#include "di/cmap.h"
#include "sh_CT.h"

#ifdef NEWSHAPE
#undef fracti
#define fracti(x) (x)
#undef floorfr
#define floorfr(a) ((int) (a))
#endif

/****
 *
 * Create_Raster(RAS_SCREEN, root, use) (calls sh_RAS_SCREEN)
 * Create_Raster(RAS_MEMORY, root, use) (calls sh_RAS_MEMORY)
 * Create_Raster(RAS_CHILD, root, use)  (calls sh_RAS_CHILD)
 *
 * If the "use" flag is non-zero, a Create_Raster call is assumed and
 * the returned raster is marked as used once. Otherwise, a Temp_Raster
 * call is assumed and the raster is not marked as used.
 *
 * returns:
 *   Object ID of raster
 *   NULL if no raster can be created
 *
 * notes:
 * Why do we have 3 create routines? The Create_Raster operator
 * is actually a macro that invokes a RASTER creation routine
 * based on the "type" argument. Create_Raster(XXX, root)
 * expands to XXX(XXX, root). Note that XXX is both the name
 * of the raster creation function as well as the value of
 * the RAS_TYPE attribute. This is so we can easily define other types
 * of rasters, RAS_XXX, and their creation function in the future.
 *
 * RAS_MEMORY, RAS_SCREEN and RAS_CHILD must
 * all have different values so they can be distinguished when the
 * RAS_TYPE attribute is inquired. They are defined to be pointers
 * to the functions that create them. Were it not for the requirement
 * that their values be different, the same Create_Raster function
 * could be used for all of them (as is the case for Temp_Raster).
 *
 * sh_is_initialized determines whether Shapes has been initialized
 * (classes created, temporary objects allocated, etc.). Because
 * the RASTER object is necessary for most operations in Shapes, we chose
 * raster creation as a central point in which to do overall initialization.
 *
 ****/
RASTER
sh_RAS_SCREEN(type, root, use)
/*    --needs--			 */
	RAS_type type;
	OBJID	root;
	char	use;
{
/*    --uses--			 */
FAST	RASTER	ras;

	if ((ras = (RASTER) New_Obj(CLASS_RAS, 0)) &&
	    (ras = (RASTER) (Init_Obj(ras, type, root))) &&
	    use)
	   Use_Obj(ras);
	return (ras);
}

RASTER
sh_RAS_MEMORY(type, root, use)
/*    --needs--			 */
	RAS_type type;
	OBJID	root;
	char	use;
{
FAST	RASTER	ras;

	if ((ras = (RASTER) New_Obj(CLASS_RAS, 0)) &&
	    (ras = (RASTER) (Init_Obj(ras, type, root))) &&
	    use)
	   Use_Obj(ras);
	return (ras);
}

RASTER
sh_RAS_CHILD(type, root, use)
/*    --needs--			 */
	RAS_type type;
	OBJID	root;
	char	use;
{
FAST	RASTER	ras;

	if ((ras = (RASTER) New_Obj(CLASS_RAS, 0)) &&
	    (ras = (RASTER) (Init_Obj(ras, type, root))) &&
	   use)
	   Use_Obj(ras);
	return (ras);
}


/****
 *
 * Init_Raster(ras, type, root)
 * Initialize raster.
 *   RAS_MEMORY	Memory raster class
 *   RAS_CHILD	Screen or Memory raster class (depending on parent)
 *
 * root argument for RAS_MEMORY actually specifies the initial ras_flags
 *
 ****/
static RASTER
init_raster(ras, type, root)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster object to initialize */
	RAS_type type;
	OBJID	root;
{
/*    --uses--			 */
extern	Unsgn8	sh_is_initialized;
FAST	RASTER	pras;
	RASTER	parent;
	SHAPE	rascliparea;
	SHAPE	rasclipshape;

	if (!sh_is_initialized) sh_init_shapes();
	memset(ras, 0, Get_Class(Get_Obj(ras, OBJ_CLASS), CLASS_SIZE));
	wg_initras(ras);
	ras->RAS_TYPE = type;
	ras->RAS_PLANE_ENABLE = ~0;

	if (type == RAS_SCREEN)		/* screen raster */
	  {
	   Set_Obj(ras, OBJ_CLASS_ID, CLASS_SRAS);
	   return ((RASTER) Init_Obj(ras, type, root));
	  }
	if (type == RAS_MEMORY)		/* memory raster */
	  {
	   ras->ras_base.x = 0;
	   ras->ras_base.y = 0;
	   if ((int) root == RAS_PRIVATEDATA)
	      ras->ras_private = 1;
	   ras->ras_type_index = RAS_MEM;
	   Static_Shape(&(ras->RAS_CLIP_AREA), SHAPE_FIXSIZE, 0);
	   Static_Shape(&(ras->ras_clip_shape), SHAPE_FIXSIZE, 0);
	   return (ras);
	  }
	if (!root)				/* child raster */
	  {
	   Error_Internal(SH_RAS_BAD_PARENT,
		"Create_Raster: Parent of child raster is invalid.");	
	   return (NULL);
	  }
	pras = (RASTER) root;
	pras->ras_parent = ~0;	/* caching code needs to know parents */
	switch (pras->ras_type_index)
	  {
	   case RAS_MEM:
	   if (!(ras->RAS_DEPTH = pras->RAS_DEPTH))
	     {
	      Error_Internal(SH_RAS_BAD_PAR_DEPTH,
		"Create_Raster: Parent of child raster has invalid depth.");
bad:	      Destroy_Obj(ras);
	      return (NULL);
	     }
	   ras->RAS_DEPTH = pras->RAS_DEPTH;
	   ras->ras_depth_index = pras->ras_depth_index;
	   ras->ras_shape_clip = pras->ras_shape_clip;
	   ras->ras_private = pras->ras_private;
	   ras->RAS_DATA = pras->RAS_DATA;
	   ras->RAS_LINEBYTES = pras->RAS_LINEBYTES;
	   Assign_Obj(&(ras->ras_screen), pras->ras_screen);
	   ras->RAS_ORG = pras->RAS_ORG;
	   ras->RAS_DIM = pras->RAS_DIM;
	   ras->ras_base.x = pras->ras_base.x;
	   ras->ras_base.y = pras->ras_base.y;
	   Set_Obj(ras, OBJ_CLASS, Get_Obj(pras, OBJ_CLASS));
	   ras->RAS_CMAP = pras->ras_screen->SCR_CMAPS[0];
	   if (ras->RAS_DATA && !ras->ras_private)
		  Use_Obj(ras->RAS_DATA);
	   ras->ras_type_index = RAS_CHLD_MEM;

	   Static_Shape(&(ras->RAS_CLIP_AREA), SHAPE_FIXSIZE, 0);
	   Copy_Shape(&(pras->RAS_CLIP_AREA), &(ras->RAS_CLIP_AREA), 0, 0);
	   Static_Shape(&(ras->ras_clip_shape), SHAPE_FIXSIZE, 0);
	   Copy_Shape(&(pras->ras_clip_shape), &(ras->ras_clip_shape), 0, 0);
	   if (pras->RAS_CACHED)
	     {
	      Call_Class(Get_Obj(pras->ras_screen, OBJ_CLASS_TYPE),
		  CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED, pras);
	      if (ras->RAS_CACHED)
		  return(NULL);
	     }
	   break;

	   case RAS_SCR:
	   Set_Obj(ras, OBJ_CLASS_ID, CLASS_SRAS);
	   ras->ras_type_index = RAS_CHLD_SCR;
	   if (!(ras = (RASTER) Attach_Screen(pras->ras_screen, ras)))
	      return (NULL);
	   ras->RAS_ORG = pras->RAS_ORG;
	   ras->RAS_DIM = pras->RAS_DIM;
	   ras->ras_base.x = pras->ras_base.x;
	   ras->ras_base.y = pras->ras_base.y;
	   rascliparea = &(ras->RAS_CLIP_AREA);
	   Static_InitShape(rascliparea);
	   rasclipshape = &(ras->ras_clip_shape);
	   Static_InitShape(rasclipshape);
	   break;

	   default:
	   Error_Internal(SH_RAS_PAR_BAD_TYPE,
		"Create_Raster: Greatest ancestor of child raster has unacceptable type.");
	   goto bad;
	  }
	return (ras);
}

/****
 *
 * Destroy_Raster(ras)
 * Destroy raster and all storage associated with it.
 *
 ****/
void
sh_Destroy_Raster(ras)
/*    --needs--			 */
FAST	RASTER	ras;		/* raster to destroy */
{
        if (Get_Raster(ras, RAS_SHARED_RETAINED))
	    Set_Raster(ras, RAS_SHARED_RETAINED, 0);
        if (Get_Raster(ras, RAS_SHARED_PIXMAP))
	    Set_Raster(ras, RAS_SHARED_PIXMAP, 0);
	Destroy_Obj(ras->rache_screen);
	Destroy_Obj(ras->ras_screen);
	Destroy_Shape_Data( &(ras->ras_clip_shape));
	Destroy_Shape_Data( &(ras->RAS_CLIP_AREA));
	wg_set_grab(ras, 0, 2);
}

/****
 *
 * sh_fb_Clip_Raster(ras, ctx)
 * Computes the clip shape of a raster/context pair. This routine
 * assumes the raster/context clip is invalid.
 *
 * returns:
 *   NULL = clip shape empty - do not render
 *   else returns clip shape
 *
 * notes:
 * Because the raster/context clip is dependent on many other Shapes
 * objects, we cache the keys from those objects each time we compute
 * the raster/context clip. If the objects change, their keys will
 * change and our saved copies enable us to determine whether or not
 * we must recompute the clip. (Recomputing the clip area is a costly
 * operation).
 *   ctx_clip_key	changed if context clip path changes
 *   ras_clip_key	saved version of ctx_clip_key
 *			changed if raster clip path changes
 *
 * If either the raster clip area (RAS_CLIP_AREA) or the context clip
 * area (CTX_CLIP_AREA) is changed, the corresponding key in the
 * raster or context is updated. If they are different, the raster/context
 * clip is recomputed.
 *
 ****/
SHAPE
sh_fb_Clip_Raster(ras, ctx)
/*    --needs--			 */
FAST	RASTER ras;
FAST	CONTEXT ctx;
{
FAST	SHAPE	clip, shape, tmp=0;

	if (!(clip = Shape_Raster(ras))) return (NULL);

/*
 *  If context clip shape exist, intersect that with the raster clip
 *  shape, otherwise, just copy the raster clip shape.
 *
 * Validate raster/context clip shape
 * If context has clip path, clip path changed and has non-empty shape,
 *   Translate to screen coordiantes
 *   Intersect with raster clip shape
 *   Translate back to raster coordiantes
 */
	if (ctx->ctx_clip_area_set)
	  {
	   FAST	ENTRY	x, y;

	   shape = &(ctx->CTX_CLIP_AREA);
	   x = Get_Raster(ras, RAS_XORG);	/* get raster origin */
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);	/* screen coordinates */
	   Intersect_Shape(clip, shape, &(ras->ras_clip_shape));
	   Translate_Shape(shape, -x, -y);	/* raster coordinates */
	  }
	else
	  Copy_Shape(clip, &(ras->ras_clip_shape), 0, 0);
/*
 * Determine if the clip shape (raster or raster/context) is empty
 * and if it is rectangular or not. 
 */
	ras->ras_clip_key = ctx->ctx_clip_key;
	if ( Get_Shape( &(ras->ras_clip_shape), SHAPE_EMPTY))
	     return (NULL);
	ras->ras_shape_clip = !Get_Shape(&(ras->ras_clip_shape), SHAPE_RECT);
	INVALIDATE_PIPELINE(ctx,VDC);
	return (&(ras->ras_clip_shape));
}

/****
 *
 * sh_Shape_Raster(ras)
 * Computes the clip shape of a raster based on origin and dimensions
 *
 * returns:
 *	NULL = clip shape empty - do not render
 *   else returns clip shape.
 *
 ****/
SHAPE
sh_Shape_Raster(ras)
/*    --needs--			 */
FAST	RASTER ras;
{
/*    --uses--			 */
extern	SHAPE	sh_shape_temp;

	/* raster bbox */
	Box_Shape( &(ras->RAS_CLIP_AREA), Get_Raster(ras, RAS_XORG),
	 		  Get_Raster(ras, RAS_YORG),
			  Get_Raster(ras, RAS_WIDTH),
			  Get_Raster(ras, RAS_HEIGHT));

	if ((ras->ras_type_index == RAS_SCR) ||
	    (ras->ras_type_index == RAS_CHLD_SCR))
	  {
	   Box_Shape(sh_shape_temp, 0, 0,		/* screen bbox */
		Get_Screen(ras->ras_screen, SCR_WIDTH),
		Get_Screen(ras->ras_screen, SCR_HEIGHT));
	   Intersect_Shape( &(ras->RAS_CLIP_AREA), sh_shape_temp, 
				&(ras->RAS_CLIP_AREA));
	   wg_set_clip(ras);
	   }
	   ras->ras_clip_area_set = 1;
	   return (Get_Shape(&(ras->RAS_CLIP_AREA), SHAPE_EMPTY) ?
		NULL : &(ras->RAS_CLIP_AREA));
}


/****
 *
 * Get_Raster(ras, attr)
 * Get raster attribute.
 *
 * Set_Raster(ras, attr, val)
 * Set raster attribute for MEMORY RASTERS only.
 *
 * Raster Attributes are:
 *   RAS_TYPE		(read only) raster type
 *   RAS_DEPTH		(read only) depth of raster (1, 2, 4, 8)
 *   RAS_DIM		(COORD_2D *) dimension of raster in pixels
 *   RAS_ORG		(COORD_2D *) origin of raster in pixels
 *   RAS_PLANE_ENABLE	pixel planes mask
 *   RAS_CLIP_AREA	clip area
 *   RAS_AREA_STYLE	clip path area closure style
 *
 ****/
static int
get_raster(ras, attr)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
{
  switch(attr) {
    case RAS_VISUAL_INFO:
      return (int) Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);
#ifdef	WINDOWGRABBER
    case RAS_WIN_GRAB:
      return (wg_get_grab(ras));
#endif	/* WINDOWGRABBER */
    case RAS_ANTI_ALIAS_SCALE:
      return RAS_AA_SCALE;
    default:
      return 0 ;
  }
}

void
sh_set_raster(ras, attr, val)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
FAST	int	val;
{
/*    --uses--			 */
extern	SCREEN	sh_Scr_Virt[];	/* screen raster table */
extern	SCREEN	sh_rache_scr0, sh_rache_scr1;

	if (ras == sh_imm_ras)
	  sh_imm_status = 0;	/* force immediate mode to install context */
	switch (attr)
       {
	case RAS_PLANE_ENABLE:
	ras->RAS_PLANE_ENABLE = val;
	break;
/*
 * Set raster origin.
 * Translate raster clip shape to new position.
 * Clears ras_clip_area_set to indicate raster clip shape has changed
 */
        case RAS_ORG:
	ras->RAS_ORG = *((COORD_2D *) val);
	if (ras->RAS_TYPE == RAS_MEMORY)
	  {
	   ras->ras_base.x = Get_Raster(ras, RAS_XORG);
	   ras->ras_base.y = Get_Raster(ras, RAS_YORG);
	  }
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
	break;
/*
 * Set raster clip area.
 * Recompute raster clip shape. Save the key of the clip path
 * in the raster so we can later determine if the raster clip
 * path changes.
 * both a shape and a path can be used to describe the area.
 */
	case RAS_CLIP_AREA:
	{SHAPE temp = &(ras->RAS_CLIP_AREA);
	if (val)
	   {
	    if (Get_Obj(val, OBJ_BASE) == CLASS_PATH)
	      Path_Shape( temp, val, ras->RAS_AREA_STYLE);
	    else
	      Copy_Shape((SHAPE)val, temp, 0, 0);
	    ras->ras_clip_area_set = 1;
	   }
	   else
	   {
	    Destroy_Shape_Data(temp);
	    ras->ras_clip_area_set = 0;
	   }
	ras->ras_clip_key = GET_KEY();
	break;
	}
/*
 * RAS_DEPTH
 * Set depth of raster, choose ops vector and color map
 */
	case RAS_DEPTH:
	if (ras->RAS_DEPTH > 0) break;
	switch (ras->RAS_DEPTH = val)
	  {
	   case 1:
	   ras->ras_depth_index = RAS_DEPTH_1;
	   Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM1);
	   Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM1]);
	   break;

	   case 8:
	   ras->ras_depth_index = RAS_DEPTH_8;
	   Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
	   Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM8]);
	   break;

	   case 32:
	   ras->ras_depth_index = RAS_DEPTH_32;
	   Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM32);
	   Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM32]);
	   break;

	   default:
	   Error_Internal(SH_RAS_DEPTH, "Set_Raster: Illegal raster depth.");
	   return;
	  }
	if ((ras->RAS_DIM.x > 0) && (ras->RAS_DIM.y > 0))
	   goto initras;
	break;
/*
 * RAS_ANTI_ALIAS
 * Set antialiasing switch
 */
	case RAS_ANTI_ALIAS:
	ras->RAS_ANTI_ALIAS = val ? RAS_ANTI_ALIAS_ON : RAS_ANTI_ALIAS_OFF;
	break;
/*
 * RAS_CURSOR_OVERLAP
 * Set flag indicating cursor overlaps raster
 */
	case RAS_CURSOR_OVERLAP:
	ras->RAS_CURSOR_OVERLAP = val;
	break;

/*
 * RAS_SMOOTH_SCROLL
 * Set smooth scrolling switch
 */
	case RAS_SMOOTH_SCROLL:
	ras->RAS_SMOOTH_SCROLL = val ?
	  	RAS_SMOOTH_SCROLL_ON : RAS_SMOOTH_SCROLL_OFF;
	break;
/*
 * RAS_CACHE_SCR_RAS
 * Prefered raster caching screen if raster gets cached in offscreen memory
 */
	case RAS_CACHE_SCR_RAS:
	if (val)
	  {
	    Assign_Obj(&(ras->rache_screen), ((RASTER)val)->ras_screen);
	  }
	else
	    Assign_Obj(&(ras->rache_screen), NULL);
	break;
/*
 * RAS_CACHE_REQUESTED
 * Set raster cache request flag
 */
	case RAS_CACHE_REQUESTED:
#ifndef	NO_RACHE
	ras->RAS_CACHE_REQUESTED = val ?
	  	RAS_CACHE_REQUESTED_ON : RAS_CACHE_REQUESTED_OFF;
	if ((ras->RAS_CACHE_REQUESTED) && (!ras->ras_private) &&
	    (!ras->ras_parent) && (!ras->RAS_CACHED) && (ras->RAS_DATA))
	  {
	    if (ras->rache_screen && 
		Get_Screen(ras->rache_screen, SCR_RACHE_ENABLED))
	      {
		Call_Class(Get_Obj(ras->rache_screen, OBJ_CLASS_TYPE),
		    CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED, RAS_CACHED_ON);
		if (ras->RAS_CACHED)
		    break;
	      }
	    if (ras->ras_depth_index == RAS_DEPTH_8)
	      {
		if (sh_rache_scr0 &&
		    Get_Screen(sh_rache_scr0, SCR_RACHE_ENABLED))
		  {
		    Call_Class(Get_Obj(sh_rache_scr0, OBJ_CLASS_TYPE),
			CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED,RAS_CACHED_ON);
		    if (ras->RAS_CACHED)
			break;
		  }
		if (sh_rache_scr1 &&
		    Get_Screen(sh_rache_scr1, SCR_RACHE_ENABLED))
		  {
		    Call_Class(Get_Obj(sh_rache_scr1, OBJ_CLASS_TYPE),
			CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED,RAS_CACHED_ON);
		  }
	      }
	  }
#endif	/* NO_RACHE */
	break;

/*
 * RAS_WIDTH	X component of RAS_DIM
 * RAS_HEIGHT	Y component of RAS_DIM
 * RAS_ZDIM	Z component of RAS_DIM
 * RAS_DIM
 * Set dimensions of memory raster
 * If the raster is changed, raster memory is reallocated and the
 * old raster image becomes invalid. 
 * Clear current raster shape (RAS_CLIP_AREA)
 */
	case RAS_DIM:
       {
	unsigned char *new_mem;
	Unsgn32	size;
	Unsgn16 linebytes;

	if ((ras->RAS_DIM.x == ((COORD_2D *) val)->x) &&
	    (ras->RAS_DIM.y == ((COORD_2D *) val)->y))
	   break;

	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
/*	if ((ras->RAS_CACHED) && (ras->RAS_TYPE != RAS_CHILD))
	  {
	    sh_rache_realloc(ras, sh_Scr_Virt[SCR_DEV_MEM8], 
		((COORD_2D *) val)->x, ((COORD_2D *) val)->y);
	    break;
	  }
*/	ras->RAS_DIM = *((COORD_2D *) val);
	if ((ras->RAS_DEPTH == 0) || (ras->RAS_TYPE == RAS_CHILD))
	   break;

initras:
#ifndef	NO_RACHE
	if ((!ras->ras_private) && (!ras->ras_parent))
	  {
	    if (ras->rache_screen && 
		Get_Screen(ras->rache_screen, SCR_RACHE_ENABLED))
	      {
		Call_Class(Get_Obj(ras->rache_screen, OBJ_CLASS_TYPE),
		    CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED, RAS_CACHED_ON);
		if (ras->RAS_CACHED)
		    break;
	      }
	    if (ras->ras_depth_index == RAS_DEPTH_8)
	      {
		if (sh_rache_scr0 &&
		    Get_Screen(sh_rache_scr0, SCR_RACHE_ENABLED))
		  {
		    Call_Class(Get_Obj(sh_rache_scr0, OBJ_CLASS_TYPE),
		        CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED,RAS_CACHED_ON);
		    if (ras->RAS_CACHED)
			break;
		  }
		if (sh_rache_scr1 &&
		    Get_Screen(sh_rache_scr1, SCR_RACHE_ENABLED))
		  {
		    Call_Class(Get_Obj(sh_rache_scr1, OBJ_CLASS_TYPE),
		        CLASS_RAS, RAS_OP_Set) (ras, RAS_CACHED,RAS_CACHED_ON);
		    if (ras->RAS_CACHED)
			break;
		  }
	      }
	  }
#endif	/* NO_RACHE */
	linebytes = (Unsgn16)(((Unsgn32)(Get_Raster(ras, RAS_WIDTH) *ras->RAS_DEPTH + 7)>>3)+3)&~3;
	size = linebytes * Get_Raster(ras, RAS_HEIGHT);
	if (size <= 0)
	  {
	   Error_Internal(SH_RAS_DIM, "Set_Raster: Bad dimensions for raster.");
	   return;
	  }
	ras->RAS_LINEBYTES = linebytes;
	if (ras->ras_private) break;
	if (!(new_mem = (unsigned char *) New_Obj(CLASS_RAS_DATA, size)))
	  {
	   Error_Internal(SH_RAS_CREATE,
			"Set_Raster: Cannot allocate raster.");
	   return;
	  }
	Assign_Obj(&(ras->RAS_DATA), new_mem);
      	break;
       }
/*
 * RAS_AREA_STYLE
 * Set raster area style
 */
	case RAS_AREA_STYLE:
	ras->RAS_AREA_STYLE = (CTX_area_style) val;
	break;

	case RAS_DATA:
	if (!ras->ras_private) goto set_error;
	ras->RAS_DATA = (unsigned char *) val;
	break;

        case RAS_VISUAL_INFO:	
        case RAS_PLNGRP:  	/* Generic framebuffers don't set visual_info
				   or planegroups but it's not an error */
	break;

/*
 * RAS_SHARED_RETAINED
 * Create or destroy shared data for a retained raster
 */
	case RAS_SHARED_RETAINED:
#ifdef	WINDOWGRABBER
	if (val)
	  {
	    if (Get_Raster(ras, RAS_SHARED_RETAINED))
		break;
	    if (ras->ras_private) goto set_error;
#ifndef	NO_RACHE
	    Set_Raster(ras, RAS_CACHE_REQUESTED, RAS_CACHE_REQUESTED_ON);
#endif	/* NO_RACHE */
	    if (sh_wg_init_shared_retained(ras, val))
	      {
	        ras->RAS_SHARED_RETAINED = 1;
	        ras->RAS_SHARED = 1;
	      }
	  }
	else
	  {
	    if (!Get_Raster(ras, RAS_SHARED_RETAINED))
		break;
	    sh_wg_destroy_shared_retained(ras);
	    ras->RAS_SHARED_RETAINED = 0;
	    ras->RAS_SHARED = 0;
	  }
#endif	/* WINDOWGRABBER */
	break;

/*
 * RAS_SHARED_RETAINED_SCR_RAS
 * Set screen raster associated with shared retained raster
 */
	case RAS_SHARED_RETAINED_SCR_RAS:
#ifdef	WINDOWGRABBER
	    if (!ras->rache_screen)
		ras->rache_screen = ((RASTER)val)->ras_screen;
	    sh_wg_set_shared_retained_screen_ras(ras, val);
#endif	/* WINDOWGRABBER */
	break;

/*
 * RAS_SHARED_PIXMAP
 * Create or destroy shared data for a pixmap raster
 */
	case RAS_SHARED_PIXMAP:
#ifdef	WINDOWGRABBER
	if (val)
	  {
	    if (Get_Raster(ras, RAS_SHARED_PIXMAP))
		break;
	    if (ras->ras_private) goto set_error;
#ifndef	NO_RACHE
	    Set_Raster(ras, RAS_CACHE_REQUESTED, RAS_CACHE_REQUESTED_ON);
#endif	/* NO_RACHE */
	    if (sh_wg_init_shared_pixmap(ras, val))
	      {
	        ras->RAS_SHARED_PIXMAP = 1;
	        ras->RAS_SHARED = 1;
	      }
	  }
	else
	  {
	    if (!Get_Raster(ras, RAS_SHARED_PIXMAP))
		break;
	    sh_wg_destroy_shared_pixmap(ras);
	    ras->RAS_SHARED_PIXMAP = 0;
	    ras->RAS_SHARED = 0;
	  }
#endif	/* WINDOWGRABBER */
	break;

	default:
set_error:
	Error_Internal(SH_RAS_ATTR, "Set_Raster: Illegal raster attribute.");
       }
}

/****
 *
 * Dispatch_Raster(ras, attrs, func)
 * Generic raster dispatching.
 * The function is chosen from the device-specific dispatch tables.
 * Functions are:
 *
 *      RND_Shape	fill shape with color or texture
 *	RND_Copy	copy raster
 *	RND_Glyph	draw glyph list
 *
 * attributes:
 *   fill_style = fill style
 *   disp = further dispatch bits based on rop and plane enable
 *   col = device dependent foreground color
 *   bcol = device dependent background color
 *   rop = raster-op
 *   plane_enable = plane enable bits
 *
 *   FB_rnd_xxx = rendering function pointers
 *
 ****/
static void
dispatch_raster(ras, attrs, func)
/*    --needs--			 */
	RASTER 	ras;
FAST	FBATTR	*attrs;
	Unsgn8	func;		/* which function to set up */
{
	switch (func)
	  {
	   case RND_Shape:
	   FB_rnd_shape = ((RND_FUNC **)
		Get_Screen(ras->ras_screen, SCR_FILL_FUN))
		[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
		[(attrs->fill_style << FB_STYLE_SHIFT) | attrs->disp];
	   break;

	   case RND_Copy:
	   FB_rnd_copy =
		*((RND_FUNC *) Get_Screen(ras->ras_screen, SCR_COPY_FUN))
		[attrs->disp];
	   break;

	   case RND_Glyph:
	   FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN))[attrs->fill_style];
	   break;
	  }
}

/****
 *
 * Display_Raster(srcras, ctx, shape)
 *
 * If shape == -1 assumes that context clip shape has been completely
 * precalculated and needs no further intersection with source raster.
 *
 ****/
void
sh_display_raster(srcras, ctx, shape)
/*    --needs--			 */
FAST	RASTER srcras;
FAST	CONTEXT ctx;
	SHAPE	shape;
{
extern	SHAPE	sh_shape_temp, sh_shape_temp1;
FAST	RASTER	dstras = ctx->CTX_RASTER;
	SHAPE	tshape, srcshape;
FAST	Sgn32	x, y;

	Lock_Cursor;
	wg_lock(dstras);
	if (Clip_Raster(dstras, ctx))
	  {
	    wg_lock(srcras);
	    FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	    switch(dstras->ras_depth_index)
	      {
		case RAS_DEPTH_1:
		FB_col = APPLY_CMAP_1(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol =
		    APPLY_CMAP_1(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_8:
		FB_col = APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol =
		    APPLY_CMAP_8(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_32:
		FB_col = APPLY_CMAP_32(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol =
		    APPLY_CMAP_32(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		default:
		FB_col = Apply_Cmap(dstras->RAS_CMAP, &(ctx->CTX_COLOR));
		FB_bcol = Apply_Cmap(dstras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	      }
	    
	    FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(dstras->RAS_ORG.x);
	    FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(dstras->RAS_ORG.y); 
	    x = floorfr(FB_pen.x); y = floorfr(FB_pen.y);
/*
 * Get the clip shape of the source raster.
 * If a SHAPE is specified, it will be used.
 * Otherwise, it is the bounding box of the source raster.
 * Intersect the source and destination clip areas.
 */
	    FB_pen.x -= fracti(srcras->RAS_ORG.x); /* subtract srcras */
	    FB_pen.y -= fracti(srcras->RAS_ORG.y);
	    if ((Sgn32)shape == -1)
		tshape = &(dstras->ras_clip_shape);
	      else
	      {
	        if (!shape)
	          {
	            if (!(srcshape = Box_Shape(sh_shape_temp, x, y,
			    Get_Raster(srcras, RAS_WIDTH),
			    Get_Raster(srcras, RAS_HEIGHT))))
		      {
		        wg_unlock(srcras);
		        wg_unlock(dstras);
		        Unlock_Cursor;
		        return;
		      }
	            tshape = Intersect_Shape(srcshape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	          }
	        else
	          {
	           Translate_Shape(shape, x, y);
	           tshape = Intersect_Shape(shape,
				&(dstras->ras_clip_shape), sh_shape_temp1);
	           Translate_Shape(shape, -x, -y);
	          }
	      }
	    if (!tshape || Get_Shape(tshape, SHAPE_EMPTY))
	      {
		wg_unlock(srcras);
		wg_unlock(dstras);
		Unlock_Cursor;
		return;
	      }
/*
 * Copy the source raster into the destination, using the intersection
 * of the two clip area.
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(dstras->ras_screen, SCR_COPY_FUN))
			[FB_disp];
	    /* We have to prepare the source, the dest is prepared in device
	       specific code.
	       */
	    Dispatch_Raster(srcras, 0, -1);
	    RenderCopy(dstras, FB_attrs, tshape, srcras, &FB_pen);
	    wg_unlock(srcras);
	  }
	wg_unlock(dstras);
	Unlock_Cursor;
}

/****
 *
 * Read_Raster(ras, data, type)
 * Reads image data from a raster object into the user data area.
 * This routine can not be device specific since the destination data
 * area must always be memory.
 *
 ****/
void
sh_fb_Read_Raster(ras, data, type)
/*    --needs--                  */
FAST	RASTER  ras;		/* RASTER object */
FAST    unsigned char *data;	/* -> data area */
FAST	RAS_data_type type;
{
        RASTER temp_ras;
        unsigned char *save_ptr;
        POINT_2D   temp_org;
	SHAPE	shape;
        Unsgn8  depth;
	Unsgn16 width;

	if (!data) return;
	Lock_Cursor;
	wg_lock(ras);	
	if (!Shape_Raster(ras)) return;
	Dispatch_Raster(ras, 0, -1);
	FB_disp = 0;
	FB_rop = CTX_ROP_DRAW;
	FB_col = 1;
	FB_bcol = 0;
	FB_plane_enable = ~0;
	FB_ctx = NULL;
        temp_ras = Create_Raster(RAS_MEMORY, RAS_PRIVATEDATA);
	depth = Get_Raster(ras, RAS_DEPTH);
	switch (type & RAS_DEPTH_MASK)
       {
	case RAS_DEPTH_1:
	Set_Raster(temp_ras, RAS_DEPTH, 1);
	if (depth != 1)
	  {
bad:	   Destroy_Obj(temp_ras);
	   Error_Internal(SH_RAS_UNS_COMB,
		"Read_Raster: Unsupported raster depth combination.");
	   wg_unlock(ras);
	   Unlock_Cursor;
	   return;
	  }
	break;

	case RAS_DEPTH_8:
	Set_Raster(temp_ras, RAS_DEPTH, 8);
	if (depth != 8) goto bad;
	break;

	case RAS_DEPTH_32:
	Set_Raster(temp_ras, RAS_DEPTH, 32);
	if (depth != 32) goto bad;
       }

        Set_Raster(temp_ras, RAS_DIM, Get_Raster(ras, RAS_DIM));
        save_ptr = temp_ras->RAS_DATA;
        temp_ras->RAS_DATA = data;
        width = Get_Raster(ras, RAS_WIDTH);
	temp_org.x = -fracti(ras->RAS_ORG.x);  /* offset for copy */
	temp_org.y = -fracti(ras->RAS_ORG.y); 
	shape = Copy_Shape( &(ras->RAS_CLIP_AREA), NULL, 
			 floorfr(temp_org.x), floorfr(temp_org.y));

        switch (Get_Raster(ras, RAS_DEPTH))
          {
           case 1: temp_ras->RAS_LINEBYTES = (Unsgn32)(width + 7)/8;
                   temp_ras->RAS_LINEBYTES =
                ((type & RAS_ALIGN_8) ?  temp_ras->RAS_LINEBYTES :
                ((type & RAS_ALIGN_16) ? (temp_ras->RAS_LINEBYTES + 1) & ~1 :
                                         (temp_ras->RAS_LINEBYTES + 3) & ~3));
                   break;

           case 8: temp_ras->RAS_LINEBYTES =
                ((type & RAS_ALIGN_8) ?  width :
                ((type & RAS_ALIGN_16) ? (width + 1) & ~1 :
                                         (width + 3) & ~3));
                   break;

           case 32: temp_ras->RAS_LINEBYTES = width * 4;
		   break;
          }
	FB_rnd_copy = *((RND_FUNC *)
	    Get_Screen(temp_ras->ras_screen, SCR_COPY_FUN))
	    [FB_disp];
	Dispatch_Raster(ras, 0, -1);
	RenderCopy(temp_ras, FB_attrs, shape, ras, &temp_org);
        temp_ras->RAS_DATA = save_ptr;
        Destroy_Obj(shape);
        Destroy_Obj(temp_ras);
	wg_unlock(ras);
	Unlock_Cursor;
}


/****
 *
 * Write_Raster(ras, data, type)
 * Write the user's image data into the specified raster.
 *
 ****/
static void
write_raster(ras, data, type)
/*    --needs--                  */
FAST    RASTER  	ras;		/* RASTER object */
FAST    Unsgn8		*data;		/* -> data area */
FAST    RAS_data_type 	type;
{
        RASTER  	temp_ras;
        Unsgn8		*save_ptr;
        POINT_2D   	org;
	Unsgn32		width;

        if (!data) return;
	Lock_Cursor;
	wg_lock(ras);
	if (Shape_Raster(ras))
	  {
	    FB_col = 1;
	    FB_bcol = 0;
	    FB_plane_enable = ~0;
	    FB_disp = 0;
	    FB_rop = CTX_ROP_DRAW;
            temp_ras = Create_Raster(RAS_MEMORY, RAS_PRIVATEDATA);
	    switch (type & RAS_DEPTH_MASK)
	      {
		case RAS_DEPTH_1:
		Set_Raster(temp_ras, RAS_DEPTH, 1);
		if (ras->ras_depth_index != RAS_DEPTH_1)
	  	  {
bad:	   	    Destroy_Obj(temp_ras);
	   	    Error_Internal(SH_RAS_UNS_COMB,
			"Write_Raster: Unsupported raster depth combination.");
		    wg_unlock(ras);
		    Unlock_Cursor;
	   	    return;
	  	  }
		break;

		case RAS_DEPTH_8:
		Set_Raster(temp_ras, RAS_DEPTH, 8);
		if (ras->ras_depth_index != RAS_DEPTH_8) goto bad;
		break;

		case RAS_DEPTH_32:
		Set_Raster(temp_ras, RAS_DEPTH, 32);
		if (ras->ras_depth_index != RAS_DEPTH_32) goto bad;
       	      }
	    Set_Raster(temp_ras, RAS_DIM, Get_Raster(ras, RAS_DIM));
	    Point_I2D(&org, ras->RAS_ORG.x, ras->RAS_ORG.y);
            save_ptr = temp_ras->RAS_DATA;
            temp_ras->RAS_DATA = data;
            width = Get_Raster(ras, RAS_WIDTH);
            switch (temp_ras->RAS_DEPTH)
              {
           	case 1:
		temp_ras->RAS_LINEBYTES = (width + 7)/8;
                temp_ras->RAS_LINEBYTES =
                	((type & RAS_ALIGN_8) ?  temp_ras->RAS_LINEBYTES :
                  ((type & RAS_ALIGN_16) ? (temp_ras->RAS_LINEBYTES + 1) & ~1 :
			(temp_ras->RAS_LINEBYTES + 3) & ~3));
                break;

           	case 8:
		temp_ras->RAS_LINEBYTES = ((type & RAS_ALIGN_8) ?  width :
                		((type & RAS_ALIGN_16) ? (width + 1) & ~1 :
                                (width + 3) & ~3));
		break;

		case 32:
		temp_ras->RAS_LINEBYTES = width * 4;
		break;
	      }
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
	   		[0];
	    RenderCopy(ras, FB_attrs, &(ras->RAS_CLIP_AREA), temp_ras, &org);
            temp_ras->RAS_DATA = save_ptr;
            Destroy_Obj(temp_ras);
	  }
	wg_unlock(ras);
	Unlock_Cursor;
}


/****
 *
 * Store_Raster(ras, ctx)
 * Store screen area of context into raster.
 *
 ****/
static void
store_raster(ras, ctx)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;
{
extern	SHAPE	sh_shape_temp;
FAST	RASTER	srcras;
FAST	Sgn32	x, y;
FAST	SHAPE	srcshape;

	Lock_Cursor;
	wg_lock(ctx->CTX_RASTER);
	if (Clip_Raster(ctx->CTX_RASTER, ctx) && Shape_Raster(ras))
	  {
	    FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    FB_rop = ctx->CTX_ROP;
	    FB_plane_enable = ~0;
	    FB_disp = ctx->ctx_draw_disp & FB_ROP_FIELD;
	    srcras = Get_Context(ctx, CTX_RASTER);
	    FB_pen.x = ctx->CTX_RASTER_PEN.x + fracti(srcras->RAS_ORG.x);
	    FB_pen.y = ctx->CTX_RASTER_PEN.y + fracti(srcras->RAS_ORG.y);
/*
 * Get the clip shape of the destination raster (in screen space).
 * This is just the bounding box of the raster (not the clip path).
 */
            FB_pen.x = fracti(ras->RAS_ORG.x) - FB_pen.x;
	    FB_pen.y = fracti(ras->RAS_ORG.y) - FB_pen.y;
	    x = floorfr(FB_pen.x);
	    y = floorfr(FB_pen.y);
	    srcshape = &(srcras->ras_clip_shape);
	    Translate_Shape(srcshape, x, y);
	    Intersect_Shape(srcshape, &(ras->RAS_CLIP_AREA), sh_shape_temp);
	    Translate_Shape(srcshape, -x, -y);
/*
 * Copy the source raster into the destination, using the intersection
 * of the two clip paths
 */
	    FB_rnd_copy = *((RND_FUNC *)
			Get_Screen(ras->ras_screen, SCR_COPY_FUN))
			[FB_disp];

	    Dispatch_Raster(srcras, 0, -1);
	    RenderCopy(ras, FB_attrs, sh_shape_temp, srcras, &FB_pen);
	  }
	wg_unlock(ctx->CTX_RASTER);
	Unlock_Cursor;
}


/****
 *
 * Color_Raster(ras, col)
 * Load color into raster
 *
 ****/
static void
color_raster(ras, col)
/*    --needs--			 */
	RASTER	ras;
FAST	COLOR	*col;
{
	FB_col = Apply_Cmap(ras->RAS_CMAP, col);
}

/****
 *
 * Shape_Raster(ras, shape, ctx, opt, count, xoffset, yoffset)
 * Display_Shape(shape, ctx, opt)
 * Display_Rectangles(shape, ctx, opt, count, xoffset, yoffset)
 * Display shape or rectangle list on raster.
 *
 * options are:
 *   SHAPE_NOCLIP	Do not clip to context/raster clip
 *   SHAPE_DEVICE	Shape is in device coordinates (default is
 *			raster coordinates which needs translation)
 *   SHAPE_REPEAT	Repeat with same internal attributes as
 *			previous call - do not validate clip / attributes.
 *   SHAPE_RECTLIST	Shape is actually an X11 polyrectangle list.  List
 *			is assumed to be in raster coordinates.  
 *
 * xoffset and yoffset are offsets to adjust for X11 window borders.
 *
 ****/
static void
shape_raster(ras, shape, ctx, opt, count, xoffset, yoffset)
/*    --needs--		 */
FAST	RASTER	ras;		/* raster */
	SHAPE	shape;		/* path to display */
FAST	CONTEXT ctx;		/* context to display in */
FAST	Unsgn32	opt;		/* options */
	Unsgn32	count;	/* if rectlist, rectangle count */
	Sgn32	xoffset;	/* border offset */
	Sgn32	yoffset;	/* border offset */
{
extern	SHAPE	sh_shape_display_temp;
static	int	save_opt;
FAST	ENTRY	x, y;
	int	i, minx, miny;
	Sgn16	*xp;
static	Static_Obj(temp_shape, static struct class_SHAPE);


	/* deal with 16-bit overflow */
	if (opt & SHAPE_RECTLIST ) {
	    xp = (Sgn16 *)shape;
	    /* deal with 16-bit overflow */
	    for (i = count; i > 0; i--) {
		minx = Get_Raster(ras, RAS_XORG) + xoffset + *xp;
		if ((int)(minx + *((Unsgn16 *)(xp+2))) > 32767)
		    *((Unsgn16 *)(xp+2))  = 32767 - minx;
		miny = Get_Raster(ras, RAS_YORG) + yoffset + *(xp+1);
		if ((int)(miny + *((Unsgn16 *)(xp+3))) > 32767)
		    *((Unsgn16 *)(xp+3)) = 32767 - miny;
		xp += 4;
	    }
	}
	Lock_Cursor;				/* lock out cursor updates */
	wg_lock(ras);				/* lock if grabbed window */
	if (!(opt & SHAPE_REPEAT))		/* do validation? */
	  {
	   if (!(opt & SHAPE_NOCLIP))
	     {
		if (!Clip_Raster(ras, ctx))		/* validate clip */
		  {
		   save_opt = -1;
		   goto exit;
		  }
	     }
	   save_opt = opt;
	   if (!(save_opt & SHAPE_NOCLIP))
	      if (Get_Shape( &(ras->ras_clip_shape), SHAPE_RECT))
	      save_opt |= SHAPE_RECT_CLIP;
	   FB_rop = ctx->CTX_ROP;
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	   FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	   if (FB_fill_style = ctx->CTX_FILL_STYLE)
	     {
              FB_fill_style &= CTX_FILL_STIPPLED;
	      FB_fill_raster = ctx->CTX_FILL_RASTER;
	      FB_fill_origin = ctx->CTX_FILL_ORG;
	      FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	     }
	   FB_rnd_shape = ((RND_FUNC **) ((ras->ras_shape_clip * RND_OPERS) +
                Get_Screen(ras->ras_screen, SCR_FILL_FUN)))
                [RND_Shape][ctx->ctx_draw_disp];
	  }

	if (!(save_opt & SHAPE_NOCLIP))
	   if (Get_Shape( &(ras->ras_clip_shape), SHAPE_EMPTY)) goto exit;

	switch (save_opt)
	  {
	   case 0:
	   case SHAPE_REPEAT:
	   case SHAPE_RECT_CLIP:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT:
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);
	   if (Intersect_Shape( &(ras->ras_clip_shape),shape,
				sh_shape_display_temp)
	         && (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY)))
	            RenderShape(ras, FB_attrs, sh_shape_display_temp);
	   Translate_Shape(shape, -x, -y);
	   break;

	   case SHAPE_NOCLIP:
	   case SHAPE_REPEAT | SHAPE_NOCLIP:
	   case SHAPE_RECT_CLIP | SHAPE_NOCLIP:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP:
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Translate_Shape(shape, x, y);
	   RenderShape(ras, FB_attrs, shape);
	   Translate_Shape(shape, -x, -y);
	   break;

	   case SHAPE_RECTLIST | SHAPE_RECT_CLIP:
	   case SHAPE_RECTLIST | SHAPE_RECT_CLIP | SHAPE_NOCLIP:	   
	  {
	   FAST Sgn32 i = count;
/*
 *    NOTE - for polyrectangle list the coordinates are always in shorts
 *    and the shape here is really a list of 16 bit rectangle coordinates.
 */
	   FAST Sgn16 *rect_list = (Sgn16 *)shape;
	   FAST Sgn16 ulx, uly, lrx, lry;
	   FAST SHAPE clip = &(ras->ras_clip_shape);

	   x = Get_Raster(ras, RAS_XORG) + xoffset;
	   y = Get_Raster(ras, RAS_YORG) + yoffset;
	   Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	   do 
	      {
		ulx = x + *rect_list++;
		uly = y + *rect_list++;
		lrx = ulx + *rect_list++;
		lry = uly + *rect_list++;
		if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
		if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
		if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
		if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
		if ((lrx > ulx) && (lry > uly))
		  { 
		    Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		    RenderShape(ras, FB_attrs, &temp_shape);
		  }
	      }
	   while (--i > 0);
	  }
	   break;

	   case SHAPE_RECTLIST:
	   case SHAPE_RECTLIST | SHAPE_NOCLIP:	   
	  {
	   FAST Sgn32 i = count;
/*
 *    NOTE - for polyrectangle list the coordinates are always in shorts
 *    and the shape here is really a list of 16 bit rectangle coordinates.
 */
	   FAST Sgn16 *rect_list = (Sgn16 *)shape;
	   FAST Sgn16 ulx, uly, lrx, lry;
	   FAST SHAPE clip = &(ras->ras_clip_shape);

	   x = Get_Raster(ras, RAS_XORG) + xoffset;
	   y = Get_Raster(ras, RAS_YORG) + yoffset;
	   Static_Shape(&temp_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	   do 
	     {
	       ulx = x + *rect_list++;
	       uly = y + *rect_list++;
	       lrx = ulx + *rect_list++;
	       lry = uly + *rect_list++;
	       if (ulx < clip->SHAPE_XMIN) ulx = clip->SHAPE_XMIN;
	       if (uly < clip->SHAPE_YMIN) uly = clip->SHAPE_YMIN;
	       if (lrx > clip->SHAPE_XMAX) lrx = clip->SHAPE_XMAX;
	       if (lry > clip->SHAPE_YMAX) lry = clip->SHAPE_YMAX;
	       if ((lrx > ulx) && (lry > uly))
		 { 
		   Bound_Shape(&temp_shape, ulx, uly, lrx, lry);
		   Intersect_Shape(clip, &temp_shape,
					   sh_shape_display_temp);
		   if (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY))
		       RenderShape(ras, FB_attrs, sh_shape_display_temp);
		 }
	     }
	   while (--i > 0);
	  }
	   break;

	   case SHAPE_RECT_CLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_DEVICE:
	  {
	   FAST SHAPE clip = &(ras->ras_clip_shape);

	   if (!Get_Shape(shape, SHAPE_RECT) ||
	       (shape->SHAPE_XMIN < clip->SHAPE_XMIN) ||
	       (shape->SHAPE_YMIN < clip->SHAPE_YMIN) ||
	       (shape->SHAPE_XMAX > clip->SHAPE_XMAX) ||
	       (shape->SHAPE_YMAX > clip->SHAPE_YMAX))
	      goto devclip;
	  }

	   case SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_NOCLIP | SHAPE_DEVICE:
	   case SHAPE_RECT_CLIP | SHAPE_REPEAT | SHAPE_NOCLIP | SHAPE_DEVICE:
	   RenderShape(ras, FB_attrs, shape);
	   break;

	   case SHAPE_DEVICE:
	   case SHAPE_REPEAT | SHAPE_DEVICE:
devclip:
	   if( Intersect_Shape( &(ras->ras_clip_shape), shape,
				sh_shape_display_temp)
	         && (!Get_Shape(sh_shape_display_temp, SHAPE_EMPTY)))
	            RenderShape(ras, FB_attrs, sh_shape_display_temp);
	   break;
	  }
exit:	wg_unlock(ras);
	Unlock_Cursor;
}


/****
 *
 * Vectors_Raster(ras, ctx, pts, count, type, xoff, yoff);
 * Display_Vectors(ctx, pts, count, type, xoff, yoff);
 *
 * Display untransformed vectors on raster.  
 * 
 * pts is a list of signed 16 bit x,y pairs.
 * count is the total number of vertices or segments.
 * types are: 0 = absolute polyline with first vertex assumed to be abs. move.
 *	      1 = relative polyline with first vertex assumed to be abs. move.
 *	      2 = absolute line segments (move, draw, move, draw, ...).
 *    NOTE - for pts the coordinates are always in shorts
 *    regardless of the size of a shape ENTRY
 * xoffset and yoffset are per vector offsets to adjust for X11 window borders.
 *
 ****/
void
sh_fb_Vectors_Raster(ras, ctx, pts, count, type, xoff, yoff)
/*    --needs--		 */
	FAST RASTER ras;	/* raster */
	FAST CONTEXT ctx;	/* context to display in */
	FAST Sgn16 *pts;	/* vector list */
	FAST Sgn32 count;	/* total number of vertices or segments */
	Unsgn32 type;		/* type of vector list */
	Sgn32 xoff;		/* border offset */
	Sgn32 yoff;		/* border offset */
{
	RND_FUNC *rnd_func;
	extern int sh_fb_Vect();
	void sh_fb_Vectors_Path();
	void sh_fb_Vectors_RenderLine();

	Lock_Cursor;		/* lock out cursor updates */
	wg_lock(ras);		/* lock if grabbed window */

	/* validate clip */
	if (!Clip_Raster(ras, ctx))
		goto exit;

	/* use paths */
	if ((ctx->CTX_LINE_SIZE > 0) ||
		(ctx->CTX_LINE_STYLE && ctx->CTX_FILL_STYLE)) {
		sh_fb_Vectors_Path(ctx, pts, count, type, xoff, yoff);
		goto exit;
	}

	CHK_CURSOR_DEV(ras, ras->ras_clip_shape.SHAPE_YMIN,
		ras->ras_clip_shape.SHAPE_YMAX,
		ras->ras_clip_shape.SHAPE_XMIN,
		ras->ras_clip_shape.SHAPE_XMAX);

	xoff += ras->RAS_ORG.x;
	yoff += ras->RAS_ORG.y;

	if (ras->ras_depth_index == RAS_DEPTH_8)
		FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	else
		FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));

	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	FB_rop = ctx->CTX_ROP;
	FB_xorg = fracti(ras->RAS_ORG.x);
	FB_yorg = fracti(ras->RAS_ORG.y);
	FB_area_style = ctx->CTX_AREA_STYLE;
	FB_disp = ctx->ctx_draw_disp & (FB_ROP_FIELD | FB_DRAW_PLANES);
	FB_ctx = ctx;

	if (ctx->CTX_LINE_STYLE) {
		FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		{
		    fract	*tDashPat;
		    int		tDashOff;

		    tDashPat = (fract *) Get_Context(ctx, CTX_LINE_PATTERN);
		    tDashOff = (int) Get_Pat(tDashPat, PAT_OFFSET);
		    FB_dash_offset = tDashOff;
		    FB_dash_pat = (fract *) Get_Pat(tDashPat, PAT_DATA);
		}
		FB_dash_idx = 0;

		rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			Get_Screen(ras->ras_screen, SCR_DASH_FUN);
	}
	else {
		rnd_func = (ras->ras_shape_clip * RND_OPERS) +
			Get_Screen(ras->ras_screen, SCR_STROKE_FUN);
	}

	FB_rnd_line = ((RND_FUNC **) rnd_func)
		[RND_Line][(Unsgn32) ctx->CTX_FILL_STYLE];

	if (ctx->CTX_FILL_STYLE) {
		FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		FB_fill_style = ctx->CTX_FILL_STYLE & CTX_FILL_STIPPLED;
		FB_fill_raster = ctx->CTX_FILL_RASTER;
		FB_fill_origin = ctx->CTX_FILL_ORG;

	}
#if sparc
	/* solid, zero width, memory... */
	else if (FB_rnd_line == (RND_FUNC) sh_fb_Vect) {
#ifndef NEWSHAPE
		(void) sh_fb_DC_Vectors(ras, pts, count, type, xoff, yoff);
#else
	    int npts,i;
	    ENTRY *longpts;
	/* sh_fb_DC_Vectors will be using ENTRY for pts - which is 32 bits */
	        npts = ((type==2) ? (count*4) : (count*2));
		/* temporary 32 bit holder of information */
	        longpts = (ENTRY *)palloc(0, npts*sizeof(ENTRY));
		for ( i=0; i<npts; i++) {
		    *(longpts+i) = *(pts+i);
		}
		(void) sh_fb_DC_Vectors(ras,longpts, count, type, xoff, yoff);
		pfree(longpts);
#endif NEWSHAPE
		goto exit;
	}
#endif

	FB_rnd_shape = ((RND_FUNC **) rnd_func)[RND_Shape][ctx->ctx_draw_disp];

	/* do it line by line */
	sh_fb_Vectors_RenderLine(ras, pts, count, type, xoff, yoff);

exit:
	wg_unlock(ras);
	Unlock_Cursor;
}


void
sh_fb_Vectors_Path(ctx, pts, count, type, xoff, yoff)
	FAST CONTEXT ctx;	/* context to display in */
/*
 *    NOTE - for pts the coordinates are always in shorts
 *    regardless of the length of ENTRY
 */
	FAST Sgn16 *pts;	/* vector list */
	FAST Sgn32 count;	/* total number of vertices or segments */
	Unsgn32 type;		/* type of vector list */
	Sgn32 xoff;		/* border offset */
	Sgn32 yoff;		/* border offset */
{
	FAST    Sgn32 x, y;
	static  Sgn32 fx,fy;
	static  Sgn32 lx,ly;

	switch (type) {
	case 0:		/* absolute polyline */
		fx = x = pts[0] + xoff;
		fy = y = pts[1] + yoff;
		Draw_I2D(ctx, PT_MOVE, x, y);
		while (--count > 0) {
			x = pts[2] + xoff;
			y = pts[3] + yoff;
			Draw_I2D(ctx, PT_LINE, x, y);
			pts += 2;
		}
	/* Check if the first and last point are same */
		if (fx == x && fy == y) 
		    CloseSubpath(ctx);
		break;

	case 1:		/* relative polyline */
		fx = lx = x = pts[0] + xoff;
		fy = ly = y = pts[1] + yoff;
		Draw_I2D(ctx, PT_MOVE, x, y);
		while (--count > 0) {
			lx += x = pts[2];
			ly += y = pts[3];
			Draw_I2D(ctx, PT_LINEREL, x, y);
			pts += 2;
		}
	/* Check if the first and last point are same */
		if (fx == lx && fy == ly) 
		    CloseSubpath(ctx);
		break;

	case 2:		/* absolute line segments */
		while (--count >= 0) {
			x = pts[0] + xoff;
			y = pts[1] + yoff;
			Draw_I2D(ctx, PT_MOVE, x, y);
			x = pts[2] + xoff;
			y = pts[3] + yoff;
			Draw_I2D(ctx, PT_LINE, x, y);
			pts += 4;
		}
		break;
	}
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_HOLLOW);
	Display_Context(ctx, CTX_RENDER_FLUSH);
	Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
}


void
sh_fb_Vectors_RenderLine(ras, pts, count, type, xoff, yoff)
	FAST RASTER ras;	/* raster */
/*
 *    NOTE - for pts the coordinates are always in shorts
 *    regardless of the length of ENTRY
 */
	FAST Sgn16 *pts;	/* vector list */
	FAST Sgn32 count;	/* total number of vertices or segments */
	Unsgn32 type;		/* type of vector list */
	FAST Sgn32 xoff;	/* border offset */
	FAST Sgn32 yoff;	/* border offset */
{
	POINT_2H	p;

	/* have to reset dashing for each vector of a polysegment */
	Unsgn32 orig_dash_idx;
	Unsgn32 orig_dash_offset;
	/* low level code remembers what this var used to
	int fixdash; */

	switch (type) {
	case 0:	/* absolute polyline */
		p.x = fracti(pts[0] + xoff);
		p.y = fracti(pts[1] + yoff);
		while (--count > 0) {
			FB_pen.x = p.x;
			FB_pen.y = p.y;
			p.x = fracti(pts[2] + xoff);
			p.y = fracti(pts[3] + yoff);
			RenderLine(ras, &p);
			pts += 2;
		}
		break;

	case 1:	/* relative polyline */
		p.x = fracti(pts[0] + xoff);
		p.y = fracti(pts[1] + yoff);
		while (--count > 0) {
			FB_pen.x = p.x;
			FB_pen.y = p.y;
			p.x += fracti(pts[2]);
			p.y += fracti(pts[3]);
			RenderLine(ras, &p);
			pts += 2;
		}
		break;

	case 2:	/* absolute line segments */
		while (--count >= 0) {
			FB_pen.x = fracti(pts[0] + xoff);
			FB_pen.y = fracti(pts[1] + yoff);
			p.x = fracti(pts[2] + xoff);
			p.y = fracti(pts[3] + yoff);
			RenderLine(ras, &p);
			pts += 4;
		}
		break;
	}
}


/****
 *
 * clear_raster(ras, ctx)
 * Clears a raster
 *
 ****/
static void
clear_raster(ras, ctx)
/*    --needs--			 */
FAST	RASTER	ras;
FAST	CONTEXT ctx;
{
FAST	SHAPE	clip;

	Lock_Cursor;
	wg_lock(ras);
	if (clip = Shape_Raster(ras))
	  {
	   FB_disp = ctx->ctx_draw_disp & FB_DRAW_PLANES;
	   FB_rop = CTX_ROP_DRAW;
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	   FB_rnd_shape = ((RND_FUNC **) 
	   	Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];
	   RenderShape(ras, FB_attrs, clip);
	  }
	wg_unlock(ras);
	Unlock_Cursor;
}

/****
 *
 * Poly_Glyph(ras, ctx, gr, n, opt, org, dim)
 * Display glyph list within a context.
 *
 ****/
static
glyph_raster(ras, ctx, gr, n, org, dim, opt)
/*    --uses--			 */
FAST	RASTER	ras;
FAST	CONTEXT	ctx;		/* context to display in */
	GLYPH_REF *gr;		/* glyph reference list */
	Unsgn16	n;		/* number of glyph references */
FAST	POINT_2D *org;		/* upper left corner of bounding box */
FAST	POINT_2D *dim;		/* pixel dimensions of bounding box */
	Unsgn32	opt;		/* optimization flags */
{
/*    --uses--			 */
extern	SHAPE	sh_shape_temp, sh_shape_temp2;
FAST	Sgn32	x,y;
        /* these two points are used for integer coordinates not fracts */
	POINT_BI2D 	o, d;
	SHAPE	clip = 0;

	if (!n) return;
	Lock_Cursor;
	wg_lock(ras);

#ifndef NEWSPLATE
	if (!Clip_Raster(ras, ctx))
#else
/* for newsplate recording we record all glyphs even if outside of */
/* the clipping boundary, so just continue */
	if (!Clip_Raster(ras, ctx) && Get_Raster(ras,RAS_TYPE) != RAS_RECORD)
#endif /* NEWSPLATE */
	  {
	    wg_unlock(ras);
	    Unlock_Cursor;
	    return;
	  }
	FB_ctx = ctx;
/*
 * if cursor needs removed, do it
 */
	x = org->x + fracti(ras->RAS_ORG.x);
	y = org->y + fracti(ras->RAS_ORG.y);

	CHK_CURSOR_RAS(ras, y, y + dim->y, x, x + dim->x);

/*
 * if X11 image text, first clear bounding box to background color
 */
	if (opt & GLYPH_OPT_CLEAR)
	  {
/*
 * convert org and dim to device coordinates
 */
	   x = Get_Raster(ras, RAS_XORG);
	   y = Get_Raster(ras, RAS_YORG);
	   Point_B2D(&o, x + floorfr((org)->x), y + floorfr((org)->y));
	   Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));
	   FB_fill_style = CTX_FILL_SOLID;
	   FB_disp = 0;
	   FB_rop = CTX_ROP_DRAW;
	   switch(ras->ras_depth_index)
	     {
		case RAS_DEPTH_1:
		FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_8:
		FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		case RAS_DEPTH_32:
		FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
		break;

		default:
		FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	     }
	   FB_rnd_shape = ((RND_FUNC **) 
	   	Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];

#ifdef __STDC__
	   switch ((int)Inside_Shape( &(ras->ras_clip_shape), &o, &d))
#else
	   switch (Inside_Shape( &(ras->ras_clip_shape), &o, &d))
#endif
	     {
	      case SHAPE_INSIDE:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      if (!Get_Shape(sh_shape_temp, SHAPE_EMPTY))
		 RenderShape(ras, FB_attrs, sh_shape_temp);
	      break;

	      case SHAPE_TOUCH:
	      Box_Shape(sh_shape_temp, o.x, o.y, d.x, d.y);
	      if(  Intersect_Shape( &(ras->ras_clip_shape), sh_shape_temp,
			sh_shape_temp2) && 
	           (!Get_Shape(sh_shape_temp2, SHAPE_EMPTY)))
		 RenderShape(ras, FB_attrs, sh_shape_temp2);
	      break;

	      case SHAPE_OUTSIDE:
	      wg_unlock(ras);
	      Unlock_Cursor;
	      return;
	     }
	  }
	FB_fill_style = Get_Context(ctx, CTX_FILL_STYLE);
	FB_fill_origin = ctx->CTX_FILL_ORG;
	FB_fill_raster = ctx->CTX_FILL_RASTER;
	FB_disp = ctx->ctx_draw_disp & (FB_DRAW_PLANES | FB_ROP_FIELD);
	FB_rop = ctx->CTX_ROP;
	FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	switch(ras->ras_depth_index)
	  {
	    case RAS_DEPTH_1:
	    FB_col = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_1(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    break;

	    case RAS_DEPTH_8:
	    FB_col = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    break;

	    case RAS_DEPTH_32:
	    FB_col = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = APPLY_CMAP_32(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	    break;

	    default:
	    FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	    FB_bcol = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	  }
	FB_rnd_glyph = ((RND_FUNC *)
		Get_Screen(ras->ras_screen, SCR_GLYPH_FUN)) [FB_fill_style];
	RenderGlyph(ras, FB_attrs, gr,n,org,dim,opt,clip);
	wg_unlock(ras);
	Unlock_Cursor;
}

/****
 *
 * sh_Print_Raster(ras)
 * Print raster information
 *
 ****/
#ifdef DEBUG
static void
print_raster(ras)
/*    --needs--			 */
	RASTER	ras;
{
	printf("RAS_ORG = %d, %d\n",
		Get_Raster(ras, RAS_XORG), Get_Raster(ras, RAS_YORG));
	printf("RAS_DIM = %d, %d\n",
		Get_Raster(ras, RAS_WIDTH), Get_Raster(ras, RAS_HEIGHT));
	printf("RAS_DEPTH = %d\n", ras->RAS_DEPTH);
	printf("RAS_PLANE_ENABLE = 0X%x\n", ras->RAS_PLANE_ENABLE);
	printf("RAS_AREA_STYLE = 0X%x\n", ras->RAS_AREA_STYLE);
	printf("ras_type_index = %d\n", ras->ras_type_index);
}
#else
static void print_raster(){}
#endif

/****
 *
 * mem_destroy_ras(ras)
 * Destroy memory raster and all storage associated with it.
 *
 * notes:
 * 1) dereference color map
 * 2) dereference clip path
 * 3) remove clip shape
 * 4) dereference raster memory
 *
 ****/
static void
mem_destroy_ras(ras)
/*    --needs--			 */
	RASTER	ras;		/* raster to destroy */
{
	sh_Destroy_Raster(ras);
	if (Get_Raster(ras, RAS_SHARED_RETAINED))
	    Set_Raster(ras, RAS_SHARED_RETAINED, 0);
	if (Get_Raster(ras, RAS_SHARED_PIXMAP))
	    Set_Raster(ras, RAS_SHARED_PIXMAP, 0);
	if ((!ras->ras_private) && (ras->RAS_DATA != NULL))
	        Destroy_Obj(ras->RAS_DATA);
}


static RASTER
copy_raster(ras)
    FAST	RASTER ras;
{
  FAST RASTER ret;

  if (!ras) return ras;
  
  ret = (RASTER)Copy_Obj(ras,0);

  if (ras->ras_screen) Use_Obj(ras->ras_screen);

  Static_Shape(&(ret->RAS_CLIP_AREA), SHAPE_FIXSIZE, 0);
  Copy_Shape(&(ras->RAS_CLIP_AREA), &(ret->RAS_CLIP_AREA), 0, 0);
  Static_Shape(&(ret->ras_clip_shape), SHAPE_FIXSIZE, 0);
  Copy_Shape(&(ras->ras_clip_shape), &(ret->ras_clip_shape), 0, 0);
  if (Get_Raster(ras,RAS_MPG)) {
    ret->RAS_MPG = (MPG)malloc(sizeof(struct sh_mpg));
    xnewscopy(ret->RAS_MPG,ras->RAS_MPG,sizeof(struct sh_mpg));
    /* This is where we should copy the CT object and the private data too */
  }
  return ret;
}


/****
 *
 * Init_Device_Raster(ras, uninstall)
 * Initialize the raster device.
 * 
 * called on startup and shutdown to reset all plane groups, 
 * and clear the screen to black
 * 
 ****/
static int
init_device_raster(ras, uninstall)
    FAST RASTER ras;
    int		uninstall;
{
} 


static int
nograb_raster(ras, flag)
	RASTER	ras ;
	int	flag ;
{
	return 0 ;
}

#ifdef ndef
    char blankmap[MAX_CMAP_SIZE], allocmap[MAX_CMAP_SIZE*3];
    static CONTEXT ctx = 0;
    SCREEN scr = ras->ras_screen;
    VISUAL_INFO vinfo;
    int i, k;
    PER_VISUAL_INFO pvi;
    int oldvi, oldhwcmap;
    COLOR color;
    int ci;
    CT ct;

    vinfo = (VISUAL_INFO) Get_Raster(ras, RAS_VISUAL_INFO);

    if (! ctx)
	if ((ctx = Create_Context(CTX_GENERIC, ras)) == NULL) 
	    return 0;

    Set_Context(ctx, CTX_RASTER, ras);

    memset(blankmap, 0, sizeof(blankmap));
    memset(allocmap, 1, sizeof(allocmap));

    oldvi = Get_Raster(ras, RAS_VISUAL_INDEX);

    for (i = 0, pvi = vinfo->vinfo; i < vinfo->nvinfo; i++, pvi++) {
	Set_Raster(ras, RAS_VISUAL_INDEX, i);

	if ((ct = Create_Ct(ras, i)) == NULL)
	    return 0;

	/*
	 * mono devices are, of course, reversed
	 */
	ci = Get_Raster(ras, RAS_DEPTH)==1? -1 : 0;
	Set_Context(ctx, CTX_BACK_COLOR, Color_Index(&color, ci));

	Set_Ct(ct, CT_FORCE_LOAD, 1);

	Load_Ct(ct, blankmap, blankmap, blankmap, allocmap);

	Install_Ct(ct);
	oldhwcmap = Get_Ct(ct, CT_HW_CMAP);
	
	for (k = 0; k < pvi->number_hwcmaps; k++) {
	    Set_Ct(ct, CT_HW_CMAP, k);
	    Load_Ct(ct, blankmap, blankmap, blankmap, allocmap);
	}

	/*
	 * we don't uninstall when we exit, since that might end up 
	 * putting non-black values in the colormap.  The destroy is
	 * OK since it won't do the install.
	 */

	Set_Ct(ct, CT_HW_CMAP, oldhwcmap);	/*be sure to uninstall the right one*/

	if (uninstall)
	    Uninstall_Ct(ct);

	Destroy_Ct(ct);
	Clear_Context(ctx);
    }

    if (uninstall) {
	/* KLUGE: because we cannot count on always
	 * restoring the console device when we exit, we need to make sure that
	 * we set the device in question to black on white colormap when we exit.
	 * we know we're exiting, because uninstall is False.
	 */
	char black[MAX_CMAP_SIZE];

	memset(black, -1, sizeof(black));

	if ((ct = Create_Ct(ras, 0)) == NULL)
	    return 0;

	Set_Ct(ct, CT_FORCE_LOAD, 1);
	Set_Ct(ct, CT_HW_CMAP, 0);
	Load_Ct(ct, black, black, black, allocmap);
	Install_Ct(ct);
	Destroy_Ct(ct);
    }

    Set_Raster(ras, RAS_VISUAL_INDEX, oldvi);

    return 1;
}
#endif


/*
 * Memory Raster function dispatch tables
 */
extern	sh_fb_Attach_Raster();
extern	sh_fb_Path_Raster();
extern	sh_fb_Image_Raster();
extern	sh_fb_DC_Plot_Points();

CLASS_OPER  sh_Ops_Raster[] = {
   (CLASS_OPER)	mem_destroy_ras,
   (CLASS_OPER)	init_raster,
   (CLASS_OPER)	get_raster,
   (CLASS_OPER)	sh_set_raster,
   (CLASS_OPER)	print_raster,
   (CLASS_OPER)	sh_fb_Read_Raster,
   (CLASS_OPER)	write_raster,
   (CLASS_OPER)	sh_display_raster,
   (CLASS_OPER)	store_raster,
   (CLASS_OPER)	sh_fb_Attach_Raster,
   (CLASS_OPER)	sh_fb_Path_Raster,
   (CLASS_OPER)	color_raster,
   (CLASS_OPER)	clear_raster,
   (CLASS_OPER)	dispatch_raster,
   (CLASS_OPER)	glyph_raster,
   (CLASS_OPER)	sh_fb_Image_Raster,
   (CLASS_OPER)	sh_fb_DC_Plot_Points,
   (CLASS_OPER) sh_fb_Clip_Raster,
   (CLASS_OPER) shape_raster,
   (CLASS_OPER) sh_fb_Vectors_Raster,
   (CLASS_OPER) copy_raster,		/* copy */
   (CLASS_OPER) nograb_raster,		/* op_grab? */
   (CLASS_OPER) init_device_raster, 	/*init_device_raster*/
		NULL,
};
