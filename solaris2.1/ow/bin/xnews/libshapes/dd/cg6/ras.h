#ident "@(#)ras.h	23.13 91/12/09 SHAPES/CG6 SMI"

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
 *  RAS.H - LEGO related decls and defs.
 */
#ifndef	_RAS_LG
#define	_RAS_LG

#include "di/sh_SCR.h"

/****
 *
 * CG6 RasterOp regsiter default upper 16 bits, 31-16:
 * Use plane mask, use 1's for pixel mask, override pattern
 * with 1's, draw overlapping polygons, supported
 * attributes, boolean rop mode and plot pixels. Lower 16
 * bits is the 4 bit raster op for each combination of plane
 * 0 and source data bits i.e. 00, 01, 10, 11.
 *
 ****/
#define	FBC_ROP_REG_OVERLAP	((Unsgn32)0xE9800000)
#define	FBC_ROP_REG_NO_OVERLAP	((Unsgn32)0xEA800000)
#define	FBC_ROP_REG_UNPLOT	((Unsgn32)0x00010000)
#define	FBC_ROP_REG_LINEAR_ROP	((Unsgn32)0x00020000)

/****
 *
 * CG6 Misc register manifest constants.
 *
 *
 ****/
#define	FBC_EXCLUDE_SRC		(Unsgn32)(1 << 20)
#define FBC_INCLUDE_SRC		(Unsgn32)(2 << 20)
#define FBC_INCLUDE_PAT		((Unsgn32)0x0C000000)
#define	FBC_COLOR8 		(Unsgn32)(1 << 17)
#define	FBC_COLOR1 		(Unsgn32)(2 << 17)
#define	FBC_HRMONO 		(Unsgn32)(3 << 17)
#define	FBC_WTYPE_IGNORE	((Unsgn32)0x00800000)
#define	FBC_RENDER 		(Unsgn32)(1 << 15)
#define	FBC_PICK 		(Unsgn32)(2 << 15)

/* On LSC these bits are invalid if not window type 00, old Lego window type */
#define FBC_FB0_WRITE_ENABLE	(Unsgn32)(1 << 13)
#define FBC_FB0_WRITE_DISABLE	(Unsgn32)(2 << 13) 
#define FBC_FB1_WRITE_ENABLE	(Unsgn32)(1 << 11) 
#define FBC_FB1_WRITE_DISABLE	(Unsgn32)(2 << 11) 
#define FBC_FB0_READ_ENABLE	(Unsgn32)(1 << 9) 
#define FBC_FB1_READ_DISABLE	(Unsgn32)(2 << 9) 
#define FBC_FB0_DISPLAY		(Unsgn32)(1 << 7) 
#define FBC_FB1_DISPLAY		(Unsgn32)(2 << 7) 

#define FBC_MODIFY_INDEX	(Unsgn32)(1 << 6) 

#define FBC_MISC_REG		((Unsgn32)0x0010AAC0)

/*				(FBC_EXCLUDE_SRC	| 	\
				 FBC_RENDER		| 	\
				 FBC_FB0_WRITE_ENABLE	| 	\
				 FBC_FB0_READ_ENABLE	| 	\
				 FBC_FB1_WRITE_DISABLE	|	\
				 FBC_FB0_DISPLAY	| 	\
				 FBC_MODIFY_INDEX)
*/

/* Dont alter window type */
#define	FBC_MISC_COLOR8 	(FBC_MISC_REG | FBC_WTYPE_IGNORE | FBC_COLOR8)
#define	FBC_MISC_COLOR1		(FBC_MISC_REG | FBC_WTYPE_IGNORE | FBC_COLOR1)
#define	FBC_MISC_HRMONO		(FBC_MISC_REG | FBC_WTYPE_IGNORE | FBC_HRMONO)

#define	DEF_FBC_MISC_REG	(FBC_MISC_REG | FBC_COLOR8)

/* LSC Quadro specific */
#define	FBC_MISC_SNGL_BUF	((Unsgn32)0x00001600)
#define	FBC_MISC_SNGL_BOTH	((Unsgn32)0x00001500)
#define	FBC_MISC_DBL_BUF0	((Unsgn32)0x00401600)
#define	FBC_MISC_DBL_BUF1	((Unsgn32)0x00402900)
#define	FBC_MISC_DBL_CPY01	((Unsgn32)0x00401900)
#define FBC_MISC_DBL_CPY10	((Unsgn32)0x00402600)
#define FBC_MISC_FLIP_VBUF	((Unsgn32)0x02800000)
#define FBC_MISC_FLIP_PENDNG	((Unsgn32)0x01000000)

#define FBC_DRAW_STATUS_TEC_EX	(1 << 30)
#define FBC_DRAW_STATUS_FULL	(1 << 29)
#define FBC_DRAW_STATUS_BUSY	(1 << 28)
#define FBC_DRAW_TEC_HIDDEN	(1 << 18)
#define FBC_DRAW_TEC_INTERSECT	(1 << 17)
#define FBC_DRAW_TEC_VISIBLE	(1 << 16)
#define FBC_DRAW_HARDWARE	(1 << 4)
#define FBC_DRAW_SOFTWARE	(1 << 3)
#define FBC_DRAW_VISIBLE	1

