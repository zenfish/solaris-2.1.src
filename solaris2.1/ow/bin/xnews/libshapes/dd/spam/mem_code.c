#ident "@(#)mem_code.c 1.10 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 * Code that bridges the gap between memory code and the spam simulator.
 * For the 24 bit planegroup:
 *    Memory code executes as is.
 *
 * For 8 bit planegroups:
 *    Before memory code executes (smc_begin_mem())
 *       The bad raster_data address is replaced with a memory array the
 *	    size of the screen (called the cache).
 *	 A rectangular region of the mdi is copied into this cache. The size
 *          of the region is the outer bounds of the primitive being rendered.
 *     The primitive is then rendered using memory code.
 *    After memory code (smc_end_mem())
 *     The region is copied back into the MDI and the framebuffer is updated.
 *     The raster_data address is replaced with the simulator address.
 *
 ****/

#ifdef SMC_ENABLE_MEM

#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "sh_scr_dev.h"
#include "di/fb_render.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_mpg.h"

#include "smc_disp.h"
#include "smc_plngrps.h"
#include "smc_spam.h"


static Unsgn8 *old_data, *cache=0;

extern sl_u32 *spam_get_vram_base();

void
smc_mem_begin(ras, x1, y1, x2, y2)
    RASTER ras;
    int x1, y1, x2, y2;
{
    MPG 			mpg = Get_Raster(ras, RAS_MPG);
    SCREEN 			scr = ras->ras_screen;
    sl_u32 			*vram;
    sl_u32 			*mdi_pix, *mdi_base;
    smc_screen_private_pg 	pg_priv = screen_priv_pg(scr);
    sl_u8			*bytes, *cache_pix, *cache_base;
    int				chan_index;
    int				delx, dely;
    int				scr_width;
    
    smc_mem_save(ras);
    if (ras->ras_depth_index == RAS_DEPTH_32)
      return;

    if (cache==0) {
	cache = (Unsgn8*)malloc(scr->SCR_WIDTH * scr->SCR_HEIGHT);
    }

    scr->SCR_RAS_START = cache;
    ras->RAS_DATA = cache ;
    
    vram = spam_get_vram_base();

    scr_width = Get_Screen(scr,SCR_WIDTH);
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > 1151) x1 = 1152;
    if (y2 > 899) y1 = 899;
    /* Get pixel address in 32 bit MDI */
    mdi_base = vram + scr_width * y1 + x1;

    /* Get Destination address in 8 bit cache */
    cache_base = cache + scr_width * y1 + x1;

    /* Compute the right index into a 4 byte channel */
    switch (mpg->plane_group) {
      case PG_R:
	chan_index = 3;
	break;

      case PG_G:
	chan_index = 2;
	break;

      case PG_B:
	chan_index = 1;
	break;
	
      case PG_X:
      case PG_OVERLAY:
      case PG_OVERLAY_PREP:
	chan_index = 0;
	break;
    }
    
    /* Copy the right plane group into the cache */
    dely = y2 - y1;
    while(dely-- > 0) {
	delx = x2 - x1;
	cache_pix = cache_base;
	mdi_pix = mdi_base;
	while (delx-- > 0) {
	    bytes = (sl_u8*)mdi_pix;
	    *cache_pix = bytes[chan_index];
	    mdi_pix++;
	    cache_pix++;
	}
	cache_base += scr_width;
	mdi_base += scr_width;
    }
}

void
smc_mem_end(ras, x1, y1, x2, y2)
    RASTER ras;
    int x1, y1, x2, y2;
{
    MPG 			mpg = Get_Raster(ras, RAS_MPG);
    SCREEN 			scr = ras->ras_screen;
    sl_u32 			*vram;
    sl_u32 			*mdi_pix, *mdi_base;
    smc_screen_private_pg 	priv;
    sl_u8			*bytes, *cache_pix, *cache_base;
    int				chan_index;
    int				delx, dely;
    int				scr_width;

    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > 1151) x1 = 1152;
    if (y2 > 899) y1 = 899;

    /* For 8 bit, copy data back into the MDI */
    if (ras->ras_depth_index == RAS_DEPTH_8) {
	/* 8 Bit copy */

	vram = spam_get_vram_base();
	priv = screen_priv_pg(scr);

	scr_width = Get_Screen(scr,SCR_WIDTH);

	/* Get pixel address in 32 bit MDI */
	mdi_base = vram + scr_width * y1 + x1;

	/* Get source address in 8 bit cache */
	cache_base = cache + scr_width * y1 + x1;

	/* Compute the right index into a 4 byte channel */
	switch (mpg->plane_group) {
	  case PG_R:
	    chan_index = 3;
	    break;

	  case PG_G:
	    chan_index = 2;
	    break;

	  case PG_B:
	    chan_index = 1;
	    break;
	
	  case PG_X:
	  case PG_OVERLAY:
	  case PG_OVERLAY_PREP:
	    chan_index = 0;
	    break;
	}
    
	/* Copy the right plane group from the cache */
	dely = y2 - y1;
	while(dely-- > 0) {
	    delx = x2 - x1;
	    cache_pix = cache_base;
	    mdi_pix = mdi_base;
	    while (delx-- > 0) {
		bytes = (sl_u8*)mdi_pix;
		bytes[chan_index] = *cache_pix;
		mdi_pix++;
		cache_pix++;
	    }
	    cache_base += scr_width;
	    mdi_base += scr_width;
	}

    }

    /* Update the changed portion of the screen */
    {
	extern int smc_refresh_vram;
	if (smc_refresh_vram)
	  spam_refresh_vram(1, x1, y1, x2-x1, y2-y1);
    }
    /* Restore old screen bogus simulator address */
    smc_mem_restore(ras);
}

