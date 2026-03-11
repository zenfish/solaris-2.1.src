#ident "@(#)cg6Util.c	23.21 92/07/06 SHAPES/CG6 SMI"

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


/**********
 *
 *	CG6Util - CG6 Utility Routines
 *
 **********/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "sh_win_grab.h"
#include "di/sh_SCR.h"
#include "di/fb_render.h"
#include "lg_SCR.h"
#include "ras.h"
#include "rasRop.h"
#include "ctx.h"
#include "lg_trans.h"	/* for XFORM_xxx in exception handler */
#include "sh_scr_dev.h"
#include "di/fb_ctx.h"


/****
 *
 * sh_lg_tec_ex_abs(ctx, pathcur, generic_pipe)
 * Process TEC exception on absolute coordinate by finishing the path
 * using a generic (software) pipeline.
 *
 ****/
void
sh_lg_tec_ex_abs(ctx, pathcur, generic_pipe)
FAST	CONTEXT		ctx;
FAST	PATH_POINT	*pathcur;	/* -> relative path item */
	PATH_POINT	*(*generic_pipe)(); /* generic pipeline to call */
{
FAST	FBC_PTR		tec = SCR_FBC(ctx->CTX_RASTER->ras_screen);
#ifdef	DEBUG
	sh_lg_fbc_exc(tec);
#endif
	CLEAR_EXCEPTION(tec);
	LEGO_AUTOLOAD_DIS(tec);
}

/****
 *
 * sh_lg_tec_ex_rel(pathstart, pathcur, generic_pipe)
 * Process TEC exception on relative coordinate by calculating it's
 * absolute position and finishing the path using a generic (software)
 * pipeline.
 *
 * 1. Call sh_path_abs to get the absolute position
 *    of the point previous to the current overflowed point. 
 * 2. Transform that point through the RTM
 * 3. Call the generic floating pipeline
 *
 * The XFORM_XXX below should never generate an exception because
 * this has gone through the RTM sucessfully before.
 *
 ****/
void
sh_lg_tec_ex_rel(ctx, pathstart, pathcur, generic_pipe)
	CONTEXT		ctx;
	PATH_POINT	*pathstart;	/* -> first path item */
FAST	PATH_POINT	*pathcur;	/* -> relative path item */
	PATH_POINT	*(*generic_pipe)(); /* generic pipeline to call */
{
FAST	SCREEN  scr = ctx->CTX_RASTER->ras_screen;
FAST	FBC_PTR tec = SCR_FBC(scr); 
FAST	TRANSFORM rtm;
	PATH_POINT pos;
FAST	Unsgn32 *tx = SCR_trans_x(scr);
FAST	Unsgn32 *ty = SCR_trans_y(scr);

#ifdef	DEBUG
	sh_lg_fbc_exc(tec);
#endif
	CLEAR_EXCEPTION(tec);
	LEGO_AUTOLOAD_DIS(tec);
	if (sh_path_abs(pathstart, pathcur - 1, &pos))
	  {
	   if (pos.f.t | PT_FLT2D)
	     { XFORM_ABS_F2D(&pos, &FB_pen, tec, out, tx, ty); }
	   else
	     { XFORM_ABS_B2D(&pos, &FB_pen, tec, out, tx, ty); }
	   FB_pen.x += FB_xorg;
	   FB_pen.y += FB_yorg;
	  }
	else
	  {
	   FB_pen.x = FB_xorg;
	   FB_pen.y = FB_yorg;
	  }

out:	return;
}

#ifdef	DEBUG
/****
 *
 * tec_exc()
 * Print TEC clip check exception register.
 *
 ****/
static	Sgn8	*clipstr[] = {
	"TEC_EXCEPTION",	/* 31 */
	"HIDDEN",		/* 30 */
	"INTERSECT",		/* 29 */
	"VISIBLE",		/* 28 */
	"",			/* 27 */
	"",			/* 26 */
	"",			/* 25 */
	"CLIP_ENABLE",		/* 24 */
	"ACC_Z_BACKSIDE",	/* 23 */
	"ACC_Z_LT_FRONT",	/* 22 */
	"ACC_Z_INSIDE",		/* 21 */
	"ACC_Z_GT_BACK",	/* 20 */
	"Z_LT_FRONT",		/* 19 */
	"Z_GT_BACK",		/* 18 */
	"CLIP_FRONT",		/* 17 */
	"CLIP_BACK",		/* 16 */
	"ACC_Y_BACKSIDE",	/* 15 */
	"ACC_Y_LT_BOTTOM",	/* 14 */
	"ACC_Y_INSIDE",		/* 13 */
	"ACC_Y_GT_TOP",		/* 12 */
	"Y_LT_BOTTOM",		/* 11 */
	"Y_GT_TOP",		/* 10 */
	"CLIP_BOTTOM",		/* 9 */
	"CLIP_TOP",		/* 8 */
	"ACC_X_BACKSIDE",	/* 7 */
	"ACC_X_LT_LEFT",	/* 6 */
	"ACC_X_INSIDE",		/* 5 */
	"ACC_X_GT_RIGHT",	/* 4 */
	"X_LT_LEFT",		/* 3 */
	"X_GT_RIGHT",		/* 2 */
	"CLIP_LEFT",		/* 1 */
	"CLIP_RIGHT", };	/* 0 */

