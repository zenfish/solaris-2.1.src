/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)fiximp.c	1.13	92/07/14 SMI" /* From SunOS 4.1.1 */

#include <sys/types.h>
#include <sys/machparam.h>
#include <sys/cpu.h>
#include <sys/mmu.h>
#include <sys/idprom.h>
#include <sys/promif.h>

/*
 * The following variables are machine-dependent, and are used by boot
 * and kadb. They may also be used by other standalones. Modify with caution!
 *
 * XXX	Note that many of these variables are only here for historical
 *	reasons.  Someone needs to track 'em all down and take away the
 *	stuff we don't need anymore!
 */

#define	SUN4_PAGESIZE_DEFAULT		0x2000

/*
 * The following default values are appropriate for the SS1. Other OBP-based
 * machines will use getprop() to modify the defaults if necessary,
 * and sunmon machines will set them from the tables below.
 */
#define	SUN4C_NPMGRPS_DEFAULT		128
#define	SUN4C_PAGESIZE_DEFAULT		0x1000
#define	SUN4C_VAC_DEFAULT		0	/* there is *no* vac */
#define	SUN4C_VACSIZE_DEFAULT		0x10000
#define	SUN4C_VACLINESIZE_DEFAULT	16

/*
 * These defaults describe the 4/E machine
 */
#define	SUN4E_NPMGRPS_DEFAULT		256
#define	SUN4E_PAGESIZE_DEFAULT		0x2000
#define	SUN4E_VAC_DEFAULT		0	/* there is *no* vac */
#define	SUN4E_VACSIZE_DEFAULT		0x10000
#define	SUN4E_VACLINESIZE_DEFAULT	16

/*
 * These defaults describe the 4/6XX machine
 */
#define	SUN4M_PAGESIZE_DEFAULT		0x1000
#define	SUN4M_VAC_DEFAULT		0
#define	SUN4M_VACNLINES_DEFAULT		0x800
#define	SUN4M_VACLINESIZE_DEFAULT	0x20

/*
 * sun4d defaults
 */
#define	SUN4D_PAGESIZE_DEFAULT		0x1000
#define	SUN4D_VAC_DEFAULT		0	/* there is no vac */

short cputype;
u_int npmgrps;
int vac;
int vac_size;
int vac_nlines;
int vac_linesize;
u_int segmask;
int pagesize;
int use_align;

/*
 * external data references
 */
extern int nwindows;

#define	KADB_DEBUG
#ifdef KADB_DEBUG
int debug_prop = 0;		/* Turn on to enable debugging message */
#define	DPRINTF		if (debug_prop) prom_printf
#else
#define	DPRINTF
#endif

static void
fiximp_sun4(short cputype)
{
	/*
	 * Tables of constants for the Sun-4/...
	 *				260	110	330	470
	 */
	static u_int npmgrps_tab[] = {	512,	256,	256,	1024	};
	static int mmu_level_tab[] = {	2,	2,	2,	3	};
	static int vac_size_tab[] = {	0x20000, 0,	0x20000, 0x20000 };
	static int vac_linesize_tab[] = {16,	0,	16,	32	};

	register int mach;

	mach = (cputype & CPU_MACH) - 1;
	npmgrps = npmgrps_tab[mach];
	segmask = npmgrps - 1;
	vac_size = vac_size_tab[mach];
	vac_linesize = vac_linesize_tab[mach];
	pagesize = SUN4_PAGESIZE_DEFAULT;
	use_align = 0;
}

static void
fiximp_sun4c(void)
{
	dnode_t	rootnode, node;
	pstack_t *stk;
	dnode_t sp[OBP_STACKDEPTH];

	rootnode = prom_rootnode();

	/*
	 * Trapped in a world we never made! Determine the physical
	 * constants which govern this universe.
	 */
	if (getprop(rootnode, "mmu-npmg", &npmgrps) != sizeof (int)) {
		npmgrps = SUN4C_NPMGRPS_DEFAULT;
		DPRINTF(
		    "Warning: missing 'mmu-npmg' property - set to %d\n",
		    npmgrps);
	}

	segmask = npmgrps - 1;

	if (getprop(rootnode, "vac-size", &vac_size) != sizeof (int)) {
		vac_size = SUN4C_VACSIZE_DEFAULT;
		DPRINTF(
		    "Warning: missing 'vac-size' property - set to %d\n",
		    vac_size);
	}

	if (getprop(rootnode, "vac-linesize", &vac_linesize) != sizeof (int)) {
		vac_linesize = SUN4C_VACLINESIZE_DEFAULT;
		DPRINTF(
		    "Warning: missing 'vac-linesize' property - set to %d\n",
		    vac_linesize);
	}

	stk = prom_stack_init(sp, sizeof (sp));
	node = prom_findnode_byname(prom_rootnode(), "openprom", stk);
	if (node != OBP_NONODE && node != OBP_BADNODE) {
		if (prom_getproplen(node, "aligned-allocator") == 0)
			use_align = 1;
		else
			use_align = 0;
	} else
		use_align = 0;
	prom_stack_fini(stk);

	pagesize = SUN4C_PAGESIZE_DEFAULT;
}

