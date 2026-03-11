/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _SYS_STACK_H
#define	_SYS_STACK_H

#pragma ident	"@(#)stack.h	1.3	92/07/14 SMI"
/* Extracted from asm_linkage from SunOS 4.0 1.4 (not strictly asm related) */

#ifdef	__cplusplus
extern "C" {
#endif

/* allow word aligned user stacks */
#define	PARTIAL_ALIGN

/*
 * A stack frame looks like:
 *
 * %fp->|				|
 *	|-------------------------------|
 *	|  Locals, temps, saved floats	|
 *	|-------------------------------|
 *	|  outgoing parameters past 6	|
 *	|-------------------------------|-\
 *	|  6 words for callee to dump	| |
 *	|  register arguments		| |
 *	|-------------------------------|  > minimum stack frame
 *	|  One word struct-ret address	| |
 *	|-------------------------------| |
 *	|  16 words to save IN and	| |
 * %sp->|  LOCAL register on overflow	| |
 *	|-------------------------------|-/
 */

/*
 * Constants defining a stack frame.
 */
#define	WINDOWSIZE	(16*4)		/* size of window save area */
#define	ARGPUSHSIZE	(6*4)		/* size of arg dump area */
#define	ARGPUSH		(WINDOWSIZE+4)	/* arg dump area offset */
#define	MINFRAME	(WINDOWSIZE+ARGPUSHSIZE+4) /* min frame */

/*
 * Stack alignment macros.
 */
#define	STACK_ALIGN	8
#define	SA(X)	(((X)+(STACK_ALIGN-1)) & ~(STACK_ALIGN-1))

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_STACK_H */
