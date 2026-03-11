/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_XGLI_GXMAC_H
#define	_XGLI_GXMAC_H

#pragma ident	"@(#)GxMac.h 1.15 92/10/23 SMI"

/*	@(#)cg6_mac.h 1.18 91/08/12 SMI 	*/

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*
 * macros to help manipulate the cg6 from the Xgl environment
 */


/* Make an address in the TEC look like float or int rather than unsigned int */

#define	TEC_FLOAT(tec,offs)	(*(float *)(tec+offs))
#define	TEC_INT(tec,offs)	(*(Xgl_sgn32 *)(tec+offs))


/* FBC Rasterop bits */

#define	L_FBC_ROP_PLANES_ZEROS	0x40000000	// use zeros for planes mask
#define	L_FBC_ROP_PLANES_ONES	0x80000000	// use ones for planes mask
#define	L_FBC_ROP_PLANES_REG	0xc0000000	// use planemask register
#define	L_FBC_ROP_PIXMASK_ZEROS	0x10000000	// use zeros for pixel mask
#define	L_FBC_ROP_PIXMASK_ONES	0x20000000	// use ones for pixel mask
#define	L_FBC_ROP_PIXMASK_REG	0x30000000	// use pixelmask register
#define	L_FBC_ROP_PAT_ZEROS	0x04000000	// use zeros for pattern
#define	L_FBC_ROP_PAT_ONES	0x08000000	// use ones for pattern
#define	L_FBC_ROP_PAT_REG	0x0c000000	// use pattern registers
#define	L_FBC_ROP_PGON_OVERLAP	0x01000000	// draw overlapping pgons
#define	L_FBC_ROP_PGON_NON_OVER	0x02000000	// draw nonoverlapping pgons
#define	L_FBC_ROP_UNSUPPORTED	0x00400000	// unsupported attrs.(?)
#define	L_FBC_ROP_SUPPORTED	0x00800000	// supported attrs.
#define	L_FBC_ROP_LINEAR	0x00200000	// linear rops.
#define	L_FBC_ROP_UNPLOT	0x00010000	// unplot(?)
#define	L_FBC_ROP3(i)		((i)<<12)	// fg=1,bg=1
#define	L_FBC_ROP2(i)		((i)<<8)	// fg=1,bg=0
#define	L_FBC_ROP1(i)		((i)<<4)	// fg=0,bg=1
#define	L_FBC_ROP0(i)		(i)		// fg=0,bg=0

	// common ROP's:
#define	L_FBC_ROP_CLR		0		// 0
#define	L_FBC_ROP_NOR		1		// ~(dst|src)
#define	L_FBC_ROP_ERASE		2		// dst & ~src
#define	L_FBC_ROP_INVERT	5		// ~dst
#define	L_FBC_ROP_XOR		6		// dst^src
#define	L_FBC_ROP_DST		0xa		// dst
#define	L_FBC_ROP_SRC		0xc		// src
#define	L_FBC_ROP_PAINT		0xe		// dst|src
#define	L_FBC_ROP_SET		0xf		// 1
#define	L_FBC_ROP_NOP		L_FBC_ROP_DST
#define	L_FBC_ROP_NOT(op)	((op)^0xf)

	// uncommon ROP's:
//				3		// ~src
//				4		// ~dst & src
//				7		// ~(dst & src)
//				8		// dst & src
//				9		// ~(dst^src)
//				0xb		// dst|~src
//				0xd		// ~dst|src

	// Base ROP for ordinary opaque fill
#define	L_FBC_ROP_OPAQUE	0xff00		// set,set,clr,clr

	// Base ROP for transparent stipple
#define	L_FBC_ROP_TRANSPARENT	0xee22		// or,or, (~s|d),(~s|d)

	// Base ROP for opaque stipple
#define	L_FBC_ROP_OPAQUE_STIPPLE 0xfc30		// set,src,~src,clr


#define	WAIT_FOR_IDLE(fbc)	while( fbc[L_FBC_STATUS] & L_FBC_BUSY )


//	flags that indicate primitive was completely inside clip window

#define	L_FBC_DRAW_FULL	(L_FBC_DRAW_HARDWARE|L_FBC_DRAW_VISIBLE)

//	TODO: obsolete from 2.0; nuke this
/* This is the old Xgl->cg6 ROP */
/* generate 32xx32xx10xx10xx from 3210 (x == zero) */
#define	CG6_ROP_MAP(x)		( (((x)&12)<<12) | (((x)&12)<<8) | \
				  (((x)& 3)<< 6) | (((x)& 3)<<2) )

