/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_inpath.c	1.7	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

static char *stdinpath;
static char buffer[OBP_MAXDEVNAME];

/*
 * XXX: The sunmon "bustypes" are from <sys/bustypes.h> and perhaps
 * XXX: should be encoded differently using the defined integer constants
 * XXX: from the header file.
 */


static char *sunmon_stdinpaths[] = {
	"/obio/zs@210,f0000000:a",	/* INKEYB:   kbd  */
	"/obio/zs@210,f1000000:a",	/* INUARTA:  ttya */
	"/obio/zs@210,f1000000:b",	/* INUARTB:  ttyb */
	"/obio/zs@210,e0000000:a",	/* INUARTC:  ttyc (4/330 only) */
	"/obio/zs@210,e0000000:b"	/* INUARTD:  ttyd (4/330 only) */
};

static char *obp_v0_stdinpaths[] = {
	"/zs@1,f0000000:a",		/* INKEYB:   kbd  */
	"/zs@1,f1000000:a",		/* INUARTA:  ttya */
	"/zs@1,f1000000:b",		/* INUARTB:  ttyb */
	(char *)0,			/* INUARTC:  ttyc */
	(char *)0			/* INUARTD:  ttyc */
};

static char *obp_sun4e_inpaths[] = {
	"/zs@1,e0000000:a",		/* INKEYB:   kbd  */
	"/zs@1,e2000000:a",		/* INUARTA:  ttya */
	"/zs@1,e2000000:b",		/* INUARTB:  ttyb */
	(char *)0,			/* INUARTC:  ttyc */
	(char *)0			/* INUARTD:  ttyc */
};

char *
prom_stdinpath(short cpu_type)
{
	register int	index;

	if (stdinpath != (char *) 0)		/* Got it already? */
		return (stdinpath);

	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		index = (SUNMON_INSOURCE);
		return (stdinpath = sunmon_stdinpaths[index]);

	case OBP_V0_ROMVEC_VERSION:
		index = (OBP_V0_INSOURCE);
		if ((cpu_type & CPU_ARCH) == SUN4E_ARCH)
			return (stdinpath = obp_sun4e_inpaths[index]);
		return (stdinpath = obp_v0_stdinpaths[index]);

	default:
		if (prom_getprop(prom_rootnode(), OBP_STDINPATH,
		    buffer) != -1)  {
			prom_pathname(buffer);	/* canonical processing */
			return (stdinpath = buffer);
		}
		/*
		 * For OBP_V2, we can still use INSOURCE, if we have to.
		 * (Later OBP_V2 PROMS have the root node property;
		 * earlier ones do not.)
		 */

		if (obp_romvec_version == OBP_V2_ROMVEC_VERSION)  {
			index = (OBP_V0_INSOURCE);
			if ((cpu_type & CPU_ARCH) == SUN4E_ARCH)
				return (stdinpath = obp_sun4e_inpaths[index]);
			return (stdinpath = obp_v0_stdinpaths[index]);
		}
		return ((char *)0);
	}
}
