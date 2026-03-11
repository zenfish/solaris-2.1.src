#ident "@(#)fbc.h	23.8 91/07/24 SHAPES/CG6 SMI"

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



#ifndef _SH_LEGO_FBC

#define _SH_LEGO_FBC

/* 
 * The "pad" members of the following "fbc" structure are used to
 * force alignment of structure members with the memory mapped
 * registers they represent. Thus, a pointer to an actual fbc can
 * be dereferenced through this structure such that the structure
 * members correspond to the memory mapped fbc registers.
 */

typedef struct FBC {
	
	/* Start of FBC */

	Unsgn32 pad1;

/* miscellaneous register */
	Unsgn32 fbc_MISC;

/* clip check register */
	Unsgn32 fbc_CLIPCHECK;
	Unsgn32 fbc_pad2;

/* status & command registers */
	Sgn32 fbc_STATUS;
	Sgn32 fbc_DRAWSTATUS;
	Sgn32 fbc_BLITSTATUS;
	Unsgn32 fbc_FONT;
	Unsgn32 fbc_pad3[24];

/* Address registers */
	Unsgn32 fbc_X0, fbc_Y0;
	Unsgn32 fbc_pad4[2];
	Unsgn32 fbc_X1, fbc_Y1;
	Unsgn32 fbc_pad5[2];
	Unsgn32 fbc_X2, fbc_Y2;
	Unsgn32 fbc_pad6[2];
	Unsgn32 fbc_X3, fbc_Y3;
	Unsgn32 fbc_pad7[2];

/* Raster offset registers */
	Unsgn32 fbc_RASTEROFFX, fbc_RASTEROFFY;
	Unsgn32 fbc_pad8[2];

/* Autoincrement registesrs */
	Unsgn32 fbc_AUTOINCX, fbc_AUTOINCY;
	Unsgn32 fbc_pad9[2];

/* Window Registers */
	Unsgn32 fbc_CLIPMINX, fbc_CLIPMINY;
	Unsgn32 fbc_pad10[2];
	Unsgn32 fbc_CLIPMAXX, fbc_CLIPMAXY;
	Unsgn32 fbc_pad11[2];

/* Attribute Registers */
	Unsgn32 fbc_FCOLOR;
	Unsgn32 fbc_BCOLOR;
	Unsgn32 fbc_RASTEROP;
	Unsgn32 fbc_PLANEMASK;
	Unsgn32 fbc_PIXELMASK;
	Unsgn32 fbc_pad12[2];
	Unsgn32 fbc_PATTALIGN;
	Unsgn32 fbc_PATTERN0;
	Unsgn32 fbc_PATTERN1;
	Unsgn32 fbc_PATTERN2;
	Unsgn32 fbc_PATTERN3;
	Unsgn32 fbc_PATTERN4;
	Unsgn32 fbc_PATTERN5;
	Unsgn32 fbc_PATTERN6;
	Unsgn32 fbc_PATTERN7;

	Unsgn32 fbc_pad13[432];

/* Indexed Address Registers */
	Unsgn32 fbc_IPOINTABSX, fbc_IPOINTABSY;
	Unsgn32 fbc_pad14[2];
	Unsgn32 fbc_IPOINTRELX, fbc_IPOINTRELY;
	Unsgn32 fbc_pad15[10];

	Unsgn32 fbc_ILINEABSX, fbc_ILINEABSY;
	Unsgn32 fbc_pad16[2];
	Unsgn32 fbc_ILINERELX, fbc_ILINERELY;
	Unsgn32 fbc_pad17[10];

	Unsgn32 fbc_ITRIABSX, fbc_ITRIABSY;
	Unsgn32 fbc_pad18[2];
	Unsgn32 fbc_ITRIRELX, fbc_ITRIRELY;
	Unsgn32 fbc_pad19[10];

	Unsgn32 fbc_IQUADABSX, fbc_IQUADABSY;
	Unsgn32 fbc_pad20[2];
	Unsgn32 fbc_IQUADRELX, fbc_IQUADRELY;
	Unsgn32 fbc_pad21[10];

	Unsgn32 fbc_IRECTABSX, fbc_IRECTABSY;
	Unsgn32 fbc_pad22[2];
	Unsgn32 fbc_IRECTRELX, fbc_IRECTRELY;
	Unsgn32 fbc_pad23[442];

	/* Start of TEC */

	/* Matrix registers */
	Unsgn32 tec_MV_FORMAT; 	/* MV Matrix Format Register */
	Sgn32 tec_CLIPCHKFMT;	/* Clip Check Format Register */
	Unsgn32 tec_VDC_FORMAT;	/* VDC Matrix Format Register */
	Unsgn32 tec_pad0;

	Unsgn32 tec_COMMAND1;	/* Command registers */
	Unsgn32 tec_COMMAND2;
	Unsgn32 tec_COMMAND3;
	Unsgn32 tec_COMMAND4;	

	Unsgn32 tec_pad1[31];

	Unsgn32	tec_LSC_LINECOUNT; /* LSC Current Line Counter */

	Unsgn32	tec_LSC_HSS;	/* LSC Horizontal Sync Start */
	Unsgn32	tec_LSC_HSE;	/* LSC Horizontal Sync End */
	Unsgn32	tec_LSC_HDS;	/* LSC Horizontal Display Start */
	Unsgn32	tec_LSC_HSEDVS;	/* LSC Horizontal Sync End during Vsync */
	Unsgn32	tec_LSC_HDE;	/* LSC Horizontal Display End */

	Unsgn32 tec_lscpad0[3];

	Unsgn32	tec_LSC_VSS;	/* LSC Vertical Sync Start */
	Unsgn32	tec_LSC_VSE;	/* LSC Vertical Sync End */
	Unsgn32	tec_LSC_VDS;	/* LSC Vertical Display Start */
	Unsgn32	tec_LSC_VDE;	/* LSC Vertical Display End */

	Unsgn32 tec_lscpad1[12];

	/* Transform Data registers */
	Unsgn32 tec_DATA[64];

	Unsgn32 tec_pad2[384];

	/* Indexed Address Integer Registers */
	Unsgn32 tec_IPOINTABSX;	/* Integer Absolute Point */
	Unsgn32 tec_IPOINTABSY;
	Unsgn32 tec_IPOINTABSZ;
	Unsgn32 tec_IPOINTABSW;
	Unsgn32 tec_IPOINTRELX;	/* Integer Relative Point */
	Unsgn32 tec_IPOINTRELY;
	Unsgn32 tec_IPOINTRELZ;
	Unsgn32 tec_IPOINTRELW;
	Unsgn32 tec_pad3[8];

	Unsgn32 tec_ILINEABSX;	/* Integer Absolute Line */
	Unsgn32 tec_ILINEABSY;
	Unsgn32 tec_ILINEABSZ;
	Unsgn32 tec_ILINEABSW;
	Unsgn32 tec_ILINERELX;	/* Integer Relative Line */
	Unsgn32 tec_ILINERELY;
	Unsgn32 tec_ILINERELZ;
	Unsgn32 tec_ILINERELW;
	Unsgn32 tec_pad4[8];

	Unsgn32 tec_ITRIABSX;	/* Integer Absolute Tri */
	Unsgn32 tec_ITRIABSY;
	Unsgn32 tec_ITRIABSZ;
	Unsgn32 tec_ITRIABSW;
	Unsgn32 tec_ITRIRELX;	/* Integer Relative Tri */
	Unsgn32 tec_ITRIRELY;
	Unsgn32 tec_ITRIRELZ;
	Unsgn32 tec_ITRIRELW;
	Unsgn32 tec_pad5[8];

	Unsgn32 tec_IQUADABSX;	/* Integer Absolute Quad */
	Unsgn32 tec_IQUADABSY;
	Unsgn32 tec_IQUADABSZ;
	Unsgn32 tec_IQUADABSW;
	Unsgn32 tec_IQUADRELX;	/* Integer Relative Quad */
	Unsgn32 tec_IQUADRELY;
	Unsgn32 tec_IQUADRELZ;
	Unsgn32 tec_IQUADRELW;
	Unsgn32 tec_pad15[8];

	Unsgn32 tec_IRECTABSX;	/* Integer Absolute Rect */
	Unsgn32 tec_IRECTABSY;
	Unsgn32 tec_IRECTABSZ;
	Unsgn32 tec_IRECTABSW;
	Unsgn32 tec_IRECTRELX;	/* Integer Relative Rect */
	Unsgn32 tec_IRECTRELY;
	Unsgn32 tec_IRECTRELZ;
	Unsgn32 tec_IRECTRELW;
	Unsgn32 tec_pad6[56];
	/* Indexed Address Fixed Point Registers */

	Unsgn32 tec_BPOINTABSX;	/* Fixed Point Absolute Point */
	Unsgn32 tec_BPOINTABSY;
	Unsgn32 tec_BPOINTABSZ;
	Unsgn32 tec_BPOINTABSW;
	Unsgn32 tec_BPOINTRELX;	/* Fixed Point Relative Point */
	Unsgn32 tec_BPOINTRELY;
	Unsgn32 tec_BPOINTRELZ;
	Unsgn32 tec_BPOINTRELW;
	Unsgn32 tec_pad7[8];

	Unsgn32 tec_BLINEABSX;	/* Fixed Point Absolute Line */
	Unsgn32 tec_BLINEABSY;
	Unsgn32 tec_BLINEABSZ;
	Unsgn32 tec_BLINEABSW;
	Unsgn32 tec_BLINERELX;	/* Fixed Point Relative Line */
	Unsgn32 tec_BLINERELY;
	Unsgn32 tec_BLINERELZ;
	Unsgn32 tec_BLINERELW;
	Unsgn32 tec_pad8[8];

	Unsgn32 tec_BTRIABSX;	/* Fixed Point Absolute Tri */
	Unsgn32 tec_BTRIABSY;
	Unsgn32 tec_BTRIABSZ;
	Unsgn32 tec_BTRIABSW;
	Unsgn32 tec_BTRIRELX;	/* Fixed Point Relative Tri */
	Unsgn32 tec_BTRIRELY;
	Unsgn32 tec_BTRIRELZ;
	Unsgn32 tec_BTRIRELW;
	Unsgn32 tec_pad9[8];

	Unsgn32 tec_BQUADABSX;	/* Fixed Point Absolute Quad */
	Unsgn32 tec_BQUADABSY;
	Unsgn32 tec_BQUADABSZ;
	Unsgn32 tec_BQUADABSW;
	Unsgn32 tec_BQUADRELX;	/* Fixed Point Relative Quad */
	Unsgn32 tec_BQUADRELY;
	Unsgn32 tec_BQUADRELZ;
	Unsgn32 tec_BQUADRELW;
	Unsgn32 tec_pad16[8];

	Unsgn32 tec_BRECTABSX;	/* Fixed Point Absolute Rect */
	Unsgn32 tec_BRECTABSY;
	Unsgn32 tec_BRECTABSZ;
	Unsgn32 tec_BRECTABSW;
	Unsgn32 tec_BRECTRELX;	/* Fixed Point Relative Rect */
	Unsgn32 tec_BRECTRELY;
	Unsgn32 tec_BRECTRELZ;
	Unsgn32 tec_BRECTRELW;
	Unsgn32 tec_pad10[56];

	/* Indexed Address Floating  Point Registers */

	float   tec_FPOINTABSX;	/* Floating Point Absolute Point */
	float   tec_FPOINTABSY;
	float   tec_FPOINTABSZ;
	float   tec_FPOINTABSW;
	float   tec_FPOINTRELX;	/* Floating Point Relative Point */
	float   tec_FPOINTRELY;
	float   tec_FPOINTRELZ;
	float   tec_FPOINTRELW;
	Unsgn32 tec_pad11[8];

	Unsgn32 tec_FLINEABSX;	/* Floating Point Absolute Line */
	Unsgn32 tec_FLINEABSY;
	Unsgn32 tec_FLINEABSZ;
	Unsgn32 tec_FLINEABSW;
	Unsgn32 tec_FLINERELX;	/* Floating Point Relative Line */
	Unsgn32 tec_FLINERELY;
	Unsgn32 tec_FLINERELZ;
	Unsgn32 tec_FLINERELW;
	Unsgn32 tec_pad12[8];

	Unsgn32 tec_FTRIABSX;	/* Floating Point Absolute Tri */
	Unsgn32 tec_FTRIABSY;
	Unsgn32 tec_FTRIABSZ;
	Unsgn32 tec_FTRIABSW;
	Unsgn32 tec_FTRIRELX;	/* Floating Point Relative Tri */
	Unsgn32 tec_FTRIRELY;
	Unsgn32 tec_FTRIRELZ;
	Unsgn32 tec_FTRIRELW;
	Unsgn32 tec_pad13[8];

	Unsgn32 tec_FQUADABSX;	/* Floating Point Absolute Quad */
	Unsgn32 tec_FQUADABSY;
	Unsgn32 tec_FQUADABSZ;
	Unsgn32 tec_FQUADABSW;
	Unsgn32 tec_FQUADRELX;	/* Floating Point Relative Quad */
	Unsgn32 tec_FQUADRELY;
	Unsgn32 tec_FQUADRELZ;
	Unsgn32 tec_FQUADRELW;

	Unsgn32 tec_FRECTABSX;	/* Floating Absolute Rect */
	Unsgn32 tec_FRECTABSY;
	Unsgn32 tec_FRECTABSZ;
	Unsgn32 tec_FRECTABSW;
	Unsgn32 tec_FRECTRELX;	/* Floating Relative Rect */
	Unsgn32 tec_FRECTRELY;
	Unsgn32 tec_FRECTRELZ;
	Unsgn32 tec_FRECTRELW;
	Unsgn32 tec_pad14[56];


} *FBC_PTR;

