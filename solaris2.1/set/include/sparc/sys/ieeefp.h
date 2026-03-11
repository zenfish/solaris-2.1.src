/*
 * Copyright (C) 1987 by Sun Microsystems, Inc.
 */

#ifndef _SYS_IEEEFP_H
#define _SYS_IEEEFP_H

#pragma ident	"@(#)ieeefp.h	1.6 92/04/15 SunPro"

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * Sun types for IEEE floating point.
 */
enum fp_direction_type {	/* sparc rounding direction */
	fp_nearest	= 0,
	fp_tozero	= 1,
	fp_positive	= 2,
	fp_negative	= 3
};

enum fp_precision_type {	/* extended rounding precision */
	fp_extended	= 0,
	fp_single	= 1,
	fp_double	= 2,
	fp_precision_3	= 3
};

enum fp_exception_type {	/* exceptions according to bit number */
	fp_inexact	= 0,
	fp_division	= 1,
	fp_underflow	= 2,
	fp_overflow	= 3,
	fp_invalid	= 4
};

enum fp_class_type {		/* floating-point classes */
	fp_zero		= 0,
	fp_subnormal	= 1,
	fp_normal	= 2,
	fp_infinity   	= 3,
	fp_quiet	= 4,
	fp_signaling	= 5
};

#ifdef  __cplusplus
}
#endif

#endif	/* !defined(_SYS_IEEEFP_H) */