//	TODO: obsolete from 2.0; nuke this
/* This is the new Xgl->cg6 ROP. The new ROP codes are mirror images
   of the old, so...
   generate 32xx32xx10xx10xx from 0123 (x == zero)
#define CG6_ROP_MAP(x)          ( (((x)&8)<<3) | (((x)&8)>>1) | \
				  (((x)&4)<<5) | (((x)&4)<<1) | \
			          (((x)&2)<<13)| (((x)&2)<<9) | \
			          (((x)&1)<<15)| (((x)&1)<<11) )
*/

//	TODO: obsolete from 2.0; nuke this
/* This maps the Xgl ROP to the cg6 ROP for raster operations...
	generate 3210321032103210 from 3210 */
#define	CG6_ROP_MAP_ROP(x)	( (((x)&15)<<12) | (((x)&15)<<8) | \
				  (((x)&15)<<4) | (((x)&15)) )

#define CG6_ENABLE_PM		((unsigned long)3 << 30)
#define	CG6_DISABLE_PIXELMSK	(2 << 28)
#define	CG6_MASKS		(CG6_ENABLE_PM|CG6_DISABLE_PIXELMSK)
#define CG6_ENABLE_PAT		(3 << 26)
#define CG6_DISABLE_PAT		(2 << 26)
#define	CG6_ENABLE_OVERLAP	(1 << 24)
#define	CG6_DISABLE_OVERLAP	(2 << 24)

//	TODO: obsolete from 2.0; update
/* convert Xgl rop to CG6 rop */
#define CG6_FROM_XGL_TR(x) \
	(CG6_MASKS|CG6_DISABLE_PAT|CG6_ROP_MAP(x)|CG6_ROP_BASE_TR)
#define CG6_FROM_XGL_OP(x) \
	(CG6_MASKS|CG6_DISABLE_PAT|CG6_ROP_MAP(x)|CG6_ROP_BASE_OP)
#define CG6_FROM_XGL_OP_ROP(x) \
	(CG6_MASKS|CG6_DISABLE_PAT|CG6_ROP_MAP_ROP(x))
#define CG6_FROM_XGL_TR_PAT(x) \
	(CG6_MASKS|CG6_ENABLE_PAT|CG6_ROP_MAP(x)|CG6_ROP_BASE_TR)
#define CG6_FROM_XGL_OP_PAT(x) \
	(CG6_MASKS|CG6_ENABLE_PAT|CG6_ROP_MAP(x)|CG6_ROP_BASE_OP)

//	TODO: obsolete from 2.0; nuke this
#define SET_PLANEREG(a_base, a_x) write_lego_fbc(a_base + L_FBC_PLANEMASK, a_x);

//	TODO: obsolete from 2.0; nuke this
#define SET_ROP	SET_ROP_TR

//	TODO: obsolete from 2.0; nuke this
#define	SET_ROP_TR(a_base, xgl_rop) write_lego_fbc(a_base + 		\
    L_FBC_RASTEROP, CG6_FROM_XGL_TR(xgl_rop) );

//	TODO: obsolete from 2.0; nuke this
#define	SET_ROP_OP(a_base, xgl_rop) write_lego_fbc(a_base + 		\
    L_FBC_RASTEROP, CG6_FROM_XGL_OP_ROP(xgl_rop) );

//	TODO: obsolete from 2.0; nuke this
#define	SET_ROP_TR_PAT(a_base, xgl_rop) write_lego_fbc(a_base +		\
    L_FBC_RASTEROP, CG6_FROM_XGL_TR_PAT(xgl_rop) );

//	TODO: obsolete from 2.0; nuke this
#define	SET_ROP_OP_PAT(a_base, xgl_rop) write_lego_fbc(a_base + 		\
    L_FBC_RASTEROP, CG6_FROM_XGL_OP_PAT(xgl_rop) );

//	TODO: obsolete from 2.0; nuke this
#define SET_PATTERN_BUMP(a_base, a_addr) do {				\
        write_lego_fbc(a_base + L_FBC_PATTERN0, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN1, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN2, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN3, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN4, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN5, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN6, *a_addr++);		\
        write_lego_fbc(a_base + L_FBC_PATTERN7, *a_addr);		\
} while (0)

//	TODO: obsolete from 2.0; nuke this
/* must call this macro first before diddling FBC with any of below */
#define	WAIT_UNTIL_READY(Base)	WAIT_FOR_IDLE(Base)

//	TODO: obsolete from 2.0; nuke this
#define SET_FCOLORREG(a_base, a_x) write_lego_fbc(a_base + L_FBC_FCOLOR, a_x);

//	TODO: obsolete from 2.0; nuke this
#define SET_BCOLORREG(a_base, a_x) write_lego_fbc(a_base + L_FBC_BCOLOR, a_x);

//	TODO: obsolete from 2.0; nuke this
#define SET_CLIP(a_base, a_x_min, a_y_min, a_x_max, a_y_max) 		\
	write_lego_fbc(a_base + L_FBC_CLIPMINX, a_x_min);	\
	write_lego_fbc(a_base + L_FBC_CLIPMINY, a_y_min);	\
	write_lego_fbc(a_base + L_FBC_CLIPMAXX, a_x_max);	\
	write_lego_fbc(a_base + L_FBC_CLIPMAXY, a_y_max);

