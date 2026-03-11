/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)asm_putnext.s	1.1	91/12/19 SMI"

/*
 * This is the SPARC assembly version of uts/common/os/putnext.c.
 * The code is very closely aligned with the C version but uses the
 * following tricks:
 *	- It does a manual save and restore of the syncq pointer and
 *	  the return address (%i7) into sq_save except for SQ_HOT syncqs.
 *	- It accesses sq_count and sq_flags in one load/store assuming 
 *	  that sq_flags is the low-order 16 bytes on the word.
 *	- Moving out the uncommon code sections to improve the I cache
 *	  performance.
 */

#if defined(lint)
#include <sys/types.h>
#else	/* lint */
#include "assym.s"
#endif	/* lint */

#include <sys/mutex.h>
#include <sys/t_lock.h>
#include <sys/reg.h>
#include <sys/asm_linkage.h>
#include <sys/psw.h>
#include <sys/machlock.h>
#include <sys/machthread.h>

#ifdef TRACE
#ifndef lint
	.global	TR_put_start;
TR_put_start:
	.asciz	"put:(%X, %X)";
	.global	TR_putnext_start;
TR_putnext_start:
	.asciz	"putnext_start:(%X, %X)";
	.global	TR_putnext_end;
TR_putnext_end:
	.asciz	"putnext_end:(%X, %X) done";
	.align	4
#endif
#endif

! Need defines for
!	SD_LOCK
!	Q_FLAG Q_NEXT Q_STREAM Q_SYNCQ Q_QINFO
!	QI_PUTP
!	SQ_LOCK SQ_CHECK SQ_WAIT SQ_SAVE

/*
 * Assumes that sq_flags and sq_count can be read as long with sq_count 
 * being the high-order part.
 */
#define	SQ_COUNTSHIFT	16
#define	SQ_CHECK	SQ_COUNT

/* #define ALWAYS_ROTATE /* */

! Performance:
!	mutex_enter: 12 instr, 2 ld/use stalls (as of this writing)
!	mutex_exit: 13 instr, 1 ld/use stalls (as of this writing)
!	putnext uses 3 mutex_enter/exit pairs; put only uses 2.
!	putnext not hot/unsafe: 46+3*25 instr, 0+3*3 ld/use stalls
!		6 loads, 2 stores, 2 ldd, 2 std
!	putnext hot: -6 (+window overflow)
!	put: putnext -(10) instr
!
! Registers:
!	%i0: qp, return value
! 	%i1: mp
! 	%i2: stp
! 	%i3: sq_check
!	%i4: q_glag, q_qinfo, qi_putp
!	%i5: sq
!	%l0: temp (1 << SQ_COUNTSHIFT)

#if defined(lint)

/* ARGSUSED */
int
put(queue_t *qp, mblk_t *mp)
{ return (0); }

#else	/* lint */

! %i0 qp, return value
! %i1 mp
	ENTRY(put)
	save	%sp, -SA(MINFRAME), %sp
	TRACE_ASM_2(%o3, TR_FAC_STREAMS_FR, TR_PUT_START, 
		TR_put_start, %i0, %i1);
	ld	[%i0+Q_SYNCQ], %i5
	sethi	%hi(1<<SQ_COUNTSHIFT), %l0
	call	mutex_enter, 1
	add	%i5, SQ_LOCK, %o0		! delay
	ld	[%i5+SQ_CHECK], %i3
	ba	.PUT_ENTRY
	ld	[%i0+Q_QINFO], %i4		! delay
	SET_SIZE(put)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
putnext(queue_t *qp, mblk_t *mp)
{ return (0); }

#else	/* lint */

	ENTRY(putnext)
	save	%sp, -SA(MINFRAME), %sp
	TRACE_ASM_2(%o3, TR_FAC_STREAMS_FR, TR_PUTNEXT_START, 
		TR_putnext_start, %i0, %i1);
	ld	[%i0+Q_STREAM], %i2
	ld	[%i0+Q_FLAG], %i4
	call	mutex_enter, 1
	add	%i2, SD_LOCK, %o0		! delay
	btst	QUNSAFE, %i4
	be,a	.NOT_UNSAFE
	ld	[%i0+Q_NEXT], %i0		! delay

	ba,a	.FROM_UNSAFE

