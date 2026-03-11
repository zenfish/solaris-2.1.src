
/* Copyright (c) 1991 Sun Microsystems, Inc. */
#ident	"@(#)netops.c	1.6	92/09/23 SMI"

#include <sys/types.h>
#include <sys/obpdefs.h>
#include <sys/promif.h>
#include <sys/mmu.h>
#include <sys/pte.h>

#ifdef DEBUG
static int debug = 1;
#else DEBUG
static int debug = 0;
#endif
#define dprintf		if (debug) printf

/* see sun/io/le.c:leuninit() */
#define	LANCE_CSR0		0
#define	LANCE_STOP		0x0004		/* RW1 Stop */

#define IE_ADDR			0xF6000000
#define SUN4_PAGESHIFT		13

extern caddr_t le_page;
extern caddr_t ie_page;

#define XDELAY(x)  { int i, j; for (i = x; i >= 0; i--) j++; }

void
silence_nets()
{
	dnode_t	node;
	char 	buf[OBP_MAXDEVNAME];
	struct regspec *rs;
	ihandle_t	fd;
	dnode_t sp[OBP_STACKDEPTH];
	pstack_t *stk;
	struct lanceregs {
		u_short lance_csr;
		u_short lance_rap;
	} *lr;
	extern short cputype;
	int mach;
	u_long pte;
	u_long pte_orig;
	caddr_t ie_csr;
	u_long ie_pfnum;

	mach = cputype & CPU_MACH;

	switch (prom_getversion()) {
	case SUNMON_ROMVEC_VERSION:

		if (mach == SUN4_MACH_330)
		  break;

		/*
		 * ..else this is an ie machine, so we need to shut down
		 * the IE device
		 */
		pte_orig = getpgmap(ie_page);
		ie_pfnum =  (u_long) IE_ADDR >> SUN4_PAGESHIFT;
		pte = (PG_V|PG_KW|PG_NC|PGT_OBIO|ie_pfnum);
		setpgmap(ie_page, pte);

		ie_csr = ie_page;
		*ie_csr = (u_char) 0x40;
		XDELAY(300);
		*ie_csr = (u_char) 0;
		XDELAY(300);

		setpgmap(ie_page, pte_orig);
		break;

	case OBP_V0_ROMVEC_VERSION: {

		pte_orig = getpgmap(le_page);
	/*
	 *  Even tho the V0 prom only supports the onboard le for
	 *  booting, the user may have other (active) le's in the
	 *  system.  So we have to search the whole tree and stop 
	 *  them all.
	 */
		node = (dnode_t)0;
		stk = prom_stack_init(sp, sizeof(sp));

		/* we need to go to each node of type OBP_NETWORK... */
		do {
			u_long le_pfnum;

			node = prom_nextnode(node);
			node = prom_findnode_bydevtype(node, OBP_NETWORK, stk);
			if (node == OBP_NONODE)
				break;
			bzero((caddr_t) buf, sizeof (buf));
			prom_getprop(node, OBP_NAME, buf);
			dprintf("netdev = '%s'\n",buf);

			/*
			 * Better make sure this is an 'le' before
			 * treating it like one ..
			 */
			if (prom_strcmp("le", buf) != 0)
				continue;

			prom_getprop(node, "reg", buf);
			dprintf("buf = %x\n",buf);

			rs = (struct regspec *)buf;

			le_pfnum = (rs->regspec_addr) >> PAGESHIFT;

			/* map in Lance chip */
			pte = (PG_V|PG_KW|PG_NC|PGT_OBIO|le_pfnum);
			setpgmap(le_page, pte);

			lr = (struct lanceregs *)le_page;

			/*
			 * Stop the chip.
			 */
			lr->lance_rap = LANCE_CSR0;
			lr->lance_csr = LANCE_STOP;

		} while (node != OBP_NONODE) ;

		/* restore mapping of le_page */
		setpgmap(le_page, pte_orig);

		prom_stack_fini(stk);

	}	break;

	default:
		/* Nothing needed since these proms do a complete reset */
		break;
	}

	return;
}
