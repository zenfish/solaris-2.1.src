/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)GsShmemInline.c	1.5	92/10/23 SMI"	/* SOURCE	*/

/*
 * This file name must end in .c so an ANSII compiler can use the -P
 * flag and only run the cpp on this file.
 */

/* GP inline functions */

/* nominal 1 second timeout constant */
#ifdef sparc
#define	GP1_TIMECONST		(2000 * 1000)
#endif
#ifndef GP1_TIMECONST
#define	GP1_TIMECONST		(1000 * 1000)
#endif

#if 0
/*
 * gp1_lock -- acquire GP semaphore
 */
static
_gp1_lock(sem)
	register u_char *sem;
{
	register u_char semval;
	register long count = GP1_TIMECONST * 8;

	do {
		semval = *sem;
		*sem = 1;
		if (semval == 0)
			return 0;
	} while (--count >= 0);

	return -1;
}
#endif 0

#ifdef sparc

/*
 * %o0 = sem
 * %o1 = semval
 * %o2 = count
 */
	.inline	__gp1_lock,4
	sethi	%hi(GP1_TIMECONST * 8), %o2
	ldstub	[%o0], %o1
1:	tst	%o1
	bz,a	0x2f
	mov	0, %o0
	deccc	%o2
	bge,a	0x1b
	ldstub	[%o0], %o1
	mov	-1, %o0
2:
	.end
#endif
