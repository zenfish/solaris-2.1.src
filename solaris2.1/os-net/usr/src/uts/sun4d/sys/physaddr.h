/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)physaddr.h	1.14	92/10/01 SMI"

/*
 *	first cut of sun4d physical address defines
 */
#ifndef _SYS_PHYSADDR_H
#define	_SYS_PHYSADDR_H

/*
 * NOTE:	sun4d's physical memory is 36 bits [35..0]
 */
#define	PA_MEM_BASE	   0x00		   /* Base physical system memory  */
#define	PA_MEM_MAX	   0x3f0000000	   /* .. end of main memory	   */
#define	PA_SBUS_BASE	   0x800000000	   /* Base of SBus memory Space	   */
#define	PA_SBUS_MAX	   0xbf0000000	   /* .. end of SBus space	   */
#define	PA_ECSR_BASE	   0xf00000000	   /* Base of Extended CSR space   */
#define	PA_ECSR_MAX	   0xfd0000000	   /* .. end of PA_ECSR space	   */
#define	PA_CSR_BASE	   0xfe0000000	   /* Base of CSR Space		   */
#define	PA_LOCAL_BASE	   0xff0000000	   /* Base of local address space  */
#define	PA_LOCAL_BOOTBUS		(PA_LOCAL_BASE | (0x0 << 20))
#define	PA_LOCAL_ECACHE_BUS_TAGS	(PA_LOCAL_BASE | (0xf0 << 20))
#define	PA_LOCAL_BW_BASE		(PA_LOCAL_BASE | (0xff << 20))
#define	PA_LOCAL_BW_BASE		(PA_LOCAL_BASE | (0xff << 20))

#ifdef NOTYET_SETTLE
/*
 * for now we assume only one board
 *
 */
extern short   board_id = 0;	/*
				 * addr[31:28] in ECSR;
				 * [27:24] in CSR, and [33:30] in SBUS space
				 */
extern short   xdbus_id = 0;	  /* addr [9:8] in CSR only */
extern short   sbus_slot_id = 0;  /* addr[29:28] for SBUS space only */
#define	PA_ECSR_DEVBASE	  (PA_PA_ECSR_BASE | ((board_id & 0xf) << 28))
#define	PA_SBUS_DEVBASE	  (PA_SBUS_BASE | ((board_id & 0xf) << 30) | \
				((sbus_slot_id & 3) << 28))
/* two BWs */
#define	PA_CSR_DEVBASE	  (PA_CSR_BASE | ((board_id & 0xf) << 24) | \
				((xdbus_id & 3) << 8))
#define	PA_LOCAL_BW_REGS  (PA_LOCAL_BW_BASE | (xdbus_id << 8)) /* two BWs */
#endif NOTYET_SETTLE

#define	BOARDID_0	0
#define	XDBUSID_0	0
#define	SBUS_SLOTID_0	0

#define	PA_ECSR_DEVBASE	  (PA_PA_ECSR_BASE | (BOARDID_0 << 28))
#define	PA_SBUS_SLOTADDR  (PA_SBUS_BASE | (BOARDID_0 << 30) | \
				(SBUS_SLOTID_0 << 28))
#define	PA_CSR_DEVBASE	  (PA_CSR_BASE | (BOARDID_0 << 24) | \
				(XDBUSID_0 << 8))
#define	PA_LOCAL_BW_REGS   (PA_LOCAL_BW_BASE | \
				(XDBUSID_0 << 8)) /* two BWs */

