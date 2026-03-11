/*
 * Tool Talk Database Manager (DM) - dm_exports.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Implementation of class _Tt_exports which implements a linked element
 * containing the export list (/etc/xtab) of a remote host.
 *
 */

#include <dm/dm_exports.h>

_Tt_exports::
_Tt_exports(const char *ahost, struct exports *exl)
{
	_host = ahost;
	_exps = exl;
}

_Tt_exports::
~_Tt_exports()
{
	free((char *)_exps);
}

_Tt_string& _Tt_exports::
host()
{
	return _host;
}

exports * _Tt_exports::
exports()
{
	return _exps;
}

void _Tt_exports::
print(FILE *fs) const
{
	fprintf(fs, "Exports list for host %s -\n", (char *)_host);
	struct exports *exl = _exps;
	while (exl) {
		fprintf(fs, "  ex_name = %s\n", exl->ex_name);
		exl = exl->ex_next;
	}
}