sh_lg_tec_clip(tec)
FBC_PTR tec;
{
FAST	Sgn32	ex = TEC_RD(tec, tec_CLIPCHKFMT);
FAST	Sgn8	i = 0;

	printf("tec_CLIPCHKFMT = 0x%X\n", ex);
	do
	  {
	   if (ex < 0) printf("%s ", clipstr[i]);
	   ex <<= 1;
	  }
	while (++i < 32);
	printf("\n");
}

/****
 *
 * sh_lg_fbc_exc(tec)
 * Print FBC status register.
 *
 ****/
static	Sgn8	*fbcstr[] = {
	"DRAW_EXCEPTION",	/* 31 */
	"TEC_EXCEPTION",	/* 30 */
	"FULL",			/* 29 */
	"BUSY",			/* 28 */
	"",			/* 27 */
	"",			/* 26 */
	"unsupported",		/* 25 */
	"HRMONO",		/* 24 */
	"",			/* 23 */
	"",			/* 22 */
	"ACC_OVERFLOW",		/* 21 */
	"ACC_PICK",		/* 20 */
	"",			/* 19 */
	"TEC_HIDDEN",		/* 18 */
	"TEC_INTERSECT",	/* 17 */
	"TEC_VISIBLE",		/* 16 */
	"BLIT_HARDWARE",	/* 15 */
	"BLIT_SOFTWARE",	/* 14 */
	"BLIT_SRC_HID",		/* 13 */
	"BLIT_SRC_INT",		/* 11 */
	"BLIT_SRC_VIS",		/* 11 */
	"BLIT_DST_HID",		/* 10 */
	"BLIT_DST_INT",		/* 9 */
	"BLIT_DST_VIS",		/* 8 */
	"",			/* 7 */
	"",			/* 6 */
	"",			/* 5 */
	"DRAW_HARDWARE",	/* 4 */
	"DRAW_SOFTWARE",	/* 3 */
	"DRAW_STATUS",		/* 2 */
	"DRAW_INTERSECT",	/* 1 */
	"DRAW_VISIBLE", };	/* 0 */

sh_lg_fbc_exc(tec)
FBC_PTR tec;
{


FAST	Sgn32	ex = FBC_RD(tec, fbc_STATUS);
FAST	Sgn8	i = 0;

	printf("fbc_STATUS = 0x%X\n", ex);
	do
	  {
	   if (ex < 0) printf("%s ", fbcstr[i]);
	   ex <<= 1;
	  }
	while (++i < 32);
	printf("\n");
}

void
print_tec(tec)
FAST	FBC_PTR tec;
{
FAST	int	i;
	union	{
	  int	i;
	  float	f;
	} tmp;

	printf("\ntec_MV_FORMAT = 0x%X\ttec_CLIPCHKFMT = 0x%X",
		tec->tec_MV_FORMAT, tec->tec_CLIPCHKFMT);
	printf("\ntec_VDC_FORMAT = 0x%X",tec->tec_VDC_FORMAT);
	printf("\ntec_COMMAND1 = 0x%X\ttec_COMMAND2 = 0x%X",
		tec->tec_COMMAND1, tec->tec_COMMAND2);
	printf("\ntec_COMMAND3 = 0x%X\ttec_COMMAND4 = 0x%X",
		tec->tec_COMMAND3, tec->tec_COMMAND4);
	printf("\ntec_DATA");
	for (i = 0; i < 64; i++)
	  {
	    tmp.i = tec->tec_DATA[i];
	    printf("\n[%d] [0x%x]\t0x%X\t%f",
		i, i, tmp.i, tmp.f);
	  }
	printf("\n");
}

