/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)module_vik.c	1.3	92/07/21 SMI"
	 /* From SunOS 4.1.1 */

#include <sys/param.h>
#include <sys/module.h>
#include <sys/mmu.h>

/*
 * Support for modules based on the TI Viking
 * chipset.
 */

int viking = 0;
int mxcc = 0;

void
vik_module_setup(mcr)
	int	mcr;
{
	viking = 1;
	if (!(mcr & CPU_VIK_MB))
		mxcc = 1;
}
