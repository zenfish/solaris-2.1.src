/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_version.c	1.5	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

int
prom_getversion(void)
{
	return (obp_romvec_version);
}

int
prom_is_openprom(void)
{
	switch (obp_romvec_version) {
	case SUNMON_ROMVEC_VERSION:
		return (0);

	default:	/* Hmm. */
		return (1);
	}
}

/*
 * Certain standalones need to get the revision of a certain
 * version of the firmware to be able to figure out how to
 * correct for certain errors in certain versions of the PROM.
 *
 * The caller has to know what to do with the cookie returned
 * from prom_mon_id(). c.f. uts/sun4c/io/autoconf.c:impl_fix_props().
 */
void *
prom_mon_id(void)
{
	switch (obp_romvec_version) {
	case SUNMON_ROMVEC_VERSION:
		/*
		 * It appears to be a ptr to a string in sunmon...
		 */
		return ((void *)romp->sunmon.v_mon_id);

	default:
		/*
		 * In openboot, it is a 32 bit (cookie) integer.
		 */
		return ((void *)romp->obp.op_mon_id);
	}
}
