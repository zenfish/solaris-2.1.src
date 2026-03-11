#ident "@(#)gly_mac.h	23.6 91/11/14 LIBSHAPES/INCLUDE/MEM SMI"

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
 *	mem_gly_mac.h
 *
 *	This file contains macros that setup the data structures specific
 *	to glyph rendering for the Shapes library.
 */

#define Begin_Solid_Glyph_Raster(dst_raster)				\
    {									\
	SH_MEM_GLY_SETUP mgs;						\
	Unsgn32	isopt = 0;						\
	mgs.dst_linebytes = (dst_raster)->RAS_LINEBYTES;		\
	mgs.fgnd_color = attrs->col;					\
	if ((dst_raster)->ras_depth_index == RAS_DEPTH_1)		\
	    mgs.recalc_dst_masks = ((mgs.dst_linebytes < 4)		\
			|| (mgs.dst_linebytes & 3)) ? 65535 : 1;	\
	mgs.plane_mask = 						\
		attrs->plane_enable & (dst_raster)->ras_screen->SCR_MAX_PLANE_MASK;\
	mgs.rop = (Unsgn32) attrs->rop;					\
	if ((dst_raster)->ras_depth_index == RAS_DEPTH_8)		\
	{								\
	    mgs.fgnd_color |= mgs.fgnd_color << 8;			\
	    mgs.fgnd_color |= mgs.fgnd_color << 16;			\
	    mgs.plane_mask |= mgs.plane_mask << 8;			\
	    mgs.plane_mask |= mgs.plane_mask << 16;			\
	}


#define	Begin_Fill_Glyph_Raster(dst_raster,fill_raster,fill_width,fill_height)\
	Begin_Solid_Glyph_Raster(dst_raster);				\
	mgs.bknd_color = attrs->bcol;					\
	if (dst_raster->ras_depth_index == RAS_DEPTH_8)			\
	  {								\
	   mgs.bknd_color |= mgs.bknd_color << 8;			\
	   mgs.bknd_color |= mgs.bknd_color << 16;			\
	  }								\
	mgs.fill_linebytes = fill_raster->RAS_LINEBYTES;		\
	mgs.fill_width = fill_width;					\
	mgs.fill_height = fill_height;


#define	Select_Solid_Glyph_Func(dst_raster)				\
    {									\
extern	CLASS_OPER	*sh_mem_FLGL_1____[];				\
extern	CLASS_OPER	*sh_mem_FLGLo8_1____[];				\
extern	CLASS_OPER	*sh_mem_FLGLo16_1____[];			\
extern	CLASS_OPER	*sh_mem_FLGLo32_1____[];			\
	CLASS_OPER	mem_solid_gly_func;				\
	CLASS_OPER	mem_solid_glyog_func;				\
	CLASS_OPER	mem_solid_glyo8_func;				\
	CLASS_OPER	mem_solid_glyo16_func;				\
	CLASS_OPER	mem_solid_glyo32_func;				\
	mem_solid_glyog_func =						\
	mem_solid_gly_func = (CLASS_OPER ) sh_mem_FLGL_1____[		\
	 dst_raster->ras_depth_index] [attrs->disp];			\
	mem_solid_glyo8_func = (CLASS_OPER ) sh_mem_FLGLo8_1____[	\
	 dst_raster->ras_depth_index] [attrs->disp];			\
	mem_solid_glyo16_func = (CLASS_OPER ) sh_mem_FLGLo16_1____[	\
	 dst_raster->ras_depth_index] [attrs->disp];			\
	mem_solid_glyo32_func = (CLASS_OPER ) sh_mem_FLGLo32_1____[	\
	 dst_raster->ras_depth_index] [attrs->disp];



#define	Select_Tex_Glyph_Func(dst_raster,fill_raster)			\
    {									\
extern	CLASS_OPER	*sh_mem_TXGL_1____[];				\
extern	CLASS_OPER	*sh_mem_TXGLo1____[];				\
	CLASS_OPER	mem_tex_gly_func;				\
	if (isopt) mem_tex_gly_func = (CLASS_OPER ) sh_mem_TXGLo1____[	\
	 (fill_raster->ras_depth_index << RAS_DEPTH_FLD_WDTH)		\
		| dst_raster->ras_depth_index] [attrs->disp];		\
	else mem_tex_gly_func = (CLASS_OPER ) sh_mem_TXGL_1____[	\
	 (fill_raster->ras_depth_index << RAS_DEPTH_FLD_WDTH)		\
		| dst_raster->ras_depth_index] [attrs->disp];
 
 

#define	Fill_Glyph							\
	(*mem_solid_gly_func)(&mgs);

#define	Tex_Glyph							\
	(*mem_tex_gly_func)(&mgs);

#ifdef	i386

#define	Setup_Mem_Masks_C						\
	mgs.dst_lft_skew = ((ulc.x - dst_base_x) & 0x07);		\
        mgs.dst_lft_mask = 0x01 << mgs.dst_lft_skew;			\
        mgs.dst_rht_mask = 0x01 << ((ulc.x + (glyph->gl_WIDTH - 1)	\
					   - dst_base_x) & 0x07);

#define	Setup_Mem_Masks_Shape_C						\
        mgs.dst_lft_skew = ((dst_left.x - dst_base_x) & 0x07);		\
        mgs.dst_lft_mask = 0x01 << mgs.dst_lft_skew;			\
        mgs.dst_rht_mask = 0x01 << ((dst_right.x - dst_base_x) & 0x07);

#define	Setup_Glyph_Mask_C						\
        mgs.gly_lft_mask = 0x01;					\
	mgs.gly_lft_skew = 0;

#define	Setup_Glyph_Mask_Shape_C					\
	mgs.gly_lft_skew = ((gly.x - ulc.x) & 0x07);			\
        mgs.gly_lft_mask = 0x01 << mgs.gly_lft_skew;

#define	Setup_Glyph_Mask_I						\
	Setup_Glyph_Mask_C

#define	Setup_Glyph_Mask_Shape_I					\
	Setup_Glyph_Mask_Shape_C

#define	Setup_Fill_Masks_C						\
	mgs.fill_lft_skew = (fill_base_x & 0x07);			\
	mgs.fill_lft_mask = 0x01 << mgs.fill_lft_skew;			\
	mgs.fill_strt_skew = (fill_strt.x & 0x07);			\
        mgs.fill_strt_mask = 0x01 << mgs.fill_strt_skew;

#define	Setup_Fill_Masks_I						\
	Setup_Fill_Masks_C


#else	/* i386 */

#define	Setup_Mem_Masks_C						\
        mgs.dst_lft_skew = 7 -((ulc.x - dst_base_x) & 0x07);		\
        mgs.dst_lft_mask = 0x01 << mgs.dst_lft_skew;			\
        mgs.dst_rht_mask = 0x80 >> ((ulc.x + (glyph->gl_WIDTH - 1)	\
					   - dst_base_x) & 0x07);

#define	Setup_Mem_Masks_Shape_C						\
        mgs.dst_lft_skew = 7 - ((dst_left.x - dst_base_x) & 0x07);	\
        mgs.dst_lft_mask = 0x01 << mgs.dst_lft_skew;			\
        mgs.dst_rht_mask = 0x80 >> ((dst_right.x - dst_base_x) & 0x07);

#define	Setup_Glyph_Mask_C						\
        mgs.gly_lft_mask = 0x80;					\
	mgs.gly_lft_skew = 7;

#define	Setup_Glyph_Mask_I						\
        mgs.gly_lft_mask = (Unsgn32) 0x80000000;			\
        mgs.gly_lft_skew = 7;

#define	Setup_Glyph_Mask_Shape_C					\
        mgs.gly_lft_skew = 7 - ((gly.x - ulc.x) & 0x07);		\
        mgs.gly_lft_mask = 0x01 << mgs.gly_lft_skew;

#define	Setup_Glyph_Mask_Shape_I					\
        mgs.gly_lft_skew = 7 - ((gly.x - ulc.x) & 0x07);		\
        mgs.gly_lft_mask = (Unsgn32) 0x01000000 << mgs.gly_lft_skew;

#define	Setup_Fill_Masks_C						\
	mgs.fill_lft_skew = 7 - (fill_base_x & 0x07);			\
	mgs.fill_lft_mask = 0x01 << mgs.fill_lft_skew;			\
	mgs.fill_strt_skew = 7 - (fill_strt.x & 0x07);			\
        mgs.fill_strt_mask = 0x01 << mgs.fill_strt_skew;

#define	Setup_Fill_Masks_I						\
	mgs.fill_lft_mask = (Unsgn32) 0x80000000 >> (fill_base_x & 0x07);\
        mgs.fill_strt_mask = (Unsgn32) 0x80000000 >> (fill_strt.x & 0x07);

#endif	/* i386 */


#define Setup_Glyph							\
	mgs.gly_linebytes = (Unsgn32)(glyph->gl_WIDTH + 7)/8;			\
	mgs.gly_linebytes =						\
            ((glyph->gl_TYPE & RAS_ALIGN_8) ?  mgs.gly_linebytes :	\
            ((glyph->gl_TYPE & RAS_ALIGN_16) ? (mgs.gly_linebytes + 1) & ~1 : \
                		              (mgs.gly_linebytes + 3) & ~3));\
	mgs.recalc_gly_shft = ((mgs.gly_linebytes < 4)			\
			|| (mgs.gly_linebytes & 3)) ? 65535 : 1;

#define	Setup_Filled_Glyph_1_1						\
	Setup_Glyph;							\
	mgs.dst_lft_adr = mgs.dst_rht_adr =				\
			(Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16)(ulc.y - dst_base_y)	\
			* (Unsgn16) mgs.dst_linebytes));		\
	mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32) mgs.dst_lft_adr		\
			+ ((ulc.x - dst_base_x) >> 3));			\
	mgs.dst_rht_adr = (Unsgn8 *)((Unsgn32) mgs.dst_rht_adr		\
			+ ((ulc.x + (glyph->gl_WIDTH - 1)		\
			- dst_base_x) >> 3));				\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph)));\
	Setup_Mem_Masks_C;						\
	Setup_Glyph_Mask_C;						\
	mgs.dst_frst_y = 0;						\
	mgs.dst_last_y = glyph->gl_HEIGHT;


