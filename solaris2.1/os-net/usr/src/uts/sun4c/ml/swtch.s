/*
 *	Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)swtch.s	1.21	92/07/14 SMI"

/*
 * Process switching routines.
 */

#include <sys/param.h>
#include <sys/asm_linkage.h>
#include <sys/mmu.h>
#include <sys/psw.h>
#include <sys/reg.h>
#include <sys/pcb.h>
#include <sys/machthread.h>
#include <sys/vtrace.h>

#if !defined(lint)
#include "assym.s"
#else	/* lint */
#include <sys/thread.h>
#endif	/* lint */

/*
 * resume(t, lock_held)
 *	kthread_id_t t;
 *	int	lock_held;	(non-zero if new thread lock already held)
 *
 * a thread can only run on one processor at a time. there
 * exists a window on MPs where the current thread on one
 * processor is capable of being dispatched by another processor.
 * some overlap between outgoing and incoming threads can happen
 * when they are the same thread. in this case where the threads
 * are the same, resume() on one processor will spin on the incoming
 * thread until resume() on the other processor has finished with
 * the outgoing thread.
 *
 * The MMU context changes when the resuming thread resides in a different
 * process.  Kernel threads are known by resume to reside in process 0.
 * The MMU context, therefore, only changes when resuming a thread in
 * a process different from curproc.
 *
 * XXX - can kernel threads be allowed to run in any context?  If so, it
 * possible to avoid some context switching.
 *
 * The lock_held flag indicates that the thread being resumed was not
 * passivated by resume (e.g. was interrupted).  This means that the
 * resume lock is already held and that a restore context is not needed.
 * Also, the MMU context is not changed on the resume if lock_held is set.
 */

#if defined(lint)

/* ARGSUSED */
void
resume(kthread_id_t t, int lock_held)
{}

#else	/* lint */

#ifdef	TRACE

TR_resume_end:
	.asciz "resume_end";
	.align 4;
TR_swtch_end:
	.asciz "swtch_end";
	.align 4;

#endif

	ENTRY(resume)

	save	%sp, -SA(MINFRAME), %sp		! save ins and locals

	call	flush_windows			! flushes all but this window
	ld	[THREAD_REG + T_CPU], %l2	! delay slot, get CPU pointer

	tst	%i1				! test lock_set
	bnz,a	7f				! resuming interrupt thread
	st	%fp, [THREAD_REG + T_SP]	! delay - save sp

	ld	[THREAD_REG + T_CTX], %g5	! should current thread savectx?
	tst	%g5
	bz	1f			! skip call when zero
	ld	[%i0 + T_PROCP], %l4	! delay slot - get proc pointer
	call	savectx
	mov	THREAD_REG, %o0		! delay slot - arg = thread pointer
1:
	!
	! Setup context for new thread.
	! If we are in a temporary context state,
	! in which case, we preempted the hat layer
	!	use t_mmuctx
	! else
	!	use as->a_hat->hat_ctx, if it exists
	!
	ld	[%i0 + T_MMUCTX], %g4
	set	CONTEXT_REG, %l0
	tst	%g4			! are we in a temporary context?
	bnz,a	5f			! 	we preempted the hat layer
	stba	%g4, [%l0]ASI_CTL	! setup new context, the temporary one

	ld	[THREAD_REG + T_PROCP], %l3
	cmp 	%l4, %l3		! resuming the same process?
	be	5f			! yes.
	nop

	!
	! Update LRU ctx clock, and setup address space context,
	! if it exists. Otherwise we leave the thread in the kernel's
	! context which will cause it to fault if it ever gets back
	! to userland.
	!
	ld	[%l4 + P_AS], %g5	! check p->p_as
	tst	%g5
	bz	5f			! if zero, skip ahead
	stba	%g0, [%l0]ASI_CTL	! setup kernel context
					! we may set it to the as context
					! later below, if one exists
	ld	[%g5 + A_HAT], %g5	! check (p->p_as->a_hat)
	tst	%g5
	bz	5f			! if zero, skip ahead
	nop
	ld	[%g5 + HAT_CTX], %g5	! check (p->p_as->a_hat->hat_ctx)
	tst	%g5
	bz	5f			! if zero, skip ahead

	sethi	%hi(ctx_time), %o0	! delay slot
	ldub	[%g5 + C_NUM], %o1	! get context number
	lduh	[%o0 + %lo(ctx_time)], %o2 ! get context LRU clock
	stb	%g0, [%g5 + C_CLEAN]	! zero the context's clean byte
	stba	%o1, [%l0]ASI_CTL	! setup new context
	add	%o2, 1, %o3		! ++ctx_time
	sth	%o2, [%g5 + C_TIME]	! Set context clock to LRU clock
	sth	%o3, [%o0 + %lo(ctx_time)]

5:
	!
	! Check if calling thread is a zombie
	!
	ld	[THREAD_REG + T_STATE], %o0
	cmp	%o0, TS_ZOMB
	bne,a	7f
	st	%fp, [THREAD_REG + T_SP]	! delay slot - save sp

	!
	! Temporarily switch to idle thread's stack
	!
	ld	[%l2 + CPU_IDLE_THREAD], %o0	! idle thread pointer
	ld	[%o0 + T_SP], %o1		! get idle thread's %fp
	sub	%o1, SA(MINFRAME), %sp		! get room for ins and locals
	clr	%fp

	!
	! Set the idle thread as the current thread
	!
	mov	THREAD_REG, %i3			! save %g7 (current thread)
	mov	%o0, THREAD_REG			! set %g7 to idle
	st	%o0, [%l2 + CPU_THREAD]		! set CPU's thread to idle

	!
	! Put the zombie on death-row if it is a detached thread, otherwise,
	! it was put onto a per process zombie list by lwp_exit().
	! 	
	call	reapq_add
	mov	%i3, %o0

	ba	9f
	ldstub	[%i0 + T_LOCK], %o0	! delay - lock new thread's t_lock

	st	%fp, [THREAD_REG + T_SP]	! save sp
