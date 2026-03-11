/*
 *
 * api_xdr.cc
 *
 * XDR routines for datatypes visible at the API level.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include "api/c/api_xdr.h"
#include <mp/mp_xdr_functions.h>

bool_t
_tt_xdr_cstring_list(XDR *xdrs, char ***ar)
{
	int count;
	char **tar;
	int i;

	if (xdrs->x_op == XDR_ENCODE) {
		// count the number of entries in the list
		tar = *ar;
		while (*tar++);
		count = tar-*ar;
	}
	if (!xdr_int(xdrs, &count)) return 0;
	if (xdrs->x_op == XDR_DECODE) {
		// allocate a new list
		tar = (char **)malloc((count+1)*sizeof(char *));
		if (tar==(char **)0) return 0;
		tar[count] = (char *)0;
		*ar = tar;
	} else {
		tar = *ar;
	}
	for (i=0;i<count;++i) {
		if (!tt_xdr_bstring(xdrs, &tar[i])) return 0;
	}
	if (xdrs->x_op == XDR_FREE) {
		free((char *)tar);
	}
	return 1;
}
