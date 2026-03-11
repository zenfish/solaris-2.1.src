/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/param.h>
#include <sys/module.h>

#pragma ident	"@(#)module_tsu.c	1.3	92/07/21 SMI" 
	/* From SunOS 4.1.1 */

/*
 * Support for modules based on the TI Tsunami
 * chipset.
 */

int tsunami = 0;

void
tsu_module_setup(mcr)
	int	mcr;
{
	tsunami = 1;
}
