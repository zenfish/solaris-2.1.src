#ident "@(#)pv_encdec.c	1.3 91/07/06 LIBFOLIO SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

/*
 * pv_encode_decode.c  --  Create and decode encryption keys for Printer
 *                         Validation (pv) file.
 */

#include <stdio.h>
#include "npsecurity.h"
#include "nplicense.h"
#include "font_prot.h"

/* External */
extern PSTR		pbuf;

/* Function declarations */
char	*pv_encode();

int
pv_decode(pbuf, passwd)
char	*pbuf;
char	*passwd;
{
	int		error;
	char	*options;
	PPSTR	final_flist;

	if ((error = _pv_decode_1(sls_get_host_id(), passwd, &options)) != SLS_PASSWORD_OK)
	{
		/* failed license assurance check: stop here */
		if (error == SLS_PASSWORD_EXPIRED)
			return (error);
		else
			return (SLS_PASSWORD_CORRUPTED);
	}
	/* see if user screwed with pv file */
	else if (checksum(pbuf) != (int)(strtol(options, (char **)NULL, 16) - SLS_PRIME))
		return (SLS_PASSWORD_CORRUPTED);
	else
		return (SLS_PASSWORD_OK);
}

char *
pv_encode(pv_buf, unique_id)
char	*pv_buf;
char	*unique_id;
{
	static char	pw_buf[256];
	char		buffer[256], sumbuf[256];
	char		*p, *strchr(), *retchar;
	int			pw_len;

	/* First, get checksum of pv file */
	/*   then, add in a prime number  */
	sprintf(sumbuf, "%X", checksum(pv_buf) + SLS_PRIME);

	/* now, make the encrypted part */
	p = buffer;
	*p++ = time(0) % 26 + 'A';      /* add "perturbation" char */
	_sls_make_encrypted_key(p, SLS_PRODUCT, unique_id);
	p = strchr(p, '\0');

	/* add the date to the string */
	_sls_make_encrypted_date(MONTH, DAY, YEAR, p);
	p = strchr(p, '\0');

	/* add the checksum of the file to the final string to be encrypted */
	strcat(p, sumbuf);
	p[strlen(sumbuf) + 1] = '\0';
	p = strchr(p, '\0');

	/* the length of the encoded password should be the same as the
	 * length of the cleartext EXCEPT for those parts of the options
	 * that aren't alphanumeric
	 */
	pw_len = strlen(buffer);
	if(pw_len < PW_LEN)
		pw_len = PW_LEN;

	/* encrypt the password, and place it on the end of the unencrypted
	 * part.
	 */
	if (_sls_encode(buffer, SLS_VERSION, SLS_DECODE_KEY,
			SLS_DECODE_KEY_LEN, pw_len, pw_buf) == -1)
		retchar = NULL;			/* error occured, password no good */
	else
		retchar = pw_buf;			/* give them back the password */

	return (retchar);
}

static int
_pv_decode_1(unique_id, line, options)
char	*unique_id;
char	*line;
char	**options;
{
	int error_code;

	error_code = sls_check_line(SLS_PRODUCT, unique_id, line, SLS_VERSION,
					SLS_DECODE_KEY, SLS_DECODE_KEY_LEN, options);

	return (error_code);
}