static void
fiximp_sun4e(void)
{
	dnode_t	rootnode, node;
	pstack_t *stk;
	dnode_t sp[OBP_STACKDEPTH];

	npmgrps = 256;
	pagesize =  0x2000;
	rootnode = prom_rootnode();

	/*
	 * Trapped in a world we never made! Determine the physical
	 * constants which govern this universe.
	 */
	if (getprop(rootnode, "mmu-npmg", &npmgrps) != sizeof (int)) {
		npmgrps = SUN4E_NPMGRPS_DEFAULT;
		DPRINTF(
			"Warning: missing 'mmu-npmg' property - set to %d\n",
			npmgrps);
	}

	segmask = npmgrps - 1;

	if (getprop(rootnode, "vac-size", &vac_size) != sizeof (int)) {
		vac_size = SUN4E_VACSIZE_DEFAULT;
		DPRINTF(
		"Warning: missing 'vac-size' property - set to %d\n",
		vac_size);
	}

	if (getprop(rootnode, "vac-linesize", &vac_linesize) != sizeof (int)) {
		vac_size = SUN4E_VACSIZE_DEFAULT;
		DPRINTF(
		"Warning: missing 'vac-size' property - set to %d\n",
		vac_size);
	}

	stk = prom_stack_init(sp, sizeof (sp));
	node = prom_findnode_byname(prom_rootnode(), "openprom", stk);
	if (node != OBP_NONODE && node != OBP_BADNODE) {
		if (prom_getproplen(node, "aligned-allocator") == 0)
			use_align = 1;
		else
			use_align = 0;
	} else
		use_align = 0;
	prom_stack_fini(stk);
}

static void
fiximp_sun4m(void)
{
	pstack_t *stk;
	dnode_t node;
	dnode_t sp[OBP_STACKDEPTH];

	stk = prom_stack_init(sp, sizeof (sp));
	node = prom_findnode_byname(prom_rootnode(), "openprom", stk);
	if (node != OBP_NONODE && node != OBP_BADNODE) {
		if (prom_getproplen(node, "aligned-allocator") == 0)
			use_align = 1;
		else
			use_align = 0;
	} else
		use_align = 0;
	prom_stack_fini(stk);

/*
 * This stuff is:
 *  a) broken (ncaches has nothing to do with whether we have a vac)
 *   and
 *  b) not needed.
 */
#ifdef notdef
	stk = prom_stack_init(sp, sizeof (sp));
	node = prom_findnode_bydevtype(prom_rootnode(), "cpu", stk);

	if (node != OBP_NONODE && node != OBP_BADNODE) {

		if (getprop(node, "ncaches", &vac) != sizeof (int)) {
			DPRINTF(
			    "Warning: missing 'ncaches' property\n");
			vac = SUN4M_VAC_DEFAULT;
		}

		/*
		 * Despite our careful computation and defaulting of VAC
		 * related quantities here, it seems like we never actually
		 * use 'vac_size', 'vac_nlines' or 'vac_linesize' for 4m.
		 *
		 * Maybe someday, someone will require it, so lets keep
		 * those globals consistent "for now"
		 *
		 * Sigh.
		 */

		if (getprop(node, "cache-nlines", &vac_nlines)
		    != sizeof (int)) {
			DPRINTF(
			    "Warning: missing 'cache-nlines' property\n");
			vac_nlines = SUN4M_VACNLINES_DEFAULT;
		}

		if (getprop(node, "cache-line-size", &vac_linesize)
		    != sizeof (int)) {
			DPRINTF(
			    "Warning: missing 'cache-line-size' property\n");
			vac_linesize = SUN4M_VACLINESIZE_DEFAULT;
		}

		vac_size = vac_nlines * vac_linesize;
	} else
		prom_printf("Warning: can't find 'cpu' node\n");
	prom_stack_fini(stk);
#endif

	DPRINTF("vac %d: vac_nlines %d * vac_linesize %d = vac_size %d\n",
		vac, vac_nlines, vac_linesize, vac_size);

	pagesize = SUN4M_PAGESIZE_DEFAULT;
}

static void
fiximp_sun4d(void)
{
	vac = SUN4D_VAC_DEFAULT;
	pagesize = SUN4D_PAGESIZE_DEFAULT;
}

/*
 * Support routine for the Open Boot Proms.
 *
 * Look up a property by name, and fetch its value.
 * This version of getprop fetches an int-length property
 * into the space at *ip. It returns the length of the
 * requested property; the caller should test that the
 * return value == sizeof(int) for success.
 * A non-int-length property can be fetched by getlongprop(), q.v.
 */
int
getprop(dnode_t id, char *name, caddr_t ip)
{
	int len;

	len = prom_getproplen((dnode_t)id, (caddr_t)name);
	if (len != OBP_BADNODE && len != OBP_NONODE)
		prom_getprop((dnode_t)id, (caddr_t)name, (caddr_t)ip);
	return (len);
}

void
fiximp(void)
{
	struct idprom idp;

	if (prom_getidprom((caddr_t) &idp, sizeof (idp)) != 0)
		prom_panic("Could not read IDprom.\n");

	cputype = idp.id_machine;

	switch (cputype & CPU_ARCH) {

	case SUN4_ARCH:
		(void) fiximp_sun4(cputype);
		break;

	case SUN4C_ARCH:
		(void) fiximp_sun4c();
		break;

	case SUN4E_ARCH:
		(void) fiximp_sun4e();
		break;

	case SUN4M_ARCH:
		(void) fiximp_sun4m();
		break;

	case SUN4D_ARCH:
		(void) fiximp_sun4d();
		break;

	default:
		prom_panic("fiximp: unknown architecture");
		break;
	}

#ifdef	KADB_DEBUG
	if ((cputype & CPU_ARCH) == SUN4_ARCH ||
	    (cputype & CPU_ARCH) == SUN4C_ARCH ||
	    (cputype & CPU_ARCH) == SUN4E_ARCH)
		DPRINTF("kadb: npmgrps %d\n", npmgrps);
	DPRINTF("kadb: vac_size %d vac_linesize %d\n",
	    vac_size, vac_linesize);
#endif	/* KADB_DEBUG */
}
