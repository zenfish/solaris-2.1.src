/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_enter.c	1.6	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

void
prom_enter_mon(void)
{
	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		(*SUNMON_ABORTENT)();
		break;

	default:
		(*OBP_ENTER_MON)();
		break;
	}
}
