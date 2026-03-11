#ident "@(#)sh_point.h	23.10 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * POINT.H - Shapes POINT structures and macros
 */

#ifndef	_SH_POINT

/*
 * Point Types.
 * The defines below construct the possible values for the type
 * field of a POINT structure. The POINT type contains information
 * on what kind of coordinates and what kind of drawing operation.
 * The low-order 4 bits determine the coordinates, the next highest
 * 4 bits determine the opcode. Although the high order byte of the
 * point type is not currently being used, it is reserved for Shapes
 * future extensions. The high order word of the 32-bit point type
 * is available for device-specific use within PATHs.
 *
 *	07 06 05 04 03 02 01 00
 *	-- -- -- --------------
 *	    | |    |    |  |  |__ 2D (always)
 *	    | |    |    |  |_____ homogeneous
 *	    | |    |    |________ fract/float
 *	    | |    |_____________ opcode (move, line, ...)
 *	    | |__________________ relative/absolute
 *	    |____________________ more opcode
 *
 * Note: The generic implementation of Point_Transform and
 * InversePoint_Transform depends on the order of these bits.
 */
typedef short PT_type;

#define	PT_BIN2D	0	/* binary 2D */
#define	PT_BIN2H	2	/* binary 2H */
#define	PT_FLT2D	4	/* floating 2D */
#define	PT_FLT2H	6	/* floating 2H */

/*
 * POINT opcodes
 * PT_REL bit set for relative coordinates
 */
#define	PT_REL		PT_MOVEREL

#define	PT_MOVE		(0<<3)	/* move absolute */
#define	PT_LINE		(1<<3)	/* line absolute */
#define	PT_CURVE	(2<<3)	/* curve */
				/* padding to make rel/abs a bit */
#define	PT_MOVEREL	(4<<3)	/* move relative */
#define	PT_LINEREL	(5<<3)	/* line relative */
#define	PT_VTXNORM	(6<<3)	/* vertex normal vector */
#define	PT_AREANORM	(7<<3)	/* area (polygon) normal vector */
#define	PT_OP_MAX	(8<<3)	/* max opcode */

#define sh_path_op(o,t) ((o) | (t))

#define	Point_Op(p) ((((POINT_B2D *) (p))->t) & 0170)
#define	Point_Type(p) ((((POINT_B2D *) (p))->t) & 07)

/*
 * POINT path items
 */
#define	PT_LINE_B2D	sh_path_op(PT_LINE, PT_BIN2D)
#define	PT_LINE_F2D	sh_path_op(PT_LINE, PT_FLT2D)
#define	PT_MOVE_B2D	sh_path_op(PT_MOVE, PT_BIN2D)
#define	PT_MOVE_F2D	sh_path_op(PT_MOVE, PT_FLT2D)
#define	PT_LINEREL_B2D	sh_path_op(PT_LINEREL, PT_BIN2D)
#define	PT_LINEREL_F2D	sh_path_op(PT_LINEREL, PT_FLT2D)
#define	PT_MOVEREL_B2D	sh_path_op(PT_MOVEREL, PT_BIN2D)
#define	PT_MOVEREL_F2D	sh_path_op(PT_MOVEREL, PT_FLT2D)
#define	PT_CURVE_B2D	sh_path_op(PT_CURVE, PT_BIN2D)
#define	PT_CURVE_B2H	sh_path_op(PT_CURVE, PT_BIN2H)
#define	PT_CURVE_F2D	sh_path_op(PT_CURVE, PT_FLT2D)
#define	PT_CURVE_F2H	sh_path_op(PT_CURVE, PT_FLT2H)

/*
 * COLOR path items
 */
#define COL_INDEX	sh_path_op(PT_OP_MAX, 0)	/* color is an index */
#define COL_RGB		sh_path_op(PT_OP_MAX, 1)	/* color is RGB */
#define COL_HSV    	sh_path_op(PT_OP_MAX, 2)	/* color is HSV */

/*
 * Non-coordinate, non-color PATH items
 */
#define PATH_CLOSE	sh_path_op(PT_OP_MAX, 3)	/* path closure */
#define PATH_CLOSE_SUB	sh_path_op(PT_OP_MAX, 4)	/* subpath closure */
#define PATH_CURVE	sh_path_op(PT_OP_MAX, 5)	/* curve type,order */
#define PT_W		sh_path_op(PT_OP_MAX, 6)	/* homogeneous coord. */
#define PATH_END	sh_path_op(PT_OP_MAX, 8)	/* path end */

/*
 * POINT - typed coordinate data
 * All Shapes points are typed and the following structures are
 * used to represent them. All structures begin with a type field
 * telling what kind of coordinates follow. The X, Y, Z and W
 * coordinates are always in the same place in all structures
 * whether they are integer of floating. The type of a point
 * actually has 2 parts - the coordinate type and the opcode type.
 */
typedef struct { unsigned int t; int   x, y; } POINT_B2D;
typedef struct { unsigned int t; int   x, y, w; } POINT_B2H;
typedef struct { unsigned int t; float x, y; } POINT_F2D;
typedef struct { unsigned int t; float x, y, w; } POINT_F2H;

/*
 * The following POINT types and macros exist to defract 
 * FB_pen and CTX_RASTER_PEN in shapes. 
 */ 

