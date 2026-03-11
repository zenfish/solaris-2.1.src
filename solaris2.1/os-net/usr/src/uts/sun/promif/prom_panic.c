/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_panic.c	1.4	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

void
prom_panic(char *s)
{
	if (!s)
		s = "unknown panic";
	prom_printf("prom_panic: %s\n", s);
	prom_enter_mon();
}
