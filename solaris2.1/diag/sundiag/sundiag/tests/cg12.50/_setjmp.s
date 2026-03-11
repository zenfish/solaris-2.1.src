/* static char  frefsccsid[] = "@(#)_setjmp.s 1.3 4/23/92 Copyright Sun Microsystems"; */
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

/*       Copyright (c) 1987,1989 by Sun Microsystems, Inc.	*/

.ident	"@(#)setjmp.s	1.14	89/12/07 SMI"	/* SVr4.0 1.4	*/

	.file	"_setjmp.s"

#include <sys/asm_linkage.h>
#include <sys/trap.h>

JB_FLAGS	= (0*4)	! offsets in jmpbuf (see sigsetjmp.c)
JB_SP		= (1*4)	! words 3 through 11 are unused!
JB_PC		= (2*4)

/*
 * setjmp(buf_ptr)
 * buf_ptr points to a twelve word array (jmp_buf)
 */
	ENTRY(_setjmp)
	clr	[%o0 + JB_FLAGS]	! clear flags (used by sigsetjmp)
	st	%sp, [%o0 + JB_SP]	! save caller's sp
	add	%o7, 8, %g1		! comupte return pc
	st	%g1, [%o0 + JB_PC]	! save pc
	retl
	clr	%o0			! return (0)

	SET_SIZE(_setjmp)

/*
 * longjmp(buf_ptr, val)
 * buf_ptr points to a jmpbuf which has been initialized by setjmp.
 * val is the value we wish to return to setjmp's caller
 *
 * We flush the register file to the stack by doing a kernel call.
 * This is necessary to ensure that the registers we want to
 * pick up are stored on the stack. A new frame is also made on
 * the current top of stack before adjusting fp in case we are
 * returning to our caller. Then, we set fp from the saved fp.
 * The final restore causes the window pointed to by the saved
 * fp to be restored.
 */
	ENTRY(_longjmp)
	t	ST_FLUSH_WINDOWS	! flush all reg windows to the stack.
	sub	%sp, WINDOWSIZE, %sp	! establish new save area before
	ld	[%o0 + JB_SP], %fp	!  adjusting fp to new stack frame
	ld	[%o0 + JB_PC], %g1	! get new return pc
	tst	%o1			! is return value 0?
	bne	1f			! no - leave it alone
	sub	%g1, 8, %o7		! normalize return (for adb) (dly slot)
	mov	1, %o1			! yes - set it to one
1:
	retl
	restore	%o1, 0, %o0		! return (val)

	SET_SIZE(_longjmp)
