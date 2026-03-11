
#ifndef lint
static	char sccsid[] = "@(#)logb.c 1.2 91/06/04 SMI";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

/*
 *	logb()
 */

#ifdef __STDC__
#pragma weak logb = __logb
#endif

#include "libm.h"
#include "libm_synonyms.h"
#include <math.h>

static	double	one	= 1.0;

double logb(x)
double x;
{
int	n0;

	long *px = (long *) &x,k;

	if ((* (int *) &one) != 0) n0 = 0;		/* not a i386 */
	else n0 = 1;					/* is a i386 */

	if ((px[1-n0]|(px[n0]&0x7fffffff))==0) return -1.0/fabs(x);
	k = ((px[n0]&0x7ff00000)>>20);
	if(k==0x7ff) return x*x;
	else 
	return (double) ((k==0)? -1022: k-1023); /* IEEE 754 logb */
}
