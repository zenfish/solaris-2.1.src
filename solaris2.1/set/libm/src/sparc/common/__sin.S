#include "libm.h"
#include "libm_synonyms.h"

	SET_FILE("__sin.S")

 	DATA
	.asciz	"@(#)__sin.S 1.9 92/01/24 SMI"

! Copyright (c) 1989 by Sun Microsystems, Inc.
!
! double __k_sin(x,y)
! IEEE Double precision sine functions on [-pi/4,pi/4]
!
! Algorithm: Table look up algorithm, see libm/C/__sin.c
!

	DATA
	.align	8
constant:
one=0
	.word   0x3ff00000,0x0
pp1=0x8	
	.word   0xbfc55555,0x5551fc28
pp2=0x10	
	.word   0x3f811107,0x62eacc9d
p1 =0x18	
	.word   0xbfc55555,0x555554d0
p2 =0x20	
	.word   0x3f811111,0x1108c703
p3 =0x28	
	.word   0xbf2a019f,0x75ee4be1
p4 =0x30	
	.word   0x3ec718e3,0xa6972785
qq1=0x38	
	.word   0xbfdfffff,0xffff6328
qq2=0x40	
	.word   0x3fa55551,0x5f7acf0c


	TEXT
	ENTRY(__k_sin)
	save	%sp,-0xc0,%sp
	std	%i0,[%fp-8]
	sethi	%hi(0x80000000),%l5	! %l5 = 0x80000000
	andn	%i0,%l5,%l1		! l1 = |x|
	ldd	[%fp-8],%f0		! f0 = x
	set	constant,%l0		! l0 = constant
	set	0x3fc90000,%l2
	cmp	%l1,%l2
	bge	3f
	sethi	%hi(0x3e400000),%l2
 	cmp	%l1,%l2
	bge,a	1f
	fmuld	%f0,%f0,%f2		! f2 = z = x*x
    ! tiny x, return x with inexact if x != 0
	ba	__sin_return
	fdtoi	%f0,%f4
1:  
	set	0x3f200000,%l2
	cmp	%l1,%l2
	bl,a	2f
	ldd	[%l0+p2],%f10		! t = z*(p1+z*p2);
	ldd	[%l0+p4],%f10
    ! t = z*(p1+z*(p2+z*(p3+z*p4)));
	fmuld	%f2,%f10,%f10
	ldd	[%l0+p3],%f8
	faddd	%f8,%f10,%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+p2],%f6
	faddd	%f6,%f10,%f10
2:
	fmuld	%f2,%f10,%f10
	ldd	[%l0+p1],%f8
	faddd	%f8,%f10,%f10
	std	%i2,[%fp-16]		! storing y from input
	fmuld	%f2,%f10,%f10		! t = z*(p1+...)
	andncc	%i2,%l5,%g0		! to see if y = 0
	fmuld	%f0,%f10,%f10		! x*t
	be,a	__sin_return		! y=0,  return x+x*t
	faddd	%f0,%f10,%f0
	ldd	[%fp-16],%f4		! y!=0, return x+(y+x*t)
	faddd	%f4,%f10,%f10
	ba	__sin_return
	faddd	%f0,%f10,%f0
3:  ! table look up 
	set	0x4000,%o0
	add	%l1,%o0,%o0
	set	0x7fff8000,%o1
	and	%o1,%o0,%o0		! o0 = j = (ix+0x4000)&0x7fff8000
	st	%g0,[%fp-20]
	st	%o0,[%fp-24]
	set	0x3fc40000,%o1
	ldd	[%fp-24],%f4		! f4 = t
	sub	%o0,%o1,%o1
	srl	%o1,12,%o1		! o1 = 8*((j-0x3fc40000)>>15)
	fabss	%f0,%f0
	andncc	%i2,%l5,%g0		! to see if y = 0
	be	4f
	fsubd	%f0,%f4,%f0
	std	%i2,[%fp-16]
	ldd	[%fp-16],%f4
	tst	%i0
	bge,a	4f
	faddd	%f0,%f4,%f0
	fsubd	%f0,%f4,%f0
4:
	fmuld	%f0,%f0,%f2		! f2 = z = x*x
	set	NAME(_TBL_sin_hi),%o2
	ldd	[%l0+qq2],%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+qq1],%f8
	faddd	%f8,%f10,%f10
	set	NAME(_TBL_sin_lo),%o3
	fmuld	%f2,%f10,%f10		! f10 = t = z*(qq1+z*qq2)
	ldd	[%l0+pp2],%f14
	fmuld	%f2,%f14,%f14
	ldd	[%l0+pp1],%f12
	faddd	%f12,%f14,%f14
	set	NAME(_TBL_cos_hi),%o4
	fmuld	%f2,%f14,%f14
	ldd	[%l0+one],%f6
	faddd	%f6,%f14,%f14
	ldd	[%o2+%o1],%f8		! f8 = a = _TBL_sin_hi[i]
	fmuld	%f0,%f14,%f14		! f14 = w = x*(one+z*(pp1+z*pp2))
	fmuld	%f8,%f10,%f10		! f10 = a*t
	ldd	[%o4+%o1],%f6		! f6 = _TBL_cos_hi[i]
	fmuld	%f6,%f14,%f14		! f14 = _TBL_cos_hi[i]*w
	faddd	%f14,%f10,%f10
	ldd	[%o3+%o1],%f12
	faddd	%f12,%f10,%f10
	tst	%i0
	bge,a	__sin_return
	faddd	%f8,%f10,%f0
	fnegs	%f8,%f8
	fsubd	%f8,%f10,%f0
__sin_return:
	ret
	restore

	SET_SIZE(__k_sin)
