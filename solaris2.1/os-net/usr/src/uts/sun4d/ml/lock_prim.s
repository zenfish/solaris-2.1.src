/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)lock_prim.s	1.16	92/09/03 SMI"

#if defined(lint)
#include <sys/types.h>
#else	/* lint */
#include "assym.s"
#endif	/* lint */

#include <sys/t_lock.h>
#include <sys/mutex.h>
#include <sys/reg.h>
#include <sys/asm_linkage.h>
#include <sys/psw.h>
#include <sys/machlock.h>
#include <sys/machthread.h>

/*
 * lock_try(lp)
 *	- returns non-zero on success.
 *	- doesn't block interrupts so don't use this to spin on a lock.
 */

#if defined(lint)

/* ARGSUSED */
int
lock_try(lock_t *lp)
{ return (0); }

#else	/* lint */

	ENTRY(lock_try)
	ldstub	[%o0], %o1		! try to set lock, get value in %o1
	retl
	xor	%o1, 0xff, %o0		! delay - return non-zero if success
	SET_SIZE(lock_try)

#endif	/* lint */

/*
 * lock_clear(lp)
 *	- unlock lock without changing interrupt priority level.
 */

#if defined(lint)

/* ARGSUSED */
void
lock_clear(lock_t *lp)
{}

#else	/* lint */

	ENTRY(lock_clear)
	retl
	clrb	[%o0]
	SET_SIZE(lock_clear)

#endif	/* lint */



/*
 * sched_lock() - sets scheduler spinlock and returns old spl value.
 * XXX - this assumes that CPU_BASE_SPL is never more than LOCK_LEVEL.
 */
#if defined(lint)

/* ARGSUSED */
int
sched_lock()
{ return (0); }

#else /* lint */

	ENTRY(sched_lock)
	mov	LOCK_LEVEL << PSR_PIL_BIT, %o1
	mov	%psr, %o2
	andn	%o2, PSR_PIL, %o4
	or	%o4, (LOCK_LEVEL << PSR_PIL_BIT), %o4
	mov	%o4, %psr		! block interrupt threads
	set	schedlock, %o0		! 2 psr delays
	add	%o0, M_SPINLOCK, %o0	! psr delay - offset for .lock_set_spin
	ldstub	[%o0], %o3		! try to set lock
	tst	%o3			! test old lock value
	bnz	.lock_set_spin		! lock was already held - go spin
	sethi	%hi(panicstr), %o3	! delay - setup for test of panicstr
#ifdef DEBUG
	set	sli, %o1		! save debug info
	st	%o7, [%o1 + (sli_pc - sli)]
	st	%sp, [%o1 + (sli_sp - sli)]
	st	THREAD_REG, [%o1 + (sli_owner - sli)]
#if	defined(DEBUG) && defined(DO_NOT_SHIP)
	save	%sp, -SA(MINFRAME), %sp ! get new window
	call	caller2
	nop
	st	%o0, [%i1 + (sli_caller - sli)]
	call	vrfy_sched_lock_fast
	nop
	restore
#endif /* DEBUG && DO_NOT_SHIP */
#endif /* DEBUG */
	retl
	mov	%o2, %o0		! delay - return old %psr
	SET_SIZE(sched_lock)

#ifdef DEBUG
	.seg	".data"
	.align	4
	.global sli_pc, sli_sp, sli_owner, sli_caller
sli:					! sched lock info
sli_pc:		.word	0
sli_sp:		.word	0
sli_owner:	.word	0
sli_caller:	.word	0

	.seg	".text"
#endif /* DEBUG */
#endif /* lint */

/*
 * sched_unlock(s) - clears scheduler spinlock and restores old spl value.
 */
#if defined(lint)

/* ARGSUSED */
void
sched_unlock(int x)
{}

#else /* lint */

	ENTRY(sched_unlock)
#if	defined(DEBUG) && defined(DO_NOT_SHIP)
	save	%sp, -SA(MINFRAME), %sp	! get new window
	call	vrfy_sched_unlock
	nop
	restore				! delay - get back to callers window