/* 
 * Macros for accessing the different FBC registers. 
 * For writing or reading any registers, we must go through the
 * software simulator 's function to update or obtain the value.  
 */
#ifdef LEGO_SIM
#define FBC_RD(fbcptr, reg)      (read_lego_fbc(&(((FBC_PTR)fbcptr)->reg)))
#define FBC_ST(fbcptr, reg, val) (write_lego_fbc(&(((FBC_PTR)fbcptr)->reg),val))

#else
#define FBC_RD(fbcptr, reg)       (((FBC_PTR)fbcptr)->reg)
#define FBC_ST(fbcptr, reg, val)  (((FBC_PTR)fbcptr)->reg = val)
#endif

#define FBC_SET_CLIPWIN(fbc, s) { \
	FBC_ST(fbc, fbc_CLIPMINX, Get_Shape(s,SHAPE_XMIN) - ras->ras_base.x); \
	FBC_ST(fbc, fbc_CLIPMINY, Get_Shape(s,SHAPE_YMIN) - ras->ras_base.y); \
	FBC_ST(fbc, fbc_CLIPMAXX, Get_Shape(s,SHAPE_XMAX)-1-ras->ras_base.x); \
	FBC_ST(fbc, fbc_CLIPMAXY, Get_Shape(s,SHAPE_YMAX)-1-ras->ras_base.y); \
}


