#ident "@(#)mach_sun3.c	1.3 91/02/15 OWLOGIN SMI"


#include <sun3/cpu.h>
#include "misc.h"


void
WSType_TrySun3(hostid)
    long hostid;
{
    hostid = (hostid >> 24) & (CPU_ARCH | CPU_MACH);

    if ((hostid & CPU_ARCH) == SUN3_ARCH) {
	switch(hostid) {
	    case CPU_SUN3_160:
		GR.workstationtype = "Sun 3/75, 3/160 or 3/180";
		break;
	    case CPU_SUN3_50:
		GR.workstationtype = "Sun 3/50";
		break;
	    case CPU_SUN3_260:
		GR.workstationtype = "Sun 3/260 or 3/280";
		break;
	    case CPU_SUN3_110:
		GR.workstationtype = "Sun 3/110";
		break;
	    case CPU_SUN3_60:
		GR.workstationtype = "Sun 3/60";
		break;
	    case CPU_SUN3_E:
		GR.workstationtype = "Sun 3E";
		break;
	    default:
		GR.workstationtype = "Sun 3";
		break;
	}
    }
}
