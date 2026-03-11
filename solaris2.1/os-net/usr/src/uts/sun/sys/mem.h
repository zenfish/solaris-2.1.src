/*
 * Copyright (c) 1987, by Sun Microsystems, Inc.
 */

#ifndef _SYS_MEM_H
#define	_SYS_MEM_H

#pragma ident	"@(#)mem.h	1.10	92/07/14 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Memory Device Minor Numbers
 */
#define	M_MEM		0	/* /dev/mem - physical main memory */
#define	M_KMEM		1	/* /dev/kmem - virtual kernel memory & I/O */
#define	M_NULL		2	/* /dev/null - EOF & Rathole */
#define	M_MBMEM		3	/* /dev/mbmem - Multibus memory space (1 Meg) */
#define	M_MBIO		4	/* /dev/mbio - Multibus I/O space (64k) */
#define	M_VME16D16	5	/* /dev/vme16d16 - VME 16bit addr/16bit data */
#define	M_VME24D16	6	/* /dev/vme24d16 - VME 24bit addr/16bit data */
#define	M_VME32D16	7	/* /dev/vme32d16 - VME 32bit addr/16bit data */
#define	M_VME16D32	8	/* /dev/vme16d32 - VME 16bit addr/32bit data */
#define	M_VME24D32	9	/* /dev/vme24d32 - VME 24bit addr/32bit data */
#define	M_VME32D32	10	/* /dev/vme32d32 - VME 32bit addr/32bit data */
#define	M_EEPROM	11	/* /dev/eeprom - on board eeprom device */
#define	M_ZERO		12	/* /dev/zero - source of private memory */
#define	M_ATBUS		13	/* /dev/at - AT bus space */
#define	M_WEITEK	14	/* /dev/weitek - weitek floating point proc */
#define	M_METER		15	/* /dev/meter - Sunray performance meters */

/*
 * SBus minor number is slot number in the low byte, instance number in the
 * next most significant byte.  Since it does not live in the mem driver
 * any longer, it does not need a special minor number to identify it as SBus
 */
#define	M_SBUS_SLOTMASK	0xff	/* mask for SBus slot number in minor number */

/*
 * Convert SBus memory minor number to instance number.
 */
#define	SBUS_INSTMASK	0xff
#define	SBUS_INSTSHIFT	0x8
#define	SBUSINSTANCE(minor)	(((minor) >> SBUS_INSTSHIFT) & SBUS_INSTMASK)

/*
 * Convert VME memory minor number to instance number.
 */
#define	VME_INSTMASK	0xff
#define	VME_INSTSHIFT	0x8
#define	VMEINSTANCE(minor)	(((minor) >> VME_INSTSHIFT) & VME_INSTMASK)

/*
 * MJ: XXX: Missing /dev/meter ioctls.
 * Also missing _SUNDIAG_V2P ioctl.
 */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_MEM_H */
