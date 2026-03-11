#ident	"@(#)lwp_cv_broadcast.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"

/*
 * lwp_cond_broadcast()
 */
	.file "lwp_cv_broadcast.s"

	SYSCALL(lwp_cond_broadcast)
	RET
	SET_SIZE(lwp_cond_broadcast)
