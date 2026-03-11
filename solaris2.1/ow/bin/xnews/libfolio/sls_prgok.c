#ident "@(#)sls_prgok.c	1.2 91/07/06 LIBFOLIO SMI"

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

#include <stdio.h>
#include "nplicense.h"
#include "npsecurity.h"
#include "npmess.h"
#include "font_prot.h"

int sls_prog_ok(np_dir, fname_id, unique_id, version, decode_key, decode_key_len, options)
	char	*np_dir;
	char	*fname_id;
	char	*unique_id;
	int	version;
	char	decode_key[];
	int	decode_key_len;
	char	**options;
{
	FILE	*fp;
	char	buf[BUFSIZ], fl_file[BUFSIZ];
	char	tmp[BUFSIZ];
	char	*p;
	int	key_len;
	int	error_code;
	
	strcpy(fl_file, build_filename(LIC_DIR, fontlicenses));
	fp = fopen(fl_file, "r");
	if(fp == NULL) {
		return (sls_errno = SLS_CAN_NOT_OPEN_PASSWORD_FILE);
	}

	sprintf(buf, KEY_FORMAT, fname_id);
	key_len = strlen(buf);
	
	error_code = SLS_PASSWORD_NOT_FOUND;
	
	while(fgets(tmp, sizeof(tmp), fp) != 0) {
		if(sls_ic_strncmp(buf, tmp, key_len) != 0) {
			continue;
		}
		
		p = &tmp[key_len];
		spacepast(&p);	/* skip the separator between key and password */
		error_code = sls_check_line(fname_id, unique_id, p,
				version, decode_key, decode_key_len, options);
		break;
	}
	fclose(fp);
	return(sls_errno = error_code);
}

int
licensed(spool_dir, fname)
char	*spool_dir;
char	*fname;
{
	char  *options;
	char  *np_directory;
	char   buf[256];

	np_directory = (char *)get_param(spool_dir, "NPHOME");
	if (np_directory == NULL)
	{
		fprintf(stderr, "\n%s\n",
			"Cannot find installation directory!");
		return (0);
	}

	if (sls_prog_ok(np_directory,
			fname,
			sls_get_host_id(),
			SLS_VERSION,
			SLS_DECODE_KEY,
			SLS_DECODE_KEY_LEN,
			&options) != SLS_PASSWORD_OK)
	{
		/* failed license assurance check: stop here */
		sprintf(buf, "\n%s",
		sls_message(SLS_ID_PROMPT, fname, sls_get_host_id()));

		fprintf(stderr, "%s\n", buf);
		return (0);
	}
	else
		return (atoi(options));
}
