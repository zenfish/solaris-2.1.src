/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)module_ross.c	1.5	92/07/21 SMI"
	 /* From SunOS 4.1.1 */

#include <sys/param.h>
#include <sys/module.h>

/*
 * Support for modules based on the Cypress CY604/CY605
 * memory management unit.
 */

#ifdef	VAC
extern void	ross_vac_init();
extern void	ross_vac_pageflush();
extern void	ross_vac_flush();
extern void	ross_cache_on();
#endif	/* VAC */

void
ross_module_setup(mcr)
	int	mcr;
{

#ifdef	VAC
	extern void (*v_cache_on)();
	extern int vac;

	vac = 1;
	v_vac_init = ross_vac_init;
	v_vac_pageflush = ross_vac_pageflush;
	v_vac_flush = ross_vac_flush;
	v_cache_on = ross_cache_on;
#endif	/* VAC */
}
