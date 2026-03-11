#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(ceil,function)
LIBM_ANSI_PRAGMA_WEAK(floor,function)
#include "libm_synonyms.h"

	SET_FILE("floor.S")

	DATA
	.asciz	"@(#)floor.S 1.8 92/01/24 SMI"

! Copyright (c) 1988,1990 by Sun Microsystems, Inc.
!
!double ceil(x)		round x (round-toward- +inf) to integral
!double floor(x)	round x (round-toward- -inf) to integral
!All function preserve sign, including signed zero.
!Code by K.C. Ng, Nov 5, 1986
!Revised on May 10, 1988.

	DATA
	.align	8
constant:
two52	= 0x00
	.word	0x43300000,0x0		!  2**52
mtwo52	= 0x08
	.word	0xc3300000,0x0		!  -2**52
half	= 0x10
	.word	0x3fe00000,0x0		!  0.5
mhalf	= 0x18
	.word	0xbfe00000,0x0		!  -0.5
zero	= 0x20
	.word	0x0,0x0			!  0.0
mzero	= 0x28
	.word	0x80000000,0x0		!  -0.0
one	= 0x30
	.word	0x3ff00000,0x0		!  1.0
!
! variable using fp 
x	= -0x8
tmp	= -0x10

! input i0=high x , i1 = low x
	TEXT

	ENTRY(ceil)
	save	%sp,-128,%sp
	set	constant,%l0
	sethi	%hi(0x80000000),%l1
	andn	%i0,%l1,%i2
	sethi	%hi(0x43300000),%l4
	cmp	%i2,%l4
	bl,a	1f
	tst	%i0
    ! return x if x>=2^52
	std	%i0,[%fp+x]
	ldd	[%fp+x],%f0
	ldd	[%l0+zero],%f2
	faddd	%f0,%f2,%f0
	ba	ceil_return
	nop
1:
	bge,a	1f
	ldd	[%l0+two52],%f2
	ldd	[%l0+mtwo52],%f2
1:
	std	%i0,[%fp+x]
	ldd	[%fp+x],%f4		! f4 = w = x
	faddd	%f4,%f2,%f0		! f0 = w+L, L=sign(x)*2^52
	fsubd	%f0,%f2,%f0		! f0 = t = (w+L) - L
	and	%i0,%l1,%l5		! l5 = sign bit of x
	fcmpd	%f0,%f4
	nop
	nop
	fbge	2f
	nop
	ldd	[%l0+one],%f4
	faddd	%f0,%f4,%f0		! add one if t < x
2:
	st	%f0,[%fp+x]
	ld	[%fp+x],%l4
	andn	%l4,%l1,%l4
	or	%l5,%l4,%l4
	st	%l4,[%fp+x]
	ld	[%fp+x],%f0
ceil_return:
	ret
	restore

	SET_SIZE(ceil)

	ENTRY(floor)
	save	%sp,-128,%sp
	set	constant,%l0
	sethi	%hi(0x80000000),%l1
	andn	%i0,%l1,%i2
	sethi	%hi(0x43300000),%l4
	cmp	%i2,%l4
	bl,a	1f
	tst	%i0
    ! return x if x>=2^52
	std	%i0,[%fp+x]
	ldd	[%fp+x],%f0
	ldd	[%l0+zero],%f2
	faddd	%f0,%f2,%f0
	ba	floor_return
	nop
1:
	bge,a	1f
	ldd	[%l0+two52],%f2
	ldd	[%l0+mtwo52],%f2
1:
	std	%i0,[%fp+x]
	ldd	[%fp+x],%f4		! f4 = w = x
	faddd	%f4,%f2,%f0		! f0 = w+L, L=sign(x)*2^52
	fsubd	%f0,%f2,%f0		! f0 = t = (w+L) - L
	and	%i0,%l1,%l5		! l5 = sign bit of x
	fcmpd	%f0,%f4
	nop
	nop
	fble	2f
	nop
	ldd	[%l0+one],%f4
	fsubd	%f0,%f4,%f0		! subtract one if x < t
2:
	st	%f0,[%fp+x]
	ld	[%fp+x],%l4
	andn	%l4,%l1,%l4
	or	%l5,%l4,%l4
	st	%l4,[%fp+x]
	ld	[%fp+x],%f0
floor_return:
	ret
	restore

	SET_SIZE(floor)