#endif	/* DEBUG && DO_NOT_SHIP */
	ld	[THREAD_REG + T_CPU], %o3	! get CPU pointer
	ldub	[%o3 + CPU_KPRUNRUN], %o3	! get CPU->cpu_kprunrun
	tst	%o3
	sethi	%hi(schedlock + M_SPINLOCK), %o1
	bnz	1f			! preemption needed
	clrb	[%o1 + %lo(schedlock + M_SPINLOCK)]	! delay - clear lock
	b	splx			! let splx reset priority and return
	nop				! delay
	
	!
	! Attempt to preempt
	!
1:
	save	%sp, -SA(MINFRAME), %sp
	call	splx
	mov	%i0, %o0		! delay - pass old spl arg

	call	kpreempt
	mov	0, %o0			! indicate synchronous call
	ret
	restore

	SET_SIZE(sched_unlock)
#endif /* lint */

/*
 * lock_set_spl(lp, pl)
 * 	Returns old pl.
 */

#if defined(lint)

/* ARGSUSED */
int
lock_set_spl(lock_t *lp, int pl)
{ return (0); }

#else	/* lint */

	ENTRY(lock_set_spl)
1:
	mov	%psr, %o2
	and	%o2, PSR_PIL, %o3	! mask current PIL
	and	%o1, PSR_PIL, %o1	! mask proposed new value for PIL
	cmp	%o3, %o1		! if cur pri < new pri, set new pri
	bg,a	2f			! current pil higher than new value
	mov	%o3, %o1

2:
	cmp	%o1, (LOCK_LEVEL << PSR_PIL_BIT)
	bge	3f			! skip base spl test if above lock level
	andn	%o2, PSR_PIL, %o3	! delay - mask out old interrupt level

	or	%o3, (LOCK_LEVEL << PSR_PIL_BIT), %o5
	mov	%o5, %psr		! block interrupt threads
	nop; nop; nop
	ld	[THREAD_REG + T_CPU], %o4
	ld	[%o4 + CPU_BASE_SPL], %o4
	cmp	%o4, %o1		! compare base pil to new pil
	bg,a	3f			! branch and do move if base is greater
	mov	%o4, %o1		! delay - use base pil

3:
	or	%o3, %o1, %o3
	mov	%o3, %psr		! disable (some) interrupts
	nop; nop; nop			! psr delay

	ldstub	[%o0], %o3		! try to set lock, get value in %o3
	tst	%o3
	bnz,a	.lock_set_spin		! lock already held - go spin
	sethi	%hi(panicstr), %o3	! delay - setup for test of panicstr

#if	defined(DEBUG) && defined(DO_NOT_SHIP)
	save	%sp, -SA(MINFRAME), %sp	! get new window
	call	vrfy_sched_lock_slow
	mov	%i0, %o0
	restore				! delay - get back to callers window
#endif	/* DEBUG && DO_NOT_SHIP */
4:
	retl				! return
	mov	%o2, %o0		! delay - return old %psr (lock_set_spl)

	!
	! Spin on lock without using an atomic operation to prevent the caches
	! from unnecessarily moving ownership of the line around.
	! also drop the spl during the spin.
	!
.lock_set_spin:
	ld	[%o3 + %lo(panicstr)], %o3  ! here with %hi(panicstr) in %o3
	tst 	%o3
	bnz	4b
	nop

	save	%sp, -SA(MINFRAME), %sp	! get new window
	call	splx			! drop spl
	mov	%i2, %o0

	ldub	[%i0], %o3
6:
	tst	%o3
	bz,a	1b			! lock appears to be free, try again
	restore				! delay - get back to callers window

#if	defined(DEBUG) && defined(DO_NOT_SHIP)
	call	vrfy_sched_trylock
	mov	%i0, %o0
#endif	/* DEBUG && DO_NOT_SHIP */

	!
	! Debug - see if there is only one CPU.  This should never happen.
	!
	sethi	%hi(ncpus), %o3
	ld	[%o3 + %lo(ncpus)], %o3
	cmp	%o3, 1
	bne	6b
	ldub	[%i0], %o3		! delay - reload

	set	.lock_panic_msg, %o0
	call	panic
	nop
	SET_SIZE(lock_set_spl)

.lock_panic_msg:
	.asciz	"lock_set: lock held and only one CPU"
	.align	4

#endif	/* lint */

/*
 * void
 * lock_set(lp)
 */

#if defined(lint)

/* ARGSUSED */
void
lock_set(lock_t *lp)
{}

#else	/* lint */

	ENTRY(lock_set)
	ldstub	[%o0], %o1		! try to set lock, get value in %o1