//	TODO: obsolete from 2.0; nuke this
#define SET_RASTEROFF(a_base, a_x, a_y)			\
	write_lego_fbc(a_base + L_FBC_RASTEROFFX, a_x);	\
	write_lego_fbc(a_base + L_FBC_RASTEROFFY, a_y);

//	TODO: obsolete from 2.0; nuke this
#define CHECK_DRAWSTATUS(a_ds_reg, a_ret_stat)		\
	while((a_ret_stat = (int)read_lego_fbc(a_ds_reg)) & L_FBC_FULL);

//	TODO: obsolete from 2.0; nuke this
#define DRAWSTATUS_WAIT(a_base, a_x) CHECK_DRAWSTATUS(a_base + L_FBC_DRAWSTATUS, a_x)

/* macros to help MV MATRIX bit setting */

#define	L_MV_SET_DIVIDE_EN	(1 << 15)
#define L_MV_SET_AUTOLOAD_EN	(1 << 14)
#define L_MV_POINT_SIZE(a_x)	(a_x)		/* obsolete */
#define L_MV_SET_I(a_x)		(a_x << 10)
#define L_MV_SET_J(a_x)		(a_x << 8)
#define L_MV_POINT_SIZE_2D	(0 << 12)
#define L_MV_POINT_SIZE_3D	(1 << 12)
#define L_MV_POINT_SIZE_2H	(2 << 12)
#define L_MV_POINT_SIZE_3H	(3 << 12)
#define L_MV_POINT_SIZE_MASK	(3 << 12)

/* macros to help bit setting of the VDC matrix */

#define L_VDC_DATA_TYPE(a_x)	(a_x)		// obsolete
#define L_VDC_SET_VDC_EN	(1 << 12)
#define	L_VDC_SET_2D		(0 << 8)
#define L_VDC_SET_3D		(1 << 8)
#define L_VDC_DATA_TYPE_INT	(0<<13)
#define L_VDC_DATA_TYPE_B	(1<<13)
#define L_VDC_DATA_TYPE_FLT	(2<<13)
#define L_VDC_DATA_TYPE_INT0	(4<<13)		// not used by xgl
#define L_VDC_DATA_TYPE_INT1	(5<<13)		// not used by xgl
#define L_VDC_DATA_TYPE_MASK	0xe000


/* macros to help bit setting of the CLIPCHECK register */

#define	L_TEC_CLIP_ALL	(L_TEC_Z_LT_FRONT|L_TEC_Z_GT_BACK|L_TEC_Y_LT_BOTTOM|L_TEC_Y_GT_TOP|L_TEC_X_LT_LEFT|L_TEC_X_GT_RIGHT)

#define	L_TEC_CLIP_ACC_ALL	(L_TEC_ACC_Z_BACKSIDE|L_TEC_ACC_Z_LT_FRONT|L_TEC_ACC_Z_INSIDE|L_TEC_ACC_Z_GT_BACK|L_TEC_ACC_Y_BACKSIDE|L_TEC_ACC_Y_LT_BOTTOM|L_TEC_ACC_Y_INSIDE|L_TEC_ACC_Y_GT_TOP|L_TEC_ACC_X_BACKSIDE|L_TEC_ACC_X_LT_LEFT|L_TEC_ACC_X_INSIDE|L_TEC_ACC_X_GT_RIGHT)

/* macros to help bit setting of the command register */

#define L_TEC_CMD_M(a_x)	(a_x << 30)
#define L_TEC_CMD_Mplus1(a_x)	((a_x - 1) << 30)
#define L_TEC_CMD_N(a_x)	(a_x << 28)
#define L_TEC_CMD_Nplus1(a_x)	((a_x - 1) << 28)
#define L_TEC_CMD_I11(a_x)	(a_x << 27)
#define L_TEC_CMD_I22(a_x)	(a_x << 26)
#define L_TEC_CMD_I33(a_x)	(a_x << 25)
#define L_TEC_CMD_I44(a_x)	(a_x << 24)
#define L_TEC_CMD_A(a_x)	(a_x << 16)
#define L_TEC_CMD_B(a_x)	(a_x << 8)

/* macros to help bit setting and testing of the clipcheck register */

