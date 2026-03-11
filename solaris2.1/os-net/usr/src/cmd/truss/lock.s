/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	Copyright (c) 1990,1991 by Sun Microsystems, Inc.	*/

#if lint
#	include <sys/types.h>
#else

.file	"lock.s"
.ident	"@(#)lock.s	1.1	91/08/28 SMI"

#	ifndef _ASM	/* for benefit of <sys/asm_linkage.h> */
#	define _ASM
#	endif
#	include <sys/asm_linkage.h>

#endif /* lint */

/*
 * int lock_try(lock_t *lp)
 *	- returns non-zero on success.
 */
#if lint
int
lock_try(lock_t *lp)
{
	*lp = 1;
	return 1;
}
#else
	ENTRY(lock_try)
	ldstub	[%o0], %o1
	retl
	xor	%o1, 0xff, %o0
	SET_SIZE(lock_try)
#endif /* lint */

/*
 * void lock_clear(lock_t *lp)
 */
#if lint
void
lock_clear(lock_t *lp)
{
	*lp = 0;
}
#else
	ENTRY(lock_clear)
	retl
	clrb	[%o0]
	SET_SIZE(lock_clear)
#endif /* lint */
