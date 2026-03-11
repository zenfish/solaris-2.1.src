/*
 * Copyright (c) 1986-1992, by Sun Microsystems, Inc.
 */

#ident	"@(#)mcount.s 1.7	92/08/17 SMI"

#if defined(lint)
void
_mcount()
{}
#else
#include <sys/param.h>
#include <sys/asm_linkage.h>
#include <sys/machthread.h>
#include <sys/gprof.h>
#include "assym.s"

/* don't mess with FROMPC and SELFPC, or you won't be able to return */
#define	FROMPC		%i7
#define	SELFPC		%o7

/*
 *  register usage:  we're in the same window as the calling routine, so we
 *	only use the first 6 output registers, and there's lots of sharing
 */

#define PROFILE_STRUCT	%o5

#define FROM_P		%o4
#define SCRATCH4	FROM_P
#define	CPU_STRUCT	SCRATCH4

#define TOS_P		%o3
#define SCRATCH3	TOS_P

#define TOINDEX		%o2
#define PREVTOP		TOINDEX
#define SCRATCH2	TOINDEX

#define TOP		%o1
#define	SCRATCH1	TOP
#define	PROF_P		TOP

#define	SCRATCH0	%o0

/* some offsets */
#define	T_SELF		0
#define	T_CNT		4
#define	TOS_LINK	8

! _mcount is being used by tracing as a mechanism to trace each procedure's
! entry to analyze path lengths.  The compiler inserts the calls to _mcount
! via the -xpg option and the mcount code is conditionally compiled to
! call a trace point if TRACE is defined.
! The mechanism uses the profiling struct hung off each cpu to enable the
! system to boot far enough to get tracing initialized.  If there is no
! profiling struct the routine just returns, just as it does for profiling.
! The profiling struct is also used as a temporary storage for %i7 %o7 %o3 
! and %o0.  i7 and o7 must be preserved so the traced routine can
! return from whence it came.  o3 is saved because it is used by the
! trace call as a scratch register.  %o0 is saved because so many 
! routines put something in it just before the call to _mcount.
! Tracing and profiling are mutually exclusive.
! Using the profiling structure as temporaroy storage and the
! profile mutex also solve the MP case!

	.section	".text"
	.proc	0
	.global _mcount
	.type _mcount,#function
_mcount:

! Make sure there is a kern_profiling structure assigned to this cpu

	CPU_ADDR(CPU_STRUCT, PROFILE_STRUCT)
	ld	[CPU_STRUCT + CPU_PROFILING], PROFILE_STRUCT 
	tst	PROFILE_STRUCT			! no profile struct, just return
	bz	out			
	nop

#ifndef TRACE

! if we are tracing we will never be profiling

!  Make sure that we're profiling
	ld	[PROFILE_STRUCT + PROFILING], %l4
	cmp	%l4, PROFILE_ON			! find out if profiling is turned on
	bne	out
	nop

#endif

! grab the mt lock, if we can't get it return

	ldstub	[PROFILE_STRUCT + PROF_LOCK], SCRATCH4
	cmp	SCRATCH4, %g0 			! see if we are recursing
	bne	out				! if profiling is on return
	nop

#ifdef TRACE

	st	%i7, [PROFILE_STRUCT + PROFILING]
	st	%o7, [PROFILE_STRUCT + PROF_TOLIMIT]
	st	%o0, [PROFILE_STRUCT + PROF_TOS]
	st	%o3, [PROFILE_STRUCT + PROF_KCOUNT]
        TRACE_ASM_2 (%o3, TR_FAC_MCOUNT, TR_MCOUNT_ENTER, 0, %i7,
%o7);
	ld	[THREAD_REG + T_CPU], SCRATCH2
	ld	[SCRATCH2 + CPU_PROFILING], PROFILE_STRUCT
	cmp	PROFILE_STRUCT, %g0		! reload the profiling struct 
	be	out				! pointer if its null return
	nop
	ld	[PROFILE_STRUCT + PROFILING], %i7	! restore i7 after trace
	ld	[PROFILE_STRUCT + PROF_TOLIMIT], %o7	! restore o7 after trace
	ld	[PROFILE_STRUCT + PROF_TOS], %o0	! restore o0 after trace
	ld	[PROFILE_STRUCT + PROF_KCOUNT], %o3	! restore o3 after trace
	retl
	stb	%g0, [PROFILE_STRUCT + PROF_LOCK]	! clear profiling lock