#define	L_TEC_TEC_EXCEPTION	0x80000000
#define	L_TEC_HIDDEN		0x40000000	// hidden (ro)
#define	L_TEC_INTERSECT		0x20000000	// intersects clip win (ro)
#define	L_TEC_VISIBLE		0x10000000	// visible (ro)
#define	L_TEC_CLIP_ENABLE	0x01000000
#define	L_TEC_ACC_Z_BACKSIDE	0x00800000	// accumulated flag
#define	L_TEC_ACC_Z_LT_FRONT	0x00400000
#define	L_TEC_ACC_Z_INSIDE	0x00200000
#define	L_TEC_ACC_Z_GT_BACK	0x00100000
#define	L_TEC_Z_LT_FRONT	0x00080000
#define	L_TEC_Z_GT_BACK		0x00040000
#define	L_TEC_CLIP_ZMIN		(L_TEC_CLIP_ENABLE | 0x20000)
#define	L_TEC_CLIP_ZMAX		(L_TEC_CLIP_ENABLE | 0x10000)
#define	L_TEC_ACC_Y_BACKSIDE	0x00008000
#define	L_TEC_ACC_Y_LT_BOTTOM	0x00004000
#define	L_TEC_ACC_Y_INSIDE	0x00002000
#define	L_TEC_ACC_Y_GT_TOP	0x00001000
#define	L_TEC_Y_LT_BOTTOM	0x00000800
#define	L_TEC_Y_GT_TOP		0x00000400
#define	L_TEC_CLIP_YMIN		(L_TEC_CLIP_ENABLE | 0x200)
#define	L_TEC_CLIP_YMAX		(L_TEC_CLIP_ENABLE | 0x100)
#define	L_TEC_ACC_X_BACKSIDE	0x00000080
#define	L_TEC_ACC_X_LT_LEFT	0x00000040
#define	L_TEC_ACC_X_INSIDE	0x00000020
#define	L_TEC_ACC_X_GT_RIGHT	0x00000010
#define	L_TEC_X_LT_LEFT		0x00000008
#define	L_TEC_X_GT_RIGHT	0x00000004
#define	L_TEC_CLIP_XMIN		(L_TEC_CLIP_ENABLE | 0x2)
#define	L_TEC_CLIP_XMAX		(L_TEC_CLIP_ENABLE | 0x1)

/* This disables X/Y clipping in 3D because it's faster to let the FBC
   do it if it can */
#define	CG6_TEC_DISABLE_XYCLIP	(L_TEC_CLIP_ENABLE | L_TEC_CLIP_ZMIN | \
				 L_TEC_CLIP_ZMAX)

/* The TEC locations used for the 3D pipeline */
#define CG6_TEC_3D_MC_TO_U	48	/* -63: mc to [-1,1]x[-1,1]x[0,1] */
#define CG6_TEC_3D_U_TO_DC	42	/* -47: [-1,1]x[-1,1]x[0,1] to dc */
#define CG6_TEC_3D_MC_TO_DC	25	/* -41: mc to dc */

/* The TEC locations used for the 2D pipeline */
#define	CG6_TEC_2D_MC_TO_DC	58	/* -63: mc to dc */
#define	CG6_TEC_2D_IDENTITY	52	/* -57: identity vdc so we can use
					   TEC to do perspective divide in
					   2D */
#define	CG6_TEC_2DH_MC_TO_DC	36	/* -51: mc to dc padded 4x4 */

//	TODO: obsolete from 2.0; nuke this
/*
 * tell TEC the point types we will be handing it for the user points
 * only XGL_PT_F2D and XGL_PT_B2D and XGL_PT_I2D are looked at
 */
#define SET_TEC_POINT_TYPE_POSITIONAL(a_tb, a_pt_type, a_save) 		\
    if (a_pt_type == XGL_PT_F2D) {					\
        a_save = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_FLT);			\
        write_lego_tec(a_tb + L_TEC_VDC_MATRIX, a_save);		\
    }									\
    else if (a_pt_type == XGL_PT_B2D) {					\
        a_save = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_B);			\
        write_lego_tec(a_tb + L_TEC_VDC_MATRIX, a_save);		\
    }									\
    else if (a_pt_type == XGL_PT_I2D) {					\
        a_save = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_INT);			\
        write_lego_tec(a_tb + L_TEC_VDC_MATRIX, a_save);		\
    }									\
    else {								\
        a_save = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_FLT);			\
        write_lego_tec(a_tb + L_TEC_VDC_MATRIX, a_save);		\
    }

/*
 * use Lego direct-access registers in the pixwin environment.
 *
 * generic save and restore FBC registers.
 * calling program provides the save area.
 */

//	TODO: obsolete from 2.0; nuke this?
/*
 * save FBC registers.
 */
