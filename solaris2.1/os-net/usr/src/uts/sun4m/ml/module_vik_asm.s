/*
 *	Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 *
 * assembly code support for modules based on the
 * TI VIKING chip set.
 */

#ident	"@(#)module_vik_asm.s	1.6	92/07/14 SMI"

#if defined(lint)
#include <sys/types.h>
#else	/* lint */
#include "assym.s"
#endif	/* lint */

#include <sys/machparam.h>
#include <sys/asm_linkage.h>
#include <sys/mmu.h>
#include <sys/pte.h>
#include <sys/cpu.h>
#include <sys/psw.h>
#include <sys/trap.h>
#include <sys/devaddr.h>

#if defined(lint)

void
vik_mmu_getasyncflt(void)
{}

int
probe_pte_0(void)
{}

int
probe_1(void)
{}

int
probe_2(void)
{}

int
probe_3(void)
{}

void
bpt_reg(void)
{}

void
vik_pac_init(void)
{}

#ifdef notdef
void
vik_turn_cache_on(void)
{}
#endif

#else	/* lint */

	ENTRY_NP(vik_mmu_getasyncflt)
! %%%	need to work out how to talk with
! %%%	viking write pipe.
! get mfsr/mfar registers
! Viking/NE: a store buffer error will cause both a trap 0x2b and
! 	     a broadcast l15 interrupt. The trap will be taken first, but
! 	     afterwards there will be a pending l15 interrupt waiting for
! 	     this module. 
! Viking/E:  async fault status is in the mxcc error register
! 
! %o0    = MFSR
! %o0+4  = MFAR
! %o0+8  = -1 in Mbus mode;
!	 = Error register <63:32>
! %o0+12 = Error register <31:0>
!

	set	RMMU_FAV_REG, %o1		! MFSR and MFAR
	lda	[%o1]ASI_MOD, %o1
	st	%o1, [%o0+4]
	set	RMMU_FSR_REG, %o1
	lda	[%o1]ASI_MOD, %o1
	st	%o1, [%o0]

	sethi	%hi(mxcc), %o1
	ld	[%o1+%lo(mxcc)], %o1
	cmp	%o1, %g0
	be	1f
	set	-1, %o4

	set	MXCC_ERROR, %o1
	ldda	[%o1]ASI_MXCC, %o2		! get 64-bit error register
	st	%o2, [%o0+12]			! %o2 has PA<31 : 0>
	mov	%o3, %o4 			! %o3 (high nibble) status
	sub	%g0, 1, %o2			! set 0xFFFFFFFF to %o2
	sub	%g0, 1, %o3			! set 0xFFFFFFFF to %o3
	stda	%o2, [%o1]ASI_MXCC		! clear error register
1:
	retl
	st	%o4, [%o0+8]
	SET_SIZE(vik_mmu_getasyncflt)

	ENTRY(probe_pte_0)
	set	0xFFF, %o1
	andn	%o0, %o1, %o0
	retl
	lda	[%o0]ASI_FLPR, %o0
	SET_SIZE(probe_pte_0)

	ENTRY(probe_1)
	set	0xFFF, %o1
	andn	%o0, %o1, %o0
	set	0x100, %o1
	or	%o0, %o1, %o0
	retl
	lda	[%o0]ASI_FLPR, %o0
	SET_SIZE(probe_1)

	ENTRY(probe_2)
	set	0xFFF, %o1
	andn	%o0, %o1, %o0
	set	0x200, %o1
	or	%o0, %o1, %o0
	retl
	lda	[%o0]ASI_FLPR, %o0
	SET_SIZE(probe_2)

	ENTRY(probe_3)
	set	0xFFF, %o1
	andn	%o0, %o1, %o0
	set	0x300, %o1
	or	%o0, %o1, %o0
	retl
	lda	[%o0]ASI_FLPR, %o0
	SET_SIZE(probe_3)

/*
 * Breakpoint register
 * Set or unset bits
 */
	ENTRY(bpt_reg)
	lda	[%g0]ASI_MBAR, %o2
	or	%o0, %o2, %o0
	andn	%o0, %o1, %o0
	retl
	sta	%o0, [%g0]ASI_MBAR
	SET_SIZE(bpt_reg)

	ENTRY(vik_mmu_chk_wdreset)
	set     RMMU_FSR_REG, %o0
	lda     [%o0]ASI_MOD, %o0
	set	MMU_SFSR_EM, %o1
	retl
	and	%o0, %o1, %o0
	SET_SIZE(vik_mmu_chk_wdreset)

/*
 *	Note: it is extremely
 *	rare to need to flush physical caches,
 *	like just when going from cacheable to
 *	noncacheable. It is also fairly hard
 *	to flush the viking cache.
 */

	ENTRY(vik_pac_init_asm)
