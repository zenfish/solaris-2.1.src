#ident "@(#)cg12_shmem.IL	1.3 92/10/21 SHAPES/CG12 SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/* GP inline functions */

/* nominal 1 second timeout constant */
#ifdef mc68010
#define	GP1_TIMECONST		( 250 * 1000)
#endif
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

#ifdef mc68000
/*
 * a0 = sem
 * d0 = semval
 * d1 = count
 */
#ifdef SYSV 
	 .inline _gp1_lock,4 
#else /* !SYSV */         
	.inline	__gp1_lock,4
#endif /* SYSV */
	movl	sp@+, a0
	movl	#(GP1_TIMECONST * 8), d1
	moveq	#0, d0
1:	bset	#0, a0@
	beq	2f
	subql	#1, d1
	bge	1b
	notl	d0
2:
	.end
#endif mc68000

#ifdef sparc
/*
 * %o0 = sem
 * %o1 = semval
 * %o2 = count
 */
#ifdef SYSV
	.inline _gp1_lock,4
#else /* !SYSV */
	.inline	__gp1_lock,4
#endif /* SYSV */
	sethi	%hi(GP1_TIMECONST * 8), %o2
	ldstub	[%o0], %o1
1:	tst	%o1
	bz,a	2f
	mov	0, %o0
	deccc	%o2
	bge,a	1b
	ldstub	[%o0], %o1
	mov	-1, %o0
2:
	.end
#endif
