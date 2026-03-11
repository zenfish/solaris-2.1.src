#ident "@(#)ras_mac.h	23.7 91/07/07 SHAPES/CG6 SMI"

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
 *  Title:
 *
 *	ras_mac.h - LEGO Shapes Rendering Macros.
 *
 *  Prologue:
 *
 *    Begin_Shape_Macros(raster, pvtype)
 *	Initialize polygon macros private variables.
 *
 *    End_Shape_Macros(raster)
 *	Clean up after polygon macros.
 *
 *  Epilogue:
 *
 *	Note that the cg6 fbc has the raster base screen point posted
 *	in it during the lock raster call with its x,y components negated. 
 *	Hence the "ox, oy" raster base macro argument variables are not 
 *	subtracted during XY & Coord To Position conversion. Instead they 
 *	are automatically added during fbc address register loading.
 *
 ****/
#ifndef _SH_MAC_CG6_INT
#define	_SH_MAC_CG6_INT

/*
 * Warning: DO NOT place extra local braces {} around the Begin_..._Macros()
 * internal definitions. Doing so will localize their scope and
 * make them unavailable to the rendering macros that use them.
 */

#define Shape_Fill_Rect(x1, y1, x2, y2)                                 \
    do {                                                                \
        FBC_ST_RECT(fbc, (x1), (y1));                                	\
        FBC_ST_RECT(fbc, (x2), (y2));                                	\
        Fill_Rectangle();						\
    } while (0)

#define Shape_Fill_Quad(x1, y1, x2, y2, x3, y3, x4, y4)			\
    do {                                                                \
        FBC_ST_QUAD(fbc, (x1), (y1));                                	\
        FBC_ST_QUAD(fbc, (x2), (y2));                                	\
        FBC_ST_QUAD(fbc, (x3), (y3));                                	\
        FBC_ST_QUAD(fbc, (x4), (y4));                                	\
        Fill_Quad();							\
    } while (0)

#define	Shape_Fill_Nxt_Rect(x1, x2)					\
    do {								\
        FBC_ST_PT_X (fbc, (x1));                                     	\
        FBC_ST_TRI_X (fbc, (x2));                                    	\
	Fill_Nxt_Rectangle();						\
    } while (0)