.NOT_UNSAFE:
	sethi	%hi(1<<SQ_COUNTSHIFT), %l0
	ld	[%i0+Q_SYNCQ], %i5
	ld	[%i0+Q_QINFO], %i4
	call	mutex_enter,1
	add	%i5, SQ_LOCK, %o0		! delay
	ld	[%i5+SQ_CHECK], %i3
	call	mutex_exit, 1
	add	%i2, SD_LOCK, %o0		! delay
.PUT_ENTRY:
	btst	(SQ_GOAWAY|SQ_HOT|SQ_UNSAFE), %i3	! sq_flags set?
	be	.INC_CHECK
	ld	[%i4+QI_PUTP], %i4		! delay

	ba,a	.FLAGS_IN

.INC_CHECK:
	or	%l0, SQ_EXCL, %l0
	add	%i3, %l0, %i3			! set SQ_EXCL, inc sq_count
	st	%i3, [%i5+SQ_CHECK]
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay

.CALL_PUTP:
#ifndef ALWAYS_ROTATE
	! Unrotate window and save o5 and o7
	restore
	std	%l0, [%o5+SQ_SAVE]
	mov	%o7, %l1
	call	%o4, 2
	mov	%o5, %l0			! delay
	! restore o5 and o7 and rotate window back
	mov	%l0, %o5
	mov	%l1, %o7
	ldd	[%o5+SQ_SAVE], %l0
	save	%sp, -SA(MINFRAME), %sp
#else /* ALWAYS_ROTATE */
	mov	%i0, %o0
	call	%i4, 2
	mov	%i1, %o1			! delay
	mov	%o0, %i0			! get return value
#endif /* ALWAYS_ROTATE */

.PUTP_DONE:					! hot case jumps here
	call	mutex_enter, 1
	add	%i5, SQ_LOCK, %o0		! delay
	ld	[%i5+SQ_CHECK], %i3		! get sq_check
	sethi	%hi(1<<SQ_COUNTSHIFT), %l0
	btst	(SQ_QUEUED|SQ_UNSAFE|SQ_WANTWAKEUP), %i3	! flags set?
	be	.DONE
	sub	%i3, %l0, %i3			! delay, count--

	! handle flags being set
	ba,a	.FLAGS_OUT

.DONE:
	andn	%i3, SQ_EXCL, %i3
	st	%i3, [%i5+SQ_CHECK]
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay
	! XXX: note that %i0 has been clobbered by the return value
	! We can not recover qp so we print sq instead
	TRACE_ASM_2(%o3, TR_FAC_STREAMS_FR, TR_PUTNEXT_END, 
		TR_putnext_end, %i5, %i1);
	ret
	restore					! delay

!
! Handle flags that are set when entering the syncq:
!	- SQ_GOAWAY: put on syncq
!	- SQ_HOT: do not set SQ_EXCL, call put procedure with rotated window
!	- SQ_UNSAFE: get unsafe_driver lock. Recheck SQ_STAYAWAY after getting
!	  the lock and put message on syncq if a SQ_STAYAWAY flag is set.
!
.FLAGS_IN:
	! Handle the different flags
	btst	SQ_GOAWAY, %i3
	be,a	.TEST_HOT
	btst	SQ_HOT, %i3			! delay

	mov	%i1, %o2
	mov	%i0, %o1
	call	fill_syncq,3
	mov	%i5, %o0			! delay
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay
	TRACE_ASM_2(%o3, TR_FAC_STREAMS_FR, TR_PUTNEXT_END, 
		TR_putnext_end, %i0, %i1);
	clr	%i0				! return 0
	ret
	restore					! delay

.TEST_HOT:
! done by caller: btst	SQ_HOT, %i3
	be	.UNSAFE
	add	%i3, %l0, %i3			! delay, add one to sq_count

	! hot case
	st	%i3, [%i5+SQ_CHECK]
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay
	mov	%i0, %o0
	call	%i4, 2
	mov	%i1, %o1			! delay
	ba	.PUTP_DONE
	mov	%o0, %i0			! delay, get return value

