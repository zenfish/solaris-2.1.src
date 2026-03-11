#ifndef lint
static	char sccsid[] = "@(#)atanh.c 1.10 92/03/26 SMI";
#endif

/*
 * Copyright (C) 1986 by Sun Microsystems, Inc.
 */

/* atanh(x)
 * Code originated from 4.3bsd.
 * Modified by K.C. Ng for SUN 4.0 libm.
 * Method :
 *                  1              2x                          x
 *	atanh(x) = --- * log(1 + -------) = 0.5 * log1p(2 * --------)
 *                  2             1 - x                      1 - x
 * Note: to guarantee atanh(-x) = -atanh(x), we use
 *                 sign(x)             |x|  
 *	atanh(x) = ------- * log1p(2*-------).
 *                    2              1 - |x|
 *
 * Special cases:
 *	atanh(x) is NaN if |x| > 1 with signal;
 *	atanh(NaN) is that NaN with no signal;
 *	atanh(+-1) is +-INF with signal.
 *
 */

#ifdef __STDC__ 
#pragma weak atanh = __atanh
#endif

#include "libm.h"
#include "libm_synonyms.h"
#include "libm_protos.h"
#include <math.h>

double atanh(x)
double x;
{
	double t;
	if(isnan(x)) return x+x;
	t = fabs(x);
	if(t>1.0) return _SVID_libm_err(x,x,30);	/* sNaN */
	if(t==1.0) return _SVID_libm_err(x,x,31);	/* x/0; */
	t = t/(1.0-t);
	return copysign(0.5,x)*log1p(t+t);
}
