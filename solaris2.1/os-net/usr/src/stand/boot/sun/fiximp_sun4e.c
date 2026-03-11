#ident	"@(#)fiximp_sun4e.c	1.3	92/07/14 SMI" /* From SunOS 4.1.1 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/machparam.h>
#include <sys/cpu.h>
#include <sys/mmu.h>
#include <sys/obpdefs.h>
#include <sys/idprom.h>

#ifdef DEBUG
static int debug = 1;
#else DEBUG
static int debug = 0;
#endif DEBUG

#define	dprintf	if (debug) printf

#define	ADDR_TO_FIX 0xfff00000

extern int vac, vac_nlines;

extern void l14enable(void);

extern int vac, vac_nlines, mips_off, mips_on;

extern int pagesize, mips_off, mips_on, vac_size, vac_nlines,
	vac_linesize, mmu_3level;
extern u_int segmask, pageshift, npmgrpperctx;

/* ARGSUSED */
void
fiximp_sun4e(short cputype)
{
	int freq;
	dnode_t	rootnode;
	caddr_t i, j;
	u_short pm;
	extern char _start[], end[];
	int len;

	int Cpudelay = 11;
	npmgrps = 256;
	segmask = npmgrps - 1;
	vac_size = 0x10000;
	pagesize = 0x2000;
	vac_linesize = 16;
	mmu_3level = 0;
	pageshift = 13;
	npmgrpperctx = 4096;
	vac = 0;

	l14enable();

	rootnode = prom_nextnode(0);
	/*
	 * Trapped in a world we never made! Determine the physical
	 * constants which govern this universe.
	 */
	len = prom_getproplen(rootnode, "mmu-npmg");
	if (len != OBP_BADNODE && len != OBP_NONODE)
		prom_getprop(rootnode, "mmu-npmg", &npmgrps);

	/*
	 *  Hack Alert!  This is gross.  But you see, it's like this:
	 *  the PROM on all sun4e's has a bug in which it does NOT
	 *  ever map the ADDR_TO_FIX.  So the addr has a random
	 *  mapping decided by the last power cycle (read:  "the
	 *  the forces of evil").  This code will make sure it
	 *  is something reasonable.
	 */
	if (prom_getversion() == 0)
		setsegmap(ADDR_TO_FIX, PMGRP_INVALID);

	/*
	 *  Hack Alert!  This, too, is gross.
	 *  We need to invalidate all the pages and all the pmegs in
	 *  the range 0xf8000000 - 0xf8400000.  Otherwise, the PROM
	 *  allocation routines will just blindly map right over
	 *  boot. The PROM was being Mr. Nice Guy and doing this
	 *  for us, but the new boot design does not need it.  Argh!
	 */
	if (prom_getversion() >= 0) {
		pm = 0x10;
		/* first, remap the segs to a safe addr */
		for (i = (caddr_t)0xf8000000;
		    i < (caddr_t)0xf8400000;
		    i += (u_int)PMGRPSIZE) {
			setsegmap(i, pm);
			/* now invalidate all the pages in the segment */
			for (j = i;
			    j < i + (u_int)PMGRPSIZE;
			    j += (u_int)PAGESIZE)
				setpgmap(j, 0x0);
			/* finally invalidate the segment */
			setsegmap(i, PMGRP_INVALID);
		}
	}

	len = prom_getproplen(rootnode, "vac-size");
	if (len != OBP_BADNODE && len != OBP_NONODE)
		prom_getprop(rootnode, "vac-size", &vac_size);

	len = prom_getproplen(rootnode, "vac-linesize");
	if (len != OBP_BADNODE && len != OBP_NONODE)
		prom_getprop(rootnode, "vac-linesize", &vac_linesize);

	vac = (vac_size) ? 1 : 0;
	vac_nlines = (vac_size && vac_linesize) ? vac_size/vac_linesize : 0;

}
