/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)subr_4d.s	1.50	92/10/01 SMI"

#if defined(lint)
#include <sys/types.h>
#include <sys/reg.h>
#endif

/*
 * General machine architecture & implementation specific
 * assembly language routines.
 */

#include <sys/asm_linkage.h>
#include <sys/psw.h>
#include <sys/mmu.h>

/*
 * return 32-bit contents at the 36-bit physical address, the upper 4 bits
 * will be in the %o0 and the lower 32 in %o1
 */

#if defined(lint)

/* ARGSUSED */
u_int
ldphys36(unsigned long long phys_addr)
{ return (0); }

#else	/* lint */

	ENTRY(ldphys36)
	and	%o0, 0xF, %o0		! make sure no bogus bits are set
#ifdef sun4d
	! Since we're going to be messing with the AC bit and interrupt
	! handling routines expect it in a certain state, we can't
	! allow interrupts (even level 15) so disable traps.

	mov	%psr, %o5		! save psr in %o5
	andn	%o5, PSR_ET, %o2	! clear enable traps bit
	mov	%o2, %psr		! new psr
	nop; nop

	! sun4d has the requirement that all memory accesses must
	! be cached and all I/O accesses must be non-cached.
	! The 36-bit physical address space is divided into memory space
	! and I/O space (see section 3.2 of sun4d arch manual):
	! PA [35:32] 0x0 - 0x7 is memory space and the AC bit should be on
	! PA [35:32] 0x8 - 0xF is I/O space and the AC bit should be off
	!
	! Disabling traps mean we will watchdog if we get another
	! trap.  To prevent this we turn on the no-fault bit so
	! the load doesn't cause a data access exception trap.  We
	! clear the fault status register so after the load we can
	! check for faults.

	lda	[%g0]ASI_MOD, %o4	! get MMU CSR
	cmp	%o0, 8			! check upper 4 bits
	bge	3f
	mov	0x2, %g1		! NF (no-fault) bit
	set	CPU_VIK_AC, %o2
	or	%g1, %o2, %g1		! AC bit
3:
	or	%g1, %o4, %g1		! or in NF bit and AC bit for mem
	sta	%g1, [%g0]ASI_MOD	! store new CSR

	set	RMMU_FSR_REG, %g1	! fault status reg address
	lda	[%g1]ASI_MOD, %g0	! read it to clear it
#endif
	set	1f, %o2			! set base of table
	sll	%o0, 3, %o3		! multiply by 8 to get offset
	jmp	%o2 + %o3		! jump to base + offset
	nop
1:
	ba	2f;	lda	[%o1]0x20, %o0
	ba	2f;	lda	[%o1]0x21, %o0
	ba	2f;	lda	[%o1]0x22, %o0
	ba	2f;	lda	[%o1]0x23, %o0
	ba	2f;	lda	[%o1]0x24, %o0
	ba	2f;	lda	[%o1]0x25, %o0
	ba	2f;	lda	[%o1]0x26, %o0
	ba	2f;	lda	[%o1]0x27, %o0
	ba	2f;	lda	[%o1]0x28, %o0
	ba	2f;	lda	[%o1]0x29, %o0
	ba	2f;	lda	[%o1]0x2A, %o0
	ba	2f;	lda	[%o1]0x2B, %o0
	ba	2f;	lda	[%o1]0x2C, %o0
	ba	2f;	lda	[%o1]0x2D, %o0
	ba	2f;	lda	[%o1]0x2E, %o0
	ba	2f;	lda	[%o1]0x2F, %o0
