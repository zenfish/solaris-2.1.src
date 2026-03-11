/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)des_soft_export.c	1.2	92/07/14 SMI"

#if !defined(lint) && defined(SCCSIDS)
static char sccsid[] = "@(#)des_soft_export.c 1.3 92/04/20 Copyr 1992 Sun Micro";
#endif

/*
 * THESE ARE DUMMY ENCRYPTION ROUTINES.  THIS FILE TO BE USED FOR
 * EXPORT PURPOSES ONLY.  IN THE REGULAR BUILD, THIS HAS NO IMPACT
 * BECAUSE IT USES THE REGULAR des_soft.c FILE AND NOT THIS FILE.
 */

/*
 * Add odd parity to low bit of 8 byte key
 */
void
des_setparity(p)
	char *p;
{

}