1:
	tst	%o1
	bnz	3f			! lock already held - go spin
	nop
2:
	retl				! return
	mov	%o2, %o0		! delay - return old %psr (lock_set_spl)
	!
	! Spin on lock without using an atomic operation to prevent the caches
	! from unnecessarily moving ownership of the line around.
	!
3:
	ldub	[%o0], %o1
4:
	tst	%o1
	bz,a	1b			! lock appears to be free, try again
	ldstub	[%o0], %o1		! delay slot - try to set lock

	sethi	%hi(panicstr) , %o3
	ld	[%o3 + %lo(panicstr)], %o3
	tst 	%o3
	bnz	2b			! after panic, feign success
	sethi	%hi(ncpus), %o3		! delay slot
	!
	! Debug - see if there is only one CPU.  This should never happen.
	!
	ld	[%o3 + %lo(ncpus)], %o3
	cmp	%o3, 1
	bne	4b
	ldub	[%o0], %o1		! delay - reload

	set	.lock_panic_msg, %o0
	call	panic
	nop
	SET_SIZE(lock_set)

#endif	/* lint */

/*
 * lock_clear_splx(lp, s)
 */

#if defined(lint)

/* ARGSUSED */
void
lock_clear_splx(lock_t *lp, int s)
{}

#else	/* lint */

	.global	splx

	ENTRY(lock_clear_splx)
	clrb	[%o0]			! clear lock
	b	splx			! let the real splx() do the rest
	mov	%o1, %o0		! delay - set arg for splx
	SET_SIZE(lock_clear_splx)

#endif	/* lint */


/*
 * mutex_enter() and mutex_exit().
 * 
 * These routines do the simple case of mutex_enter when the lock is not
 * held, and mutex_exit when no thread is waiting for the lock.
 * If anything complicated is going on, the C version (mutex_adaptive_enter) 
 * is called.
 *
 * These routines do not do lock tracing.  If that is needed,
 * a separate mutex type could be used.
 *
 * This code is relying on %g6 (FLAG_REG) being non-zero for the rest of
 * the kernel.  In case of preemption before we set the owner, an interrupt
 * handler will notice that %g6 is zero and set the owner into the mutex at %o0.
 * This allows priority inheritance code to be sure that the owner field
 * will be valid in a short time if the lock is seen to be set.
 *
 * If you don't think this is tricky, look closer.
 *
 * Also see comments in sparc/sys/mutex.h.
 */
#if defined (lint)

/* ARGSUSED */
void
mutex_enter(kmutex_t *lp)
{}

#else
	.seg	".text"

	ENTRY(mutex_enter)

	! Mark thread non-swappable while lock is held.
	! XXX - the dontswap stuff should come out eventually (with work).

	lduh	[THREAD_REG + T_DONTSWAP], %o4
	add	%o4, 1, %o5
	sth	%o5, [THREAD_REG + T_DONTSWAP]	! make thread non-swappable
	mov	FLAG_REG, %o3			! save flag register (%g6)
	/*
	 * Try to get the lock.  This will fail if the lock is not the
	 * default type or is already held.
	 */
	ldstub	[%o0 + M_LOCK], FLAG_REG	! try lock
	tst	FLAG_REG	
	bnz	1f				! locked or wrong type
	sll	THREAD_REG, MUTEX_PTR_SHIFT, %o1 ! get out of low order byte
	or	%o1, 0xff, %o1			! OR in lock setting
	st	%o1, [%o0 + M_OWNER]		! set lock owner field
	retl					! return
	mov	%o3, FLAG_REG			! delay - restore flag reg

1:
	sth	%o4, [THREAD_REG + T_DONTSWAP]	! restore t_dontswap
	b	mutex_adaptive_enter		! locked or wrong type
	mov	%o3, FLAG_REG			! delay - restore flag reg
	SET_SIZE(mutex_enter)

#endif /* lint */

/*
 * Similar to mutex_enter() above, but here we return zero if the lock
 * cannot be acquired, and nonzero on success.  Same tricks here.
 * This is only in assembler because of the tricks.
 */
#if defined (lint)

/* ARGSUSED */
int
mutex_adaptive_tryenter(kmutex_t *lp)
{ return (0); }

