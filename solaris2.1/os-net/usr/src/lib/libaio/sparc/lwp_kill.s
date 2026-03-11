#ident	"@(#)lwp_kill.s	1.4	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * int
 * lwp_kill (lwpid, sig)
 *	lwp_id_t lwpid;
 *	int sig;
 */
	.file "lwp_kill.s"

	SYSCALL(lwp_kill)
	RET
	SET_SIZE(lwp_kill)
