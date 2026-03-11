/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _SYS_EEPROM_H
#define	_SYS_EEPROM_H

#ident	"@(#)eeprom.h	1.11	92/09/03 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

#include <sys/devaddr.h>
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * The EEPROM is part of the Mostek MK48T02 clock chip. The EEPROM
 * is 2K, but the last 8 bytes are used as the clock, and the 32 bytes
 * before that emulate the ID prom. There is no
 * recovery time necessary after writes to the chip.
 */
#ifndef _ASM
struct ee_soft {
	u_short	ees_wrcnt[3];		/* write count (3 copies) */
	u_short	ees_nu1;		/* not used */
	u_char	ees_chksum[3];		/* software area checksum (3 copies) */
	u_char	ees_nu2;		/* not used */
	u_char	ees_resv[0xd8-0xc];	/* XXX - figure this out sometime */
};

/*
 * locks accesses to the eeprom when done through the /dev/mem driver
 */
extern kmutex_t  mm_lock;

#endif /* !_ASM */

#define	EEPROM_SIZE	0x1fd8		/* size of eeprom in bytes */
#define	EEPROM		((struct eeprom *)V_EEPROM_ADDR)

/*
 * ID prom constants. They are included here because the ID prom is
 * emulated by stealing 20 bytes of the eeprom.
 */
#define	IDPROM_ADDR	(V_EEPROM_ADDR+EEPROM_SIZE) /* virt addr of idprom */
#define	IDPROMSIZE	0x20			/* size of ID prom, in bytes */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_EEPROM_H */
