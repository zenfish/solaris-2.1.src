/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGL_XGL_DATA_H
#define _XGL_XGL_DATA_H

#pragma ident	"@(#)xgl_data.h	1.4	92/10/23 SMI"	/* From XGL 2.0, xgl_data.h 1.8	*/


/*
 * Data types
 */

/* Integers strictly for calculations (no ASCII operations) */
typedef		long		Xgl_sgn32;	/* 32-bit signed integer */
typedef		unsigned long	Xgl_usgn32;	/* 32-bit unsigned integer */
typedef		short		Xgl_sgn16;	/* 16-bit signed integer */
typedef		unsigned short	Xgl_usgn16;	/* 16-bit unsigned integer */
typedef		char		Xgl_sgn8;	/* 8-bit signed integer */
typedef		unsigned char	Xgl_usgn8;	/* 8-bit unsigned integer */

/* Signed 16.16 binary fixed-point */
typedef		Xgl_sgn32	Xgl_fract;

/* Logical value -- boolean */
typedef		int     	Xgl_boolean;	/* TRUE or FALSE */

#ifndef		FALSE
#define		FALSE		0
#endif

#ifndef		TRUE
#define		TRUE		1
#endif

#endif /* _XGL_XGL_DATA_H */
