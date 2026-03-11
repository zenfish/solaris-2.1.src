/*
 *
 *	Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 *
 *	Generic interfaces for dynamically selectable modules.
 */

#ident	"@(#)module_asm.s	1.14	92/10/08 SMI"

#if defined(lint)
#include <sys/types.h>
#else	/* lint */
#include "assym.s"
#include <sys/mmu.h>
#endif	/* lint */

#include <sys/machparam.h>
#include <sys/asm_linkage.h>
#include <sys/pte.h>
#include <sys/cpu.h>
#include <sys/psw.h>
#include <sys/trap.h>
#include <sys/devaddr.h>

#if defined(lint)

void
mmu_getcr(void)
{}

void
mmu_getctp(void)
{}

void
mmu_getctx(void)
{}

void
mmu_probe(void)
{}

void
mmu_setcr(void)
{}

void
mmu_setctp(void)
{}

void
mmu_setctxreg(void)
{}

void
mmu_flushall(void)
{}

void
mmu_readpte(void)
{}

void
mmu_writepte(void)
{}

void
mmu_writeptp(void)
{}

#else	/* lint */

	.seg	".text"
	.align	4

#ifndef	MP
#define	READCXN(r)
#else	MP
#define	READCXN(r)				\
	set	RMMU_CTX_REG, r			; \
	lda	[r]ASI_MOD, r
#endif	MP

#define	REVEC(name, r)				\
	sethi	%hi(v_/**/name), r		; \
	ld	[r+%lo(v_/**/name)], r		; \
	jmp	r				; \
	nop

	ENTRY(mmu_getcr)
	REVEC(mmu_getcr, %o5)
	SET_SIZE(mmu_getcr)

	ENTRY(mmu_getctp)
	REVEC(mmu_getctp, %o5)
	SET_SIZE(mmu_getctp)

	ENTRY(mmu_getctx)
	REVEC(mmu_getctx, %o5)
	SET_SIZE(mmu_getctx)

	ENTRY(mmu_probe)
	REVEC(mmu_probe, %o5)
	SET_SIZE(mmu_probe)

	ENTRY(mmu_setcr)
	REVEC(mmu_setcr, %o5)
	SET_SIZE(mmu_setcr)

	ENTRY(mmu_setctp)
	REVEC(mmu_setctp, %o5)
	SET_SIZE(mmu_setctp)

	ENTRY(mmu_setctxreg)
	REVEC(mmu_setctxreg, %o5)
	SET_SIZE(mmu_setctxreg)

	ENTRY(mmu_flushall)
	REVEC(mmu_flushall, %o5)
	SET_SIZE(mmu_flushall)

	ENTRY(mmu_readpte)
	ALTENTRY(mmu_readptp);
	ALTENTRY(iommu_readpte)
	ld	[%o0], %o0
	st	%o0, [%o1]
	retl
	nop
	SET_SIZE(mmu_readpte)

	ENTRY(mmu_writepte)
	REVEC(mmu_writepte, %g1)
	SET_SIZE(mmu_writepte)

	ENTRY(mmu_writeptp)
	REVEC(mmu_writeptp, %g1)
	SET_SIZE(mmu_writeptp)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
mmu_flushctx(u_int ctx)
{}

#else	/* lint */

	ENTRY(mmu_flushctx)
	mov	%o0, %o2		! dup ctx to expected location
	REVEC(mmu_flushctx, %o5)
	SET_SIZE(mmu_flushctx)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
mmu_flushrgn(caddr_t addr, u_int cxn)
{}

#else	/* lint */

	ENTRY(mmu_flushrgn)
	srl	%o0, MMU_STD_RGNSHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_RGNSHIFT, %o0 ! base of region.
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(mmu_flushrgn, %o5)
	SET_SIZE(mmu_flushrgn)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
mmu_flushseg(caddr_t addr, u_int cxn)
{}