#define	Setup_Solid_Glyph_1_1						\
	Setup_Filled_Glyph_1_1;						\
	mem_solid_gly_func = (mgs.gly_linebytes == 1)			\
		? mem_solid_glyo8_func : (mgs.gly_linebytes == 2)	\
		? mem_solid_glyo16_func : (mgs.gly_linebytes == 4)	\
		? mem_solid_glyo32_func : mem_solid_glyog_func;




#define	Setup_Solid_Glyph_1_8						\
	Setup_Filled_Glyph_1_8;						\
	mem_solid_gly_func = (mgs.gly_linebytes == 1)			\
		? mem_solid_glyo8_func : (mgs.gly_linebytes == 2)	\
		? mem_solid_glyo16_func : (mgs.gly_linebytes == 4)	\
		? mem_solid_glyo32_func : mem_solid_glyog_func;


#define Setup_Filled_Glyph_1_32                                         \
        Setup_Glyph;                                                    \
        mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32)(dst_raster->RAS_DATA)    \
                        + (Unsgn32) ((Unsgn16)(ulc.y - dst_base_y)      \
                        * (Unsgn16) mgs.dst_linebytes)                  \
                        + ((ulc.x - dst_base_x) << 2));                 \
        mgs.gly_lft_adr =                                               \
           (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph)));\
        Setup_Glyph_Mask_I;                                             \
        mgs.dst_frst_y = 0;                                             \
        mgs.dst_last_y = glyph->gl_HEIGHT;                              \
        mgs.dst_width = glyph->gl_WIDTH;


