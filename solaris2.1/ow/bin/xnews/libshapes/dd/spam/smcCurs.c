#ident "@(#)smcCurs.c 1.4 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *-----------------------------------------------------------------------
 * Cursor operator code for smc
 *-----------------------------------------------------------------------
 */

#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "di/fb_ctx.h"
#include "di/cmap.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CURSOR.h"
#include "sh_CMAP.h"
#include "di/fb_render.h"
#include "di/mpg_wid.h"
#include "di/mpg.h"
#include "sh_CT.h"

#include "smc_disp.h"
#include "smc_plngrps.h"
#include "smc_spam.h"

#ifdef SMC_ENABLE_MEM
/* This flag switches rendering to use memory code where possible */ 
extern int smc_use_mem_cursor;
#endif /* SMC_ENABLE_MEM*/;

extern void smc_vectors_raster();
extern smc_path_raster();

/* Define the globals in this header file to live here */
#define extern
#include "smc_fb_render.h"
#undef extern

#ifdef SYSVR4
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#include <errno.h>
#include <pixrect/pixrect_hs.h>
#include <memory.h>


#ifndef	SH_NO_CURSOR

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
 * We will use the hardware cursor except when the cursor size exceeds the
 * MDI's 32x32 size. The software cursor will reside in the X planegroup.
 * 
 ****/
