#ident "@(#)ras_mac.h 1.17 92/04/15 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_RAS_MAC_H
#define _LIBSHAPES_DD_GT_RAS_MAC_H

/*
 *	Prepare for low level operations for Filling, texturing,
 * 	and copying GT rasters
 */

#include "rasRop.h"

/*
 * Apply this mask to Address Space register to get the plane group for
 * block operations
 */
#define GT_AS_REG_TO_PG_MASK (HKPF_CSA_PG_MASK >> HKPF_CSA_PG_SHIFT)

/*
 * Apply to Address Space register to get the plane group for
 * stencil operations
 */
#define GT_AS_REG_TO_STEN_PG_MASK 3

#define GT_PG_IMAGE  (HKPF_CSA_PG_IMAGE >> HKPF_CSA_PG_SHIFT)


/* Rectangle Fill Macros */

/*
 * GT_USE_BLOCK_FILL
 * 	Macro that decides whether to use block fill on a particular
 * 	rectangle
 *
 * For really small rectangles we don't want to use block fill because
 * it takes a while for all of the syncronization with the acclerator
 * to get settled down. This matters because many programs (perfmeter
 * for example) use XFillRectangles with very small rectangles to draw stuff.
 *
 * This test should really be ((width+31)/32 * height) < some number of pixels
 * But we don't want to pay for the multiply in the inner loop of our
 * rectangle list processing.
 *
 * Data: x11perf 1 x 1 rectangle fill is about 3 x faster using stencil
 *	 	10 x 10 is about the same speed for block and stencil
 *
 * Note: Width limit is 32 * height limit going horizontally
 * we hit 32 pixels per write in stencil mode
 */

#define GT_USE_BLOCK_FILL(_w, _h) (((_w) > 128) || ((_h) > 4))


/*
 * Begin_Solid_Raster
 *
 * Declare variables and set up frambuffer registers used for
 * Solid Fills with either the Hardware block fill function or
 * stencil mode.
 * Must be paired with End_Solid_Raster macro, see below
 * Inner loop of rectangle list occurs between these macros
 * Front End is not held until and unless block fill is used
 * Used for rectangle fills and thin vectors
 */
#define Begin_Solid_Raster(dst_raster)  {				\
		struct gt_scr_private* gtsp;				\
		int	fe_was_held = 0;				\
									\
		GT_Setup_Stencil_Mode(dst_raster);			\
		gtsp = (struct gt_scr_private*)			\
			dst_raster->ras_screen->SCR_PRIVATE;		\
		/*							\
		 * Transpararent stencil because we set stencil mask to \
		 * ~0 and use the source word that we write to choose	\
		 * the pixels that get touched				\
		 */							\
		gt_set_stencil_write_mask(gtc, 0xffffffff, gtsp);\
		gt_set_stencil_transparancy_flag( gtc,			\
						  GT_TRANSPARENT_STENCIL, \
						  gtsp);	

/* Fill_Rectangle assumes that the limits are pre-clipped */
#define Fill_Rectangle(x_min, y_min, width, height) do  {		\
		if (GT_USE_BLOCK_FILL(width, height)) {			\
		    if (!fe_was_held) {					\
			gt_fe_hold(gtc);				\
			fe_was_held = 1;				\
		    }							\
		    Block_Fill_Rectangle(x_min, y_min, width, height);  \
		} else {						\
		    gt_set_address_space(gtc, plane_group, gtsp);	\
		    GT_Stencil_Fill_Rectangle(x_min, y_min,width, height);\
		}							\
	    } while (0)

#define Block_Fill_Rectangle(x_min, y_min, width, height)		\
		do {							\
		    gt_stall_rp(gtc);					\
		    gt_set_fill_size(gtc, width, height);		\
		    gt_wait_fe_hold_ack(gtc, gtsp);		\
		    gt_fill_rectangle(gtc, plane_group, x_min, y_min);  \
		    gt_unstall_rp(gtc);					\
	            gt_wait_for_pixel_formatter(gtc, gtsp);	\
		} while (0)

