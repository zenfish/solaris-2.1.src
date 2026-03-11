/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)machaudit.c	1.4	92/07/14 SMI"	/* SVR4 6.2/18.2 */

#include "globals.h"
#include "machdep.h"

/*
 * Test relocation type.  Return 1 if type is ok.
 */
int
RelocTypeOK(type)
	Word	type;
{
#ifdef AUDIT
	if ((type < 0) || (type >= R_SPARC_NUM))
		return (0);	/* Bad relocation type.	*/
#endif /*AUDIT*/
	return (1);		/* Good relocation type. */
}