#define	Setup_Solid_Glyph_1_32						\
	Setup_Filled_Glyph_1_32;					\
	mem_solid_gly_func = (mgs.gly_linebytes == 1)			\
		? mem_solid_glyo8_func : (mgs.gly_linebytes == 2)	\
		? mem_solid_glyo16_func : (mgs.gly_linebytes == 4)	\
		? mem_solid_glyo32_func : mem_solid_glyog_func;





#define	Setup_Fill_Glyph_1_8_8						\
	Setup_Glyph;							\
	mgs.dst_lft_adr = (Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32)((Unsgn16)(ulc.y - dst_base_y)	\
			* (Unsgn16) mgs.dst_linebytes)			\
			+ (ulc.x - dst_base_x));			\
	mgs.dst_rht_adr = (Unsgn8 *)((Unsgn32) mgs.dst_lft_adr		\
			+ glyph->gl_WIDTH - 1);				\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph)));\
	mgs.fill_base_adr = mgs.fill_lft_adr =				\
		(Unsgn8 *) fill_raster->RAS_DATA;			\
	mgs.fill_base_adr = (Unsgn8 *)((Unsgn32) mgs.fill_base_adr	\
			+ (Unsgn32) ((Unsgn16)fill_base_y		\
			* (Unsgn16) mgs.fill_linebytes) + fill_base_x);	\
	mgs.fill_lft_adr = mgs.fill_strt_adr = 				\
			(Unsgn8 *)((Unsgn32) mgs.fill_lft_adr		\
			+ (Unsgn32)((Unsgn16) fill_strt.y		\
			* (Unsgn16) mgs.fill_linebytes));		\
	mgs.fill_lft_adr = (Unsgn8 *)((Unsgn32)mgs.fill_lft_adr+fill_base_x);\
	mgs.fill_strt_adr = (Unsgn8 *)((Unsgn32) mgs.fill_strt_adr	\
			+ fill_strt.x);					\
	Setup_Glyph_Mask_I;						\
	mgs.dst_frst_y = 0;						\
	mgs.dst_last_y = glyph->gl_HEIGHT;				\
	mgs.fill_frst_y = fill.y;					\
	mgs.fill_strt_x = fill.x;					\
	mgs.fill_strt_width = fill_width - fill.x;

		
