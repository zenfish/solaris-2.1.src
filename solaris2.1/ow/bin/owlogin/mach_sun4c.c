#ident "@(#)mach_sun4c.c	1.3 91/02/15 OWLOGIN SMI"


#include <sun4c/cpu.h>
#include "misc.h"

void
WSType_TrySun4c(hostid)
    long hostid;
{
    hostid = (GR.hostid >> 24) & (CPU_ARCH | CPU_MACH);

    if ((hostid & CPU_ARCH) == SUN4C_ARCH) {
	switch(hostid) {
	    case CPU_SUN4C_20:
		GR.workstationtype = "SPARCstation SLC";
		break;
	    case CPU_SUN4C_30:
		GR.workstationtype = "SPARCstation 4/30";
		break;
	    case CPU_SUN4C_40:
		GR.workstationtype = "SPARCstation IPC";
		break;
	    case CPU_SUN4C_50:
		GR.workstationtype = "SPARCstation 4/50";
		break;
	    case CPU_SUN4C_60:
		GR.workstationtype = "SPARCstation 1";
		break;
	    case CPU_SUN4C_65:
		GR.workstationtype = "SPARCstation 1+";
		break;
	    case CPU_SUN4C_70:
		GR.workstationtype = "SPARCstation 2";
		break;
	    case CPU_SUN4C_75:
		GR.workstationtype = "SPARCstation 2+";
		break;
	    case CPU_SUN4C_80:
		GR.workstationtype = "SPARCstation 3";
		break;
	    default:
		GR.workstationtype = "SPARCstation";
		break;
	}
    }
    return;
}
