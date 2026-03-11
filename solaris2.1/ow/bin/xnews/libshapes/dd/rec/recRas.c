#ident "@(#)recRas.c	1.8 91/07/08 LIBSHAPES_DD_REC SMI"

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
  

/***
 *  #####   ######   ####    ####   #####   #####   ######  #####
 *  #    #  #       #    #  #    #  #    #  #    #  #       #    #
 *  #    #  #####   #       #    #  #    #  #    #  #####   #    #
 *  #####   #       #       #    #  #####   #    #  #       #####
 *  #   #   #       #    #  #    #  #   #   #    #  #       #   #
 *  #    #  ######   ####    ####   #    #  #####   ######  #    #
 ***/

/* if NEWSPLATE isn't defined, this library has one unused symbol in it */
#ifndef NEWSPLATE
char fake_var_ld_shutup;
#else /* the real file for NEWSPLATE */

#include <sys/types.h>
#include <NeWS/psio.h>

#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_glyph.h"
#include "sh_draw.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#include "rec_typ.h"


#define NOT_VALID               ((RND_FUNC) NULL)
#define DISPATCH_CAST(a)       ((RND_FUNC) a)

extern void    sh_fb_render_curve_2d(); /* stroked curve rendering */
/*extern void    sh_fb_Dash_Vect();    */
extern void    sh_rec_Dash_Vect();
extern void    sh_fb_Area_Shape();      /* area clipped to rectangle */
extern void    sh_fb_A2Ds();            /* area clipped to shape */
extern void    sh_fb_curve_disp();	/* curve dispatch setup */
/*extern void    sh_fb_Vect();         */  /* thin solid vector */
extern void    sh_fb_L2Ds();           /* thin, textured vector */
extern void    sh_fb_Triangle_Shape();
extern void    sh_fb_Quad_Shape();
extern void    sh_fb_T2Ds();
extern void    sh_fb_Q2Ds();

extern void    sh_rec_vector();
extern void    sh_rec_fill_glyph();       /* filled glyphs */
extern void    sh_rec_fill_shape();          /* fill raster */

extern void    sh_rec_TXRS();          /* */
extern void    sh_rec_CPRSs();          /* copy raster */
extern void    sh_rec_TXGL();       /* textured glyphs */
extern void    sh_rec_OSGL();       /* */
extern void    sh_rec_STGL();       /* stippled glyphs */

/*
 * fill_shape: fill a shape with color or texture.
 * All combinations in this table are the same, since pattern fill
 * is taken care of on the player side.
 * It is in this format to be consistent with other fill_shape tables
 * so that depth-independent code can dispatch them the same.
 * sh_rec_fill_shape   FILL shape with solid
 * sh_rec_TXRS         FILL shape with texture or stipple NOT USED
 *
 */
static	RND_FUNC	rec_fill_shape[] = { /* fillstyle, rop, pe */
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,

	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	sh_rec_fill_shape,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID,
	NOT_VALID	};		

static  RND_FUNC    rec_vec_shape[] = {
        sh_rec_vector,
	sh_fb_L2Ds,
	sh_fb_L2Ds,
	sh_fb_L2Ds,

        NOT_VALID,              /* no 3d */
        NOT_VALID,
        NOT_VALID,
        NOT_VALID };

static  RND_FUNC    pgon_rect[] = { /* <#of edges -3> 0 - 3 */
        sh_fb_Triangle_Shape,
        sh_fb_Quad_Shape,
        sh_fb_Area_Shape,
        sh_fb_Area_Shape
      };

static	RND_FUNC	*area_rect[] = { /* fill style, shade dispatch */
	pgon_rect,		/* solid */
	pgon_rect,		/* texture */
	pgon_rect,		/* opaque stipple */
	pgon_rect,		/* stipple */
	};

static  RND_FUNC    pgon_shape[] = {
	sh_fb_T2Ds,
	sh_fb_Q2Ds,
	sh_fb_A2Ds,
	sh_fb_A2Ds
      };

static	RND_FUNC	*area_shape[] = { /* fill style, shade dispatch */
	pgon_shape,		/* solid */
	pgon_shape,		/* texture */
	pgon_shape,		/* opaque stipple */
	pgon_shape,		/* stipple */
	};

/* i don't ever expect this to get called */
/* it gets broken down in to individual regular vects */
static  RND_FUNC    rec_dash[] = { /* fillstyle, shade */
      sh_rec_Dash_Vect,
      sh_fb_L2Ds,
      sh_fb_L2Ds,
      sh_fb_L2Ds,
      NOT_VALID,              /* no 3d */
      NOT_VALID,
      NOT_VALID,
      NOT_VALID };


