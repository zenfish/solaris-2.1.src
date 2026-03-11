/*
 * Copyright (c) 1986, 1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)subr.s	1.8	92/07/14 SMI" /* from SunOS 4.1 */

#include <sys/asm_linkage.h>
#include <sys/psw.h>
#include <sys/mmu.h>
#include <sys/enable.h>

#define PSR_PIL_BIT 8
#define PG_S_BIT 29

#define RAISE(level) \
	mov     %psr, %o0; \
	and     %o0, PSR_PIL, %g1; \
	cmp     %g1, (level << PSR_PIL_BIT); \
	bl,a    1f; \
	andn    %o0, PSR_PIL, %g1; \
	retl; \
	nop; \
1:      or      %g1, (level << PSR_PIL_BIT), %g1; \
	mov     %g1, %psr; \
	nop; \
	retl; \
	nop;

#define SETPRI(level) \
	mov     %psr, %o0; \
	andn    %o0, PSR_PIL, %g1; \
	or      %g1, (level << PSR_PIL_BIT), %g1; \
	mov     %g1, %psr; \
	nop; \
	retl; \
	nop;

#if defined(lint)

/* ARGSUSED */
int
splimp(void)
{ return (0); }

#else	/* lint */

	ENTRY(splimp)
	RAISE(6)
	SET_SIZE(splimp)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
splnet(void)
{ return (0); }

#else	/* lint */

	ENTRY(splnet)
	RAISE(1)
	SET_SIZE(splnet)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
spl5(void)
{ return (0); }

/* ARGSUSED */
int
spl6(void)
{ return (0); }

#else

	ENTRY2(spl6,spl5)
	SETPRI(12)
	SET_SIZE(spl5)
	SET_SIZE(spl6)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
int
splx(int level)
{ return (0); }

#else	/* lint */

	ENTRY(splx)
	and     %o0, PSR_PIL, %g1
	mov     %psr, %o0
	andn    %o0, PSR_PIL, %g2
	or      %g2, %g1, %g2
	mov     %g2, %psr
	nop
	retl
	nop
	SET_SIZE(splx)

#endif	/* lint */

/*
 * _insque(entryp, predp)
 *
 * Insert entryp after predp in a doubly linked list.
 */

#if defined(lint)

/* ARGSUSED */
void
_insque(caddr_t entryp, caddr_t predp)
{}

#else	/* lint */

	ENTRY(_insque)
	ld      [%o1], %g1              ! predp->forw
	st      %o1, [%o0 + 4]          ! entryp->back = predp
	st      %g1, [%o0]              ! entryp->forw = predp->forw
	st      %o0, [%o1]              ! predp->forw = entryp
	retl
	st      %o0, [%g1 + 4]          ! predp->forw->back = entryp
	SET_SIZE(_insque)

#endif	/* lint */

/*
 * _remque(entryp)
 *
 * Remove entryp from a doubly linked list
 */

#if defined(lint)

/* ARGSUSED */
void
_remque(caddr_t entryp)
{}

#else	/* lint */

	ENTRY(_remque)
	ld      [%o0], %g1              ! entryp->forw
	ld      [%o0 + 4], %g2          ! entryp->back
	st      %g1, [%g2]              ! entryp->back = entryp->forw
	retl
	st      %g2, [%g1 + 4]          ! entryp->forw = entryp->back
	SET_SIZE(_remque)

#endif	/* lint */
