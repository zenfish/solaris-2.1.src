#ident	"@(#)lwp_cv_wait.s	1.6	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"

/*
 * int
 * lwp_cv_wait (cvp)
 */
	.file "lwp_cv_wait.s"

	ENTRY(aio_lwp_cond_wait)
	SYSTRAP(lwp_cond_wait)
	bcc	1f;
	nop;
	st	%o0, [%o3]
	mov	-1, %o0
1:
	RET
	SET_SIZE(aio_lwp_cond_wait)
