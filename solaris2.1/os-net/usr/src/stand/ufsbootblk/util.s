#ident	"@(#)util.s	1.4	92/07/14 SMI"

/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#include <sys/asm_linkage.h>
#include <sys/mmu.h>

#ifndef	lint
 	.seg	".text"
#endif

#if	defined(lint)

/*ARGSUSED*/
void
bcopy(char *from, char *to, unsigned length)
{ return; }

#else	/* lint */

/*
 * bcopy(char *from, char *to, unsigned len)
 */
	ENTRY(bcopy)
	cmp	%o0, %o1		! if (from < to)
	ble	2f			!   copy last bytes first
	sub	%o2, 1, %o3
	add	%o0, %o3, %o0
	add	%o1, %o3, %o1
	neg	%o2
1:
	inccc	%o2
	bg	3f
	ldub	[%o0 + %o2], %o3
	ba	1b
	stb	%o3, [%o1 + %o2]
2:
	deccc	%o2
	bl	3f
	ldub	[%o0 + %o2], %o3
	ba	2b
	stb	%o3, [%o1 + %o2]
3:
	retl
	nop

#endif	/* lint */

#if	defined(lint)

/*ARGSUSED*/
void
bzero(caddr_t addr, int len)
{ return; }

#else	/* lint */

/*
 * bzero(char *addr, int len)
 */
	ENTRY(bzero)
	deccc	%o1
	bg,a	bzero
	clrb	[%o0 + %o1]
	retl
	clrb	[%o0]

#endif	/* lint */

#if	defined(lint)

/*ARGSUSED*/
int
strcmp(char *s1, char *s2)
{ return (0); }

/*ARGSUSED*/
int
strncmp(char *s1, char *s2, int len)
{ return (0); }

#else	/* lint */
	ENTRY(strcmp)
	mov	-1, %o2			! "infinitely many"
	ENTRY(strncmp)
	clr	%o4
	clr	%o5
	addcc	%g0, %o2, %g1
1:
	beq	2f			! len characters checked?
	ldub	[%o0 + %o4], %o2	! *s1
	ldub	[%o1 + %o4], %o3	! *s2
	subcc	%o2, %o3, %o5
	bnz	2f			! *s1 != *s2; done
	tst	%o2			! *s1 == NULL; done
	bz	2f
	tst	%o3			! *s2 == NULL; done
	inc	%o4
	bnz	1b
	cmp	%o4, %g1
2:
	retl
	mov	%o5, %o0

#endif	/* lint */

#if	defined(lint)

/*ARGSUSED*/
int
strlen(char *s1)
{ return(0); }

#else
	ENTRY(strlen)
	clr	%o1
1:
	ldub	[%o0 + %o1], %o2
	tst	%o2
	bnz,a	1b
	inc	%o1
	retl
	mov	%o1, %o0

#endif

#if	defined(lint)

/*ARGSUSED*/
void
exitto(void *goto_address)
{ return; }

#else	/* lint */
	ENTRY(exitto)
	save	%sp, -SA(MINFRAME), %sp
	sethi	%hi(romp), %o0
	ld	[%o0 + %lo(romp)], %o0	! romp for all architectures
	call	%i0
	clr	%o1			! bootvec (0 for bootblock)
/*NOTREACHED*/

#endif	/* lint */

#if	defined(lint)

/*ARGSUSED*/
void
setpgmap(void *addr, int pte)
{ return; }

#else
	ENTRY(setpgmap)
	andn	%o0,0x3,%o2		! align to word boundary
	retl
	sta	%o1,[%o2]ASI_PM		! write page map entry

#endif	/* lint */