#define Begin_Color_Shape_Macros(dstras)				\
	{								\
        FAST 	FBC_PTR	fbc = SCR_FBC(dstras->ras_screen);		\
        FAST 	Sgn32	fbc_stat = 0;                        		\
               	Unsgn32	fbc_err = 0;					\
        FBC_WAIT_WHILE_BUSY (fbc);                                	\
	FBC_ST_RASOFFX(fbc, 0 - dstras->ras_base.x);			\
	FBC_ST_RASOFFY(fbc, 0 - dstras->ras_base.y);			\
	FBC_DEFAULT_CLIP(fbc, dstras);

#define Begin_Area_Shape_Macros(dstras)					\
	{								\
        FAST 	FBC_PTR	fbc = SCR_FBC(dstras->ras_screen);		\
        FAST 	Sgn32	fbc_stat = 0;                        		\
               	Unsgn32	fbc_err = 0;					\
		Sgn32	old_lft_clip, old_rht_clip;			\
		Sgn32	old_top_clip, old_btm_clip;			\
        extern 	Unsgn32	fbc_fcol_rop [];               			\
        FBC_WAIT_WHILE_BUSY (fbc);                                	\
	FBC_ST_RASOFFX(fbc, 0 - dstras->ras_base.x);			\
	FBC_ST_RASOFFY(fbc, 0 - dstras->ras_base.y);			\
	old_lft_clip = FBC_RD(fbc, fbc_CLIPMINX);			\
	old_rht_clip = FBC_RD(fbc, fbc_CLIPMAXX);			\
	old_top_clip = FBC_RD(fbc, fbc_CLIPMINY);			\
	old_btm_clip = FBC_RD(fbc, fbc_CLIPMAXY);			\
	FBC_DEFAULT_CLIP(fbc, dstras)


#define Begin_Copy_Shape_Macros(srcras, dstras)				\
FAST	FBC_PTR fbc = SCR_FBC(dstras->ras_screen);			\
FAST	RASTER	sh_src_ras = srcras;					\
FAST	Unsgn8	*sh_src_data;						\
	Sgn32	fbc_stat = 0;                       			\
	Unsgn32	fbc_err = 0;						\
									\
        FBC_WAIT_WHILE_BUSY (fbc);                                	\
	FBC_ST_PLANE_MASK(fbc, (attrs)->plane_enable);



#define Begin_Fill_Shape_Macros(dst_raster, fill_raster)		\
    {									\
FAST 	FBC_PTR  fbc = SCR_FBC(dst_raster->ras_screen);			\
FAST 	Unsgn32	flb = fill_raster->RAS_LINEBYTES;			\
        Sgn32	fbc_stat = 0;                        			\
        Unsgn32	fbc_err = 0;						\
	Unsgn8	*fill_base_y_adr, *fill_strt_y_adr;			\
	Unsgn8	*fill_lft_adr, *fill_strt_adr;				\
	Sgn32	fpy = -32768;						\
	Unsgn32	*pat = &fbc->fbc_PATTERN0;				\
	Unsgn32	fw = fill_width;					\
	Unsgn32 fh = fill_height;					\
	Unsgn8	*od;							\
	Unsgn32	i, nd, td, isopt = 0;					\
	Sgn32	pax, pay;						\
extern 	Unsgn32	sh_fbc_blit_rop [];               			\
extern	Unsgn32	sh_fbc_18_copy_rop [];           			\
extern	Unsgn32 sh_fbc_18_stipple_rop[];				\
									\
        FBC_WAIT_WHILE_BUSY (fbc);                                	\
	FBC_ST_FCOLOR (fbc, (attrs)->col);				\
	FBC_ST_BCOLOR (fbc, (attrs)->bcol);				\
	FBC_DEFAULT_CLIP (fbc, dst_raster);				\
	FBC_ST_PLANE_MASK(fbc, (attrs)->plane_enable);			\
	if (fill_raster->ras_depth_index == RAS_DEPTH_1)		\
	    FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR1);			\
	else FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR8);			\
	FBC_SELECT_BUFFER(fbc, dst_raster);

#define Begin_Fill_Shape_Macros_Cont(dst_raster, fill_raster)		\
	if (fill_raster->ras_depth_index == RAS_DEPTH_1)		\
	  {								\
	    if (fw == 32)						\
	      {								\
		FBC_ST (fbc, fbc_AUTOINCX, 32);				\
	        FBC_ST (fbc, fbc_AUTOINCY, 0);				\
	      }								\
	    else							\
	      {								\
		FBC_ST (fbc, fbc_AUTOINCX, 0);				\
	        FBC_ST (fbc, fbc_AUTOINCY, 1);				\
	      }								\
	    if ((fh == 2) || (fh == 4) 					\
		|| (fh == 8) || (fh == 16))				\
	      {								\
		od = (Unsgn8 *) fill_raster->RAS_DATA;			\
		switch (fw)						\
		  {							\
		    case 2:						\
			isopt = ~0;					\
			for (i = 0; i < fh; i += 2)			\
			  {						\
			    nd = *od;					\
			    od = (Unsgn8 *)(Unsgn32) od + flb;		\
			    nd &= 0xC0;					\
			    nd |= (nd >> 2);				\
			    nd |= (nd >> 4);				\
			    nd |= (nd << 8);				\
			    td = *od;					\
			    od = (Unsgn8 *)(Unsgn32) od + flb;		\
			    td &= 0xC0;					\
			    td |= (td >> 2);				\
			    td |= (td >> 4);				\
			    td |= (td << 8);				\
			    *pat++ = (nd << 16) | td;			\
			  }						\
		    break;						\
									\
		    case 4:						\
			isopt = ~0;					\
			for (i = 0; i < fh; i += 2)			\
			  {						\
			    nd = *od;					\
			    od = (Unsgn8 *)(Unsgn32) od	+ flb;		\
			    nd &= 0xF0;					\
			    nd |= (nd >> 4);				\
			    nd |= (nd << 8);				\
			    td = *od;					\
			    od = (Unsgn8 *)(Unsgn32) od	+ flb;		\
			    td &= 0xF0;					\
			    td |= (td >> 4);				\
			    td |= (td << 8);				\
			    *pat++ = (nd << 16) | td;			\
			  }						\
		    break;						\
									\
		    case 8:						\
			isopt = ~0;					\
			for (i = 0; i < fh; i += 2)			\
			  {						\
			    nd = *od;					\
			    od = (Unsgn8 *)(Unsgn32) od	+ flb;		\
			    nd |= (nd << 8);				\
			    td = *od;					\
			    od = (Unsgn8 *)(Unsgn32) od	+ flb;		\
			    td |= (td << 8);				\
			    *pat++ = (nd << 16) | td;			\
			  }						\
		    break;						\
									\
		    case 16:						\
			isopt = ~0;					\
			for (i = 0; i < fh; i += 2)			\
			  {						\
			    nd = *(Unsgn16 *)od << 16;			\
			    od = (Unsgn8 *)(Unsgn32) od	+ flb;		\
			    nd |= *(Unsgn16 *)od;			\
			    od = (Unsgn8 *)(Unsgn32) od	+ flb;		\
			    *pat++ = nd;				\
			  }						\
		    break;						\
									\
		    default:						\
		    break;						\
		  }							\
	      }								\
	    if ((attrs)->fill_style == CTX_FILL_STIPPLED)		\
		i = sh_fbc_18_stipple_rop [(Unsgn32) (attrs)->rop]	\
			| FBC_ROP_REG_OVERLAP;				\
	    else							\
		i = sh_fbc_18_copy_rop [(Unsgn32) (attrs)->rop]		\
			| FBC_ROP_REG_OVERLAP;				\
	    if (isopt)							\
	      {								\
		i |= FBC_INCLUDE_PAT;					\
		pax = fill_map.x - Get_Raster(dst_raster, RAS_XORG);	\
		if (pax <= 0)						\
		  {							\
		    pax = -pax % fw;					\
		    if (pax) pax = fw - pax;				\
		  }							\
		else pax = pax % fw;					\
		pay = fill_map.y - Get_Raster(dst_raster, RAS_YORG);	\
		if (pay <= 0)						\
		  {							\
		    pay = -pay % fh;					\
		    if (pay) pay = fh - pay;				\
		  }							\
		else pay = pay % fh;					\
		fbc->fbc_PATTALIGN = (pax << 16) | pay;			\
		switch (fh)						\
		  {							\
		    case 2:						\
		        *pat++ = fbc->fbc_PATTERN0;			\
		    case 4:						\
		        *pat++ = fbc->fbc_PATTERN0;			\
		        *pat++ = fbc->fbc_PATTERN1;			\
		    case 8:						\
		        *pat++ = fbc->fbc_PATTERN0;			\
		        *pat++ = fbc->fbc_PATTERN1;			\
		        *pat++ = fbc->fbc_PATTERN2;			\
		        *pat++ = fbc->fbc_PATTERN3;			\
	            default:						\
		    break;						\
		  }							\
	      }								\
	    FBC_ST_ROP (fbc, i);					\
	  }								\
	else								\
	  {								\
	    FBC_ST (fbc, fbc_AUTOINCX, 4);				\
	    FBC_ST (fbc, fbc_AUTOINCY, 0);				\
            FBC_ST_ROP (fbc, sh_fbc_blit_rop [				\
		(Unsgn32) (attrs)->rop] | FBC_ROP_REG_OVERLAP);		\
	  }								\
	fill_base_y_adr = (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA	\
				+ (Unsgn32) ((Unsgn16) fill_base_y	\
				* (Unsgn16) flb));


#define	Select_OStpl_Raster_Func(dst_raster,fill_raster)

#define	Select_Tex_Raster_Func(dst_raster,fill_raster)


#define	Setup_Fill_Raster_Shape_Y					\
	if (++fpy == fill_strt.y)					\
	  {								\
	    fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr	\
				+ flb);					\
	  }								\
	else								\
	  {								\
	    fpy = fill_strt.y;						\
	    fill_strt_y_adr = (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA\
				+ (Unsgn32) ((Unsgn16) fill_strt.y	\
				* (Unsgn16) flb));			\
	  }


