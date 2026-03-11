/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GXREGS_H
#define _XGLI_GXREGS_H

#pragma ident	"@(#)GxRegs.h	1.7	92/10/23 SMI"	/* SOURCE	*/

/*	@(#)cg6.h 1.11 91/09/09 SMI	*/


/*
 * Gx register definitions, common to all environments.
 * Brooktree Color Table
 */

/*
 * DAC register offsets from base address. These offsets are
 * intended to be added to a pointer-to-int whose value is the
 * base address of the Lego memory mapped register area.
 *
 * When writing to the DACs, we write a word (to the word address) with
 * the value to be written replicated in the high and low bytes. The
 * h/w reason(s) for this incantation will settle down in the future.
 * An early h/w version used the low byte but future use is the
 * high byte, for compatability with other h/w.
 */

/* status and command registers */
/* chip input line C0 is address bit 2, C1 is address bit 3 */

/* specify color table palette index or chip register index */
const Xgl_usgn32 L_DAC_INDEX = 0x000 / sizeof(int);

/*
 * access palette color component, use three successive accesses
 * in the order <r, g, b>. The blue access will increment the
 * index and the next color triplet could be transferred
 * without explicitly loading it's address index.
 */
const Xgl_usgn32 L_DAC_PALETTE = 0x004 / sizeof(int);

/*
 * access chip register (see indices below).
 */
const Xgl_usgn32 L_DAC_REGISTER = 0x008 / sizeof(int);

/*
 * access overlay color component, use three successive accesses
 * in the order <r, g, b>. The blue access will increment the
 * index and the next color triplet could be transferred
 * without having to load it's address.
 */
const Xgl_usgn32 L_DAC_OVERLAY = 0x00C / sizeof(int);

/*
 * FBC Hardware Configuration registers.
 *
 */
const Xgl_usgn32 L_FHC_CONFIG = 0x000 / sizeof(int);

/*
 * chip register indices.
 */
const Xgl_usgn32 L_DAC_OVERLAY_C0 = 0;
const Xgl_usgn32 L_DAC_OVERLAY_C1 = 1;
const Xgl_usgn32 L_DAC_OVERLAY_C2 = 2;
const Xgl_usgn32 L_DAC_OVERLAY_C3 = 3;
const Xgl_usgn32 L_DAC_READMASK = 4;
const Xgl_usgn32 L_DAC_BLINKMASK = 5;
const Xgl_usgn32 L_DAC_CMD = 6;
const Xgl_usgn32 L_DAC_TEST = 7;

/*
 * DAC registers as a structure.
 */
struct l_dac {
	int	l_dac_index;
	int	l_dac_palette;
	int	l_dac_register;
	int	l_dac_overlay;
	};

#ifndef cg6var_DEFINED

/*
 * Lego register definitions, common to all environments.
 */

const unsigned int VBLANK_OCCURED = 0x80000;

/*
 * FBC register offsets from base address. These offsets are
 * intended to be added to a pointer-to-integer whose value is the
 * base address of the Lego memory mapped register area.
 */

/* status and command registers */
const Xgl_usgn32 L_FBC_STATUS = 0x010 / sizeof(int);
const Xgl_usgn32 L_FBC_DRAWSTATUS = 0x014 / sizeof(int);
const Xgl_usgn32 L_FBC_BLITSTATUS = 0x018 / sizeof(int);
const Xgl_usgn32 L_FBC_FONT = 0x01C / sizeof(int);

/* address registers */
/* writing a z-register just sets the corresponding z clip status bits */
const Xgl_usgn32 L_FBC_X0 = 0x080 / sizeof(int);
const Xgl_usgn32 L_FBC_Y0 = 0x084 / sizeof(int);
const Xgl_usgn32 L_FBC_Z0 = 0x088 / sizeof(int);
const Xgl_usgn32 L_FBC_COLOR0 = 0x08C / sizeof(int);
const Xgl_usgn32 L_FBC_X1 = 0x090 / sizeof(int);
const Xgl_usgn32 L_FBC_Y1 = 0x094 / sizeof(int);
const Xgl_usgn32 L_FBC_Z1 = 0x098 / sizeof(int);
const Xgl_usgn32 L_FBC_COLOR1 = 0x09C / sizeof(int);
const Xgl_usgn32 L_FBC_X2 = 0x0A0 / sizeof(int);
const Xgl_usgn32 L_FBC_Y2 = 0x0A4 / sizeof(int);
const Xgl_usgn32 L_FBC_Z2 = 0x0A8 / sizeof(int);
const Xgl_usgn32 L_FBC_COLOR2 = 0x0AC / sizeof(int);
const Xgl_usgn32 L_FBC_X3 = 0x0B0 / sizeof(int);
const Xgl_usgn32 L_FBC_Y3 = 0x0B4 / sizeof(int);
const Xgl_usgn32 L_FBC_Z3 = 0x0B8 / sizeof(int);
const Xgl_usgn32 L_FBC_COLOR3 = 0x0BC / sizeof(int);

/* raster offset registers */
const Xgl_usgn32 L_FBC_RASTEROFFX = 0x0C0 / sizeof(int);
const Xgl_usgn32 L_FBC_RASTEROFFY = 0x0C4 / sizeof(int);

/* autoincrement registers */
const Xgl_usgn32 L_FBC_AUTOINCX = 0x0D0 / sizeof(int);
const Xgl_usgn32 L_FBC_AUTOINCY = 0x0D4 / sizeof(int);

/* indexed address registers */

const Xgl_usgn32 L_FBC_IPOINTABSX = 0x800 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTABSY = 0x804 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTABSZ = 0x808 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTRELX = 0x810 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTRELY = 0x814 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTRELZ = 0x818 / sizeof(int);

const Xgl_usgn32 L_FBC_IPOINTCOLR = 0x830 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTCOLG = 0x834 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTCOLB = 0x838 / sizeof(int);
const Xgl_usgn32 L_FBC_IPOINTCOLA = 0x83C / sizeof(int);

const Xgl_usgn32 L_FBC_ILINEABSX = 0x840 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINEABSY = 0x844 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINEABSZ = 0x848 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINERELX = 0x850 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINERELY = 0x854 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINERELZ = 0x858 / sizeof(int);

const Xgl_usgn32 L_FBC_ILINECOLR = 0x870 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINECOLG = 0x874 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINECOLB = 0x878 / sizeof(int);
const Xgl_usgn32 L_FBC_ILINECOLA = 0x87C / sizeof(int);

const Xgl_usgn32 L_FBC_ITRIABSX = 0x880 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRIABSY = 0x884 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRIABSZ = 0x888 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRIRELX = 0x890 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRIRELY = 0x894 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRIRELZ = 0x898 / sizeof(int);

const Xgl_usgn32 L_FBC_ITRICOLR = 0x8B0 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRICOLG = 0x8B4 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRICOLB = 0x8B8 / sizeof(int);
const Xgl_usgn32 L_FBC_ITRICOLA = 0x8BC / sizeof(int);

const Xgl_usgn32 L_FBC_IQUADABSX = 0x8C0 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADABSY = 0x8C4 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADABSZ = 0x8C8 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADRELX = 0x8D0 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADRELY = 0x8D4 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADRELZ = 0x8D8 / sizeof(int);

const Xgl_usgn32 L_FBC_IQUADCOLR = 0x8F0 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADCOLG = 0x8F4 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADCOLB = 0x8F8 / sizeof(int);
const Xgl_usgn32 L_FBC_IQUADCOLA = 0x8FC / sizeof(int);

const Xgl_usgn32 L_FBC_IRECTABSX = 0x900 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTABSY = 0x904 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTABSZ = 0x908 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTRELX = 0x910 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTRELY = 0x914 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTRELZ = 0x918 / sizeof(int);

const Xgl_usgn32 L_FBC_IRECTCOLR = 0x930 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTCOLG = 0x934 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTCOLB = 0x938 / sizeof(int);
const Xgl_usgn32 L_FBC_IRECTCOLA = 0x93C / sizeof(int);

/* window registers */
const Xgl_usgn32 L_FBC_CLIPMINX = 0x0E0 / sizeof(int);
const Xgl_usgn32 L_FBC_CLIPMINY = 0x0E4 / sizeof(int);
const Xgl_usgn32 L_FBC_CLIPMAXX = 0x0F0 / sizeof(int);
const Xgl_usgn32 L_FBC_CLIPMAXY = 0x0F4 / sizeof(int);

/* clipcheck register */
const Xgl_usgn32 L_FBC_CLIPCHECK = 0x008 / sizeof(int);

/* attribute registers */
const Xgl_usgn32 L_FBC_FCOLOR = 0x100 / sizeof(int);
const Xgl_usgn32 L_FBC_BCOLOR = 0x104 / sizeof(int);
const Xgl_usgn32 L_FBC_RASTEROP = 0x108 / sizeof(int);
const Xgl_usgn32 L_FBC_PLANEMASK = 0x10C / sizeof(int);
const Xgl_usgn32 L_FBC_PIXELMASK = 0x110 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN0 = 0x120 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN1 = 0x124 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN2 = 0x128 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN3 = 0x12C / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN4 = 0x130 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN5 = 0x134 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN6 = 0x138 / sizeof(int);
const Xgl_usgn32 L_FBC_PATTERN7 = 0x13C / sizeof(int);
const Xgl_usgn32 L_FBC_PATTALIGN = 0x11C / sizeof(int);

/* miscellaneous register */
const Xgl_usgn32 L_FBC_MISC = 0x004 / sizeof(int);

/*
 * FBC CLIPCHECK register bits.
 */
const Xgl_usgn32 CLIP_MASK = 0x3;
const Xgl_usgn32 CLIP_IN = 0x0;
const Xgl_usgn32 CLIP_LT = 0x1;
const Xgl_usgn32 CLIP_GT = 0x2;
const Xgl_usgn32 CLIP_BACK = 0x3;

#define CLIP_X(bits, reg_num)	((bits) << (0+(2*(reg_num))))
#define CLIP_Y(bits, reg_num)	((bits) << (8+(2*(reg_num))))
#define CLIP_Z(bits, reg_num)	((bits) << (16+(2*(reg_num))))

/*
 * FBC STATUS, DRAWSTATUS, and BLITSTATUS register bits.
 */
