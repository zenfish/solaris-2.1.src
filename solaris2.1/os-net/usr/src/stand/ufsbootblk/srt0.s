/*
 * srt0.s - standalone startup code
 *	.seg	".data"
 *	.asciz	"@(#)srt0.s 1.3 91/12/12 SMI"
 *	from	"@(#)srt0.S 1.31 90/06/08"
 *	Copyright (c) 1986-1990 by Sun Microsystems, Inc.
 */

#include <sys/asm_linkage.h>
#include <sys/psw.h>
#include <sys/mmu.h>

!
! Initial interrupt priority. This is magic, since it locks out
! all interrupts except the clock so the prom's polled console I/O
! will work.
!
#define PSR_PIL_INIT	13

	.seg	".text"
	.align	8
	.global	end
	.global	edata
	.global	main

!
! This is the nastiest program I've ever written. The OBP checks
! for the magic number 0x01030107, and if found it assumes the rest
! of the header is there and adjusts the text accordingly.
! In other words, it starts running this bootblock at the *eighth*
! instruction.
!
! Fortuitously, the a.out magic number is *a no-op in SPARC*
! so it does not discomfit the sunmon prom. We'll use this 
! stunt to distinguish which prom we're running. Remember: as they
! say at Marine World, this is not a "trick," it's a "natural behavior."
!
	ENTRY(start)
	.word	0x01030107		! sethi	0x30107, %g0 (yecch!)
	!
	! OK, that faked out the forth prom. We have seven more instructions,
	! then we must jump to the forth startup code.
	!
	! Set the psr into a known state, until we are sure it is:
	! supervisor mode, interrupt level >= 13, traps enabled
	!
	mov	%psr, %o0		! 1
	andn	%o0, PSR_PIL, %o0	! 2
	set	PSR_S|ipltospl(PSR_PIL_INIT)|PSR_ET, %o1	! 3
	or	%o0, %o1, %o0		! 4
	mov	%o0, %psr		! 5
	nop				! 6
	clr	%o0			! 7
!
! OBP gets control here!
!
! Don't munge %o0 since it contains the romp. Set start and end
! since we'll need those values for both OBP and sunmon.
!
	sethi	%hi(end), %o2
	tst	%o0
	bz	sunmon
	or	%o2, %lo(end), %o2	
	sethi	%hi(start), %o1
	or	%o1, %lo(start), %o1
!
! Problem: the OBP has seen the fake magic number in srt0 and has
! adjusted the executable image to be 0x20 bytes lower in memory,
! since it thinks it has to compensate for the a.out header.
! But there is no real a.out header, so all our memory references
! are 32 bytes off. Fix that here by recopying ourselves back up
! to the addresses we're linked at...but see fakecopy below.
!
	ld	[%o0 + 4], %o4	! romvec version
	mov	%o1, %l0
	add	%o1, 0x20, %l1
	call	fakecopy	! fakecopy(start, start+0x20, (end-start))
	sub	%o2, %o1, %l2
	tst	%o4		! romvec version
	bz	sunmon
	nop
	call	goforth		! non-V0 OBP only
	mov	%o4, %o1

sunmon:
	save	%o1, -SA(MINFRAME), %sp
	!
	! zero the bss
	!
	sethi	%hi(edata), %o0	! Beginning of bss
	or	%o0, %lo(edata), %o0
	call	bzero
	sub	%i2, %o0, %o1		! end - edata = size of bss
	call	main
	mov	%i0, %o0		! 0 = sunmon, other = V0 romp.
	call	exit
	mov	0, %o0
	ret				! ret to prom
	restore

!
! Handle the copy from (start) to (start+0x20). Note that the "retl"
! adds a 32-byte offset to the return value in order to reset the %pc.
! Note also that the copy loop is duplicated, so the text can move
! by 8 instructions but the same instructions are fetched.
!

1:					! Eight instructions...
	deccc	%l2			! 1
	bl	2f			! 2
	ldub	[%l0 + %l2], %l3	! 3
	ba	1b			! 4
	stb	%l3, [%l1 + %l2]	! 5
2:
	jmpl	%o7 + 8 + 0x20, %g0	! 6
	nop				! 7
	nop				! 8
! Begin in the second half, since
! the loop will get copied 32 bytes up.
	ENTRY(fakecopy)
3:					! ...and again...
	deccc	%l2			! 1
	bl	4f			! 2
	ldub	[%l0 + %l2], %l3	! 3
	ba	3b			! 4
	stb	%l3, [%l1 + %l2]	! 5
4:
	jmpl	%o7 + 8 + 0x20, %g0	! 6
	nop				! 7
	nop				! 8
