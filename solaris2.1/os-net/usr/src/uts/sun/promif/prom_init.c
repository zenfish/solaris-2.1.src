/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_init.c	1.15	92/08/06 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

int	obp_romvec_version = -1;  /* -1 rsrvd for non-obp sunromvec */
int	prom_aligned_allocator = 0; /* shall we use mmu-aligned alloc's? */

#ifdef PROMIF_DEBUG
int promif_debug = 0;
#endif /* PROMIF_DEBUG */


/*
 * Every standalone that wants to use this library must call
 * prom_init() before any of the other routines can be called.
 * The only state it creates is the obp_romvec_version variable,
 * and the prom_aligned_allocator variable.
 */
void
prom_init(char *pgmname)
{
#ifdef PROMIF_DEBUG
	/*
	 * Handy for bringup.
	 */
	if (!romp) {
		register u_int	dummy;

		/*
		 * We could panic here, but how do we print anything
		 * out when we can't work out what version of the PROM
		 * we have?  Force an alignment trap first, then try
		 * printing something ..
		 */
		dummy = *(int *)1;
#ifdef lint
		dummy = dummy;
#endif
		prom_panic("nil romp");
		/*NOTREACHED*/
	}
#endif /* PROMIF_DEBUG */

	/*
	 *  This is an imperfect heuristic, but it will suffice.
	 *  There is an OBP_MAGIC number in the op_magic spot.
	 *  Any prom with no such number is deemed "SUNMON".
	 */
	if (romp->obp.op_magic == OBP_MAGIC)
		obp_romvec_version = romp->obp.op_romvec_version;

	switch (obp_romvec_version) {

	case SUNMON_ROMVEC_VERSION:
		PROMIF_DPRINTF(("%s: SUNMON romvec\n", pgmname));
		break;

	case OBP_V0_ROMVEC_VERSION:
	case OBP_V2_ROMVEC_VERSION:
		PROMIF_DPRINTF(("%s: OBP V%d romvec\n", pgmname,
		    obp_romvec_version));
		break;

	case OBP_V3_ROMVEC_VERSION:
	{
		dnode_t node;
		dnode_t sp[OBP_STACKDEPTH];
		pstack_t *stk;

		stk = prom_stack_init(sp, sizeof (sp));
		node = prom_findnode_byname(prom_nextnode(0), "openprom", stk);
		prom_stack_fini(stk);

		/* test for the presence of the aligned allocator vector */
							/* 0 is success */
		if (prom_getproplen(node, "aligned-allocator") == 0) {
			prom_aligned_allocator = 1;
		} else {
			prom_aligned_allocator = 0;
		}
		PROMIF_DPRINTF(("%s: OBP V%d romvec\n", pgmname,
		    obp_romvec_version));
		break;
	}

	default:
		prom_printf("%s: unknown romvec version %d\n", pgmname,
		    obp_romvec_version);
		break;
	}


}
