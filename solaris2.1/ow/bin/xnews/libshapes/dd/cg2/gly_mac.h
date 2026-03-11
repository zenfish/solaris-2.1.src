#ident "@(#)gly_mac.h	23.4 91/07/07 LIBSHAPES_DD_CG2 SMI"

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


#include "di/fb_render.h"

/*
 *	cg2_gly_mac.h
 *
 *	This file contains macros that setup the data structures specific
 *	to CG2 glyph rendering for the Shapes library.
 */

#define Begin_Filled_Glyph_Raster(dst_raster)				\
    {									\
	SH_CG2_GLY_SETUP cg2gs;						\
	struct	cg2fb	*cg = CG2_Ctrl_Reg (dst_raster->RAS_DATA);	\
	struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;	\
	Unsgn16	rop;							\
	Unsgn32	isopt = 0;						\
	Init_CG2_for_Pixels(dst_raster, attrs);				\
	cg2gs.cg = (Unsgn8 *) cg;					\
 	cg2gs.prime = &cg->ropcontrol[CG2_ALLROP].prime.ropregs.mrc_source1;\
	cg2gs.dst_linebytes = dst_raster->RAS_LINEBYTES;		\


#define Begin_Solid_Glyph_Raster(dst_raster)				\
	Begin_Filled_Glyph_Raster(dst_raster);				\
	cg2gs.dst_linebytes = dst_raster->RAS_LINEBYTES >> 3;		\
	cg2_setropmode(cg,PWWWRD);					\
	rop = (Unsgn16) (attrs)->rop;					\
	cg->ppmask.reg = ~attrs->col;					\
	cg2_setfunction(cg,CG2_ALLROP, (rop << 2 | 2));			\
	cg->ppmask.reg = attrs->col;					\
	cg2_setfunction(cg,CG2_ALLROP, ((rop & ~3) | 2));		\
	cg->ppmask.reg = (attrs->plane_enable & 255);

#define	Begin_Fill_Glyph_Raster(dst_raster,fill_raster,fill_width,fill_height)\
	Begin_Filled_Glyph_Raster(dst_raster);				\
	cg2gs.fgnd_color = attrs->col;					\
	cg2gs.bknd_color = attrs->bcol;					\
	cg2gs.fill_linebytes = fill_raster->RAS_LINEBYTES;		\
	cg2gs.fill_width = fill_width;					\
	cg2gs.fill_height = fill_height;				\
	if (fill_raster->ras_depth_index == RAS_DEPTH_1)		\
	    if ((fill_width & 0xF) == 0) isopt = ~0;

	

#define	Select_Tex_Glyph_Func(dst_raster,fill_raster)			\
    {									\
extern	void	sh_cg2_TXGL_188pg();
 

#define	Fill_Glyph


#define	Tex_Glyph							\
	sh_cg2_TXGL_188pg(&cg2gs);


#define	Setup_Mem_Masks_C						\
        cg2gs.dst_lft_skew = 7 -((ulc.x - dst_base_x) & 0x07);		\
        cg2gs.dst_lft_mask = 0x01 << cg2gs.dst_lft_skew;		\
        cg2gs.dst_rht_mask = 0x80 >> ((ulc.x + (glyph->gl_WIDTH - 1)	\
					   - dst_base_x) & 0x07);

#define	Setup_Mem_Masks_Shape_C						\
        cg2gs.dst_lft_skew = 7 - ((dst_left.x - dst_base_x) & 0x07);	\
        cg2gs.dst_lft_mask = 0x01 << cg2gs.dst_lft_skew;		\
        cg2gs.dst_rht_mask = 0x80 >> ((dst_right.x - dst_base_x) & 0x07);

#define	Setup_Glyph_Mask_C						\
        cg2gs.gly_lft_mask = 0x80;					\
	cg2gs.gly_lft_skew = 7;

#define	Setup_Glyph_Mask_I						\
        cg2gs.gly_lft_mask = (Unsgn32) 0x80000000;			\
        cg2gs.gly_lft_skew = 7;

#define	Setup_Glyph_Mask_Shape_C					\
        cg2gs.gly_lft_skew = 7 - ((gly.x - ulc.x) & 0x07);		\
        cg2gs.gly_lft_mask = 0x01 << cg2gs.gly_lft_skew;

#define	Setup_Glyph_Mask_Shape_I					\
        cg2gs.gly_lft_skew = 7 - ((gly.x - ulc.x) & 0x07);		\
        cg2gs.gly_lft_mask = (Unsgn32) 0x01000000 << cg2gs.gly_lft_skew;

#define	Setup_Fill_Masks_C						\
	cg2gs.fill_lft_skew = 7 - (fill_base_x & 0x07);			\
	cg2gs.fill_lft_mask = 0x01 << cg2gs.fill_lft_skew;		\
	cg2gs.fill_strt_skew = 7 - (fill_strt.x & 0x07);		\
        cg2gs.fill_strt_mask = 0x01 << cg2gs.fill_strt_skew;

#define	Setup_Fill_Masks_I						\
	cg2gs.fill_lft_mask = (Unsgn32) 0x80000000 >> (fill_base_x & 0x07);\
        cg2gs.fill_strt_mask = (Unsgn32) 0x80000000 >> (fill_strt.x & 0x07);


#define	Setup_Fill_Glyph_1_8_8						\
	cg2gs.gly_linebytes = glyph->gl_LINEBYTES;			\
	cg2gs.dst_lft_adr = (Unsgn8 *)((Unsgn32)(cg)			\
			+ (Unsgn32) ((Unsgn16) (ulc.y - dst_base_y)	\
			* (Unsgn16) cg2gs.dst_linebytes)		\
			+ (ulc.x - dst_base_x));			\
	cg2gs.dst_rht_adr = (Unsgn8 *)((Unsgn32) cg2gs.dst_lft_adr	\
			+ (glyph->gl_WIDTH - 1));			\
	cg2gs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph)));\
	cg2gs.fill_base_adr = cg2gs.fill_lft_adr =			\
		(Unsgn8 *) fill_raster->RAS_DATA;			\
	cg2gs.fill_base_adr = (Unsgn8 *)((Unsgn32) cg2gs.fill_base_adr	\
			+ (Unsgn32) ((Unsgn16) fill_base_y		\
			* (Unsgn16) cg2gs.fill_linebytes) + fill_base_x);\
	cg2gs.fill_lft_adr = cg2gs.fill_strt_adr = 			\
			(Unsgn8 *)((Unsgn32) cg2gs.fill_lft_adr		\
			+ (Unsgn32) ((Unsgn16) fill_strt.y		\
			* (Unsgn16) cg2gs.fill_linebytes));		\
	cg2gs.fill_lft_adr = (Unsgn8 *)((Unsgn32) cg2gs.fill_lft_adr	\
			+ fill_base_x);					\
	cg2gs.fill_strt_adr = (Unsgn8 *)((Unsgn32) cg2gs.fill_strt_adr	\
			+ fill_strt.x);					\
	Setup_Glyph_Mask_I;						\
	cg2gs.dst_frst_y = 0;						\
	cg2gs.dst_last_y = glyph->gl_HEIGHT;				\
	cg2gs.fill_frst_y = fill.y;					\
	cg2gs.fill_strt_x = fill.x;					\
	cg2gs.fill_strt_width = fill_width - fill.x;


