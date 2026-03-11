/*
 * Copyright (c) 1988-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)cache.s	1.11	92/07/14 SMI"	/* from SunOS 4.1 */ 

#include <sys/asm_linkage.h>
#include <sys/machparam.h>
#include <sys/pte.h>
#include <sys/mmu.h>
#include <sys/enable.h>

/*
 * change all of the text and data pages
 * that are used by prog to be cacheable
 */

#if defined(lint)

/* ARGSUSED */
void
sunm_cache_prog(u_long start, u_long end)
{}

#else	/* lint */

	ENTRY(sunm_cache_prog)
	save	%sp, -SA(MINFRAME), %sp
	set	PG_NC, %l0		! the no cache bit
	set	pagesize, %l1		! pagesize increment
	ld	[%l1], %l1
1:
	call	getpgmap		! get pte
	mov	%i0, %o0		! address

	andn	%o0, %l0, %o1		! clear the nocache bit
	call	setpgmap		! write the new pte
	mov	%i0, %o0		! address

	add	%i0, %l1, %i0		! add pagesize to get next pte
	cmp	%i0, %i1
	bleu	1b			! go do the next page
	nop

	ret
	restore
	SET_SIZE(sunm_cache_prog)

#endif	/* lint */

/*
 * sunm_turnon_cache
 *	write all the tags to zero
 *	turn on the cache via the system enable register
 */

#if defined(lint)

/* ARGSUSED */
void
sunm_turnon_cache(void)
{}

#else	/* lint */

	ENTRY(sunm_turnon_cache)
	set     CACHE_TAGS, %o0		! address of cache tags in CTL space
	set	vac_nlines, %o1		! number of lines to initialize
	ld	[%o1], %o1
	set	vac_linesize, %o2	! offsets for by 4 loop unroll
	ld	[%o2], %o2
	add     %o2, %o2, %o3		! linesize * 2
	add	%o2, %o3, %o4		! linesize * 3
	add	%o2, %o4, %o5		! linesize * 4
1:
	sta     %g0, [%o0]ASI_CTL       ! write tags to zero
	sta     %g0, [%o0 + %o2]ASI_CTL ! offset (1 * linesize)
	sta     %g0, [%o0 + %o3]ASI_CTL ! offset (2 * linesize)
	sta     %g0, [%o0 + %o4]ASI_CTL ! offset (3 * linesize)
	subcc   %o1, 4, %o1             ! done yet?
	bg      1b
	add     %o0, %o5, %o0		! next cache tags address

	set     ENABLEREG, %o2          ! address of real version in hardware
	lduba   [%o2]ASI_CTL, %g1	! get current value
	bset	ENA_CACHE, %g1		! enable cache bit
	retl
	stba	%g1, [%o2]ASI_CTL	! write new value
	SET_SIZE(sunm_turnon_cache)

#endif	/* lint */
