/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)clearerr.c	1.6	92/07/14 SMI"	/* SVr4.0 1.3	*/

/*LINTLIBRARY*/

#include "synonyms.h"
#include <stdio.h>

#undef clearerr

void
clearerr(iop)
	FILE *iop;
{
	iop->_flag &= (unsigned char)~(_IOERR | _IOEOF);
}
