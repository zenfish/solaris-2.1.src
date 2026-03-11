/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)des_crypt.c	1.7	92/12/14 SMI"
/*	From:	SVr4.0	libcrypt_x:des_crypt.c	1.6		*/

#ifdef __STDC__
	#pragma weak des_crypt = _des_crypt
	#pragma weak des_encrypt = _des_encrypt
	#pragma weak des_setkey = _des_setkey
#endif
#include "synonyms.h"

#if INTERNATIONAL
#include 	<errno.h>
#endif

/*LINTLIBRARY*/

void
des_setkey(key)
/*const*/ char	*key;
{
}


void
des_encrypt(block, edflag)
char	*block;
int	edflag;
{
}

char *
des_crypt(pw, salt)
/*const*/ char	*pw, *salt;
{
}