void
print_tec_fmt(tec)
FAST	FBC_PTR tec;
{
FAST	int	i;
	union	{
	  int	i;
	  float	f;
	} tmp;

	i = tec->tec_MV_FORMAT;
	printf("\ntec_MV_FORMAT = 0x%X", i);
	printf("\nDIVIDE %d\tAUTOLOAD %d\tPtSz %d\ti %d\tj %d\tMVoff %d",
		i >> 15,
		(i >> 14) & 1,
		(i >> 12) & 3,
		((i >> 10) & 1) + 3,
		((i >> 8)  & 3) + 1,
		i & 0x3f );
	printf("\ntec_CLIPCHKFMT = 0x%X",
		tec->tec_CLIPCHKFMT);
	printf("\ntec_VDC_FORMAT = 0x%X",tec->tec_VDC_FORMAT);
	printf("\ntec_COMMAND1 = 0x%X\ttec_COMMAND2 = 0x%X",
		tec->tec_COMMAND1, tec->tec_COMMAND2);
	printf("\ntec_COMMAND3 = 0x%X\ttec_COMMAND4 = 0x%X",
		tec->tec_COMMAND3, tec->tec_COMMAND4);

	/* First print MV matrix */
	printf("\nMV matrix");
	for (i = LEGO_XREND_LOC; i < (LEGO_XREND_LOC+16); i++)
	  {
	    if (!((i-LEGO_XREND_LOC) % 4)) printf("\n");
	    tmp.i = tec->tec_DATA[i];
	    printf("\n[%d] [0x%x]\t0x%X\t%f",
		i, i, tmp.i, tmp.f);
	  }

	printf("\n");
	/* Next print VDC matrix */
	printf("\nVDC matrix");
	for (i = LEGO_VDC_LOC; i < (LEGO_VDC_LOC+6); i++)
	  {
	    if (!((i-LEGO_VDC_LOC) % 2)) printf("\n");
	    tmp.i = tec->tec_DATA[i];
	    printf("\n[%d] [0x%x]\t0x%X\t%f",
		i, i, tmp.i, tmp.f);
	  }
	printf("\n");

	/* print input value */
	printf("\nInput value");
	for (i = 0; i < (0+4); i++)
	  {
	    tmp.i = tec->tec_DATA[i];
	    printf("\n[%d] [0x%x]\t0x%X\t%f",
		i, i, tmp.i, tmp.f);
	  }
	printf("\n");

	/* Next print MV transform result */
	printf("\nMV matrix result");
	for (i = LEGO_MV_RD_LOC; i < (LEGO_MV_RD_LOC+4); i++)
	  {
	    tmp.i = tec->tec_DATA[i];
	    printf("\n[%d] [0x%x]\t0x%X\t%f",
		i, i, tmp.i, tmp.f);
	  }
	printf("\n");

	/* Next print MV&VDC transform result */
	printf("\nMV&VDC matrix result");
	for (i = LEGO_MV_V_RD_LOC; i < (LEGO_MV_V_RD_LOC+4); i++)
	  {
	    tmp.i = tec->tec_DATA[i];
	    printf("\n[%d] [0x%x]\t0x%X\t%f",
		i, i, tmp.i, tmp.f);
	  }
	printf("\n");
}

void
print_fbc_status(fbc)
FAST	FBC_PTR fbc;
{

	printf(
	"\nfbc_STATUS = 0x%X\tfbc_DRAWSTATUS = 0x%X\tfbc_BLITSTATUS = 0x%X",
		fbc->fbc_STATUS, fbc->fbc_DRAWSTATUS, fbc->fbc_BLITSTATUS);
	printf("\n");

}

