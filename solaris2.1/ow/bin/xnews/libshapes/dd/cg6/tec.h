#ident "@(#)tec.h	23.6 91/11/15 SHAPES/CG6 SMI"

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



#ifndef _LEGO_TEC
#define _LEGO_TEC

#define TEC_RD(tp, reg)       (((FBC_PTR)tp)->reg)
#define TEC_ST(tp, reg, val)  (((FBC_PTR)tp)->reg = val)
#define TEC_SET(tp, reg, val) (((FBC_PTR)tp)->reg |= val)
#define TEC_CLR(tp, reg, val) (((FBC_PTR)tp)->reg &= ~((Unsgn32) (val)))
#define TEC_DATA_ST(tp, ix, val) (((FBC_PTR) tp)->tec_DATA[ix] = val)
#define TEC_DATA_RD(tp, ix)	((FBC_PTR) tp)->tec_DATA[ix]


/*	tec clip check format reg clip plane enable bit positions */
#define	TEC_CLIP_ENABLE	(1 << 24)
#define	TEC_CLIP_FRONT	(1 << 17)
#define	TEC_CLIP_BACK	(1 << 16)
#define	TEC_CLIP_BOTTOM	(1 << 9)
#define	TEC_CLIP_TOP	(1 << 8)
#define	TEC_CLIP_LEFT	(1 << 1)
#define	TEC_CLIP_RIGHT	(1 << 0)

#define	TEC_CLR_ACCUM_CLIP	0x830303

/*
 * MV matrix starts at TEC's Transform Data Register 18 with
 * the following 16 data registers reserved.
 *
 * VDC matrix starts at TEC's Transform Data Register 12 with
 * the following 6 data registers reserved
 * 
 * MV_RD_LOC is the data register location for reading the resulting 
 * point after it is transformed by the MV matrix. (ie, with VDC disabled)
 *
 * MV_V_RD_LOC is the data register location for reading the resulting
 * point after it goes through MV and VDC transformation
 *
 */
#define LEGO_MV_RD_LOC 4
#define LEGO_MV_V_RD_LOC 8

#define LEGO_VDC_LOC	12
#define LEGO_XREND_LOC	18
#define LEGO_IDENT_LOC	34

#define LEGO_B_LOC	34
#define LEGO_A_LOC	50
#define LEGO_C_LOC	54

/*
 * Input to the Command Register for multiplication of two 2D matrix
 * The first matrix will be set up in LEGO_2D_LOC1, and the second
 * matrix in LEGO_2D_LOC2.  The result will be stored in consecutive 
 * data register starting from LEGO_2D_LOC3
 *	Bits	Description
 *      31-30	m		( 2=3 3=4)
 *      29-28	n		(1=2 2=3 3=4)
 *	27-24	Identity	(0=1  1=-1)
 *	21-16	Pointer to A	(0=DATA00,  ... 63=DATA63)
 *	13-8	Pointer to B	(0=DATA00,  ... 63=DATA63)
 *	5-0	Pointer to C	(0=DATA00,  ... 63=DATA63)
 * 
 */
#define L_CMD_M3N2	0x9	/* A is 1x3, B is 3x2 ==> m=3, n=2  */
#define L_CMD_M4N4	0xf     /* A is 1x4, B is 4x4  ==> m=4, n=4 */

#define L_CMD_MN_SHIFT		28
#define L_CMD_LOCA_SHIFT	16
#define L_CMD_LOCB_SHIFT	8

#define L_CMD_2DMUL    (((unsigned)L_CMD_M3N2 << L_CMD_MN_SHIFT) | \
			((unsigned)LEGO_A_LOC << L_CMD_LOCA_SHIFT) | LEGO_C_LOC )

#define L_CMD_3DMUL    ((L_CMD_M4N4 << L_CMD_MN_SHIFT) | \
			(LEGO_A_LOC << L_CMD_LOCA_SHIFT) | LEGO_C_LOC)

#define L_CMD_USE_B	(LEGO_B_LOC << L_CMD_LOCB_SHIFT)
#define L_CMD_USE_XREND	((unsigned)LEGO_XREND_LOC << L_CMD_LOCB_SHIFT)

/*
 * TEC VDC Matrix Format register bits.
 */
#define L_VDC_EN 0x1000

#define L_VDC_2D  0
#define L_VDC_3D  0x100

#define L_VDC_LD_INT  0x0
#define L_VDC_LD_BIN  0x2000
#define L_VDC_LD_FLT  0x4000
#define L_VDC_LD_MASK 0xe000

/*
 * TEC VDC Mask Format register bits.
 */
#define L_VDC_MASK 0xe100

#define L_TEC_V_F2D(v)	(((v) & ~L_VDC_MASK) | L_VDC_2D | L_VDC_LD_FLT)
#define L_TEC_V_F3D(v)	(((v) & ~L_VDC_MASK) | L_VDC_3D | L_VDC_LD_FLT)
#define L_TEC_V_B2D(v)	(((v) & ~L_VDC_MASK) | L_VDC_2D | L_VDC_LD_BIN)
#define L_TEC_V_B3D(v)	(((v) & ~L_VDC_MASK) | L_VDC_3D | L_VDC_LD_BIN)

