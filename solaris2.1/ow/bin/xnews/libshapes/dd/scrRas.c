#ident "@(#)scrRas.c	23.20 91/07/07 LIBSHAPES/DD SMI"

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
 *       @@@   @@@   @@@@
 *      @     @      @   @
 *       @@@  @      @@@@
 *          @ @      @  @
 *       @@@   @@@   @   @
 *
 *	Screen raster support routines
 *
 ****/
#include "di/shapes.h"
#include "sh_class.h"
#include "sh_win_grab.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "sh_PATH.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "di/path.h"
#include "sh_mpg.h"

/****
 *
 * sh_SVnext
 * Pointer to the next open sh_Scr_Virt entry
 *
 ****/
extern  SCREEN  *sh_SVnext;

/****
 *
 * Init_Raster(ras, name)
 * Dimensions default to the size of the entire screen.
 * Depth is initialized to the depth of the screen.
 * 
 * returns:
 *   -> RASTER structure initialized, NULL on error
 *
 * notes:
 * Scr_Virt contains entries for all open logical framebuffers. Before opening
 * the named device, we check to see if it is already in Scr_Virt. If so,
 * the raster is initialized from the Scr_Virt entry. If not, the physical
 * device is opened if necessary and the virtual device is opened.
 *
 *
 ****/
static RASTER
init_raster(ras, type, name)
/*    --needs--			 */
FAST	RASTER		ras;
	RAS_type	type;
	char		*name;
{
/*    --uses--                   */
local   SCREEN  *sh_SVnext;	/* next open Scr_Virt entry */
FAST    SCREEN  screen;         /* screen created */

/*
 * Search the frame buffer description table to see if the logical frame
 * buffer is already open. If so, copy initialize raster and return.
 * If not, add an entry for the frame buffer to the table.
 */
       {
	FAST SCREEN *scrptr;

	scrptr = &sh_Scr_Virt[1];
	while (scrptr < sh_SVnext)
	  {
	   screen = *scrptr;
	   if (strcmp(name, Get_Screen(screen, SCR_NAME)) == 0)
	      goto initras;
	   ++scrptr;
	  }
       }
/*
 * Allocate a frame buffer descriptor table entry for this screen raster
 */
	if ((name == NULL) || (*name == 0))
	  {
	   Fatal_Internal(SH_RAS_INIT_NULL_FB_NAME,
		"\nInit_Raster: NULL frame buffer name.");
	   goto bad;
	  }
	if (strlen(name) > FB_NAME_SIZE)
	  {
	   Fatal_Internal(SH_RAS_INIT_FB_NAME_LENGTH,
		"\nInit_Raster: Frame buffer name too long.");
	   goto bad;
	  }
	if (sh_SVnext > &sh_Scr_Virt[SCR_VIRT_MAX])
	  {
	   Fatal_Internal(SH_RAS_INIT_FB_COUNT,
		"\nInit_Raster: Too many frame buffers open.");
bad:	   Destroy_Obj(ras);
	   return (NULL);
	  }
/*
 * See if the frame buffer is a normal Sun FB or if it requires
 * special processing. Specific names in the sh_FBspec table will
 * have different open / initialize routines than normal Sun FB's
 */
       {
	FAST    SCRDEV  *sdev;

	sdev = &sh_Scr_Dev[-1];
	while ((++sdev)->sd_name)
	   if (strncmp(name, sdev->sd_name, strlen(sdev->sd_name)) == 0)
	      break;
	if (!(screen = Create_Screen(name, sdev->sd_open)))
	   goto bad;
       }
initras:
	ras->ras_type_index = RAS_SCR;
	Static_Shape(&(ras->RAS_CLIP_AREA), SHAPE_FIXSIZE, 0);
	Static_Shape(&(ras->ras_clip_shape), SHAPE_FIXSIZE, 0);
	ras = Attach_Screen(screen, ras);
	return (ras);
}

/****
 *
 * Destroy_Raster(ras)
 * Destroy SCREEN RASTERS only.
 *
 ****/
static void
destroy_raster(ras)
/*    --needs--			 */
FAST	RASTER	ras;
{
	CLASS super_class;
extern	void	sh_Destroy_Raster();

	super_class = Get_Class(Get_Obj(ras, OBJ_CLASS), CLASS_SUPER);
	Call_Obj(ras,super_class.id,RAS_OP_Destroy)(ras);
  	sh_Destroy_Raster(ras);
}


