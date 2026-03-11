#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(nextafter,function)
#include "libm_synonyms.h"

	SET_FILE("nextafter.S")


	DATA
	.asciz	"@(#)nextafter.S 1.8 92/01/24 SMI"

!	Copyright (c) 1990 by Sun Microsystems, Inc.

!
! IEEE supported functions
!	nextafter(x,y)	return x+ sign(y-x)*ulp
! Code by K.C. Ng, Oct 30, 1986, revised on May 11, 1988.
!

	DATA
	.align	8
constant:
two54 	= 0x00
	.word	0x43500000,0x0		!  2**54
twom54 	= 0x08
	.word	0x3c900000,0x0		!  2**-54
huge	= 0x10
	.word	0x7fe00000,0x0		!  huge 
tiny	= 0x18
	.word	0x00100000,0x0		!  tiny

! variable using fp
x 	= -0x8
y 	= -0x10

	TEXT

	ENTRY(nextafter)
	save	%sp,-128,%sp
	std	%i0,[%fp+x]
	std	%i2,[%fp+y]
	ldd	[%fp+x],%f0
	ldd	[%fp+y],%f2
	fcmpd	%f0,%f2			! x:y
	set	constant,%l0
	sethi	%hi(0x80000000),%l1
	andn	%i0,%l1,%l4
	fbe	next_return
	nop
	fbu,a	next_return
	faddd	%f0,%f2,%f0
	orcc	%i1,%l4,%g0		! see if x is zero
	bne	1f
	tst	%i0
    ! x is zero, return sign(y)*min 
	and	%i2,%l1,%i0
	ba	next_final
	mov	1,%i1
1:	bge	2f
	nop
    ! x is negative
	fbl	next_subulp
	nop
	fbg	next_addulp
	nop
2:
	fbl	next_addulp
	nop
next_subulp:
	subcc	%i1,1,%i1
	ba	next_final
	subx	%i0,0,%i0
next_addulp:
	addcc	%i1,1,%i1
	addx	%i0,0,%i0
next_final:
	sethi	%hi(0x7ff00000),%l3
	std	%i0,[%fp+x]
	andcc	%i0,%l3,%i2
	be,a	xflow
	ldd	[%l0+tiny],%f2
	cmp	%i2,%l3
	bne,a	next_return
	ldd	[%fp+x],%f0
	ldd	[%l0+huge],%f2
xflow:
	fmuld	%f2,%f2,%f2
	ldd	[%fp+x],%f0
next_return:
	ret
	restore

	SET_SIZE(nextafter)
