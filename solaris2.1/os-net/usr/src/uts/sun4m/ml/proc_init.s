/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)proc_init.s	1.25	92/10/10 SMI"

#ifdef MP

#if defined(lint)
#include <sys/types.h>
#else	/* lint */
#include "assym.s"
#endif	/* lint */

#include <sys/asm_linkage.h>
#include <sys/psw.h>
#include <sys/mmu.h>
#include <sys/machthread.h>
#include <sys/devaddr.h>
#include <sys/param.h>

/*
 * Processor initialization
 *
 * The boot prom turns control over to us with the MMU
 * turned on and the context table set to whatever the
 * master asked for. How nice!
 */

	! allocate a temporary stack to run on while we figure who and
	! what we are.
	.align	8
etmpstk:
	.skip	4*256
tmpstk:
	.word	0


#if defined(lint)

void
cpu_startup(void)
{}

#else	/* lint */
	ENTRY(cpu_startup)
	!
	! XXX - Do we want to enable traps, or would this
	! just be useable for debugging purposes?
	!
	set	PSR_S|PSR_PIL|PSR_ET, %g1
	mov	%g1, %psr		! setup psr, leave traps
					! enabled for monitor.
	nop; nop; nop
	mov	0x02, %wim		! setup wim

	!
	! get cpu id the hard way.  After this we always use the tbr
	! to figure out the module/cpu id.
	!
	! Check to see if this is a ROSS or VIKING module.  If Viking
	! we ASSUME there is an MXCC, and we use the MXCC Port Register to
	! determine which cpu this is.
	sethi	%hi(viking), %l1
	ld	[%l1 + %lo(viking)], %l1
	tst	%l1
	bz,a	1f
	nop

	sethi	%hi(MXCC_PORT), %l1
	add	%l1, %lo(MXCC_PORT), %l1
	lda	[%l1]ASI_MXCC, %l1
	sll	%l1, 6, %l1
	srl	%l1, 30, %l1
	b,a	2f
	nop

1:	lda     [%l1]ASI_MOD, %l1
	sll     %l1, 15, %l1
	srl     %l1, 30, %l1

2:	mov     %tbr, %l4
	bclr    0xfff, %l4              ! remove tt

	set	V_TBR_ADDR_BASE, %g1
	sll	%l1, 12, %l3
	or	%g1, %l3, %g1

	mov	%g1, %tbr		! set trap handler

	set	tmpstk, %l2
	sll	%l1, 8, %l3
	sub	%l2, %l1, %sp

	!
	! Turn the VAC on as early as possible to avoid
	! problems.
	!
	sethi	%hi(use_cache), %l3
	ld	[%l3 + %lo(use_cache)], %l3
	tst	%l3
	bz	1f
	nop
	sethi	%hi(cache), %l3
	ld	[%l3 + %lo(cache)], %l3
	set	CACHE_PAC, %g1
	andcc	%l3, %g1, %g0
	bz	2f
	nop
	call	pac_init
	nop
	b,a	3f
	nop

2:	set	CACHE_VAC, %g1
	andcc	%l3, %g1, %g0
	bz	1f
	nop
	call	vac_init
	nop

3:	call	turn_cache_on
	nop
1:
	call	cpu_exists
	nop

	! Wait for CPU 0 to set cpus_go_ahead.
	! This way all CPUs start up at the same
	! time after all have initialized their
	! caches.
4:	sethi	%hi(cpus_go_ahead), %l3
	ld	[%l3 + %lo(cpus_go_ahead)], %l3
	tst	%l3
	bz	4b
	nop

	!
	! We don't want to simply increment
	! ncpus right now because it is in the cache, and
	! we don't have the cache on yet for this CPU.
	!
	set     cpu, %l3
	sll     %l1, 2, %l2             ! offset into CPU vector.
	ld      [%l3 + %l2], %l3        ! pointer to CPU struct
	ld      [%l3 + CPU_THREAD], THREAD_REG  ! set thread pointer (%g7)

	!
	! Initialize flag register (%g6)
	!
	mov	1, FLAG_REG

        mov	%psr, %g1
        or	%g1, PSR_ET, %g1	! (traps may already be enabled)
        mov	%g1, %psr		! enable traps
        !
        ! Resume the thread allocated for the CPU.
        !
        ld	[THREAD_REG + T_PC], %i7
        ld	[THREAD_REG + T_SP], %fp
        ret				! "return" into the thread
	restore				! WILL cause underflow
	SET_SIZE(cpu_startup)
#endif	/* lint */

#if defined(lint)

void
cpu_startup_vac(void)
{}

#else	/* lint */
	ENTRY(cpu_startup_vac)
	!
	! XXX - Do we want to enable traps, or would this
	! just be useable for debugging purposes?
	!
	set	PSR_S|PSR_PIL|PSR_ET, %g1
	mov	%g1, %psr		! setup psr, leave traps
					! enabled for monitor.
	nop; nop; nop
	mov	0x02, %wim		! setup wim

1:	lda     [%l1]ASI_MOD, %l1
	sll     %l1, 15, %l1
	srl     %l1, 30, %l1

2:	mov     %tbr, %l4
	bclr    0xfff, %l4              ! remove tt

	set	V_TBR_ADDR_BASE, %g1
	sll	%l1, 12, %l3
	or	%g1, %l3, %g1

	mov	%g1, %tbr		! set trap handler

	set	tmpstk, %l2
	sll	%l1, 8, %l3
	sub	%l2, %l1, %sp

	sethi	%hi(use_cache), %l3
	ld	[%l3 + %lo(use_cache)], %l3
	tst	%l3
	bz	4f
	nop

	call	vac_init
	nop

3:	call	turn_cache_on
	nop

	! Wait for CPU 0 to set cpus_go_ahead.
	! This way all CPUs start up at the same
	! time after all have initialized their
	! caches.
4:	sethi	%hi(cpus_go_ahead), %l3
	ld	[%l3 + %lo(cpus_go_ahead)], %l3
	tst	%l3
	bz	4b
	nop

	call	cpu_exists
	nop

	!
	! We don't want to simply increment
	! ncpus right now because it is in the cache, and
	! we don't have the cache on yet for this CPU.
	!
	set     cpu, %l3
	sll     %l1, 2, %l2             ! offset into CPU vector.
	ld      [%l3 + %l2], %l3        ! pointer to CPU struct
	ld      [%l3 + CPU_THREAD], THREAD_REG  ! set thread pointer (%g7)

	!
	! Initialize flag register (%g6)
	!
	mov	1, FLAG_REG

        mov	%psr, %g1
        or	%g1, PSR_ET, %g1	! (traps may already be enabled)
        mov	%g1, %psr		! enable traps
        !
        ! Resume the thread allocated for the CPU.
        !
        ld	[THREAD_REG + T_PC], %i7
        ld	[THREAD_REG + T_SP], %fp
        ret				! "return" into the thread
	restore				! WILL cause underflow
	SET_SIZE(cpu_startup_vac)
#endif	/* lint */
#endif	MP
