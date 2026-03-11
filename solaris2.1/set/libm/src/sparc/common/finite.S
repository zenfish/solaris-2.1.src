#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(finite,function)
#include "libm_synonyms.h"

	SET_FILE("finite.S")

	DATA
	.asciz	"@(#)finite.S 1.8 92/01/24 SMI"

!	Copyright (c) 1990 by Sun Microsystems, Inc.

!	finite(x)	return TRUE(=1) if x is finite, 
!			else return FALSE(=0)

	TEXT
	ENTRY(finite)
	sethi	%hi(0x7ff00000),%o1	! o1 = 0x7ff00000
	and	%o1,%o0,%o0		! o0 = bias exponent of x
	cmp	%o0,%o1
	bne,a	1f			! goto 1f if finite
	mov	1,%o0
	mov	0,%o0
1:	retl
	nop

	SET_SIZE(finite)
