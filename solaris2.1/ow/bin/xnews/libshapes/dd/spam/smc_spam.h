#ident "@(#)smc_spam.h 1.12 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *  smc_spam.h -- SPAM related macros, structs, etc.
 *
 ****/

#ifndef _SMC_SPAM

#include "sl.h"
#include "sl_defs.h"
#include "sl_dev_defs.h"
#include "sl_ctx_defs.h"
#include "sl_rect_defs.h"
#include "sl_span_defs.h"
#include "sl_line_defs.h"

typedef struct smc_screen_private_struct {
    /* This structure contains private information shared by all SMC
       planegroup screens */
    RASTER	curs_ras;	/* Cursor raster with planegroup set */
    int		curs_xindex;	/* start of 2 x values reserved for cursor */
    int		curs_xfg;	/* Cursor fg x value */
    int		curs_xbg;	/* Cursor bg x value */
    int		curs_fg_clut;	/* Cursor fg clut */
    int		curs_bg_clut;	/* Cursor bg clut */

    CONTEXT	ctx;		/* A context used for cursors and
				   init_device_raster */
    WID
      wid_overlay,		/* Pre-allocated wids for different visuals */
      wid_24,			/* Pre-allocated wid for 24 bit visual */
      wid_gray;			/* Pre-allocated wid for gray scale visual */

    int
      overlay,			/* >0 if using an overlay visual contains
				   number of bits of small visual  */
      num_overlay_colors,	/* Actual number of colors used in overlay */
      use_24,			/* =1 if using a 24 bit visual */

      vis_overlay,		/* visual_info index for overlay visual */
      vis_8,			/* 8 bit visual */
      vis_24;			/* 24 bit visual */
    
    sl_spam    	*spam;		/* Pointer to mapping of SPAM context */
    sl_mdi     	*mdi;		/* Pointer to mapping of MDI  */
#ifdef SMC_ENABLE_MEM    
    sl_u8	*cg8_framebuffer; /* Only used with simulated spam shapes */
#endif    
} *smc_screen_private;


typedef struct smc_screen_private_pg_struct {
    /* This structure contains information particular to a specific
       smc screen */
    sl_u8      	*screen_raster;	/* SPAM-mapped SCREEN origin */
    sl_u32	vram_size;	/* size of vram		*/
    smc_screen_private shared;	/* Private data shared by all screens */
#ifdef SMC_ENABLE_MEM
    PATH_FUNC	*scr_path_fun;	/* path traversal functions */
    RND_FUNC	*scr_stroke_fun; /* vector/curve rendering functions */
    RND_FUNC	*scr_dash_fun;	/* dashed rendering functions */
    RND_FUNC	*scr_fill_fun;	/* area fill rendering functions */
    RND_FUNC	*scr_copy_fun;	/* raster copy rendering functions */
    RND_FUNC	*scr_glyph_fun;	/* glyph rendering functions */
    Unsgn8	*scr_ras_start;	/* Stores the screen mapping address */
    int		saved;		/* =1 when functions and address of screen
				   have been saved */
    int		prev_saved;	/* state of saved before we saved */
#endif /*SMC_ENABLE_MEM*/    
} *smc_screen_private_pg;

#define screen_priv(scr)      (screen_priv_pg(scr)->shared)
#define screen_priv_pg(scr)   ((smc_screen_private_pg)scr->SCR_PRIVATE)

typedef struct smc_raster_private {
    sl_u8       *ras;		/* SPAM-mapped raster origin, includes
				   RAS_ORG offset. */
    int		mpg_info_unique;	/* = 1 if the mpg_info is unique */
#ifdef SMC_ENABLE_MEM
    sl_u8	*ras_data;	/* Stores the raster mapping address */
    int		saved;		/* = 1 when the ras_data field has been saved
				   */
    int		prev_saved;	/* state of saved before we saved */
#endif SMC_ENABLE_MEM    
#ifdef SMC_BLEND
    RASTER	partner;	/* Partner in blend */
    int		partner_cv;	/* REF of partner's canvas */
    int		blend_type;	/* == ME_LEFT|ME_RIGHT */
#endif SMC_BLEND
} *smc_raster_private;

#define ras_priv(ras)	((smc_raster_private)(ras)->RAS_MPG->private)

#define RAS_SMC_MAPPINGget(r) (((r)->ras_type_index == RAS_MEM)? \
				 ((sl_u8*)(r)->RAS_MPG) : \
				 (ras_priv(r)->ras))

#define smc_replicate(d,x) d = (x) & 0xff; d |= (d << 8); d |= (d << 16);

extern int	spam_rop[];

#define _SMC_SPAM
#endif /* _SMC_SPAM */
