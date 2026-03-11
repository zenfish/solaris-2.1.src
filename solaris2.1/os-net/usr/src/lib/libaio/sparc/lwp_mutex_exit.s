#ident	"@(#)lwp_mutex_exit.s	1.6	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * void
 * lwp_mutex_exit (mp, errno)
 *	mutex_t *mp;
 *	int *errno;
 */
	.file "lwp_mutex_exit.s"

	ENTRY(__lwp_mutex_unlock)
	SYSTRAP(lwp_mutex_unlock)
	bcc	1f;
	nop;
	st	%o0, [%o1]
	mov	-1, %o0
1:
	RET
	SET_SIZE(__lwp_mutex_unlock)