void
print_fbc(fbc)
FAST	FBC_PTR fbc;
{

	printf("\nfbc_MISC = 0x%X\tfbc_CLIPCHECK = 0x%X",
		fbc->fbc_MISC, fbc->fbc_CLIPCHECK);
	printf("\nfbc_X0 = 0x%X\tfbc_Y0 = 0x%X",
		fbc->fbc_X0, fbc->fbc_Y0);
	printf("\nfbc_X1 = 0x%X\tfbc_Y1 = 0x%X",
		fbc->fbc_X1, fbc->fbc_Y1);
	printf("\nfbc_X2 = 0x%X\tfbc_Y2 = 0x%X",
		fbc->fbc_X2, fbc->fbc_Y2);
	printf("\nfbc_X3 = 0x%X\tfbc_Y3 = 0x%X",
		fbc->fbc_X3, fbc->fbc_Y3);
	printf("\nfbc_RASTEROFFX = 0x%X\tfbc_RASTEROFFY = 0x%X",
		fbc->fbc_RASTEROFFX, fbc->fbc_RASTEROFFY);
	printf("\nfbc_AUTOINCX = 0x%X\tfbc_AUTOINCY = 0x%X",
		fbc->fbc_AUTOINCX, fbc->fbc_AUTOINCY);
	printf("\nfbc_CLIPMINX = 0x%X\tfbc_CLIPMINY = 0x%X",
		fbc->fbc_CLIPMINX, fbc->fbc_CLIPMINY);
	printf("\nfbc_CLIPMAXX = 0x%X\tfbc_CLIPMAXY = 0x%X",
		fbc->fbc_CLIPMAXX, fbc->fbc_CLIPMAXY);
	printf("\nfbc_FCOLOR = 0x%X\tfbc_BCOLOR = 0x%X",
		fbc->fbc_FCOLOR, fbc->fbc_BCOLOR);
	printf("\nfbc_RASTEROP = 0x%X\tfbc_PLANEMASK = 0x%X",
		fbc->fbc_RASTEROP, fbc->fbc_PLANEMASK);
	printf("\nfbc_PIXELMASK = 0x%X\tfbc_PATTALIGN = 0x%X",
		fbc->fbc_PIXELMASK, fbc->fbc_PATTALIGN);
	printf("\nfbc_PATTERN0 = 0x%X\tfbc_PATTERN1 = 0x%X",
		fbc->fbc_PATTERN0, fbc->fbc_PATTERN1);
	printf("\nfbc_PATTERN2 = 0x%X\tfbc_PATTERN3 = 0x%X",
		fbc->fbc_PATTERN2, fbc->fbc_PATTERN3);
	printf("\nfbc_PATTERN4 = 0x%X\tfbc_PATTERN5 = 0x%X",
		fbc->fbc_PATTERN4, fbc->fbc_PATTERN5);
	printf("\nfbc_PATTERN6 = 0x%X\tfbc_PATTERN7 = 0x%X",
		fbc->fbc_PATTERN6, fbc->fbc_PATTERN7);
	printf("\nfbc_IPOINTABSX = 0x%X\tfbc_IPOINTABSY = 0x%X",
		fbc->fbc_IPOINTABSX, fbc->fbc_IPOINTABSY);
	printf("\nfbc_IPOINTRELX = 0x%X\tfbc_IPOINTRELY = 0x%X",
		fbc->fbc_IPOINTRELX, fbc->fbc_IPOINTRELY);
	printf("\nfbc_ILINEABSX = 0x%X\tfbc_ILINEABSY = 0x%X",
		fbc->fbc_ILINEABSX, fbc->fbc_ILINEABSY);
	printf("\nfbc_ILINERELX = 0x%X\tfbc_ILINERELY = 0x%X",
		fbc->fbc_ILINERELX, fbc->fbc_ILINERELY);
	printf("\nfbc_ITRIABSX = 0x%X\tfbc_ITRIABSY = 0x%X",
		fbc->fbc_ITRIABSX, fbc->fbc_ITRIABSY);
	printf("\nfbc_ITRIRELX = 0x%X\tfbc_ITRIRELY = 0x%X",
		fbc->fbc_ITRIRELX, fbc->fbc_ITRIRELY);
	printf("\nfbc_IQUADABSX = 0x%X\tfbc_IQUADABSY = 0x%X",
		fbc->fbc_IQUADABSX, fbc->fbc_IQUADABSY);
	printf("\nfbc_IQUADRELX = 0x%X\tfbc_IQUADRELY = 0x%X",
		fbc->fbc_IQUADRELX, fbc->fbc_IQUADRELY);
	printf("\nfbc_IRECTABSX = 0x%X\tfbc_IRECTABSY = 0x%X",
		fbc->fbc_IRECTABSX, fbc->fbc_IRECTABSY);
	printf("\nfbc_IRECTRELX = 0x%X\tfbc_IRECTRELY = 0x%X",
		fbc->fbc_IRECTRELX, fbc->fbc_IRECTRELY);
	printf("\n");
}


#endif	/* DEBUG */


/****
 *
 * sh_lg_fill_install(ctx, fill_style)
 * Install new fill raster into cg6 pattern register.  Assumes that
 * immediate mode macros are being used and that only the rop, fill
 * style, and pattern register need set.
 *
 *
 *	returns 0 if test fails else non-zero
 *
 ****/