RND_FUNC    sh_rec_stroke_fun[] = {
        /* clipped to rectangle */
        DISPATCH_CAST(rec_fill_shape),          /* shape */
	DISPATCH_CAST(rec_vec_shape),           /* line */
	sh_fb_render_curve_2d,                  /* curve */
	NOT_VALID,                                   /* pgon */
	sh_fb_curve_disp,                       /* curve pipe */
	/* clipped to complex clip shapes */
        DISPATCH_CAST(rec_fill_shape),          /* shape */
	DISPATCH_CAST(rec_vec_shape),           /* line */
	sh_fb_render_curve_2d,                  /* curve */
        NOT_VALID,                                   /* pgon */
        sh_fb_curve_disp };                     /* curve pipe */

RND_FUNC    sh_rec_fill_fun[] = {
        /* clipped to rectangle */
        DISPATCH_CAST(rec_fill_shape),          /*shape*/
        NOT_VALID,                               /*line*/
	NOT_VALID,                               /*curve*/
	DISPATCH_CAST(area_rect),           /*Pgon*/
	sh_fb_curve_disp,                   /*curve pipe */
	/* clipped to complex clip shape */
	DISPATCH_CAST(rec_fill_shape),     /* shape */
	NOT_VALID,                              /* line */
	NOT_VALID,                              /* curve */
	DISPATCH_CAST(area_shape),         /* pgon */
        sh_fb_curve_disp };                /* curve pipe */

RND_FUNC    sh_rec_dash_fun[] = {
      DISPATCH_CAST(rec_fill_shape),
      DISPATCH_CAST(rec_dash),
      DISPATCH_CAST(sh_fb_render_curve_2d),
      NOT_VALID,
      sh_fb_curve_disp,

      DISPATCH_CAST(rec_fill_shape),
      DISPATCH_CAST(rec_dash),
      DISPATCH_CAST(sh_fb_render_curve_2d),
      NOT_VALID,
      sh_fb_curve_disp };

/* i have not yet implemented this  */
RND_FUNC    sh_rec_copy_fun[] = { 
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        sh_rec_CPRSs,
        NOT_VALID,
        NOT_VALID,
        NOT_VALID,
        NOT_VALID
      };

/* for right now, only the fill_glyph should get called */
/* i don't think anything in PS could activate the others */
RND_FUNC    sh_rec_glyph_fun[] = {
        sh_rec_fill_glyph,
        sh_rec_fill_glyph,
        sh_rec_fill_glyph,      /* this prolly shouldn't happen */
        sh_rec_fill_glyph };    /* this prolly shouldn't happen */


/*
 * Function dispatch tables
 */
local RECRASTER init_recras();
local void set_ras();
local void clear_ras();
extern sh_rec_Image_Raster();
/*
 * Record raster dispatch functions
 */
/* note that NULL entries will inherit from the super class, CLASS_SRAS */

        CLASS_OPER  ops_raster_rec[RAS_OPERS] = {
   (CLASS_OPER)	NULL,
   (CLASS_OPER)	init_recras,
   (CLASS_OPER) NULL, /* get_raster */
   (CLASS_OPER)	set_ras,
   (CLASS_OPER) NULL, /*print_raster*/
   (CLASS_OPER) NULL, /*read_raster*/
   (CLASS_OPER) NULL, /*write_raster*/
   (CLASS_OPER) NULL, /*display_raster*/
   (CLASS_OPER) NULL, /*store_raster*/
   (CLASS_OPER) NULL, /*attach_raster*/
   (CLASS_OPER) NULL, /*path_raster*/
   (CLASS_OPER) NULL, /*color_raster*/
   (CLASS_OPER) clear_ras,
   (CLASS_OPER) NULL, /*dispatch_raster*/
   (CLASS_OPER) NULL, /*glyph_raster*/
   (CLASS_OPER) sh_rec_Image_Raster, /*image_raster*/
   (CLASS_OPER) NULL, 
   (CLASS_OPER) NULL, /*clip raster*/
   (CLASS_OPER) NULL, /*shape_raster*/
   (CLASS_OPER) NULL, /*vecor raster*/
};


static CLASS_ID class_record;

/****
 *
 * Create_Raster(RAS_RECORD, root, use) (calls sh_RAS_RECORD)
 *
 * If the "use" flag is non-zero, a Create_Raster call is assumed and
 * the returned raster is marked as used once. Otherwise, a Temp_Raster
 * call is assumed and the raster is not marked as used.
 *
 * returns:
 *   Object ID of raster
 *   NULL if no raster can be created
 *
 * sh_is_initialized determines whether Shapes has been initialized
 * (classes created, temporary objects allocated, etc.). Because
 * the RASTER object is necessary for most operations in Shapes, we chose
 * raster creation as a central point in which to do overall initialization.
 *
 ****/