/****
 *
 * THC double buffer modes
 *
 ****/
#define	THC_DB_MODE0		((Unsgn32)0xFFCFFFFF)
#define	THC_DB_MODE1		((Unsgn32)0x00100000)
#define	THC_DB_MODEN		((Unsgn32)0x00200000)

#define	THC_VIDEO_ENABLE	((Unsgn32)0x00000400)

/****
 *
 * FHC visible buffer
 *
 ****/
#define	FHC_BUF_DISPLAYED	((Unsgn32)0x00000200)



/****
 *
 * Quadro double buffer states
 *
 ****/
#define	QD_DB_STATE1		1
#define	QD_DB_STATE2		2
#define	QD_DB_STATE3		3
#define	QD_DB_STATE4		4


/****
 *
 * CG6 Config register default and other useful values: 
 *
 ****/
#define L_FHC_CONFIG_OFF	0
#define L_FHC_CONFIG_ON 	1

typedef enum {
	L_FHC_CONFIG_BYTEORDR_SPARC,		/* Big Endian */
	L_FHC_CONFIG_BYTEORDR_i386,		/* Little Endian */
} l_fhc_config_byteordr_t;

typedef enum {
	L_FHC_CONFIG_RES_1024,
	L_FHC_CONFIG_RES_1152,
	L_FHC_CONFIG_RES_1280,
	L_FHC_CONFIG_RES_1600,
} l_fhc_config_res_t;

typedef enum {
	L_FHC_CONFIG_MODE_SPARC,
	L_FHC_CONFIG_MODE_mc680x0,
	L_FHC_CONFIG_MODE_i386,
} l_fhc_config_mode_t;

typedef enum {
	L_FHC_CONFIG_TEST_0,
	L_FHC_CONFIG_TEST_1,
	L_FHC_CONFIG_TEST_2,
	L_FHC_CONFIG_TEST_4,
	L_FHC_CONFIG_TEST_8,
	L_FHC_CONFIG_TEST_16,
	L_FHC_CONFIG_TEST_32,
	L_FHC_CONFIG_TEST_64,
	L_FHC_CONFIG_TEST_128,
	L_FHC_CONFIG_TEST_256,
	L_FHC_CONFIG_TEST_512,
	L_FHC_CONFIG_TEST_1024,
	L_FHC_CONFIG_TEST_2048,
	L_FHC_CONFIG_TEST_4096,
	L_FHC_CONFIG_TEST_8192,
	L_FHC_CONFIG_TEST_16384,
} l_fhc_config_test_t;

struct fhc_config {
    unsigned l_fhc_config_fbid		:8;	/* Frame Buffer ID Number */
    unsigned l_fhc_config_version	:4;	/* Chip Version Number	*/
    unsigned l_fhc_config_fastrop	:1;	/* Disable FROPs	*/
    unsigned l_fhc_config_row_cache	:1;	/* Row Cache Disable	*/
    unsigned l_fhc_config_src_cache	:1;	/* Source Cache Disable	*/
    unsigned l_fhc_config_dst_cache	:1;	/* Dest Cache Disable	*/
    unsigned l_fhc_config_reset		:1;	/* FBC reset		*/
    unsigned 				:1;	/* unused		*/
    l_fhc_config_byteordr_t	l_fhc_config_byteordr	:1;
    l_fhc_config_res_t		l_fhc_config_res	:2;
    l_fhc_config_mode_t		l_fhc_config_mode	:2;
    unsigned l_fhc_config_mod_tests	:1;	/* Modify Tests	*/
    l_fhc_config_test_t		l_fhc_config_testy	:4;
    l_fhc_config_test_t		l_fhc_config_testx	:4;
};

typedef union {
    Unsgn32 i;
    struct fhc_config s;
} FHC_CONFIG;

typedef struct {
    Unsgn16 accessable_width;	/* accessable bytes in scanline */
    Unsgn16 accessable_height;	/* number of accessable scanlines */
    Unsgn16 line_bytes;		/* number of bytes/scanline(may != acc_width)*/
    Unsgn16 hdb_capable;	/* has hardware double buffering capability */
    Unsgn16 vmsize;		/* MB of video memory */
    Unsgn16 pad0;		/* future expansion */
    Unsgn32 pad1;		/* future expansion */
} GX_INFO;

#define	FBC_VBLANK_OCCURED	((Unsgn32)0x00080000)

/*
 * Wait for fbc to enter into vertical blank before continuing.
 */
#define	FBC_WAIT_FOR_VBLANK(fp) 					\
    { 									\
      do {								\
	FBC_ST(fp, fbc_MISC, FBC_VBLANK_OCCURED); 			\
      } while ((FBC_RD(fp, fbc_MISC) & FBC_VBLANK_OCCURED) != 0);	\
      while ((FBC_RD(fp, fbc_MISC) & FBC_VBLANK_OCCURED) == 0);		\
    }