#define	Setup_Fill_Glyph_1_32_32					\
	Setup_Glyph;							\
	mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16) (ulc.y - dst_base_y)	\
			* (Unsgn16) mgs.dst_linebytes)			\
			+ ((ulc.x - dst_base_x) << 2));			\
	mgs.dst_rht_adr = (Unsgn8 *)((Unsgn32) mgs.dst_lft_adr		\
			+ ((glyph->gl_WIDTH - 1) << 2));		\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph)));\
	mgs.fill_base_adr = mgs.fill_lft_adr =				\
		(Unsgn8 *) fill_raster->RAS_DATA;			\
	mgs.fill_base_adr = (Unsgn8 *)((Unsgn32) mgs.fill_base_adr	\
			+ (Unsgn32) ((Unsgn16) fill_base_y		\
			* (Unsgn16) mgs.fill_linebytes)			\
			+ (fill_base_x << 2));				\
	mgs.fill_lft_adr = mgs.fill_strt_adr = 				\
			(Unsgn8 *)((Unsgn32) mgs.fill_lft_adr		\
			+ (Unsgn32) ((Unsgn16) fill_strt.y		\
			* (Unsgn16) mgs.fill_linebytes));		\
	mgs.fill_lft_adr = (Unsgn8 *)((Unsgn32) mgs.fill_lft_adr	\
			+ (fill_base_x << 2));				\
	mgs.fill_strt_adr = (Unsgn8 *)((Unsgn32) mgs.fill_strt_adr	\
			+ (fill_strt.x << 2));				\
	Setup_Glyph_Mask_I;						\
	mgs.dst_frst_y = 0;						\
	mgs.dst_last_y = glyph->gl_HEIGHT;				\
	mgs.fill_frst_y = fill.y;					\
	mgs.fill_strt_x = fill.x;					\
	mgs.fill_strt_width = fill_width - fill.x;



