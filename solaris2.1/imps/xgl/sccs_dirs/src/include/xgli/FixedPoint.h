/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_FIXEDPOINT_H
#define _XGLI_FIXEDPOINT_H

#pragma ident	"@(#)FixedPoint.h	1.5	92/10/23 SMI"	/* SOURCE	*/


typedef int Xgli_fixed_xy;                /* Fixed-point for XY */
typedef int Xgli_fixed_z;                 /* Fixed-point for Z */

#define XGLI_FIX_XY_SHIFT 19              /* s:12.19 */
#define XGLI_MASK_XY      0xfff80000
   
#define XGLI_EP_BIT_MASK  0xffff0000      /* Bits used in end-point calculations*/

/* Z values are encoded in the fractional part of the fixed
   point number.
   XGLI_FLOAT_TO_FIX_Z(x) and XGLI_FIX_TO_FLOAT_Z(x) originally
   use XGLI_FIX_Z_SHIFT instead of XGLI_FIX_Z_FRACT to do normalization,
   but normalization is not needed anymore.
 */

#define XGLI_FIX_Z_SHIFT  30              /* s:1.24:6 */
#define XGLI_Z_BITS       24
#define XGLI_FIX_Z_FRACT  (XGLI_FIX_Z_SHIFT - XGLI_Z_BITS)
#define XGLI_Z_MASK       0x00ffffff

#define XGLI_MULT_SHIFT   10              /* s3.10 into multiplier */

/* Convert from floating-point to fixed-point */
#define XGLI_FLOAT_TO_FIX_XY(x) \
        ((Xgli_fixed_xy)((x) * (double)(1 << XGLI_FIX_XY_SHIFT)))

#define XGLI_FLOAT_TO_FIX_Z(x) \
        ((Xgli_fixed_z)((x) * (double)(1 << XGLI_FIX_Z_FRACT)))


/* Convert from fixed-point to floating-point */
#define XGLI_FIX_TO_FLOAT_XY(x)   ((float)(x) / (double)(1 << XGLI_FIX_XY_SHIFT))
#define XGLI_FIX_TO_FLOAT_Z(x)    ((float)(x) / (float) (1 << XGLI_FIX_Z_FRACT))

/* Convert from integer to fixed-point */
#define XGLI_INT_TO_FIX_XY(x)     ((x) << XGLI_FIX_XY_SHIFT)
/* Convert from fixed-point to integer */
#define XGLI_FIX_TO_INT_XY(x)     ((x) >> XGLI_FIX_XY_SHIFT)
        
/* Functions to extract bits from XY */
#define XGLI_FRACT_XY(x)          ((x) & ~XGLI_MASK_XY)
#define XGLI_FLOOR_XY(x)          ((x) & XGLI_MASK_XY)

/*
 * Extract Z or XY from fixed-point numbers returning the usable part.
 * 
 */
#define XGLI_EXTRACT_Z(x) \
                (((x) >> XGLI_FIX_Z_FRACT) & XGLI_Z_MASK)

#define XGLI_EXTRACT_XY(x) XGLI_FIX_TO_INT_XY(x)
 
/* 
 * Take a usable, integer value of Z or RGB and return a fixed-point number.
 * For completeness, there is also an INSERT_XY macro
 */
#define XGLI_INSERT_Z(x) \
                (((x) & XGLI_Z_MASK) << XGLI_FIX_Z_FRACT)

#define XGLI_INSERT_XY(x) XGLI_INT_TO_FIX_XY(x)


#endif  /* _XGLI_FIXEDPOINT_H */
