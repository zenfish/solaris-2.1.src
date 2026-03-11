/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_cpuctl.c	1.3	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

int
prom_idlecpu(dnode_t node)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
	case OBP_V2_ROMVEC_VERSION:
		prom_panic("prom_idlecpu");
		/* NOTREACHED */

	default:
		/* XXX: flush_windows? */
		return (OBP_V3_IDLECPU(node));
	}
}


int
prom_resumecpu(dnode_t node)
{
	switch (obp_romvec_version)  {
	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
	case OBP_V2_ROMVEC_VERSION:
		prom_panic("prom_resumecpu");
		/* NOTREACHED */

	default:
		return (OBP_V3_RESUMECPU(node));
	}
}


int
prom_stopcpu(dnode_t node)
{
	switch (obp_romvec_version)  {
	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
	case OBP_V2_ROMVEC_VERSION:
		prom_panic("prom_stopcpu");
		/* NOTREACHED */

	default:
		/* XXX: flush_windows? */
		return (OBP_V3_STOPCPU(node));
	}
}


int
prom_startcpu(dnode_t node, struct regspec context, int whichcontext,
    caddr_t pc)
{
	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
	case OBP_V0_ROMVEC_VERSION:
	case OBP_V2_ROMVEC_VERSION:
		prom_panic("prom_startcpu");
		/* NOTREACHED */

	default:
		return (OBP_V3_STARTCPU(node, context, whichcontext, pc));
	}
}