#define SAVE_FBC(a_fbc_base, a_save)	do {				\
	while(((int)read_lego_fbc(a_fbc_base + L_FBC_STATUS) & L_FBC_BUSY));\
	a_save[0] = read_lego_fbc(a_fbc_base + L_FBC_MISC);		\
	a_save[1] = read_lego_fbc(a_fbc_base + L_FBC_X0);		\
	a_save[2] = read_lego_fbc(a_fbc_base + L_FBC_Y0);		\
	a_save[3] = read_lego_fbc(a_fbc_base + L_FBC_X1);		\
	a_save[4] = read_lego_fbc(a_fbc_base + L_FBC_Y1);		\
	a_save[5] = read_lego_fbc(a_fbc_base + L_FBC_X2);		\
	a_save[6] = read_lego_fbc(a_fbc_base + L_FBC_Y2);		\
	a_save[7] = read_lego_fbc(a_fbc_base + L_FBC_X3);		\
	a_save[8] = read_lego_fbc(a_fbc_base + L_FBC_Y3);		\
	a_save[9] = read_lego_fbc(a_fbc_base + L_FBC_RASTEROFFX);	\
	a_save[10] = read_lego_fbc(a_fbc_base + L_FBC_RASTEROFFY);	\
	a_save[11] = read_lego_fbc(a_fbc_base + L_FBC_AUTOINCX);	\
	a_save[12] = read_lego_fbc(a_fbc_base + L_FBC_AUTOINCY);	\
	a_save[13] = read_lego_fbc(a_fbc_base + L_FBC_CLIPMINX);	\
	a_save[14] = read_lego_fbc(a_fbc_base + L_FBC_CLIPMINY);	\
	a_save[15] = read_lego_fbc(a_fbc_base + L_FBC_CLIPMAXX);	\
	a_save[16] = read_lego_fbc(a_fbc_base + L_FBC_CLIPMAXY);	\
	a_save[17] = read_lego_fbc(a_fbc_base + L_FBC_FCOLOR);		\
	a_save[18] = read_lego_fbc(a_fbc_base + L_FBC_BCOLOR);		\
	a_save[19] = read_lego_fbc(a_fbc_base + L_FBC_RASTEROP);	\
	a_save[20] = read_lego_fbc(a_fbc_base + L_FBC_PLANEMASK);	\
	a_save[21] = read_lego_fbc(a_fbc_base + L_FBC_PIXELMASK);	\
	a_save[22] = read_lego_fbc(a_fbc_base + L_FBC_PATTALIGN);	\
	a_save[23] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN0);	\
	a_save[24] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN1);	\
	a_save[25] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN2);	\
	a_save[26] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN3);	\
	a_save[27] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN4);	\
	a_save[28] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN5);	\
	a_save[29] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN6);	\
	a_save[30] = read_lego_fbc(a_fbc_base + L_FBC_PATTERN7);	\
	a_save[31] = read_lego_fbc(a_fbc_base + L_FBC_CLIPCHECK);	\
	a_save[32] = read_lego_fbc(a_fbc_base + L_FBC_STATUS);		\
} while (0)

//	TODO: obsolete from 2.0; nuke this?
/*
 * restore FBC registers.
 */
#define 	RESTORE_FBC(a_fbc_base, a_save)	do {			\
	while(((int)read_lego_fbc(a_fbc_base + L_FBC_STATUS) & L_FBC_BUSY));\
	write_lego_fbc(a_fbc_base + L_FBC_MISC, a_save[0]);		\
	write_lego_fbc(a_fbc_base + L_FBC_X0, a_save[1]);		\
	write_lego_fbc(a_fbc_base + L_FBC_Y0, a_save[2]);		\
	write_lego_fbc(a_fbc_base + L_FBC_X1, a_save[3]);		\
	write_lego_fbc(a_fbc_base + L_FBC_Y1, a_save[4]);		\
	write_lego_fbc(a_fbc_base + L_FBC_X2, a_save[5]);		\
	write_lego_fbc(a_fbc_base + L_FBC_Y2, a_save[6]);		\
	write_lego_fbc(a_fbc_base + L_FBC_X3, a_save[7]);		\
	write_lego_fbc(a_fbc_base + L_FBC_Y3, a_save[8]);		\
	write_lego_fbc(a_fbc_base + L_FBC_RASTEROFFX, a_save[9]);	\
	write_lego_fbc(a_fbc_base + L_FBC_RASTEROFFY, a_save[10]);	\
	write_lego_fbc(a_fbc_base + L_FBC_AUTOINCX, a_save[11]);	\
	write_lego_fbc(a_fbc_base + L_FBC_AUTOINCY, a_save[12]);	\
	write_lego_fbc(a_fbc_base + L_FBC_CLIPMINX, a_save[13]);	\
	write_lego_fbc(a_fbc_base + L_FBC_CLIPMINY, a_save[14]);	\
	write_lego_fbc(a_fbc_base + L_FBC_CLIPMAXX, a_save[15]);	\
	write_lego_fbc(a_fbc_base + L_FBC_CLIPMAXY, a_save[16]);	\
	write_lego_fbc(a_fbc_base + L_FBC_FCOLOR, a_save[17]);		\
	write_lego_fbc(a_fbc_base + L_FBC_BCOLOR, a_save[18]);		\
	write_lego_fbc(a_fbc_base + L_FBC_RASTEROP, a_save[19]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PLANEMASK, a_save[20]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PIXELMASK, a_save[21]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTALIGN, a_save[22]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN2, a_save[03]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN1, a_save[24]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN2, a_save[25]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN3, a_save[26]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN4, a_save[27]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN5, a_save[28]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN6, a_save[29]);	\
	write_lego_fbc(a_fbc_base + L_FBC_PATTERN7, a_save[30]);	\
	write_lego_fbc(a_fbc_base + L_FBC_CLIPCHECK, a_save[31]);	\
	write_lego_fbc(a_fbc_base + L_FBC_STATUS, a_save[32]);		\
} while (0)