#ifdef NEWSHAPE
#define POINT_2D         POINT_F2D
#define POINT_2H         POINT_F2H
#define Point_2D         Point_F2D
#define	Point_I2D        Point_F2D
/* this is an integer point for NEWSHAPE otherwise fract point */
typedef struct { unsigned int t; int   x, y; } POINT_BI2D;
#else
#define POINT_2D         POINT_B2D
#define POINT_2H         POINT_B2H
#define Point_2D         Point_B2D
#define	Point_I2D(p,a,b) (((POINT_B2D *) p)->t = PT_BIN2D, Coord_I2D(p,a,b))
#define POINT_BI2D       POINT_B2D
#endif /* NEWSHAPE */

typedef union
  {
   POINT_F2H f;
   POINT_B2H b;
   POINT_B2D i;
  } POINT;

/* this is TEMPORARY until the full defract checkin is complete 5/2/91 */
#ifndef NEWSHAPE
#define POINT_BF2H      POINT_B2H
#define Point_BF2H(p,a,b) (((POINT_BF2H *) p)->t = PT_BIN2H,\
                           ((POINT_BF2H *) p)->x = fracti(a),\
                          ((POINT_BF2H *) p)->y = fracti(b), p)
#define IncrPen(p,a,b)   (((POINT_BF2H *) p)->x += fracti(a),\
                          ((POINT_BF2H *) p)->y += fracti(b))
#define DecrPen(p,a,b)   (((POINT_BF2H *) p)->x -= fracti(a),\
                          ((POINT_BF2H *) p)->y -= fracti(b))
#endif /* NEWSHAPE */

/*
 * POSSIBLE PORTABILITY PROBLEM: WORD ORDER.  These definitions work
 * for both little- and big- endian machines. */

#ifdef	LITTLEENDIAN
typedef union
  {
   struct { unsigned short t, dd; int x, y; } b;
   struct { unsigned short t, dd; float x, y; } f;
  } PATH_POINT;
#else	/* LITTLEENDIAN */
typedef union
  {
   struct { unsigned short dd, t; int x, y; } b;
   struct { unsigned short dd, t; float x, y; } f;
  } PATH_POINT;
#endif	/* LITTLEENDIAN */

/*
 * The following coordinate type is for internal use only, it is not a public
 * coordinate type.
 */
typedef struct { short x, y; } COORD_2D;


/*
 * POINT macros.
 * The macros below define a POINT structure for all possible coordinate
 * types. The points defined by these macros cannot be used with Draw
 * because they have no draw opcodes, only coordinate types.
 *
 * The Point_Ixx and Coord_Ixx macros take integer coordinates
 * and product PT_BINxx points. They are included to make it easier
 * to specify integer coordinates. They do not represent another point type.
 *
 * Point_xxx - initializes point type and all coordinates
 * Coord_xxx - initializes only coordinates, assumes type is OK
 */
#define	Point_B2D(p,a,b) (((POINT_B2D *) p)->t = PT_BIN2D, Coord_B2D(p,a,b))
#define	Point_F2D(p,a,b) (((POINT_F2D *) p)->t = PT_FLT2D, Coord_F2D(p,a,b))
#define	Coord_2D(p, a, b) (((COORD_2D *) p)->x = a,\
		((COORD_2D *) p)->y = b, p)
#define	Coord_B2D(p, a, b) (((POINT_B2D *) p)->x = a,\
		((POINT_B2D *) p)->y = b, p)
#define	Coord_B2H(p, a, b, c) (((POINT_B2H *) p)->x = a,\
		((POINT_B2H *) p)->y = b,\
		((POINT_B2H *) p)->w = c, p)
#define	Coord_F2D(p, a, b) (((POINT_F2D *) p)->x = a,\
		((POINT_F2D *) p)->y = b, p)
#define	Coord_F2H(p, a, b, c) (((POINT_F2H *) p)->x = a,\
		((POINT_F2H *) p)->y = b,\
		((POINT_F2H *) p)->w = c, p)
#define	Coord_I2D(p, a, b) (((POINT_B2D *) p)->x = fracti(a),\
		((POINT_B2D *) p)->y = fracti(b), p)

#define Copy_Point_Fract(dst, src)                      \
do {                                                    \
    if (TypeFlt(((POINT_B2D *) (src))->t))              \
	Point_B2D((dst),                                \
		  fractf(((POINT_F2D *) (src))->x),     \
		  fractf(((POINT_F2D *) (src))->y));    \
    else                                                \
	Point_B2D(dst,                                  \
		  ((POINT_B2D *) (src))->x,             \
		  ((POINT_B2D *) (src))->y);            \
} while (0)

/****
 *
 * Coordinate Macros
 * TypeBin(t)	nonzero if binary coordinates 
 * TypeFlt(t)	nonzero if floating coordinates 
 * TypeDim(t)	returns dimensionality of coordinate 
 * TypeAbs(t)	nonzero if coordinate is absolute
 * TypeRel(t)	nonzero if coordinate is relative
 * MakeBin(t)	force type to be binary
 * MakeFlt(t)	force type to be float
 *
 ****/

#define	TypeBin(t) (!((int) (t)&PT_FLT2D))
#define	TypeFlt(t) ((int) (t)&PT_FLT2D)
#define	TypeAbs(t) ((int) (t)<PT_MOVEREL)
#define	TypeRel(t) ((int) (t)&PT_REL)
#define	MakeBin(t) ((t) &= ~PT_FLT2D)
#define	MakeFlt(t) ((t) |= PT_FLT2D)

#define	_SH_POINT
#endif	/* _SH_POINT */
