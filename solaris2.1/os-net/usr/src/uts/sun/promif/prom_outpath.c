/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)prom_outpath.c	1.15	92/09/08 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

static char *stdoutpath;
static char buffer[OBP_MAXDEVNAME];

/*
 * Note that this function generates the type of pathnames
 * that the kernel wants to see. (normalized, relative addresses).
 * The sun4e might have a problem with the relative address translation.
 */

/*
 * XXX: The sunmon "bustypes" are encoded from <sys/bustypes.h>
 * XXX: and perhaps should be encoded using the defined integers
 * XXX: from the header file.
 */

static char *sunmon_stdoutpaths[] = {
	(char *)0,			/* OUTSCREEN: */
	"/obio/zs@210,f1000000:a",	/* OUTUARTA:  ttya */
	"/obio/zs@210,f1000000:b",	/* OUTUARTB:  ttyb */
	"/obio/zs@210,e0000000:a",	/* OUTUARTC:  ttyc (4/330 only) */
	"/obio/zs@210,e0000000:b"	/* OUTUARTD:  ttyd (4/330 only) */
};

static char *obp_v0_stdoutpaths[] = {
	(char *)0,			/* OUTSCREEN: (Figure it out) */
	"/zs@1,f1000000:a",		/* OUTUARTA:  ttya */
	"/zs@1,f1000000:b",		/* OUTUARTB:  ttyb */
	(char *)0,			/* OUTUARTC:  ttyc */
	(char *)0			/* OUTUARTD:  ttyc */
};

static char *obp_sun4e_stdoutpaths[] = {
	(char *)0,			/* OUTSCREEN: (Figure it out) */
	"/zs@1,e2000000:a",		/* OUTUARTA:  ttya */
	"/zs@1,e2000000:b",		/* OUTUARTB:  ttyb */
	(char *)0,			/* OUTUARTC:  ttyc */
	(char *)0			/* OUTUARTD:  ttyc */
};

/*
 * cputype is needed for a special case: sun4/260 bwtwo address.
 * cputype is also needed for OBP V0, sun4e zs cases.
 */

char *
prom_stdoutpath(short cpu_type)
{
	register int	index;
	static char *sunmon_fb_stdoutpath(short);
	static void dnode_to_pathname(dnode_t, char *, short);
	dnode_t fbid;

	if (stdoutpath != (char *)0)
		return (stdoutpath);

	switch (obp_romvec_version)  {

	case SUNMON_ROMVEC_VERSION:
		index = (SUNMON_OUTSINK);
		if (index != OUTSCREEN)
			return (stdoutpath = sunmon_stdoutpaths[index]);
		return (stdoutpath = sunmon_fb_stdoutpath(cpu_type));

	case OBP_V0_ROMVEC_VERSION:
		break;

	default:
		if (prom_getprop(prom_rootnode(), OBP_STDOUTPATH,
		    buffer) != -1)  {
			prom_pathname(buffer);	/* cannonical processing */
			return (stdoutpath = buffer);
		}

		/*
		 * For OBP_V2, we can still use OUTSINK, if we have to.
		 * (Later OBP_V2 PROMS have the root node property;
		 * earlier ones do not.)
		 */

		if (obp_romvec_version != OBP_V2_ROMVEC_VERSION)  {
			prom_printf("prom_stdoutpath: Missing property!\n");
			return ((char *)0);	/* XXX: Can't figure it out? */
		}
		break;
	}

	/*
	 * OBP_V0 and early OBP_V2 case...
	 */

	index = (OBP_V0_OUTSINK);
	if (index != OUTSCREEN)  {
		if ((cpu_type & CPU_ARCH) == SUN4E_ARCH)
			return (stdoutpath = obp_sun4e_stdoutpaths[index]);
		return (stdoutpath = obp_v0_stdoutpaths[index]);
	}

	/*
	 * Now we are faced with the really hard case, for a promif function.
	 * We can get the nodeid of the framebuffer device from the "fb"
	 * root property, then we have to cons a pathname for this device,
	 * which is the difficult part, because we have to follow the parent
	 * pointers without having a function that gives me the parent of
	 * a nodeid in the prom.  We also assume that we can use the "reg"
	 * paradigm for creating the pathname.
	 */

	if (prom_getprop(prom_rootnode(), "fb", (char *)(&fbid)) == -1)  {
		prom_printf("prom_stdoutpath: Unknown frame buffer device!\n");
		return ((char *)0);
	}

	*buffer = '\0';
	dnode_to_pathname(fbid, buffer, cpu_type);
	return (stdoutpath = buffer);
}

/*
 * XXX: The following function can handle devices
 * XXX: with at most NREGSPECS sets of prom-defined registers.
 */

#define	NREGSPECS	16
static struct regspec devregs[NREGSPECS];
static char namebuf[OBP_MAXDEVNAME];

