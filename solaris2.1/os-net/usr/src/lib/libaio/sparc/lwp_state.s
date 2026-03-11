#ident	"@(#)lwp_state.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"

/*
 * lwpid_t
 * lwp_setstate (void *)
 *
 */
	SYSCALL(lwp_setprivate)
	RET
	SET_SIZE(lwp_setprivate)

/*
 * void
 * lwp_getstate(lwpid)
 *	lwp_id_t lwpid;
 */
	SYSCALL(lwp_getprivate)
	RET
	SET_SIZE(lwp_getprivate)

