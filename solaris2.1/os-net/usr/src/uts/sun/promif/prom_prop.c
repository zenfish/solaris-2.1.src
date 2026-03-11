/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_prop.c	1.3	92/07/14 SMI"

/*
 * Stuff for mucking about with properties
 */

#include <sys/promif.h>
#include <sys/promcommon.h>

int
prom_getproplen(dnode_t nodeid, caddr_t name)
{
	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		return (-1);

	default:
		return (OBP_DEVR_GETPROPLEN(nodeid, name));
	}
}


int
prom_getprop(dnode_t nodeid, caddr_t name, caddr_t value)
{
	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		return (-1);

	default:
		return (OBP_DEVR_GETPROP(nodeid, name, value));
	}
}



caddr_t
prom_nextprop(dnode_t nodeid, caddr_t previous)
{
	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		return ((caddr_t)0);

	default:
		return (OBP_DEVR_NEXTPROP(nodeid, previous));
	}
}


int
prom_setprop(dnode_t nodeid, caddr_t name, caddr_t value, int len)
{
	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		return (-1);

	default:
		return (OBP_DEVR_SETPROP(nodeid, name, value, len));
	}
}