#define	Setup_Fill_Glyph_Shape_1_8_8					\
	cg2gs.gly_linebytes = glyph->gl_LINEBYTES;			\
	cg2gs.dst_lft_adr = cg2gs.dst_rht_adr =				\
			(Unsgn8 *)((Unsgn32)(cg)			\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) cg2gs.dst_linebytes));		\
	cg2gs.dst_lft_adr = (Unsgn8 *)((Unsgn32) cg2gs.dst_lft_adr	\
			+ dst_left.x - dst_base_x);			\
	cg2gs.dst_rht_adr = (Unsgn8 *)((Unsgn32) cg2gs.dst_rht_adr	\
			+ dst_right.x - dst_base_x);			\
	cg2gs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph))\
			+ (Unsgn32) ((Unsgn16) (gly.y - ulc.y)		\
			* (Unsgn16) cg2gs.gly_linebytes)		\
			+ ((gly.x - ulc.x) >> 3));			\
	cg2gs.fill_base_adr = cg2gs.fill_lft_adr =			\
		(Unsgn8 *) fill_raster->RAS_DATA;			\
	cg2gs.fill_base_adr = (Unsgn8 *)((Unsgn32) cg2gs.fill_base_adr	\
			+ (Unsgn32) ((Unsgn16) fill_base_y		\
			* (Unsgn16) cg2gs.fill_linebytes) + fill_base_x);\
	cg2gs.fill_lft_adr = cg2gs.fill_strt_adr = 			\
			(Unsgn8 *)((Unsgn32) cg2gs.fill_lft_adr		\
			+ (Unsgn32) ((Unsgn16) fill_strt.y		\
			* (Unsgn16) cg2gs.fill_linebytes));		\
	cg2gs.fill_lft_adr = (Unsgn8 *)((Unsgn32) cg2gs.fill_lft_adr	\
			+ fill_base_x);					\
	cg2gs.fill_strt_adr = (Unsgn8 *)((Unsgn32) cg2gs.fill_strt_adr	\
			+ fill_strt.x);					\
	Setup_Glyph_Mask_Shape_I;					\
	cg2gs.dst_frst_y = dst_left.y;					\
	cg2gs.dst_last_y = y_max;					\
	cg2gs.fill_frst_y = fill.y;					\
	cg2gs.fill_strt_x = fill.x;					\
	cg2gs.fill_strt_width = fill_width - fill.x;

		
#define	End_Solid_Glyph							\
	cg->ppmask.reg = 255;						\
    }									\
    }

#define	End_Fill_Glyph							\
	End_Solid_Glyph
