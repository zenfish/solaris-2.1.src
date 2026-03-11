/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef	_SYS_MACHTHREAD_H
#define	_SYS_MACHTHREAD_H

#pragma ident	"@(#)machthread.h	1.19	92/09/23 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

#define	PROC_REG	%g6		/* pointer to current proc struct */
#define	FLAG_REG	PROC_REG	/* also used as flag for mutex_enter */
#define	THREAD_REG	%g7		/* pointer to current thread data */

/*
 * This code *knows* device_id encodings,
 * any revision of conventions, or hardware *MUST* be reflected here!
 * XXX this should really just be reading the jtag value from some ASIC.
 */
#define	ASI_BB			0x2f
#define	BB_BASE			0xf0000000

#define	XOFF_BOOTBUS_STATUS3	0x14	/* dual only */
#define	BB_CPU_MASK		0xf8
#define	BB_CPU_SHIFT		(3 - 2)	/* 3 bits, word aligned */

/*
 * Assembly macro to find address of the current CPU.
 * Used when coming in from a user trap - cannot use THREAD_REG.
 * Args are destination register and one scratch register.
 */
#define	CPU_ADDR(reg, scr) 						\
	.global	cpu;							\
	set	BB_BASE + (XOFF_BOOTBUS_STATUS3 << 16), scr;		\
	lduba	[scr]ASI_BB, scr;					\
	and	scr, BB_CPU_MASK, scr;					\
	srl	scr, BB_CPU_SHIFT, scr;					\
	set	cpu, reg;						\
	ld	[reg + scr], reg;

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_MACHTHREAD_H */
