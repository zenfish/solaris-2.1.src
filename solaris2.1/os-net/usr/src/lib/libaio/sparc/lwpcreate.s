#ident	"@(#)lwpcreate.s	1.2	92/07/14 SMI"
#include <sys/asm_linkage.h>
#include "SYS.h"

	.file "lwpcreate.s"

	ENTRY(__lwp_create)
	SYSTRAP(lwp_create)
	SYSCERROR
	RET
	SET_SIZE(__lwp_create)