//	TODO: obsolete from 2.0; nuke this
#ifndef RECMAX
#define RECTMAX(x, y)	(((int)x > (int)y) ? (int)x : (int)y)
#endif

#ifndef RECMIN
#define RECTMIN(x, y)	(((int)x < (int)y) ? (int)x : (int)y)
#endif

//	TODO: obsolete from 2.0; nuke this
/*
 * set lego clip area given a window system rectangle and the appropriate
 * raster xst, yst starting point
 */
#define SET_RECT_CLIP(a_fbc_base, a_xst, a_yst, a_rect) do {		\
	SET_CLIP(a_fbc_base,						\
		a_xst + a_rect->xmin, a_yst + a_rect->ymin,		\
		a_xst + a_rect->xmax, a_yst + a_rect->ymax);		\
} while (0)

//	TODO: obsolete from 2.0; nuke this
/*
 * get absolute start of Xgl window relative to display screen
 */
#define	GET_WINDOW_ABSXY_SCREEN_POSITION(a_w, a_xst, a_yst) do {	\
	a_xst = a_w->x;							\
	a_yst = a_w->y;							\
} while (0)

//	TODO: obsolete from 2.0; nuke this
#define CG6_FBC_SETUP(Base, Xoff, Yoff, Fgcolor, Bgcolor) do {		\
        while(((int)read_lego_fbc(Base + L_FBC_STATUS) &		\
            L_FBC_BUSY));						\
        SET_RASTEROFF(Base, Xoff, Yoff);				\
        SET_FCOLORREG(Base, Fgcolor);					\
	SET_BCOLORREG(Base, Bgcolor);					\
} while (0)

/* convert an Xgl_color (pointed to by in) to an actual index to
   store in the GX memory (output) */
#define CG6_SW_CONVERT_COLOR(input, output)                   \
if (mapper) {                                           \
	(*(mapper))(cmap, (Xgl_color *) (input),           \
	    &(output));                                    \
    output = GET_HW_PXL(output, (i2h));                       \
} else                                                  \
    output = GET_HW_PXL(((Xgl_color *) (input))->index, (i2h));

/* convert an Xgl_color (pointed to by in) to an actual index to
   store in the GX memory (output); no mapper assumed */
#define CG6_SW_CONVERT_COLOR_NO_MAPPER(input, output)         \
    output = GET_HW_PXL(((Xgl_color *) (input))->index, (i2h));

/* convert an Xgl_color to an actual index; assume no mapper and
   identity mapping of i2h */
#define CG6_SW_CONVERT_COLOR_SIMPLE(input, output)		\
    output = ((Xgl_color *) input)->index;

// store 2d points to lego AFAP
#define XGLI_GX_STORE_2D(p, base, x, y)				\
y=p[1]; x=p[0];							\
TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x;

// store 3d points to lego AFAP
#define XGLI_GX_STORE_3D(p, base, x, y, z)			\
z=p[2]; y=p[1]; x=p[0];						\
TEC_FLOAT(base,2)=z; TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x;

//	TODO: obsolete from 2.0; nuke this?
/************************************************************************/
/* The following macros are used to get data from memory and store them
  into the GX geometry registers. They order the loads/stores for
  better performance, since the compiler has no way of knowing that
  the loads and stores can be interleaved */

#define	CG6_STORE_2D(pptr, lego_x, x, y)	\
y=pptr[1]; x=pptr[0]; lego_x[1]=y; lego_x[0]=x;

#define	CG6_STORE_2DH(pptr, lego_x, x, y, w)				\
w=pptr[2];y=pptr[1];x=pptr[0]; lego_x[3]=w;lego_x[2]=0;lego_x[1]=y;lego_x[0]=x;

#define	CG6_STORE_TRI_2D(pptr, lego_x, x, y)	\
y=pptr[1]; x=pptr[0]; lego_x[1]=y; lego_x[0]=x;	\
y=pptr[3]; x=pptr[2]; lego_x[1]=y; lego_x[0]=x;	\
y=pptr[5]; x=pptr[4]; lego_x[1]=y; lego_x[0]=x;

