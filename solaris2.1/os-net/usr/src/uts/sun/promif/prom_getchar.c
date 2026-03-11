/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_getchar.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

u_char
prom_getchar(void)
{
	int c;

	while ((c = prom_mayget()) == -1)
		;

	return ((u_char)c);
}


int
prom_mayget(void)
{
	char c;

	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		return (SUNMON_MAYGET());

	case OBP_V0_ROMVEC_VERSION:
		return (OBP_V0_MAYGET());

	default:
		if (OBP_V2_READ(OBP_V2_STDIN, &c, 1) == 1)
			return ((int)c);
		return (-1);
	}
}
