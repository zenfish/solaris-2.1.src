#ident "@(#)ras_mac.h	23.4 91/07/07 LIBSHAPES_DD_CG2 SMI"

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
 * This file contains macros that setup the data structures specific
 * to CG2 raster rendering for the Shapes library.
 */

#define Begin_Solid_Raster(dst_raster)					\
    {									\
	SH_CG2_RAS_SETUP cg2rs;						\
	struct	cg2fb	*cg = CG2_Ctrl_Reg (dst_raster->RAS_DATA);	\
	struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;   \
	Init_CG2_for_Scanlines(dst_raster, attrs);			\
	cg2rs.cg = (Unsgn8 *) cg;					\
	cg2rs.prime = &cg->ropcontrol[CG2_ALLROP].prime.ropregs.mrc_source1;\
	cg2rs.dst_linebytes = dst_raster->RAS_LINEBYTES;		\
	cg2rs.dst_frst_y = -32768;					\
	cg2rs.fgnd_color = attrs->col;


#define	Begin_Fill_Raster(dst_raster,fill_raster,fill_width,fill_height)\
    {									\
 	Unsgn32	fill_data[65]; 	/* fill raster data replication area */	\
	Unsgn32	*repl_data, *repl_start;				\
	Unsgn8	*orig_data;						\
	Unsgn32	i, new_data, isopt = 0;					\
	Begin_Solid_Raster(dst_raster);					\
	Init_CG2_for_Pixels(dst_raster, attrs);				\
	cg2rs.fill_linebytes = fill_raster->RAS_LINEBYTES;		\
	cg2rs.fill_prev_y = -32768;					\
	cg2rs.fill_width = fill_width;					\
	cg2rs.fill_height = fill_height;				\
	if (fill_raster->ras_depth_index == RAS_DEPTH_1)		\
	  {								\
	    repl_start = repl_data =					\
		(Unsgn32 *) ((Unsgn32)&fill_data[1] & ~3);		\
	    orig_data = (Unsgn8 *) fill_raster->RAS_DATA;		\
	    switch (fill_width)						\
	      {								\
		case 2:							\
		if (fill_height <=32)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *orig_data;				\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			new_data &= 0xC0;				\
			new_data |= (new_data >> 2);			\
			new_data |= (new_data >> 4);			\
			new_data |= (new_data << 8);			\
			new_data |= (new_data << 16);			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 64 bits */	\
		      }							\
		  }							\
		break;							\
									\
		case 4:							\
		if (fill_height <=32)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *orig_data;				\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			new_data &= 0xF0;				\
			new_data |= (new_data >> 4);			\
			new_data |= (new_data << 8);			\
			new_data |= (new_data << 16);			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 64 bits */	\
		      }							\
		  }							\
		break;							\
									\
		case 8:							\
		if (fill_height <=32)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *orig_data;				\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			new_data |= (new_data << 8);			\
			new_data |= (new_data << 16);			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 64 bits */	\
		      }							\
		  }							\
		break;							\
									\
		case 16:						\
		if (fill_height <=32)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *(Unsgn16 *)orig_data;		\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			new_data |= (new_data << 16);			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 64 bits */	\
		      }							\
		  }							\
		break;							\
									\
		case 32:						\
		if (fill_height <=32)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *(Unsgn32 *)orig_data;		\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 64 bits */	\
		      }							\
		  }							\
		break;							\
									\
		default:						\
		if ((fill_width & 0xF) == 0)				\
		    isopt = ~0;						\
		break;							\
	      }								\
	    if (repl_data > repl_start)					\
	      {								\
	        cg2rs.fill_linebytes = 8;				\
	        cg2rs.fill_width = 64;					\
	      }								\
	  }								\
	else	/* RAS_DRAW_DEPTH != 1 */				\
	  {								\
	    repl_start = repl_data =					\
		(Unsgn32 *) ((Unsgn32)&fill_data[1] & ~3);		\
	    orig_data = (Unsgn8 *) fill_raster->RAS_DATA;		\
	    switch (fill_width)						\
	      {								\
		case 2:							\
		if (fill_height <=16)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *(Unsgn16 *)orig_data;		\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			new_data |= (new_data << 16);			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 16 bytes */	\
		      }							\
		  }							\
		break;							\
									\
		case 4:							\
		if (fill_height <=16)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			new_data = *(Unsgn32 *)orig_data;		\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data;			\
			*repl_data++ = new_data; /* need 16 bytes */	\
		      }							\
		  }							\
		break;							\
									\
		case 8:							\
		if (fill_height <=16)					\
		  {							\
		    isopt = ~0;						\
		    for (i = 0; i < fill_height; i++)			\
		      {							\
			*repl_data++ = *(Unsgn32 *)orig_data;		\
			*repl_data++ = *(Unsgn32 *)(orig_data+4);	\
			*repl_data++ = *(Unsgn32 *)orig_data;		\
			*repl_data++ = *(Unsgn32 *)(orig_data+4);	\
			orig_data = (Unsgn8 *) (Unsgn32) orig_data	\
					+ cg2rs.fill_linebytes;		\
		      }							\
		  }							\
		break;							\
									\
		default:						\
		break;							\
	      }								\
	    if (repl_data > repl_start)					\
	      {								\
		cg2rs.fill_linebytes = 16;				\
		cg2rs.fill_width = 16;					\
	      }								\
	  }								\
	cg2rs.bknd_color = attrs->bcol;					\
	if ((isopt) && (repl_data > repl_start))			\
	        cg2rs.fill_base_y_adr = (Unsgn8 *)repl_start;		\
	else cg2rs.fill_base_y_adr = (Unsgn8 *) fill_raster->RAS_DATA;	\
	cg2rs.fill_base_y_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_base_y_adr\
			+ (Unsgn32) ((Unsgn16) fill_base_y		\
			* (Unsgn16) cg2rs.fill_linebytes));
	    



