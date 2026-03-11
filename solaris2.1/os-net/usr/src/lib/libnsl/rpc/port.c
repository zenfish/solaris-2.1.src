/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */

#ident	"@(#)port.c	1.8	92/07/14 SMI"

/*
 * All library functions which are not there in system V.
 */
#include <rpc/rpc.h>
#include <rpc/trace.h>
#include <stdio.h>

ffs(i)
	int i;
{
	int j;
	trace2(TR_ffs, 0, i);
	if (i == 0) {
		trace2(TR_ffs, 1, i);
		return (0);
	}
	for (j = 1; j <= sizeof (int) * NBBY; j++) {
		if (i & 1) {
			trace2(TR_ffs, 1, i);
			return (j);
		}
		i = i >> 1;
	}
	trace2(TR_ffs, 1, i);
	return (0);
}
