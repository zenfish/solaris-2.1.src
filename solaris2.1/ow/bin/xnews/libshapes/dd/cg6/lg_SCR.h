#ident "@(#)lg_SCR.h	1.8 92/07/09 SHAPES/CG6 SMI"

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
 * lg_SCR.H - Internal CG6 SCREEN object info
 *
 ****/
#ifndef _SH_CLASS_LGSCR

#define _SH_CLASS_LGSCR 1

#include "tec.h"
#include "fbc.h"
#include "dac.h"
#include "hwc.h"

#define RACHE_SIZE		128
#define RACHE_MAX		256
#define	RACHE_MASK_64X64	0x0001
#define	RACHE_MASK_128X64	0x0003
#define	RACHE_MASK_64X128	0x0005
#define	RACHE_MASK_128X128	0x000F
#define	RACHE_MASK_192X64	0x0013
#define	RACHE_MASK_192X128	0x005F
#define	RACHE_MASK_64X192	0x0105
#define	RACHE_MASK_128X192	0x030F
#define	RACHE_MASK_192X192	0x135F
#define	RACHE_MASK_256X64	0x0033
#define	RACHE_MASK_256X128	0x00FF
#define	RACHE_MASK_256X192	0x33FF
#define	RACHE_MASK_64X256	0x0505
#define	RACHE_MASK_128X256	0x0F0F
#define	RACHE_MASK_192X256	0x5F5F
#define	RACHE_MASK_256X256	0xFFFF


typedef	struct	sh_rache_item
	  {
	    RASTER cached_ras;
	    RASTER ras_parent;
	  } RACHE_ITEM;

typedef	struct	sh_rache_info
	  {
	    Sgn32 rache_count, rache_xmin, rache_ymin;
	    Unsgn32 rache_width, rache_height, rache_max_dim;
	    Unsgn32 rache_index, rache_bit_index;
	    Unsgn32 rache_min_index, rache_max_index;
	    Unsgn16 rache_mask[64];
	    Unsgn16 rache_alloc_tbl[RACHE_SIZE];
	    RACHE_ITEM rache_list[RACHE_MAX];	    
	  } RACHE;


struct class_LGSCR
   {
#include "lg_SCR.ah"
   };

typedef struct class_LGSCR *LGSCR;

#define SCR_FBC(scr)	(((LGSCR)(scr))->lg_fbc)
#define SCR_THC(scr)	(((LGSCR)(scr))->lg_thc)
#define SCR_FHC(scr)	(((LGSCR)(scr))->lg_fhc)
#define SCR_DAC(scr)	(((LGSCR)(scr))->lg_dac)

#define SCR_mv_rend(scr)	(((LGSCR)(scr))->mv_rend)
#define SCR_ctx(scr)		(((LGSCR)(scr))->ctx)
#define SCR_ras_ofs_on(scr)	(((LGSCR)(scr))->ras_ofs_on)
#define SCR_ident_valid(scr)	(((LGSCR)(scr))->ident_valid)
#define SCR_visible_buffer(scr)	(((LGSCR)(scr))->visible_buffer)
#define SCR_trans_key(scr)	(((LGSCR)(scr))->trans_key)
#define SCR_trans_fmt(scr)	(((LGSCR)(scr))->trans_fmt)
#define SCR_type(scr)		(((LGSCR)(scr))->type)
#define SCR_fbc_version(scr)	(((LGSCR)(scr))->fbc_version)
#define SCR_cursor(scr)		(((LGSCR)(scr))->cursor)
#define	SCR_data_type(scr)	(((LGSCR)(scr))->data_type)
#define	SCR_trans_x(scr)	(((LGSCR)(scr))->trans_x)
#define	SCR_trans_y(scr)	(((LGSCR)(scr))->trans_y)
#define	SCR_trans_z(scr)	(((LGSCR)(scr))->trans_z)
#define	SCR_trans_w(scr)	(((LGSCR)(scr))->trans_w)
#define	SCR_fast_fill(scr)	(((LGSCR)(scr))->fast_fill)

#endif _SH_CLASS_LGSCR
