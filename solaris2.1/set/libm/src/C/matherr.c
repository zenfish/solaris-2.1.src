
#ifndef lint
static	char sccsid[] = "@(#)matherr.c 1.6 92/03/26 SMI";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ifdef __STDC__
#pragma weak matherr = __matherr
#endif

#include "libm.h"
#include "libm_synonyms.h"
#include <math.h>

#ifdef ELFOBJ
int __matherr(x)
#else
int matherr(x)
#endif
struct exception *x;
{
#ifdef lint
	x = x;
#endif
	return 0;
}
