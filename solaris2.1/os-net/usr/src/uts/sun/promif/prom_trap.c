/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_trap.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

/*
 * Not for the kernel.  Dummy replacement for kernel montrap.
 */
void
prom_montrap(void (*funcptr)())
{
	((*funcptr)());
}