#define	PA_ECSR_BOOTBUS		   (PA_ECSR_DEVBASE | (0x0 << 20))
#define	PA_ECSR_BOOTBUS_SIZE		   (7 << 20)
#define	PA_ECSR_ECACHE_BUS_TAGS	   (PA_ECSR_DEVBASE | (0x8 << 20))
#define	PA_ECSR_ECACHE_BUS_TAGS_SIZE	   (2 << 20)
#define	PA_ECSR_ECACHE_DATA	   (PA_ECSR_DEVBASE | (0x10 << 20))
#define	PA_ECSR_ECACHE_DATA_SIZE	   (2 << 20)
#define	PA_ECSR_ECACHE_PROC_TAGS   (PA_ECSR_DEVBASE | (0x18 << 20))
#define	PA_ECSR_ECACHE_PROC_TAGS_SIZE	   (2 << 20)
#define	PA_ECSR_CC_REGS		   (PA_ECSR_DEVBASE | (0x1f << 20))
#define	PA_ECSR_CC_REGS_SIZE		   (1 << 20)
#define	PA_ECSR_IO_XPTBL	   (PA_ECSR_DEVBASE | (0x20 << 20))
#define	PA_ECSR_IO_XPTBL_SIZE		   (7 << 20)
#define	PA_ECSR_SBI_REGS	   (PA_ECSR_DEVBASE | (0x28 << 20))
#define	PA_ECSR_SBI_REGS_SIZE		   (7 << 20)

/* Total of two, one per XDBus */
#define	PA_CSR_BW_REGS	   (PA_CSR_DEVBASE | (0x0 << 20))
#define	PA_CSR_IOC_REGS	   (PA_CSR_DEVBASE | (0x1 << 20))
#define	PA_CSR_MQH_REGS	   (PA_CSR_DEVBASE | (0x8 << 20))


/*
 * Cache Controller registers
 *	Access thru ECSR space by adding PA_ECSR_CC_REGS to following addr[19:0]
 *	Access thru ASI:0x2 space by adding PA_CC_REGS_ASI2 (0x1c0000)
 */
#define	OFF_CC_REGS_ASI2	    (0x1c << 20)
#define	OFF_CC_STREAM_DATA	    0
#define	OFF_CC_STREAM_DATA_SIZE	    (0x3f)
#define	OFF_CC_STREAM_SRC_ADDR	    (0x100)
#define	OFF_CC_STREAM_DEST_ADDR	    (0x200)
#define	OFF_CC_REF_COUNT	    (0x300)
#define	OFF_CC_INTR_PENDING		(0x406)	/* address off'ed */
#define	OFF_CC_INTR_MASK		(0x506)
#define	OFF_CC_INTR_PENDING_CLEAR	(0x606)
#define	OFF_CC_INTR_GEN_ASI2		    (0x704) /* ASI 0x2 access only */
#define	OFF_CC_BIST			    (0x804)
#define	OFF_CC_CONTROL				(0xa04) /* off'ed again */
#define	OFF_CC_STATUS				(0xb04)
#define	OFF_CC_RESET				(0xc04)
#define	OFF_CC_ERROR				    (0xe04)    /* off again.. */
#define	OFF_CC_COMPONENT_ID			    (0xf04)

/*
 * Bus Watcher registers
 *	Access thru CSR space by adding PA_CSR_BW_REGS (including addr[19:0])
 *	Access thru LOCAL space (0xffff) by adding PA_LOCAL_BW_REGS
 *	  (0xffff00?00)
 *	Note: Address [9,8] is to use select which BW (0 or 1)
 */
#define	OFFSET_TIMER_LIMIT		0x0
#define	OFFSET_TIMER_COUNTER		0x4
#define	OFFSET_TIMER_NONDEST_LIMIT	0x8
#define	OFFSET_TIMER_CONTROL		0xc
#define	OFFSET_USER_TIMER_MSW	OFFSET_TIMER_LIMIT
#define	OFFSET_USER_TIMER_LSW	OFFSET_TIMER_COUNTER

#define	OFF_BW_COMPOENT_ID	0
#define	OFF_BW_DBUS_CTL_STAT	0x8
#define	OFF_BW_DBUS_DATA	0x10
#define	OFF_BW_CONTROL		0x1000
#define	OFF_BW_INTR_TABLE	0x1040
#define	OFF_BW_INTR_TABLE_CLEAR 0x1080
#define	OFF_BW_PRESCALER	0x10c0
#define	OFF_BW_PROFILE_TIMER	0x2000
#define	OFF_BW_TICK_TIMER	0x3000
#define	OFF_BW_PROFILE_TIMER_LIMIT	\
		(OFF_BW_PROFILE_TIMER | OFFSET_TIMER_LIMIT)
#define	OFF_BW_PROFILE_TIMER_COUNTER	\
		(OFF_BW_PROFILE_TIMER | OFFSET_TIMER_COUNTER)