static
install_cursor(curs)
    CURSER	curs;
{
    /*    --uses--			 */
    Sgn32		x, y;
    RASTER		curs_ras;
    smc_screen_private	priv;
    /*
     * wait until cursor is associated with a screen raster
     */
    if (!curs->CURS_RASTER) return (NULL);
    /*
     * if unable to determine backing store size requirements then error
     */
    if ((!curs->CURS_IMAGE_RASTER) || (!curs->CURS_MASK_RASTER)) {
	Error_Internal(SH_CURS_INIT_RAS,"smc_Install_Cursor: Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	curs->CURS_RASTER = NULL;
	return (NULL);
    }
    curs->curs_method = CURS_MPG;
    curs->curs_planegroups = MPG_BIT_ENCODED(PG_X);
    curs->CURS_NEEDS_CUES = 1;
    /*
     * create working rasters if necessary. Make the cursor raster be associated
     with a COPY of the original screen raster because the screen will have it's
     planegroup switched from time to time.
     */
    priv = screen_priv(curs->CURS_RASTER->ras_screen);
    curs_ras = priv->curs_ras;
    if (!curs_ras) {
	curs_ras = (RASTER) Copy_Raster(curs->CURS_RASTER);
	Use_Obj(curs_ras);
	Set_Raster(curs_ras, RAS_PLNGRP, PG_X);
	Shape_Raster(curs_ras);

	priv->curs_ras = curs_ras;

	if (!priv->ctx)
	    priv->ctx = Create_Context(CTX_GENERIC, curs_ras);
#ifdef SMC_ENABLE_MEM
    /* This really needs to be #ifdef using simulator but it is really the only
       place that is simulator dependent.

       We need to clear the enable planes so we can see the image.
       This is because xnews calls a sunview call to create a new window.
       That call sets the enable plane to display the overlay.
       
       */

	{
	    struct pixrect *pr, *pr_open();

	    if (!(pr = pr_open("/dev/spam0"))) {
		perror("pr_open failed");
		exit(1);
	    }

	    pr_set_plane_group(pr, PIXPG_OVERLAY_ENABLE);
	    pr_rop(pr, 0, 0, 1152, 900, PIX_CLR, 0, 0, 0);
	    pr_set_plane_group(pr, PIXPG_OVERLAY);
	    pr_rop(pr, 0, 0, 1152, 900, PIX_CLR, 0, 0, 0);
	    pr_close(pr);

	    /* Initialize the direct color ramps into a known state */
	    { unsigned char ramp[256];
	      int  	    	i;
	      struct fbcmap 	fbc;

	      for (i = 0; i < 256; i++)
		ramp[i] = i;

	      fbc.index = PIX_GROUP(PIXPG_24BIT_COLOR) | PR_FORCE_UPDATE | 0;
	      fbc.count = 256;
	      fbc.red = ramp;
	      fbc.green = ramp;
	      fbc.blue = ramp;
	      ioctl(Get_Screen(curs->CURS_RASTER->ras_screen, SCR_DEV_FD),
		    FBIOPUTCMAP,&fbc);
	  }
	}
#endif
    
	
    }
    
    curs_ras->RAS_CURSOR_OVERLAP = 0;
    
    if (!curs->curs_backing_raster) {
	if (!(curs->curs_backing_raster =
	      Create_Raster(RAS_MEMORY, NULL))) {
	    Error_Internal(SH_CURS_INIT_BACK_RAS,
			   "smc_Install_Cursor: No backing raster.");
	    curs->CURS_RASTER = NULL;
	    return (NULL);
	}
	Set_Raster(curs->curs_backing_raster, RAS_DEPTH, 8);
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
     * redimension backing and working rasters if necessary
     */
    Coord_2D(&curs->curs_dim, x, y);
    if ((curs->curs_backing_raster->RAS_DIM.x != x) ||
	(curs->curs_backing_raster->RAS_DIM.y != y))
      Set_Raster(curs->curs_backing_raster, RAS_DIM, &curs->curs_dim);
    Shape_Raster(curs->curs_backing_raster);
    Set_Context(priv->ctx, CTX_RASTER, curs_ras);

    return (~0);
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
    CURSER	curs;
{
    extern		Unsgn8	sh_cursor_is_visible;
    extern		SHAPE	sh_shape_curs_temp;
    RASTER		curs_ras;
    SHAPE		shape;
    Unsgn8		ras_cursor_overlap;
    POINT_B2D 		p;
    Sgn32		x, y;
    FBATTR		save_attrs;
    CONTEXT		save_ctx;
    smc_screen_private	priv;
    CONTEXT		ctx;
#ifdef SMC_ENABLE_MEM
    int				x1, y1, x2, y2;
    smc_screen_private_pg 	priv_pg;
#endif
    
    if (!sh_cursor_is_visible ||
	!curs->curs_backing_raster ||
	!curs->curs_backing_is_valid ||
	Get_Shape( &(curs->curs_clip_shape), SHAPE_EMPTY))
      return ;
    
    save_attrs = *FB_attrs;	/* save rendering attrs */
    save_ctx = FB_ctx;
    priv = screen_priv(curs->CURS_RASTER->ras_screen);
    ctx = priv->ctx;
    Set_Context(ctx, CTX_RASTER_PEN,
		Point_I2D(&p, curs->curs_prev_org.x, curs->curs_prev_org.y));
    curs_ras = priv->curs_ras;
    /*
     * save raster overlap status
     */
    ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
    /*
     * disable possible recursive infinite loop
     */
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;

    if (! (Get_Shape(&(curs_ras->RAS_CLIP_AREA), SHAPE_EMPTY))) {
	FB_disp = FB_DRAW_PLANES;
	FB_rop = CTX_ROP_SRC;
	FB_plane_enable = 255;
	FB_col = Get_Col_Index(&curs->curs_color_frgd);
	FB_bcol = Get_Col_Index(&curs->curs_color_bkgd);
	FB_ctx = ctx;
	FB_pen.x = ctx->CTX_RASTER_PEN.x + 
	  fracti(curs_ras->RAS_ORG.x);
	FB_pen.y = ctx->CTX_RASTER_PEN.y + 
	  fracti(curs_ras->RAS_ORG.y);
	x = floorfr(FB_pen.x); y = floorfr(FB_pen.y);
	/* subtract src */
	FB_pen.x -= fracti(curs->curs_backing_raster->RAS_ORG.x);
	FB_pen.y -= fracti(curs->curs_backing_raster->RAS_ORG.y);
	Bound_Shape(sh_shape_curs_temp, x, y,
		    (x + Get_Raster(curs->curs_backing_raster, RAS_WIDTH)),
		    (y + Get_Raster(curs->curs_backing_raster, RAS_HEIGHT)));
	shape = &(curs_ras->RAS_CLIP_AREA);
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
		sh_shape_curs_temp->SHAPE_YMAX)) {
	    sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
#ifdef SMC_ENABLE_MEM
	    priv_pg = screen_priv_pg(curs->CURS_RASTER->ras_screen);
	    if (smc_use_mem_cursor || priv_pg->saved) {
		x1 = sh_shape_curs_temp->SHAPE_XMIN;
		x2 = sh_shape_curs_temp->SHAPE_XMAX;
		y1 = sh_shape_curs_temp->SHAPE_YMIN;
		y2 = sh_shape_curs_temp->SHAPE_YMAX;
		smc_mem_begin(curs_ras,x1,y1,x2,y2);
	    }
#endif
		
	    FB_rnd_copy = *((RND_FUNC *)
			    Get_Screen(curs_ras->ras_screen, SCR_COPY_FUN))
	      [FB_disp];
	    RenderCopy(curs_ras, FB_attrs, sh_shape_curs_temp,
		       curs->curs_backing_raster, &FB_pen);
#ifdef SMC_ENABLE_MEM
	    if (smc_use_mem_cursor || priv_pg->saved) {
		smc_mem_end(curs_ras,x1,y1,x2,y2);
	    }
#endif

	} else
	  sh_shape_curs_temp->SHAPE_SIZE = 0;
    }
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;	/* restore rendering attrs and clip */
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
    CURSER	curs;
{
    extern
      Unsgn8		sh_cursor_is_visible;
    extern
      SHAPE		sh_shape_curs_temp;
    CONTEXT		ctx;
    extern
      int		sh_FB_ROP_TRANS[];
    Sgn32		x, y;
    Unsgn8		ras_cursor_overlap;
    POINT_B2D		p;
    FBATTR		save_attrs;
    CONTEXT		save_ctx;
    SHAPE		shape, cshape;
    RASTER		dstras;
    RASTER		curs_ras;
#ifdef SMC_ENABLE_MEM
    int				x1, y1, x2, y2;
    smc_screen_private_pg 	priv_pg;
#endif
    smc_screen_private	priv;

    save_attrs = *FB_attrs;	/* save rendering attrs */
    save_ctx = FB_ctx;
    Remove_Cursor(curs);

    priv = screen_priv(curs->CURS_RASTER->ras_screen);
    ctx = priv->ctx;
    curs_ras = priv->curs_ras;

    /*
     * if cursor needs prepared, do it
     */
    if (!curs->curs_is_valid) {
	if (!curs->CURS_RASTER) {
	    Error_Internal(SH_CURS_RND_RASTER,
			   "smc_Display_Cursor: Cursor not associated with a screen raster.");
	    return ;
	}
	if (!curs->CURS_IMAGE_RASTER || !curs->CURS_MASK_RASTER) {
	    Error_Internal(SH_CURS_RND_IMAGE,
			   "smc_Display_Cursor:Missing CURS_IMAGE_RASTER or CURS_MASK_RASTER.");
	    return ;
	}
	/*
	 * make sure image raster is visible
	 */
	if (! Shape_Raster(curs->CURS_IMAGE_RASTER)) return ;
	curs->curs_is_valid = ~0; /* mark cursor valid */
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
	|| (cshape->SHAPE_YMIN >= cshape->SHAPE_YMAX)) {
	cshape->SHAPE_SIZE = 0;
	return;
    } else
      cshape->SHAPE_SIZE = SHAPE_RECT_SIZE;
    /*
     * record raster overlap status
     */
    ras_cursor_overlap = curs->CURS_RASTER->RAS_CURSOR_OVERLAP;
    
    /*
     * disable possible recursive infinite loop
     */
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = 0;
    
    Set_Context(ctx, CTX_RASTER_PEN,
		Point_I2D(&p, curs->CURS_ORG.x, curs->CURS_ORG.y));
    /*
     * save cursor raster in backing raster
     */
    dstras = curs->curs_backing_raster;
    if (dstras->ras_clip_area_set &&
	!Get_Shape(&(dstras->RAS_CLIP_AREA), SHAPE_EMPTY))
      {
	  FB_rop = CTX_ROP_SRC;
	  FB_plane_enable = 255;
	  FB_disp = FB_DRAW_PLANES;
	  x = ctx->CTX_RASTER_PEN.x + fracti(curs_ras->RAS_ORG.x);
	  y = ctx->CTX_RASTER_PEN.y + fracti(curs_ras->RAS_ORG.y);
	  /*
	   * Get the clip shape of the destination raster (in screen space).
	   * This is just the bounding box of the raster (not the clip path).
	   */
	  FB_pen.x = x = fracti(dstras->RAS_ORG.x) - x;
	  FB_pen.y = y = fracti(dstras->RAS_ORG.y) - y;
	  x = floorfr(x);
	  y = floorfr(y);
	  Translate_Shape(&(curs_ras->RAS_CLIP_AREA), x, y);
	  Bound_Shape(sh_shape_curs_temp,
		      curs_ras->RAS_CLIP_AREA.SHAPE_XMIN,
		      curs_ras->RAS_CLIP_AREA.SHAPE_YMIN,
		      curs_ras->RAS_CLIP_AREA.SHAPE_XMAX,
		      curs_ras->RAS_CLIP_AREA.SHAPE_YMAX);
	  shape = &(dstras->RAS_CLIP_AREA);
	  if (sh_shape_curs_temp->SHAPE_XMIN < shape->SHAPE_XMIN)
	    sh_shape_curs_temp->SHAPE_XMIN = shape->SHAPE_XMIN;
	  if (sh_shape_curs_temp->SHAPE_YMIN < shape->SHAPE_YMIN)
	    sh_shape_curs_temp->SHAPE_YMIN = shape->SHAPE_YMIN;
	  if (sh_shape_curs_temp->SHAPE_XMAX > shape->SHAPE_XMAX)
	    sh_shape_curs_temp->SHAPE_XMAX = shape->SHAPE_XMAX;
	  if (sh_shape_curs_temp->SHAPE_YMAX > shape->SHAPE_YMAX)
	    sh_shape_curs_temp->SHAPE_YMAX = shape->SHAPE_YMAX;
	  Translate_Shape(&(curs_ras->RAS_CLIP_AREA), -x, -y);
	  if ((sh_shape_curs_temp->SHAPE_XMIN <
	       sh_shape_curs_temp->SHAPE_XMAX)
	      && (sh_shape_curs_temp->SHAPE_YMIN <
		  sh_shape_curs_temp->SHAPE_YMAX)) {
	      sh_shape_curs_temp->SHAPE_SIZE = SHAPE_RECT_SIZE;
#ifdef SMC_ENABLE_MEM
	      /* XXX - We don`t use if (smc_use_mem_cursor)
		 because we are copying FROM an 8-bit spam raster and this
		 is illegal in memory code until we get a real MDI */
	      x1 = -x;
	      y1 = -y;
	      x2 = x1 + sh_shape_curs_temp->SHAPE_XMAX
		- sh_shape_curs_temp->SHAPE_XMIN;
	      y2 = y1 +
		sh_shape_curs_temp->SHAPE_YMAX
		  - sh_shape_curs_temp->SHAPE_YMIN;
	      smc_mem_begin(curs_ras,x1,y1,x2,y2);
	      /* Note, there is no corresponding mem_end because we are only
		 reading from the screen */

#endif /*SMC_ENABLE_MEM*/
	      FB_rnd_copy = *((RND_FUNC *) Get_Screen(dstras->ras_screen,
						      SCR_COPY_FUN)) [FB_disp];
	      RenderCopy(dstras, FB_attrs,
			 sh_shape_curs_temp, curs_ras, &FB_pen);
#ifdef SMC_ENABLE_MEM
	      smc_mem_restore(curs_ras);
#endif /*SMC_ENABLE_MEM*/
	  } else
	    sh_shape_curs_temp->SHAPE_SIZE = 0;
      }
    
    curs->curs_backing_is_valid = ~0; /* mark backing raster valid */
    
    /* Draw actual cursor */

    FB_fill_style = (int) CTX_FILL_STIPPLED;
    FB_fill_origin.x = fracti(curs->CURS_ORG.x);
    FB_fill_origin.y = fracti(curs->CURS_ORG.y);
    FB_plane_enable = 255;
    FB_rop = CTX_ROP_DRAW;
    FB_disp = FB_DRAW_PLANES;
#ifdef SMC_ENABLE_MEM
    priv_pg = screen_priv_pg(curs->CURS_RASTER->ras_screen);
    if (smc_use_mem_cursor || priv_pg->saved) {
	x1 = cshape->SHAPE_XMIN;
	x2 = cshape->SHAPE_XMAX;
	y1 = cshape->SHAPE_YMIN;
	y2 = cshape->SHAPE_YMAX;
	smc_mem_begin(curs_ras,x1,y1,x2,y2);
    }
#endif /*SMC_ENABLE_MEM*/
    FB_rnd_shape = ((RND_FUNC **)
		    Get_Screen(curs_ras->ras_screen, SCR_FILL_FUN))
	[FB_CLIP_SHAPE * RND_OPERS + RND_Shape]
	[((int) CTX_FILL_STIPPLED << FB_STYLE_SHIFT) | FB_disp];

    /* Render mask first in background color */
    FB_col = Get_Col_Index(&curs->curs_color_bkgd);
    FB_fill_raster = curs->CURS_MASK_RASTER;
    RenderShape(curs_ras, FB_attrs, cshape);

    /* Render image in foreground color */
    FB_col = Get_Col_Index(&curs->curs_color_frgd);
    FB_fill_raster = curs->CURS_IMAGE_RASTER;
    RenderShape(curs_ras, FB_attrs, cshape);

#ifdef SMC_ENABLE_MEM
    if (smc_use_mem_cursor || priv_pg->saved) {
	smc_mem_end(curs_ras,x1,y1,x2,y2);
    }
#endif
    FB_ctx = save_ctx;
    *FB_attrs = save_attrs;	/* restore rendering attributes */
    /*
     * restore raster overlap status
     */
    curs->CURS_RASTER->RAS_CURSOR_OVERLAP = ras_cursor_overlap;
    sh_cursor_is_visible = ~0;	/* mark cursor as visible */
    curs->curs_prev_org = curs->CURS_ORG; /* save cursor position */
}


/****
 * curs_find_xvalue
 *
 * searches through the installed maps for an un-allocated color (that's also
 * an un-allocated wid).
 * If none is found then the closes match color is used.
 ****/

static void
curs_find_xvalue(clut,val,dv,color,exclude)
    int 		*clut,*val;
    PER_VISUAL_INFO	dv;
    COLOR		*color;
    int			exclude; /* This value really isn't free */
{
    
    CT 		ct;
    int 	i;
    CMAP	cmap;
    sl_u8	red[1],green[1],blue[1],alpha[1];

    for(ct = dv->mri; ct && ct->CT_INSTALLED; ct = ct->CT_lri) {
	cmap =  ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP];
	for (i=0; i<Get_Cmap(cmap,CMAP_SIZE); i++) {
	    if (i != exclude &&
		ct->CT_allocs[i] == 0 &&
		dv->wtable->wids[i].next != WID_ALLOCATED) {

		*clut = ct->CT_HW_CMAP;
		*val = i;
		/* Set clut value since it is unallocated and we can set it
		   to an exact match */
		red[0] = color->c_rgb.r;
		green[0] = color->c_rgb.g;
		blue[0] = color->c_rgb.b;
		alpha[0] = 0;
		mdi_set_clut(*clut, i, 1,red,blue,green,alpha);
		return;
	    }
	}
    }
    /* If we got here we haven't found one that's free look for closest match
     */
    
    ct = dv->mri;
    cmap =  ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP];
    *clut = ct->CT_HW_CMAP;
    *val = cursor_find_best_index(cmap, color);
    return;
}
    