#define	Select_Solid_Raster_Func(dst_raster)				\
    {									\
	cg2_setropmode(cg,PWWPIX);


#define	Select_Fill_Raster_Func(dst_raster,fill_raster)			\
    {									\
extern	CLASS_OPER	sh_cg2_TXRS_18pg;				\
extern	CLASS_OPER	sh_cg2_TXRSo18pg;				\
extern	CLASS_OPER	sh_cg2_TXRS_88pg;				\
extern	CLASS_OPER	sh_cg2_TXRSo88pg;				\
extern	CLASS_OPER	sh_cg2_OSRS_88pg;				\
	CLASS_OPER	cg2_fill_ras_func;				\
	Unsgn16		rop, rop0, rop1;				\
	if (fill_raster->ras_depth_index == RAS_DEPTH_1)		\
	  {								\
	    if (isopt) cg2_fill_ras_func = (CLASS_OPER ) &sh_cg2_TXRSo18pg;\
	    else cg2_fill_ras_func = (CLASS_OPER ) &sh_cg2_TXRS_18pg;	\
	    cg2rs.dst_linebytes = dst_raster->RAS_LINEBYTES >> 3;	\
	    cg2_setropmode(cg,PWWWRD);					\
	    rop = (Unsgn16) attrs->rop;					\
	    if (attrs->fill_style == CTX_FILL_STIPPLED)			\
	      {								\
		cg->ppmask.reg = ~cg2rs.fgnd_color;			\
		cg2_setfunction(cg,CG2_ALLROP, (rop << 2 | 2));		\
		cg->ppmask.reg = cg2rs.fgnd_color;			\
		cg2_setfunction(cg,CG2_ALLROP, ((rop & ~3) | 2));	\
	      }								\
	    else							\
	      {								\
		rop0 = rop & 3;						\
		rop1 = rop >> 2;					\
		cg->ppmask.reg = (attrs->plane_enable & 255);		\
		cg2_setfunction(cg,CG2_ALLROP, (rop0 << 2 | rop0));	\
		cg->ppmask.reg = ~cg2rs.fgnd_color & cg2rs.bknd_color;	\
		cg2_setfunction(cg,CG2_ALLROP, ((rop0 << 2) | rop1));	\
		cg->ppmask.reg = cg2rs.fgnd_color & ~cg2rs.bknd_color;	\
		cg2_setfunction(cg,CG2_ALLROP, (rop));			\
		cg->ppmask.reg = cg2rs.fgnd_color & cg2rs.bknd_color;	\
		cg2_setfunction(cg,CG2_ALLROP, ((rop1 << 2) | rop1));	\
	      }								\
	    cg->ppmask.reg = (attrs->plane_enable & 255);		\
	    allrop->mrc_pattern = 0;					\
	    allrop->mrc_mask1 = allrop->mrc_mask2 =			\
	    allrop->mrc_width = allrop->mrc_opcount = 0;		\
	  }								\
	else	/* fill_raster->ras_depth_index == RAS_DEPTH_8 */	\
	  {								\
	    if (attrs->fill_style == CTX_FILL_OPAQUE_STIPPLED)		\
		 cg2_fill_ras_func = (CLASS_OPER ) &sh_cg2_OSRS_88pg;	\
	    else cg2_fill_ras_func = (CLASS_OPER ) &sh_cg2_TXRS_88pg;	\
	  }


#define	Fill_Raster							\
	Fill_Rectangle (dst_raster,					\
			cg2rs.fgnd_color,				\
			cg2rs.dst_lft_adr,				\
			cg2rs.dst_rht_adr,				\
			(y_max - dst_left.y),				\
			0,0);

#define	Fill_Special_Raster						\
	Fill_Special_Rectangle (dst_raster,				\
			cg2rs.fgnd_color,				\
			cg2rs.dst_lft_adr,				\
			cg2rs.dst_rht_adr);

#define	Tex_Raster							\
	(*cg2_fill_ras_func)(&cg2rs);



#define	Setup_Mem_Masks_Shape_C						\
        cg2rs.dst_lft_skew = 7 - ((dst_left.x - dst_base_x) & 0x07);	\
        cg2rs.dst_lft_mask = 0x01 << cg2rs.dst_lft_skew;		\
        cg2rs.dst_rht_skew = 7 - ((dst_right.x - dst_base_x) & 0x07);	\
        cg2rs.dst_rht_mask = 0x01 << cg2rs.dst_rht_skew;


#define	Setup_Fill_Masks_C						\
	cg2rs.fill_lft_skew = 7 - (fill_base_x & 0x07);			\
	cg2rs.fill_lft_mask = 0x01 << cg2rs.fill_lft_skew;		\
	cg2rs.fill_strt_skew = 7 - (fill_strt.x & 0x07);		\
        cg2rs.fill_strt_mask = 0x01 << cg2rs.fill_strt_skew;

#define	Setup_Fill_Masks_I						\
	cg2rs.fill_lft_mask = (Unsgn32) 0x80000000 >> (fill_base_x & 0x07);\
        cg2rs.fill_strt_mask = (Unsgn32) 0x80000000 >> (fill_strt.x & 0x07);


#define	Setup_Solid_Raster_Shape_Y					\
	if (++cg2rs.dst_frst_y == dst_left.y)				\
	    cg2rs.dst_y_adr = (Unsgn8 *)((Unsgn32) cg2rs.dst_y_adr	\
			+  cg2rs.dst_linebytes);			\
	else								\
	{								\
	    cg2rs.dst_frst_y = dst_left.y;				\
	    cg2rs.dst_y_adr = (Unsgn8 *)((Unsgn32)(cg)			\
			+ (Unsgn32) ((Unsgn16) (dst_left.y - dst_base_y)\
			* (Unsgn16) cg2rs.dst_linebytes));		\
	}								\
	cg2rs.dst_last_y = y_max;


#define	Setup_Solid_Raster_Shape_8					\
	cg2rs.dst_lft_adr = (Unsgn8 *)((Unsgn32)cg2rs.dst_y_adr		\
			+ (dst_left.x - dst_base_x));			\
	cg2rs.dst_rht_adr = (Unsgn8 *)((Unsgn32)cg2rs.dst_y_adr		\
			+ (dst_right.x - dst_base_x));			\
	cg2rs.dst_width = dst_right.x - dst_left.x + 1;


#define	Setup_Fill_Raster_Shape_Y					\
	Setup_Solid_Raster_Shape_Y;					\
	if (++cg2rs.fill_prev_y == fill_strt.y)				\
	{								\
	    cg2rs.fill_strt_y_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr\
			+  cg2rs.fill_linebytes);			\
	}								\
	else								\
	{								\
	    cg2rs.fill_prev_y = fill_strt.y;				\
	    if ((isopt) && (repl_data > repl_start))			\
	        cg2rs.fill_strt_y_adr = (Unsgn8 *)repl_start;		\
	    else cg2rs.fill_strt_y_adr = (Unsgn8 *) fill_raster->RAS_DATA;\
	    cg2rs.fill_strt_y_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr\
			+ (Unsgn32) ((Unsgn16) fill_strt.y		\
			* (Unsgn16) cg2rs.fill_linebytes));		\
	}								\
	cg2rs.fill_frst_y = fill.y;					\
	cg2rs.fill_base_adr = cg2rs.fill_base_y_adr;


