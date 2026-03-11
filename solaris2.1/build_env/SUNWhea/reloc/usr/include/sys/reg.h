/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ifndef	_SYS_REG_H
#define	_SYS_REG_H

#pragma ident	"@(#)reg.h	1.20	92/08/12 SMI"	/* from SunOS 4.0 1.6 */

#include <sys/regset.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * One should note that everything in this file is of questionable value and
 * may be removed in a future release.
 */

/*
 * Location of the users' stored registers relative to R0.
 * Usage is u.u_ar0[XX] or as an index into a gregset_t array.
 *
 * Note that these names are provided as a compatibility aid for 4.x
 * porting.  It is prefered that the equivalent names defined in regset.h
 * be user (identical, but with a prefix of "REG_").  This file may be
 * removed in a future release.
 */
#define	PSR	(0)
#define	PC	(1)
#define	nPC	(2)
#define	Y	(3)
#define	G1	(4)
#define	G2	(5)
#define	G3	(6)
#define	G4	(7)
#define	G5	(8)
#define	G6	(9)
#define	G7	(10)
#define	O0	(11)
#define	O1	(12)
#define	O2	(13)
#define	O3	(14)
#define	O4	(15)
#define	O5	(16)
#define	O6	(17)
#define	O7	(18)

/* the following defines are for portability */
#define	PS	PSR
#define	SP	O6
#define	R0	O0
#define	R1	O1

/*
 * Register window definitions
 *
 * XXX-	Should be removed or moved to a machine (rather than architecture)
 *	dependent file.
 */
#define	NWINDOW		7			/* # of implemented windows */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_REG_H */