2:
#ifdef sun4d
	! The load may have caused a fault, let's check.
	set	RMMU_FSR_REG, %g1	! fault status reg address
	lda	[%g1]ASI_MOD, %g1
	tst	%g1
	bz	3f
	nop

	! we had a fault, time for some magic
	sta	%o4, [%g0]ASI_MOD	! restore MMU CSR
	set	0x1000 + RMMU_FSR_REG, %o4	! writable fsr
	or	%g1, MMU_SFSR_AT_SUPV, %g1	! make it look like supv data
	sta	%g1, [%o4]ASI_MOD	! put back fsr for trap()
	set	0x1000 + RMMU_FAV_REG, %o4	! writable far
	sta	%o1, [%o4]ASI_MOD	! put something in far for trap()

	! fake a data access exception trap
	set	2b, %o4			! this will be the nPC
	mov	%wim, %o5		! save wim
	mov	0, %wim
	save
	add	%i2, %i3, %l1		! add %o2 and %o3 from table jump
	add	%l1, 4, %l1		! add 4 to get PC at lda instr
	mov	%i4, %l2		! set nPC
	mov	%i5, %wim		! put back wim
	mov	%psr, %i2		! get psr
	or	%i2, PSR_PS, %i2	! set PS bit
	mov	%i2, %psr		! load new psr
	mov	%tbr, %i2		! get tbr
	andn	%i2, 0xFFF, %i2		! clear tt field
	add	%i2, 0x90, %i2		! add offset of data fault
	jmp	%i2
	nop

3:
	sta	%o4, [%g0]ASI_MOD	! restore MMU CSR
	mov	%o5, %psr		! restore psr
	nop; nop; nop			! paranoia
#endif
	retl
	nop
	SET_SIZE(ldphys36)

#endif	/* lint */

/*
 * return 32-bit contents at the 36-bit physical address, the upper 4 bits
 * will be in the %o0 and the lower 32 in %o1, and write new contents from
 * %o2.  We use a swapa so we can force this to be synchronous (so the fault
 * is detected right away) and because we want to return the old contents.
 */

#if defined(lint)

/* ARGSUSED */
u_int
stphys36(unsigned long long phys_addr, unsigned int val)
{ return (0); }

#else	/* lint */

	ENTRY(stphys36)
	and	%o0, 0xF, %o0		! make sure no bogus bits are set
#ifdef sun4d
	! Since we're going to be messing with the AC bit and interrupt
	! handling routines expect it in a certain state, we can't
	! allow interrupts (even level 15) so disable traps.

	mov	%psr, %o5		! save psr in %o5
	andn	%o5, PSR_ET, %g1	! clear enable traps bit
	mov	%g1, %psr		! new psr
	nop; nop

	! sun4d has the requirement that all memory accesses must
	! be cached and all I/O accesses must be non-cached.
	! The 36-bit physical address space is divided into memory space
	! and I/O space (see section 3.2 of sun4d arch manaul):
	! PA [35:32] 0x0 - 0x7 is memory space and the AC bit should be on
	! PA [35:32] 0x8 - 0xF is I/O space and the AC bit should be off
	!
	! Disabling traps mean we will watchdog if we get another
	! trap.  To prevent this we turn on the no-fault bit so
	! the load doesn't cause a data access exception trap.  We
	! clear the fault status register so after the load we can
	! check for faults.

	lda	[%g0]ASI_MOD, %o4	! get MMU CSR
	cmp	%o0, 8			! check upper 4 bits
	bge	3f
	mov	0x2, %g1		! NF (no-fault) bit
	set	CPU_VIK_AC, %o3
	or	%g1, %o3, %g1		! AC bit
3:
	or	%g1, %o4, %g1		! or in NF bit and AC bit for mem
	sta	%g1, [%g0]ASI_MOD	! store new CSR

	set	RMMU_FSR_REG, %g1	! fault status reg address
	lda	[%g1]ASI_MOD, %g0	! read it to clear it
#endif
	set	1f, %g1			! set base of table
	sll	%o0, 3, %o3		! multiply by 8 to get offset
	jmp	%g1 + %o3		! jump to base + offset
	mov	%o2, %o0
