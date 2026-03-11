#ident "@(#)config.h	23.7 91/08/20 LIBSHAPES/INCLUDE SMI"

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
 * Machine configuration file
 */

#ifndef _SH_CONFIG_
#define _SH_CONFIG_

/*
    This file defines a number of types and constants appropriate
    to a specific CPU, Frame-buffer, operating-system and compiler
    combination.

    When porting X11-NeWS to your system, you may have to change
    these types and constants.

    Two "standard" combinations are provided, and one of these
    can be chosen by defining:

    #define STD_BIGEND 1	:standard set for big-endian machines,

    or:

    #define STD_LITTLEEND 1	:standard set for little-endian machines.

    Instead of using these standard sets, you could define a set
    appropriate to your system.

*/

/*  choose the standard-bigendian set */
#define STD_BIGEND 1

#define _LITTLEENDIAN	1	/* Least significant bit first */
#define _BIGENDIAN	2	/* Most significant bit first */

/*
 * Sgn*		-- for use as signed numbers
 * Unsgn*	-- for use as unsigned numbers and bits
 */

#ifdef STD_BIGEND
#ifndef _portable_h_
/*
 * 32 bit ints and longs, 16 bit shorts, 8 bit chars.   Big endian cpu.
 */
typedef long		Sgn32;
typedef short		Sgn16;
typedef char		Sgn8;

typedef unsigned long	Unsgn32;
typedef unsigned short	Unsgn16;
typedef unsigned char	Unsgn8;
#endif

#define CPU_BYTE_ORDER	_BIGENDIAN
#define CPU_BIT_ORDER	_BIGENDIAN
#endif

#ifdef STD_LITTLEEND
#ifndef _portable_h_
/*
 * 32 bit ints and longs, 16 bit shorts, 8 bit chars.   Little endian cpu.
 */
typedef long		Sgn32;
typedef short		Sgn16;
typedef char		Sgn8;

typedef unsigned long	Unsgn32;
typedef unsigned short	Unsgn16;
typedef unsigned char	Unsgn8;
#endif

#define CPU_BYTE_ORDER	_LITTLEENDIAN
#define CPU_BIT_ORDER	_LITTLEENDIAN
#endif

/*
 * If your display has a different memory layout than your cpu, 
 * these defines will need to be changed accordingly.
 */
#define	FB_BYTE_ORDER	CPU_BYTE_ORDER
#define	FB_BIT_ORDER	CPU_BIT_ORDER

#ifndef CAT
#ifdef __STDC__
#define CAT(a,b) a##b
#else
#undef  IDENTIFIER
#define IDENTIFIER(x) x
#define CAT(a,b) IDENTIFIER(a)b
#endif
#endif  /* CAT */

#if defined(SYSV) && !defined(sun)
#define USE_ALLOCA 0
#else
#define USE_ALLOCA 1
#endif /*SYSV*/

#if USE_ALLOCA != 0
#include <alloca.h>
#define ALLOCATE_LOCAL(size)    alloca(size)
#define DEALLOCATE_LOCAL(p)     /* P the ALLOCATE_LOCAL return value. */

#else

extern char *malloc();
#define ALLOCATE_LOCAL(size)    palloc((Pool*) NULL, (size))
#define DEALLOCATE_LOCAL(p)     pfree(p)

#endif /* USE_ALLOCA */

#endif /* _SH_CONFIG_ */