const Xgl_usgn32 L_FBC_ACC_CLEAR = 0x80200000;	/* when writing STATUS */
const Xgl_usgn32 L_FBC_DRAW_EXCEPTION = 0x80000000;	/* when reading DRAWSTATUS */
const Xgl_usgn32 L_FBC_BLIT_EXCEPTION = 0x80000000;	/* when reading BLITSTATUS */
const Xgl_usgn32 L_FBC_TEC_EXCEPTION = 0x40000000;
const Xgl_usgn32 L_FBC_FULL	 = 0x20000000;
const Xgl_usgn32 L_FBC_BUSY	 = 0x10000000;
const Xgl_usgn32 L_FBC_UNSUPPORTED_ATTR = 0x02000000;
const Xgl_usgn32 L_FBC_HRMONO	 = 0x01000000;
const Xgl_usgn32 L_FBC_ACC_OVERFLOW = 0x00200000;
const Xgl_usgn32 L_FBC_ACC_PICK	 = 0x00100000;
const Xgl_usgn32 L_FBC_TEC_HIDDEN = 0x00040000;
const Xgl_usgn32 L_FBC_TEC_INTERSECT = 0x00020000;
const Xgl_usgn32 L_FBC_TEC_VISIBLE = 0x00010000;
const Xgl_usgn32 L_FBC_BLIT_HARDWARE = 0x00008000;
const Xgl_usgn32 L_FBC_BLIT_SOFTWARE = 0x00004000;
const Xgl_usgn32 L_FBC_BLIT_SRC_HID = 0x00002000;
const Xgl_usgn32 L_FBC_BLIT_SRC_INT = 0x00001000;
const Xgl_usgn32 L_FBC_BLIT_SRC_VIS = 0x00000800;
const Xgl_usgn32 L_FBC_BLIT_DST_HID = 0x00000400;
const Xgl_usgn32 L_FBC_BLIT_DST_INT = 0x00000200;
const Xgl_usgn32 L_FBC_BLIT_DST_VIS = 0x00000100;
const Xgl_usgn32 L_FBC_DRAW_HARDWARE = 0x00000010;
const Xgl_usgn32 L_FBC_DRAW_SOFTWARE = 0x00000008;
const Xgl_usgn32 L_FBC_DRAW_HIDDEN = 0x00000004;
const Xgl_usgn32 L_FBC_DRAW_INTERSECT = 0x00000002;
const Xgl_usgn32 L_FBC_DRAW_VISIBLE = 0x00000001;

/*
 * FBC RASTEROP register bits
 */
typedef enum {
	L_FBC_RASTEROP_PLANE_IGNORE, L_FBC_RASTEROP_PLANE_ZEROES,
	L_FBC_RASTEROP_PLANE_ONES, L_FBC_RASTEROP_PLANE_MASK
	} l_fbc_rasterop_plane_t;

typedef enum {
	L_FBC_RASTEROP_PIXEL_IGNORE, L_FBC_RASTEROP_PIXEL_ZEROES,
	L_FBC_RASTEROP_PIXEL_ONES, L_FBC_RASTEROP_PIXEL_MASK
	} l_fbc_rasterop_pixel_t;

typedef enum {
	L_FBC_RASTEROP_PATTERN_IGNORE, L_FBC_RASTEROP_PATTERN_ZEROES,
	L_FBC_RASTEROP_PATTERN_ONES, L_FBC_RASTEROP_PATTERN_MASK
	} l_fbc_rasterop_patt_t;

typedef enum {
	L_FBC_RASTEROP_POLYG_IGNORE, L_FBC_RASTEROP_POLYG_OVERLAP,
	L_FBC_RASTEROP_POLYG_NONOVERLAP, L_FBC_RASTEROP_POLYG_ILLEGAL
	} l_fbc_rasterop_polyg_t;

typedef enum {
	L_FBC_RASTEROP_ATTR_IGNORE, L_FBC_RASTEROP_ATTR_UNSUPP,
	L_FBC_RASTEROP_ATTR_SUPP, L_FBC_RASTEROP_ATTR_ILLEGAL
	} l_fbc_rasterop_attr_t;

typedef enum {
	L_FBC_RASTEROP_RAST_BOOL, L_FBC_RASTEROP_RAST_LINEAR
	} l_fbc_rasterop_rast_t;

typedef enum {
	L_FBC_RASTEROP_PLOT_PLOT, L_FBC_RASTEROP_PLOT_UNPLOT
	} l_fbc_rasterop_plot_t;

struct l_fbc_rasterop {
	l_fbc_rasterop_plane_t	l_fbc_rasterop_plane : 2; /* plane mask */
	l_fbc_rasterop_pixel_t	l_fbc_rasterop_pixel : 2; /* pixel mask */
	l_fbc_rasterop_patt_t	l_fbc_rasterop_patt : 2;  /* pattern mask */
	l_fbc_rasterop_polyg_t	l_fbc_rasterop_polyg : 2; /* polygon draw */
	l_fbc_rasterop_attr_t	l_fbc_rasterop_attr : 2;  /* attribute select */
	unsigned	: 4;				  /* not used */
	l_fbc_rasterop_rast_t	l_fbc_rasterop_rast : 1;  /* rasterop mode */
	l_fbc_rasterop_plot_t	l_fbc_rasterop_plot : 1;  /* plot/unplot mode */
	unsigned	l_fbc_rasterop_rop11: 4; /* rasterop for f==1, b==1 */
	unsigned	l_fbc_rasterop_rop10: 4; /* rasterop for f==1, b==0 */
	unsigned	l_fbc_rasterop_rop01: 4; /* rasterop for f==0, b==1 */
	unsigned	l_fbc_rasterop_rop00: 4; /* rasterop for f==0, b==0 */
	};

/*
 * FBC PATTALIGN register bits
 */
struct  l_fbc_pattalign {
	unsigned	: 12;				/* not used */
	unsigned l_fbc_pattalign_alignx : 4;		/* x alignment */
	unsigned	: 12;				/* not used */
	unsigned l_fbc_pattalign_aligny : 4;		/* y alignment */
	};

/*
 * FBC MISC register bits
 */
typedef enum {
	L_FBC_MISC_BLIT_IGNORE, L_FBC_MISC_BLIT_NOSRC, L_FBC_MISC_BLIT_SRC,
	L_FBC_MISC_BLIT_ILLEGAL
	} l_fbc_misc_blit_t;

typedef enum {
	L_FBC_MISC_DATA_IGNORE, L_FBC_MISC_DATA_COLOR8, L_FBC_MISC_DATA_COLOR1,
	L_FBC_MISC_DATA_HRMONO
	} l_fbc_misc_data_t;

typedef enum {
	L_FBC_MISC_DRAW_IGNORE, L_FBC_MISC_DRAW_RENDER, L_FBC_MISC_DRAW_PICK,
	L_FBC_MISC_DRAW_ILLEGAL
	} l_fbc_misc_draw_t;

typedef enum {
	L_FBC_MISC_BWRITE0_IGNORE, L_FBC_MISC_BWRITE0_ENABLE,
	L_FBC_MISC_BWRITE0_DISABLE, L_FBC_MISC_BWRITE0_ILLEGAL
	} l_fbc_misc_bwrite0_t;

typedef enum {
	L_FBC_MISC_BWRITE1_IGNORE, L_FBC_MISC_BWRITE1_ENABLE,
	L_FBC_MISC_BWRITE1_DISABLE, L_FBC_MISC_BWRITE1_ILLEGAL
	} l_fbc_misc_bwrite1_t;

typedef enum {
	L_FBC_MISC_BREAD_IGNORE, L_FBC_MISC_BREAD_0, L_FBC_MISC_BREAD_1,
	L_FBC_MISC_BREAD_ILLEGAL
	} l_fbc_misc_bread_t;

typedef enum {
	L_FBC_MISC_BDISP_IGNORE, L_FBC_MISC_BDISP_0, L_FBC_MISC_BDISP_1,
	L_FBC_MISC_BDISP_ILLEGAL
	} l_fbc_misc_bdisp_t;

typedef enum {
        L_FBC_MISC_FLIPB_IGNORE, L_FBC_MISC_FLIPB_FLIP
        } l_fbc_misc_flipb_t;

typedef enum {
        L_FBC_MISC_FLIPP_IDLE, L_FBC_MISC_FLIPP_WAITING
        } l_fbc_misc_flipp_t;

typedef enum {
        L_FBC_MISC_WIN_T_SINGLE, L_FBC_MISC_WIN_T_DOUBLE,
	L_FBC_MISC_WIN_T_IGNORE, L_FBC_MISC_WIN_T_ILLEGAL
        } l_fbc_misc_win_t_t;

struct l_fbc_misc { //updated for Gx
	unsigned	: 10;			/* not used */
	l_fbc_misc_blit_t	l_fbc_misc_blit : 2;	/* blit src check */
	unsigned	l_fbc_misc_vblank : 1;	/* 1 == VBLANK has occured */
	l_fbc_misc_data_t	l_fbc_misc_data : 2;	/* Color mode select  */
	l_fbc_misc_draw_t	l_fbc_misc_draw : 2;	/* Render/Pick mode  */
	l_fbc_misc_bwrite0_t	l_fbc_misc_bwrite0 : 2;	/* buffer 0 write */
	l_fbc_misc_bwrite1_t	l_fbc_misc_bwrite1 : 2;	/* buffer 1 write */
	l_fbc_misc_bread_t	l_fbc_misc_bread : 2;	/* read enable	  */
	l_fbc_misc_bdisp_t	l_fbc_misc_bdisp : 2;	/* display enable  */
	unsigned	l_fbc_misc_index_mod : 1;	/* modify index  */
	unsigned	l_fbc_misc_index : 2;		/* index	  */
	unsigned	: 4;				/* not used */
	};

struct l_fbc_misc_lsc { //updated for single chip Gx
	unsigned	: 6;			/* not used */
	l_fbc_misc_flipb_t	l_fbc_misc_flipb: 1;	/* flip buffer (GX+) 25 */
	l_fbc_misc_flipp_t	l_fbc_misc_flipp: 1;	/* flip pending (GX+) 24 */
	l_fbc_misc_win_t_t	l_fbc_misc_win_t: 2;    /* window type (GX+) 23-22 */
	l_fbc_misc_blit_t	l_fbc_misc_blit : 2;	/* blit src check 21-20 */
	unsigned	l_fbc_misc_vblank : 1;	/* 1 == VBLANK has occured 19 */
	l_fbc_misc_data_t	l_fbc_misc_data : 2;	/* Color mode select 18-17 */
	l_fbc_misc_draw_t	l_fbc_misc_draw : 2;	/* Render/Pick mode  16-15*/
	unsigned	: 1;			/* not used 14 */
	l_fbc_misc_bread_t	l_fbc_misc_bread : 2;	/* read enable 13-12 */
	l_fbc_misc_bwrite0_t	l_fbc_misc_bwrite0 : 2;	/* buffer 0 write 11-10 */
	l_fbc_misc_bwrite1_t	l_fbc_misc_bwrite1 : 2;	/* buffer 1 write 9-8 */
	unsigned	: 1;			/* not used 7 */
	unsigned	l_fbc_misc_index_mod : 1;	/* modify index 6 */
	unsigned	l_fbc_misc_index : 2;		/* index 5-4 */
	unsigned	: 4;				/* not used 0-3 */
	};