1:
	ba	2f;	swapa	[%o1]0x20, %o0
	ba	2f;	swapa	[%o1]0x21, %o0
	ba	2f;	swapa	[%o1]0x22, %o0
	ba	2f;	swapa	[%o1]0x23, %o0
	ba	2f;	swapa	[%o1]0x24, %o0
	ba	2f;	swapa	[%o1]0x25, %o0
	ba	2f;	swapa	[%o1]0x26, %o0
	ba	2f;	swapa	[%o1]0x27, %o0
	ba	2f;	swapa	[%o1]0x28, %o0
	ba	2f;	swapa	[%o1]0x29, %o0
	ba	2f;	swapa	[%o1]0x2A, %o0
	ba	2f;	swapa	[%o1]0x2B, %o0
	ba	2f;	swapa	[%o1]0x2C, %o0
	ba	2f;	swapa	[%o1]0x2D, %o0
	ba	2f;	swapa	[%o1]0x2E, %o0
	ba	2f;	swapa	[%o1]0x2F, %o0
2:
#ifdef sun4d
	! The load may have caused a fault, let's check.
	set	RMMU_FSR_REG, %g1	! fault status reg address
	lda	[%g1]ASI_MOD, %g1
	tst	%g1
	bz	3f
	nop

	! we had a fault, time for some magic
	sta	%o4, [%g0]ASI_MOD	! restore MMU CSR
	set	0x1000 + RMMU_FSR_REG, %o4	! writable fsr
	or	%g1, MMU_SFSR_AT_SUPV, %g1	! make it look like supv data
	sta	%g1, [%o4]ASI_MOD	! put back fsr for trap()
	set	0x1000 + RMMU_FAV_REG, %o4	! writable far
	sta	%o1, [%o4]ASI_MOD	! put something in far for trap()

	! fake a data access exception trap
	set	2b, %o4			! this will be the nPC
	mov	%wim, %o5		! save wim
	mov	0, %wim
	save
	add	%i2, %i3, %l1		! add %o2 and %o3 from table jump
	add	%l1, 4, %l1		! add 4 to get PC at lda instr
	mov	%i4, %l2		! set nPC
	mov	%i5, %wim		! put back wim
	mov	%psr, %i2		! get psr
	or	%i2, PSR_PS, %i2	! set PS bit
	mov	%i2, %psr		! load new psr
	mov	%tbr, %i2		! get tbr
	andn	%i2, 0xFFF, %i2		! clear tt field
	add	%i2, 0x90, %i2		! add offset of data fault
	jmp	%i2
	nop

3:
	sta	%o4, [%g0]ASI_MOD	! restore MMU CSR
	mov	%o5, %psr		! restore psr
	nop; nop; nop			! paranoia
#endif
	retl
	nop
	SET_SIZE(stphys36)

#endif	/* lint */

/*
 * CC Interrupt Mask routines
 */
#define	ASI_CC		0x02
#define	CC_BASE		0x01f00000	/* ASI-02 */
#define	CC_STAT_REG	0xb00

/*
 * 	This routine is called by poke and its cousins. We
 *	spin until no more pending XDBus I/O space writes 
 *	so that we know the write done by poke has completed.
 */

#if defined(lint)

/* ARGSUSED */
void
flush_writebuffers_to(caddr_t vaddr)
{}

#else	/* lint */

	ENTRY(flush_writebuffers_to)
	set	CC_BASE+CC_STAT_REG, %o0
1:
	ldda	[%o0]ASI_CC, %o2	! read into %o2 and %o3
	andcc	%o3, 0xf00, %o3		! get bits 8-11 (NCSPC)
	bnz	1b			! loop till no pending write
	nop

	retl
	nop
	SET_SIZE(flush_writebuffers_to)

#endif	/* lint */

/*
 *	argument passed via %g1 from "STUB" macro of modstubs.s
 */

#if defined(lint)

unsigned int
stub_install_common(void)
{ return (0); }

#else	/* lint */

	ENTRY(stub_install_common)
	save	%sp, -SA(MINFRAME), %sp
	call	install_stub,1
	mov	%g1, %o0		! delay slot
	jmp	%o0
	restore
	SET_SIZE(stub_install_common)

#endif	/* lint */

/*
 * SuperSPARC breakpoint support
 */

#include <sys/hwbkpt.h>

#if defined(lint)

unsigned long long
get_bkv(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_bkv)
	set	MDIAG_BKV, %o0
	retl
	ldda	[%o0]MDIAG_ASI, %o0
	SET_SIZE(get_bkv)

