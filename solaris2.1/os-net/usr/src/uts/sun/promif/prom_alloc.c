/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_alloc.c	1.6	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

caddr_t
prom_alloc(caddr_t virthint, u_int size, int align)
{
	extern int	prom_aligned_allocator;

	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
		return ((caddr_t) 0);

	case OBP_V2_ROMVEC_VERSION:
			return (OBP_V2_ALLOC(virthint, size));

	case OBP_V3_ROMVEC_VERSION:
	default:
		if (align && prom_aligned_allocator)
			return (OBP_V3_ALLOC(virthint, size, align));
		else
			return (OBP_V2_ALLOC(virthint, size));
	}
}

void
prom_free(caddr_t virt, u_int size)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
		PROMIF_DEBUG(("prom_free on SUNMON/V0?\n"));
		return;			/* XXX */

	case OBP_V2_ROMVEC_VERSION:
	case OBP_V3_ROMVEC_VERSION:
	default:
		OBP_V2_FREE(virt, size);
		return;
	}
}
