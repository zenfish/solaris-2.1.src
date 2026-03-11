/*      @(#)image_defs.h 1.4 89/04/18 Copyr 1988 Sun Microsystems, Inc */


#ifndef _image_defs_h
#define	_image_defs_h
/*
 *  Name:	image_defs.h
 *
 *  This file contains general definitions used for imaging functions.
 *
 */
/*
 *  Color definitions
 */
#define RED			0
#define GREEN			1
#define BLUE			2
#define OVERLAY			3

#define RED_MASK		1
#define GREEN_MASK		2
#define BLUE_MASK		4
#define	ALL_COLORS		(RED_MASK|GREEN_MASK|BLUE_MASK)

#define	ALL_PLANES		255

/*
 * Macros for min/max.
 */
#ifndef MIN
#define	MIN(a,b) (((a)<(b))?(a):(b))
#endif
#ifndef MAX
#define	MAX(a,b) (((a)>(b))?(a):(b))
#endif

#endif	/* !_image_defs_h */
