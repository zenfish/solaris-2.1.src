#ident	"@(#)lwp_mutex_enter.s	1.7	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include <sys/errno.h>
#include "SYS.h"
/*
 * void
 * lwp_mutex_enter (mp, errno)
 *	mutex_t *mp;
 *	int *errno;
 */
	.file "lwp_mutex_enter.s"

	SYSREENTRY(__lwp_mutex_lock)
	SYSTRAP(lwp_mutex_lock)
	bcc	1f
	cmp	 %o0, ERESTART
	be,a	.restart___lwp_mutex_lock
	ld	[%sp+68], %o0 
	cmp	%o0, EINTR
	be,a	.restart___lwp_mutex_lock
	ld	[%sp+68], %o0
	nop
	st	%o0, [%o1] 
	mov	-1, %o0
1:
	RET
	SET_SIZE(__lwp_mutex_lock)