#define	OFF_BW_PROFILE_TIMER_NONDEST_LIMIT \
		(OFF_BW_PROFILE_TIMER | OFFSET_TIMER_NONDEST_LIMIT)
#define	OFF_BW_PROFILE_TIMER_CONTROL	\
		(OFF_BW_PROFILE_TIMER | OFFSET_TIMER_CONTROL)
#define	OFF_BW_TICK_TIMER_LIMIT		\
		(OFF_BW_TICK_TIMER | OFFSET_TIMER_LIMIT)
#define	OFF_BW_TICK_TIMER_COUNTER	\
		(OFF_BW_TICK_TIMER | OFFSET_TIMER_COUNTER)
#define	OFF_BW_TICK_TIMER_NONDEST_LIMIT \
		(OFF_BW_TICK_TIMER | OFFSET_TIMER_NONDEST_LIMIT)

/*
 * BOOTBUS registers
 *	Access thru ECSR space by adding PA_ESCR_BOOTBUS
 *	Access thru LOCAL space (0xff00) by adding PA_LOCAL_BOOTBUS
 *	Note: Address [9,8] is to use select which BW (0 or 1)
 */
#define	EPROM_SIZE		(8 << 16)	/* 1 Mb, only 512K used */
#define	NVRAM_SIZE		(4 << 16)	/* 40000 */
#define	SRAM_SIZE		(4 << 16)	/* 40000 */
#define	OFF_BOOTBUS_EPROM	0
#define	OFF_BOOTBUS_INTCHIP	(0x20 << 12)	/* BB interface chip program */
#define	OFF_BOOTBUS_INTCHIP_SIZE    0x1000
#define	OFF_BOOTBUS_STATUS1	(0x10 << 16)
#define	OFF_BOOTBUS_STATUS2	(0x12 << 16)
#define	OFF_BOOTBUS_CONTROL	(0x14 << 16)
#define	OFF_BOOTBUS_LED		(0x18 << 16)
#define	OFF_BOOTBUS_SOFTWARE_RESET	(0x1c << 16)
#define	OFF_BOOTBUS_UART1	(0x20 << 16)
#define	OFF_BOOTBUS_UART2	(0x22 << 16)
#define	OFF_BOOTBUS_NVRAM	(0x24 << 16)
#define	OFF_BOOTBUS_TOD		OFF_BOOTBUS_NVRAM
#define	OFF_BOOTBUS_SRAM	(0x28 << 16)
#define	OFF_BOOTBUS_JTAG_CMD	(0x30 << 16)

#define	OFFSET_UART_CONTROL1		0
#define	OFFSET_UART_DATA1		2
#define	OFFSET_UART_CONTROL2		4
#define	OFFSET_UART_DATA2		6
#define	OFF_BOOTBUS_SERIAL1_CONTROL	\
		(OFF_BOOTBUS_UART1 | OFFSET_UART_CONTROL1)
#define	OFF_BOOTBUS_SERIAL1_DATA	\
		(OFF_BOOTBUS_UART1 | OFFSET_UART_DATA1)
#define	OFF_BOOTBUS_SERIAL2_CONTROL	\
		(OFF_BOOTBUS_UART1 | OFFSET_UART_CONTROL2)
#define	OFF_BOOTBUS_SERIAL2_DATA	\
		(OFF_BOOTBUS_UART1 | OFFSET_UART_DATA2)
#define	OFF_BOOTBUS_MOUSE_CONTROL	\
		(OFF_BOOTBUS_UART2 | OFFSET_UART_CONTROL1)
#define	OFF_BOOTBUS_MOUSE_DATA	\
		(OFF_BOOTBUS_UART2 | OFFSET_UART_DATA1)
#define	OFF_BOOTBUS_KEYBOARD_CONTROL	\
		(OFF_BOOTBUS_UART2 | OFFSET_UART_CONTROL2)
#define	OFF_BOOTBUS_KEYBOARD_DATA	\
		(OFF_BOOTBUS_UART2 | OFFSET_UART_DATA2)