static void
dnode_to_pathname(register dnode_t nodeid, register char *outbuf,
    short cpu_type)
{
	dnode_t parent;
	register char *p;
	int regsize;
	unsigned int v0_mask, v0_shift;

	if ((parent = prom_parentnode(nodeid)) != OBP_NONODE)
		dnode_to_pathname(parent, outbuf, cpu_type);

	if (nodeid == prom_rootnode())  {
		(void) prom_strcat(outbuf, "/");
		return;		/* Root node's name is just "/" */
	}

	if (prom_getprop(nodeid, OBP_NAME, namebuf) == -1)
		return;		/* XXX */

	if (prom_strlen(outbuf) != 1)	/* Avoid two leading slashes */
		(void) prom_strcat(outbuf, "/");
	(void) prom_strcat(outbuf, namebuf);

	if ((regsize = prom_getproplen(nodeid, OBP_REG)) == -1)
		return;
	if (regsize == 0)
		return;
	if (regsize > sizeof (devregs))  {
		prom_printf("prom_stdoutpath: too many regs in %s\n", namebuf);
		return;
	}
	prom_getprop(nodeid, OBP_REG, (caddr_t)&devregs);
	for (p = outbuf; *p; ++p)
		;

	/*
	 * If we are a direct child of sbus, on a sun4c with a V0 PROM,
	 * then we have to normalize the addresses in the reg property:
	 *
	 * V2high = (V0low >> 25) & 3	(i.e. extract bits 25 and 26)
	 * V2low  = V0low & 1ffffff	(i.e. low 25 bits)
	 *
	 * For sun4e: the shift is 26 bits and the mask is 3ffffff.
	 */

	v0_shift = 25;
	v0_mask = 0x1ffffff;
	if ((cpu_type & CPU_ARCH) == SUN4E_ARCH)  {
		v0_shift = 26;
		v0_mask = 0x3ffffff;
	}
	if ((prom_getversion() == 0) &&
	    (prom_getprop(parent, OBP_NAME, namebuf) != -1) &&
	    (prom_strcmp(namebuf, "sbus") == 0))
		(void) prom_sprintf(p, "@%x,%x",
		    (devregs[0].regspec_addr >> v0_shift) & 3,
		    devregs[0].regspec_addr & v0_mask);
	else
		(void) prom_sprintf(p, "@%x,%x", devregs[0].regspec_bustype,
		    devregs[0].regspec_addr);
	return;
}

/*
 * The following code was adapted from sun4/io/autoconf.c.
 */

/*
 * XXX: The sunmon "bustypes" are encoded from <sys/bustypes.h>
 * XXX: and perhaps should be encoded using the defined integers
 * XXX: from the header file.
 */

/*
 * A minor bug seems to exist in the 4/110. When no frame buffer is plugged
 * into the P4 slot at all the fb_type ends up being 0xf, which according
 * to the current sun/sys/fbio.h is "FBTYPE_SUNGIFB...medical image".
 */

#define	FBT_IS_INTEGER(t)	(((unsigned int) (t)) < 20)

#define	NFB	6
static struct fb_names {
	int fb_type_num;
	char *devname;
	char *pathname;
} fb_names[NFB] = {
	{ 2, "bwtwo",
	    "/obio/bwtwo@210,fb300000" },	/* FBTYPE_SUN2BW = 2 */
	{ 3, "cgtwo",
	    "/vme/cgtwo@3d,400000" },		/* FBTYPE_SUN2COLOR = 3 */
	{ 7, "cgeight",
	    "/obio/cgeight-p4@210,fb200000" },	/* FBTYPE_MEMCOLOR = 7 */
	{ 8, "cgfour",
	    "/obio/cgfour@210,fb200000" },	/* FBTYPE_SUN4COLOR = 8 */
	{ 12, "cgsix",
	    "/obio/cgsix@210,fb000000" },	/* FBTYPE_SUNFAST_COLOR = 12 */
	{ 13, "cgnine",
	    "/obio/cgnine@4d,8000000" }		/* FBTYPE_SUNROP_COLOR = 13 */
};

static char *sun4_260_bwtwo_pathname = "/obio/bwtwo@210,fd000000";

static char *sunmon_fb_error_msg =
	"prom_stdoutpath: Cannot create pathname for fb devname <%s>\n";

static char *
sunmon_fb_stdoutpath(short cpu_type)
{
	register char *fb_type = prom_fbtype();
	char *fbdevname, *fbpathname;
	register int i;

	/*
	 * Now find out which console frame buffer we are using (if any)
	 */

	/*
	 * The old fashioned prom returns the frame buffer type as an integer
	 * as in<sun/fbio.h>.  New style prom returns the name of the frame
	 * buffer. We first try the old style. If it does not match, use the
	 * new style.
	 */

	i = (int) fb_type;
	/*
	 * There are no small integer pointers
	 */
	if (FBT_IS_INTEGER(i)) {
		for (i = 0; i < NFB; i++) {
			if (fb_names[i].fb_type_num == (int) fb_type) {
				fbdevname = fb_names[i].devname;
				fbpathname = fb_names[i].pathname;
				break;
			}
		}
	} else {
		/*
		 * Now that we know the fb_type is a string, we simply point
		 * fbdevname at it since we are loading the SunOS driver for it
		 * "by name" anyhow.
		 */
		fbdevname = fb_type;
		for (i = 0; i < NFB; i++) {
			if (prom_strcmp(fbdevname, fb_names[i].devname) == 0)  {
				fbpathname = fb_names[i].pathname;
				break;
			}
		}

		if (i >= NFB)  {
			prom_printf(sunmon_fb_error_msg, fbdevname);
			return ((char *)0);
		}
	}

	/*
	 * Special case for sun4/260 bwtwo device...
	 */

	if (cpu_type == CPU_SUN4_260)
		if (prom_strcmp(fbdevname, "bwtwo") == 0)
			fbpathname = sun4_260_bwtwo_pathname;

	return (fbpathname);
}