extern int smc_cmap_to_blend[];		

/****
 *
 * Updatecolors_Cursor(curs)
 * This function recalculates and sets the device representation of the 
 * cursor colors based on the current 24-bit foreground and background 
 * colors.
 *
 * XXX REMIND PS must handle hardware cursor here
 ****/
static int
updatecolors_cursor(curs)
    CURSER	curs;
{
    RASTER		ras;
    sl_u8 		red[2],green[2],blue[2],alpha[2];
    SCREEN		scr;
    VISUAL_INFO 	vinfo;
    PER_VISUAL_INFO	dv;
    CMAP 		*pcmap;
    smc_screen_private	priv;
    sl_u8		xtab;
    int			clut;

    assert(Color_Type(&curs->CURS_COLOR) == COL_RGB &&
	   Color_Type(&curs->CURS_BACK_COLOR) == COL_RGB);
    
    /* 
     ** We don't print an internal warning message because it is a common 
     ** occurence when switching between the screens of multiple servers.
     */
    if (!(ras = curs->CURS_RASTER)) 
      return  CURS_NO_UPDATE_IMAGE;

    alpha[0] = alpha[1] = 0;

    scr = ras->ras_screen;
    priv = screen_priv(scr);
    vinfo = Get_Raster(ras, RAS_VISUAL_INFO);
    dv = &vinfo->vinfo[priv->vis_8];
    pcmap = scr->SCR_PSCREENS[PG_NON_DGA_8]->SCR_CMAPS;
    /* Look for an unused clut */
    for (clut=0; clut < (int)dv->number_hwcmaps && 
	 pcmap[clut]->cmap_hwcount > 0; clut++);
    if (clut < (int)dv->number_hwcmaps) {
	priv->curs_fg_clut = priv->curs_bg_clut = clut;
	priv->curs_xfg = priv->curs_xindex;
	priv->curs_xbg = priv->curs_xindex+1;
	red[0] = curs->CURS_COLOR.c_rgb.r;
	green[0] = curs->CURS_COLOR.c_rgb.g;
	blue[0] = curs->CURS_COLOR.c_rgb.b;
	red[1] = curs->CURS_BACK_COLOR.c_rgb.r;
	green[1] = curs->CURS_BACK_COLOR.c_rgb.g;
	blue[1] = curs->CURS_BACK_COLOR.c_rgb.b;
	mdi_set_clut(clut, priv->curs_xindex, 2,red,blue,green,alpha);
    } else {
	curs_find_xvalue(&priv->curs_fg_clut, &priv->curs_xfg,
			 dv,&curs->CURS_COLOR,-1);

	curs_find_xvalue(&priv->curs_bg_clut, &priv->curs_xbg,
			 dv,&curs->CURS_BACK_COLOR,priv->curs_xfg);
    }
    /* Set the reserved x entries for cursor colors */
    
    xtab = (smc_cmap_to_blend[priv->curs_fg_clut] << 6) | (PG_X << 2);
    sl_mdi_xlut_set(Get_Screen(scr,SCR_DEV_FD), priv->curs_xfg, 1, &xtab);

    xtab = (smc_cmap_to_blend[priv->curs_bg_clut] << 6) | (PG_X << 2);
    sl_mdi_xlut_set(Get_Screen(scr,SCR_DEV_FD), priv->curs_xbg, 1, &xtab);

    Color_Index(&curs->curs_color_frgd, priv->curs_xfg);
    Color_Index(&curs->curs_color_bkgd, priv->curs_xbg);

    return CURS_NO_UPDATE_IMAGE;
}
#endif	/* SH_NO_CURSOR */



/****
 *
 * Dispatch functions CURSOR operations
 *
 ****/
CLASS_OPER ops_cursor_smc[CURS_OPERS] = {
    NULL,			/* destroy */
    NULL,			/* init */
    NULL,                      	/* get */
    NULL,                      	/* set */
#ifndef SH_NO_CURSOR
    (CLASS_OPER) install_cursor,
    (CLASS_OPER) remove_cursor,
    (CLASS_OPER) display_cursor,
    (CLASS_OPER) updatecolors_cursor,
#endif  /* SH_NO_CURSOR */
};