/*
 *	Indexed Address Register Macros
 */

#define FBC_ST_PT(fp, x, y) \
	(FBC_ST(fp, fbc_IPOINTABSY, y), FBC_ST(fp,fbc_IPOINTABSX, x))

#define FBC_ST_PT_X(fp, x) \
	(FBC_ST(fp, fbc_IPOINTABSX, x))

#define FBC_ST_PTREL(fp, x, y) \
	(FBC_ST(fp,fbc_IPOINTRELY, y), FBC_ST(fp, fbc_IPOINTRELX, x))

#define FBC_ST_LN(fp, x, y) \
	(FBC_ST(fp, fbc_ILINEABSY, y), FBC_ST(fp, fbc_ILINEABSX, x))

#define FBC_ST_LNREL(fp, x, y) \
	(FBC_ST(fp, fbc_ILINERELY, y), FBC_ST(fp, fbc_ILINERELX, x))

#define FBC_ST_TRI(fp, x, y) \
	(FBC_ST(fp, fbc_ITRIABSY, y), FBC_ST(fp, fbc_ITRIABSX, x))

#define FBC_ST_TRI_X(fp, x) \
	(FBC_ST(fp, fbc_ITRIABSX, x))

#define FBC_ST_TRIREL(fp, x, y) \
	(FBC_ST(fp, fbc_ITRIRELY, y), FBC_ST(fp, fbc_ITRIRELX, x))

