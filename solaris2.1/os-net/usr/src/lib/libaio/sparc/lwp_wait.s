#ident	"@(#)lwp_wait.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"

/*
 * lwp_wait()
 */
	.file "lwp_get_id.s"

	SYSCALL(lwp_wait)
	RET
	SET_SIZE(lwp_wait)
