/*
 * Copyright (c) 1991 Sun Microsystems,  Inc.
 */

#ident	"@(#)mmu_asi.s	1.15	92/09/23 SMI"

#if defined(lint)
#include <sys/types.h>
#else
#include "assym.s"
#endif

#include <sys/asm_linkage.h>
#include <sys/mmu.h>
#include <sys/machthread.h>

/*
 * simple access macros
 */
#define	SRMMU_GET_CTL(reg)		\
	set	RMMU_CTL_REG, reg;	\
	lda	[reg]ASI_MOD, reg;

#define	SRMMU_GET_FAV(reg)		\
	set	RMMU_FAV_REG, reg;	\
	lda	[reg]ASI_MOD, reg;

#define	SRMMU_GET_FSR(reg)		\
	set	RMMU_FSR_REG, reg;	\
	lda	[reg]ASI_MOD, reg;

/*
 * simple optimization(s) - old state w/NF in (reg)
 */
#define	SRMMU_SET_NF(reg, scr)		\
	set	RMMU_CTL_REG, reg;	\
	lda	[reg]ASI_MOD, reg;	\
	or	reg, MMCREG_NF, reg;	\
	set	RMMU_CTL_REG, scr;	\
	sta	reg, [scr]ASI_MOD;

#define	SRMMU_CLR_NF(reg, scr)		\
	andn	reg, MMCREG_NF, reg;	\
	set	RMMU_CTL_REG, scr;	\
	sta	reg, [scr]ASI_MOD;

/*
 * u_int
 * mmu_getsyncflt()
 *
 *	Get the fault status and fault address info and stuff
 *	it into the per-CPU struct.  N.B.: register usage must
 *	match locore's expectations.
 */

#if !defined(lint)

	ENTRY(mmu_getsyncflt)
	! load CPU struct addr to %g1 using %g4.
	CPU_ADDR(%g1, %g4)
	set	RMMU_FAV_REG, %g4
	lda	[%g4]ASI_MOD, %g4
	st	%g4, [%g1 + CPU_SYNCFLT_ADDR]
	set	RMMU_FSR_REG, %g4
	lda	[%g4]ASI_MOD, %g4
	retl
	st	%g4, [%g1 + CPU_SYNCFLT_STATUS]
	SET_SIZE(mmu_getsyncflt)
	! sun4d/ml/locore.s - .entry, sys_trap

#endif	/* lint */

#define	PAGE_MASK		0xfff
#define	FLUSH_CODE(type)	(type << 8)

#if defined(lint)

/* ARGSUSED */
u_int
mmu_probe(caddr_t vaddr)
{ return (0); }

#else	/* lint */

	ENTRY(mmu_probe)
	andn	%o0, PAGE_MASK, %o0
	or	%o0, FLUSH_CODE(FT_ALL), %o0
	retl
	lda	[%o0]ASI_FLPR, %o0		! delay slot
	SET_SIZE(mmu_probe)

#endif	/* lint */