#define FBC_ST_QUAD(fp, x, y) \
	(FBC_ST(fp, fbc_IQUADABSY, y), FBC_ST(fp, fbc_IQUADABSX, x))

#define FBC_ST_QUADREL(fp, x, y) \
	(FBC_ST(fp, fbc_IQUADRELY, y), FBC_ST(fp, fbc_IQUADRELX, x))

#define FBC_ST_RECT(fp, x, y) \
	(FBC_ST(fp, fbc_IRECTABSY, y), FBC_ST(fp, fbc_IRECTABSX, x))

#define FBC_ST_RECTREL(fp, x, y) \
	(FBC_ST(fp, fbc_IRECTRELY, y), FBC_ST(fp, fbc_IRECTRELX, x))

/*
 *	Attribute Macros: The macros access sensitive fbc registers
 *	that can only be changed when the fbc is NOT busy. 
 */

#define FBC_ST_PIXEL_MASK(fp, m) 		\
    {						\
	FBC_ST(fp, fbc_PIXELMASK, m);		\
    }

#define FBC_ST_PLANE_MASK(fp, m) 		\
    {						\
	FBC_ST(fp, fbc_PLANEMASK, m);		\
    }

#define FBC_ST_PATTALIGN(fp, m) 		\
    {						\
	FBC_ST(fp, fbc_PATTALIGN, m);		\
    }