/*RECRASTER*/
RASTER
sh_RAS_RECORD(type, root, use)
/*    --needs--			 */
	RAS_type type;
	OBJID	root;
	char	use;
{
/*    --uses--			 */
FAST	RASTER	ras;
        CLASS super;

        if (class_record == 0)
	  {
	      super.type=CLASS_VARIABLE;
	      super.id = CLASS_SRAS;
	      if (!(class_record = Create_Class(0,super,RAS_OPERS,
				sizeof(struct class_RECRAS),ops_raster_rec)))
		return(NULL);
	  }
	if ((ras = (RASTER) New_Obj(class_record, 0)) &&
	    (ras = (RASTER) (Init_Obj(ras, type, "recorder"))) &&
	    use)
	   Use_Obj(ras);
	return (ras);
}

/****
 *
 * init_recras (ras, type, name)
 * Initialize recording type of raster.
 *   RAS_RECORD	recording file raster type (dummy)
 *
 ****/
static RECRASTER
init_recras(ras, type, name)
/*    --needs--			 */
FAST	RECRASTER  ras;		/* raster object to initialize */
        RAS_type   type;
	char       *name;
{
/*    --uses--                   */
extern  Unsgn8  sh_is_initialized;
local   SCREEN  *sh_SVnext;	/* next open Scr_Virt entry */
FAST    SCREEN  screen;         /* screen created */


        if (!sh_is_initialized) sh_init_shape();
        memset(ras,0,Get_Class(Get_Obj(ras,OBJ_CLASS),CLASS_SIZE));
        wg_initras(ras);
        ras->RAS_TYPE = type;
        ras->RAS_PLANE_ENABLE = ~0;
        ras->ras_type_index = RAS_REC;
        ras->ras_recfile = (PSFILE *)NULL;
        Static_Shape(&(ras->RAS_CLIP_AREA), SHAPE_FIXSIZE,0);
        Static_Shape(&(ras->ras_clip_shape), SHAPE_FIXSIZE,0);

        /* beginning of screen raster type of initialization */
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
        ras = (RECRASTER)Attach_Screen(screen, ras);
        return ((RECRASTER)ras);
}

/****
 *
 * Destroy_Raster(ras)
 * Destroy recording raster and all storage associated with it.
 *
 ****/
/* use the family raster case */

/****
 *
 * Get_Raster(ras, attr)
 * Get raster attribute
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
 *   RAS_RECORD_FILE    recording file associated with raster
 *
 ****/

static void
set_ras(ras, attr, val)
/*    --needs--			 */
FAST	RECRASTER	ras;
	RAS_attr attr;
FAST	int	val;
{
/*    --uses--			 */
extern	SCREEN	sh_Scr_Virt[];	/* screen raster table */

	if ((RASTER)ras == sh_imm_ras)
	  sh_imm_status = 0;	/* force immediate mode to install context */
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

	   case 24:	/* There really isn't any 24 bit support */
/*-	   ras->ras_depth_index = RAS_DEPTH_24;
	   Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM24);
	   Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM24]); */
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

	ras->RAS_DIM = *((COORD_2D *) val);
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();
	if ((ras->RAS_DEPTH == 0) || (ras->RAS_TYPE == RAS_CHILD))
	   break;
initras:
	linebytes = (((Get_Raster(ras, RAS_WIDTH) *
		ras->RAS_DEPTH + 7)>>3)+3)&~3;
	size = linebytes * Get_Raster(ras, RAS_HEIGHT);
	if (size <= 0)
	  {
	   Error_Internal(SH_RAS_DIM, "Set_Raster: Bad dimensions for raster.");
	   return;
	  }
	ras->RAS_LINEBYTES = linebytes;
	if (ras->ras_private) break;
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

/*
 * RAS_WIN_FD
 * Set Sunview compatibility frame buffer file descriptor.
 */
      case RAS_WIN_FD:
	Set_Screen(ras->ras_screen, SCR_WIN_FD, val);
	break;

      case RAS_VISUAL_INFO:
      case RAS_PLNGRP:  /* Generic framebuffers don't set visual_info or
			   planegroups but it's not an error */
	break;

/*
 * RAS_RECORD_FILE
 * Set recording raster output psfile
 */
	case RAS_RECORD_FILE:
	ras->ras_recfile = (PSFILE *) val;
	init_recording_context();
	break;

/* RAS_SCR_*
 * Set the ras->SCREEN attributes
 * since the SCREEN is an internal object and can't be set directly.
 * This affects: RAS_SCR_WIDTH, SCR_HEIGHT, SCR_LINEBYTES,
 * SCR_ACCESSABLE_WIDTH, SCR_ACCESSABLE_HEIGHT.
 */
      case RAS_SCR_WIDTH:
	Set_Screen(ras->ras_screen,SCR_WIDTH,val);
	Set_Screen(ras->ras_screen,SCR_ACCESSABLE_WIDTH,val);
	break;
      case RAS_SCR_HEIGHT:
	Set_Screen(ras->ras_screen,SCR_HEIGHT,val);
	Set_Screen(ras->ras_screen,SCR_ACCESSABLE_HEIGHT,val);
	break;

      case RAS_SCR_LINEBYTES:
	Set_Screen(ras->ras_screen,SCR_LINEBYTES,val);
	break;
	
      default:
set_error:
	Error_Internal(SH_RAS_ATTR, "Set_Raster: Illegal raster attribute.");
       }
}

