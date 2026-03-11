#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(tan,function)
#include "libm_synonyms.h"

	SET_FILE("tan.S")

 	DATA
	.asciz	"@(#)tan.S 1.9 92/01/24 SMI"

! Copyright (c) 1989 by Sun Microsystems, Inc.
!
! double tan(x)
! IEEE Double precision tangent functions on sparc
!
! Algorithm: Table look up algorithm, see libm/C/tan.c
!

	DATA

	TEXT
	ENTRY(tan)
	save	%sp,-0xc0,%sp
	sethi	%hi(0x80000000),%l0
	andn	%i0,%l0,%l1
	set	0x3fe921fb,%l2
	cmp	%l1,%l2
	mov	%i0,%o0
	bg	2f
	mov	%i1,%o1
    ! |x| ~< pi/4
	mov	0,%o4
	mov	%g0,%o2
	call	NAME(__k_tan)
	mov	%g0,%o3
tan_return:
	ret
	restore
2:
	sethi	%hi(0x7ff00000),%l0
	cmp	%l1,%l0
	bl	3f
	add	%fp,-16,%o2		! fp-16,fp-8 = y[0],y[1]
    ! NaN
	std	%i0,[%fp-8]
	ldd	[%fp-8],%f0
	ba	tan_return
	fsubd	%f0,%f0,%f0
3:
    ! argument reduction
	call	NAME(__rem_pio2)
	nop
	and	%o0,1,%o4
	ldd	[%fp-16],%o0
	call	NAME(__k_tan)
	ldd	[%fp-8],%o2
	ba	tan_return
	nop

	SET_SIZE(tan)