#define	Setup_Fill_Raster_Shape_1_8					\
	fill_lft_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr		\
			+ (fill_base_x >> 3));				\
	fill_strt_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr		\
			+ (fill_strt.x >> 3));				\
	if (fw == 32)							\
	  {								\
	    Cg6_Tex_Raster_Opt_1_8;					\
	  }								\
	else								\
	  {								\
	    Cg6_Tex_Raster_1_8;						\
	  }


#define	Setup_Fill_Raster_Shape_8_8					\
	fill_lft_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr		\
			+ fill_base_x);					\
	fill_strt_adr = (Unsgn8 *) ((Unsgn32) fill_strt_y_adr		\
			+ fill_strt.x);					\
	Cg6_Tex_Raster_8_8;


#define	OStpl_Raster

#define	Tex_Raster




#define End_Color_Shape_Macros(dstras)					\
    	{								\
          FBC_WAIT_WHILE_BUSY (fbc);                                	\
	  FBC_ST_RASOFFX(fbc, 0);					\
	  FBC_ST_RASOFFY(fbc, 0);					\
          if (fbc_err)							\
	      Error_Internal (SH_CG6_FBC_EXCEPTION,			\
                  "\nCG6_COLOR_SHAPE: Unexpected fbc draw exception.");	\
    	}								\
    }