typedef unsigned int Bit; //for bit fields

union MiscReg { //union for getting and setting misc registers on Gx
    struct l_fbc_misc gx; //misc register fields for multi chip Gx
    struct l_fbc_misc_lsc gx_lsc; //misc register fields for single chip Gx
    Xgl_usgn32 value; //complete value
};

/*
 * FBC registers defined as a structure.
 */
struct l_fbc {
	int	l_fbc_pad_0[1-0];
	struct l_fbc_misc	l_fbc_misc;		/* 1 */
	int	l_fbc_clipcheck;			/* 2 */
	int	l_fbc_pad_3[4-3];
	int	l_fbc_status;				/* 4 */
	int	l_fbc_drawstatus;			/* 5 */
	int	l_fbc_blitstatus;			/* 6 */
	int	l_fbc_font;				/* 7 */
	int	l_fbc_pad_8[32-8];
	int	l_fbc_x0;				/* 32 */
	int	l_fbc_y0;				/* 33 */
	int	l_fbc_z0;				/* 34 */
	int	l_fbc_color0;				/* 35 */
	int	l_fbc_x1;				/* 36 */
	int	l_fbc_y1;				/* 37 */
	int	l_fbc_z1;				/* 38 */
	int	l_fbc_color1;				/* 39 */
	int	l_fbc_x2;				/* 40 */
	int	l_fbc_y2;				/* 41 */
	int	l_fbc_z2;				/* 42 */
	int	l_fbc_color2;				/* 43 */
	int	l_fbc_x3;				/* 44 */
	int	l_fbc_y3;				/* 45 */
	int	l_fbc_z3;				/* 46 */
	int	l_fbc_color3;				/* 47 */
	int	l_fbc_rasteroffx;			/* 48 */
	int	l_fbc_rasteroffy;			/* 49 */
	int	l_fbc_pad_50[52-50];
	int	l_fbc_autoincx;				/* 52 */
	int	l_fbc_autoincy;				/* 53 */
	int	l_fbc_pad_54[56-54];
	int	l_fbc_clipminx;				/* 56 */
	int	l_fbc_clipminy;				/* 57 */
	int	l_fbc_pad_58[60-58];
	int	l_fbc_clipmaxx;				/* 60 */
	int	l_fbc_clipmaxy;				/* 61 */
	int	l_fbc_pad_62[64-62];
	int	l_fbc_fcolor;				/* 64 */
	int	l_fbc_bcolor;				/* 65 */
	struct l_fbc_rasterop	l_fbc_rasterop;		/* 66 */
	int	l_fbc_planemask;			/* 67 */
	int	l_fbc_pixelmask;			/* 68 */
	int	l_fbc_pad1_69[71-69];
	struct l_fbc_pattalign	l_fbc_pattalign;	/* 71 */
	int	l_fbc_pattern0;				/* 72 */
	int	l_fbc_pattern1;				/* 73 */
	int	l_fbc_pattern2;				/* 74 */
	int	l_fbc_pattern3;				/* 75 */
	int	l_fbc_pattern4;				/* 76 */
	int	l_fbc_pattern5;				/* 77 */
	int	l_fbc_pattern6;				/* 78 */
	int	l_fbc_pattern7;				/* 79 */
	int	l_fbc_pad_80[512-80];
	int	l_fbc_ipointabsx;			/* 512 */
	int	l_fbc_ipointabsy;			/* 513 */
	int	l_fbc_ipointabsz;			/* 514 */
	int	l_fbc_pad_515[516-515];
	int	l_fbc_ipointrelx;			/* 516 */
	int	l_fbc_ipointrely;			/* 517 */
	int	l_fbc_ipointrelz;			/* 518 */
	int	l_fbc_pad_519[524-519];
	int	l_fbc_ipointcolr;			/* 524 */
	int	l_fbc_ipointcolg;			/* 525 */
	int	l_fbc_ipointcolb;			/* 526 */
	int	l_fbc_ipointcola;			/* 527 */
	int	l_fbc_ilineabsx;			/* 528 */
	int	l_fbc_ilineabsy;			/* 529 */
	int	l_fbc_ilineabsz;			/* 530 */
	int	l_fbc_pad_521[532-531];
	int	l_fbc_ilinerelx;			/* 532 */
	int	l_fbc_ilinerely;			/* 533 */
	int	l_fbc_ilinerelz;			/* 534 */
	int	l_fbc_pad_535[540-535];
	int	l_fbc_ilinecolr;			/* 540 */
	int	l_fbc_ilinecolg;			/* 541 */
	int	l_fbc_ilinecolb;			/* 542 */
	int	l_fbc_ilinecola;			/* 543 */
	int	l_fbc_itriabsx;				/* 544 */
	int	l_fbc_itriabsy;				/* 545 */
	int	l_fbc_itriabsz;				/* 546 */
	int	l_fbc_pad_547[548-547];
	int	l_fbc_itrirelx;				/* 548 */
	int	l_fbc_itrirely;				/* 549 */
	int	l_fbc_itrirelz;				/* 550 */
	int	l_fbc_pad_551[556-551];
	int	l_fbc_itricolr;				/* 556 */
	int	l_fbc_itricolg;				/* 557 */
	int	l_fbc_itricolb;				/* 558 */
	int	l_fbc_itricola;				/* 559 */
	int	l_fbc_iquadabsx;			/* 560 */
	int	l_fbc_iquadabsy;			/* 561 */
	int	l_fbc_iquadabsz;			/* 562 */
	int	l_fbc_pad_563[564-563];
	int	l_fbc_iquadrelx;			/* 564 */
	int	l_fbc_iquadrely;			/* 565 */
	int	l_fbc_iquadrelz;			/* 566 */
	int	l_fbc_pad_567[572-567];
	int	l_fbc_iquadcolr;			/* 572 */
	int	l_fbc_iquadcolg;			/* 573 */
	int	l_fbc_iquadcolb;			/* 574 */
	int	l_fbc_iquadcola;			/* 575 */
	int	l_fbc_irectabsx;			/* 576 */
	int	l_fbc_irectabsy;			/* 577 */
	int	l_fbc_irectabsz;			/* 578 */
	int	l_fbc_pad_579[580-579];
	int	l_fbc_irectrelx;			/* 580 */
	int	l_fbc_irectrely;			/* 581 */
	int	l_fbc_irectrelz;			/* 582 */
	int	l_fbc_pad_583[588-583];
	int	l_fbc_irectcolr;			/* 588 */
	int	l_fbc_irectcolg;			/* 589 */
	int	l_fbc_irectcolb;			/* 590 */
	int	l_fbc_irectcola;			/* 591 */
	};

/*
 * FBC Hardware Configuration registers.
 *
 * Hardware register offsets from base address. These offsets are
 * intended to be added to a pointer-to-integer whose value is the
 * base address of the Lego memory mapped register area.
 */

/*
 * FHC CONFIG register bits
 */
typedef enum {
	L_FHC_CONFIG_RES_1024, L_FHC_CONFIG_RES_1152, L_FHC_CONFIG_RES_1280,
	L_FHC_CONFIG_RES_1600
	} l_fhc_config_res_t;

typedef enum {
	L_FHC_CONFIG_CPU_SPARC, L_FHC_CONFIG_CPU_68020, L_FHC_CONFIG_CPU_80386,
	L_FHC_CONFIG_CPU_80386_1
	} l_fhc_config_cpu_t;

struct l_fhc_config {
	unsigned	l_fhc_config_fb_id : 8;		/* frame buffer ID # */
	unsigned	l_fhc_config_version : 4;	/* chip version #   */
	unsigned	l_fhc_config_frop : 1;		/* fast rop enable  */
	unsigned	l_fhc_config_row : 1;		/* row cache enable */
	unsigned	: 1;				/* not used */
	unsigned	l_fhc_config_dst : 1;		/* dst cache enable */
	unsigned	l_fhc_config_reset : 1;		/* 1 == reset	    */
	unsigned	: 2;				/* not used */
	l_fhc_config_res_t	l_fhc_config_resolution : 2;/* resolution   */
	l_fhc_config_cpu_t	l_fhc_config_cpu : 2;	/* host cpu type  */
	unsigned	l_fhc_config_tests_mod : 1;	/* modify tests     */
	unsigned	l_fhc_config_testy : 4;
	unsigned	l_fhc_config_testx : 4;
	};

/*
 * define FHC registers as a structure.
 */
struct l_fhc {
	struct l_fhc_config	l_fhc_config;
	};

/*
 * Lego P4 bus interface sizes and physical addresses.
 */

#ifdef sparc

/* 4/110 */
#define L_P4_BASE		0xFB000000
#define L_MAP_DEVICE	"/dev/mbio"

#else

#define L_P4_BASE		0xFF000000
#define L_MAP_DEVICE	"/dev/mbmem"

#endif 

#define L_DAC_BYTES	sizeof(struct l_dac)
#define L_DAC_ADDR	(L_P4_BASE + 0x00200000)

#define L_FBC_BYTES	sizeof(struct l_fbc)
#define L_FBC_ADDR_1_0	(L_P4_BASE + 0x00300000)
#define L_FBC_ADDR_1_1	(L_P4_BASE + 0x00700000)

#define L_EPROM_BYTES	(1024*16*4)
#define L_EPROM_ADDR	(L_P4_BASE + 0x00380000)

#define L_FHC_BYTES	sizeof(struct l_fhc)
#define L_FHC_ADDR_1_0	(L_P4_BASE + 0x00500000)
#define L_FHC_ADDR_1_1	(L_P4_BASE + 0x00300000)

#define L_THC_BYTES	sizeof(struct l_thc)
#define L_THC_ADDR_1_0	(L_P4_BASE + 0x00580000)
#define L_THC_ADDR_1_1	(L_FHC_ADDR_1_1 + 0x1000)

#define L_TEC_BYTES	sizeof(struct l_tec)
#define L_TEC_ADDR_1_0	(L_P4_BASE + 0x00700000)
#define L_TEC_ADDR_1_1	(L_FBC_ADDR_1_1 + 0x1000)