void
sh_lg_fill_install(ctx, fill_style, rop)
	CONTEXT	ctx;		/* current context */
	Unsgn32	fill_style;	/* new fill style */
	Unsgn32	rop;
  {
extern	Unsgn32	sh_fbc_fcol_rop[];
extern	Sgn32	sh_imm_status;
FAST	Unsgn32	save_status = sh_imm_status;
FAST	FBC_PTR fbc = SCR_FBC(ctx->CTX_RASTER->ras_screen);

	Set_Context(ctx, CTX_FILL_STYLE, fill_style);
	Set_Context(ctx, CTX_ROP, rop);
	if (fill_style == CTX_FILL_TEXTURED) 
	  {
  		/* no immediate mode support for texturing */
	    if (save_status == USE_TEC) sh_imm_status = USE_PATH;
	    return;
	  }
	FB_rop = rop;
	FBC_WAIT_WHILE_BUSY(fbc);
	if (ctx->CTX_SHADE == CTX_SHADE_OFF)
	  {
	    FBC_ST_ROP(fbc, FBC_ROP_REG_OVERLAP |
		sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	  }
	else
	  {
	    FBC_ST_ROP(fbc, FBC_ROP_REG_NO_OVERLAP |
		sh_fbc_fcol_rop[(Unsgn32) ctx->CTX_ROP]);
	  }
	if (FB_fill_style = fill_style) /* stippled or opaque stippled */
	  {
	   if (sh_lg_fill_chk(ctx->CTX_RASTER, FB_attrs, 1))
	      sh_imm_status = save_status; 
	  }
	else sh_imm_status = save_status;
  }


/****
 *
 * sh_lg_fill_chk(ras, attrs, type)
 * Check if fill raster can fit into LEGO pattern register, if so then
 * load pattern register.
 *
 * type is primitive type, 0 = vectors, 1 = areas.
 *
 *	returns 0 if test fails else non-zero
 *
 ****/

int
sh_lg_fill_chk(dst_raster, attrs, type)
	RASTER	dst_raster;	/* Destination raster */
	FBATTR	*attrs;		/* rendering attributes */
	int	type;		/* pipe type */
  {
	RASTER		fill_raster = attrs->fill_raster;
	POINT_B2D 	*fill_origin = (POINT_B2D *) (&attrs->fill_origin);
	POINT_B2D 	fill_map;
	Sgn32		fill_height, fill_width, pax, pay;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		fill_base_x = 0;
	Sgn32		fill_base_y = 0;
	Sgn32		min_x, max_x, min_y, max_y;
FAST 	FBC_PTR fbc = SCR_FBC(dst_raster->ras_screen);
FAST 	Unsgn32	fill_linebytes;
FAST	Unsgn32	*pat = &fbc->fbc_PATTERN0;
FAST	Unsgn8	*od;
	Unsgn32	i, nd, td, isopt = 0;
extern 	Unsgn32	sh_fbc_blit_rop [];
extern	Unsgn32	sh_fbc_18_copy_rop [];
extern	Unsgn32 sh_fbc_18_stipple_rop[];


	if (fill_raster)
	  {
	    fill_base_x = fill_raster->RAS_ORG.x - fill_raster->ras_base.x;
	    fill_base_y = fill_raster->RAS_ORG.y - fill_raster->ras_base.y;
	    fill_linebytes = fill_raster->RAS_LINEBYTES;
	  }
	else
	  {
            Fatal_Internal(SH_CG2_TEXS_NULL_FILL_RAS,
			"\nTEXTURE_SHAPE: Context CTX_FILL_RASTER is NULL.");
	    SCR_fast_fill(dst_raster->ras_screen) = 0;
	    if (sh_imm_status > 0) sh_imm_status = USE_PATH;
            return(0);
          }

	fill_width = Get_Raster(fill_raster, RAS_WIDTH);
	fill_height = Get_Raster(fill_raster, RAS_HEIGHT);
	
	if ((fill_width <= 0) || (fill_height <= 0))
	  {
	    Fatal_Internal(SH_CG2_TEXS_RAS_UNUSABLE,
	    "\nTEXTURE_SHAPE: No readable portion of CTX_FILL_RASTER exists.");
	    SCR_fast_fill(dst_raster->ras_screen) = 0;
	    if (sh_imm_status > 0) sh_imm_status = USE_PATH;
	    return(0);
	  }
	else if ((fill_width > 16) || (fill_height > 16))
	  {
	    SCR_fast_fill(dst_raster->ras_screen) = 0;
	    if (sh_imm_status > 0) sh_imm_status = USE_PATH;
	    return(0);
	  }

	/* determine true base offset of fill raster and */
	/* clip if necessary to only use existing raster image */
	if (fill_raster->ras_type_index & RAS_SCR)
	  {
	    min_x = Get_Raster(fill_raster, RAS_XORG);
	    min_y = Get_Raster(fill_raster, RAS_YORG);
	    max_x = Get_Screen(fill_raster->ras_screen, SCR_WIDTH) - 1;
	    max_y =
		Get_Screen(fill_raster->ras_screen, SCR_ACCESSABLE_HEIGHT) - 1;
	    if (min_x > 0) fill_base_x = min_x;
	    if (min_y > 0) fill_base_y = min_y;
	    if (fill_base_x + fill_width > max_x)
		fill_width = max_x - fill_base_x;
	    if (fill_base_y + fill_height > max_y)
		fill_height = max_y - fill_base_y;
	  }

        FBC_WAIT_WHILE_BUSY (fbc);

	if (fill_raster->ras_depth_index == RAS_DEPTH_8)
	  {
	    if ((fill_width & (fill_width - 1)) ||
		(fill_height & (fill_height - 1)))
	      {
		SCR_fast_fill(dst_raster->ras_screen) = 0;
		if (sh_imm_status > 0) sh_imm_status = USE_PATH;
		return(0);
	      } else {
		Unsgn16 pattern[16];
		Unsgn8 *fill_base_y_adr =
		    (Unsgn8 *) ((Unsgn32) fill_raster->RAS_DATA +
		    (Unsgn32) ((Unsgn16) fill_base_y *
		    (Unsgn16) fill_raster->RAS_LINEBYTES));
		Unsgn8 *fill_lft_adr =
		    (Unsgn8 *) ((Unsgn32) fill_base_y_adr + fill_base_x);
		Unsgn8 *fill_adr, fill_pxl;
		Unsgn16 pat_pxls, mask;
		Sgn32 x, y;
		Unsgn16 fcol = 0xFFFF, bcol = 0xFFFF;

		for (y = 0; y < fill_height; y++)
		  {
		    fill_adr = fill_lft_adr;
		    fill_lft_adr += fill_raster->RAS_LINEBYTES;
		    pat_pxls = 0;
		    mask = 0x8000;
		    for (x = 0; x < fill_width; x++)
		      {
			fill_pxl = *fill_adr++;
			if (fill_pxl == fcol)
			    pat_pxls |= mask;
			else if (fill_pxl != bcol)
			  {
			    if (fcol == 0xFFFF)
			      {
				fcol = fill_pxl;
				pat_pxls |= mask;
			      }	
			    else if (bcol == 0xFFFF)
			      {
				bcol = fill_pxl;
			      }
			    else
			      {
				SCR_fast_fill(dst_raster->ras_screen) = 0;
				if (sh_imm_status > 0)
				    sh_imm_status = USE_PATH;
				return(0);
			      }
			  }
			mask >>= 1;
		      }
		    for (i = fill_width; i < 16; i <<= 1)
			pat_pxls |= (pat_pxls >> i);
		    pattern[y] = pat_pxls;
		  }
		if (fill_height == 1)
		    pattern[1] = pattern[0];
		y = 0;
		for (i = 0; i < 8; i++)
		  {
		    td = (pattern[y] << 16) | pattern[y+1];
		    *pat++ = td; 
		    y = (y + 2) & (fill_height - 1); 
		  }
		(attrs)->col = fcol;
		(attrs)->bcol = bcol;
		isopt = ~0;
	      }
	  }
	else 
	  {
	    if ((fill_height == 2) || (fill_height == 4)
		|| (fill_height == 8) || (fill_height == 16))
	      {
		od = (Unsgn8 *) fill_raster->RAS_DATA;
		switch (fill_width)
		  {
		    case 2:
			isopt = ~0;
			for (i = 0; i < fill_height; i += 2)
			  {
			    nd = *od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    nd &= 0xC0;
			    nd |= (nd >> 2);
			    nd |= (nd >> 4);
			    nd |= (nd << 8);
			    td = *od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    td &= 0xC0;
			    td |= (td >> 2);
			    td |= (td >> 4);
			    td |= (td << 8);
			    *pat++ = (nd << 16) | td;
			  }
		    break;

		    case 4:
			isopt = ~0;
			for (i = 0; i < fill_height; i += 2)
			  {
			    nd = *od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    nd &= 0xF0;
			    nd |= (nd >> 4);
			    nd |= (nd << 8);
			    td = *od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    td &= 0xF0;
			    td |= (td >> 4);
			    td |= (td << 8);
			    *pat++ = (nd << 16) | td;
			  }
		    break;

		    case 8:
			isopt = ~0;
			for (i = 0; i < fill_height; i += 2)
			  {
			    nd = *od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    nd |= (nd << 8);
			    td = *od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    td |= (td << 8);
			    *pat++ = (nd << 16) | td;
			  }
		    break;

		    case 16:
			isopt = ~0;
			for (i = 0; i < fill_height; i += 2)
			  {
			    nd = *(Unsgn16 *)od << 16;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    nd |= *(Unsgn16 *)od;
			    od = (Unsgn8 *)(Unsgn32) od + fill_linebytes;
			    *pat++ = nd;
			  }
		    break;

		    default:
		    break;
		  }
	      }

	    if (!isopt)
	      {
		SCR_fast_fill(dst_raster->ras_screen) = 0;
		if (sh_imm_status > 0) sh_imm_status = USE_PATH;
		return (0);
	      }

	    switch (fill_height)
	      {
		case 2:
		    *pat++ = fbc->fbc_PATTERN0;
		case 4:
		    *pat++ = fbc->fbc_PATTERN0;
		    *pat++ = fbc->fbc_PATTERN1;
		case 8:
		    *pat++ = fbc->fbc_PATTERN0;
		    *pat++ = fbc->fbc_PATTERN1;
		    *pat++ = fbc->fbc_PATTERN2;
		    *pat++ = fbc->fbc_PATTERN3;
		default:
		break;
	      }
	  }

	FBC_ST_FCOLOR (fbc, (attrs)->col);
	FBC_ST_BCOLOR (fbc, (attrs)->bcol);
	FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR1);
	FBC_SELECT_BUFFER(fbc, dst_raster);
	FBC_ST (fbc, fbc_AUTOINCX, 0);
	FBC_ST (fbc, fbc_AUTOINCY, 1);

	if (type)	/* if area pipe -- use non overlap */
	  {
	    if ((attrs)->fill_style == CTX_FILL_STIPPLED)
		i = sh_fbc_18_stipple_rop [(Unsgn32) (attrs)->rop]
			| FBC_ROP_REG_NO_OVERLAP | FBC_INCLUDE_PAT;
	    else
		i = sh_fbc_18_copy_rop [(Unsgn32) (attrs)->rop]
			| FBC_ROP_REG_NO_OVERLAP | FBC_INCLUDE_PAT;
	  }
	else
	  {
	    if ((attrs)->fill_style == CTX_FILL_STIPPLED)
		i = sh_fbc_18_stipple_rop [(Unsgn32) (attrs)->rop]
			| FBC_ROP_REG_OVERLAP | FBC_INCLUDE_PAT;
	    else
		i = sh_fbc_18_copy_rop [(Unsgn32) (attrs)->rop]
			| FBC_ROP_REG_OVERLAP | FBC_INCLUDE_PAT;
	  }

	/* map texture raster origin relative to destination raster origin */

	fill_map.x = lfloorfr(fill_origin->x);
	fill_map.y = lfloorfr(fill_origin->y);

	if ((fill_map.x != 0) || (fill_map.y != 0))
	  {
	    if (fill_map.x < 0)
	        fill_map.x = -fill_map.x & (fill_width - 1);
	    else fill_map.x = fill_width - (fill_map.x & (fill_width - 1));
	    if (fill_map.y < 0)
	        fill_map.y = -fill_map.y & (fill_height - 1);
	    else fill_map.y = fill_height - (fill_map.y & (fill_height - 1));
	  }

	if ((pax = fill_map.x - Get_Raster(dst_raster, RAS_XORG)) <= 0)
	  {
	    pax = -pax & (fill_width - 1);
	    if (pax) pax = fill_width - pax;
	  }
	else pax = pax & (fill_width - 1);

	if ((pay = fill_map.y - Get_Raster(dst_raster, RAS_YORG)) <= 0)
	  {
	    pay = -pay & (fill_height - 1);
	    if (pay) pay = fill_height - pay;
	  }
	else pay = pay & (fill_height - 1);

	fbc->fbc_PATTALIGN = (pax << 16) | pay;

	FBC_ST_ROP (fbc, i);
	SCR_fast_fill(dst_raster->ras_screen) = isopt;
	return(isopt);
  }


