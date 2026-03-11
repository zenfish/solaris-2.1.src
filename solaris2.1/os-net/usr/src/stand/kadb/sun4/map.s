.ident	"@(#)map.s	1.11	92/07/14 SMI" /* from SunOS 4.1 */  

!
!	Copyright (c) 1986 by Sun Microsystems, Inc.
!

/*
 * Additional memory mapping routines for use by standalone debugger,
 * setpgmap(), getpgmap() are taken from the boot code.
 */

#include <sys/asm_linkage.h>
#include "assym.s"
#include <sys/param.h>
#include <sys/mmu.h>
#include <sys/pte.h>
#include <sys/enable.h>
#include <sys/cpu.h>

	.seg	".text"
	.align	4

/*
 * Read the page map entry for the given address v
 * and return it in a form suitable for software use.
 *
 * long
 * Getpgmap(v)
 * caddr_t v;
 */
	ENTRY(Getpgmap)
	andn	%o0, 0x3, %o1		! align to word boundary
	lda	[%o1]ASI_PM, %o0	! read page map entry
	retl
	nop

/*
 * Get the segment map entry for ther given virtual address
 *
 * Getsegmap(v)
 * caddr_t vaddr;
 */
        .global Getsegmap
Getsegmap:
	andn    %o0, 0x1, %o0		! get relevant segment address bits
	lduha   [%o0]ASI_SM,%o0		! read segment entry
	set	segmask, %o2		! need to mask bits due to bug in cobra
	ld	[%o2], %o2
	retl
	and	%o0, %o2, %o0

/*
 * Set the segment map entry for ther given virtual address
 *
 * Setsegmap(v, segm)
 * caddr_t vaddr;
 */
	.global Setsegmap
Setsegmap:
	andn	%o0, 0x1, %o0		! get relevant segment address bits
	set	segmask, %o2		! need to mask bits due to bug in cobra
	ld	[%o2], %o2
	and	%o1, %o2, %o1
	retl
	stha	%o1, [%o0]ASI_SM
 
/*
 * Set the current context number to 0.
 *
 * setcontext()
 */
	ENTRY(setkcontext)
	set	CONTEXT_REG, %o0
	retl
	stba	%g0, [%o0]ASI_CTL	! write the context register

/*
 * get the machine type in the ID prom.
 *
 * u_char
 * getmachinetype()
 */
	ENTRY(getmachinetype)
	set	ID_PROM+1, %o0
	lduba	[%o0]ASI_CTL, %o0
	retl
	nop


/*
 * Flush a page from the cache.
 *
 * vac_pageflush(vaddr)
 * caddr_t vaddr;
 */
	ENTRY(vac_pageflush)
	srl	%o0, PGSHIFT, %o0	! mask off low bits
	sll	%o0, PGSHIFT, %o0
	set	vac_pglines, %o1	! number of lines in a page
	ld	[%o1], %o1
	set	vac_linesize, %o2	! linesize
	ld	[%o2], %o2
	add	%o2, %o2, %o3		! times 2
	add	%o3, %o2, %o4		! times 3
	add	%o4, %o2, %o5		! times 4
1:					! flush a 4 line chunk of the cache
	sta	%g0, [%o0]ASI_FCP		! offset 0
	sta	%g0, [%o0 + %o2]ASI_FCP		! offset 16
	sta	%g0, [%o0 + %o3]ASI_FCP		! offset 32
	sta	%g0, [%o0 + %o4]ASI_FCP		! offset 48
	subcc	%o1, 4, %o1			! decrement count
	bg	1b				! done yet?
	add	%o0, %o5, %o0		! generate next match address
2:
	retl
	nop

/*
 * Initialize the cache, write all tags to zero
 *
 * vac_tagsinit()
 */
	ENTRY(vac_tagsinit)
	set	CACHE_TAGS, %o0		! address of cache tags in CTL space
	set	vac_nlines, %o1		! number of lines to initialize
	ld	[%o1], %o1
	set	vac_linesize, %o2	! linesize
	ld	[%o2], %o2
	add	%o2, %o2, %o3		! times 2
	add	%o3, %o2, %o4		! times 3
	add	%o4, %o2, %o5		! times 4
1:
	sta	%g0, [%o0]ASI_CTL	! write tags to zero
	sta	%g0, [%o0 + %o2]ASI_CTL	! offset 16
	sta	%g0, [%o0 + %o3]ASI_CTL	! offset 32
	sta	%g0, [%o0 + %o4]ASI_CTL	! offset 48
	subcc	%o1, 4, %o1		! done yet?
	bg	1b
	add	%o0, %o5, %o0 ! next cache tags address

	retl
	nop