#define L_DFB_BYTES	(1152*900)
#define L_DFB_ADDR	(L_P4_BASE + 0x00800000)

/*
 * use Lego direct-access registers in the pixwin environment.
 *
 * generic save and restore Lego registers.
 */

const Xgl_usgn32 NUM_FBC_REGS = 33;

const Xgl_usgn32 NUM_TEC_DATA_REGS = 64;

struct lego_tec_save {
	int	s_mv;
	int	s_vdc;
	int	s_clip;
	int	s_intrnl0[NUM_TEC_DATA_REGS];
	int	s_intrnl1[NUM_TEC_DATA_REGS];
	};

/*
 * TEC register offsets from base address. These offsets are
 * intended to be added to a pointer-to-integer whose value is the
 * base address of the Lego memory mapped register area.
 */

typedef double TEC_DATA;	/* type for DATA00 - 63 */
/* base for transform data registers */

const Xgl_usgn32 L_TEC_HCMISC = 0x098/sizeof(int);

const Xgl_usgn32 L_TEC_DATA_BASE = 0x100/sizeof(int);
const Xgl_usgn32 L_TEC_DATA00 = 0x100/sizeof(int);
const Xgl_usgn32 L_TEC_DATA01 = 0x104/sizeof(int);
const Xgl_usgn32 L_TEC_DATA02 = 0x108/sizeof(int);
const Xgl_usgn32 L_TEC_DATA03 = 0x10C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA04 = 0x110/sizeof(int);
const Xgl_usgn32 L_TEC_DATA05 = 0x114/sizeof(int);
const Xgl_usgn32 L_TEC_DATA06 = 0x118/sizeof(int);
const Xgl_usgn32 L_TEC_DATA07 = 0x11C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA08 = 0x120/sizeof(int);
const Xgl_usgn32 L_TEC_DATA09 = 0x124/sizeof(int);
const Xgl_usgn32 L_TEC_DATA10 = 0x128/sizeof(int);
const Xgl_usgn32 L_TEC_DATA11 = 0x12C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA12 = 0x130/sizeof(int);
const Xgl_usgn32 L_TEC_DATA13 = 0x134/sizeof(int);
const Xgl_usgn32 L_TEC_DATA14 = 0x138/sizeof(int);
const Xgl_usgn32 L_TEC_DATA15 = 0x13C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA16 = 0x140/sizeof(int);
const Xgl_usgn32 L_TEC_DATA17 = 0x144/sizeof(int);
const Xgl_usgn32 L_TEC_DATA18 = 0x148/sizeof(int);
const Xgl_usgn32 L_TEC_DATA19 = 0x14C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA20 = 0x150/sizeof(int);
const Xgl_usgn32 L_TEC_DATA21 = 0x154/sizeof(int);
const Xgl_usgn32 L_TEC_DATA22 = 0x158/sizeof(int);
const Xgl_usgn32 L_TEC_DATA23 = 0x15C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA24 = 0x160/sizeof(int);
const Xgl_usgn32 L_TEC_DATA25 = 0x164/sizeof(int);
const Xgl_usgn32 L_TEC_DATA26 = 0x168/sizeof(int);
const Xgl_usgn32 L_TEC_DATA27 = 0x16C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA28 = 0x170/sizeof(int);
const Xgl_usgn32 L_TEC_DATA29 = 0x174/sizeof(int);
const Xgl_usgn32 L_TEC_DATA30 = 0x178/sizeof(int);
const Xgl_usgn32 L_TEC_DATA31 = 0x17C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA32 = 0x180/sizeof(int);
const Xgl_usgn32 L_TEC_DATA33 = 0x184/sizeof(int);
const Xgl_usgn32 L_TEC_DATA34 = 0x188/sizeof(int);
const Xgl_usgn32 L_TEC_DATA35 = 0x18C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA36 = 0x190/sizeof(int);
const Xgl_usgn32 L_TEC_DATA37 = 0x194/sizeof(int);
const Xgl_usgn32 L_TEC_DATA38 = 0x198/sizeof(int);
const Xgl_usgn32 L_TEC_DATA39 = 0x19C/sizeof(int);
const Xgl_usgn32 L_TEC_DATA40 = 0x1A0/sizeof(int);
const Xgl_usgn32 L_TEC_DATA41 = 0x1A4/sizeof(int);
const Xgl_usgn32 L_TEC_DATA42 = 0x1A8/sizeof(int);
const Xgl_usgn32 L_TEC_DATA43 = 0x1AC/sizeof(int);
const Xgl_usgn32 L_TEC_DATA44 = 0x1B0/sizeof(int);
const Xgl_usgn32 L_TEC_DATA45 = 0x1B4/sizeof(int);
const Xgl_usgn32 L_TEC_DATA46 = 0x1B8/sizeof(int);
const Xgl_usgn32 L_TEC_DATA47 = 0x1BC/sizeof(int);
const Xgl_usgn32 L_TEC_DATA48 = 0x1C0/sizeof(int);
const Xgl_usgn32 L_TEC_DATA49 = 0x1C4/sizeof(int);
const Xgl_usgn32 L_TEC_DATA50 = 0x1C8/sizeof(int);
const Xgl_usgn32 L_TEC_DATA51 = 0x1CC/sizeof(int);
const Xgl_usgn32 L_TEC_DATA52 = 0x1D0/sizeof(int);
const Xgl_usgn32 L_TEC_DATA53 = 0x1D4/sizeof(int);
const Xgl_usgn32 L_TEC_DATA54 = 0x1D8/sizeof(int);
const Xgl_usgn32 L_TEC_DATA55 = 0x1DC/sizeof(int);
const Xgl_usgn32 L_TEC_DATA56 = 0x1E0/sizeof(int);
const Xgl_usgn32 L_TEC_DATA57 = 0x1E4/sizeof(int);
const Xgl_usgn32 L_TEC_DATA58 = 0x1E8/sizeof(int);
const Xgl_usgn32 L_TEC_DATA59 = 0x1EC/sizeof(int);
const Xgl_usgn32 L_TEC_DATA60 = 0x1F0/sizeof(int);
const Xgl_usgn32 L_TEC_DATA61 = 0x1F4/sizeof(int);
const Xgl_usgn32 L_TEC_DATA62 = 0x1F8/sizeof(int);
const Xgl_usgn32 L_TEC_DATA63 = 0x1FC/sizeof(int);


/* matrix registers */

const Xgl_usgn32 L_TEC_MV_MATRIX = 0x000/sizeof(int);
const Xgl_usgn32 L_TEC_CLIPCHECK = 0x004/sizeof(int);
const Xgl_usgn32 L_TEC_VDC_MATRIX = 0x008/sizeof(int);

/* command register */

const Xgl_usgn32 L_TEC_COMMAND1 = 0x0010/sizeof(int);
const Xgl_usgn32 L_TEC_COMMAND2 = 0x0014/sizeof(int);
const Xgl_usgn32 L_TEC_COMMAND3 = 0x0018/sizeof(int);
const Xgl_usgn32 L_TEC_COMMAND4 = 0x001c/sizeof(int);

/* integer indexed address registers */

const Xgl_usgn32 L_TEC_IPOINTABSX = 0x800 / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTABSY = 0x804 / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTABSZ = 0x808 / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTABSW = 0x80C / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTRELX = 0x810 / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTRELY = 0x814 / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTRELZ = 0x818 / sizeof(int);
const Xgl_usgn32 L_TEC_IPOINTRELW = 0x81C / sizeof(int);

const Xgl_usgn32 L_TEC_ILINEABSX = 0x840 / sizeof(int);
const Xgl_usgn32 L_TEC_ILINEABSY = 0x844 / sizeof(int);
const Xgl_usgn32 L_TEC_ILINEABSZ = 0x848 / sizeof(int);
const Xgl_usgn32 L_TEC_ILINEABSW = 0x84C / sizeof(int);
const Xgl_usgn32 L_TEC_ILINERELX = 0x850 / sizeof(int);
const Xgl_usgn32 L_TEC_ILINERELY = 0x854 / sizeof(int);
const Xgl_usgn32 L_TEC_ILINERELZ = 0x858 / sizeof(int);
const Xgl_usgn32 L_TEC_ILINERELW = 0x85C / sizeof(int);

const Xgl_usgn32 L_TEC_ITRIABSX = 0x880 / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIABSY = 0x884 / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIABSZ = 0x888 / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIABSW = 0x88C / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIRELX = 0x890 / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIRELY = 0x894 / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIRELZ = 0x898 / sizeof(int);
const Xgl_usgn32 L_TEC_ITRIRELW = 0x89C / sizeof(int);

const Xgl_usgn32 L_TEC_IQUADABSX = 0x8C0 / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADABSY = 0x8C4 / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADABSZ = 0x8C8 / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADABSW = 0x8CC / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADRELX = 0x8D0 / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADRELY = 0x8D4 / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADRELZ = 0x8D8 / sizeof(int);
const Xgl_usgn32 L_TEC_IQUADRELW = 0x8DC / sizeof(int);

const Xgl_usgn32 L_TEC_IRECTABSX = 0x900 / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTABSY = 0x904 / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTABSZ = 0x908 / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTABSW = 0x90C / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTRELX = 0x910 / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTRELY = 0x914 / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTRELZ = 0x918 / sizeof(int);
const Xgl_usgn32 L_TEC_IRECTRELW = 0x91C / sizeof(int);

/* fixed point indexed address registers */

const Xgl_usgn32 L_TEC_BPOINTABSX = 0xA00 / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTABSY = 0xA04 / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTABSZ = 0xA08 / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTABSW = 0xA0C / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTRELX = 0xA10 / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTRELY = 0xA14 / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTRELZ = 0xA18 / sizeof(int);
const Xgl_usgn32 L_TEC_BPOINTRELW = 0xA1C / sizeof(int);

const Xgl_usgn32 L_TEC_BLINEABSX = 0xA40 / sizeof(int);
const Xgl_usgn32 L_TEC_BLINEABSY = 0xA44 / sizeof(int);
const Xgl_usgn32 L_TEC_BLINEABSZ = 0xA48 / sizeof(int);
const Xgl_usgn32 L_TEC_BLINEABSW = 0xA4C / sizeof(int);
const Xgl_usgn32 L_TEC_BLINERELX = 0xA50 / sizeof(int);
const Xgl_usgn32 L_TEC_BLINERELY = 0xA54 / sizeof(int);
const Xgl_usgn32 L_TEC_BLINERELZ = 0xA58 / sizeof(int);
const Xgl_usgn32 L_TEC_BLINERELW = 0xA5C / sizeof(int);

