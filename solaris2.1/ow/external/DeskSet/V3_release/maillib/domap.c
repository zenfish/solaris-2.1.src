#ifdef lint
#ifdef sccs
static char sccsid[]="@(#)domap.c	1.8 3/13/91 Copyright 1987-1990 Sun Microsystems, Inc.";
#endif   
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#ifdef SVR4
#include <unistd.h>
#else
#include <vfork.h>
#endif SVR4
#include <string.h>
#include <fcntl.h>

typedef	int	bool;

#ifndef	FALSE
#define	FALSE	0
#define	TRUE	1
#endif

struct encode_map {
	char	*code;		/* scheme code */
	int	auto_decode;	/* 0 no auto decode; bit mask of cmds */
	char	*encoding;	/* command line for encoding */
	char	*decoding;	/* command line for decoding */
};

/*
 * %P is full path of input file name (in string)
 * %F is input file name (in string)
 * %D is directory portion of input file path (in string)
 *
 * %p is full path of output file name (in string)
 * %f is output file name (in string)
 * %d is directory portion of output file path (in string)
 *
 * %E is error file name (in string)
 * %M is permission mode of (in octal)
 */
static struct encode_map Encode_mapping [] = {
	{
	"Compress, UUencode", 0x2,
	"compress 2>%E|uuencode %f.Z 2>%E|\
		sed 's/^begin [0-7][0-7][0-7]/begin %M/' 2>%E",
	"cd %d;uudecode 2>%E;uncompress -f %F.Z 2>%E; mv %F %f 2>/dev/null"
	},
	{
	"Compress", 0, "compress 2>%E", "rm -f %p;uncompress > %p 2>%E"
	},
	{
	"UUencode", 0x1,
	"uuencode %f 2>%E|sed 's/^begin [0-7][0-7][0-7]/begin %M/' 2>%E",
	"cd %d; rm -f %f 2>/dev/null; uudecode 2>%E"
	},
};

map_read (file)
char *file;
{
	/* not implemented! */
	return (-1);
}

static
alnum_equal (s1, s2)
register char *s1;
register char *s2;
{
	char	buff1[80];
	char	buff2[80];
	register char *buf1;
	register char *buf2;

	for (;;)
	{
		while ((*s1 != '\0') && !isalnum(*s1))
			s1++;
		while ((*s2 != '\0') && !isalnum(*s2))
			s2++;
		if ((*s1 == '\0') && (*s2 == '\0'))
			return (1);

		buf1 = buff1;
		buf2 = buff2;
		while (isalnum(*s1))
			*buf1++ = *s1++;
		while (isalnum(*s2))
			*buf2++ = *s2++;
		*buf1 = '\0';
		*buf2 = '\0';

		if (strcasecmp (buff1, buff2) != 0)
			return (0);
	}
}

struct encode_map *
map_find (code)
char	*code;
{
	struct encode_map *p_maps;

	while (isspace(*code))
		code++;

	if (*code != '\0')
	{
		p_maps = Encode_mapping;
		while (p_maps->code != NULL)
		{
			if (alnum_equal (p_maps->code, code))
				return (p_maps);
			p_maps++;
		}
	}
	return (NULL);
}

char *
map_command (p_map,encode)
struct encode_map *p_map;
bool encode;
{
	return (encode ? p_map->encoding : p_map->decoding);
}

map_expand (cmd,ifpath,ofpath,errfile,mode)
char *cmd;
char *ifpath;
char *ofpath;
char *errfile;
int mode;
{
	char	*ipath, *ifname, *idname;
	char	*opath, *ofname, *odname;
	char	buf[512];
	char	*p_cmd = cmd;
	char	*p_buf = buf;
	char	*ptr;
	char	*p_arg;
	int	do_copy;
	int	len;

	if ((ifpath == NULL) || (ofpath == NULL))
		return (-1);

	ipath = strdup (ifpath);
	opath = strdup (ofpath);
	idname = odname = ".";
	if ((ifname = strrchr (ipath, '/')) == NULL)
		ifname = ipath;
	else
	{
		*ifname++ = '\0';
		idname = ipath;
	}
	if ((ofname = strrchr (opath, '/')) == NULL)
		ofname = opath;
	else
	{
		*ofname++ = '\0';
		odname = opath;
	}
	
	while (ptr = strchr (p_cmd, '%'))
	{
		do_copy = 0;
		switch (ptr[1])
		{
		case 'D':
			do_copy++;
			p_arg = idname;
			break;
		case 'E':
			do_copy++;
			p_arg = errfile;
			break;
		case 'F':
			do_copy++;
			p_arg = ifname;
			break;
		case 'M':
			len = (int) (ptr - p_cmd);
			strncpy (p_buf, p_cmd, len);
			p_buf += len;
			sprintf (p_buf, "%3.3o", mode);
			p_cmd = ptr + 2;
			p_buf = strchr (p_buf, '\0');
			break;
		case 'P':
			do_copy++;
			p_arg = ifpath;
			break;
		case 'd':
			do_copy++;
			p_arg = odname;
			break;
		case 'f':
			do_copy++;
			p_arg = ofname;
			break;
		case 'p':
			do_copy++;
			p_arg = ofpath;
			break;
		default:
			p_cmd = ptr + 1;
			break;
		}

		if (do_copy)
		{
			len = (int) (ptr - p_cmd);
			strncpy (p_buf, p_cmd, len);
			p_buf += len;
			strcpy (p_buf, p_arg);
			p_cmd = ptr+2;
			p_buf = strchr (p_buf, '\0');
		}
	}

	if (p_buf != buf)
	{
		strcpy (p_buf, p_cmd);
		strcpy (cmd, buf);
	}

	free (opath);
	free (ipath);

	return (0);
}

map_exec (cmd, ifunc, iparam, ofp)
char *cmd;
int (*ifunc)();
caddr_t iparam;
FILE *ofp;
{
	int	i;
	int	pid;
	FILE	*pfp;
	int	status;
	char	buf[BUFSIZ];

	/* Flush all buffered data. */
	if (ofp)
		fflush (ofp);

	switch (pid = vfork())
	{
	case -1:
		perror ("vfork");
		return (-1);
	case 0:
		close (0);
		if (ofp != NULL)
			dup2 (fileno(ofp), 1);

		if ((pfp = popen (cmd, "w")) == NULL)
		{
			perror ("popen");
			_exit (1);
		}
		while ((i = (*ifunc) (buf, sizeof(buf), iparam)) > 0)
		{
			if (fwrite (buf, i, 1, pfp) != 1)
				break;
		}
		pclose (pfp);
		_exit (1);

	default:
		/* wait for the return of shell process */
		while (((i = wait(&status)) > 0) && (i != pid))
			;
		return (0);
	}
}

map_encode_info (encode_info,encoding,command,size)
char *encode_info;
bool encoding;
char *command;
int size;
{
	struct encode_map *map;

	/* get the decoding/uncompression command */
	if ((map = map_find (encode_info)) == NULL)
	{
		/* ZZZ: can't map the code, what should we do? */
		return(-1);
	}

	strncpy (command, map_command (map, encoding), --size);
	command[size] = '\0';
	return (0);
}
