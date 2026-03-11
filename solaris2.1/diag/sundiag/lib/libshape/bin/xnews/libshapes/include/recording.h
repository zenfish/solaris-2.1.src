#ident "@(#)recording.h	1.5 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 *	NeWSplate recording format
 */


/*
 * supported opcodes
 */
#define	OP_LOAD		0
#define OP_RENDERI	1
#define	OP_RENDER	2
#define OP_INITPAGE	12
#define OP_COPYPAGE	13
#define OP_SYNC		14
#define OP_COMMENT	60
#define OP_DEBUG	61

/*
 * known object types
 */
#define	T_SHAPE_rectangular	0
#define	T_SHAPE_special		1
#define	T_SHAPE_normal		2
#define	T_GLYPH			3
#define	T_VECTOR		4
#define	T_IMAGE_rectangular	5
#define	T_IMAGE_special		6
#define	T_IMAGE_normal		7
#define	T_IMAGEMASK_rectangular	8
#define	T_IMAGEMASK_special	9
#define	T_IMAGEMASK_normal	10
#define	T_TRAPEZON		11
#define T_IMAGE_fast		12
#define T_GLYPH_x		13

/*
 * available context register
 */
#define R_COLOR_short		0
#define R_COLOR			1
#define R_SCREEN		2
#define R_CLIP_SHAPE_rectangular 3
#define R_CLIP_SHAPE_special	4
#define R_CLIP_SHAPE_normal	5
#define R_CLIP_SHAPE_null	9
#define R_TRANSFER		6
#define R_RASTER		7
#define R_RASTER_ref		8
#define R_UCR			10
#define R_BG			11

/* color space */
#define CS_GRAY	0
#define CS_RGB	1
#define CS_CIE	2
#define CS_CMYK	3


union typeword {
	unsigned short	word;
	struct {
		unsigned short code:2;
		unsigned short reg:4;
		unsigned short cs:2;
		unsigned short value:8;
	} f0;
	struct {
		unsigned short code:2;
		unsigned short type:4;
		unsigned short field1:5;
		unsigned short field0:5;
	} f1;
	struct {
		unsigned short code:4;
		unsigned short flags:2;
		unsigned short cs:2;
		unsigned short depth:3;
		unsigned short hibits:5;
	} f2;
	struct {
		unsigned short code:4;
		unsigned short n:12;
	} f3;
	struct {
		unsigned short code:6;
		unsigned short n:10;
	} f4;
};

#define tw_g1code	f0.code
#define tw_g2code	f2.code
#define tw_g3code	f4.code
#define tw_code		f4.code
#define tw_reg		f0.reg
#define tw_type 	f1.type
#define tw_cs		f0.cs
#define tw_ch		f0.cs
#define tw_val		f0.value
#define tw_flags 	f2.flags
#define tw_n		f3.n
#define tw_nw		f4.n
#define tw_hibits0	f1.field0
#define tw_hibits1	f1.field1
#define tw_fmt		f1.field0
#define tw_depth	f2.depth

#define HIBITS(x,y) ((x>>13)&0x18 | (y>>16)&7)

struct render_glyph {
	union typeword instr;
	unsigned short	y_pos;
	unsigned short	x_pos;
	unsigned short	gl_id[2];
};

struct renderi_glyph {
	union typeword instr;
	unsigned short	y_pos;
	unsigned short	x_pos;
	unsigned short	gl_id[2];
	unsigned short	gl_width;
	unsigned short	gl_height;
	unsigned short	gl_linebytes;
};

struct renderi_shape {
	union typeword instr;
	unsigned short shape_ymin;
	unsigned short shape_ymax;
	unsigned short shape_xmin;
	unsigned short shape_xmax;
};

struct GLhead {
	unsigned short	y_pos;
	unsigned short	x_pos;
	unsigned short	gl_id[2];
	unsigned short	gl_width;
	unsigned short	gl_height;
	unsigned short	gl_linebytes;
};

struct SCR_hdr {
	unsigned short	width;
	unsigned short	height;
	unsigned short	displ;
};

struct screen_record {
	union typeword instr;
	unsigned short	width;
	unsigned short	height;
	unsigned short	displ;
};

struct renderi_vect {
	union typeword instr;
	unsigned short	vec_y0;
	unsigned short	vec_y1;
	unsigned short	vec_x0;
	unsigned short	vec_x1;
};

#define FLG_RESET  2
#define FLG_CLRGLC 1

struct op_initpage {
	union typeword instr;
	unsigned short height;
	unsigned short width;
};

struct color_rgb {
	union typeword instr;
	unsigned char g;
	unsigned char b;
};

struct raster_record {
	union typeword	instr;
	unsigned short	height;
	unsigned short	width;
	unsigned short	linebytes;
};

struct render_image {
	union typeword	instr;
	unsigned short	ras_ref;
	float		ctm[3][2];
	unsigned short shape_ymin;
	unsigned short shape_ymax;
	unsigned short shape_xmin;
	unsigned short shape_xmax;
};