#define FBC_ST_BCOLOR(fp, b) 			\
    {						\
	FBC_ST(fp, fbc_BCOLOR, b);		\
    }

#define FBC_ST_ROP(fp, r) 			\
    {						\
	FBC_ST(fp, fbc_RASTEROP, r);		\
    }

#define FBC_ST_FCOLOR(fp, f)			\
    {						\
	FBC_ST(fp, fbc_FCOLOR, f);		\
    }

/*
 *	Raster Macros
 */

#define FBC_ST_RASOFFX(fp, x) 			\
	FBC_ST(fp, fbc_RASTEROFFX, x)

#define FBC_ST_RASOFFY(fp, y) 			\
	FBC_ST(fp, fbc_RASTEROFFY, y)

#define FBC_ST_RASOFFXY(fp, x, y) { 		\
	FBC_ST_RASOFFX(fp, x); 			\
	FBC_ST_RASOFFY(fp, y); 			\
}


/*
 *	Double Buffering Macros
 *	
 *	Only double buffer mode 0 and mode n are supported for xnews rasters
 *	including hardware double buffered X11 multibuffered rasters
 *	due to an X11 problem which can potentially trash double buffered
 *	rasters when in mode 1.  Mode 1 is supported in this macro however
 *	since it is supported for DGA clients who are willing to accept
 *	potentially trashed pixels which will not be very noticable due to
 *	the frequency of buffer updates.
 *	
 */

#define	FBC_SELECT_BUFFER(fp, r) {				\
	if (Get_Screen(r->ras_screen, SCR_DB_RAS_COUNT) > 0)	\
	  {							\
	    if (Get_Raster(r, RAS_DOUBLE_BUFFERED))		\
	      {							\
		if (wg_check_grab(r))				\
		  {						\
		    if (wg_winfop(r)->wx_dbuf.write_buffer !=   \
		        Get_Raster(r, RAS_BUFFER))		\
			  Set_Raster(r, RAS_BUFFER, 		\
			    wg_winfop(r)->wx_dbuf.write_buffer);\
		  }						\
		if (Get_Raster(r, RAS_BUFFER) == 0)		\
		    FBC_ST(fp, fbc_MISC, FBC_MISC_DBL_BUF0);	\
		else FBC_ST(fp, fbc_MISC, FBC_MISC_DBL_BUF1);	\
	      }							\
	    else						\
	      {							\
		if (Get_Screen(r->ras_screen, SCR_DB_RAS_COUNT) > 1)\
		  {						\
		    if (SCR_visible_buffer(r->ras_screen) == 0)	\
		      {						\
			r->RAS_DATA = r->ras_screen->SCR_RAS_START\
			    + LSC_BUF0_OFFSET;			\
		        FBC_ST(fp, fbc_MISC, FBC_MISC_DBL_BUF0);\
		      }						\
		    else					\
		      {						\
			r->RAS_DATA = r->ras_screen->SCR_RAS_START\
			    + LSC_BUF1_OFFSET;			\
		        FBC_ST(fp, fbc_MISC, FBC_MISC_DBL_BUF1);\
		      }						\
		  }						\
 		else FBC_ST(fp, fbc_MISC, FBC_MISC_SNGL_BOTH);	\
	      }							\
	  }							\
	else							\
  	  {							\
	    if (Get_Screen(r->ras_screen, SCR_HAS_HDB))	       	\
	      {							\
		r->RAS_DATA = r->ras_screen->SCR_RAS_START;	\
	        FBC_ST(fp, fbc_MISC, FBC_MISC_SNGL_BUF);	\
	      }							\
	  }							\
}


#endif _SH_LEGO_FBC