#else	/* lint */

	ENTRY(mmu_flushseg)
	srl	%o0, MMU_STD_SEGSHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_SEGSHIFT, %o0 ! base of segment.
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(mmu_flushseg, %o5)
	SET_SIZE(mmu_flushseg)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
mmu_flushpage(caddr_t addr)
{}

#else	/* lint */

	ENTRY(mmu_flushpage)
	srl	%o0, MMU_STD_PAGESHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_PAGESHIFT, %o0 ! base of page.
	READCXN(%o2)
	REVEC(mmu_flushpage, %o5)
	SET_SIZE(mmu_flushpage)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
mmu_flushpagectx(caddr_t vaddr, u_int ctx)
{}

#else	/* lint */

	ENTRY(mmu_flushpagectx)
	srl	%o0, MMU_STD_PAGESHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_PAGESHIFT, %o0 ! base of page.
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(mmu_flushpagectx, %o5)
	SET_SIZE(mmu_flushpagectx)

#endif	/* lint */

#if defined(lint)

void
mmu_getsyncflt(void)
{}

#else	/* lint */

	!
	! BE CAREFUL - register useage must correspond to code
	! in locore.s that calls this routine!
	!
	! AT THIS TIME, on entry, %o7 holds our return address;
	! this routine is assumed to use only %g1 and %g4.
	! Check the caller to verify these register assignments.
	! to verify these register assignments.
	!
	ENTRY(mmu_getsyncflt)
	REVEC(mmu_getsyncflt, %g4)
	SET_SIZE(mmu_getsyncflt)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
caddr_t
mmu_getasyncflt(caddr_t afsrbuf)
{return (caddr_t)0; }

int
mmu_chk_wdreset(void)
{ return (0); }

#else	/* lint */

	! Passed a ptr to where to store asynchronous fault reg contents
	! Stored in the following order:
	! AFSR (lowest MID master)
	! AFAR (lowest MID master)
	! AFSR (highest MID master) -- -1 if not defined
	! AFAR (highest MID master)
	!
	ENTRY(mmu_getasyncflt)
	REVEC(mmu_getasyncflt, %o5)
	SET_SIZE(mmu_getasyncflt)

	ENTRY(mmu_chk_wdreset)
	REVEC(mmu_chk_wdreset, %o5)
	SET_SIZE(mmu_chk_wdreset)

#endif	/* lint */

#if defined(lint)

void
mmu_ltic(void)
{}

void
pac_init(void);
{}

void
srmmu_noop(void)
{}

int
srmmu_inoop(void)
{}

void
vac_init(void)
{}

#else	/* lint */

	ENTRY(mmu_ltic)
	REVEC(mmu_ltic, %o5)
	SET_SIZE(mmu_ltic)

	ENTRY(pac_init)
	REVEC(pac_init, %g1)
	SET_SIZE(pac_init)

	ENTRY(srmmu_noop)
	retl
	nop
	SET_SIZE(srmmu_noop)

	ENTRY(srmmu_inoop)
	retl
	mov %g0, %o0
	SET_SIZE(srmmu_inoop)

	ENTRY(vac_init)
	REVEC(vac_init, %g1)
	SET_SIZE(vac_init)

#endif	/* lint */

#if defined(lint)

void
mmu_handle_ebe()
{}

#else   /* lint */

        ENTRY(mmu_handle_ebe)
        REVEC(mmu_handle_ebe, %g1)
        SET_SIZE(mmu_handle_ebe)

#endif  /* lint */


#if defined(lint)

void
vac_usrflush(void)
{}