/*
 * address space register is set to stencil mode by default, diangonal vector
 * code needs Pixel Mode or Byte mode depending on the plane group
 */
#define Begin_Diagonal_Vector gt_set_address_space(gtc, save_addr_space, gtsp)

#define	End_Solid_Raster   						\
		if (fe_was_held)					\
		    gt_fe_release(gtc, gtsp);			\
		GT_End_Stencil_Mode;					\
	    }				

/*
 * GT_Setup_Stencil_Mode
 *
 * Setup registers and variables used to access the gt in stencil mode
 * Must be paired with GT_End_Stencil_Mode
 *
 * current address space register value is saved and restored
 */

#define GT_Setup_Stencil_Mode(dst_raster) {				\
	GT_ctrl_regs	*gtc;						\
	Unsgn32		*gt_fb;						\
	int		plane_group; 	/* H/W planegroup */		\
	int		save_addr_space;				\
	Unsgn32		dlw = GT_STENCIL_LINEBYTES >> 2;		\
	struct gt_scr_private* gtsp;				\
									\
	gtsp = (struct gt_scr_private*) 				\
				dst_raster->ras_screen->SCR_PRIVATE;	\
									\
	if (Get_Raster(dst_raster, RAS_DEPTH) == 8) {			\
	    gtc = GT_CTRL_REGS_BYTE_MODE(dst_raster->RAS_DATA);		\
	    gt_fb = GT_STENCIL_FB_START_BYTE_MODE(			\
				    ((int)dst_raster->RAS_DATA) & ~3);	\
	    save_addr_space = HKAS_CURSOR_BYTE;				\
	    plane_group = HKAS_STENCIL_IMAGE;				\
	} else	{							\
	    gtc = GT_CTRL_REGS(dst_raster->RAS_DATA);			\
	    gt_fb = GT_STENCIL_FB_START(				\
				    ((int)dst_raster->RAS_DATA) & ~3);	\
	    save_addr_space = gt_get_address_space(gtc, gtsp); 		\
	    plane_group = save_addr_space & GT_AS_REG_TO_STEN_PG_MASK;	\
	}								\
	/* Set address space to stencil mode */				\
	gt_set_address_space(gtc, plane_group, gtsp);

#define GT_End_Stencil_Mode						\
	    gt_set_address_space(gtc, save_addr_space, gtsp);		\
	}


#define Begin_Copy_Shape_1_to_GT(src_raster, dst_raster) {		\
FAST	RASTER	sh_src_ras = src_raster;				\
FAST	Unsgn32	*sh_src_data;						\
FAST	Unsgn32	*sh_dst_data;						\
	GT_Setup_Stencil_Mode(dst_raster);				\
	gt_set_stencil_write_mask(gtc, 0xffffffff, gtsp);	\
	gt_set_stencil_transparancy_flag(gtc, GT_OPAQUE_STENCIL, gtsp);


/*
 *      Copy, a region of a 1 bit memory raster to GT screen raster
 *	defined by the shape rectangle corners (dulx,duly), (dlrx,dlry)
 *	Where {s,d}{ul,lr}{x,y} reads Source/Destination
 *      Upper-Left/Lower-Right X/Y.
 */
#define Shape_Copy_Rect_1_to_GT(sulx, dulx, duly, dlrx, dlry)		\
    do {                                                                \
	sh_src_data = src_y_adr + (Unsgn32)(((sulx) - sh_sbx) >> 5);	\
        sh_dst_data = dst_y_adr + (Unsgn32)((dulx) - sh_dbx);	        \
                                                                        \
        Copy_Rectangle_1_to_GT(((sulx) - sh_sbx),   			\
                          ((dulx) - sh_dbx), ((duly) - sh_dby),         \
                          ((dlrx) - sh_dbx), ((dlry) - sh_dby));        \
                                                                        \
    } while (0)

#define	End_Copy_Shape_1_to_GT(dst_raster)				\
	GT_End_Stencil_Mode;						\
	}