const Xgl_usgn32 L_TEC_BTRIABSX = 0xA80 / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIABSY = 0xA84 / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIABSZ = 0xA88 / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIABSW = 0xA8C / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIRELX = 0xA90 / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIRELY = 0xA94 / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIRELZ = 0xA98 / sizeof(int);
const Xgl_usgn32 L_TEC_BTRIRELW = 0xA9C / sizeof(int);

const Xgl_usgn32 L_TEC_BQUADABSX = 0xAC0 / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADABSY = 0xAC4 / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADABSZ = 0xAC8 / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADABSW = 0xACC / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADRELX = 0xAD0 / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADRELY = 0xAD4 / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADRELZ = 0xAD8 / sizeof(int);
const Xgl_usgn32 L_TEC_BQUADRELW = 0xADC / sizeof(int);

const Xgl_usgn32 L_TEC_BRECTABSX = 0xB00 / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTABSY = 0xB04 / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTABSZ = 0xB08 / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTABSW = 0xB0C / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTRELX = 0xB10 / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTRELY = 0xB14 / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTRELZ = 0xB18 / sizeof(int);
const Xgl_usgn32 L_TEC_BRECTRELW = 0xB1C / sizeof(int);

/* floating point indexed address registers */

const Xgl_usgn32 L_TEC_FPOINTABSX = 0xC00 / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTABSY = 0xC04 / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTABSZ = 0xC08 / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTABSW = 0xC0C / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTRELX = 0xC10 / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTRELY = 0xC14 / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTRELZ = 0xC18 / sizeof(int);
const Xgl_usgn32 L_TEC_FPOINTRELW = 0xC1C / sizeof(int);

const Xgl_usgn32 L_TEC_FLINEABSX = 0xC40 / sizeof(int);
const Xgl_usgn32 L_TEC_FLINEABSY = 0xC44 / sizeof(int);
const Xgl_usgn32 L_TEC_FLINEABSZ = 0xC48 / sizeof(int);
const Xgl_usgn32 L_TEC_FLINEABSW = 0xC4C / sizeof(int);
const Xgl_usgn32 L_TEC_FLINERELX = 0xC50 / sizeof(int);
const Xgl_usgn32 L_TEC_FLINERELY = 0xC54 / sizeof(int);
const Xgl_usgn32 L_TEC_FLINERELZ = 0xC58 / sizeof(int);
const Xgl_usgn32 L_TEC_FLINERELW = 0xC5C / sizeof(int);

const Xgl_usgn32 L_TEC_FTRIABSX = 0xC80 / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIABSY = 0xC84 / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIABSZ = 0xC88 / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIABSW = 0xC8C / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIRELX = 0xC90 / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIRELY = 0xC94 / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIRELZ = 0xC98 / sizeof(int);
const Xgl_usgn32 L_TEC_FTRIRELW = 0xC9C / sizeof(int);

const Xgl_usgn32 L_TEC_FQUADABSX = 0xCC0 / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADABSY = 0xCC4 / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADABSZ = 0xCC8 / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADABSW = 0xCCC / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADRELX = 0xCD0 / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADRELY = 0xCD4 / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADRELZ = 0xCD8 / sizeof(int);
const Xgl_usgn32 L_TEC_FQUADRELW = 0xCDC / sizeof(int);

const Xgl_usgn32 L_TEC_FRECTABSX = 0xD00 / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTABSY = 0xD04 / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTABSZ = 0xD08 / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTABSW = 0xD0C / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTRELX = 0xD10 / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTRELY = 0xD14 / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTRELZ = 0xD18 / sizeof(int);
const Xgl_usgn32 L_TEC_FRECTRELW = 0xD1C / sizeof(int);

/* 
 * Generic unsigned types for bit fields
 */

typedef enum {
  L_TEC_UNUSED = 0
  } l_tec_unused_t;

/* 
 * typedefs for entering index registers
 */
typedef enum {		/* coordinate type of {point,line,etc} */
  L_TEC_X = 0, L_TEC_Y = 1, L_TEC_Z = 2, L_TEC_W = 3, /* used as index to store index writes in tec_data array*/
  L_TEC_X_MV = 4, L_TEC_Y_MV = 5, L_TEC_Z_MV = 6, L_TEC_W_MV = 7, /* used as index to store xform results */
  L_TEC_X_VDC = 8, L_TEC_Y_VDC = 9, L_TEC_Z_VDC = 10, /* used as index to store VDC multiply results */
  L_TEC_SCRATCH = 11		/* scratch register */
  } l_tec_coord_t;

typedef enum {			/* index coordinate type */
  L_TEC_INT = 0, L_TEC_FRAC = 1, L_TEC_FLOAT = 2
  } l_tec_type_t;

typedef enum {			/* index object type */
  L_TEC_POINT = 0, L_TEC_LINE = 1, L_TEC_TRI = 2, L_TEC_QUAD = 3, L_TEC_RECT = 4
  } l_tec_object_t;

typedef enum {
  L_TEC_ABS = 0, L_TEC_REL = 1
  } l_tec_mode_t;


/*
 * TEC MV_MATRIX register bits.
 */

typedef enum {
  L_TEC_MV_DIV_OFF = 0,   L_TEC_MV_DIV_ON = 1
  } l_tec_mv_div_t;

typedef enum {
  L_TEC_MV_AUTO_OFF = 0,   L_TEC_MV_AUTO_ON = 1
  } l_tec_mv_auto_t;
 
typedef enum {
  L_TEC_MV_H_FALSE = 0, L_TEC_MV_H_TRUE = 1
  } l_tec_mv_h_t;

typedef enum {
  L_TEC_MV_Z_FALSE = 0, L_TEC_MV_Z_TRUE = 1
  } l_tec_mv_z_t;

typedef enum {
  L_TEC_MV_I3 = 0, L_TEC_MV_I4 = 1
  } l_tec_mv_i_t;

typedef enum {
  L_TEC_MV_J1 = 0, L_TEC_MV_J2 = 1, L_TEC_MV_J3 = 2, L_TEC_MV_J4 = 3
  } l_tec_mv_j_t;

typedef struct l_tec_mv {
  l_tec_unused_t 	l_tec_mv_unused1	:16;	/* NOT USED */
  l_tec_mv_div_t	l_tec_mv_div 		: 1;	/* divide enable */
  l_tec_mv_auto_t	l_tec_mv_autoload 	: 1;	/* autoload enable */
  l_tec_mv_h_t		l_tec_mv_h 		: 1;	/* point size */
  l_tec_mv_z_t		l_tec_mv_z 		: 1;	/* point size */
  l_tec_unused_t	l_tec_mv_unused2	: 1;	/* NOT USED */
  l_tec_mv_i_t		l_tec_mv_i 		: 1;	/* matrix rows */
  l_tec_mv_j_t		l_tec_mv_j 		: 2;	/* matrix columns */
  l_tec_unused_t	l_tec_mv_unused3	: 2;	/* NOT USED */
  unsigned		l_tec_mv_index 		: 6;	/* matrix start data reg. */
} l_tec_mv_t;

/*
 * TEC CLIPCHECK bits.
 */

typedef enum { 
  L_TEC_EXCEPTION_OFF = 0, L_TEC_EXCEPTION_ON= 1
  } l_tec_clip_exception_t;

typedef enum {
  L_TEC_HIDDEN_OFF = 0, L_TEC_HIDDEN_ON = 1 
  } l_tec_clip_hidden_t;

typedef enum {
  L_TEC_INTERSECT_OFF = 0, L_TEC_INTERSECT_ON = 1 
  } l_tec_clip_intersect_t;

typedef enum {
  L_TEC_VISIBLE_OFF = 0, L_TEC_VISIBLE_ON = 1 
  } l_tec_clip_visible_t;

typedef enum {
  L_TEC_ACC_BACKSIDE_FALSE = 0,   L_TEC_ACC_BACKSIDE_TRUE = 1
  } l_tec_clip_acc_backside_t;

typedef enum {
  L_TEC_ACC_LT_FALSE = 0, L_TEC_ACC_LT_TRUE = 1 
  } l_tec_clip_acc_lt_t;

typedef enum {
  L_TEC_ACC_INSIDE_FALSE = 0, L_TEC_ACC_INSIDE_TRUE = 1 
  } l_tec_clip_acc_inside_t;

typedef enum {
  L_TEC_ACC_GT_FALSE = 0, L_TEC_ACC_GT_TRUE = 1 
  } l_tec_clip_acc_gt_t;

typedef enum {
  L_TEC_LT_FALSE = 0, L_TEC_LT_TRUE = 1 
  } l_tec_clip_lt_t;

typedef enum {
  L_TEC_GT_FALSE = 0, L_TEC_GT_TRUE = 1 
  } l_tec_clip_gt_t;

typedef enum {
  L_TEC_CLIP_OFF = 0, L_TEC_CLIP_ON = 1 
  } l_tec_clip_enable_t;

typedef struct l_tec_clip {		/* big assumption here is compiler assigns bit fields left to right */
  	l_tec_clip_exception_t		l_tec_clip_exception		: 1;
  	l_tec_clip_hidden_t		l_tec_clip_hidden		: 1;
  	l_tec_clip_intersect_t		l_tec_clip_intersect		: 1;
  	l_tec_clip_visible_t		l_tec_clip_visible		: 1;
	l_tec_unused_t			l_tec_clip_unused1		: 3;		/* unused */
	l_tec_clip_enable_t		l_tec_clip_enable		: 1;
	
  	l_tec_clip_acc_backside_t	l_tec_clip_acc_z_backside	: 1;
  	l_tec_clip_acc_lt_t		l_tec_clip_acc_z_lt_front	: 1;
  	l_tec_clip_acc_inside_t		l_tec_clip_acc_z_inside		: 1;
  	l_tec_clip_acc_gt_t		l_tec_clip_acc_z_gt_back	: 1;
 	l_tec_clip_lt_t			l_tec_clip_z_lt_front		: 1;
  	l_tec_clip_gt_t			l_tec_clip_z_gt_back		: 1;
  	l_tec_clip_enable_t		l_tec_clip_front		: 1;
  	l_tec_clip_enable_t		l_tec_clip_back			: 1;

  	l_tec_clip_acc_backside_t	l_tec_clip_acc_y_backside	: 1;
  	l_tec_clip_acc_lt_t		l_tec_clip_acc_y_lt_bottom	: 1;
  	l_tec_clip_acc_inside_t		l_tec_clip_acc_y_inside		: 1;
  	l_tec_clip_acc_gt_t		l_tec_clip_acc_y_gt_top		: 1;
  	l_tec_clip_lt_t			l_tec_clip_y_lt_bottom		: 1;
  	l_tec_clip_gt_t			l_tec_clip_y_gt_top		: 1;
  	l_tec_clip_enable_t		l_tec_clip_bottom		: 1;
  	l_tec_clip_enable_t		l_tec_clip_top			: 1;

  	l_tec_clip_acc_backside_t	l_tec_clip_acc_x_backside	: 1;
  	l_tec_clip_acc_lt_t		l_tec_clip_acc_x_lt_left	: 1;
  	l_tec_clip_acc_inside_t		l_tec_clip_acc_x_inside		: 1;
  	l_tec_clip_acc_gt_t		l_tec_clip_acc_x_gt_right	: 1;
  	l_tec_clip_lt_t			l_tec_clip_x_lt_left		: 1;
  	l_tec_clip_gt_t			l_tec_clip_x_gt_right		: 1;
  	l_tec_clip_enable_t		l_tec_clip_left			: 1;
  	l_tec_clip_enable_t		l_tec_clip_right		: 1;
} l_tec_clip_t;


