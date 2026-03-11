/*
 * @(#)cmath.h 2.1 90/01/18
 *
 */
/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1989, 1987 by Sun Microsystems, Inc.      *
 *                                                           *
 *   This program is protected by Federal Copyright Law.     *
 *   No part of this program may be reproduced, stored in    *
 *   a retrieval system, translated, transcribed, or         *
 *   transmitted, in any form or by any means manual,        *
 *   electric, electronic, electro-magnetic, mechanical,     *
 *   optical, or otherwise, without prior explicit written   *
 *   permission from Sun Microsystems, Inc.                  *
 *                                                           *
 *************************************************************
 */

#define	FIXED16		((int32)16)	/* used for 16/16 fixed point manipulation */
#define	FIXED16FACTOR	((FLOAT)(1<<FIXED16))

/*----------------------------------------------------------*/
/*  
   Convert FLOAT number <*p> to FIXEDPOINT number <*r>
 */

#define	math_dToFixedPoint(r,p,f) {(*r) = math_iRound((*p)*(FLOAT)(1<<f)); }


/*----------------------------------------------------------*/
/*
	Convert a 16/16 fixed point number <*p> into a FLOAT <*r>.
*/

#define math_Convert16FixedToDouble(r,p) { (*r) = ( ((FLOAT)(*p))/(FIXED16FACTOR)); }

/*----------------------------------------------------------*/

/* 
    rounding of a fixed point number <n> with <f> bits of fraction 
    returns result.
*/

extern int32	math_RoundFixedPoint(/*n, f*/);
/*  int32	n, f;   */

extern int32	math_RoundFixedPointShort(/*n, f */);
/*  int32	n, f;   */

extern int32	math_FloorFixedPoint(/*n, f*/);
/*  int32	n, f;   */

extern int32 math_CeilingFixedPoint(/*n, f*/);
/*  int32	n, f;   */