#define	OFFSET_TOD_CONTROL		0x1ff8
#define	OFFSET_TOD_SECOND		0x1ff9
#define	OFFSET_TOD_MINUTE		0x1ffa
#define	OFFSET_TOD_HOUR			0x1ffb
#define	OFFSET_TOD_DAY			0x1ffc
#define	OFFSET_TOD_MONTH		0x1ffd
#define	OFFSET_TOD_YEAR			0x1ffe
#define	OFF_BOOTBUS_TOD_CONTROL		(OFF_BOOTBUS_TOD | OFFSET_TOD_CONTROL)
#define	OFF_BOOTBUS_TOD_SECOND		(OFFSET_TOD_CONTROL | OFFSET_TOD_SECOND)
#define	OFF_BOOTBUS_TOD_MINUTE		(OFFSET_TOD_CONTROL | OFFSET_TOD_MINUTE)
#define	OFF_BOOTBUS_TOD_HOUR		(OFFSET_TOD_CONTROL | OFFSET_TOD_HOUR)
#define	OFF_BOOTBUS_TOD_DAY		(OFFSET_TOD_CONTROL | OFFSET_TOD_DAY)
#define	OFF_BOOTBUS_TOD_MONTH		(OFFSET_TOD_CONTROL | OFFSET_TOD_MONTH)
#define	OFF_BOOTBUS_TOD_YEAR		(OFFSET_TOD_CONTROL | OFFSET_TOD_YEAR)

/*
 * MQH registers
 *	Access thru CSR space by adding PA_CSR_MQH_REGS
 */
#define	OFF_MQH_COMPONENT_ID		0x0
#define	OFF_MQH_DBUS_CONTROL_STATUS	0x8
#define	OFF_MQH_DBUS_DATA		0x10
#define	OFF_MQH_GRP0_ADDR_DECODE	0x1000
#define	OFF_MQH_GRP1_ADDR_DECODE	0x1008
#define	OFF_MQH_GRP0_TYPE		0x1010
#define	OFF_MQH_GRP1_TYPE		0x1018
#define	OFF_MQH_MEM_CONTROL_STATUS	0x1020
#define	OFF_MQH_CORRECT_ERRADDR		0x2000
#define	OFF_MQH_CORRECT_ERRDATA		0x2008
#define	OFF_MQH_UNCORRECT_ERRADDR	0x2010
#define	OFF_MQH_UNCORRECT_ERRDATA	0x2018
#define	OFF_MQH_ECC_DIAG_CONTROL	0x2020
#define	OFF_MQH_TIMING_REGS		0x3000	/* for timing characteristics */
/* one set of Mem timing reg for both groups of SIMMS */
#define	OFF_MQH_TIMING_REGS_SIZE	0xa0

/*
 * IOC registers
 *	Access thru CSR space by adding PA_CSR_IOC_REGS
 */
#define	OFF_IOC_COMPONENT_ID		0x0
#define	OFF_IOC_DBUS_CONTROL_STATUS	0x8
#define	OFF_IOC_DBUS_DATA		0x10
#define	OFF_IOC_CONTROL			0x1000

/*
 * SBI registers
 *	Access thru ECSR space by adding PA_ECSR_SBI_REGS
 */
#define	OFF_SBI_COMPONENT_ID		0x0
#define	OFF_SBI_CONTROL			0x4
#define	OFF_SBI_STATUS			0x8
#define	OFF_SBI_SLOT0_CONFIG		0x10
#define	OFF_SBI_SLOT1_CONFIG		0x14
#define	OFF_SBI_SLOT2_CONFIG		0x18
#define	OFF_SBI_SLOT3_CONFIG		0x1c
#define	OFF_SBI_SLOT0_STBUF_CONTROL	0x20
#define	OFF_SBI_SLOT1_STBUF_CONTROL	0x24
#define	OFF_SBI_SLOT2_STBUF_CONTROL	0x28
#define	OFF_SBI_SLOT3_STBUF_CONTROL	0x2c
#define	OFF_SBI_INTR_STATE		0x30
#define	OFF_SBI_INTR_TARGET_ID		0x34
#define	OFF_SBI_INTR_DIAG		0x38

#endif	_SYS_PHYSADDR_H
