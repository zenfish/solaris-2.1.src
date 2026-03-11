.ident	"@(#)lock.s	1.3	92/07/14 SMI"

#include <sys/asm_linkage.h>


/*
 * lock_try(lp)
 *	- returns non-zero on success.
 *	- doesn't block interrupts so don't use this to spin on a lock.
 */
	ENTRY(_lock_try)
	ldstub	[%o0], %o1		! try to set lock, get value in %o1
	retl
	xor	%o1, 0xff, %o0		! delay - return non-zero if success
	SET_SIZE(_lock_try)

/*
 * lock_clear(lp)
 *	- unlock lock without changing interrupt priority level.
 */
	ENTRY(_lock_clear)
	retl
	clrb	[%o0]
	SET_SIZE(_lock_clear)
