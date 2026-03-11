/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_map.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

caddr_t
prom_map(caddr_t virthint, u_int space, u_int phys, u_int size)
{
	switch (obp_romvec_version)  {
	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
		return ((char *)0);

	default:
		return (OBP_V2_MAP(virthint, space, phys, size));
	}
}

/*
 * sun4/sun4c (sunm MMU) only!
 */
void
prom_setcxsegmap(int c, caddr_t v, int seg)
{
	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		SUNMON_SETCXSEGMAP(c, v, seg);
		return;

	default:
		OBP_SETCXSEGMAP(c, v, seg);
		return;
	}
}
