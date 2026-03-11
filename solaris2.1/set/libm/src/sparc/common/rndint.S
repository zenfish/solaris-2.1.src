#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(aint,function)
LIBM_ANSI_PRAGMA_WEAK(anint,function)
LIBM_ANSI_PRAGMA_WEAK(irint,function)
LIBM_ANSI_PRAGMA_WEAK(nint,function)
#include "libm_synonyms.h"

	SET_FILE("rndint.S")

	DATA
	.asciz	"@(#)rndint.S 1.10 92/01/24 SMI"

!	Copyright (c) 1990 by Sun Microsystems, Inc.

!double	aint(x)		truncate x to integral.
!double	anint(x)	truncate sign(x)*(|x|+0.5) to integal. 
!int	irint(x)	round x to integer according to the prevailing RD.
!int	nint(x)		truncate sign(x)*(|x|+0.5) to integer. 
!All function except nint(x) preserve sign, including signed zero.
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

	ENTRY(aint)
	save	%sp,-128,%sp
	set	constant,%l0
	sethi	%hi(0x80000000),%l1
	andn	%i0,%l1,%i2
	sethi	%hi(0x43300000),%l4
	cmp	%i2,%l4
	bl,a	1f
	ldd	[%l0+two52],%f2
    ! return x if x>=2^52
	std	%i0,[%fp+x]
	ldd	[%fp+x],%f0
	ldd	[%l0+zero],%f2
	faddd	%f0,%f2,%f0
	ba	aint_return
	nop
1:
	st	%i2,[%fp+x]
	st	%i1,[%fp+x+4]
	ldd	[%fp+x],%f4		! f4 = w = |x|
	faddd	%f4,%f2,%f0		! f0 = w+L, L=2^52
	fsubd	%f0,%f2,%f0		! f0 = t = (w+L) - L
	and	%i0,%l1,%l5		! l5 = sign bit of x
	fcmpd	%f0,%f4
	nop
	nop
	fble	2f
	nop
	ldd	[%l0+one],%f4
	fsubd	%f0,%f4,%f0		! subtract one if t > w
2:
	st	%f0,[%fp+x]
	ld	[%fp+x],%l4
	andn	%l4,%l1,%l4
	or	%l5,%l4,%l4
	st	%l4,[%fp+x]
	ld	[%fp+x],%f0
aint_return:
	ret
	restore

	SET_SIZE(aint)

	ENTRY(anint)
	save	%sp,-128,%sp
	set	constant,%l0
	sethi	%hi(0x80000000),%l1
	andn	%i0,%l1,%i2
	sethi	%hi(0x43300000),%l4
	cmp	%i2,%l4
	bl,a	1f
	ldd	[%l0+two52],%f2
    ! return x if x>=2^52
	std	%i0,[%fp+x]
	ldd	[%fp+x],%f0
	ldd	[%l0+zero],%f2
	faddd	%f0,%f2,%f0
	ba	anint_return
	nop
1:
	st	%i2,[%fp+x]
	st	%i1,[%fp+x+4]
	ldd	[%fp+x],%f4		! f4 = w = |x|
	faddd	%f4,%f2,%f0		! f0 = w+L, L=2^52
	fsubd	%f0,%f2,%f0		! f0 = t = (w+L) - L
	and	%i0,%l1,%l5		! l5 = sign bit of x
	fcmpd	%f0,%f4
	nop
	nop
	fbe	2f
	nop
	fsubd	%f0,%f4,%f6		! f6 = z = t - w
	ldd	[%l0+half],%f8
	ldd	[%l0+one],%f4
	fcmpd	%f6,%f8			! 
	nop
	nop
	fbg,a	2f
	fsubd	%f0,%f4,%f0		! subtract one if z > 0.5
	ldd	[%l0+mhalf],%f8
	fcmpd	%f6,%f8
	nop
	nop
	fble,a	2f
	faddd	%f0,%f4,%f0
2:
	st	%f0,[%fp+x]
	ld	[%fp+x],%l4
	andn	%l4,%l1,%l4
	or	%l5,%l4,%l4
	st	%l4,[%fp+x]
	ld	[%fp+x],%f0
anint_return:
	ret
	restore

	SET_SIZE(anint)

