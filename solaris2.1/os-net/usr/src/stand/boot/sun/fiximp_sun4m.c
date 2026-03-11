/* Copyright (c) 1991 Sun Microsystems, Inc. */

#ident	"@(#)fiximp_sun4m.c	1.7	92/07/14 SMI"

#include <sys/types.h>
#include <sys/promif.h>
#include <sys/bootconf.h>

#ifdef DMAP_DEBUG
static int debug = 1;
#else /* DMAP_DEBUG */
#define	debug 0
#endif /* DMAP_DEBYG */
#define	dprintf		if (debug) printf

extern int use_align;
extern int cache_state;

void
fiximp_sun4m(short cputype)
{
	u_int rmap;
	dnode_t node;
	int len;

	/* We will use whatever our trusty PROM set it to be */
	cache_state = 0;

	/*
	 * Prom double mapped 0-9fffff and f8000000-f89fffff.
	 * Unmap the 10mb virtual address space from 0xf8000000.
	 *
	 * Get the current region entry for doublemapped region
	 * take it off the stack and put it into rmap.
	 */
	prom_interpret("h# f800.0000 rmap@ swap ! ", (int)&rmap, 0, 0, 0, 0);

	/* If it is a valid mapping then destroy it */
	if (rmap != 0) {
		prom_interpret(" 0 h# 03fe.bfe0 h# 20 spacel! ", 0,
						0, 0, 0, 0);
	}

	/* Verify that it is invalid now */
	prom_interpret("h# f800.0000 rmap@ swap ! ", (int)&rmap, 0, 0, 0, 0);
	if (rmap != 0)
		prom_panic("Could not invalidate mapping for f8 region\n");

	return;
}
