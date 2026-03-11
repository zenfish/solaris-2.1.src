#ident	"@(#)lwp_cv_signal.s	1.6	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * int
 * lwp_cond_signal (cvp, errno)
 * 	lwp_cond_var_t *cvp;
 *	int *errno; 
 */
	.file "lwp_cv_signal.s"

	ENTRY(aio_lwp_cond_signal)
	SYSTRAP(lwp_cond_signal)
	bcc	1f;
	nop;
	st	%o0, [%o1]
	mov	-1, %o0
1:
	RET
	SET_SIZE(aio_lwp_cond_signal)
