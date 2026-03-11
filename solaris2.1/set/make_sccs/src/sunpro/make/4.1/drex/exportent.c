/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident  "@(#)exportent.c	1.1 92/03/20 SMI"


/*
+++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		PROPRIETARY NOTICE (Combined)

This source code is unpublished proprietary information
constituting, or derived under license from AT&T's UNIX(r) System V.
In addition, portions of such source code were derived from Berkeley
4.3 BSD under license from the Regents of the University of
California.



		Copyright Notice 

Notice of copyright on this source code product does not indicate 
publication.

	(c) 1986,1987,1988.1989  Sun Microsystems, Inc
	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
	          All rights reserved.
*/
 
/*
 * Exported file system table manager. Reads/writes "/etc/xtab".
 * Copyright (C) 1986 by Sun Microsystems, Inc.
 */
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include "exportent.h"

#define LINESIZE 1024

static char TMPFILE[] = "/etc/xtabXXXXXX";
static	char	WHITE[ ] = " \t";

static char *skipwhite();
static char *skipnonwhite();

FILE	*setexportent()
{
	FILE	*f;
	int	fd;

	/*
	 * Create the tab file if it does not exist already
	 */ 
	if (access(TABFILE, F_OK) < 0)
	{
		fd = open(TABFILE, O_CREAT, 0644);
		close(fd);
	}
	if (access(TABFILE, W_OK) == 0)
	{
		f = fopen(TABFILE, "r+");
	}
	else
	{
		f = fopen(TABFILE, "r");
	}
	if (f == NULL)
	{	
	   	return (NULL);
	}
	if (lockf(fileno(f), F_LOCK, 0L) < 0)
	{
		(void)fclose(f);
		return (NULL);
	}
	return (f);
}


void	endexportent(f)
	FILE	*f;
{
	(void)fclose(f);
}


struct	exportent	*getexportent(f)
	FILE	*f;
{
	static char *line = NULL;
	static struct exportent xent;
	int len;
	char *p;

	if (line == NULL)
	{
		line = (char *)malloc(LINESIZE + 1);
	}
	if (fgets(line, LINESIZE, f) == NULL)
	{
		return (NULL);
	}
	len = strlen(line);
	if (line[len-1] == '\n')
	{
		line[len-1] = 0;
	}
	xent.xent_pathname = skipwhite( strtok( skipwhite( line ), WHITE ) );
	xent.xent_resource = skipwhite( strtok( 0, WHITE ) );
	xent.xent_fstype = skipwhite( strtok( 0, WHITE ) );
	xent.xent_description = skipwhite( strtok( 0, WHITE ) );
	xent.xent_options = skipwhite( strtok( 0, WHITE ) );

#ifdef	NOWAY
	p = skipnonwhite(line);
	if (*p == 0)
	{
		return (&xent);
	}
	*p++ = 0;
	p = skipwhite(p);
	if (*p == 0)
	{
		return (&xent);
	}
	if (*p == '-')
	{
		p++;
	}
	xent.xent_options = p;
#endif

	return (&xent);
}

int	remexportent(f, dirname)
	FILE	*f;
	char	*dirname;
{
	char buf[LINESIZE];
	FILE *f2;
	int len;
	char fname[sizeof(TMPFILE)];
	int fd;
	long pos;
	long rempos;
	int remlen;
	int res;

	pos = ftell(f);
	rempos = 0;
	remlen = 0;
	(void)strcpy(fname, TMPFILE);
	(void) mktemp(fname);
	fd = open(fname, O_CREAT, 0644);
	if (fd < 0)
	{
		return (-1);
	}
	if (unlink(fname) < 0)
	{
		(void)close(fd);
		return (-1);
	}
	f2 = fdopen(fd, "r+");
	if (f2 == NULL)
	{
		(void)close(fd);
		return (-1);
	}
	len = strlen(dirname);
	rewind(f);
	while (fgets(buf, sizeof(buf), f))
	{
		if (strncmp(buf, dirname, len) != 0 || ! isspace(buf[len]))
		{
			if (fputs(buf, f2) <= 0)
			{
				(void)fclose(f2);	
				return (-1);
			}
		}
		else
		{
			remlen = strlen(buf);
			rempos = ftell(f) - remlen;
		}
	}
	rewind(f);
	if (ftruncate(fileno(f), 0L) < 0)
	{
		(void)fclose(f2);	
		return (-1);
	}
	rewind(f2);
	while (fgets(buf, sizeof(buf), f2))
	{
		if (fputs(buf, f) <= 0)
		{
			(void)fclose(f2);
			return (-1);
		}
	}
	(void)fclose(f2);
	if (pos <= rempos)
	{
		res = fseek(f, pos, SEEK_SET);
	}
	else if (pos > rempos + remlen)
	{
		res = fseek(f, pos - remlen, SEEK_SET);
	}
	else
	{
		res = fseek(f, rempos, SEEK_SET);
	}
	return (res < 0 ? -1 : 0); 
}


int	addexportent(f, dirname, options)
	FILE	*f;
	char	*dirname;
	char	*options;
{
	long	pos;	

	pos = ftell(f);
	if (fseek(f, 0L, SEEK_END) >= 0 &&
	    fprintf(f, "%s", dirname) > 0 &&
	    (options == NULL || fprintf(f, " -%s", options) > 0) && 
	    fprintf(f, "\n") > 0 &&
	    fseek(f, pos, SEEK_SET) >= 0)
	    {
		return (0);
	}
	return (-1);
}
 

char	*getexportopt(xent, opt)
	struct	exportent	*xent;
	char	*opt;
{
	static	char	*tokenbuf = NULL;
	char *lp;
	char *tok;
	int len;

	if (tokenbuf == NULL)
	{
		tokenbuf = (char *)malloc(LINESIZE);
	}
	if (xent->xent_options == NULL)
	{
		return (NULL);
	}
	(void)strcpy(tokenbuf, xent->xent_options);
	lp = tokenbuf;
	len = strlen(opt);
	while ((tok = strtok(lp, ",")) != NULL)
	{
		lp = NULL;
		if (strncmp(opt, tok, len) == 0)
		{
			if (tok[len] == '=')
			{
				return (&tok[len + 1]);
			}
			else if (tok[len] == 0)
			{
				return ("");
			}
		}
	}
	return (NULL);
}
	
 
#define iswhite(c) 	((c) == ' ' || c == '\t')

static	char	*skipwhite(str)
	char	*str;
{
	while (*str && iswhite(*str))
	{
		str++;
	}
	return (str);
}

static	char	*skipnonwhite(str)
	char	*str;
{
	while (*str && ! iswhite(*str))
	{
		str++;
	}
	return (str);
}
