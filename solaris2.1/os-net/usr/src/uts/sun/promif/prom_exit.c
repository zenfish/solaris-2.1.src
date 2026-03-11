/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_exit.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

void
prom_exit_to_mon(void)
{
	switch (obp_romvec_version) {
	case SUNMON_ROMVEC_VERSION:
		(void) prom_montrap(SUNMON_EXIT_TO_MON);
		break;

	default:
		(void) prom_montrap(OBP_EXIT_TO_MON);
		break;
	}
	/* NOTREACHED */
}