/*
 * TEC VDC_MATRIX register bits.
 */

typedef enum {
  L_TEC_VDC_INT = 0 , L_TEC_VDC_FIXED = 1 , L_TEC_VDC_FLOAT = 2,
  L_TEC_VDC_INTRNL0 = 4 , L_TEC_VDC_INTRNL1 = 5,
}l_tec_vdc_type_t;

typedef enum {
	L_TEC_VDC_2D = 0, L_TEC_VDC_3D = 1
	}l_tec_vdc_k_t;

typedef enum {
	L_TEC_VDC_MUL_OFF = 0 , L_TEC_VDC_MUL_ON = 1
	}l_tec_vdc_mul_t;


typedef struct l_tec_vdc {
	l_tec_unused_t		l_tec_vdc_unused1	: 16;			/* NOT USED */
	l_tec_vdc_type_t 	l_tec_vdc_type 		: 3; /* register access type */
	l_tec_vdc_mul_t		l_tec_vdc_mul 		: 1; /* enable VDC multiply */
	l_tec_unused_t		l_tec_vdc_unused2	: 3;			/* NOT USED */
	l_tec_vdc_k_t		l_tec_vdc_k 		: 1; /* 2D/3D format */
	l_tec_unused_t		l_tec_vdc_unused3	: 2;			/* NOT USED */
	unsigned		l_tec_vdc_index 	: 6; /* matrix start data reg. */
      } l_tec_vdc_t;

/*
 * TEC COMMAND register bits.
 */

typedef enum {
	L_TEC_CMD_M1 = 0, L_TEC_CMD_M2 = 1, L_TEC_CMD_M3 = 2, L_TEC_CMD_M4 = 3
	}l_tec_cmd_m_t;

typedef enum {
	L_TEC_CMD_N1 = 0, L_TEC_CMD_N2 = 1, L_TEC_CMD_N3 = 2, L_TEC_CMD_N4 = 3
	}l_tec_cmd_n_t;

typedef enum {
	L_TEC_CMD_I_POS = 0, L_TEC_CMD_I_NEG = 1
	}l_tec_cmd_i_t;

typedef struct l_tec_cmd {
	l_tec_cmd_m_t		l_tec_cmd_m : 2;	/* matrix A columns */
	l_tec_cmd_n_t		l_tec_cmd_n : 2;	/* matrix B columns */
	l_tec_cmd_i_t		l_tec_cmd_i11 : 1;/* identity diagonal sign */
	l_tec_cmd_i_t		l_tec_cmd_i22 : 1;/* identity diagonal sign */
	l_tec_cmd_i_t		l_tec_cmd_i33 : 1;/* identity diagonal sign */
	l_tec_cmd_i_t		l_tec_cmd_i44 : 1;/* identity diagonal sign */
	l_tec_unused_t		l_tec_cmd_unused1 : 2;			/* NOT USED */
	unsigned		l_tec_cmd_Aindex : 6;/* A mat start data reg. */
	l_tec_unused_t		l_tec_cmd_unused2 : 2;	/* NOT USED */
	unsigned		l_tec_cmd_Bindex : 6;/* B mat start data reg. */
	l_tec_unused_t		l_tec_cmd_unused3 : 2;	/* NOT USED */
	unsigned		l_tec_cmd_Cindex : 6;/* C mat start data reg. */
      } l_tec_cmd_t;

/*
 * TEC registers defined as a structure.
 */
struct l_tec {
	struct l_tec_mv		l_tec_mv;		/* 0 */
	struct l_tec_clip	l_tec_clip;		/* 1 */
	struct l_tec_vdc	l_tec_vdc;		/* 2 */
	int	l_tec_pad_3[4-3];
	struct l_tec_cmd	l_tec_command1;		/* 4 */
	struct l_tec_cmd	l_tec_command2;		/* 5 */
	struct l_tec_cmd	l_tec_command3;		/* 6 */
	struct l_tec_cmd	l_tec_command4;		/* 7 */
	int	l_tec_pad_8[64-8];
	int	l_tec_data00;				/* 64 */
	int	l_tec_data01;				/* 65 */
	int	l_tec_data02;				/* 66 */
	int	l_tec_data03;				/* 67 */
	int	l_tec_data04;				/* 68 */
	int	l_tec_data05;				/* 69 */
	int	l_tec_data06;				/* 70 */
	int	l_tec_data07;				/* 71 */
	int	l_tec_data08;				/* 72 */
	int	l_tec_data09;				/* 73 */
	int	l_tec_data10;				/* 74 */
	int	l_tec_data11;				/* 75 */
	int	l_tec_data12;				/* 76 */
	int	l_tec_data13;				/* 77 */
	int	l_tec_data14;				/* 78 */
	int	l_tec_data15;				/* 79 */
	int	l_tec_data16;				/* 80 */
	int	l_tec_data17;				/* 81 */
	int	l_tec_data18;				/* 82 */
	int	l_tec_data19;				/* 83 */
	int	l_tec_data20;				/* 84 */
	int	l_tec_data21;				/* 85 */
	int	l_tec_data22;				/* 86 */
	int	l_tec_data23;				/* 87 */
	int	l_tec_data24;				/* 88 */
	int	l_tec_data25;				/* 89 */
	int	l_tec_data26;				/* 90 */
	int	l_tec_data27;				/* 91 */
	int	l_tec_data28;				/* 92 */
	int	l_tec_data29;				/* 93 */
	int	l_tec_data30;				/* 94 */
	int	l_tec_data31;				/* 95 */
	int	l_tec_data32;				/* 96 */
	int	l_tec_data33;				/* 97 */
	int	l_tec_data34;				/* 98 */
	int	l_tec_data35;				/* 99 */
	int	l_tec_data36;				/* 100 */
	int	l_tec_data37;				/* 101 */
	int	l_tec_data38;				/* 102 */
	int	l_tec_data39;				/* 103 */
	int	l_tec_data40;				/* 104 */
	int	l_tec_data41;				/* 105 */
	int	l_tec_data42;				/* 106 */
	int	l_tec_data43;				/* 107 */
	int	l_tec_data44;				/* 108 */
	int	l_tec_data45;				/* 109 */
	int	l_tec_data46;				/* 110 */
	int	l_tec_data47;				/* 111 */
	int	l_tec_data48;				/* 112 */
	int	l_tec_data49;				/* 113 */
	int	l_tec_data50;				/* 114 */
	int	l_tec_data51;				/* 115 */
	int	l_tec_data52;				/* 116 */
	int	l_tec_data53;				/* 117 */
	int	l_tec_data54;				/* 118 */
	int	l_tec_data55;				/* 119 */
	int	l_tec_data56;				/* 120 */
	int	l_tec_data57;				/* 121 */
	int	l_tec_data58;				/* 122 */
	int	l_tec_data59;				/* 123 */
	int	l_tec_data60;				/* 124 */
	int	l_tec_data61;				/* 125 */
	int	l_tec_data62;				/* 126 */
	int	l_tec_data63;				/* 127 */
	int	l_tec_pad_128[512-128];
	int	l_tec_ipointabsx;			/* 512 */
	int	l_tec_ipointabsy;			/* 513 */
	int	l_tec_ipointabsz;			/* 514 */
	int	l_tec_ipointabsw;			/* 515 */
	int	l_tec_ipointrelx;			/* 516 */
	int	l_tec_ipointrely;			/* 517 */
	int	l_tec_ipointrelz;			/* 518 */
	int	l_tec_ipointrelw;			/* 519 */
	int	l_tec_pad_520[528-520];
	int	l_tec_ilineabsx;			/* 528 */
	int	l_tec_ilineabsy;			/* 529 */
	int	l_tec_ilineabsz;			/* 530 */
	int	l_tec_ilineabsw;			/* 531 */
	int	l_tec_ilinerelx;			/* 532 */
	int	l_tec_ilinerely;			/* 533 */
	int	l_tec_ilinerelz;			/* 534 */
	int	l_tec_ilinerelw;			/* 535 */
	int	l_tec_pad_536[544-536];
	int	l_tec_itriabsx;				/* 544 */
	int	l_tec_itriabsy;				/* 545 */
	int	l_tec_itriabsz;				/* 546 */
	int	l_tec_itriabsw;				/* 547 */
	int	l_tec_itrirelx;				/* 548 */
	int	l_tec_itrirely;				/* 549 */
	int	l_tec_itrirelz;				/* 550 */
	int	l_tec_itrirelw;				/* 551 */
	int	l_tec_pad_552[560-552];
	int	l_tec_iquadabsx;			/* 560 */
	int	l_tec_iquadabsy;			/* 561 */
	int	l_tec_iquadabsz;			/* 562 */
	int	l_tec_iquadabsw;			/* 563 */
	int	l_tec_iquadrelx;			/* 564 */
	int	l_tec_iquadrely;			/* 565 */
	int	l_tec_iquadrelz;			/* 566 */
	int	l_tec_iquadrelw;			/* 567 */
	int	l_tec_pad_568[576-568];
	int	l_tec_irectabsx;			/* 576 */
	int	l_tec_irectabsy;			/* 577 */
	int	l_tec_irectabsz;			/* 578 */
	int	l_tec_irectabsw;			/* 579 */
	int	l_tec_irectrelx;			/* 580 */
	int	l_tec_irectrely;			/* 581 */
	int	l_tec_irectrelz;			/* 582 */
	int	l_tec_irectrelw;			/* 583 */
	int	l_tec_pad_584[640-584];
	int	l_tec_bpointabsx;			/* 640 */
	int	l_tec_bpointabsy;			/* 641 */
	int	l_tec_bpointabsz;			/* 642 */
	int	l_tec_bpointabsw;			/* 643 */
	int	l_tec_bpointrelx;			/* 644 */
	int	l_tec_bpointrely;			/* 645 */
	int	l_tec_bpointrelz;			/* 646 */
	int	l_tec_bpointrelw;			/* 647 */
	int	l_tec_pad_648[656-648];
	int	l_tec_blineabsx;			/* 656 */
	int	l_tec_blineabsy;			/* 657 */
	int	l_tec_blineabsz;			/* 658 */
	int	l_tec_blineabsw;			/* 659 */
	int	l_tec_blinerelx;			/* 660 */
	int	l_tec_blinerely;			/* 661 */
	int	l_tec_blinerelz;			/* 662 */
	int	l_tec_blinerelw;			/* 663 */
	int	l_tec_pad_664[672-664];
	int	l_tec_btriabsx;				/* 672 */
	int	l_tec_btriabsy;				/* 673 */
	int	l_tec_btriabsz;				/* 674 */
	int	l_tec_btriabsw;				/* 675 */
	int	l_tec_btrirelx;				/* 676 */
	int	l_tec_btrirely;				/* 677 */
	int	l_tec_btrirelz;				/* 678 */
	int	l_tec_btrirelw;				/* 679 */
	int	l_tec_pad_680[688-680];
	int	l_tec_bquadabsx;			/* 688 */
	int	l_tec_bquadabsy;			/* 689 */
	int	l_tec_bquadabsz;			/* 690 */
	int	l_tec_bquadabsw;			/* 691 */
	int	l_tec_bquadrelx;			/* 692 */
	int	l_tec_bquadrely;			/* 693 */
	int	l_tec_bquadrelz;			/* 694 */
	int	l_tec_bquadrelw;			/* 695 */
	int	l_tec_pad_696[704-696];
	int	l_tec_brectabsx;			/* 704 */
	int	l_tec_brectabsy;			/* 705 */
	int	l_tec_brectabsz;			/* 706 */
	int	l_tec_brectabsw;			/* 707 */
	int	l_tec_brectrelx;			/* 708 */
	int	l_tec_brectrely;			/* 709 */
	int	l_tec_brectrelz;			/* 710 */
	int	l_tec_brectrelw;			/* 711 */
	int	l_tec_pad_712[768-712];
	int	l_tec_fpointabsx;			/* 768 */
	int	l_tec_fpointabsy;			/* 769 */
	int	l_tec_fpointabsz;			/* 770 */
	int	l_tec_fpointabsw;			/* 771 */
	int	l_tec_fpointrelx;			/* 772 */
	int	l_tec_fpointrely;			/* 773 */
	int	l_tec_fpointrelz;			/* 774 */
	int	l_tec_fpointrelw;			/* 775 */
	int	l_tec_pad_776[784-776];
	int	l_tec_flineabsx;			/* 784 */
	int	l_tec_flineabsy;			/* 785 */
	int	l_tec_flineabsz;			/* 786 */
	int	l_tec_flineabsw;			/* 787 */
	int	l_tec_flinerelx;			/* 788 */
	int	l_tec_flinerely;			/* 789 */
	int	l_tec_flinerelz;			/* 790 */
	int	l_tec_flinerelw;			/* 791 */
	int	l_tec_pad_792[800-792];
	int	l_tec_ftriabsx;				/* 800 */
	int	l_tec_ftriabsy;				/* 801 */
	int	l_tec_ftriabsz;				/* 802 */
	int	l_tec_ftriabsw;				/* 803 */
	int	l_tec_ftrirelx;				/* 804 */
	int	l_tec_ftrirely;				/* 805 */
	int	l_tec_ftrirelz;				/* 806 */
	int	l_tec_ftrirelw;				/* 807 */
	int	l_tec_pad_808[816-808];
	int	l_tec_fquadabsx;			/* 816 */
	int	l_tec_fquadabsy;			/* 817 */
	int	l_tec_fquadabsz;			/* 818 */
	int	l_tec_fquadabsw;			/* 819 */
	int	l_tec_fquadrelx;			/* 820 */
	int	l_tec_fquadrely;			/* 821 */
	int	l_tec_fquadrelz;			/* 822 */
	int	l_tec_fquadrelw;			/* 823 */
	int	l_tec_pad_824[832-824];
	int	l_tec_frectabsx;			/* 832 */
	int	l_tec_frectabsy;			/* 833 */
	int	l_tec_frectabsz;			/* 834 */
	int	l_tec_frectabsw;			/* 835 */
	int	l_tec_frectrelx;			/* 836 */
	int	l_tec_frectrely;			/* 837 */
	int	l_tec_frectrelz;			/* 838 */
	int	l_tec_frectrelw;			/* 839 */
	};