#define	CG6_STORE_QUAD_2D(pptr, lego_x, x, y)	\
y=pptr[1]; x=pptr[0]; lego_x[1]=y; lego_x[0]=x;	\
y=pptr[3]; x=pptr[2]; lego_x[1]=y; lego_x[0]=x;	\
y=pptr[5]; x=pptr[4]; lego_x[1]=y; lego_x[0]=x;	\
y=pptr[7]; x=pptr[6]; lego_x[1]=y; lego_x[0]=x;

#define	CG6_STORE_3D(pptr, lego_x, x, y, z)				\
z=pptr[2]; y=pptr[1]; x=pptr[0]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;

#define	CG6_STORE_3DH(pptr, lego_x, x, y, z, w)				\
w=pptr[3]; z=pptr[2]; y=pptr[1]; x=pptr[0]; lego_x[3]=w; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;

#define	CG6_STORE_TRI_3D(pptr, lego_x, x, y, z)				\
z=pptr[2]; y=pptr[1]; x=pptr[0]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;	\
z=pptr[5]; y=pptr[4]; x=pptr[3]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;	\
z=pptr[8]; y=pptr[7]; x=pptr[6]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;

#define	CG6_STORE_QUAD_3D(pptr, lego_x, x, y, z)			\
z=pptr[2]; y=pptr[1]; x=pptr[0]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;	\
z=pptr[5]; y=pptr[4]; x=pptr[3]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;	\
z=pptr[8]; y=pptr[7]; x=pptr[6]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;	\
z=pptr[11]; y=pptr[10]; x=pptr[9]; lego_x[2]=z; lego_x[1]=y; lego_x[0]=x;

#define	CG6_BUMP_PTR(pptr, pt_size)			\
	pptr = (Xgl_sgn32 *) ( (char *) pptr + pt_size )

#define	CG6_BUMP_COLOR(color, offset)			\
	color = (Xgl_sgn32 *) ( (char *) color + offset )

#define	CG6_BUMP_NORMAL(normal, offset)			\
	normal = (float *) ( (char *) normal + offset )

/* This macro tests for h/w failure of any kind without having to draw
   the object. And with FBC_STATUS; non-zero => failure */
#define CG6_DO_IT_IN_SW                                                 \
	(L_FBC_TEC_EXCEPTION | L_FBC_FULL | L_FBC_UNSUPPORTED_ATTR |    \
	L_FBC_ACC_OVERFLOW | L_FBC_TEC_HIDDEN | L_FBC_DRAW_SOFTWARE )


/************************************************************************/
/* The following macros are used to update the "flags" and "colors"
   words for drawing triangle and quad edges in polygon/msp codes
 */

#define	CG6_RENDER_DCLS					\
Xgl_sgn32               pt_size, flags, colors;		\
Xgl_sgn32               * fbc_base, * tec_base, * lego_x, * pptr,		\
			w, z, y, x, col_ix;		\
void                    *((*mapper)());		\
Xgl_cmap                cmap;		\
Xgl_usgn32              * i2h;		\
Xgl_sgn32               status;		\
Xgl_sgn32               clipmask;		\
Xgl_usgn32              action_flags;		\
Xgl_sgn32               flag_offset;		\
Xgl_sgn32               color_offset;

#define	CG6_RENDER_SETUP		\
if (action_flags & CG6_FLAGS_DO_EDGE_FLAGS)		\
	flag_offset = cached_data->flag_offset;		\
if (action_flags & CG6_FLAGS_DO_EDGE_COLOR) {		\
	color_offset = cached_data->color_offset;		\
	i2h = cached_data->i2h;		\
	mapper = cached_data->mapper;		\
	cmap = cached_data->cmap;		\
}

#define	CG6_RENDER_SETUP_FLAGS		\
if (action_flags & (CG6_FLAGS_IS_HOLLOW | CG6_FLAGS_DO_EDGES)) {	\
	flags = 0;	\
	if (action_flags & CG6_FLAGS_IS_HOLLOW) {	\
		if (xgli_cur_op != XGL_OP_XGL_TRIANGLE_STRIP 	\
		    && xgli_cur_op != XGL_OP_XGL_TRIANGLE_STAR \
		    && xgli_cur_op != XGL_OP_XGL_QUADRILATERAL_MESH)	\
			flags |= CG6_EF_HOL_ALL;	\
	}	\
	if (!(action_flags & CG6_FLAGS_DO_EDGE_FLAGS))	\
		flags |= CG6_EF_ALL;	\
	if (action_flags & CG6_FLAGS_DO_EDGE_COLOR)	\
		colors = 0;	\
}

#define CG6_RENDER_UPDATE(bit, byte)                            \
if (action_flags & CG6_FLAGS_DO_EDGE_FLAGS)			\
	if ((pptr[flag_offset] & XGL_DRAW_EDGE))		\
		flags |= bit;                                   \
