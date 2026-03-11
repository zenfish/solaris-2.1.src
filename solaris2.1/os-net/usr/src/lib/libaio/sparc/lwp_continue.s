#ident	"@(#)lwp_continue.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * void
 * lwp_continue (lwpid)
 *	lwp_id_t lwpid;
 */
	.file "lwp_continue.s"

	ENTRY(lwp_continue);
	SYSTRAP(lwp_continue)
	RET
	SET_SIZE(lwp_continue)
