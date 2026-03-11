/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_initgetkey.c	1.5	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

/*
 * Added to support kadb
 */

void
prom_initgetkey(void)
{
	switch (obp_romvec_version)  {
	case SUNMON_ROMVEC_VERSION:
		(void) SUNMON_INITGETKEY();
		break;

	default:	/* More highly evolved PROMs don't need this. */
		break;
	}
}
