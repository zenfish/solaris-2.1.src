/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

/*	Copyright (c) 1989 by Sun Microsystems, Inc.		*/


/* C library -- gettimeofday					*/
/* int gettimeofday (struct timeval *tp);			*/

	.file	"gettimeofday.s"

#include <sys/asm_linkage.h>

	ANSI_PRAGMA_WEAK(gettimeofday,function)

#include "SYS.h"

	SYSCALL(gettimeofday)
	RET

	SET_SIZE(gettimeofday)
