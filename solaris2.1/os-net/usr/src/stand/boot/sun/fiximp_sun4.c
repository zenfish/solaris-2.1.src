/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)fiximp_sun4.c	1.13	92/07/21 SMI" 
	/* From SunOS 4.1.1 */

#include <sys/types.h>
#include <sys/machparam.h>
#include <sys/cpu.h>
#include <sys/mmu.h>
#include <sys/pte.h>

#ifdef DEBUG
static int debug = 1;
#else DEBUG
static int debug = 0;
#endif DEBUG

#define dprintf		if (debug) printf

extern int pagesize, vac_size, vac_nlines, vac_linesize, mmu_3level;
extern u_int segmask, pageshift, npmgrpperctx;

/*
 * temporary variable for nfs reads on systems with ie devices.
 * ie systems currently can't handle NFS reads > pkt sizes, which are
 * DATA_SIZE: 1500 bytes.  nfs_readsize is set to a more manageable size
 * in fiximp_sun4().
 *
 * This probably needs to be fixed at some time.  This is a bug.
 * -lip
 */
int nfs_readsize = 0;

/*
 *  Local prototypes
 */
void fiximp_sun4(short cputype);
void print_valid_4(caddr_t lo, caddr_t hi);

/*
 * Tables of constants for the Sun-4/...
 *   Note the order of the table.  It must remain as presented since
 *   the machinetype is used as the index..
 *				260	110	330	470
 */
#define	VW	VAC_WRITEBACK
#define	VT	VAC_WRITETHRU

static u_int npmgrps_tab[] = {	512,	256,	256,	1024	};
static int mmu_level_tab[] = {	2,	2,	2,	3	};
static int vac_type_tab[] = {	VW,	0,	VT,	VW	};
static int vac_size_tab[] = {	0x20000,0,	0x20000,0x20000	};
static int vac_linesize_tab[] = { 16,	0,	16,	32	};
static int pagesize_tab[] = {	0x2000,	0x2000,	0x2000,	0x2000	};
static int pageshift_tab[] = {	13,	13,	13,	13	};
static int npmgrpperctx_tab[] = { 4096,	4096,	4096,	4096	};

void
fiximp_sun4(short cputype)
{
	int mach, vtype;
	u_short pm;
	caddr_t i, j;
	extern char end[], _start[];
	extern int nfs_readsize;

	mach = (cputype & CPU_MACH) - 1;

	npmgrps = npmgrps_tab[mach];
	segmask = npmgrps - 1;
	vac_size = vac_size_tab[mach];
	pagesize = pagesize_tab[mach];
	vac_linesize = vac_linesize_tab[mach];
	mmu_3level = mmu_level_tab[mach] == 3;
	pageshift = pageshift_tab[mach];
	npmgrpperctx = npmgrpperctx_tab[mach];
	vtype = vac_type_tab[mach];
	vac = 0;

	if (vtype != 0) {
#ifdef	fixme
		vac = vtype;
#else
		if (vtype != VAC_WRITEBACK)
			vac = vtype;
#endif
	}
	vac_nlines = (vac_size && vac_linesize) ? vac_size/vac_linesize : 0 ;

	dprintf("%s level mmu ", mmu_3level ? "3" : "2");
	dprintf("vac 0x%x, linesize %d\n", vac, vac_linesize);

        /*
         *  Hack Alert!  This is gross.
         *  We need to invalidate all the pages and all the pmegs in
         *  the range 0xf8000000 - 0xf8400000.  Otherwise, the PROM
         *  allocation routines will just blindly map right over
         *  boot. The PROM was being Mr. Nice Guy and doing this
         *  for us, but the new boot design does not need it.  Argh!
	 *
	 *  (And yes, these SHOULD be hard-coded constants, not KERNELBASE)
         */

	if (mach != (SUN4_MACH_470 - 1)) {
	        pm = 0x10;
		/* first, remap the segs to a safe addr */
		for (i = (caddr_t)0xf8000000;
			i < (caddr_t)0xf8400000;
			i += (u_int)PMGRPSIZE) {

			setsegmap(i,pm);

		/* now invalidate all the pages in the segment */
			for (j = i;
				j < i + (u_int)PMGRPSIZE;
				j += (u_int)PAGESIZE)

				setpgmap(j, 0x0);

			/* finally invalidate the segment */
			setsegmap(i, PMGRP_INVALID);
		}
	}

	mach = cputype & CPU_MACH;
	if (mach == SUN4_MACH_260 || mach == SUN4_MACH_470 ||
	    mach == SUN4_MACH_110) {

		/*
		 * Special hack(s) for sun4's with Intel Ethernet (ie) devices.
		 */
		/*
		 * set NFS read size for Intel Ethernet sun4's.  Leave
		 * all other machines as is.
		 *
		 * This is a workaround for a bug that may need to be fixed.
		 * -lip
		 */
		nfs_readsize = 1024;
	}
}

/*
 *  This is for debugging only.
 *  It will dump out all of the valid virtual addrs within 
 *  a given range.
 */
#ifdef DEBUG
void
print_valid_4(caddr_t lo, caddr_t hi)
{
	caddr_t v;
	extern int pagesize;

	printf("valid addrs:\n"); 
	for (v=lo; v<hi; v += pagesize) { 
		if (getpgmap(v) & PG_V) 
			printf("%x  ",v);
	}
} 
#endif DEBUG