/****
 *
 * sh_qd_change_hdb_mode(ras, state)
 * Change quadro hardware double buffering.
 *
 * values of state
 *	QD_DB_STATE1 - change to double buffer mode 1 from single buffer mode
 *	QD_DB_STATE2 - change to double buffer mode n from db mode 1
 *	QD_DB_STATE3 - change to double buffer mode 1 from db mode n
 *	QD_DB_STATE4 - change to single buffer mode from db mode 1
 ****/

void
sh_qd_change_hdb_mode(ras, state)
	RASTER	ras;
	Unsgn32	state;
  {
extern	Unsgn32	sh_fbc_blit_rop[];
extern	CURSER	sh_cursor;
FAST	SCREEN  scr = ras->ras_screen;
FAST	FBC_PTR fbc = SCR_FBC(scr);
FAST	THC_PTR thc = SCR_THC(scr);
	Unsgn32	cur_thc_misc, fbc_stat, fbc_err;

	if (Get_Screen(scr, SCR_HAS_HDB))
	  {
	    sh_wg_lockall(ras);
	    Lock_Cursor;
	    /* wait while flip pending */
	    while(FBC_RD(fbc, fbc_MISC) & FBC_MISC_FLIP_PENDNG);
	    switch(state)
	      {
		case QD_DB_STATE1:	/* DB mode 0 to 1 */
		if (Get_Screen(scr, SCR_RACHE_ENABLED))
		    sh_cg6_rache_disable(scr);
		sh_cg6_rache_init_db(scr);
		Remove_Cursor(sh_cursor);
		FBC_WAIT_WHILE_BUSY(fbc);
		FBC_ST_PLANE_MASK(fbc, ~0);
		FBC_ST(fbc, fbc_CLIPMINX, 0);
		FBC_ST(fbc, fbc_CLIPMINY, 0);
		FBC_ST(fbc, fbc_CLIPMAXX, scr->SCR_WIDTH - 1);
		FBC_ST(fbc, fbc_CLIPMAXY, scr->SCR_HEIGHT - 1);
		FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR8);
	     FBC_ST_ROP(fbc,sh_fbc_blit_rop[CTX_ROP_DRAW]|FBC_ROP_REG_OVERLAP);
		cur_thc_misc = THC_RD(thc, thc_MISC);
		cur_thc_misc &= THC_DB_MODE0;
		cur_thc_misc |= THC_DB_MODE1;
		THC_ST(thc, thc_MISC, cur_thc_misc);
	        if (THC_RD(thc, fhc_CONFIG) & FHC_BUF_DISPLAYED)
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY10);
		else FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY01);
		FBC_ST(fbc, fbc_X0, 0);
		FBC_ST(fbc, fbc_Y0, 0);
		FBC_ST(fbc, fbc_X1, scr->SCR_WIDTH - 1);
		FBC_ST(fbc, fbc_Y1, scr->SCR_HEIGHT - 1);
		FBC_ST(fbc, fbc_X2, 0);
		FBC_ST(fbc, fbc_Y2, 0);
		FBC_ST(fbc, fbc_X3, scr->SCR_WIDTH - 1);
		FBC_ST(fbc, fbc_Y3, scr->SCR_HEIGHT - 1);
		FBC_BLIT();
		FBC_WAIT_WHILE_BUSY(fbc);
		if (!Get_Screen(scr, SCR_RACHE_OFF))
	    	    sh_cg6_rache_enable(scr);
		break;

	        case QD_DB_STATE2:	/* DB mode 1 to n */
		cur_thc_misc = THC_RD(thc, thc_MISC);
		cur_thc_misc &= THC_DB_MODE0;
		cur_thc_misc |= THC_DB_MODEN;
		THC_ST(thc, thc_MISC, cur_thc_misc);
	        if (THC_RD(thc, fhc_CONFIG) & FHC_BUF_DISPLAYED)
		    SCR_visible_buffer(scr) = 1;
		else SCR_visible_buffer(scr) = 0;
		break;

	        case QD_DB_STATE3:	/* DB mode n to 1 */
		Remove_Cursor(sh_cursor);
		FBC_WAIT_WHILE_BUSY(fbc);
		FBC_ST_PLANE_MASK(fbc, ~0);
		FBC_ST(fbc, fbc_CLIPMINX, 0);
		FBC_ST(fbc, fbc_CLIPMINY, 0);
		FBC_ST(fbc, fbc_CLIPMAXX, scr->SCR_WIDTH - 1);
		FBC_ST(fbc, fbc_CLIPMAXY, scr->SCR_HEIGHT - 1);
		FBC_ST(fbc, fbc_MISC, FBC_MISC_COLOR8);
	     FBC_ST_ROP(fbc,sh_fbc_blit_rop[CTX_ROP_DRAW]|FBC_ROP_REG_OVERLAP);
		cur_thc_misc = THC_RD(thc, thc_MISC);
		cur_thc_misc &= THC_DB_MODE0;
		cur_thc_misc |= THC_DB_MODE1;
		THC_ST(thc, thc_MISC, cur_thc_misc);
	        if (THC_RD(thc, fhc_CONFIG) & FHC_BUF_DISPLAYED)
		    FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY10);
		else FBC_ST(fbc, fbc_MISC, FBC_MISC_DBL_CPY01);
		FBC_ST(fbc, fbc_X0, 0);
		FBC_ST(fbc, fbc_Y0, 0);
		FBC_ST(fbc, fbc_X1, scr->SCR_WIDTH - 1);
		FBC_ST(fbc, fbc_Y1, scr->SCR_HEIGHT - 1);
		FBC_ST(fbc, fbc_X2, 0);
		FBC_ST(fbc, fbc_Y2, 0);
		FBC_ST(fbc, fbc_X3, scr->SCR_WIDTH - 1);
		FBC_ST(fbc, fbc_Y3, scr->SCR_HEIGHT - 1);
		FBC_BLIT();
		FBC_WAIT_WHILE_BUSY(fbc);
		break;

	        case QD_DB_STATE4:	/* DB mode 1 to 0 */
		cur_thc_misc = THC_RD(thc, thc_MISC);
		cur_thc_misc &= THC_DB_MODE0;
		THC_ST(thc, thc_MISC, cur_thc_misc);
		if (Get_Screen(scr, SCR_RACHE_ENABLED))
		    sh_cg6_rache_disable(scr);
		sh_cg6_rache_init(scr);
		if (!Get_Screen(scr, SCR_RACHE_OFF))
	    	    sh_cg6_rache_enable(scr);
		break;
	      }
	    Unlock_Cursor;
	    sh_wg_unlockall(ras);
	  }
  }


