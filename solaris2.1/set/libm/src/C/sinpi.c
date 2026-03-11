#ifndef lint
static	char sccsid[] = "@(#)sinpi.c 1.6 92/03/26 SMI";
#endif

/*
 * Copyright (C) 1990 by Sun Microsystems, Inc.
 */

/* sinpi(x)
 * return double precision sin(pi*x).
 * *NOTE by KC.* It is possible to make the error less than 1 ulp by
 * simulating multiprecision multiplication when calling __k_sin or __k_cos.
 */

#ifdef __STDC__ 
#pragma weak sinpi = __sinpi
#endif

#include "libm.h"
#include "libm_synonyms.h"
#include "libm_protos.h"
#include <math.h>

static double 
pi 	= 3.14159265358979323846,	/* 400921FB,54442D18 */
two52	= 4503599627370496.0,		/* 43300000,00000000 */
two53	= 9007199254740992.0;		/* 43400000,00000000 */

double sinpi(x)
double x;
{
	double y,z;
	int i,n;
	if(!finite(x)) 	 return x-x;
	y = fabs(x);
	if(y<0.25) return __k_sin(pi*x,0.0);
	i = signbit(x); 

    /*
     * argument reduction, make sure inexact flag not raised if input
     * is an integer
     */
	z = aint(y);
	if(z!=y) {				/* inexact anyway */
	    y  *= 0.5;
	    y   = 2.0*(y - aint(y));		/* y = |x| mod 2.0 */
	    n   = (int) (y*4.0);
	} else {
	    if(z>=two53) {
		y = 0.0; n = 0;			/* y must be even */
	    } else {
		if(z<two52) z = y+two52;		/* exact */
		n   = (*(1+(int*)&z))&1;	/* lower word of z */
	    	y  = n;
	    	n<<= 2;
	    }
	}
	switch (n) {
	    case 0:   y =  __k_sin(pi*y,0.0); break;
	    case 1:   
	    case 2:   y =  __k_cos(pi*(0.5-y),0.0); break;
	    case 3:  
	    case 4:   y =  __k_sin(pi*(1.0-y),0.0); break;
	    case 5:
	    case 6:   y = -__k_cos(pi*(y-1.5),0.0); break;
	    default:  y =  __k_sin(pi*(y-2.0),0.0); break;
	    }
	return (i==0)? y: -y;
}
