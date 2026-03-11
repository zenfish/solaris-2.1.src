#ident	"@(#)lwp_exit.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * void
 * lwp_exit()
 */
	.file "lwp_exit.s"

	ENTRY(aio_lwp_exit)
	mov 	%o0, %o1
	SYSTRAP(lwp_exit)
	bcc	1f;
	nop;
	st	%o0, [%o1]
	mov	-1, %o0
1:
	RET
	SET_SIZE(aio_lwp_exit)