#endif TRACE
	
!  Make sure (frompc is in kernel text space or module text space

	ld      [PROFILE_STRUCT + MODULE_HIGHPC], SCRATCH3
	cmp     FROMPC, SCRATCH3
	bgu     done
	nop
        ld      [PROFILE_STRUCT + MODULE_LOWPC], SCRATCH2
        cmp     FROMPC, SCRATCH2
        blu     KERNEL_ADDRESS
        nop

! a module routines base address to subtract to get an index into the froms 
! array is: module index = kernel_lowpc + (module_lowpc - kernel_highpc)

	ld	[PROFILE_STRUCT + KERNEL_HIGHPC], SCRATCH3
	sub	SCRATCH2, SCRATCH3, SCRATCH4
	ld	[PROFILE_STRUCT + KERNEL_LOWPC], SCRATCH2
	add	SCRATCH2, SCRATCH4, SCRATCH3
        sub     FROMPC, SCRATCH3, FROM_P
        b       HAVE_INDEX
        nop

KERNEL_ADDRESS:
	ld	[PROFILE_STRUCT + KERNEL_LOWPC], SCRATCH3
	ld	[PROFILE_STRUCT + KERNEL_TEXTSIZE], SCRATCH0
	sub	FROMPC, SCRATCH3, FROM_P
	cmp	FROM_P, SCRATCH0
	bgu	done
	nop


! from_p = &froms[(frompc-kernel_lowpc)/(HASHFRACTION*sizeof(short))]

HAVE_INDEX:
	ld	[PROFILE_STRUCT + PROF_FROMS], SCRATCH0
	sra	FROM_P, 2, FROM_P		!divide by 4 then multiply by
	sll	FROM_P, 1, FROM_P		!two; MUST be even
	add	SCRATCH0, FROM_P, FROM_P
	lduh	[FROM_P], TOINDEX		! toindex = *from_p
	tst	TOINDEX
	bne,a	oldarc
	sll	TOINDEX, 2, TOINDEX		! delay slot


! This is the first time we've seen a call from here; get new tostruct

	ld	[PROFILE_STRUCT + PROF_TOS], TOS_P	! &tos[0]
	ld 	[PROFILE_STRUCT + PROF_TOLIMIT], SCRATCH0
	lduh	[TOS_P+TOS_LINK], TOINDEX	!tos[0].link(last used struct)
	inc	TOINDEX				!increment to free struct
	sth	TOINDEX, [TOS_P+TOS_LINK]
	cmp	TOINDEX, SCRATCH0		!too many?
	bge,a	overflow
	nop
	

!  Initialize arc

	sth	TOINDEX, [FROM_P]		!*from_p = toindex
	sll	TOINDEX, 2, TOINDEX
	sll	TOINDEX, 1, SCRATCH0
	add	TOINDEX, SCRATCH0, TOINDEX	!toindex*sizeof(tostruct))
	add	TOS_P, TOINDEX, TOP		!top = &tos[toindex]
	st	SELFPC, [TOP+T_SELF]		!top->selfpc = selfpc (%i7)
	mov	1, SCRATCH0
	st	SCRATCH0, [TOP+T_CNT]		!top->count = 1
	b	done
	sth	%g0, [TOP+TOS_LINK]		!delay slot; top->link = 0


!  Not a new frompc