#define	Setup_Filled_Glyph_Shape_1_1					\
	Setup_Glyph;							\
	mgs.dst_lft_adr = mgs.dst_rht_adr =				\
			(Unsgn8 *)((Unsgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) mgs.dst_linebytes));		\
	mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32) mgs.dst_lft_adr		\
			+ ((dst_left.x - dst_base_x) >> 3));		\
	mgs.dst_rht_adr = (Unsgn8 *)((Unsgn32) mgs.dst_rht_adr		\
			+ ((dst_right.x  - dst_base_x) >> 3));		\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph))\
			+ (Unsgn32) ((Unsgn16) (gly.y - ulc.y)		\
			* (Unsgn16) mgs.gly_linebytes)			\
			+ ((gly.x - ulc.x) >> 3));			\
	Setup_Mem_Masks_Shape_C;					\
	Setup_Glyph_Mask_Shape_C;					\
	mgs.dst_frst_y = dst_left.y;					\
	mgs.dst_last_y = y_max;


#define	Setup_Solid_Glyph_Shape_1_1					\
	Setup_Filled_Glyph_Shape_1_1;					\
	mem_solid_gly_func = (mgs.gly_linebytes == 1)			\
		? mem_solid_glyo8_func : (mgs.gly_linebytes == 2)	\
		? mem_solid_glyo16_func : (mgs.gly_linebytes == 4)	\
		? mem_solid_glyo32_func : mem_solid_glyog_func;


#define	Setup_Filled_Glyph_Shape_1_8					\
	Setup_Glyph;							\
	mgs.dst_lft_adr = mgs.dst_rht_adr =				\
			(Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) mgs.dst_linebytes));		\
	mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32) mgs.dst_lft_adr		\
			+ (dst_left.x - dst_base_x));			\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph))\
			+ (Unsgn32) ((Unsgn16) (gly.y - ulc.y)		\
			* (Unsgn16) mgs.gly_linebytes)			\
			+ ((gly.x - ulc.x) >> 3));			\
	Setup_Glyph_Mask_Shape_I;					\
	mgs.dst_frst_y = dst_left.y;					\
	mgs.dst_last_y = y_max;						\
	mgs.dst_width = dst_right.x - dst_left.x + 1;

#define	Setup_Solid_Glyph_Shape_1_8					\
	Setup_Filled_Glyph_Shape_1_8;					\
	mem_solid_gly_func = (mgs.gly_linebytes == 1)			\
		? mem_solid_glyo8_func : (mgs.gly_linebytes == 2)	\
		? mem_solid_glyo16_func : (mgs.gly_linebytes == 4)	\
		? mem_solid_glyo32_func : mem_solid_glyog_func;


#define	Setup_Filled_Glyph_Shape_1_32					\
	Setup_Glyph;							\
	mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) mgs.dst_linebytes)			\
			+ ((dst_left.x - dst_base_x) << 2));		\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph))\
			+ (Unsgn32) ((Unsgn16) (gly.y - ulc.y)		\
			* (Unsgn16) mgs.gly_linebytes)			\
			+ ((gly.x - ulc.x) >> 3));			\
	Setup_Glyph_Mask_Shape_I;					\
	mgs.dst_frst_y = dst_left.y;					\
	mgs.dst_last_y = y_max;						\
	mgs.dst_width = dst_right.x - dst_left.x + 1;


#define	Setup_Solid_Glyph_Shape_1_32					\
	Setup_Filled_Glyph_Shape_1_32;					\
	mem_solid_gly_func = (mgs.gly_linebytes == 1)			\
		? mem_solid_glyo8_func : (mgs.gly_linebytes == 2)	\
		? mem_solid_glyo16_func : (mgs.gly_linebytes == 4)	\
		? mem_solid_glyo32_func : mem_solid_glyog_func;




