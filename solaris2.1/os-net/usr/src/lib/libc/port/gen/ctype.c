/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ctype.c	1.9	92/07/14 SMI"	/* SVr4.0 1.13	*/

#ifdef __STDC__
	#pragma weak setchrclass = _setchrclass
#endif
#include "synonyms.h"
#include <locale.h>

int
setchrclass(ccname)
#ifdef __STDC__
const char *ccname;
#else
char *ccname;
#endif
{
	if (ccname == 0)
		ccname = "";
	if (setlocale(LC_CTYPE, ccname) == NULL)
		return(-1);
	return(0);
}