oldarc:
	sll	TOINDEX, 1, SCRATCH0
	ld	[PROFILE_STRUCT + PROF_TOS], TOS_P
	add	TOINDEX, SCRATCH0, TOINDEX	!(toindex*sizeof(tostruct))
	add	TOS_P, TOINDEX, TOP		!top = &tos[toindex]
	ld	[TOP+T_SELF], SCRATCH0		!top->selfpc
	ld	[TOP+T_CNT], SCRATCH2	!for later; don't want to be locked out
	cmp	SCRATCH0, SELFPC		!is this the right arc?
	bne,a	chainloop
	lduh	[TOP+TOS_LINK], SCRATCH0		!delay slot; top->link


!  Our arc was at the head of the chain.  This is the most common case.

	inc	SCRATCH2
	b	done
	st	SCRATCH2, [TOP+T_CNT]		!delay slot; increment count


!  We have to wander down the linked list, looking for our arc.  We only get
!	here for calls like "*foo()"

chainloop:
	tst	SCRATCH0			!top->link = 0?
	bne,a	next
	mov	TOP, PREVTOP			!delay slot; prevtop = top


!  We're at the end of the chain and didn't find top->selfpc == selfpc
!	Allocate a new tostruct

	lduh	[TOS_P+TOS_LINK], TOINDEX	!tos[0].link (last used struct)
	ld	[PROFILE_STRUCT + PROF_TOLIMIT], SCRATCH0
	inc	TOINDEX				!increment to free struct
	sth	TOINDEX, [TOS_P+TOS_LINK]
	cmp	TOINDEX, SCRATCH0		!check for overflow
	bge	overflow
	nop


!  Now initialize it and put it at the head of the chain

	sll	TOINDEX, 2, SCRATCH0
	sll	SCRATCH0, 1, TOP
	add	SCRATCH0, TOP, TOP		!(toindex*sizeof(tostruct))
	add	TOS_P, TOP, TOP			!top=&tos[toindex]
	st	SELFPC, [TOP+T_SELF]		!top->selfpc = selfpc
	mov	1, SCRATCH0
	st	SCRATCH0, [TOP+T_CNT]		!top->count = 1
	lduh	[FROM_P], SCRATCH0
	sth	TOINDEX, [FROM_P]		!*from_p = toindex
	b	done
	sth	SCRATCH0, [TOP+TOS_LINK]		!top->link = *from_p


!  Check the next arc on the chain

next:					
	sll	SCRATCH0, 2, TOP
	sll	TOP, 1, SCRATCH0
	add	TOP, SCRATCH0, TOP
	add	TOS_P, TOP, TOP			!top = &tos[top->link]
	ld	[TOP+T_SELF], SCRATCH0
	cmp	SCRATCH0, SELFPC		!is top->selfpc = selfpc?
	bne,a	chainloop
	lduh	[TOP+TOS_LINK], SCRATCH0	!delay slot; top->link


!  We're home.  Increment the count and move it to the head of the chain

	ld	[TOP+T_CNT], SCRATCH3
	lduh	[TOP+TOS_LINK], SCRATCH0
	inc	SCRATCH3
	st	SCRATCH3, [TOP+T_CNT]		!top->count++
	lduh	[PREVTOP+TOS_LINK], SCRATCH3	!temp1 = prevtop->link
	sth	SCRATCH0, [PREVTOP+TOS_LINK]	!prevtop->link = top->link
	lduh	[FROM_P], SCRATCH0		!temp2 = *from_p
	sth	SCRATCH3, [FROM_P]		!*from_p = temp1
	sth	SCRATCH0, [TOP+TOS_LINK]		!top->link = temp2
done:
	stb	%g0, [PROFILE_STRUCT + PROF_LOCK]	! clear profiling lock
	retl
	nop
out:
	retl
	nop
overflow:
	save	%sp, -SA(MINFRAME), %sp
	sethi	%hi(OVERMSG), %o0
	call	printf, 1			!printf(OVERMSG)
	or	%o0, %lo(OVERMSG), %o0
	ret
	restore
	.section	".data"			

#ifdef GPROF
	.global kernel_profiling
kernel_profiling:
	.word	1
#endif

reg_save:
	.word	0
OVERMSG:
	.ascii	"mcount: tos overflow\n\0"

#endif /* lint */
