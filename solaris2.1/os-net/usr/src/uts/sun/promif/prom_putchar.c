/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_putchar.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

int
prom_mayput(char c)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		return (SUNMON_MAYPUT(c));

	case OBP_V0_ROMVEC_VERSION:
		return (OBP_V0_MAYPUT(c));

	default:
		if (OBP_V2_WRITE(OBP_V2_STDOUT, &c, 1) == 1)
			return (0);
		return (-1);
	}
}

void
prom_putchar(char c)
{
	while (prom_mayput(c) == -1)
		;
}
