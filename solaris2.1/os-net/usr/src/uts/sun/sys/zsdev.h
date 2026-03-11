/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_ZSDEV_H
#define	_SYS_ZSDEV_H

/*
 * Onboard serial ports.
 * Device dependent software definitions.
 */

#pragma ident	"@(#)zsdev.h	1.7	92/07/14 SMI"

/*
 * Chip, buffer, and register definitions for Z8530 SCC
 */

#include <sys/dditypes.h>
#include <sys/ser_zscc.h>

#ifdef  __cplusplus
extern "C" {
#endif

/*
 * OUTLINE defines the high-order flag bit in the minor device number that
 * controls use of a tty line for dialin and dialout simultaneously.
 */
#define	OUTLINE		(1 << (NBITSMINOR - 1))
#define	UNIT(x)		(minor(x) & ~OUTLINE)
#define	ZSWR1_INIT	(ZSWR1_SIE|ZSWR1_TIE|ZSWR1_RIE)
#define	lbolt_condp	((cond_t *)&lbolt_cv)	/* XXX - DDI/DKI ? */

extern int zs_usec_delay;
#define	ZSDELAY()	drv_usecwait(zs_usec_delay)

#define	ZS_REG_SIZE	(2 * sizeof (struct zscc_device))

#define	PCLK		(19660800/4)	/* basic clock rate for UARTs */

#define	SDLCFLAG	0x7E

#define	ZS_ON		(ZSWR5_DTR|ZSWR5_RTS)
#define	ZS_OFF		0

/*
 * Modem control commands.
 */
#define	DMSET   0
#define	DMBIS   1
#define	DMBIC   2
#define	DMGET   3

/*
 * Macros to access a port
 */
#define	SCC_WRITEA(reg, val) { \
	((struct zscc_device *)((int)zs->zs_addr|ZSOFF))->zscc_control = reg; \
	ZSDELAY(); \
	((struct zscc_device *)((int)zs->zs_addr|ZSOFF))->zscc_control = val; \
	ZSDELAY(); \
	zs->zs_wreg[reg] = val; \
}
#define	SCC_WRITEB(reg, val) { \
	((struct zscc_device *)((int)zs->zs_addr&~ZSOFF))->zscc_control = reg; \
	ZSDELAY(); \
	((struct zscc_device *)((int)zs->zs_addr&~ZSOFF))->zscc_control = val; \
	ZSDELAY(); \
	zs->zs_wreg[reg] = val; \
}
#define	SCC_WRITE(reg, val)  { \
	zs->zs_addr->zscc_control = reg; \
	ZSDELAY(); \
	zs->zs_addr->zscc_control = val; \
	ZSDELAY(); \
	zs->zs_wreg[reg] = val; \
}

#define	SCC_READA(reg, var) { \
	((struct zscc_device *)((int)zs->zs_addr|ZSOFF))->zscc_control = reg; \
	ZSDELAY(); \
	var = ((struct zscc_device *)((int)zs->zs_addr|ZSOFF))->zscc_control; \
	ZSDELAY(); \
}
#define	SCC_READB(reg, var) { \
	((struct zscc_device *)((int)zs->zs_addr&~ZSOFF))->zscc_control = reg; \
	ZSDELAY(); \
	var = ((struct zscc_device *)((int)zs->zs_addr&~ZSOFF))->zscc_control; \
	ZSDELAY(); \
}
#define	SCC_READ(reg, var) { \
	zs->zs_addr->zscc_control = reg; \
	ZSDELAY(); \
	var = zs->zs_addr->zscc_control; \
	ZSDELAY(); \
}

#define	SCC_BIS(reg, val) { \
	zs->zs_addr->zscc_control = reg; \
	ZSDELAY(); \
	zs->zs_wreg[reg] |= val; \
	zs->zs_addr->zscc_control = zs->zs_wreg[reg]; \
	ZSDELAY(); \
}

#define	SCC_BIC(reg, val) { \
	zs->zs_addr->zscc_control = reg; \
	ZSDELAY(); \
	zs->zs_wreg[reg] &= ~val; \
	zs->zs_addr->zscc_control = zs->zs_wreg[reg]; \
	ZSDELAY(); \
}