! irint:
!
! Use (int)rint(x) if
! -2147483648.5 <= x  <  2147483647.5	if RD=fp_nearest
! -2147483649.0 <  x  <  2147483648.0	if RD=fp_tozero
! -2147483649.0 <  x  <= 2147483647.0	if RD=fp_positive
! -2147483648.0 <= x  <  2147483648.0	if RD=fp_negative
! else
!	invalid and return 7fffffff if x > 0, else 80000000.
!
! 2147483647.0: 41DFFFFF FFC00000
! 2147483648.0: 41E00000 00000000
! 2147483648.5: 41E00000 00100000
! 2147483649.0: 41E00000 00200000
!
! For simplification, change all bound to be attainable bound
!
! C1E00000 00100001 < x  < 41DFFFFF FFE00000   if RD=fp_nearest
! C1E00000 00200000 < x  < 41E00000 00000000   if RD=fp_tozero
! C1E00000 00200000 < x  < 41DFFFFF FFC00001   if RD=fp_positive
! C1E00000 00000001 < x  < 41E00000 00000000   if RD=fp_negative
!
! or, if x >= 0
! x  < 41DFFFFF FFE00000   if RD=fp_nearest
! x  < 41E00000 00000000   if RD=fp_tozero
! x  < 41DFFFFF FFC00001   if RD=fp_positive
! x  < 41E00000 00000000   if RD=fp_negative
! else (unsigned comparison)
! x  < C1E00000 00100001   if RD=fp_nearest
! x  < C1E00000 00200000   if RD=fp_tozero
! x  < C1E00000 00200000   if RD=fp_positive
! x  < C1E00000 00000001   if RD=fp_negative
!
!
	.data
	.align	8
irintdata:
	.word 0x41DFFFFF, 0xFFE00000   ! if x>=0 & RD=0 fp_nearest	
	.word 0x41E00000, 0x00000000   ! if x>=0 & RD=1 fp_tozero
	.word 0x41DFFFFF, 0xFFC00001   ! if x>=0 & RD=2 fp_positive
	.word 0x41E00000, 0x00000000   ! if x>=0 & RD=3 fp_negative
	.word 0xC1E00000, 0x00100001   ! if x<0  & RD=0 fp_nearest
	.word 0xC1E00000, 0x00200000   ! if x<0  & RD=1 fp_tozero
	.word 0xC1E00000, 0x00200000   ! if x<0  & RD=2 fp_positive
	.word 0xC1E00000, 0x00000001   ! if x<0  & RD=3 fp_negative

	.text
	ENTRY(irint)
	save	%sp,-128,%sp
	st	%fsr,[%fp+tmp]
	ld	[%fp+tmp],%o0
	srl	%o0,30,%o0	! get rounding direction, r0=rd
	sll	%o0,3,%o0	! 8*rd
	srl	%i0,31,%o4	! o4 = signbit
	sll	%o4,5,%o1	! 32*signbit
	add	%o0,%o1,%o0	! 32*signbit+8*rd
	set	irintdata,%o1
	ldd	[%o1+%o0],%o2	! o2 = H(boundary), o3 = L(boundary)
	sra	%i0,31,%o4
	set	0x7fffffff,%o5
	xor	%o4,%o5,%o4	! o4= 7fffffff if x>0, else 80000000
	cmp	%i0,%o2
	bgu,a	2f
	mov	%o4,%i0
	blu	1f
	cmp	%i1,%o3
	bgeu,a	2f
	mov	%o4,%i0
1: ! return (int)rint(x)
	mov	%i0,%o0
	call	NAME(rint)
	mov	%i1,%o1
	fdtoi	%f0,%f0
	st	%f0,[%fp+tmp]
	ba	3f
	ld	[%fp+tmp],%i0
2: ! generate invalid signal
	st	%o5,[%fp+tmp]
	ld	[%fp+tmp],%f0
	fstoi	%f0,%f0
3: 	ret
	restore

	SET_SIZE(irint)

	ENTRY(nint)
	save	%sp,-128,%sp
	sethi	%hi(0x00100000),%o1
	sethi	%hi(0x80000000),%o4
	tst	%i0
	bl,a	1f
	sethi	%hi(0xc1e00000),%o0		! x<0
    ! x > 0
	set	0x41dfffff,%o0
	sethi	%hi(0xffe00000),%o1
	xor	%o4,-1,%o4
1:
	cmp	%i0,%o0
	bgu,a	2f
	mov	%o4,%i0
	blu	1f
	cmp	%i1,%o1
	bgeu,a	2f
	mov	%o4,%i0
1:
	mov	%i0,%o0
	call	NAME(anint)
	mov	%i1,%o1
	fdtoi	%f0,%f0
	st	%f0,[%fp+tmp]
	ba	3f
	ld	[%fp+tmp],%i0
2:
	sethi	%hi(0x7ff00000),%o4	! set invalid signal
	st	%o4,[%fp+tmp]
	ld	[%fp+tmp],%f0
	fstoi	%f0,%f0
3:
	ret
	restore

	SET_SIZE(nint)
