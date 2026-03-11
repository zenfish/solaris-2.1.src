#include "libm.h"
#include "libm_synonyms.h"

	SET_FILE("__rem_pio2.S")

 	DATA
	.asciz	"@(#)__rem_pio2.S 1.9 92/01/24 SMI"

! Copyright (c) 1988,1990 by Sun Microsystems, Inc.
!
! int __rem_pio2(x,y)
! IEEE Double precision trig argument reduction routine
!
! Algorithm: Table look up algorithm, see libm/C/__rem_pio2.c
!

	DATA
	.align	8
constant:
zero	= 0
        .word   0x0,0x0
half	= 0x8
        .word   0x3fe00000,0x0
two24	= 0x10
        .word   0x41700000,0x0
invpio2	= 0x18
        .word   0x3fe45f30,0x6dc9c883
pio4	= 0x20
        .word   0x3fe921fb,0x54442d18
pio2	= 0x28
        .word   0x3ff921fb,0x54442d18
pio2_1	= 0x30
        .word   0x3ff921fb,0x54400000
pio2_1t	= 0x38
        .word   0x3dd0b461,0x1a626331
pio2_1t5= 0x40
        .word   0x3dd0b460,0x0
pio2_2	= 0x48
        .word   0x3dd0b461,0x1a600000
pio2_2t	= 0x50
        .word   0x3ba3198a,0x2e037073
pio2_3	= 0x58 
        .word   0x3ba3198a,0x2e000000
pio2_3t	= 0x60
        .word   0x397b839a,0x252049c1

        TEXT
	ENTRY(__rem_pio2)
	save	%sp,-0xc0,%sp
	set	0x80000000,%o0
	set	constant,%l0
	andn	%i0,%o0,%l1		! l1 = |hx|
	set	0x3fe921fb,%o0		! pi/4
	cmp	%l1,%o0
	std	%i0,[%i2]		! save x in y[0]
	bg,a	2f
	st	%l1,[%i2]		! make y[0] = |x| if x > pi/4
    !	check if |x| is really less than pi/4
	bl,a	1f
	st	%g0,[%i2+8]
	set	0x54442d18,%o0
	cmp	%i1,%o0
	bgu,a	2f
	st	%l1,[%i2]		! y=|x|
	st	%g0,[%i2+8]
1:  ! |x| <= pi/4, return y[0] = x, and  n = 0
	st	%g0,[%i2+12]
	ba	rem_return		
	mov	0,%i0
2:
	set	0x4002d97c,%o0
	cmp	%l1,%o0
	bge	notsmall
    ! |x| < 3pi/4
	mov	1,%o0			! n=+-1
	ldd	[%i2],%f0		! f0 = |x|
    ! fp_pi_infinite
	ldd	[%l0+pio2_1],%f2
	fsubd	%f0,%f2,%f4		! f4 = z = |x|-pio2_1
	set	0x3ff921fb,%o2
	cmp	%l1,%o2
	be,a	2f
	ldd	[%l0+pio2_2],%f6
    ! 33+53 bit is good enough
	ldd	[%l0+pio2_1t],%f6
	fsubd	%f4,%f6,%f18		! f18 = y[0] = z - pio2_1t
	fsubd	%f4,%f18,%f2		! 
	ba	finishup
	fsubd	%f2,%f6,%f20		! f20 = y[1]
2:
    ! near pi/2, use 33+33+53 bit pi
	fsubd	%f4,%f6,%f4		! z - pio2_2
	ldd	[%l0+pio2_2t],%f10
	fsubd	%f4,%f10,%f18		! y[0]
	fsubd	%f4,%f18,%f2		! z - y[0]
	ba	finishup
	fsubd	%f2,%f10,%f20		! f20 = y[1]
