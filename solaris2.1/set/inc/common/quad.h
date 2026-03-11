/*	Copyright (c) 1989 AT&T					*/
/*	  All Rights Reserved  					*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _QUAD_H
#define _QUAD_H

#ident	"@(#)quad.h	6.1"

/* Header file for SPARC ABI quadruple-precision library support;
** corresponds to the ANSI C "long double" type.  These routines
** should not be called directly by users; the compiler will emit
** calls to these functions corresponding to arithmetic operations,
** comparisons, casts, etc. on "long double"s at the C source code
** level.
*/

/* Work around inability of pre-ANSI compilers to */
/* pass and return floats and long doubles.	  */
#ifdef __STDC__
typedef long double QUAD;
typedef float SINGLE;
#else	/* non-ANSI */
typedef struct { unsigned parts[4]; } QUAD;
typedef int SINGLE;		/* note a type pun is necessary here */
#endif

enum fcc_type			/* don't depend on these numeric values; */
	{			/* use the mnemonics provided */
	fcc_equal	= 0,
	fcc_less	= 1,
	fcc_greater	= 2,
	fcc_unordered	= 3	/* result of comparison of NaN with anything */
	} ;

/* If possible, use ANSI prototypes, otherwise ignore parameter types. */
#undef _A
#ifdef __STDC__
#define _A(x) x
#else
#define _A(x) ()
#endif

/* operations */
QUAD _Q_neg _A(( QUAD ));		/* returns -x */
QUAD _Q_add _A(( QUAD, QUAD ));		/* returns x + y */
QUAD _Q_sub _A(( QUAD, QUAD ));		/* returns x - y */
QUAD _Q_mul _A(( QUAD, QUAD ));		/* returns x * y */
QUAD _Q_div _A(( QUAD, QUAD ));		/* returns x / y */
QUAD _Q_sqrt _A(( QUAD ));		/* return sqrt(x) */

/* comparisons */
enum fcc_type _Q_cmp _A((QUAD, QUAD));	/* compare x and y; exception	*/
					/* only on signaling NaN	*/
enum fcc_type _Q_cmpe _A((QUAD, QUAD));	/* compare x and y; exception	*/
					/* on any NaN			*/

/* predicates */
int _Q_feq _A(( QUAD, QUAD ));		/* return TRUE if x == y */
int _Q_fne _A(( QUAD, QUAD ));		/* return TRUE if x != y */
int _Q_fgt _A(( QUAD, QUAD ));		/* return TRUE if x >  y */
int _Q_fge _A(( QUAD, QUAD ));		/* return TRUE if x >= y */
int _Q_flt _A(( QUAD, QUAD ));		/* return TRUE if x <  y */
int _Q_fle _A(( QUAD, QUAD ));		/* return TRUE if x <= y */

/* conversions */
QUAD _Q_stoq _A(( float ));		/* convert single to quad */
QUAD _Q_dtoq _A(( double ));		/* convert double to quad */
QUAD _Q_itoq _A(( int ));		/* convert int to quad */
QUAD _Q_utoq _A(( unsigned int ));	/* convert unsigned int to quad */

SINGLE _Q_qtos _A(( QUAD ));		/* convert quad to single */
double _Q_qtod _A(( QUAD ));		/* convert quad to double */
int _Q_qtoi _A(( QUAD ));		/* convert quad to int */
unsigned int _Q_qtou _A(( QUAD ));	/* convert quad to unsigned int */

#undef _A
#endif	/* _QUAD_H */
