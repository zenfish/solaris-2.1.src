#ident "@(#)file.c	1.4 91/07/06 LIBFOLIO SMI"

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
 * file.c  --  File manipulation routines.
 *
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "font_prot.h"

#ifdef SYSV

/*
 * Lseek call.
 */
#define L_SET           0       /* absolute offset */
#define L_INCR          1       /* relative to current offset */
#define L_XTND          2       /* relative to end of file */

#endif


/* Globals */
int				fstatus;

long
fl_geteof(fd)
int	fd;
{
	long	fpos;

	fpos = lseek(fd, 0L, L_XTND);
	return (fpos);
}

int
fl_setpos(fd, fpos)
int		fd;
long	fpos;
{

	if (lseek(fd, fpos, L_SET) == -1)
		fstatus = SORRY;
	else
		fstatus = NOERROR;

	return (fstatus);
}

int
fl_read(fd, buf, nbytes)
int				fd;
PSTR			buf;
unsigned int	nbytes;
{
	unsigned int	factual;

	if (nbytes)
		if (factual = read(fd, buf, nbytes))
			fstatus = factual == -1 ? SORRY : NOERROR;
		else
			fstatus = AT_EOF;
	else
		fstatus = NOERROR;

	buf[factual] = '\0';
	return (fstatus);
}

PSTR
spacepast(string)
PPSTR	string;
{
	register PSTR	p;
	 
	p = *string;

	while (1)
	{
		if (*p == ' ' || *p == '\t' || *p == '\n')
		{
			p++;
			continue;
		}

		break;
	}

	return ((PSTR)(*string = p));
}

/*
 * file is created in format:	/dir_path/licenses/filename.hostid
 */
PSTR
build_filename(dir_path, filename)
char	*dir_path;
char	*filename;
{
	char		*hostid;
	int		nbytes;
	int		mode = 0;
	PSTR		full_name;
	PSTR		license_path;
	static char 	license_dir[] = "licenses";
	int		owner, group;

	if ((dir_path != NULL) && (strlen(dir_path) > 0) && 
	    (filename != NULL) && (strlen(filename) > 0))
	{
		nbytes = strlen(dir_path) + strlen(license_dir) + 2;
		license_path = (PSTR)calloc(nbytes, 1);
		if (!license_path) 
		{
			fprintf(stderr, "Cannot allocate space!\n");
			license_path = NULL;
			return(license_path);
		}
		sprintf((char *)license_path, "%s/%s", dir_path, license_dir);
		if (access(license_path, mode) != 0)
		{
			mode = S_IREAD | S_IWRITE | S_IEXEC | S_IRGRP | S_IXGRP;
			if (mkdir((char *)license_path, mode) != 0)
			{
				full_name = NULL;
				return(full_name);
			}
			chmod((char *)license_path, mode);
			owner = DAEMONUID;	/* set owner and group to daemon */
			group = DAEMONUID;
			chown(license_path, owner, group);
		}
		hostid = sls_get_host_id();
		nbytes = strlen(license_path) + strlen(filename) + strlen(hostid) + 3;
		full_name = (PSTR)calloc(nbytes, 1);
		if (!full_name)
		{
			fprintf(stderr, "Cannot allocate space!\n");
			full_name = NULL;
			return(full_name);
		}
		sprintf((char *)full_name, "%s/%s.%s", license_path, filename, hostid);
	}
	else
	{
		fprintf(stderr, "\n%s\n", "Cannot access file in licenses directory");
		full_name = NULL;
	}
	return(full_name);
}

/*
 * This routine checks to see if root is the owner of the file
 * being opened or created.  Currently, when root creates a file
 * on a remote mounted file system the owner of the file is
 * "nobody".  The routines returns a flag indicating whether or
 * not root is the owner of the file.
 */
int
checkowner(fd)
int	fd;
{
	struct stat     statbuf;

	fstat(fd, &statbuf);
	if (statbuf.st_uid != DAEMONUID)
	{
		fprintf (stderr, "\n%s\n\n%s\n%s\n%s\n%s\n\n\n",
			fl_errors[ROOT_OWNERSHIP],
			fl_errors[CHECK_PERMISSIONS],
			fl_errors[LOCAL_MOUNT_1],
			fl_errors[LOCAL_MOUNT_2],
			fl_errors[LOCAL_MOUNT_3] );
		return (SORRY);
	}
	else
		return (SUCCEEDED);
}

/*
 * This routine creates or opens a file.  As input, it takes the full
 * directory path, the filename, and the mode that it will be opening
 * the file under.  It also sets the file permissions to rw and checks
 * see that root is the owner of the file.  It returns the fd to the file.
 */
int
root_open(pdir, filename, openmode)
char    *pdir;
char    *filename;
int	openmode;
{
	int     chmodmode;
	int     fd;
	int     check;
	PSTR    pbuf;
	int	owner, group;

	pbuf = build_filename(pdir, filename);
	if (pbuf == NULL)
		fd = SORRY;
	else
	{
		if ((fd = open((char *)pbuf, openmode)) == -1)
		{
			fprintf (stderr, "\n%s\n%s\n\n%s\n%s\n%s\n\n\n",
				fl_errors[CANT_WRITE_TO_FILE],
				fl_errors[CHECK_PERMISSIONS],
				fl_errors[LOCAL_MOUNT_1],
				fl_errors[LOCAL_MOUNT_2],
				fl_errors[LOCAL_MOUNT_3] );
			fd = SORRY;
		}
		else
		{
			/* set read/write by owner permissions */
			chmodmode = S_IREAD | S_IWRITE | S_IRGRP | S_IROTH;
			fchmod(fd, chmodmode);
			owner = DAEMONUID;	/* set owner and group to be daemon */
			group = DAEMONUID;
			fchown(fd, owner, group);

			/* Check for root ownership of file */
			if ((check = checkowner(fd)) == SORRY)
			{
				close(fd);
				fd = SORRY;
			}
		}
	}
	return(fd);
}
