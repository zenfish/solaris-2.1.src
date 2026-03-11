/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_reboot.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

void
prom_reboot(char *bootstr)
{
	switch (obp_romvec_version) {
	case SUNMON_ROMVEC_VERSION:
		SUNMON_BOOT(bootstr);
		break;

	default:
		OBP_BOOT(bootstr);
		break;
	}
	/* NOTREACHED */
}
