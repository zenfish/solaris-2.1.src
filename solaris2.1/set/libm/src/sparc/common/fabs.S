#include "libm.h"
LIBM_ANSI_PRAGMA_WEAK(fabs,function)
LIBM_ANSI_PRAGMA_WEAK(copysign,function)
#include "libm_synonyms.h"

	SET_FILE("fabs.S")

	DATA
	.asciz	"@(#)fabs.S 1.14 92/01/24 SMI"
	.align	8
	TEXT

!	Copyright (c) 1988 by Sun Microsystems, Inc.

	TEXT
	ENTRY(fabs)
	sethi	%hi(0x80000000),%o2
	andn	%o0,%o2,%o0
	std	%o0,[%sp+0x48]
	retl
	ldd	[%sp+0x48],%f0

	SET_SIZE(fabs)

        ENTRY(copysign)
        sethi   %hi(0x80000000),%o3
        andn    %o0,%o3,%o0
        and     %o2,%o3,%o2
        or      %o2,%o0,%o0
        std     %o0,[%sp+0x48]
        retl
        ldd     [%sp+0x48],%f0

        SET_SIZE(copysign)