#define	Setup_Fill_Glyph_Shape_1_8_8					\
	Setup_Glyph;							\
	mgs.dst_lft_adr = mgs.dst_rht_adr =				\
			(Unsgn8 *)((Sgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) mgs.dst_linebytes));		\
	mgs.dst_lft_adr = (Unsgn8 *)((Unsgn32) mgs.dst_lft_adr		\
			+ dst_left.x - dst_base_x);			\
	mgs.dst_rht_adr = (Unsgn8 *)((Unsgn32) mgs.dst_rht_adr		\
			+ dst_right.x - dst_base_x);			\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph))\
			+ (Unsgn32) ((Unsgn16) (gly.y - ulc.y)		\
			* (Unsgn16) mgs.gly_linebytes)			\
			+ ((gly.x - ulc.x) >> 3));			\
	mgs.fill_base_adr = mgs.fill_lft_adr =				\
		(Unsgn8 *) fill_raster->RAS_DATA;			\
	mgs.fill_base_adr = (Unsgn8 *)((Unsgn32) mgs.fill_base_adr	\
			+ (Unsgn32) ((Unsgn16) fill_base_y		\
			* (Unsgn16) mgs.fill_linebytes) + fill_base_x);	\
	mgs.fill_lft_adr = mgs.fill_strt_adr = 				\
			(Unsgn8 *)((Unsgn32) mgs.fill_lft_adr		\
			+ (Unsgn32) ((Unsgn16) fill_strt.y		\
			* (Unsgn16) mgs.fill_linebytes));		\
	mgs.fill_lft_adr = (Unsgn8 *)((Unsgn32)mgs.fill_lft_adr+fill_base_x);\
	mgs.fill_strt_adr = (Unsgn8 *)((Unsgn32) mgs.fill_strt_adr	\
			+ fill_strt.x);					\
	Setup_Glyph_Mask_Shape_I;					\
	mgs.dst_frst_y = dst_left.y;					\
	mgs.dst_last_y = y_max;						\
	mgs.fill_frst_y = fill.y;					\
	mgs.fill_strt_x = fill.x;					\
	mgs.fill_strt_width = fill_width - fill.x;

		
#define	Setup_Fill_Glyph_Shape_1_32_32					\
	Setup_Glyph;							\
	mgs.dst_lft_adr = mgs.dst_rht_adr =				\
			(Unsgn8 *)((Unsgn32)(dst_raster->RAS_DATA)	\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) mgs.dst_linebytes));		\
	mgs.dst_lft_adr = (Unsgn8 *) ((Unsgn32) mgs.dst_lft_adr		\
			+ ((dst_left.x - dst_base_x) << 2));		\
	mgs.dst_rht_adr = (Unsgn8 *)((Unsgn32) mgs.dst_rht_adr		\
			+ ((dst_right.x - dst_base_x) << 2));		\
	mgs.gly_lft_adr =						\
	   (Unsgn8 *) ((Unsgn32)((Unsgn8 *)glyph + sizeof(struct sh_glyph))\
			+ (Unsgn32) ((Unsgn16) (gly.y - ulc.y)		\
			* (Unsgn16) mgs.gly_linebytes)			\
			+ ((gly.x - ulc.x) >> 3));			\
	mgs.fill_base_adr = mgs.fill_lft_adr =				\
		(Unsgn8 *) fill_raster->RAS_DATA;			\
	mgs.fill_base_adr = (Unsgn8 *)((Unsgn32) mgs.fill_base_adr	\
			+ (Unsgn32) ((Unsgn16) fill_base_y		\
			* (Unsgn16) mgs.fill_linebytes)			\
			+ (fill_base_x << 2));				\
	mgs.fill_lft_adr = mgs.fill_strt_adr = 				\
			(Unsgn8 *)((Unsgn32) mgs.fill_lft_adr		\
			+ (Unsgn32) ((Unsgn16) fill_strt.y		\
			* (Unsgn16) mgs.fill_linebytes));		\
	mgs.fill_lft_adr = (Unsgn8 *)((Unsgn32) mgs.fill_lft_adr	\
			+ (fill_base_x << 2));				\
	mgs.fill_strt_adr = (Unsgn8 *)((Unsgn32) mgs.fill_strt_adr	\
			+ (fill_strt.x << 2));				\
	Setup_Glyph_Mask_Shape_I;					\
	mgs.dst_frst_y = dst_left.y;					\
	mgs.dst_last_y = y_max;						\
	mgs.fill_frst_y = fill.y;					\
	mgs.fill_strt_x = fill.x;					\
	mgs.fill_strt_width = fill_width - fill.x;



#define	End_Solid_Glyph							\
    }									\
    }

#define	End_Fill_Glyph							\
	End_Solid_Glyph