#else
	.seg	".text"

	ENTRY(mutex_adaptive_tryenter)

	! Mark thread non-swappable while lock is held.
	! XXX - the dontswap stuff should come out eventually (with work).

	lduh	[THREAD_REG + T_DONTSWAP], %o4
	add	%o4, 1, %o5
	sth	%o5, [THREAD_REG + T_DONTSWAP]	! make thread non-swappable
	mov	FLAG_REG, %o3			! save flag register (%g6)
	/*
	 * Try to get the lock.  This will fail if the lock is not the
	 * default type or is already held.  We are only called for the
	 * adaptive type, so return failure if we cannot get the lock.
	 */
	ldstub	[%o0 + M_LOCK], FLAG_REG	! try lock
	tst	FLAG_REG	
	bnz	1f				! locked or wrong type
	sll	THREAD_REG, MUTEX_PTR_SHIFT, %o1 ! get out of low order byte
	or	%o1, 0xff, %o1			! OR in lock setting
	st	%o1, [%o0 + M_OWNER]		! set lock owner field
	retl					! return
	mov	%o3, FLAG_REG			! delay - restore flag reg
1:
	sth	%o4, [THREAD_REG + T_DONTSWAP]	! restore t_dontswap
	mov	%o3, FLAG_REG			! restore flag reg
	retl
	clr	%o0	! delay - return value - must be after FLAG_REG set
	SET_SIZE(mutex_adaptive_tryenter)

#endif /* lint */


#if defined(lint)

/* ARGSUSED */
void
mutex_exit(kmutex_t *lp)
{}

#else
	ENTRY(mutex_exit)
	/*
	 * We must be sure this is an adaptive mutex (or call the right
	 * function to handle it), but we also want to be sure the current
	 * thread really owns the mutex.  We assume the mutex is adaptive,
	 * and if the owner isn't right, go to C and let it do the
	 * type check.  If it is adaptive and not owned, the C code will panic.
	 */
	ld	[%o0 + M_OWNER], %o2		! load owner/lock field
	sll	THREAD_REG, MUTEX_PTR_SHIFT, %o1 ! move out of low-order byte
	or	%o1, 0xff, %o1			! OR in lock setting
	cmp	%o1, %o2			! is this the owner?
	bne	mutex_vector_exit		! wrong type or wrong owner
	lduh	[THREAD_REG + T_DONTSWAP], %o4	! delay - load t_dontswap
	clr	[%o0 + M_OWNER]			! clear owner AND lock
#ifdef MP
	!
	! For multiprocessors, do an atomic operation to be sure the lock
	! clear is seen before anyone we check the wait bit.
	! The thread lock (curthread->t_lock) is a convenient byte to use,
	! since it shouldn't be contended for and is already held.
	!
	ldstub	[THREAD_REG + T_LOCK], %g0
#endif /* MP */
	lduh	[%o0 + M_WAITERS], %o1		! check for waiting threads
	tst	%o1
	bnz	mutex_adaptive_release		! lock wanted - do wakeup
	dec	%o4				! delay - decrement t_dontswap
	retl					! return 
	sth	%o4, [THREAD_REG + T_DONTSWAP]	! delay - store new dontswap
	SET_SIZE(mutex_exit)
#endif /* lint */

#if defined(lint)

/* ARGSUSED */
void
mutex_exit_locked(kmutex_t *lp)
{}

#else
	ENTRY(mutex_exit_locked)
	/*
	 * We must be sure this is an adaptive mutex (or call the right
	 * function to handle it), but we also want to be sure the current
	 * thread really owns the mutex.  We assume the mutex is adaptive,
	 * and if the owner isn't right, go to C and let it do the
	 * type check.  If it is adaptive and not owned, the C code will panic.
	 */
	ld	[%o0 + M_OWNER], %o2		! load owner/lock field
	sll	THREAD_REG, MUTEX_PTR_SHIFT, %o1 ! move out of low-order byte
	or	%o1, 0xff, %o1			! OR in lock setting
	cmp	%o1, %o2			! is this the owner?
	bne	mutex_vector_exit_locked	! wrong type or wrong owner
	lduh	[THREAD_REG + T_DONTSWAP], %o4	! delay - load t_dontswap
	clr	[%o0 + M_OWNER]			! clear owner AND lock
#ifdef MP
	!
	! For multiprocessors, do an atomic operation to be sure the lock
	! clear is seen before anyone we check the wait bit.
	! The thread lock (curthread->t_lock) is a convenient byte to use,
	! since it shouldn't be contended for and is already held.
	!
	ldstub	[THREAD_REG + T_LOCK], %g0