#else	/* lint */

	ENTRY(vac_usrflush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop
	set	flush_cnt, %o5
	ld	[%o5 + FM_USR], %g1
	inc	%g1			! increment flush count
	st	%g1, [%o5 + FM_USR]
	REVEC(vac_usrflush, %g1)
	SET_SIZE(vac_usrflush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
vac_ctxflush(u_int ctx)
{}

#else	/* lint */

	!
	! flush user pages in context from cache
	!
	ENTRY(vac_ctxflush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop

	set	flush_cnt, %o5
	ld	[%o5 + FM_CTX], %g1
	inc	%g1			! increment flush count
	st	%g1, [%o5 + FM_CTX]
	mov	%o0, %o2		! dup ctx number to expected place
	REVEC(vac_ctxflush, %g1)
	SET_SIZE(vac_ctxflush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
vac_rgnflush(caddr_t va, u_int cxn)
{}

#else	/* lint */

	!
	! flush rgn [in current context or supv] from cache
	!
	ENTRY(vac_rgnflush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop
	set	flush_cnt, %o5
	ld	[%o5 + FM_REGION], %g1
	inc	%g1			! increment flush count
	st	%g1, [%o5 + FM_REGION]
	srl	%o0, MMU_STD_RGNSHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_RGNSHIFT, %o0 ! base of region
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(vac_rgnflush, %g1)
	SET_SIZE(vac_rgnflush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
vac_segflush(caddr_t va, u_int cxn)
{}

#else	/* lint */

	!
	! flush seg [in current context or supv] from cache
	!
	ENTRY(vac_segflush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop
	set	flush_cnt, %o5
	ld	[%o5 + FM_SEGMENT], %g1
	inc	%g1			! increment flush count
	st	%g1, [%o5 + FM_SEGMENT]
	srl	%o0, MMU_STD_SEGSHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_SEGSHIFT, %o0 ! base of region
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(vac_segflush, %g1)
	SET_SIZE(vac_segflush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
vac_pageflush(caddr_t va)
{}

#else	/* lint */

	!
	! flush page [in current context or supv] from cache
	!
	ENTRY(vac_pageflush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop
	set	flush_cnt, %g1
	ld	[%g1 + FM_PAGE], %o5
	inc	%o5			! increment flush count
	st	%o5, [%g1 + FM_PAGE]
	srl	%o0, MMU_STD_PAGESHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_PAGESHIFT, %o0 ! base of page
	READCXN(%o2)
	REVEC(vac_pageflush, %g1)
	SET_SIZE(vac_pageflush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
vac_pagectxflush(caddr_t va, int ctx)
{}

#else	/* lint */

	!
	! flush page in ctx [or supv] from cache
	!
	ENTRY(vac_pagectxflush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop
	set	flush_cnt, %g1
	ld	[%g1 + FM_PAGE], %o5
	inc	%o5			! increment flush count
	st	%o5, [%g1 + FM_PAGE]
	mov	%o1, %o2	! dup ctx; easiest if it is both 2nd and 3rd arg.
	srl	%o0, MMU_STD_PAGESHIFT, %o0 ! round address to
	sll	%o0, MMU_STD_PAGESHIFT, %o0 ! base of page.
	REVEC(vac_pagectxflush, %g1)
	SET_SIZE(vac_pagectxflush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
vac_flush(caddr_t va, int sz)
{}

#else	/* lint */

	!
	! flush range [in current context or supv] from cache
	!

	ENTRY(vac_flush)
	sethi	%hi(vac), %g1
	ld	[%g1 + %lo(vac)], %g1
	tst	%g1			! check if cache is turned on
	bz	srmmu_noop
	nop
	set	flush_cnt, %g1
	ld	[%g1 + FM_PARTIAL], %o5
	inc	%o5			! increment flush count
	st	%o5, [%g1 + FM_PARTIAL]
	READCXN(%o2)
	REVEC(vac_flush, %g1)
	SET_SIZE(vac_flush)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
turn_cache_on(int cpuid)
{}

#else	/* lint */

	!
	! enable the cache
	!
	ENTRY(turn_cache_on)
	REVEC(turn_cache_on, %g1)
	SET_SIZE(turn_cache_on)

#endif	/* lint */

#if defined(lint)

int
pac_parity_chk_dis();
{}

#else	/* lint */

	ENTRY(pac_parity_chk_dis)
	REVEC(pac_parity_chk_dis, %o5)
	SET_SIZE(pac_parity_chk_dis)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */
void
pac_flushall()
{}

#else   /* lint */

        !
        ! blow away ptags
        !
        ENTRY(pac_flushall)
        REVEC(pac_flushall, %g1)
        SET_SIZE(pac_flushall)

#endif  /* lint */

#if defined(lint)

void
cache_flushall(void)
{}

#else	/* lint */

!
! Routines for flushing TLB and VAC (if it exists) for the particular 
! module.
!
	ENTRY(cache_flushall)
	REVEC(cache_flushall, %o5)
	SET_SIZE(cache_flushall)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
cache_flushctx(u_int ctx)
{}

#else	/* lint */

	ENTRY(cache_flushctx)
	set     flush_cnt, %o5
	ld      [%o5 + FM_CTX], %g1
	inc     %g1                     ! increment flush count
	st      %g1, [%o5 + FM_CTX]
        mov     %o0, %o2                                ! dup ctx to expected loc
	REVEC(cache_flushctx, %o5)
	SET_SIZE(cache_flushctx)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
cache_flushrgn(caddr_t addr, u_int cxn)
{}

#else	/* lint */

	ENTRY(cache_flushrgn)
	set     flush_cnt, %o5
	ld      [%o5 + FM_REGION], %g1
	inc     %g1
	st      %g1, [%o5 + FM_REGION]
        srl     %o0, MMU_STD_RGNSHIFT, %o0 ! round address to
        sll     %o0, MMU_STD_RGNSHIFT, %o0 ! base of region.
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(cache_flushrgn, %o5)
	SET_SIZE(cache_flushrgn)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
cache_flushseg(caddr_t addr, u_int cxn)
{}

#else	/* lint */

	ENTRY(cache_flushseg)
	set     flush_cnt, %o5
        ld      [%o5 + FM_SEGMENT], %g1
        inc     %g1                     ! increment flush count
        st      %g1, [%o5 + FM_SEGMENT]
        srl     %o0, MMU_STD_SEGSHIFT, %o0 ! round address to
        sll     %o0, MMU_STD_SEGSHIFT, %o0 ! base of region
	mov	%o1, %o2		! duplicate cxn to expected location.
	REVEC(cache_flushseg, %o5)
	SET_SIZE(cache_flushseg)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
cache_flushpage(caddr_t addr)
{}

#else	/* lint */

	ENTRY(cache_flushpage)
        set     flush_cnt, %g1
        ld      [%g1 + FM_PAGE], %o5
        inc     %o5                     ! increment flush count
        st      %o5, [%g1 + FM_PAGE]
        srl     %o0, MMU_STD_PAGESHIFT, %o0 ! round address to
        sll     %o0, MMU_STD_PAGESHIFT, %o0 ! base of page
        READCXN(%o2)
	REVEC(cache_flushpage, %o5)
	SET_SIZE(cache_flushpage)

#endif	/* lint */

#if defined(lint)

/* ARGSUSED */ 
void
cache_flushpagectx(caddr_t vaddr, int cxn)
{}

#else	/* lint */

	ENTRY(cache_flushpagectx)
        set     flush_cnt, %g1
        ld      [%g1 + FM_PAGE], %o5
        inc     %o5                     ! increment flush count
        st      %o5, [%g1 + FM_PAGE]
        srl     %o0, MMU_STD_PAGESHIFT, %o0 ! round address to
        sll     %o0, MMU_STD_PAGESHIFT, %o0 ! base of page.
        mov     %o1, %o2        ! dup ctx; easiest if it is both 2nd and 3rd arg.
	REVEC(cache_flushpagectx, %o5)
	SET_SIZE(cache_flushpagectx)

#endif	/* lint */