.UNSAFE:
	! Must be unsafe when we get here
	! drop sq_lock before acquiring unsafe_driver
	or	%i3, SQ_EXCL, %i3		! set SQ_EXCL
	st	%i3, [%i5+SQ_CHECK]
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay
	sethi	%hi(unsafe_driver), %o0
	call	mutex_enter, 1
	or	%o0, %lo(unsafe_driver), %o0	! delay
	! check that nothing changed due to e.g. a pending close
	call	mutex_enter, 1
	add	%i5, SQ_LOCK, %o0		! delay
	ld	[%i5+SQ_CHECK], %i3		!
	btst	SQ_STAYAWAY, %i3
	be	.UNSAFE_OK
	nop					! delay

	! put on syncq and leave the queue
	mov	%i1, %o2
	mov	%i0, %o1
	call	fill_syncq,3
	mov	%i5, %o0			! delay
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay
	call	leaveq, 1
	mov	%i0, %o0			! delay
	TRACE_ASM_2(%o3, TR_FAC_STREAMS_FR, TR_PUTNEXT_END, 
		TR_putnext_end, %i0, %i1);
	clr	%i0				! return 0
	ret
	restore					! delay

.UNSAFE_OK:
	call	mutex_exit, 1
	add	%i5, SQ_LOCK, %o0		! delay
	ba,a	.CALL_PUTP



!
! Handle flags when leaving the syncq:
!	- SQ_QUEUED but not SQ_STAYAWAY: drain the syncq
!	- SQ_UNSAFE: drop unsafe_driver lock
!	- SQ_WANTWAKEUP: cv_broadcast
!
.FLAGS_OUT:
	btst	SQ_QUEUED, %i3
	be	.TEST_UNSAFE
	btst	SQ_STAYAWAY, %i3		! delay
	bne	.TEST_UNSAFE
	nop					! delay

	! drain_syncq
	call	drain_syncq, 1
	mov	%i5, %o0			! delay
	! drain_syncq drops and reacquires the lock i.e. sq_check
	! could have changed.
	ld	[%i5+SQ_CHECK], %i3		! get sq_check
	sub	%i3, %l0, %i3			! redo the "count--"
.TEST_UNSAFE:
	btst	SQ_UNSAFE, %i3
	be,a	.TEST_WAKEUP
	btst	SQ_WANTWAKEUP, %i3		! delay

	sethi	%hi(unsafe_driver), %o0
	call	mutex_exit, 1
	or	%o0, %lo(unsafe_driver), %o0	! delay
	btst	SQ_WANTWAKEUP, %i3
.TEST_WAKEUP:
	be	.DONE
	nop					! delay

	call	cv_broadcast, 1
	add	%i5, SQ_WAIT, %o0		! delay
	ba	.DONE
	andn	%i3, SQ_WANTWAKEUP, %i3		! delay

!
! Handle the case when comming from an unsafe queue
! Use claimq/releaseq on the "from" queue to prevent q_next from changing
! and call put(q->q_next, mp) after dropping the unsafe_driver lock.
!
.FROM_UNSAFE:
	! Do the unsafe things
	call	mutex_exit, 1
	add	%i2, SD_LOCK, %o0		! delay
	call	claimq, 1
	mov	%i0, %o0			! delay
	sethi	%hi(unsafe_driver), %o0
	call	mutex_exit, 1
	or	%o0, %lo(unsafe_driver), %o0	! delay
	ld	[%i0+Q_NEXT], %o0
	call	put, 2
	mov	%i1, %o1			! delay
	mov	%o0, %i1			! return value
	call	releaseq, 1
	mov	%i0, %o0			! delay
	sethi	%hi(unsafe_driver), %o0
	call	mutex_enter, 1
	or	%o0, %lo(unsafe_driver), %o0	! delay
	TRACE_ASM_2(%o3, TR_FAC_STREAMS_FR, TR_PUTNEXT_END, 
		TR_putnext_end, %i0, %i1);
	mov	%i1, %i0			! return value
	ret
	restore					! delay
	SET_SIZE(putnext)

#endif	/* lint */

