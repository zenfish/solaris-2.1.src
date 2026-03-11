#pragma ident "@(#)sls_prgok.c	1.2 92/07/16 LIBTYPESCLR SMI"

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


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nplicense.h"
#include "npsecurity.h"
#include "npmess.h"
#include "font_prot.h"

int sls_prog_ok(
	char	*fname_id,
	char	*unique_id,
	int	version,
	char	decode_key[],
	int	decode_key_len,
	int	line_num,
	char	**options)
{
	FILE	*fp;
	char	buf[BUFSIZ], fl_file[BUFSIZ];
	char	tmp[BUFSIZ];
	char	*p;
	int	key_len;
	int	error_code;
	char    *folioname;
	extern char * folio_file_to_name();
	
	folioname = folio_file_to_name(fname_id);
	if (!folioname)
	  /* it's a lie */
	  return(sls_errno=SLS_CAN_NOT_OPEN_PASSWORD_FILE);
	strcpy(fl_file, (char *)build_filename(LIC_DIR, fontlicenses));
	fp = fopen(fl_file, "r");
	if(fp == NULL) {
		return (sls_errno = SLS_CAN_NOT_OPEN_PASSWORD_FILE);
	}

	sprintf(buf, KEY_FORMAT, folioname);
	key_len = strlen(buf);
	
	error_code = SLS_PASSWORD_NOT_FOUND;
	
	while(fgets(tmp, sizeof(tmp), fp) != 0) {
		if(line_num-- > 0 || sls_ic_strncmp(buf, tmp, key_len) != 0) {
			continue;
		}
		
		p = &tmp[key_len];
		spacepast(&p);	/* skip the separator between key and password */
		error_code = sls_check_line(folioname, unique_id, p,
				version, decode_key, decode_key_len, options);
		break;
	}
	fclose(fp);
	return(sls_errno = error_code);
}

int
licensed(char *fname, int line_num)
{
	char  *options;
	char   buf[256];

	if (sls_prog_ok(fname,
			sls_get_host_id(),
			SLS_VERSION,
			SLS_DECODE_KEY,
			SLS_DECODE_KEY_LEN,
			line_num,
			&options) != SLS_PASSWORD_OK)
	{
		/* failed license assurance check: stop here */
		sprintf(buf, "\n%s",
		sls_message(fname, sls_get_host_id()));

		fprintf(stderr, "%s\n", buf);
		return (0);
	}
	else
		return (atoi(options));
}

int sls_xp_ok(
	char	*fname_id,
	char	*unique_id,
	int	version,
	char	decode_key[],
	int	decode_key_len,
	char	**options)
{
	FILE	*fp;
	char	buf[BUFSIZ], fl_file[BUFSIZ];
	char	tmp[BUFSIZ];
	char	*p;
	int	key_len;
	int	error_code;
	char    *folioname;
	extern char * folio_file_to_name();
	
	folioname = folio_file_to_name(fname_id);
	if (!folioname)
	  /* it's a lie */
	  return(sls_errno=SLS_CAN_NOT_OPEN_PASSWORD_FILE);
	strcpy(fl_file, (char *)build_filename(LIC_DIR, fontlicenses));
	fp = fopen(fl_file, "r");
	if(fp == NULL) {
		return (sls_errno = SLS_CAN_NOT_OPEN_PASSWORD_FILE);
	}

	sprintf(buf, KEY_FORMAT, folioname);
	key_len = strlen(buf);
	
	error_code = SLS_PASSWORD_NOT_FOUND;
	
	while(fgets(tmp, sizeof(tmp), fp) != 0) {
		if(sls_ic_strncmp(buf, tmp, key_len) != 0) {
			continue;
		}
		
		p = &tmp[key_len];
		spacepast(&p);	/* skip the separator between key and password */
		error_code = sls_check_line(folioname, unique_id, p,
				version, decode_key, decode_key_len, options);
		/* try again, there may be more than one match */
		/* NOTE - this is a hole - if a FONT is installed */
		/* more than once, at least one XP match will make all */
		/* XP devices with at least a PRINTER passwd work */
		/* if options not set for XP - continue looking */
		if ((options) && strncmp("1",(*options)-3,1))
		      continue;
		break;
	}
	fclose(fp);
	return(sls_errno = error_code);
}

/* for additional xp protection check, return options in original form */
char *
xp_licensed(char *spool_dir, char *fname)
{
	char  *options;
	char   buf[256];

	if (sls_xp_ok(fname,
			sls_get_host_id(),
			SLS_VERSION,
			SLS_DECODE_KEY,
			SLS_DECODE_KEY_LEN,
			&options) != SLS_PASSWORD_OK)
	{
		/* failed license assurance check: stop here */
		sprintf(buf, "\n%s",
		sls_message(fname, sls_get_host_id()));

		fprintf(stderr, "%s\n", buf);
		return (0);
	}
	else
	  return (options);
}

char *
folio_file_to_name(filename)
char *filename;
{
    struct foliohdr {
	int         magic;
	int         offset;
	char        lf;
	char        name[200];
    };
    static struct foliohdr fhdr;
    int fd;
    register    j;
    register char *fs;

    if ( (fd = open(filename, 0)) < 0)
      return(0);
    j = read(fd, &fhdr, sizeof fhdr);
    close(fd);
    if (j != sizeof(fhdr))
      return(0);
    ((char *) &fhdr)[j-1] = '\n';
    fs=fhdr.name;
    while ( *fs != '\n') {
	fs++;
    }	      
    *fs='\0';
    return(fhdr.name);
}
	      