/****
 *
 * Get_Raster(ras, attr)
 * Get raster attribute for SCREEN RASTERS only.
 *
 * Set_Raster(ras, attr, val)
 * Set raster attribute for SCREEN RASTERS only.
 *
 * Raster Attributes are:
 *   RAS_TYPE		(read only) raster type
 *   RAS_DEPTH		(read only) depth of raster (1, 2, 4, 8)
 *   RAS_CURSOR_OVERLAP	flag indicating cursor overlaps raster
 *   RAS_DIM		(POINT_B2D *) dimension of raster in pixels
 *   RAS_PLANE_ENABLE	pixel planes mask
 *   RAS_CMAP		color map for raster (read only)
 *   RAS_CLIP_AREA	clip area
 *   RAS_AREA_STYLE	clip path area closure style
 *
 *   RAS_WIN_FD         Sunview compatibility frame buffer file descriptor
 *			(Screen rasters only)
 *
 ****/
static int
get_raster(ras, attr)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
{
/*    --uses--			 */
	switch (attr)
       {
        case RAS_WIN_FD:
	return (Get_Screen(ras->ras_screen, SCR_WIN_FD));

#ifdef	WINDOWGRABBER
        case RAS_WIN_GRAB:
	return (wg_get_grab(ras));
#endif

      case RAS_VISUAL_INFO:
	return (int) Get_Screen(ras->ras_screen, SCR_VISUAL_INFO);

      case RAS_BUFFER_INFO:
	{
	    MPG mpg = Get_Raster(ras, RAS_MPG);
	    if (mpg) {
		VISUAL_INFO vi = Get_Raster(ras, RAS_VISUAL_INFO);
		return vi->vinfo[mpg->visual_index].number_buffers;
	    } else
	      return 0;
	}

	default:
	  {
	    CLASS super_class;
	    super_class = Get_Class(Get_Obj(ras, OBJ_CLASS), CLASS_SUPER);
	    return((int)Call_Obj(ras,super_class.id,RAS_OP_Get)(ras,attr));
       }
       }
}

/****
 *
 * Set_Raster(ras, attr, val)
 * Set raster attribute for screen raster
 *
 ****/
static void
set_raster(ras, attr, val)
/*    --needs--			 */
FAST	RASTER	ras;
	RAS_attr attr;
