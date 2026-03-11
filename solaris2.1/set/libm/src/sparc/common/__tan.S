#include "libm.h"
#include "libm_synonyms.h"

	SET_FILE("__tan.S")

 	DATA
	.asciz	"@(#)__tan.S 1.9 92/01/24 SMI"

! Copyright (c) 1989 by Sun Microsystems, Inc.
!
! double __k_tan(x,y,k)
! IEEE Double precision tangent functions on [-pi/4,pi/4]
! if k=0, tan(x+y), else 1/tan(x+y)
!
! Algorithm: Table look up algorithm, see libm/C/__tan.c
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
qq1=0x18	
	.word   0xbfdfffff,0xffff6328
qq2=0x20	
	.word   0x3fa55551,0x5f7acf0c
t1 =0x28
        .word   0x3fd55555,0x55555526
t2 =0x30
        .word   0x3fc11111,0x111239fa
t3 =0x38    
        .word   0x3faba1ba,0x16d5e0be
t4 =0x40    
        .word   0x3f9664f9,0x16ac0a28
t5 =0x48    
        .word   0x3f8224b3,0xcfd6cedc
t6 =0x50    
        .word   0x3f6e745d,0x4523fa96
negone=0x58
	.word   0xbff00000,0x0



	TEXT
	ENTRY(__k_tan)
	save	%sp,-0xc0,%sp
	std	%i0,[%fp-8]
	sethi	%hi(0x80000000),%l5	! %l5 = 0x80000000
	andn	%i0,%l5,%l1		! l1 = |x|
	ldd	[%fp-8],%f0		! f0 = x
	set	constant,%l0		! l0 = constant
	set	0x3fc40000,%l2
	cmp	%l1,%l2
	bge	3f
	sethi	%hi(0x3e400000),%l2
 	cmp	%l1,%l2
	bge,a	1f
	fmuld	%f0,%f0,%f2		! f2 = z = x*x
    ! tiny x, return x with inexact if x != 0
	ba	__tan_return1
	fdtoi	%f0,%f4
1:  
	set	0x3f200000,%l2
	cmp	%l1,%l2
	bl,a	2f
	ldd	[%l0+t2],%f10		! t = z*(t1+z*t2);
    ! t = z*(t1+z*(t2+z*(t3+z*(t4+z*(t5+z*t6)))));
	ldd	[%l0+t6],%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+t5],%f8
	faddd	%f8,%f10,%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+t4],%f8
	faddd	%f8,%f10,%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+t3],%f8
	faddd	%f8,%f10,%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+t2],%f6
	faddd	%f6,%f10,%f10
2:
	fmuld	%f2,%f10,%f10
	ldd	[%l0+t1],%f8
	faddd	%f8,%f10,%f10
	std	%i2,[%fp-16]		! storing y from input
	fmuld	%f2,%f10,%f10		! t = z*(t1+...)
	andncc	%i2,%l5,%g0		! to see if y = 0
	fmuld	%f0,%f10,%f10		! x*t
	be,a	__tan_return1		! y=0,  return x+x*t
	faddd	%f0,%f10,%f0
	ldd	[%fp-16],%f4		! y!=0, return x+(y+x*t)
	faddd	%f4,%f10,%f10
	ba	__tan_return1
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
	set	NAME(_TBL_tan_hi),%o2
	ldd	[%l0+qq2],%f10
	fmuld	%f2,%f10,%f10
	ldd	[%l0+qq1],%f8
	faddd	%f8,%f10,%f10
	set	NAME(_TBL_tan_lo),%o3
	fmuld	%f2,%f10,%f10		! f10 = t = z*(qq1+z*qq2)
	ldd	[%l0+pp2],%f14
	fmuld	%f2,%f14,%f14
	ldd	[%l0+pp1],%f12
	faddd	%f12,%f14,%f14
	fmuld	%f2,%f14,%f14
	ldd	[%l0+one],%f6
	faddd	%f6,%f14,%f14
	ldd	[%o2+%o1],%f8		! f8 = a = _TBL_tan_hi[i]
	fmuld	%f0,%f14,%f14		! f14 = s = x*(one+z*(pp1+z*pp2))
	tst	%i4
	be,a	5f
	fmuld	%f8,%f14,%f20		! f20 = w  = a*s
    ! k!=0, return -1/tan
	fmuld	%f8,%f10,%f20		! f20 = a*t
	faddd	%f14,%f20,%f20		! f20 = w = s+a*t
	ldd	[%o3+%o1],%f6		! f6 = _TBL_tan_lo[i]
	faddd	%f6,%f20,%f20		! f20 = c 
	fmuld	%f8,%f14,%f22
	fsubd	%f22,%f10,%f22
	ldd	[%l0+one],%f24
	fsubd	%f24,%f22,%f22		! f22 = (one-(a*s-t))
	tst	%i0
	bl,a	1f
	faddd	%f8,%f20,%f6
	fnegs	%f8,%f8
	fsubd	%f8,%f20,%f6
1:	ba	__tan_return
	fdivd	%f22,%f6,%f0
5:   ! f20 = w = a*s, f10 = t, f8 = a, f14 = s
	fsubd	%f20,%f10,%f18		! f18 = w-t
	fmuld	%f8,%f20,%f22
	faddd	%f14,%f22,%f22		! f22 = s+a*w
	ldd	[%l0+one],%f16
	fsubd	%f16,%f18,%f18		! f18 = one - (w - t)
	ldd	[%o3+%o1],%f6		! _TBL_tan_lo
	fdivd	%f22,%f18,%f18
	faddd	%f6,%f18,%f18
	tst	%i0
	bge,a	__tan_return
	faddd	%f8,%f18,%f0
	fnegs	%f8,%f8
	fsubd	%f8,%f18,%f0
__tan_return:
	ret
	restore
__tan_return1:				! return (k==0)? w: -one/w;
	tst	%i4
	be	__tan_return
	nop
	ldd	[%l0+negone],%f2
	ba	__tan_return
	fdivd	%f2,%f0,%f0

	SET_SIZE(__k_tan)
