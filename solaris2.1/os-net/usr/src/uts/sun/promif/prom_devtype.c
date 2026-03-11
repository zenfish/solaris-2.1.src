/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prom_devtype.c	1.9	92/07/14 SMI"

#include <sys/promif.h>
#include <sys/promcommon.h>

int
prom_devicetype(dnode_t id, char *type)
{
	register int len;
	char buf[OBP_MAXDEVNAME];

	len = prom_getproplen(id, OBP_DEVICETYPE);
	if (len <= 0 || len >= OBP_MAXDEVNAME)
		return (0);

	(void) prom_getprop(id, OBP_DEVICETYPE, (caddr_t)buf);

	if (!prom_strcmp(type, buf))
		return (1);

	return (0);
}

int
prom_getnode_byname(dnode_t id, char *name)
{
	int len;
	char buf[OBP_MAXDEVNAME];

	len = prom_getproplen(id, OBP_NAME);
	if (len <= 0 || len >= OBP_MAXDEVNAME)
		return (0);

	(void) prom_getprop(id, OBP_NAME, (caddr_t)buf);

	if (!prom_strcmp(name, buf))
		return (1);

	return (0);
}