const Xgl_usgn32 NUM_TEC_REGS = sizeof(struct l_tec)/sizeof(int);

/*
 * TEC Hardware Configuration registers.
 *
 * Hardware register offsets from base address. These offsets are
 * intended to be added to a pointer-to-integer whose value is the
 * base address of the Lego memory mapped register area.
 */

/* hardware configuration registers */

const Xgl_usgn32 L_THC_HCHS = 0x800 / sizeof(int);
const Xgl_usgn32 L_THC_HCHSDVS = 0x804 / sizeof(int);
const Xgl_usgn32 L_THC_HCHSDVB = L_THC_HCHSDVS;
const Xgl_usgn32 L_THC_HCHD = 0x808 / sizeof(int);
const Xgl_usgn32 L_THC_HCVS = 0x80C / sizeof(int);
const Xgl_usgn32 L_THC_HCVD = 0x810 / sizeof(int);
const Xgl_usgn32 L_THC_HCREFRESH = 0x814 / sizeof(int);
const Xgl_usgn32 L_THC_HCMISC = 0x818 / sizeof(int);

/* cursor address register */
const Xgl_usgn32 L_THC_ADDRESS = 0x8FC / sizeof(int);

/* cursor data registers, plane A */
const Xgl_usgn32 L_THC_CURSORA00 = 0x900 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA01 = 0x904 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA02 = 0x908 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA03 = 0x90C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA04 = 0x910 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA05 = 0x914 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA06 = 0x918 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA07 = 0x91C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA08 = 0x920 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA09 = 0x924 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA10 = 0x928 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA11 = 0x92C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA12 = 0x930 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA13 = 0x934 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA14 = 0x938 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA15 = 0x93C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA16 = 0x940 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA17 = 0x944 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA18 = 0x948 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA19 = 0x94C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA20 = 0x950 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA21 = 0x954 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA22 = 0x958 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA23 = 0x95C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA24 = 0x960 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA25 = 0x964 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA26 = 0x968 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA27 = 0x96C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA28 = 0x970 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA29 = 0x974 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA30 = 0x978 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORA31 = 0x97C / sizeof(int);

/* cursor data registers, plane B */
const Xgl_usgn32 L_THC_CURSORB00 = 0x980 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB01 = 0x984 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB02 = 0x988 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB03 = 0x98C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB04 = 0x990 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB05 = 0x994 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB06 = 0x998 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB07 = 0x99C / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB08 = 0x9A0 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB09 = 0x9A4 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB10 = 0x9A8 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB11 = 0x9AC / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB12 = 0x9B0 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB13 = 0x9B4 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB14 = 0x9B8 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB15 = 0x9BC / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB16 = 0x9C0 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB17 = 0x9C4 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB18 = 0x9C8 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB19 = 0x9CC / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB20 = 0x9D0 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB21 = 0x9D4 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB22 = 0x9D8 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB23 = 0x9DC / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB24 = 0x9E0 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB25 = 0x9E4 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB26 = 0x9E8 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB27 = 0x9EC / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB28 = 0x9F0 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB29 = 0x9F4 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB30 = 0x9F8 / sizeof(int);
const Xgl_usgn32 L_THC_CURSORB31 = 0x9FC / sizeof(int);

/*
 * THC Cursor ADDRESS register bits.
 */

struct l_thc_cursor {
	unsigned	l_thc_cursor_x : 16;	/* X co-ordinate */
	unsigned	l_thc_cursor_y : 16;	/* Y co-ordinate */
	};

/*
 * THC Video Timing registers bits.
 */

struct l_thc_hchs {
	unsigned	: 9;			/* not used */
	unsigned	l_thc_hchs_hss : 7;	/* hor. sync start */
	unsigned	: 9;			/* not used */
	unsigned	l_thc_hchs_hse : 7;	/* hor. sync end */
	};

struct l_thc_hchsdvs {
	unsigned	: 9;			/* not used */
	unsigned	l_thc_hchsdvs_hss : 7;	/* hor. sync end DVS */
	unsigned	: 5;			/* not used */
	unsigned	l_thc_hchsdvs_hse : 11;	/* current vert. line */
	};

struct l_thc_hchd {
	unsigned	: 9;			/* not used */
	unsigned	l_thc_hchd_hds : 7;	/* hor. display start */
	unsigned	: 9;			/* not used */
	unsigned	l_thc_hchd_hde : 7;	/* hor. display end */
	};

struct l_thc_hcvs {
	unsigned	: 5;			/* not used */
	unsigned	l_thc_hcvs_vss : 11;	/* vert. sync start */
	unsigned	: 5;			/* not used */
	unsigned	l_thc_hcvs_hse : 11;	/* vert. sync end */
	};

struct l_thc_hcvd {
	unsigned	: 5;			/* not used */
	unsigned	l_thc_hcvd_vds : 11;	/* vert. display start */
	unsigned	: 5;			/* not used */
	unsigned	l_thc_hcvd_hde : 11;	/* vert. display end */
	};

struct l_thc_hcr {
	unsigned	: 21;			/* not used */
	unsigned	l_thc_hcr_clk : 11;	/* refresh counter */
	};

typedef enum { L_THC_MISC_DB_MODE_0, L_THC_MISC_DB_MODE_1,
	       L_THC_MISC_DB_MODE_N, L_THC_MISC_DB_MODE_ILLEGAL
	       } l_thc_hcmisc_db_mode_t;

/*
 * THC HCMISC register bits.
 */

