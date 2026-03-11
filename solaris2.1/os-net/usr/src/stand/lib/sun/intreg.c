#ident	"@(#)intreg.c	1.5	92/07/14 SMI" /* from SunOS 4.1 */ 

#include <sys/promif.h>
#include <sys/intreg.h>

#define INTREG_NAME     "interrupt-enable"

l14enable()
{
        caddr_t intreg;
        dnode_t intreg_node;
	dnode_t sp[OBP_STACKDEPTH];
	pstack_t *stk;
 
	stk = prom_stack_init(sp, sizeof(sp));
        intreg_node = prom_findnode_byname(prom_nextnode(0), INTREG_NAME, stk);
	prom_stack_fini(stk);
        if (intreg_node == OBP_NONODE)
                prom_panic("no interrupt-enable node?");
        if (prom_getprop(intreg_node, "address", (caddr_t)&intreg) != sizeof (caddr_t))
                prom_panic("no address property for intreg?");

	/* Do what we started out to do */
        *intreg |= IR_ENA_CLK14;
}