notsmall:
    ! medium range argument reduction (|x|~< 2^19*(pi/2)
	set	0x413921fb,%o0
	cmp	%l1,%o0
	bg,a	allarg			
	sethi	%hi(0x7ff00000),%o0
    ! |x| ~< 2^19*(pi/2)
	ldd	[%i2],%f0		! f0 = |x|
	ldd	[%l0+invpio2],%f2
	fmuld	%f0,%f2,%f2
	ldd	[%l0+half],%f4
	faddd	%f2,%f4,%f2		! f2 = |x|*invpio2+half
	fdtoi	%f2,%f6
	srl	%l1,20,%o1		! o1 = j = ix>>20
	fitod	%f6,%f8			! f8 = fn
	ldd	[%l0+pio2_1],%f10
	fmuld	%f8,%f10,%f10
	st	%f6,[%fp-8]		! fp-8 = n
	fsubd	%f0,%f10,%f10		! f10 = r = t - fn*pio2_1
    ! fp_pi_infinite
	ldd	[%l0+pio2_1t],%f12
	fmuld	%f8,%f12,%f12		! w = fn*pio2_1t
	fsubd	%f10,%f12,%f18		! y[0] = r - w
	st	%f18,[%i2]
	ld	[%i2],%o2
	srl	%o2,20,%o2
	and	%o2,0x7ff,%o2
	sub	%o1,%o2,%o2
	cmp	%o2,16
	ble	medfinal
	cmp	%o2,35
	bge	1f
	ldd	[%l0+pio2_2],%f16
    ! f8 = fn, f10 = r, f0 = t, f12 = w
    ! r-fn*pio2_2 may not be exact
	fmovs	%f10,%f0
	fmovs	%f11,%f1
	fmuld	%f8,%f16,%f16
	fsubd	%f0,%f16,%f10
	fsubd	%f0,%f10,%f12
	fsubd	%f12,%f16,%f12
	ldd	[%l0+pio2_2t],%f14
	fmuld	%f8,%f14,%f14
	fsubd	%f14,%f12,%f12
	ba	medfinal
	fsubd	%f10,%f12,%f18
1:
	fmuld	%f8,%f16,%f16
	fsubd	%f10,%f16,%f10
	ldd	[%l0+pio2_2t],%f14
	fmuld	%f8,%f14,%f12
	fsubd	%f10,%f12,%f18
	st	%f18,[%i2]
	ld	[%i2],%o2
	srl	%o2,20,%o2
	and	%o2,0x7ff,%o2
	sub	%o1,%o2,%o2
	cmp	%o2,49
	ble	medfinal
	cmp	%o2,68
	bge	1f
	ldd	[%l0+pio2_3],%f16
    ! f8 = fn, f10 = r, f0 = t, f12 = w
	fmovs	%f10,%f0
	fmovs	%f11,%f1
	fmuld	%f8,%f16,%f16
	fsubd	%f0,%f16,%f10
	fsubd	%f0,%f10,%f14
	fsubd	%f14,%f16,%f12
	ldd	[%l0+pio2_3t],%f4
	fmuld	%f8,%f4,%f4
	fsubd	%f4,%f12,%f12
	ba	medfinal
	fsubd	%f10,%f12,%f18
1:
	fmuld	%f8,%f16,%f16
	fsubd	%f10,%f16,%f10
	ldd	[%l0+pio2_3t],%f14
	fmuld	%f8,%f14,%f12
	ba	medfinal
	fsubd	%f10,%f12,%f18
2:
    ! fp_pi_66 and fp_pi_53
	fmuld	%f8,%f12,%f12
	fsubd	%f10,%f12,%f18
medfinal:
	fsubd	%f10,%f18,%f16
	ld	[%fp-8],%o0		! n
	ba	finishup
	fsubd	%f16,%f12,%f20

allarg:
	cmp	%l1,%o0
	bl	1f
	srl	%l1,20,%o2
	ldd	[%i2],%f0
	fsubd	%f0,%f0,%f0
	std	%f0,[%i2]
	std	%f0,[%i2+8]
	ba	rem_return
	mov	0,%i0
1:
	sub	%o2,1046,%o2
	sll	%o2,20,%o1
	sub	%l1,%o1,%o1
	st	%o1,[%i2]
	ldd	[%i2],%f0
	fdtoi	%f0,%f2
	ldd	[%l0+zero],%f22
	fitod	%f2,%f4
	fsubd	%f0,%f4,%f6
	ldd	[%l0+two24],%f8
	fmuld	%f8,%f6,%f10
	std	%f4,[%fp-32]
	fdtoi	%f10,%f2
	fitod	%f2,%f4
	fsubd	%f10,%f4,%f6
	fmuld	%f8,%f6,%f0
	std	%f4,[%fp-24]
	fcmpd	%f0,%f22
	nop
	fbne	1f
	nop
	mov	2,%o3
	fcmpd	%f4,%f22
	nop
	fbne	2f
	nop
	ba	2f
	mov	1,%o3
1:
	std	%f0,[%fp-16]
	mov	3,%o3
2:
	sub	%fp,32,%o0
	mov	%i2,%o1
	mov	2,%o4
	sethi	%hi(NAME(_TBL_ipio2_inf)),%o5
	or	%o5,%lo(NAME(_TBL_ipio2_inf)),%o5
	call	NAME(__rem_pio2m)
	nop
	tst 	%i0
	bge	rem_return
	mov	%o0,%i0
    ! negative
	sub	%g0,%o0,%i0
	ld	[%i2],%o1
	ld	[%i2+8],%o2
	sethi	%hi(0x80000000),%o3
	xor	%o1,%o3,%o1
	xor	%o2,%o3,%o2
	st	%o1,[%i2]
	ba	rem_return
	st	%o2,[%i2+8]
finishup:
	tst	%i0
	bge	1f
	mov	%o0,%i0
    ! negative 
	fnegs	%f18,%f18
	fnegs	%f20,%f20
	sub	%g0,%o0,%i0
1:
	std	%f18,[%i2]
	std	%f20,[%i2+8]
rem_return:
	ret
	restore

	SET_SIZE(__rem_pio2)