struct l_thc_hcmisc {
	unsigned	: 12;				/* not used */
	unsigned	l_thc_hcmisc_rev : 4;		/* chip revision */
	unsigned	: 3;				/* not used */
	unsigned	l_thc_hcmisc_reset : 1;		/* reset TEC */
	unsigned	: 1;				/* not used */
	unsigned	l_thc_hcmisc_video : 1;		/* enable video */
	unsigned	l_thc_hcmisc_sync : 1;		/* sync */
	unsigned	l_thc_hcmisc_vsync : 1;		/* vsync */
	unsigned	l_thc_hcmisc_composite : 1;	/* enable sync */
	unsigned	l_thc_hcmisc_cursor : 1;	/* cursor resolution */
	unsigned	l_thc_hcmisc_enable : 1;	/* enable interrupt */
	unsigned	l_thc_hcmisc_clear : 1;		/* clear interrupt */
	unsigned	l_thc_hcmisc_cycles : 4;	/* cycles before xfer */
	};

struct l_thc_hcmisc_db { //version with double buffering
	unsigned	: 10;				/* not used */
	l_thc_hcmisc_db_mode_t l_thc_hcmisc_db_mode: 2; /* double buffer mode */
	unsigned	l_thc_hcmisc_rev : 4;		/* chip revision */
	unsigned	: 3;				/* not used */
	unsigned	l_thc_hcmisc_reset : 1;		/* reset TEC */
	unsigned	: 1;				/* not used */
	unsigned	l_thc_hcmisc_video : 1;		/* enable video */
	unsigned	l_thc_hcmisc_sync : 1;		/* sync */
	unsigned	l_thc_hcmisc_vsync : 1;		/* vsync */
	unsigned	l_thc_hcmisc_composite : 1;	/* enable sync */
	unsigned	l_thc_hcmisc_cursor : 1;	/* cursor resolution */
	unsigned	l_thc_hcmisc_enable : 1;	/* enable interrupt */
	unsigned	l_thc_hcmisc_clear : 1;		/* clear interrupt */
	unsigned	l_thc_hcmisc_cycles : 4;	/* cycles before xfer */
	};

union HcMiscReg { //union for getting and setting hcmisc registers on Gx
    struct l_thc_hcmisc gx; //hcmisc register fields for multi chip Gx
    struct l_thc_hcmisc_db gx_db; //hcmisc register fields for single chip Gx
    Xgl_usgn32 value; //complete value
};


/*
 * define THC registers as a structure.
 */

struct l_thc {
	int	l_thc_pad_0[512-0];
	struct l_thc_hchs	l_thc_hchs;		/* 512 */
	struct l_thc_hchsdvs	l_thc_hchsdvs;		/* 513 */
	struct l_thc_hchd	l_thc_hchd;		/* 514 */
	struct l_thc_hcvs	l_thc_hcvs;		/* 515 */
	struct l_thc_hcvd	l_thc_hcvd;		/* 516 */
	struct l_thc_hcr	l_thc_hcr;		/* 517 */
	struct l_thc_hcmisc	l_thc_hcmisc;		/* 518 */
	int	l_thc_pad_519[575-519];
	struct l_thc_cursor	l_thc_cursor;		/* 575 */
	int	l_thc_cursora00;			/* 576 */
	int	l_thc_cursora01;			/* 577 */
	int	l_thc_cursora02;			/* 578 */
	int	l_thc_cursora03;			/* 579 */
	int	l_thc_cursora04;			/* 580 */
	int	l_thc_cursora05;			/* 581 */
	int	l_thc_cursora06;			/* 582 */
	int	l_thc_cursora07;			/* 583 */
	int	l_thc_cursora08;			/* 584 */
	int	l_thc_cursora09;			/* 585 */
	int	l_thc_cursora10;			/* 586 */
	int	l_thc_cursora11;			/* 587 */
	int	l_thc_cursora12;			/* 588 */
	int	l_thc_cursora13;			/* 589 */
	int	l_thc_cursora14;			/* 590 */
	int	l_thc_cursora15;			/* 591 */
	int	l_thc_cursora16;			/* 592 */
	int	l_thc_cursora17;			/* 593 */
	int	l_thc_cursora18;			/* 594 */
	int	l_thc_cursora19;			/* 595 */
	int	l_thc_cursora20;			/* 596 */
	int	l_thc_cursora21;			/* 597 */
	int	l_thc_cursora22;			/* 598 */
	int	l_thc_cursora23;			/* 599 */
	int	l_thc_cursora24;			/* 600 */
	int	l_thc_cursora25;			/* 601 */
	int	l_thc_cursora26;			/* 602 */
	int	l_thc_cursora27;			/* 603 */
	int	l_thc_cursora28;			/* 604 */
	int	l_thc_cursora29;			/* 605 */
	int	l_thc_cursora30;			/* 606 */
	int	l_thc_cursora31;			/* 607 */
	int	l_thc_cursorb00;			/* 608 */
	int	l_thc_cursorb01;			/* 609 */
	int	l_thc_cursorb02;			/* 610 */
	int	l_thc_cursorb03;			/* 611 */
	int	l_thc_cursorb04;			/* 612 */
	int	l_thc_cursorb05;			/* 613 */
	int	l_thc_cursorb06;			/* 614 */
	int	l_thc_cursorb07;			/* 615 */
	int	l_thc_cursorb08;			/* 616 */
	int	l_thc_cursorb09;			/* 617 */
	int	l_thc_cursorb10;			/* 618 */
	int	l_thc_cursorb11;			/* 619 */
	int	l_thc_cursorb12;			/* 620 */
	int	l_thc_cursorb13;			/* 621 */
	int	l_thc_cursorb14;			/* 622 */
	int	l_thc_cursorb15;			/* 623 */
	int	l_thc_cursorb16;			/* 624 */
	int	l_thc_cursorb17;			/* 625 */
	int	l_thc_cursorb18;			/* 626 */
	int	l_thc_cursorb19;			/* 627 */
	int	l_thc_cursorb20;			/* 628 */
	int	l_thc_cursorb21;			/* 629 */
	int	l_thc_cursorb22;			/* 630 */
	int	l_thc_cursorb23;			/* 631 */
	int	l_thc_cursorb24;			/* 632 */
	int	l_thc_cursorb25;			/* 633 */
	int	l_thc_cursorb26;			/* 634 */
	int	l_thc_cursorb27;			/* 635 */
	int	l_thc_cursorb28;			/* 636 */
	int	l_thc_cursorb29;			/* 637 */
	int	l_thc_cursorb30;			/* 638 */
	int	l_thc_cursorb31;			/* 639 */
	};

#endif

/*
 * Lego definitions, for use with real hardware.
 *
 * A good 'C' compiler optimizer should create code as if the source
 * had used pointers, and constant expression optimization gets rid of
 * the excess junk from read_lego_dfb() and write_lego_dfb().
 * Need to check that the optimizer is well-behaved for memory-mapped
 * references and doesn't assume they can't change in the absence
 * of direct assignment. The Sun-3 optimizer seems ok there.
 */

typedef int	*fbc_addr_t;
typedef int	*tec_addr_t;
typedef int	*fhc_addr_t;
typedef int	*thc_addr_t;
typedef int	*dac_addr_t;
typedef int	*rom_addr_t;


/*
 * Lego access "routines"
 */

fbc_addr_t	map_lego_fbc();
#define	read_lego_fbc(addr)		(*(addr))
#define	write_lego_fbc(addr, datum)	((*(addr)) = (datum))

fhc_addr_t	map_lego_fhc();
#define	read_lego_fhc(addr)		(*(addr))
#define	write_lego_fhc(addr, datum)	((*(addr)) = (datum))

tec_addr_t	map_lego_tec();
#define	read_lego_tec(addr)		(*(addr))
#define	write_lego_tec(addr, datum)	((*(addr)) = (datum))

thc_addr_t	map_lego_thc();
#define	read_lego_thc(addr)		(*(addr))
#define	write_lego_thc(addr, datum)	((*(addr)) = (datum))

dac_addr_t	map_lego_dac();
#define	read_lego_dac(addr)		(*(addr))
#define	write_lego_dac(addr, datum)	((*(addr)) = (datum))

rom_addr_t	map_lego_rom();
#define map_lego_eprom map_lego_rom	/* for curtis' stuff; will cause untold grief I'm sure */
#define	read_lego_rom(addr)		(*(addr))
#define	write_lego_rom(addr, datum)	((*(addr)) = (datum))

char	*map_lego_dfb();

#define	read_lego_dfb(addr, cnt)  (((cnt) == 1) ? (*(char *)(addr)) : \
				   ((cnt) == 2) ? (*(short int *)(addr)) : \
				   ((cnt) == 4) ? (*(int *)(addr)) : \
				  )

#define	write_lego_dfb(addr, cnt, datum) \
		(((cnt) == 1) ? (*(char *)(addr) = (datum)) : \
		 ((cnt) == 2) ? (*(short int *)(addr) = (datum)) : \
		 ((cnt) == 4) ? (*(int *)(addr) = (datum)) : \
		)

#define	read_lego_dfb_1(addr)		(*(char *)addr)
#define	write_lego_dfb_1(addr, datum)	((*(char *)addr) = (datum))

#define read_lego_dfb_2(addr)		(*(short int *)addr)
#define	write_lego_dfb_2(addr, datum)	((*(short int *)addr) = (datum))

#define	read_lego_dfb_4(addr)		(*(int *)addr)
#define	write_lego_dfb_4(addr, datum)	((*(int *)addr) = (datum))

#define	read_lego_dfb_int(addr)		(*(int *)addr)
#define	write_lego_dfb_int(addr, datum)	((*(int *)addr) = (datum))

/*
 * null routines.
 */

#define start_lego()
#define end_lego()

#define	flushfb_lego_fbc()

#define	delay_lego()

/*
 * addresses returned by map_lego_xxx() calls.
 */

/* fake base address for simulation registers */
/* use different values so that interface code can detect register	*/
/* not in appropriate range for access operation.			*/
/* Make addresses integer aligned so that addition/subtraction is	*/
/* well-behaved, and greater than 0 so doesn't collide with map error.	*/
/* assume each group fits in 8K bytes (i.e. faked system page size),	*/
/* make FB the highest base (the frame buffer can extend up from there).*/
#define L_DAC_BASE	((dac_addr_t)(1*8*1024))
#define L_FBC_BASE	((fbc_addr_t)(2*8*1024))
#define L_TEC_BASE	((tec_addr_t)(2*8*1024+8/2*1024))
#define L_FHC_BASE	((fhc_addr_t)(3*8*1024))
#define L_THC_BASE	((thc_addr_t)(3*8*1024+8/2*1024))
#define L_EPROM_BASE	((int *)(6*8*1024))	/* EPROM takes 8 pages */
#define L_DFB_BASE	((char *)(14*8*1024))

#endif  /* _XGLI_GXREGS_H */