#ifdef	DEBUG
/****
 *
 * sh_qd_video_flip(scr)
 * Flip Quadro displayed video buffer.
 *
 ****/

void
sh_qd_video_flip(scr)
	SCREEN	scr;
  {
FAST	FBC_PTR fbc = SCR_FBC(scr);
FAST	THC_PTR thc = SCR_THC(scr);

	FBC_WAIT_WHILE_BUSY(fbc);
	if (THC_RD(thc, fhc_CONFIG) & FHC_BUF_DISPLAYED)
	    THC_CLR(thc, fhc_CONFIG, ~FHC_BUF_DISPLAYED);
	else THC_SET(thc, fhc_CONFIG, FHC_BUF_DISPLAYED);

  }
#endif	/* DEBUG */


/****
 *
 * sh_qd_init_hdb_mode1(ras, flag)
 * Attempt to initialize Quadro for mode 1 double buffering
 *
 ****/

void
sh_qd_init_hdb_mode1(ras, flag)
RASTER	ras;
Unsgn32	flag;
  {
FAST	SCREEN  scr = ras->ras_screen;
FAST	FBC_PTR fbc = SCR_FBC(scr);

	if (Get_Screen(scr, SCR_HAS_HDB))
	  {
	    if (flag)
	      {
		ras->ras_screen->SCR_DB_RAS_COUNT += 1;
		if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 1)
		    sh_qd_change_hdb_mode(ras, QD_DB_STATE1);
		else sh_qd_change_hdb_mode(ras, QD_DB_STATE2);
	      }
	    else
	      {
		ras->ras_screen->SCR_DB_RAS_COUNT -= 1;
		if (Get_Screen(ras->ras_screen, SCR_DB_RAS_COUNT) == 1)
		    sh_qd_change_hdb_mode(ras, QD_DB_STATE3);
		else sh_qd_change_hdb_mode(ras, QD_DB_STATE4);
	      }
	  }
  }

