#ident "@(#)mach_sun4.c	1.4 91/02/15 OWLOGIN SMI"


#include <sun4/cpu.h>
#include "misc.h"

void
WSType_TrySun4(hostid)
    long hostid;
{
    hostid = (GR.hostid >> 24) & (CPU_ARCH | CPU_MACH);

    if ((hostid & CPU_ARCH) == SUN4_ARCH) {
	switch(hostid) {
	    case CPU_SUN4_260:
		GR.workstationtype = "Sun 4/260 or 4/280";
		break;
	    case CPU_SUN4_110:
		GR.workstationtype = "Sun 4/110";
		break;
	    case CPU_SUN4_330:
		GR.workstationtype = "SPARCstation 330, 370, or 390";
		break;
#ifdef CPU_SUN4_460		/* 4.1 */
	    case CPU_SUN4_460:
		GR.workstationtype = "SPARCserver 470 or 490";
		break;
#endif
#ifdef CPU_SUN4_470		/* 4.1.1 */
	    case CPU_SUN4_470:
		GR.workstationtype = "SPARCserver 470 or 490";
		break;
#endif
	    default:
		GR.workstationtype = "SPARCstation";
		break;
	}
    }
    return;
}