#define	SCC_WRITE0(val) { \
	zs->zs_addr->zscc_control = val; \
	ZSDELAY(); \
}
#define	SCC_WRITEDATA(val) { \
	zs->zs_addr->zscc_data = val; \
	ZSDELAY(); \
}
#define	SCC_READ0()	zs->zs_addr->zscc_control
#define	SCC_READDATA()	zs->zs_addr->zscc_data


/*
 * Protocol specific entry points for driver routines.
 */
struct zsops {
	void	(*zsop_txint)();	/* xmit buffer empty */
	void	(*zsop_xsint)();	/* external/status */
	void	(*zsop_rxint)();	/* receive char available */
	void	(*zsop_srint)();	/* special receive condition */
	int	(*zsop_softint)();	/* second stage interrupt handler */
};

/*
 * Hardware channel common data.  One structure per port.
 * Each of the fields in this structure is required to be protected by a
 * mutex lock at the highest priority at which it can be altered.
 * The zs_flags, zs_wreg and zs_next fields can be altered by interrupt
 * handling code that runs at ZS_PL_HI (IPL 12), so they must be protected
 * by the mutex whose handle is stored in zs_excl_hi.  All others can be
 * protected by the zs_excl mutex, which is lower priority and adaptive.
 */
struct zscom {
	void		(*zs_vec[4])();	/* SCC interrupt vector routines */
	struct zscc_device *zs_addr;	/* address of second half of chip */
	caddr_t		zs_priv;	/* protocol private data */
	struct zsops	*zs_ops;	/* basic operations vectors */
	dev_info_t	*zs_dip;	/* dev_info */
	time_t		zs_dtrlow;	/* time dtr went low */
	short		zs_unit;	/* which channel (0:NZSLINE) */
        /*
	 * The zs_wreg, zs_next and zs_flags fields
	 * are protected by zs_excl_hi.
	 */
	short		zs_flags;	/* random flags */
	u_char		zs_wreg[16];	/* shadow of write registers */
	struct zscom	*zs_next; /* next in the circularly linked list */

	kmutex_t	*zs_excl;	/* zs adaptive mutex */
	kmutex_t	*zs_excl_hi;	/* zs spinlock mutex */
};

/*
 * Definition for zs_flags field
 */
#define	ZS_NEEDSOFT	1
#define	ZS_DOINGSOFT	2

#ifdef  _KERNEL
/*
 * ZSSETSOFT macro to pend a level 3 interrupt if one isn't already pending.
 */

extern kmutex_t	zs_soft_lock;		/* ptr to lock for zssoftpend */
extern int zssoftpend;			/* secondary interrupt pending */

#define	ZSSETSOFT(zs)	{		\
	mutex_enter(&zs_soft_lock);	\
	zs->zs_flags |= ZS_NEEDSOFT;	\
	if (!zssoftpend) {		\
		zssoftpend = 1;		\
		setzssoft();		\
	}				\
	mutex_exit(&zs_soft_lock);	\
}

#endif  /* _KERNEL */

/*
 * Lock priority definitions.
 * XXX: These should be obtained from configuration data, eventually.
 */
#define	ZS_PL   ipltospl(SPL3)		/* translates to SPARC IPL 6  */
#define	ZS_PL_HI ipltospl(SPLTTY)	/* translates to SPARC IPL 12 */

/*
 * Definitions for generic SCC programming routine
 */
struct zs_prog {
	struct zscom	*zs;	/* common data for this channel */
	u_char		flags;	/* see definitions below */
	u_char		wr4;	/* misc parameters and modes */
	u_char		wr11;	/* clock mode control */
	u_char		wr12;	/* BRG time constant Lo byte */
	u_char		wr13;	/* BRG time constant Hi byte */
	u_char		wr3;	/* receiver parameters and control */
	u_char		wr5;	/* transmitter parameters and control */
	u_char		wr15;	/* external status interrupt control */
};

/*
 * Definitions for zs_prog flags field
 */
#define	ZSP_SYNC		01	/* 0 = async line; 1 = synchronous */
#define	ZSP_NRZI		02	/* 0 = NRZ encoding; 1 = NRZI */
#define	ZSP_PLL			04	/* request use of PLL clock source */
#define	ZSP_LOOP		010	/* request interal loopback mode */
#define	ZSP_PARITY_SPECIAL	020	/* parity error causes ext status int */
#define	ZSP_ECHO		040	/* request auto echo mode */

#ifdef  __cplusplus
}
#endif

#endif /* !_SYS_ZSDEV_H */
