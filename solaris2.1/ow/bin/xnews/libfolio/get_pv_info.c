#ident "@(#)get_pv_info.c	1.8 91/08/13 LIBFOLIO SMI"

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
 * get_pv_info.c  --  Open and parse Printer Validation (pv) file.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <sys/file.h>
#include <sys/param.h>
#include "font_prot.h"

/* Globals */
int			fstatus;
sd_struct		*psd;
font_struct		*pfinfo;
PSTR			pbuf, pbuf_start;
PPSTR			pptag;

/* Function declarations */
int		parse_pv_info(), get_pv_info();

/* External functions */
extern	int	pv_decode();

int
parse_pv_info()
{
	int	i, retval = NOERROR;

	if (get_pv_info() == NOERROR)
	{
		spool_rec	*pspool;
		PSTR		p;
		STR			p_tmp[32], key[32];
		int			key_len, skip;
		sd_struct	dummy;

		memset((char *)psd, 0, sizeof(dummy));
		/* Need code to decode pv file */
		key_len = strcspn(pbuf, "\n");
		strncpy(key, pbuf, key_len);
		key[key_len] = 0;
		/* Set pointer past key and NEWLINE */
		pbuf = &pbuf[key_len + 1];
		if (pv_decode(pbuf, key))
			return(SORRY);

		p = (PSTR)spacepast(&pbuf);
		skip = strcspn(p, " \t\n");
		strncpy(p_tmp, p, skip);
		p_tmp[skip] = 0;
		psd->no_of_sds = atoi(p_tmp);
		pbuf += skip;
		pspool = psd->spool_info;

		/* First 'for' loop gets the spool information. */
		for (i = 0; i < psd->no_of_sds; i++, pspool++)
		{
			/* First, get the spool directories... */
			if (!(retval = (int)parse_spool_data(&pbuf, &pspool->spool_dir)))
			{
				/* and then get the tags. */
				if (!(retval = (int)parse_spool_data(&pbuf, &pspool->spool_tag)))
					retval = NOERROR;
				else
					break;
			}
			else
				break;
		}

		if (!retval)
		{
			/* Second 'for' loop gets the font and tag list information. */
			for (i = 0; *pbuf; i++, pfinfo++)
			{
				pptag = (PPSTR)pfinfo->spool_tag;
				/* First, get the font name... */
				if (!(retval = (int)parse_spool_data(&pbuf, &pfinfo->font_name)))
				{
					/* and then get the tag list for each font. */
					if (!(retval = (int)parse_tag_data(&pbuf, pptag)))
						retval = NOERROR;
					else
						break;
				}
				else
					break;
			}
		}
		free(pbuf_start);
	}
	else
		retval = SORRY;

	return (retval);
}

/* Open the Printer Validation (pv) file and
 * read the data in a buffer.
 */
int
get_pv_info()
{
	int 	fd;
	long	pos;
	STR	pv_file[MAXPATHLEN];
	PSTR	full_name;

	full_name = build_filename(LIC_DIR, printer_valid);
	if (full_name)
		strcpy(pv_file, full_name);
	else
		return (SORRY);

	if ((fd = open(pv_file, O_RDONLY)) == -1)
	{
		STR	buf[MAXPATHLEN];

		sprintf((char *)buf, "%s: %s", geterror(CANT_OPEN_FILE), pv_file);
		fprintf(stderr, "%s\n", buf);
		return (SORRY);
	}
	
	pos = fl_geteof(fd);
	if (pbuf = (PSTR)calloc(pos + 1, 1))
	{
		pbuf_start = pbuf;
		if (!fl_setpos(fd, (long)0))
			if (fl_read(fd, pbuf, pos) && fstatus != AT_EOF)
				fstatus = SORRY;

		pbuf[pos] = NULL;
		close(fd);
	}
	else
		fstatus = NO_MEM;

	return (fstatus);
}

static int
parse_spool_data(string, ptype)
PPSTR	string;
PPSTR	ptype;
{
	PSTR	pdata;
	PSTR	psp;
	int	retval = NOERROR;
	int sd_len;

	pdata = *string;
	sd_len = (int)((PSTR)strpbrk(pdata, " \t\n") - (PSTR)spacepast(&pdata)) + 1;

	if (pdata[0] == 0)
		retval = SORRY;
	else
		if (*ptype = (PSTR)calloc(sd_len, 1))
		{
			psp = *ptype;
			while (*pdata != ' ' && *pdata != '\t' && *pdata != '\n')
				*psp++ = *pdata++;

			*psp = NULL;
			*string = pdata;
		}
		else
			retval = NO_MEM;
	
	return(retval);
}

static int
parse_tag_data(string, pptag)
PPSTR	string;
PPSTR	pptag;
{
	PSTR	pdata, ptaglist;
	int	retval = NOERROR;
	int sd_len;
	int i = 0;

	pdata = *string;
	while (*pdata != '\n')
	{
		sd_len = (int)((PSTR)strpbrk(pdata, " \t\n") - (PSTR)spacepast(&pdata)) + 1;
		if (ptaglist = (PSTR)calloc(sd_len, 1))
		{
			*pptag = ptaglist;
			while (*pdata != ' ' && *pdata != '\t' && *pdata != '\n')
				*ptaglist++ = *pdata++;

			*ptaglist = NULL;
			pptag++;
			*pptag = NULL;
		}
	}

	(void)spacepast(&pdata);
	*string = pdata;
	return(retval);
}

PSTR
pv_file_exists()
{
	PSTR		fullname;
	struct stat	statbuf;

	fullname = build_filename(LIC_DIR, printer_valid);
	if (stat((char *)fullname, &statbuf) != 0)
		fullname = NULL;

	return (fullname);
}
