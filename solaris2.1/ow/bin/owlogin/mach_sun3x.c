#ident "@(#)mach_sun3x.c	1.3 91/02/15 OWLOGIN SMI"


#include <sun3x/cpu.h>
#include "misc.h"

void
WSType_TrySun3x(hostid)
    long hostid;
{
    hostid = (GR.hostid >> 24) & (CPU_ARCH | CPU_MACH);

    if ((hostid & CPU_ARCH) == SUN3X_ARCH) {
	switch(hostid) {
	    case CPU_SUN3X_470:
		GR.workstationtype = "Sun 3/470";
		break;
	    case CPU_SUN3X_80:
		GR.workstationtype = "Sun 3/80";
		break;
	    default:
		GR.workstationtype = "Sun 3X";
		break;
	}
    }
    return;
}
