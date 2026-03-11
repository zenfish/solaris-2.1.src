#ident	"@(#)idprom.c	1.8	92/07/14 SMI"

/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#include <sys/machparam.h>
#include <sys/cpu.h>
#include <sys/mon/idprom.h>
#include <sys/promif.h>

caddr_t
imp_getidprom(caddr_t buf)
{
	int version;
	dnode_t rootnode, cpunode;
	struct idprom *idp;

	version = prom_getversion();
	rootnode = prom_nextnode(0);

	if (version < 0) {
		(void) getidprom_sun4(buf);
		idp = (struct idprom *)buf;
		if (idp->id_format == IDFORM_1)
			return (buf);
	} else if (version >= 0) {
		if (prom_getproplen(rootnode, OBP_IDPROM) ==
				sizeof (struct idprom)) {
			prom_getprop(rootnode, OBP_IDPROM, buf);
			idp = (struct idprom *)buf;
			if (idp->id_format == IDFORM_1)
                                       return (buf);
                }
	}
	/* should not get here */
	prom_panic("imp_getidprom():  cannot read idprom");
	return ((caddr_t)0);
}
