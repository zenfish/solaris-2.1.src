/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)swtch.s	1.27	92/09/03 SMI"

/*
 * Process switching routines.
 */

#if !defined(lint)
#include "assym.s"
#else	/* lint */
#include <sys/thread.h>
#endif	/* lint */

#include <sys/param.h>
#include <sys/asm_linkage.h>
#include <sys/mmu.h>
#include <sys/psw.h>
#include <sys/reg.h>
#include <sys/pcb.h>
#include <sys/machthread.h>
#include <sys/vtrace.h>

/* #define	NOT_SWTCH_S */
#ifdef	NOT_SWTCH_S
#if	defined(lint)
void
set_caller(greg_t)
{}

void
set_fp(greg_t)
{};

void
set_sp(greg_t)
{};
#endif	/* lint */
	ENTRY(set_caller)
	retl
	mov	%o0, %i7
	SET_SIZE(set_caller)

	ENTRY(set_fp)
	retl
	mov	%o0, %fp
	SET_SIZE(set_fp)

	ENTRY(set_sp)
	retl
	mov	%o0, %sp
	SET_SIZE(set_sp)
#else	/* NOT_SWTCH_S */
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
	ld	[THREAD_REG + T_CPU], %l2	! delay slot - get CPU pointer

	tst	%i1				! test lock_set 
	bnz,a	7f				! resuming interrupt thread
	st	%fp, [THREAD_REG + T_SP]	! delay slot - save sp

	ld	[THREAD_REG + T_CTX], %g5	! should current thread savectx?
	tst	%g5			
	bz	1f			! skip call when zero
	ld	[%i0 + T_PROCP], %l4	! delay slot - get proc pointer
	call	savectx
	mov	THREAD_REG, %o0		! delay slot - arg = thread pointer
1:
	ld	[THREAD_REG + T_PROCP], %l3
	cmp 	%l4, %l3		! resuming the same process?
	bne	2f			! no.
	ld	[%l4 + P_AS], %g5	! delay, check p->p_as

	ld	[THREAD_REG + T_STATE], %o0
	cmp	%o0, TS_ZOMB
	bne,a	7f			! o.k to stay in this context
	st	%fp, [THREAD_REG + T_SP]	! delay slot - save sp

	!
	! Check to see if we already have context. If so then set up the
	! context. Otherwise we leave the proc in the kernels context which
	! will cause it to fault if it ever gets back to userland.
	!
2:
	tst	%g5
	bz	4f			! if zero, skip ahead
	nop				! delay slot

	ld	[%g5 + A_HAT], %g5	! check (p->p_as->a_hat)
	tst	%g5
	bz	4f			! if zero, skip ahead
	nop

	ld	[%g5 + SRMMU_HAT], %g5	! check (a_hat->hat_data)
	tst	%g5
	bz	4f			! if zero, skip ahead
	nop

	ld	[%g5 + SRMMU_CTX], %g5	! check (a_hat->hat_data->srmmu_ctx)
	tst	%g5
	bz	4f			! if zero, skip ahead
	nop

	!
	! Switch to different address space.
	!
	call	mmu_setctxreg
	ld	[%g5 + C_NUM], %o0      ! get context number
	ba,a	5f
	nop

4:
	!
	! Don't have a context, so use the kernel ctx
	!
	call	mmu_setctxreg		! setup kernel context (0)
	mov	%g0, %o0

	!
	! Check if calling thread is a zombie
	!
5:
	ld	[THREAD_REG + T_STATE], %o0
	cmp	%o0, TS_ZOMB
	bne,a	7f
	st	%fp, [THREAD_REG + T_SP]	! delay slot - save sp

	!
	! Temporarily switch to the idle thread's stack so that
	! the zombie thread's stack can be reclaimed by the reaper.
	!
	ld	[%l2 + CPU_IDLE_THREAD], %o0	! idle thread pointer
	ld	[%o0 + T_SP], %o1		! get onto idle thread stack
	sub	%o1, SA(MINFRAME), %sp		! save room for ins and locals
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
	ld	[%o0 + T_SP], %o1		! get onto idle thread stack
	sub	%o1, SA(MINFRAME), %sp		! save room for ins and locals
	clr	%fp

	!
	! Set the idle thread as the current thread
	!
	mov	THREAD_REG, %i3			! save %g7 (current thread)
	mov	%o0, THREAD_REG			! set %g7 to idle
	st	%o0, [%l2 + CPU_THREAD]		! set CPU's thread to idle

	!
	! Clear and unlock curthread's mutex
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
	ldstub	[%i0 + T_LOCK], %o0	! lock curthread's t_lock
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
#ifdef	MP
	!
	! XXX - Update the field srmmu_cpusran which indicates which CPUs
	! have run in this as.  Needed for TLB/VAC consistency
	! maint.  Also useful for deciding which CPU to run a 
	! thread on (it is best to run a thread on a CPU that
	! already has data in its caches)
	!
	! NOTE:  This code attempts to set srmmu_cpusran without
	! getting a lock.  It takes attempts to take into account
	! contention problems, but it needs to be analyzed
	! further.
	!
	tst	%i1			! interrupt thread can only run on this
	bnz	3f			! this cpu so skip the following code.
	mov	%g0, %l5
	ldub	[%l2 + CPU_ID], %l5
	mov	1, %l6
	sll	%l6, %l5, %l6		! %l6 has bit set for this CPU.
	ld	[%l4 + P_AS], %l5
	tst	%l5
	bz	3f
	nop
	ld	[%l5 + SRMMU_HAT], %l5
	tst	%l5
	bz	3f
	add	%l5, SRMMU_CPUSRAN, %l5
	ld	[%l5], %g5		! previous bits set
	or	%g5, %l6, %g5		! or in this CPU.
1:
	mov	%g5, %l6		! save %g5 in %l6
	swap	[%l5], %g5		! update bits
					! previous value in %g5
	and	%g5, %l6, %g5
	cmp	%g5, %l6		! see if any other CPU got in.
	bne	1b
	nop
3:
#endif	/* MP */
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
#endif	/* NOT_SWTCH_S */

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
