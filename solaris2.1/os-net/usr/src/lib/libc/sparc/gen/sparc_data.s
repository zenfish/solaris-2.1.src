/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

/*	Copyright (c) 1989 by Sun Microsystems, Inc.		*/

.ident	"@(#)sparc_data.s	1.6	92/07/14 SMI"	/* SVr4.0 1.10	*/

	.file	"sparc_data.s"

#include <sys/asm_linkage.h>

	.global	errno
	.common	errno,4,4

/* the user's signal vectors					*/

	.section	".data"
	.align	4
	.global	d.vect
	.global	_siguhandler

DGDEF2(d.vect,136)		/* alias used in libc:signal.s		*/
DGDEF2(_siguhandler,136) 	/* alias used in libos:sigaction.c	*/
	.word	0,0,0,0,0,0,0,0
	.word	0,0,0,0,0,0,0,0
	.word	0,0,0,0,0,0,0,0
	.word	0,0,0,0,0,0,0,0
	.word	0,0
