#pragma ident "@(#)sls_chkln.c	1.2 92/07/16 LIBTYPESCLR SMI"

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


/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include "nplicense.h"
#include "sls.h"

#define PV_OFFSET	7

static	char	buf[BUFSIZ];
int		sls_errno;

/* check an encrypted password */
int
sls_check_line(
	char	*fname_id,
	char	*unique_id,
	char	*line,
	int	version,
	char	decode_key[],
	int	decode_key_len,
	char	**options)

{
	char	tmp[BUFSIZ];
	char	*p;
	
	if(version != 1) {
		return(sls_errno = SLS_VERSION_NOT_SUPPORTED);
	}

	_sls_decode(line, version, decode_key, decode_key_len, buf);
	
	p = &buf[1];	/* skip the modifier character */
	_sls_make_encrypted_key(tmp, fname_id, unique_id);
	if(sls_ic_strncmp(tmp, p, strlen(tmp)) != 0) {
		return(sls_errno = SLS_PASSWORD_CORRUPTED);
	}
	
	p += strlen(tmp);	/* skip the encrypted key */

	*options = &p[PV_OFFSET];	/* Since we aren't checking time bombs, bypass */
#if 0	/* Remove time bomb of passwords */
	if(_sls_is_expired(p, options)) {
		return(sls_errno = SLS_PASSWORD_EXPIRED);
	}
#endif
	
	return(sls_errno = SLS_PASSWORD_OK);
}
