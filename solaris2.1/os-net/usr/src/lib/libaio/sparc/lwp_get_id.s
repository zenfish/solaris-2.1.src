#ident	"@(#)lwp_get_id.s	1.3	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * lwp_id_t
 * lwp_get_id ()
 */
	.file "lwp_get_id.s"

	SYSCALL(lwp_self)
	RET
	SET_SIZE(lwp_self)
