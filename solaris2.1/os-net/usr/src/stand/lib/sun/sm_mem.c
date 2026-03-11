/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sm_mem.c	1.3	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>
#include <sys/machparam.h>
#include <sys/cpu.h>

/*
 *  These routines are for use by /boot only.  The kernel
 *  is not to call them because they return a foreign memory
 *  list data type.  If it were to try to copy them, the kernel
 *  would have to dynamically allocate space for each node.
 *  And these promif functions are specifically prohibited from
 *  such activity.
 */

static struct prom_memlist sm_physinstalled;	/* only 1 node allowed */
static struct prom_memlist sm_physavail;
static struct prom_memlist sm_virtavail[3];

#define	NIL		(u_int)0

/*
 * This routine will return a list of the physical
 * memory available to standalone programs for
 * further allocation.
 */
struct prom_memlist *
prom_memory_available(void)
{
	switch (prom_getversion()) {

	case SUNMON_ROMVEC_VERSION:
		sm_physavail.address = 0;
		sm_physavail.size = SUNMON_MEMORYAVAIL;
		sm_physavail.next = NIL;

		return ((struct prom_memlist *) &sm_physavail);

	case OBP_V0_ROMVEC_VERSION:
		return ((struct prom_memlist *)OBP_V0_AVAILMEMORY);

	default:
		return ((struct prom_memlist *)0);
	}
}

/*
 * This is a description of the number of memory cells actually installed 
 *  in the system and where they reside.
 */
struct prom_memlist *
prom_memory_physical(void)
{
	switch (prom_getversion()) {

	case SUNMON_ROMVEC_VERSION:
		sm_physinstalled.address = 0;
		sm_physinstalled.size = SUNMON_MEMORYSIZE;
		sm_physinstalled.next = NIL;

		return ((struct prom_memlist *) &sm_physinstalled);

	case OBP_V0_ROMVEC_VERSION:
		return ((struct prom_memlist *)OBP_V0_PHYSMEMORY);

	default:
		return ((struct prom_memlist *)0);
	}
}

/*
 * This returns a list of virtual memory available
 * for further allocation by the standalone.
 */
struct prom_memlist *
prom_memory_virtual(void)
{
	switch (prom_getversion()) {

	case SUNMON_ROMVEC_VERSION:
	{
		int		index;
		extern int	mmu_3level;
		extern short	cputype;

		index = (cputype & CPU_MACH) - 1;

		/* 3-level MMU??? */
		if (mmu_3level) {
			sm_virtavail[0].address = 0;
			sm_virtavail[0].size = SUNMON_START;
			sm_virtavail[0].next = &sm_virtavail[1];

			sm_virtavail[1].address = SUNMON_END;
			sm_virtavail[1].size = (u_int)(0 - SUNMON_END);
			sm_virtavail[1].next = NIL;

			sm_virtavail[2].address = NIL;
			sm_virtavail[2].size = NIL;
			sm_virtavail[2].next = NIL;
		} else {
			extern caddr_t	hole_start, hole_end;
			/* 2-level MMU */
			sm_virtavail[0].address = 0;
			sm_virtavail[0].size = (u_int)hole_start;
			sm_virtavail[0].next = &sm_virtavail[1];

			sm_virtavail[1].address = (u_int)hole_end;
			sm_virtavail[1].size =
			    (u_int)((caddr_t)SUNMON_START - hole_end);
			sm_virtavail[1].next = &sm_virtavail[2];

			sm_virtavail[2].address = SUNMON_END;
			sm_virtavail[2].size = (u_int)(0 - SUNMON_END);
			sm_virtavail[2].next = NIL;
		}
		return ((struct prom_memlist *) &sm_virtavail);
	}

	case OBP_V0_ROMVEC_VERSION:
		return ((struct prom_memlist *)OBP_V0_VIRTMEMORY);

	default:
		return ((struct prom_memlist *)0);
	}
}
