#ident	"@(#)aio_kill.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"
/*
 * int
 * aio_kill (pid, sig)
 *	int pid;
 *	int sig;
 */
	.file "aio_kill.s"

	ENTRY(aio_kill)
	SYSTRAP(kill)
	bcc	1f;
	nop;
	st	%o0, [%o2]
	mov	-1, %o0
1:
	RET
	SET_SIZE(aio_kill)
