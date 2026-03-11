#ifndef lint
static char     sccsid[] = "@(#)ieee_vals.c 1.8 92/03/26 SMI";
#endif

/*
 * Copyright (C) 1987 by Sun Microsystems, Inc. 
 */

#ifdef __STDC__
#pragma weak infinity = __infinity
#pragma weak max_normal = __max_normal
#pragma weak max_subnormal = __max_subnormal
#pragma weak min_normal = __min_normal
#pragma weak min_subnormal = __min_subnormal
#pragma weak quiet_nan = __quiet_nan
#pragma weak signaling_nan = __signaling_nan
#endif

#include "libm_cdefs.h"
#define	_LIBM_CONSTANTS	(_D_INF|_D_NAN|_D_FMAX|_D_FMIN|_D_SNAN)
#include "libm.h"
#include "libm_synonyms.h"
#include "libm_protos.h"

double
min_subnormal()
{
	return fmin;
}

double
max_subnormal()
{
	return fmaxs;
}

double
min_normal()
{
	return fminn;
}

double
max_normal()
{
	return fmax;
}

double
infinity()
{
	return Inf;
}

double
quiet_nan(n)			/* i386 : invalid flag raised */
	long            n;
{
#ifdef lint
	n = n;
#endif
	return NaN;
}

double
signaling_nan(n)		/* i386 : invalid flag raised & ret Q NaN */
	long            n;
{
#ifdef lint
	n = n;
#endif
	return sNaN;
}
