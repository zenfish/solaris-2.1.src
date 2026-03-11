/*
 *	Copyright (c) 1990, 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)caller.s	1.2	92/07/14 SMI"

/*
 * Return the pc of the calling routine.
 */

#if	defined(lint)

/* ARGSUSED */
int
_caller()
{
	int pc = 0;
	return (pc);
}

#else

#include	<sys/asm_linkage.h>

	.file	"caller.s"

	ENTRY(_caller)
	retl
	mov	%i7, %o0

#endif
