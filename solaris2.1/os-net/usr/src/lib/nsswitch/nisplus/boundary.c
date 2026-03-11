/*
 *	boundary.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)boundary.c	1.4	92/07/14 SMI"

#include "boundary.h"

int
table_error_to_switch(err)
	nis_error	err;
{
	switch (err) {
	    case NIS_SUCCESS:
	    case NIS_S_SUCCESS:
	    case NIS_CBRESULTS:
		return __NSW_SUCCESS;

	    case NIS_NOTFOUND:
	    case NIS_PARTIAL:
		return __NSW_NOTFOUND;

	    case NIS_S_NOTFOUND:
	    case NIS_TRYAGAIN:
		return __NSW_TRYAGAIN;

	    default:
		return __NSW_UNAVAIL;
	}
}