7:
	st	%i7, [THREAD_REG + T_PC]	! save return address

	!
	! Temporarily switch to idle thread's stack
	!
	ld	[%l2 + CPU_IDLE_THREAD], %o0	! idle thread pointer
	ld	[%o0 + T_SP], %o1		! get idle thread's %fp
	sub	%o1, SA(MINFRAME), %sp		! get room for ins and locals
	clr	%fp

	!
	! Set the idle thread as the current thread
	!
	mov	THREAD_REG, %i3			! save %g7 (current thread)
	mov	%o0, THREAD_REG			! set %g7 to idle
	st	%o0, [%l2 + CPU_THREAD]		! set CPU's thread to idle

	!
	! unlock curthread's mutex so that it can be
	! dispatched by another processor.
	!
	stb	%g0, [%i3 + T_LOCK]
	!
	! check if thread has been skipped by disp().
	! if so, redo cpu selection for this thread.
	!
	ldub	[%i3 + T_DISPSKIP], %o0
	tst	%o0
	bz,a	9f			! not skipped
	ldstub	[%i0 + T_LOCK], %o0	! delay
	call	sched_lock
	nop
	mov	%o0, %l1
	call	cpu_rechoose		! redo cpu selection
	mov	%i3, %o0
	call	sched_unlock
	mov	%l1, %o0
	!
	! spin until dispatched thread's mutex has
	! been unlocked. this mutex is unlocked when
	! it becomes safe for the thread to run.
	!
	ldstub	[%i0 + T_LOCK], %o0	! lock new thread's t_lock
9:
	tst	%o0
	bz	2f			! lock succeeded
	ld	[%i0 + T_PC], %i7	! restore resuming thread's pc
	tst	%i1			! test lock_held flag argument
	bnz	2f			! lock held already
	nop
	!
	! spin with regular load to avoid cache-thrashing.
	!
	ldub	[%i0 + T_LOCK], %o0
1:
	tst	%o0
	bz,a	9b			! was unlocked, try to lock it again
	ldstub	[%i0 + T_LOCK], %o0	! delay - lock curthread's mutex
	b	1b			! spin until it is unlocked
	ldub	[%i0 + T_LOCK], %o0	! delay - reload mutex

	!
	! Fix CPU structure to indicate new running thread.
	! Set pointer in new thread to the CPU structure.
	!
2:
	st	%l2, [%i0 + T_CPU]	! set new thread's CPU pointer
	st	%i0, [%l2 + CPU_THREAD]	! set CPU's thread pointer
	mov	%i0, THREAD_REG		! update global thread register
	ld	[%i0 + T_LWP], %o1	! get associated lwp (if any)
	st	%o1, [%l2 + CPU_LWP]	! delay - set CPU's lwp ptr
	!
	! Switch to new thread's stack
	!
	ld	[%i0 + T_SP], %o0	! restore resuming thread's sp
	sub	%o0, SA(MINFRAME), %sp	! in case of intr or trap before restore
	mov	%o0, %fp
	!
	! Restore resuming thread's context
	!
	tst	%i1			! skip restore and splx if lock_held set
	bnz	9f
	ld	[%i0 + T_CTX], %g5 	! should resumed thread restorectx?
	tst	%g5
	bz	8f			! skip restorectx() when zero
	nop
	call	restorectx		! thread can not sleep on temp stack
	mov	THREAD_REG, %o0		! delay slot - arg = thread pointer
8:
	!
	! Set priority as low as possible, blocking all interrupt threads
	! that may be active.
	!
	mov	%psr, %o0
	andn	%o0, PSR_PIL, %o0
	ld	[%l2 + CPU_BASE_SPL], %o1
	or	%o0, %o1, %o0
	mov	%o0, %psr
	nop; nop			! psr delay
9:
#ifdef TRACE
	sethi	%hi(tracing_state), %o0
	ld	[%o0 + %lo(tracing_state)], %o0
	cmp	%o0, VTR_STATE_PERPROC
	bne	1f
	nop
	call	trace_check_process
	nop
1:
#endif	/* TRACE */
	TRACE_ASM_0 (%o1, TR_FAC_DISP, TR_RESUME_END, TR_resume_end)
	TRACE_ASM_0 (%o1, TR_FAC_DISP, TR_SWTCH_END, TR_swtch_end)
	ret				! resume curthread
	restore
	SET_SIZE(resume)

#endif	/* lint */

/*
 * thread_start()
 *
 * the current register window was crafted by thread_run() to contain
 * an address of a procedure (in register %i7), and its args in registers
 * %i0 through %i5. a stack trace of this thread will show the procedure
 * that thread_start() invoked at the bottom of the stack. an exit routine
 * is stored in %l0 and called when started thread returns from its called
 * procedure.
 */

#if defined(lint)

void
thread_start(void)
{}

#else	/* lint */

	ENTRY(thread_start)
	mov	%i0, %o0
	jmpl 	%i7, %o7	! call thread_run()'s start() procedure.
	mov	%i1, %o1

	call	thread_exit	! destroy thread if it returns.
	nop
	unimp 0
	SET_SIZE(thread_start)

#endif	/* lint */
