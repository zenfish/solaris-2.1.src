/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_phandle.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

phandle_t
prom_getphandle(ihandle_t i)
{
	switch (obp_romvec_version)  {
	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
		return ((phandle_t)(OBP_BADNODE));

	default:
		return (OBP_V2_PHANDLE(i));
	}
}