#endif	/* lint */

#if defined(lint)

unsigned long long
get_bkm(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_bkm)
	set	MDIAG_BKM, %o0
	retl
	ldda	[%o0]MDIAG_ASI, %o0
	SET_SIZE(get_bkm)

#endif	/* lint */

#if defined(lint)

unsigned long long
get_bkc(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_bkc)
	set	MDIAG_BKC, %o0
	retl
	ldda	[%o0]MDIAG_ASI, %o0
	SET_SIZE(get_bkc)

#endif	/* lint */

#if defined(lint)

unsigned long long
get_bks(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_bks)
	set	MDIAG_BKS, %o0
	retl
	ldda	[%o0]MDIAG_ASI, %o0
	SET_SIZE(get_bks)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_bkv(unsigned long long val)
{}

#else	/* lint */

	ENTRY(set_bkv)
	set	MDIAG_BKV, %o2
	retl
	stda	%o0, [%o2]MDIAG_ASI
	SET_SIZE(set_bkv)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_bkm(unsigned long long val)
{}

#else	/* lint */

	ENTRY(set_bkm)
	set	MDIAG_BKM, %o2
	retl
	stda	%o0, [%o2]MDIAG_ASI
	SET_SIZE(set_bkm)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_bkc(unsigned long long val)
{}

#else	/* lint */

	ENTRY(set_bkc)
	set	MDIAG_BKC, %o2
	retl
	stda	%o0, [%o2]MDIAG_ASI
	SET_SIZE(set_bkc)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_bks(unsigned long long val)
{}

#else	/* lint */

	ENTRY(set_bks)
	set	MDIAG_BKS, %o2
	retl
	stda	%o0, [%o2]MDIAG_ASI
	SET_SIZE(set_bks)

#endif	/* lint */

#if defined(lint)

unsigned long
get_ctrv(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_ctrv)
	retl
	lda	[%g0]CTRV_ASI, %o0
	SET_SIZE(get_ctrv)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_ctrv(unsigned long val)
{}

#else	/* lint */

	ENTRY(set_ctrv)
	retl
	sta	%o0, [%g0]CTRV_ASI
	SET_SIZE(set_ctrv)

#endif	/* lint */

#if defined(lint)

unsigned long
get_ctrc(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_ctrc)
	retl
	lda	[%g0]CTRC_ASI, %o0
	SET_SIZE(get_ctrc)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_ctrc(unsigned long val)
{}

#else	/* lint */

	ENTRY(set_ctrc)
	retl
	sta	%o0, [%g0]CTRC_ASI
	SET_SIZE(set_ctrc)

#endif	/* lint */

#if defined(lint)

unsigned long
get_ctrs(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_ctrs)
	retl
	lda	[%g0]CTRS_ASI, %o0
	SET_SIZE(get_ctrs)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_ctrs(unsigned long val)
{}

#else	/* lint */

	ENTRY(set_ctrs)
	retl
	sta	%o0, [%g0]CTRS_ASI
	SET_SIZE(set_ctrs)

#endif	/* lint */

#if defined(lint)

unsigned long
get_action(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_action)
	retl
	lda	[%g0]ACTION_ASI, %o0
	SET_SIZE(get_action)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
set_action(unsigned long val)
{}

#else	/* lint */

	ENTRY(set_action)
	retl
	sta	%o0, [%g0]ACTION_ASI
	SET_SIZE(set_action)

#endif	/* lint */

#if defined(lint)

unsigned long
get_sfsr(void)
{ return (0); }

#else	/* lint */

	ENTRY(get_sfsr)
	set     RMMU_FSR_REG, %o0
	retl
	lda     [%o0]ASI_MOD, %o0
	SET_SIZE(get_sfsr)

#endif	/* lint */

/*
 * swap register contents with memory location contents
 */
#if defined(lint)

/* ARGSUSED */
u_int
swapl(u_int val, caddr_t vaddr)
{ return (0); }

#else	/* lint */

	ENTRY(swapl)
	retl
	swap	[%o1], %o0
	SET_SIZE(swapl)

#endif	/* lint */