#define L_TEC_LD_INT(v)  (( (v) & ~L_VDC_LD_MASK) | L_VDC_LD_INT)
#define L_TEC_LD_BIN(v)  (( (v) & ~L_VDC_LD_MASK) | L_VDC_LD_BIN)
#define L_TEC_LD_FLT(v)  (( (v) & ~L_VDC_LD_MASK) | L_VDC_LD_FLT)

#define LEGO_VDC_EN(tp)	TEC_SET(tp, tec_VDC_FORMAT, L_VDC_EN)
#define LEGO_VDC_DIS(tp) TEC_CLR(tp, tec_VDC_FORMAT, L_VDC_EN)

/* 
 * TEC MV Matrix Format register
 */
#define L_MV_MTX_3X2  0x100
#define L_MV_MTX_3X3  0x200
#define L_MV_MTX_4X2  0x500
#define L_MV_MTX_4X3  0x600
#define L_MV_MTX_4X4  0x700
#define L_MV_MTX_MASK 0x700

#define L_MV_LOC_MASK 0x3f

#define L_MV_AUTOLOAD_EN	0x4000
#define L_MV_DIVIDE_EN 		0x8000

#define LEGO_AUTOLOAD_EN(tp)	TEC_SET(tp, tec_MV_FORMAT, L_MV_AUTOLOAD_EN)
#define LEGO_AUTOLOAD_DIS(tp)	TEC_CLR(tp, tec_MV_FORMAT, L_MV_AUTOLOAD_EN)
#define LEGO_DIVIDE_EN(tp)	TEC_SET(tp, tec_MV_FORMAT, L_MV_DIVIDE_EN)
#define LEGO_DIVIDE_DIS(tp)	TEC_CLR(tp, tec_MV_FORMAT, L_MV_DIVIDE_EN)

#define LEGO_AUTOLOAD_DIVIDE_CLIP_DIS(tp) \
   TEC_ST(tp, tec_CLIPCHKFMT, 0); \
   TEC_CLR(tp, tec_MV_FORMAT, (L_MV_AUTOLOAD_EN | L_MV_DIVIDE_EN))

#define LEGO_LOAD_MV_LOC(x, tp) \
   TEC_ST(tp, tec_MV_FORMAT, ((TEC_RD(tp, tec_MV_FORMAT) & ~L_MV_LOC_MASK) | x));


/*
 * When we clear the TEC exception, we clear all the Clipping information 
 * also since a copy of this clipping info may be loaded into the FBC
 * and cause the FBC to create a DRAW exception.
 */
#define TEC_EXCEPTION  (0x80fcfcfc)
#define CLEAR_EXCEPTION(tecp) TEC_CLR(tecp, tec_CLIPCHKFMT, TEC_EXCEPTION)

/*
 * Initalize the register to the proper value:
 *
 * MV -- Perspective Divide disable, Autoload disable, 2D point size,
 *      2D MV matrix starting at location DATA18
 *
 * VDC -- VDC disabled, Fract data format, 2D VDC matrix starting
 *      at location DATA12
 * CLIPCHECK -- 0
 */
#define LEGO_VDC_INIT(tec)      TEC_ST(tec, tec_VDC_FORMAT, 0x200c)
#define LEGO_MV_INIT(tec)       TEC_ST(tec, tec_MV_FORMAT, 0x112)
#define LEGO_CLIP_INIT(tec)     TEC_ST(tec, tec_CLIPCHKFMT, 0)

#define LOAD_FLOAT(tec, type) {					\
	if (type != L_VDC_LD_FLT)				\
	  {							\
	   type = L_VDC_LD_FLT;					\
	   TEC_ST(tec, tec_VDC_FORMAT,				\
		  L_TEC_LD_FLT(TEC_RD(tec, tec_VDC_FORMAT)));	\
	  } }

#define LOAD_FRACT(tec, type) { 				\
	if (type != L_VDC_LD_BIN)				\
	  {							\
	   type = L_VDC_LD_BIN;					\
	   TEC_ST(tec, tec_VDC_FORMAT,				\
		  L_TEC_LD_BIN(TEC_RD(tec, tec_VDC_FORMAT)));	\
	  } }

#define LOAD_INT(tec, type) { 					\
	if (type != L_VDC_LD_INT)				\
	  {							\
	   type = L_VDC_LD_INT;					\
	   TEC_ST(tec, tec_VDC_FORMAT,				\
		  L_TEC_LD_INT(TEC_RD(tec, tec_VDC_FORMAT)));	\
	  } }

#define LOAD_TYPE(_p, tec, type) { 			\
	if (_p & TRANS_FLT) LOAD_FLOAT(tec, type)	\
	else LOAD_FRACT(tec, type); }

#define RESET_DATA_TYPE(type)	(type = -1)

#endif _LEGO_TEC
