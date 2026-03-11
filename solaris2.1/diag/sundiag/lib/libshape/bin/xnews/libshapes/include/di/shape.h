#ident "@(#)shape.h	23.6 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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
 * SHAPE.H - Internal SHAPE Object Information
 */

#ifndef	_SH_SHAPE_INT

/*
 * Type for a shape entry. Must match the declarations
 * in the SHAPE object in sh_SHAPE.ah.
 */

#ifdef NEWSHAPE 
typedef	Sgn32	ENTRY; /* was Sgn16 */
typedef	Unsgn32	UENTRY; /* Added for use in sh_access.h */
#else
typedef	Sgn16	ENTRY;
typedef	Unsgn16	UENTRY;
#endif /* NEWSHAPE */


/*
 * Shape object limits and markers
 */

#ifdef NEWSHAPE
/* these are not at the limit of (2^32)-1 in order to handle math overflow */
/* instead they are at (2^29)-1 */
#define SH_XMIN      (-536870911)
#define SH_YMIN      (-536870911)
#define SH_XMAX      (536870911)	
#define SH_YMAX      (536870911)
#else
#define SH_XMIN      (-32766) /* 16 bit, will overflow to long correctly */
#define SH_YMIN      (-32766)
#define SH_XMAX      (32767)
#define SH_YMAX      (32767)

#ifndef X_EOL
#define	X_EOL	(-32767)	/* end of X list */
#define	Y_EOL	(-32768)	/* end of Y list */
#endif
#endif /* NEWSHAPE */

/* 
 * The SHAPE_SIZE field contains the size of a shape if it is
 * rectangular or empty. If the shape has a data area, the
 * size is the size of the data object.
 *   0			byte size of empty shape
 *   SHAPE_RECT_SIZE	byte size of rectangular shape (in sh_SHAPE.ah)
 *   SHAPE_NO_SIZE	size marker which indicates a data area exists
 *
 *   SHAPE_LARGE_SIZE	smallest byte size which produces a data area
 */
#define	SHAPE_LARGE_SIZE (8 * sizeof(ENTRY))
#define	SHAPE_NO_SIZE	0xff
#define	SHAPE_RECT_CLIP	(SHAPE_REPEAT << 1) /* internal for Display_Shape */

/*
 * SHAPE_SPECIAL is set when the shape is made up of rectangles that contain
 * 	single xspans per yspan and are each only 1 scanline high.  These
 *	special shapes are produced by the curve code and the two edge
 *	active polygon scanline conversion code.
 */
#define	SHAPE_SPECIAL	1
#define	SHAPE_FLIP_Y	2
#define	ShapeHasData(s)		((s)->SHAPE_SIZE == SHAPE_NO_SIZE)
#define	ShapeSpecial(s)		((s)->shape_flags & SHAPE_SPECIAL)
#define ShapeFlipY(s)		((s)->shape_flags & SHAPE_FLIP_Y)

/*
 * Access to SHAPE data is internal only
 * shape_flags	shape flags, mark what kind of shape it is.
 * shape_start	(ENTRY *) -> start of data object. This macro only
 *		works if you have a data area (ShapeHasData(s) is true)
 * shape_data	(ENTRY *) -> start of data area. Works whether the
 *		shape is rectangular or not.
 * For rectangular shapes, the bounding box in the header is also
 * the data area. For non-rectangular, non-empty shapes, the data
 * is pointed to by shape_obj (which is overlaid on top of the
 * shape_xeol, shape_yeol fields).
 */
#define shape_flagsget(s) ((s)->shape_flags)

#define shape_startget(s) ((ENTRY *) (s)->shape_obj)

#define shape_dataget(s) (((s)->SHAPE_SIZE > SHAPE_RECT_SIZE) ? \
	((ENTRY *) (s)->shape_obj) : (&(s)->SHAPE_YMIN))


#define	_SH_SHAPE_INT
#endif	/* _SH_SHAPE_INT */