/*-
 *-----------------------------------------------------------------------
 * Finds the min and max of a path and uses this as the screen region
 *      to update 
 * 
 *-----------------------------------------------------------------------
 */

#define minmax(x,y)\
  if (x<*x1) *x1 = x; \
  if (y<*y1) *y1 = y; \
  if (x>*x2) *x2 = x; \
  if (y>*y2) *y2 = y;
/****
 * smc_mem_save(ras)
 *
 * Saves the pointers for subsequent callst to:
 *	smc_mem_use_cg8 
 *
 * For fast rendering to 32 bit rasters the following sequence renders twice
 *	smc_mem_save(ras)
 *	<render> uses mdi vram w/ mem operators
 *	smc_mem_use_cg8(ras)
 *	<render>
 *	smc_mem_restore(ras)
 *
 ****/
smc_mem_save(ras)
    RASTER	ras;
{
    SCREEN			scr = ras->ras_screen;
    smc_raster_private 		rpriv = ras_priv(ras);
    smc_screen_private_pg 	pg_priv = screen_priv_pg(scr);
    int 			source;

    if (pg_priv->prev_saved && pg_priv->saved)
	printf("<smc_mem_save>Save stack overflow");
    pg_priv->prev_saved = pg_priv->saved;
    if (pg_priv->saved == 0) {
	/* Only save if not already saved */
	pg_priv->scr_stroke_fun = scr->SCR_STROKE_FUN;
	pg_priv->scr_dash_fun = scr->SCR_DASH_FUN;
	pg_priv->scr_fill_fun = scr->SCR_FILL_FUN;
	pg_priv->scr_copy_fun = scr->SCR_COPY_FUN;
	pg_priv->scr_glyph_fun = scr->SCR_GLYPH_FUN;
	pg_priv->scr_ras_start = scr->SCR_RAS_START;
	switch (scr->scr_depth_index) {
	  case RAS_DEPTH_1:
	    source = SCR_DEV_MEM1;
	    break;
	  case RAS_DEPTH_8:
	    source = SCR_DEV_MEM8;
	    break;
	  case RAS_DEPTH_32:
	    source = SCR_DEV_MEM32;
	    break;
	}
	scr->SCR_STROKE_FUN = sh_Scr_Virt[source]->SCR_STROKE_FUN;
	scr->SCR_DASH_FUN = sh_Scr_Virt[source]->SCR_DASH_FUN;
	scr->SCR_FILL_FUN = sh_Scr_Virt[source]->SCR_FILL_FUN;
	scr->SCR_COPY_FUN = sh_Scr_Virt[source]->SCR_COPY_FUN;
	scr->SCR_GLYPH_FUN = sh_Scr_Virt[source]->SCR_GLYPH_FUN;
	pg_priv->saved = 1;
    } 

    rpriv->prev_saved = rpriv->saved;
    if (rpriv->saved == 0) {
	rpriv->ras_data = ras->RAS_DATA;
	rpriv->saved = 1;
    } 
     
}

/****
 * smc_mem_use_mdi(ras)
 *
 * Assumes that the raster is using a 32bit planegroup
 * points this raster to use the mdi vram
 * Subsequent rendering goes to the simulator.
 *
 ****/

smc_mem_use_mdi(ras)
    RASTER	ras;
{
    SCREEN			scr = ras->ras_screen;
     
    ras->RAS_DATA = (unsigned char*)spam_get_vram_base();
}


/****
 * smc_mem_use_cg8(ras)
 *
 * Assumes that the raster is using a 32bit planegroup
 * points this raster to use the cg8 vram
 * Subsequent rendering goes to the cg8.
 *
 ****/

smc_mem_use_cg8(ras)
    RASTER	ras;
{
    SCREEN			scr = ras->ras_screen;
     
    ras->RAS_DATA = scr->SCR_RAS_START = screen_priv(scr)->cg8_framebuffer;
}


/****
 * smc_mem_restore(ras)
 * Resets the raster to use the simulator's alternate mapping  
 *
 ****/
smc_mem_restore(ras)
    RASTER	ras;
{
    SCREEN			scr = ras->ras_screen;
    smc_raster_private 		rpriv = ras_priv(ras);
    smc_screen_private_pg 	pg_priv = screen_priv_pg(scr);
    int 			source;

    if (pg_priv->saved && pg_priv->prev_saved == 0) {
	/* Only restore if we are saved */
	scr->SCR_STROKE_FUN = pg_priv->scr_stroke_fun;
	scr->SCR_DASH_FUN = pg_priv->scr_dash_fun;
	scr->SCR_FILL_FUN = pg_priv->scr_fill_fun;
	scr->SCR_COPY_FUN = pg_priv->scr_copy_fun;
	scr->SCR_GLYPH_FUN = pg_priv->scr_glyph_fun;
	scr->SCR_RAS_START = pg_priv->scr_ras_start;
    }
    pg_priv->saved = pg_priv->prev_saved;
    pg_priv->prev_saved = 0;

    if (rpriv->saved && rpriv->prev_saved == 0) {
	ras->RAS_DATA = rpriv->ras_data;
    }
    rpriv->saved = rpriv->prev_saved;
    rpriv->prev_saved = 0;
}


#endif /* SMC_ENABLE_MEM */