/*
 * Convert a four 4 bit context rops into one 32 bit fbc rop.
 */
#define FBC_ROP(rop11, rop10, rop01, rop00)				\
        (Unsgn32) (((Unsgn32) (rop11 & CTX_ROP_MASK) << 12)		\
		    | ((Unsgn32) (rop10 & CTX_ROP_MASK) << 8)		\
		    | ((Unsgn32) (rop01 & CTX_ROP_MASK) << 4)		\
		    | ((Unsgn32) (rop00 & CTX_ROP_MASK)))
 
/* 
 * ROP for HiRes to support Anti-aliasing.
 */

#define TEXTURE_LINEAR_ROP  FBC_ROP_REG_LINEAR_ROP |  \
        FBC_ROP(CTX_ROP_PAINT, CTX_ROP_PAINT, CTX_ROP_PAINT, CTX_ROP_PAINT)


/*
 * Wait for fbc to be idle before continuing.
 */
#define	FBC_WAIT_WHILE_BUSY(fp) \
    { while ((FBC_RD(fp, fbc_STATUS) & FBC_DRAW_STATUS_BUSY)); }

/*
 * Turn clipping off
 * The FBC_ST(fbc, fbc_CLIPCHECK, 0) invocation in the nonn real
 * version of the macro is necessary to bypass a simulator 
 * deficiency that does not completely model the FBC-TEC hand shaking.
 *
 * This macro should set the clip region to be that of the raster 
 * screen rectangle after it is verified that all rendering functions
 * render within that region. This way rendering errors are not hidden
 * by the fbc raster clipping.
 */

#define	FBC_DEFAULT_CLIP(fbc, ras) {					\
	Sgn32	tx = ras->RAS_ORG.x-ras->ras_base.x;			\
	Sgn32	ty = ras->RAS_ORG.y-ras->ras_base.y;			\
	fbc->fbc_CLIPCHECK = 0;						\
	if (tx>0) fbc->fbc_CLIPMINX=tx;					\
	else fbc->fbc_CLIPMINX = 0;					\
	if (ty>0) fbc->fbc_CLIPMINY=ty;					\
	else fbc->fbc_CLIPMINY = 0;					\
	tx += ras->RAS_DIM.x;						\
	ty += ras->RAS_DIM.y;						\
	if (tx > (Sgn32)ras->ras_screen->SCR_ACCESSABLE_WIDTH)		\
	    tx = ras->ras_screen->SCR_ACCESSABLE_WIDTH;			\
	if (ty > (Sgn32)ras->ras_screen->SCR_ACCESSABLE_HEIGHT)		\
	 ty = ras->ras_screen->SCR_ACCESSABLE_HEIGHT;			\
	fbc->fbc_CLIPMAXX=tx-1;						\
	fbc->fbc_CLIPMAXY=ty-1;						\
	}

#define	FBC_AA_DEFAULT_CLIP(fbc, ras) {					\
	Sgn32	tx = ras->RAS_ORG.x-ras->ras_base.x;			\
	Sgn32	ty = ras->RAS_ORG.y-ras->ras_base.y;			\
	fbc->fbc_CLIPCHECK = 0;						\
	if (tx>0) fbc->fbc_CLIPMINX=tx<<2;				\
	else fbc->fbc_CLIPMINX = 0;					\
	if (ty>0) fbc->fbc_CLIPMINY=ty<<2;				\
	else fbc->fbc_CLIPMINY = 0;					\
	tx += ras->RAS_DIM.x;						\
	ty += ras->RAS_DIM.y;						\
	if (tx > (Sgn32)ras->ras_screen->SCR_ACCESSABLE_WIDTH)		\
	    tx = ras->ras_screen->SCR_ACCESSABLE_WIDTH;			\
	if (ty > (Sgn32)ras->ras_screen->SCR_ACCESSABLE_HEIGHT)		\
	    ty = ras->ras_screen->SCR_ACCESSABLE_HEIGHT;		\
	fbc->fbc_CLIPMAXX=(tx<<2)-1;					\
	fbc->fbc_CLIPMAXY=(ty<<2)-1;					\
	}


/*
 *	LEGO memory mapping info (P1.1 board, P4 bus)
 */

#define	FBC_PHYS_ADDR	0x70000000
#define	TEC_PHYS_ADDR	0x70001000
#define	DAC_PHYS_ADDR	0x70002000
#define	FHC_PHYS_ADDR	0x70004000
#define	THC_PHYS_ADDR	0x70005000
#define	DFB_PHYS_ADDR	0x70016000
#define VCSR_PHYS_ADDR	0x70156000	/* Video CSR; Jet ONLY! */

#define	LSC_BUF0_OFFSET	0x00400000
#define	LSC_BUF1_OFFSET	0x00600000

#endif _RAS_LG

