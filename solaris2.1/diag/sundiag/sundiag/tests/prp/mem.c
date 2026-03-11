static char     sccsid[] = "@(#)mem.c 1.3 7/24/92 Copyright 1984 Sun Micro";

#include "brd_dscp.h"

extern int true();

char *grp[] = {"good","missing SIMM","mismatch SIMM", "multiple bad pages"};

BIT_DESCRIPTION drg_group[] =
{
	true,	0xc0,	"\tDynabus 0 Group 0: ",	grp,1,	NL,
	true,	0x30,	"\tDynabus 0 Group 1: ",	grp,1,	NL,
	true,	0x0c,	"\tDynabus 1 Group 0: ",	grp,1,	NL,
	true,	0x03,	"\tDynabus 1 Group 1: ",	grp,1,	END,
};

BIT_DESCRIPTION scp_group[] =
{
	true,	0xc0,	"\tDynabus 0 Group 0: ",	grp,1,	NL,
	true,	0x30,	"\tDynabus 0 Group 1: ",	grp,1,	NL,
	true,	0x0c,	"\tDynabus 0 Group 2: ",	grp,1,	NL,
	true,	0x03,	"\tDynabus 0 Group 3: ",	grp,1,	END,
};