FAST	int	val;
{
/*    --uses--			 */
	switch (attr)
       {
	case RAS_PLANE_ENABLE:
	ras->RAS_PLANE_ENABLE = val;
	break;
/*
 * RAS_EXTERN_CURSOR External cursor position updating.
 */
	case RAS_EXTERN_CURSOR:
	SCR_EXTERN_CURSORset(ras->ras_screen, val);
	break;
/*
 * RAS_EXTCUR_IMAGE_LOCK External cursor image updating lock manipulation.
 */
	case RAS_EXTCUR_IMAGE_LOCK: {
	/*INT_FUNC *lock_fun = SCR_EXTCUR_IMAGE_LOCK_FUNget(ras->ras_screen);*/
	unsigned int (*lock_fun)() = (INT_FUNC) SCR_EXTCUR_IMAGE_LOCK_FUNget(
					ras->ras_screen);
	/* If no routine to call through, then take val at face value */
	ras->ras_screen->SCR_EXTCUR_IMAGE_LOCK = (lock_fun == (INT_FUNC)0)?
	  val:
	  lock_fun( SCR_EXTCUR_IMAGE_LOCK_HANDLEget(ras->ras_screen), val);
	break;
	}
	case RAS_EXTCUR_IMAGE_LOCK_FUN:
	SCR_EXTCUR_IMAGE_LOCK_FUNset(ras->ras_screen, (INT_FUNC *)val);
	break;
	case RAS_EXTCUR_IMAGE_LOCK_HANDLE:
	SCR_EXTCUR_IMAGE_LOCK_HANDLEset(ras->ras_screen, (unsigned char *)val);
	break;
/*
 * Resize raster.
 * Recompute raster clip shape.
 * Clears ras_clip_area_set flag and sets ras_clip_key to indicate raster clip
 * shape has changed
 */
	case RAS_DIM:
	ras->RAS_DIM = *((COORD_2D *) val);
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
	if (ras->RAS_DB_SIBLING)
	   {
	    /* propagate to all siblings */
	    RASTER	r = ras->RAS_DB_SIBLING;
	    do {
		r->RAS_DIM = *((COORD_2D *) val);
		r->ras_clip_area_set = 0;
		r->ras_clip_key = GET_KEY();
		r = r->RAS_DB_SIBLING;
	    } while ((r != NULL) && (r != ras));
	   }
	break;
/*
 * Move raster.
 * Translate raster clip shape to new position.
 * sets ras_clip_key to indicate raster clip
 * shape has changed
 */
        case RAS_ORG:
	ras->RAS_ORG = *((COORD_2D *) val);
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
	if (ras->RAS_DB_SIBLING)
	   {
	    /* propagate to all siblings */
	    RASTER	r = ras->RAS_DB_SIBLING;
	    do {
		r->RAS_ORG = *((COORD_2D *) val);
		r->ras_clip_area_set = 0;
		r->ras_clip_key = GET_KEY();
		r = r->RAS_DB_SIBLING;
	    } while ((r != NULL) && (r != ras));
	   }
	break;
/*
 * RAS_ANTI_ALIAS
 * Set antialiasing switch
 */
        case RAS_ANTI_ALIAS:
        ras->RAS_ANTI_ALIAS = val;
        break;
/*
 * RAS_CURSOR_OVERLAP
 * Set flag indicating cursor overlaps raster
 */
        case RAS_CURSOR_OVERLAP:
        ras->RAS_CURSOR_OVERLAP = val;
        break;
/*
 * Set raster clip area.
 * Recompute raster clip shape. Save the key of the clip path
 * in the raster so we can later determine if the raster clip
 * path changes.
 * Either a shape or a path can be used to describe the area.
 */
	case RAS_CLIP_AREA:
	{
	SHAPE temp = &(ras->RAS_CLIP_AREA);
	ras->ras_clip_key = GET_KEY();
	if (val)
	  {
	   if (Get_Obj(val, OBJ_BASE) == CLASS_PATH)
	      Path_Shape(temp, val, ras->RAS_AREA_STYLE);
	   else
	      Copy_Shape((SHAPE)val, temp, 0, 0); /* OOM OK - Assume data valid */
	   ras->ras_clip_area_set = 1;
	   if (ras->RAS_DB_SIBLING)
	    {
	      /* propagate changes to all siblings */
	      RASTER	r = ras->RAS_DB_SIBLING;
	      do {
		  Copy_Shape(temp, &(r->RAS_CLIP_AREA), 0, 0);
		  r->ras_clip_area_set = 1;
		  r->ras_clip_key = ras->ras_clip_key;
		  r = r->RAS_DB_SIBLING;
	      } while ((r != NULL) && (r != ras));
	    }
	  }
	  else
	  {
	   Destroy_Shape_Data(temp);
	   ras->ras_clip_area_set = 0;
	   if (ras->RAS_DB_SIBLING)
	     {
	      /* propagate changes to all siblings */
	       RASTER	r = ras->RAS_DB_SIBLING;
	       do {
		  Destroy_Shape_Data(&(r->RAS_CLIP_AREA));
		  r->ras_clip_area_set = 0;
		  r->ras_clip_key = ras->ras_clip_key;
		  r = r->RAS_DB_SIBLING;
	       } while ((r != NULL) && (r != ras));
	     }
	  }
	wg_set_clip(ras);
	break;
	}
/*
 * RAS_AREA_STYLE
 * Set raster area style
 */
	case RAS_AREA_STYLE:
	ras->RAS_AREA_STYLE = (CTX_area_style) val;
	break;
/*
 * RAS_WIN_FD
 * Set Sunview compatibility frame buffer file descriptor.
 */
	case RAS_WIN_FD:
	Set_Screen(ras->ras_screen, SCR_WIN_FD, val);
	break;

/*
 * RAS_WIN_GRAB
 * Window grabber status. Enable/Disable window grabber. (old protocol)
 */
#ifdef	WINDOWGRABBER
        case RAS_WIN_GRAB:
	(void) wg_set_grab(ras, val, 0);

	/*
	 * Intentional fall thru, notify super class of Window Grab status
	 */
#endif

	default:
	  {
	    CLASS super_class;
	    super_class = Get_Class(Get_Obj(ras, OBJ_CLASS), CLASS_SUPER);
	    Call_Obj(ras, super_class.id, RAS_OP_Set)(ras, attr, val);
       }
       }
}

/****
 *
 * RASTER object dispatch vector
 *
 ****/
	CLASS_OPER  sh_Ops_Sras[RAS_OPERS] = {
   (CLASS_OPER)	destroy_raster,
   (CLASS_OPER)	init_raster,
   (CLASS_OPER)	get_raster,
   (CLASS_OPER)	set_raster,
};