#define Begin_Copy_Shape_Macros(src_raster, dst_raster)			\
	{								\
	struct gt_scr_private* gtsp;					\
	GT_ctrl_regs	*gtc;						\
	int	src_plane_group;					\
	int	dst_plane_group;					\
	int	stereo_mode_mono_raster;				\
									\
	gtsp = (struct gt_scr_private*)					\
			dst_raster->ras_screen->SCR_PRIVATE;		\
	stereo_mode_mono_raster = ((gtsp->monitor == GT_MONITOR_TYPE_STEREO) && \
			(gt_get_stereo_control(gtc, gtsp) == HKPP_SC_MONO));	\
	if (Get_Raster(dst_raster, RAS_DEPTH) == 8) {			\
	    gtc = GT_CTRL_REGS_BYTE_MODE(dst_raster->RAS_DATA);		\
	    src_plane_group = GT_PG_IMAGE; 				\
	} else	{							\
	    gtc = GT_CTRL_REGS(dst_raster->RAS_DATA);			\
	    src_plane_group = gt_get_address_space(gtc, gtsp) & 	\
				GT_AS_REG_TO_PG_MASK;			\
	}								\
	dst_plane_group = src_plane_group;				\


#define Copy_Rect_GT_to_GT(src_x, src_y, dulx, duly, dlrx, dlry)	\
	    if (!stereo_mode_mono_raster) {				\
		GT_Copy_Rectangle(src_x-sh_sbx, src_y-sh_sbx, 		\
				    dulx-sh_dbx, duly-sh_dbx, 		\
				    dlrx-sh_dbx, dlry-sh_dbx);		\
	    } else {							\
		GT_Copy_Rectangle_Stereo(src_x-sh_sbx, src_y-sh_sbx, 	\
				    dulx-sh_dbx, duly-sh_dbx, 		\
				    dlrx-sh_dbx, dlry-sh_dbx);		\
	    }

#define Copy_Rect_GT_INTERCHANNEL(src_x, src_y, dulx, duly, dlrx, dlry) \
	    GT_Copy_Rectangle_Interchannel(src_x-sh_sbx, src_y-sh_sbx, 	\
				    dulx-sh_dbx, duly-sh_dbx, 		\
				    dlrx-sh_dbx, dlry-sh_dbx)

#define Copy_Rect_GT_INTERBUFFER(src_x, src_y, dulx, duly, dlrx, dlry) 	\
	    GT_Copy_Rectangle_Interbuffer(src_x-sh_sbx, src_y-sh_sbx, 	\
				    dulx-sh_dbx, duly-sh_dbx, 		\
				    dlrx-sh_dbx, dlry-sh_dbx)

#define	End_Copy_Shape_Macros(dst_raster)	\
	}

#define Begin_Texture_Shape_Macros(dst_raster, fill_raster, attrs)	\
    {									\
FAST 	Unsgn32	flb = fill_raster->RAS_LINEBYTES;			\
	Unsgn8	*fill_base_y_adr, *fill_strt_y_adr=0;			\
	Unsgn8	*fill_lft_adr, *fill_strt_adr;				\
	Sgn32	fpy = -32768;						\
	Unsgn32	fw = fill_width;					\
	Unsgn32 fh = fill_height;					\
	Unsgn32	fill_data[33];						\
									\
	GT_Setup_Stencil_Mode(dst_raster);				\
									\
	gt_set_stencil_write_mask(gtc, 0xffffffff, gtsp);	\
									\
	if ((attrs)->fill_style == CTX_FILL_OPAQUE_STIPPLED) { 		\
	    gt_set_stencil_transparancy_flag( gtc,			\
					      GT_OPAQUE_STENCIL,	\
					      gtsp);		\
	} else {							\
	    gt_set_stencil_transparancy_flag( gtc, 			\
					      GT_TRANSPARENT_STENCIL,	\
					      gtsp);		\
	}								\
	fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA	\
				+ (Unsgn32) ((Unsgn16) fill_base_y	\
				* (Unsgn16) flb));			\
	Optimize_Fill_Raster();

#define Select_Tex_Raster_Func(dst_raster,fill_raster)

