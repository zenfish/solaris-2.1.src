/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _SYS_DEVADDR_H
#define	_SYS_DEVADDR_H

#ident	"@(#)devaddr.h	1.27	92/10/01 SMI"

#ifdef __cplusplus
extern "C" {
#endif

#include <sys/physaddr.h>
#include <sys/cpu.h>

/*
 * Fixed virtual addresses.
 * Allocated from the top of the
 * available virtual address space
 * and working down.
 */

#define	MX_SUN4D_BRDS		(10)
#define	MX_XDBUS		(2)
#define	XDB_OFFSET		(0x100)

/*
 * number of pages needed for "well known" addresses
 */
#define	NWKPGS			6

/*
 * The base address of well known addresses, offset from PPMAPBASE
 * and rounded down so the bits will be right for the AGETCPU
 * macro (currenlty only used by sun4m).
 */
#define	V_WKBASE_ADDR		((PPMAPBASE - (NWKPGS * MMU_PAGESIZE)) & \
					~(3 << MMU_PAGESHIFT))

/*
 * FIXME: hardcoded to have up to 4 CPUs in the system.
 * as I'm not sure sure if this scheme will really be
 * useful for 4d.
 */

#define	V_TBR_ADDR_BASE		(V_WKBASE_ADDR + (0 * MMU_PAGESIZE))
#define	V_TBR_ADDR_CPU1		(V_WKBASE_ADDR + (1 * MMU_PAGESIZE))
#define	V_TBR_ADDR_CPU2		(V_WKBASE_ADDR + (2 * MMU_PAGESIZE))
#define	V_TBR_ADDR_CPU3		(V_WKBASE_ADDR + (3 * MMU_PAGESIZE))
#define	V_L1PT_ADDR		(V_WKBASE_ADDR + (4 * MMU_PAGESIZE))
#define	V_L1PT_ADDR2		(V_WKBASE_ADDR + (5 * MMU_PAGESIZE))

/* compatibility */
/* FIXME: these needs to be revisited */
#define	V_EEPROM_ADDR		0
#define	V_EEPROM_PGS		0x2		/* Pages needed for EEPROM */

#ifdef	__cplusplus
}
#endif

#endif /* !_SYS_DEVADDR_H */