#endif /* MP */
	lduh	[%o0 + M_WAITERS], %o1		! check for waiting threads
	tst	%o1
	bnz	mutex_adaptive_release_locked	! lock wanted - do wakeup
	dec	%o4				! delay - decrement t_dontswap
	retl					! return 
	sth	%o4, [THREAD_REG + T_DONTSWAP]	! delay - store new dontswap
	SET_SIZE(mutex_exit_locked)
#endif /* lint */

/*
 * asm_mutex_spin_enter(mutex_t *)
 *
 * For use by assembly interrupt handler only.
 * Does not change spl, since the interrupt handler is assumed to be
 * running at high level already.
 * Traps may be off, so cannot panic.
 * Does not keep statistics on the lock.
 *
 * Entry:	%l6 - points to mutex
 * 		%l7 - address of call (returns to %l7+8)
 * Uses:	%l6, %l5
 */
#ifndef lint
	ENTRY(asm_mutex_spin_enter)
	ldstub	[%l6 + M_SPINLOCK], %l5	! try to set lock, get value in %l5
1:
	tst	%l5
	bnz	3f			! lock already held - go spin
	nop
2:	
	jmp	%l7 + 8			! return
	nop
	!
	! Spin on lock without using an atomic operation to prevent the caches
	! from unnecessarily moving ownership of the line around.
	!
3:
	ldub	[%l6 + M_SPINLOCK], %l5
4:
	tst	%l5
	bz,a	1b			! lock appears to be free, try again
	ldstub	[%l6 + M_SPINLOCK], %l5	! delay slot - try to set lock

	sethi	%hi(panicstr) , %l5
	ld	[%l5 + %lo(panicstr)], %l5
	tst 	%l5
	bnz	2b			! after panic, feign success
	nop
	b	4b
	ldub	[%l6 + M_SPINLOCK], %l5	! delay - reload lock
	SET_SIZE(asm_mutex_spin_enter)
#endif /* lint */

/*
 * asm_mutex_spin_exit(mutex_t *)
 *
 * For use by assembly interrupt handler only.
 * Does not change spl, since the interrupt handler is assumed to be
 * running at high level already.
 *
 * Entry:	%l6 - points to mutex
 * 		%l7 - address of call (returns to %l7+8)
 * Uses:	none
 */
#ifndef lint
	ENTRY(asm_mutex_spin_exit)
	jmp	%l7 + 8			! return
	clrb	[%l6 + M_SPINLOCK]	! delay - clear lock
	SET_SIZE(asm_mutex_spin_exit)
#endif /* lint */

/*
 * mem_sync()
 *	Make sure all write operations on this CPU can be seen
 *	by all other CPU's upon return.
 *	Use curthread->t_lock as dummy addr, Avoid bouncing lines
 *	around the cache.
 */

#if defined(lint)

/*ARGSUSED*/
void
mem_sync(void)
{}

#else	/* lint */

	ENTRY(mem_sync)
	retl
	ldstub  [%g7 + T_LOCK], %g0     ! set thread->t_lock
	SET_SIZE(mem_sync)

#endif	/* lint */

/*
 * _get_pc()
 *
 * return the return address from a procedure call
 */

#if defined(lint)

greg_t
_get_pc(void)
{ return (0); }

#else	/* lint */

	ENTRY(_get_pc)
	retl
	mov %i7, %o0		! return address is in %i7
	SET_SIZE(_get_pc)

#endif	/* lint */

/*
 * _get_sp()
 *
 * get the current stack pointer.
 */

#if defined(lint)

greg_t
_get_sp(void)
{ return (0); }

#else	/* lint */

	ENTRY(_get_sp)
	retl
	mov %fp, %o0
	SET_SIZE(_get_sp)

#endif	/* lint */

/*
 * lock_mutex_flush()
 *
 * guarantee writes are flushed.
 */

#if defined(lint)

void
lock_mutex_flush(void)
{ return; }

#else	/* lint */

	ENTRY(lock_mutex_flush)
	retl
	ldstub	[THREAD_REG + T_LOCK], %g0 ! dummy atomic op to flush owner
	SET_SIZE(lock_mutex_flush)

#endif	/* lint */
