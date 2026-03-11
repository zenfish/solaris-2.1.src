/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)des_crypt_export.c	1.2	92/07/14 SMI"

#if !defined(lint) && defined(SCCSIDS)
static char sccsid[] = "@(#)des_crypt_export.c 1.5 92/04/23 Copyr 1992 Sun Micro";
#endif

/*
 * des_crypt.c, DES encryption library routines
 *
 * THESE ARE DUMMY ENCRYPTION ROUTINES.  THIS FILE TO BE USED FOR
 * EXPORT PURPOSES ONLY.  IN THE REGULAR BUILD, THIS HAS NO IMPACT
 * BECAUSE IT USES THE REGULAR des_crypt.c FILE AND NOT THIS FILE.
 */

#include	<rpc/des_crypt.h>
/*
 * CBC mode encryption
 */
cbc_crypt(key, buf, len, mode, ivec)
	char *key;
	char *buf;
	unsigned len;
	unsigned mode;
	char *ivec;
{
	return (DESERR_HWERROR);
}


/*
 * ECB mode encryption
 */
ecb_crypt(key, buf, len, mode)
	char *key;
	char *buf;
	unsigned len;
	unsigned mode;
{
	return (DESERR_HWERROR);
}
