/*	@(#)libm_protos.h 1.1 92/03/26 SMI	*/

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

#ifdef __STDC__
#define	__P(p)	p
#else
#define	__P(p)	()
#endif

#include <sys/ieeefp.h>

extern double __k_cos __P((double, double));
extern double __k_sin __P((double, double));
extern double __k_tan __P((double, double, int));
extern int __rem_pio2 __P((double, double *));
extern int __rem_pio2m __P((double *, double *, int, int, int, const int *));
extern double aint __P((double));
extern double anint __P((double));
extern double expm1 __P((double));
extern int ilogb __P((double));
extern double log1p __P((double));
extern double rint __P((double));
extern double scalbn __P((double, int));
extern double sinpi __P((double));

/*
 * entry points that are in-lined
 */
extern double copysign __P((double, double));
extern int finite __P((double));
extern enum fp_class_type fp_class __P((double));
extern double infinity __P((void));
extern int isinf __P((double));
extern int signbit __P((double));
