/*
 * Copyright (c) 1986-1992, by Sun Microsystems, Inc.
 */

#ident	"@(#)kprof.s 1.8	92/08/17 SMI"


#if defined(lint)
void
kprof()
{}
#else  /* lint */
#include <sys/psw.h>
#include <sys/machthread.h>
#include <sys/gprof.h>
#include "assym.s"

	.section 	".text"
	.align	4

!	.section	".data"
!	.global	kpri, kticks, kprimin4

!kpri:
!	.word 0, 0, 0, 0, 0, 0, 0, 0
!	.word 0, 0, 0, 0, 0, 0, 0, 0
!kticks:
!	.word 0
!kprimin4:
!	.word 0*4			! Lowest prio to trace PC of, times 4.

	.section	".text"
	.global	kprof
/*
 * Kernel profiling interrupt, called once it is determined
 * a valid clock interrupt at level 14 is pending.
 *
 * Use the local registers in the trap window and return.
 * entry state:	%l0 = psr
 *		%l1 = pc
 *		%l2 = npc
 */

kprof:
/*
 *	b 	kdone
 *	nop
 */
!	these are nice measurements, time at each priority, but nobdy 
!	ever uses them
!	and	%l0, PSR_PIL, %l4	! priority(times 4) into %l4
!	srl	%l4, PSR_PIL_BIT-2, %l4
!	set	kpri, %l6		! address of priority buckets
!	ld	[%l6 + %l4], %l7	! increment priority bucket
!	inc	%l7
!	st	%l7, [%l6 + %l4]

!	sethi	%hi(kprimin4), %l7	! minimum priority to profile
!	lduh	[%l7 + %lo(kprimin4)], %l7
!	cmp	%l4, %l7		! if current priority < min*4, return
!	bl	kdone

#ifdef TRACE

! if we are tracing we don't want to do pc sampling

	bz	kdone
	nop
#endif	/* TRACE */

	btst	PSR_PS, %l0		! check pS bit
	bz	kdone			! not in supervisor mode, return
	nop

! the convention for locore's test_prof is to put the profiling struct
! address into %l3 before branching to kprof

	mov	%l3, %l6
	ld	[%l6 + PROFILING], %l7
	cmp	%l7, PROFILE_ON		! find out if profiling is turned on
	bnz	kdone			
	nop

	ld	[%l6 + MODULE_HIGHPC], %l7
	cmp	%l1, %l7
	bge	kdone
        nop
        ld      [%l6 + MODULE_LOWPC], %l7
        cmp     %l1, %l7
        bl     KERNEL_ADDRESS
        nop

! a module routine's base address to subtract to get an index into the froms
! array is: index = base address-(kernel_lowpc + (module_lowpc - kernel_highpc))

        ld      [%l6 + KERNEL_HIGHPC], %l5
        sub     %l7, %l5, %l4
        ld      [%l6 + KERNEL_LOWPC], %l7
        add     %l7, %l4, %l5
	sub	%l1, %l5, %l3
        b       HAVE_INDEX
        nop

KERNEL_ADDRESS:
	ld	[%l6 + KERNEL_HIGHPC], %l7
        cmp     %l1, %l7
	bge     kdone
	nop
        ld      [%l6 + KERNEL_LOWPC], %l7
        cmp     %l1, %l7
        bl     kdone
        nop
	sub	%l1, %l7, %l3

HAVE_INDEX:
	ld	[%l6 + PROF_KCOUNT], %l4	! get kcount array address
	srl	%l3, 2, %l3		! divide offset by 2
	sll	%l3, 1, %l3		! this only divides the offset by 2
	lduh	[%l4 + %l3], %l7	! increment a bucket
	inc	%l7
	sth	%l7, [%l4 + %l3]
kdone:
	!
	! return from trap
	!
	mov	%l0, %psr		! reinstall PSR_CC
	jmp	%l1			! return from trap
	rett	%l2
#endif  /* lint */