/*
 *	Don't clear the tags here.  The viking prom will clear the cache
 *	tags and leave the cache on.
 *	If we clear the tags here, all hell will break loose when the
 *	proms cache themselves.
 *
 *	set	0x80000000, %g1	
 *	sta	%g1, [%g1]ASI_ICFCLR	! clear i-$ lock bits
 *	sta	%g0, [%g0]ASI_ICFCLR	! clear i-$ valid bits 
 *	sta	%g1, [%g1]ASI_DCFCLR	! clear d-$ lock bits
 *	sta	%g0, [%g0]ASI_DCFCLR	! clear d-$ valid bits
 */

	set	RMMU_CTL_REG, %o5	! initialize viking
	lda	[%o5]ASI_MOD, %o4	! read mcr
	andn	%o4, %o0, %o4		! turn some bits off
	or	%o4, %o1, %o4		! turn some bits on
	sta	%o4, [%o5]ASI_MOD	! update mcr
	retl
	nop
	SET_SIZE(vik_pac_init_asm)


/* %%% TODO: initialize MXCC
 *		- write 0xFFFFFFFFFFFFFFFF to mxcc error register.  individual
 *		  bits in this register are write-1-to-clear.  This register 
 *		  is not affected by system reset.
 *		- initialize MXCC control register
 *		  CE <bit 2>: E$ enable.
 *		  PE <bit 3>: Parity enable.
 *		  MC <bit 4>: Multiple command enable
 *		  PF <bit 5>: Prefetch enable
 *		  RC <bit 9>: Read reference count only
 */
	ENTRY(vik_mxcc_init_asm)	! (clrbits, setbits)
	set	MXCC_ERROR, %o4
	sub	%g0, 1, %o2		! set 0xFFFFFFFFFFFFFFFF to %o2 and %o3
	sub	%g0, 1, %o3		! set 0xFFFFFFFFFFFFFFFF to %o2 and %o3
	stda	%o2, [%o4]ASI_MXCC

	set	MXCC_CNTL, %o4
	lda	[%o4]ASI_MXCC, %o5	! read mxcc control reg
	andn	%o5, %o0, %o5		! turn some bits off
	or	%o5, %o1, %o5		! turn some bits on
	retl
	sta	%o5, [%o4]ASI_MXCC	! update mxcc control reg
	SET_SIZE(vik_mxcc_init_asm)

	ENTRY(vik_turn_cache_on)
! %%% what do we stuff in here?
!     do we need to turn on MXCC here?
	retl
	nop
	SET_SIZE(vik_turn_cache_on)
#ifdef netdef
	set	CACHE_VIK_ON, %o2		!MBus mode
	set	RMMU_CTL_REG, %o0
	lda	[%o0]ASI_MOD, %o1
	andcc	%o1, CPU_VIK_MB, %g0
	bnz	1f				!MBus mode
	nop
	set	CACHE_VIK_ON_E, %o2		!CC mode
1:	or	%o1, %o2, %o1
	retl
	sta	%o1, [%o0]ASI_MOD
	SET_SIZE(vik_turn_cache_on)

	ENTRY(vik_probe_seg)
	and	%o0, MMU_PAGEMASK, %o0
	or	%o0, FT_SEG<<8, %o0
	retl
	lda	[%o0]ASI_FLPR, %o0
	SET_SIZE(vik_probe_seg)
#endif

#ifdef notneeded
	ENTRY(probe_pte_0)
	set     0xFFF, %o1
	andn    %o0, %o1, %o0
	retl
	lda     [%o0]ASI_FLPR, %o0
	SET_SIZE(probe_pte_0)
#endif

#endif	/* lint */


#ifdef lint

int
mxcc_pac_parity_chk_dis(void)
{}

#else	/* lint */

	ENTRY_NP(mxcc_pac_parity_chk_dis)
	set	MMU_SFSR_UD, %o3
	btst	%o3, %o0
	bnz	1f
	set	MMU_SFSR_P, %o4
	btst	%o4, %o0
	bnz	1f
	set	MXCC_ERR_CP, %o5
	btst	%o5, %o1
	bnz	1f

	nop				! nop REQUIRED to meet non impl-depend
	retl				! handling of DCTI rules.  See
	mov	%g0, %o0		! SPARC arch V8 fig. 5-11, 5-12
1:
	set	MXCC_CNTL, %o1
	lda	[%o1]ASI_MXCC, %o2	! read mxcc control reg
	set	MXCC_PE, %o3
	andn	%o3, %o2, %o2

	set	RMMU_CTL_REG, %o3	! initialize viking
	lda	[%o3]ASI_MOD, %o4	! read control register
	set	CPU_VIK_PE, %o5
	andn	%o5, %o4, %o4

	sta	%o2, [%o1]ASI_MXCC	! Turn off E$ parity bit
	sta	%o4, [%o3]ASI_MOD	! Turn off Viking parity bit

	retl
	mov	0x1, %o0
	SET_SIZE(mxcc_pac_parity_chk_dis)

#endif	/* lint */