#define	Setup_Fill_Raster_Shape_1_8					\
	cg2rs.dst_lft_adr = (Unsgn8 *)((Unsgn32) cg2rs.dst_y_adr	\
			+ ((dst_left.x - dst_base_x) >> 3));		\
	cg2rs.dst_rht_adr = (Unsgn8 *)((Unsgn32) cg2rs.dst_y_adr	\
			+ ((dst_right.x - dst_base_x) >> 3));		\
	Setup_Mem_Masks_Shape_C;					\
	cg2rs.dst_width = dst_right.x - dst_left.x + 1;			\
	cg2rs.fill_lft_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr	\
			+ (fill_base_x >> 3));				\
	cg2rs.fill_strt_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr\
			+ (fill_strt.x >> 3));				\
	cg2rs.fill_rht_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr	\
			+ ((fill_base_x + cg2rs.fill_width) >> 3));	\
	Setup_Fill_Masks_C;						\
	cg2rs.fill_base_x = fill_base_x;				\
	cg2rs.fill_strt_x = fill_strt.x;				\
	cg2rs.fill_strt_width = fill_width - fill.x;


#define	Setup_Fill_Raster_Shape_8_8					\
	cg2rs.dst_lft_adr = (Unsgn8 *)((Unsgn32) cg2rs.dst_y_adr	\
			+ dst_left.x - dst_base_x);			\
	cg2rs.dst_rht_adr = (Unsgn8 *)((Unsgn32) cg2rs.dst_y_adr	\
			+ dst_right.x - dst_base_x);			\
	cg2rs.fill_base_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_base_y_adr\
			+ fill_base_x);					\
	cg2rs.fill_lft_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr	\
			+ fill_base_x);					\
	cg2rs.fill_strt_adr = (Unsgn8 *)((Unsgn32) cg2rs.fill_strt_y_adr\
			+ fill_strt.x);					\
	cg2rs.fill_strt_x = fill.x;					\
	cg2rs.fill_strt_width = fill_width - fill.x;			\
	cg2rs.fill_plane_mask = fill_raster->RAS_PLANE_ENABLE;		\
	cg2rs.dst_width = dst_right.x - dst_left.x + 1;

		
#define	End_Solid_Raster						\
	cg->ppmask.reg = 255;						\
    }									\
    }

#define	End_Fill_Raster							\
    }									\
	End_Solid_Raster