/* * clear_ras(ras,ctx)
 * clears a recording raster type
 *
 */
static void
clear_ras(ras,ctx)
FAST RASTER     ras;
FAST CONTEXT    ctx;
{
FAST SHAPE      clip;

	Lock_Cursor;
	if (clip = Shape_Raster(ras))
	  {
	   FB_ctx = ctx;
	   FB_disp = ctx->ctx_draw_disp & FB_DRAW_PLANES;
	   FB_rop = CTX_ROP_DRAW;
	   FB_plane_enable = (Unsgn32) ctx->CTX_PLANE_ENABLE;
	   /* coming from cs_erasepage, color is 0 or 1 */
	   /* we need to reverse this for printing */
	   FB_col = Apply_Cmap(ras->RAS_CMAP, &(ctx->CTX_BACK_COLOR));
	   FB_col = (FB_col ? 0 : 1);
	   FB_rnd_shape = ((RND_FUNC **) 
	   	Get_Screen(ras->ras_screen, SCR_FILL_FUN))
	   	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape][CTX_FILL_SOLID];
	   RenderShape(ras, FB_attrs, clip);
	  }
	Unlock_Cursor;
}


SCREEN
sh_init_rec(scr)
FAST    SCREEN scr;
{
int i;
static    CLASS_DEF sh_class_rec[CLASS_LAST] = {
	{ 0, NULL },                /* Generic */
	{ 0, NULL },                /* SCREEN */
	{ 0, ops_raster_rec },      /* RASTER */
    };
int a;

        if (!sh_class_type[SCR_DEV_REC] &&
	    !NewType_Class(SCR_DEV_REC, SCR_DEV_MEM1, sh_class_rec, 3))
	  {
	      Destroy_Obj(scr);
	      return(NULL);
	  }
        scr->SCR_MAX_PLANE_MASK=1;
        scr->scr_depth_index=RAS_DEPTH_1;
        scr->SCR_PHYS_DEV=SCR_DEV_REC;
        scr->SCR_VIRT_DEV=SCR_DEV_REC;
        scr->SCR_PATH_FUN=sh_Scr_Virt[SCR_DEV_MEM1]->SCR_PATH_FUN;
	scr->SCR_TRANS_FUN=sh_Scr_Virt[SCR_DEV_MEM1]->SCR_TRANS_FUN;
	scr->SCR_STROKE_FUN=sh_rec_stroke_fun;
	scr->SCR_DASH_FUN=sh_rec_dash_fun;
	scr->SCR_FILL_FUN=sh_rec_fill_fun;
	scr->SCR_COPY_FUN=sh_rec_copy_fun;
	scr->SCR_GLYPH_FUN=sh_rec_glyph_fun;
/* these ones along with width and height may need to be altered */
	scr->SCR_LINEBYTES=0;
        scr->SCR_RAS_START=(Unsgn8 *)NULL;
        return(scr);
}

SCREEN
sh_rec_open(name,scr)
/*    --needs--    */
     char   *name;
FAST SCREEN scr;
{
/*    --calls--    */
extern SCREEN sh_init_rec(); /* initialize recording SCREEN object */

/*    --uses--    */
        SCREEN ret;

        strcpy(scr->SCR_NAME,name);
        scr->SCR_DEV_FD=-1;        /* no actual unix device open */
        scr->SCR_WIN_FD=-1;        /* no actual unix device open */
/*
 *  the height and width are set to hopefully huge upper limits so 
 *  that they won't limit reshapes to the canvas. the width would be
 *  the only real problem. these are
 *  unsigned16, so we can go up to 65,535...
 */
        scr->SCR_HEIGHT=30000;
	scr->SCR_WIDTH=30000;
        scr->SCR_DEPTH=1;
        scr->scr_depth_index=RAS_DEPTH_1;
        scr->SCR_MAX_PLANE_MASK=1;
        scr->SCR_CMAP_SIZE=2;
        ret= (sh_init_rec(scr,0));
        return(ret);
}

#endif