#define	Setup_Texture_Raster_Shape_Y					\
	if (++fpy == fill_strt.y)					\
	  {								\
	    fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr	\
				+ flb);					\
	  }								\
	else								\
	  {								\
	    fpy = fill_strt.y;						\
	    fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_base_y_adr	\
				+ (Unsgn32) ((Unsgn16) fill_strt.y	\
				* (Unsgn16) flb));			\
	  }


#define	Setup_Texture_Raster_Shape_1_N					\
	fill_lft_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr		\
			+ (fill_base_x >> 3));				\
	fill_strt_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr		\
			+ (fill_strt.x >> 3));				\
									\
	if ((fw < 32) && ((dst_right.x-dst_left.x) <= fw)) {		\
	    GT_Tex_Raster_Narrow_1_N;					\
	} else if (fw == 32) {						\
	    GT_Tex_Raster_Opt_1_N;					\
	} else {							\
	    GT_Tex_Raster_1_N;						\
        }


#define Tex_Raster

#define	End_Texture_Shape_Macros(dst_raster, fill_raster)		\
	GT_End_Stencil_Mode;						\
	}

#define Pack_Nibble(nibble)                                             \
        nibble &= 0xC0;                                                 \
        nibble |= nibble >> 2;

#define Pack_Byte(byte)                                                 \
        byte &= 0xF0;                                                   \
        byte |= byte >> 4;


/*
 * Optimize_Fill_Raster 
 * If the width of the fill raster is 2,4,8, or 16 create a 32 bit wide
 * version of the fill raster so that we can use the fastest fill macro
 */
#define Optimize_Fill_Raster()						\
{									\
	    if (fh <= 32)						\
	      {								\
		Unsgn32     *repl_data, *repl_start;			\
		Unsgn8      *orig_data;					\
									\
		orig_data = fill_base_y_adr;				\
		repl_data = (Unsgn32 *) ((Unsgn32)&fill_data[1] & ~3);	\
		repl_start = repl_data;					\
		switch (fw)						\
		  {							\
		    FAST    Unsgn32 new_data;				\
			    Unsgn32 i;					\
		    case 2:						\
			for (i = 0; i < fh; i++)			\
			  {						\
			    new_data = *orig_data;			\
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					    + flb;			\
			    Pack_Nibble(new_data);			\
			    Pack_Byte(new_data);			\
			    new_data |= (new_data << 8);		\
			    new_data |= (new_data << 16);		\
			    *repl_data++ = new_data;			\
			  }						\
		    break;						\
									\
		    case 4:						\
			for (i = 0; i < fh; i++)			\
			  {						\
			    new_data = *orig_data;			\
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					    + flb;			\
			    Pack_Byte(new_data);			\
			    new_data |= (new_data << 8);		\
			    new_data |= (new_data << 16);		\
			    *repl_data++ = new_data;			\
			  }						\
		    break;						\
									\
		    case 8:						\
			for (i = 0; i < fh; i++)			\
			  {						\
			    new_data = *orig_data;			\
			    orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					    + flb;			\
			    new_data |= (new_data << 8);		\
			    new_data |= (new_data << 16);		\
			    *repl_data++ = new_data;			\
			  }						\
		    break;						\
									\
		    case 16:						\
		    {							\
			Unsgn16	*p = (Unsgn16 *)((Unsgn32)orig_data&~1);\
			Unsgn32	fls = flb >> 1;				\
			for (i = 0; i < fh; i++)			\
			  {						\
			    new_data = *p; 				\
			    p += fls;					\
			    new_data |= (new_data << 16);		\
			    *repl_data++ = new_data;			\
			  }						\
		    }							\
		    break;						\
									\
		    case 32:						\
		    break;						\
									\
		    default:						\
		    break;						\
		  }							\
		if (repl_data > repl_start)				\
		  {							\
		    flb = 4;						\
		    fw = 32;						\
		    fill_base_y_adr = (Unsgn8 *)repl_start;		\
		  }							\
	      }  							\
}

#endif /* _LIBSHAPES_DD_GT_RAS_MAC_H */
