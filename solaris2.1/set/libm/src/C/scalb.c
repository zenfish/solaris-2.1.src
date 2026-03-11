#ifndef lint
static	char sccsid[] = "@(#)scalb.c 1.10 92/03/26 SMI";
#endif

/*
 * Copyright (C) 1987-90 by Sun Microsystems, Inc.
 */

/*
 *	scalb
 */

#ifdef __STDC__
#pragma weak scalb = __scalb
#endif

#include "libm.h"
#include "libm_synonyms.h"
#include "libm_protos.h"
#include <math.h>
#include <errno.h>

static	double	one	= 1.0;

double scalb(x,fn)
double x, fn;
{
	int n0;
	long *py = (long*)&fn, n;
	double z;

	if ((* (int *) &one) != 0) n0 = 0;		/* not a i386 */
	else n0 = 1;					/* is a i386 */

	if(isnan(x)||isnan(fn)) return x*fn;

	if ((py[n0]&0x7ff00000)==0x7ff00000) 
	    /* fn is inf or NaN */
	    /* change the follow to pass SVVS test
	    if((py[n0]&0x80000000)!=0) return x/(-fn); else return x*fn;
	    */
	    {
	    errno = ERANGE;
	    if((py[n0]&0x80000000)!=0) return x/(-fn); else return x*fn;
	    }
	if (rint(fn)!=fn) return (fn-fn)/(fn-fn);
	if (fn > 65000.0) z = scalbn(x,65000);
	else if (-fn > 65000.0) z =  scalbn(x, -65000);
	else {
	    n = (int) fn;
	    z = scalbn(x,(int)n);
	}
	if(z!=x) {
		if(z==0.0) return _SVID_libm_err(x,fn,33);
		if(!finite(z)) return _SVID_libm_err(x,fn,32);
	}
	return z;
}
