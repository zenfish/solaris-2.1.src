#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(isnan,function)
#include "libm_synonyms.h"

	SET_FILE("isnan.S")

	DATA
	.asciz	"@(#)isnan.S 1.8 92/01/24 SMI"

!	Copyright (c) 1990 by Sun Microsystems, Inc.

!
! IEEE supported functions
!	isnan(x)	return TRUE(=1) if x is NaN, 
!			else return FALSE(=0)
! Code by K.C. Ng, Oct 30, 1986, revised on May 11, 1988.
!

	TEXT

	ENTRY(isnan)
	sethi	%hi(0x7ff00000),%o3	! o3 = 0x7ff00000
	and	%o3,%o0,%o2		! o2 = bias exponent of x
	cmp	%o2,%o3
	bne,a	1f
	mov	0,%o0
    ! x is either a NaN or an INF
	sethi	%hi(0xfff00000),%o3	! o3 = 0xfff00000
	andn	%o0,%o3,%o0		! mask off x's sign and 
					! exponent bits
	orcc	%o0,%o1,%g0		! see if the mantissa of 
					! x is zero
	be,a	1f			! x is INF,return 0(FALSE)
	mov	0,%o0
	mov	1,%o0
1:	retl
	nop

	SET_SIZE(isnan)
