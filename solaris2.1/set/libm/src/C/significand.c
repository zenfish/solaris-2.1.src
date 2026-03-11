#ifndef lint
static	char sccsid[] = "@(#)significand.c 1.4 92/03/26 SMI";
#endif

/*
 * Copyright (C) 1987 by Sun Microsystems, Inc.
 */

/*
 *	significand
 */

#ifdef __STDC__
#pragma weak significand = __significand
#endif

#include "libm.h"
#include "libm_synonyms.h"
#include "libm_protos.h"
#include <math.h>

double significand(x)
double x;
{
	return scalb(x,(double) -ilogb(x));
}
