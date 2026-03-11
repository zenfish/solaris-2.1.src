/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

/*
 * This file contains device addresses for the architecture.
 *
 * XXX	The very existence of this file is a bug.
 */

#ifndef _SYS_DEVADDR_H
#define	_SYS_DEVADDR_H

#pragma ident	"@(#)devaddr.h	1.25	92/07/14 SMI"

#include <sys/mmu.h>

#ifdef __cplusplus
extern "C" {
#endif

#define	OBIO_EEPROM_ADDR	0xFF1200
#define	OBIO_COUNTER_ADDR	0xFF1300
#define	OBIO_INT_REGS		0xFF1400
#define	OBIO_SYSCTL_REG		0xFF1F00
#define	OBIO_VMEBUS_ICR		0xFDF010	/* VMEbus interface */
						/*   control reg */
#define	OBIO_AUXIO_ADDR		0xFF1800
#define	OBIO_MEMERR_ADDR	0xF00000
#define	OBIO_SBUS_ADDR		0xFE0000	/* SBus & IOMMU control regs */
#define	OBIO_MODID_ADDR		0xFE0002	/* MID in SBus & IOMMU */
						/*   control regs */
#define	OBIO_DMPR_ADDR		0xF00001

/*
 * number of pages needed for "well known" addresses
 */
#define	NWKPGS			7

/*
 * The base address of well known addresses, offset from PPMAPBASE
 * and rounded down so the bits will be right for the AGETCPU
 * macro.
 */
#define	V_WKBASE_ADDR		((PPMAPBASE - (NWKPGS * MMU_PAGESIZE)) & \
					~(3 << MMU_PAGESHIFT))

#define	V_TBR_ADDR_BASE		(V_WKBASE_ADDR + (0 * MMU_PAGESIZE))
#define	V_TBR_ADDR_CPU1		(V_WKBASE_ADDR + (1 * MMU_PAGESIZE))
#define	V_TBR_ADDR_CPU2		(V_WKBASE_ADDR + (2 * MMU_PAGESIZE))
#define	V_TBR_ADDR_CPU3		(V_WKBASE_ADDR + (3 * MMU_PAGESIZE))
#define	V_TBR_WR_ADDR		(V_WKBASE_ADDR + (4 * MMU_PAGESIZE))
#define	V_L1PT_ADDR		(V_WKBASE_ADDR + (5 * MMU_PAGESIZE))
#define	V_L1PT_ADDR2		(V_WKBASE_ADDR + (6 * MMU_PAGESIZE))

#ifndef _ASM
extern caddr_t v_eeprom_addr;
#define	V_CLK1ADDR		(v_eeprom_addr+0x1FF8)
extern caddr_t v_vmectl_addr[];
#define	VMEBUS_ICR		((u_int *) v_vmectl_addr[0])
/* XXX depend on the order the prom maps the two VME registers */
#endif

/*
 * specify the per-cpu i/o mapping layout
 */
#define	PC_intregs	0x1000
#define	PC_utimers	0x1000

/* VMEbus Interface control register mask defines */
#define	VMEICP_IOC	0x80000000	/* IOCache enable */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_DEVADDR_H */