if (action_flags & CG6_FLAGS_DO_EDGE_COLOR) {			\
	CG6_SW_CONVERT_COLOR(&pptr[color_offset], col_ix);	\
	colors |= col_ix << byte;         			\
}

/* we need a different update for ts/qm because they have no
   edge colors, and two flag bits per vertex. */
#define	CG6_RENDER_TSQM_UPDATE(pptr, mask, bit)			\
if (action_flags & CG6_FLAGS_DO_EDGE_FLAGS)                     \
	if (pptr[flag_offset] & mask)				\
		flags |= bit;

/* if (action_flags & CG6_FLAGS_IS_HOLLOW) */
#define	CG6_RENDER_TSQM_UPDATE_HOLLOW(bit)			\
	flags |= bit;

/* value is TRUE if we're using facet data, FALSE otherwise */
#define	CG6_USING_FACETS(npg, facets)		\
	((facets) && ((npg) <= (facets)->num_facets) &&	\
	(((facets)->facet_type == XGL_FACET_COLOR) ||	\
	  (facets->facet_type == XGL_FACET_COLOR_NORMAL)))

/* Status initialization macros --
   There are three registers that affect FBC drawing status:
   tec clipcheck, fbc clipcheck, and fbc status (acc overflow only).
   The hardware pipelines can leave these registers in a state where
   future drawing operations might fail (for example, a line is clipped,
   a vertex of the line is loaded, causing a clip exception, and
   then a FBC-only line is drawn. This last draw will fail because
   fbc_clipcheck still has the data for the previous line.

   The lego will initialize some registers if you initialize others.
   Specifically, if the tec clipcheck is initialized, AND there is an
   autoload from the tec to the fbc, then fbc_clipcheck is initialized.
   Rather than save a fbc load, I decided to keep the code robust and
   always initialize all needed registers. The code does the following:

   A. Before drawing in H/W pipeline:
	if (tec used)
		reset tec clipcheck to correct value
	reset fbc clipcheck
	if (fbc acc overflow)
		reset fbc acc overflow

   B. Before doing copy raster, new frame, or s/w renderers:
	reset tec clipcheck to 0
	reset fbc clipcheck
	if (fbc acc overflow)
		reset fbc acc overflow

   C. While processing a s/w exception (in h/w pipeline):
	< call s/w to draw object >
	if (tec used)
		reset tec clipcheck to correct value
	reset fbc clipcheck
	if (fbc acc overflow)
		reset fbc acc overflow
	reset fcolor (s/w may have mangled it; s/w must restore
	   everything else)

NOTE: I had to add a tec clipcheck initialization because even if you
aren't using the TEC, a tec exception left over can still cause
fbc drawing to fail. So, what happens now is that the H/W macros always
set the tec clipcheck to the proper value for the pipeline, the s/w
exceptions always RESET the clipcheck to the proper value for the
pipeline, and the FBC-only renderers just zero it (knowing that it
will be reset to the correct value when needed)
*/

/* These macros are for case A above */
#define	CG6_RESET_TEC_AND_FBC_STATUS(tec_base, fbc_base)	\
	if (cached_data->action_flags & CG6_FLAGS_DO_TEC)	\
		tec_base[L_TEC_CLIPCHECK] = cached_data->clipcheck;\
	fbc_base[L_FBC_CLIPCHECK] = 0;				\
	if (fbc_base[L_FBC_STATUS] & L_FBC_ACC_OVERFLOW) {	\
		WAIT_UNTIL_READY(fbc_base);			\
		fbc_base[L_FBC_STATUS] = L_FBC_ACC_CLEAR;	\
	}

/* These macros are for case B above */
#define	CG6_RESET_FBC_STATUS(tec_base, fbc_base)		\
	tec_base[L_TEC_CLIPCHECK] = 0;				\
	fbc_base[L_FBC_CLIPCHECK] = 0;				\
	if (fbc_base[L_FBC_STATUS] & L_FBC_ACC_OVERFLOW) {	\
		WAIT_UNTIL_READY(fbc_base);			\
		fbc_base[L_FBC_STATUS] = L_FBC_ACC_CLEAR;	\
	}

/* These macros are for case C above  */
#define	CG6_RESTORE_STATUS(tec_base, fbc_base, clr)		\
	if (cached_data->action_flags & CG6_FLAGS_DO_TEC)	\
		tec_base[L_TEC_CLIPCHECK] = cached_data->clipcheck;\
	fbc_base[L_FBC_CLIPCHECK] = 0;				\
	if (fbc_base[L_FBC_STATUS] & L_FBC_ACC_OVERFLOW) {	\
		WAIT_UNTIL_READY(fbc_base);			\
		fbc_base[L_FBC_STATUS] = L_FBC_ACC_CLEAR;	\
	}							\
	fbc_base[L_FBC_FCOLOR] = clr;


#endif	/* _XGLI_GXMAC_H */