#define End_Area_Shape_Macros(dstras)					\
    	{								\
          FBC_WAIT_WHILE_BUSY (fbc);                                	\
	  FBC_ST_RASOFFX(fbc, 0);					\
	  FBC_ST_RASOFFY(fbc, 0);					\
	  FBC_ST(fbc, fbc_CLIPMINX, old_lft_clip);			\
	  FBC_ST(fbc, fbc_CLIPMAXX, old_rht_clip);			\
	  FBC_ST(fbc, fbc_CLIPMINY, old_top_clip);			\
	  FBC_ST(fbc, fbc_CLIPMAXY, old_btm_clip);			\
          if (fbc_err)							\
	      Error_Internal (SH_CG6_FBC_EXCEPTION,			\
                  "\nCG6_COLOR_SHAPE: Unexpected fbc draw exception.");	\
    	}								\
    }


#define End_Copy_Shape_Macros(dstras)					\
    {                                                                   \
        if (fbc_err)							\
	    Error_Internal (SH_CG6_FBC_EXCEPTION,           		\
                "\nCG6_COPY_SHAPE: Unexpected fbc blit/font exception.");\
	if (sh_src_ras->RAS_DEPTH == 1)					\
	    FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR8);			\
    }

#define End_Fill_Shape_Macros(dst_raster, fill_raster)			\
    	{       							\
        FBC_WAIT_WHILE_BUSY (fbc);                                	\
        if (fbc_err)							\
	    Error_Internal (SH_CG6_FBC_EXCEPTION,           		\
                "\nCG6_COPY_SHAPE: Unexpected fbc blit/font exception.");\
	if (fill_raster->RAS_DEPTH == 1)				\
	    FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR8);			\
    	}								\
    }


/*
 *	Copy, via fbc blit, region of cg6 raster to cg6 raster defined
 *	by the rectangle corners: (sulx,suly), (slrx,slry) and 
 *	(dulx,duly), (dlrx,dlry) where {s,d}{ul,lr}{x,y} reads
 *	Source/Destination Upper-Left/Lower-Right X/Y.
 */
#define	Shape_Copy_Rect_CG6_to_CG6(sulx,suly,slrx,slry,dulx,duly,dlrx,dlry)\
    do {								\
	FBC_ST (fbc, fbc_X0, (sulx) - sh_sbx);				\
	FBC_ST (fbc, fbc_Y0, (suly) - sh_sby);				\
	FBC_ST (fbc, fbc_X1, (slrx) - sh_sbx);				\
	FBC_ST (fbc, fbc_Y1, ((slry) - 1) - sh_sby);			\
	FBC_ST (fbc, fbc_X2, (dulx) - sh_dbx);				\
	FBC_ST (fbc, fbc_Y2, (duly) - sh_dby);				\
	FBC_ST (fbc, fbc_X3, (dlrx) - sh_dbx);				\
	FBC_ST (fbc, fbc_Y3, ((dlry) - 1) - sh_dby);			\
	Copy_Rectangle_Fast ();						\
    } while (0)

/*
 *	Copy, via fbc font, region of 8 bit memory raster to cg6 raster 
 *	defined by the rectangle corners: (sulx,suly), (slrx,slry) and 
 *	(dulx,duly), (dlrx,dlry) where {s,d}{ul,lr}{x,y} reads
 *	Source/Destination Upper-Left/Lower-Right X/Y.
 */
#define	Shape_Copy_Rect_8_to_8(sulx,suly,slrx,slry,dulx,duly,dlrx,dlry)	\
    do {								\
	sh_src_data = (Unsgn8 *) ((Unsgn32)src_y_adr			\
			+ (Unsgn32)((sulx) - sh_sbx));              	\
 									\
	Copy_Rectangle88 (((sulx) - sh_sbx), ((slrx) - sh_sbx), 	\
			  ((dulx) - sh_dbx), ((duly) - sh_dby),		\
			  ((dlrx) - sh_dbx), ((dlry) - sh_dby));	\
									\
    } while (0)

/*
 *	Copy, via fbc font in color1 mode, a region of a 1 bit memory 
 *	raster to cg6 screen raster defined by the rectangle corners: 
 *	(sulx,suly), (slrx,slry) and (dulx,duly), (dlrx,dlry) Where 
 *	{s,d}{ul,lr}{x,y} reads Source/Destination 
 *	Upper-Left/Lower-Right X/Y.
 */
#define	Shape_Copy_Rect_1_to_8(sulx,suly,slrx,slry,dulx,duly,dlrx,dlry)	\
    do {								\
	sh_src_data = (Unsgn8 *) ((Unsgn32)src_y_adr			\
			+ (Unsgn32)(((sulx) - sh_sbx) >> 3));      	\
 									\
	Copy_Rectangle18 (((sulx) - sh_sbx), ((slrx) - sh_sbx), 	\
			  ((dulx) - sh_dbx), ((duly) - sh_dby), 	\
			  ((dlrx) - sh_dbx), ((dlry) - sh_dby));	\
									\
    } while (0)

#endif	_SH_MAC_CG6_INT
