/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident	 "@(#)path_type.c 1.4 91/08/30 SMI"


/*
 * File access utility routines
 */

#include	"path_type.h"
#include	<stdio.h>
#include	<stdlib.h>
#include	<string.h>
#include	<unistd.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<errno.h>


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif


/*
 * Prototypes for local functions
 */
static int	do_path_type(char *);


/*
 * Routine used to decide what kind of node a given path indicates. Possible
 * return codes:
 *
 *	PT_ERROR	(-1)
 *	PT_NOTEXIST	0
 *	PT_NOPATH	1
 *	PT_PLAIN	2
 *	PT_DIR		3
 *	PT_DEV		4
 *	PT_OTHER	5
 */

int
path_type(char *name) 		/* Pathname of node */
{
	int		retcode;
	register char	*sp;
	char		buf[1024];

	retcode = do_path_type(name);
	if (retcode == PT_NOTEXIST) {
		strncpy(buf, name, sizeof(buf));
		sp = strrchr(buf, '/');	/* Find directory part of name */
		if (sp != NULL) {
			*sp = '\0';
			if (do_path_type(buf) != PT_DIR)
				retcode = PT_NOPATH;
		}
	}
	return (retcode);
}


static int
do_path_type(char *name)		/* Pathname of node */
{
	struct stat	fileinfo;
	int		i;
	extern int	errno;

	i = stat(name, &fileinfo);
	if (i == 0) {
		i = fileinfo.st_mode;
		if (i & S_IFREG)
			return (PT_PLAIN);
		if (i & S_IFDIR)
			return (PT_DIR);
		if (i & (S_IFCHR | S_IFBLK))
			return (PT_DEV);
		return (PT_OTHER);
	}
	if (errno == ENOENT)
		return (PT_NOTEXIST);
	return (PT_ERROR);
}

/*
 * A set of routines to test permissions on a file. In all cases, we return
 * TRUE if the requested access is allowable, FALSE if not.
 */

#ifdef	BSD
#include	<sys/file.h>	/* To pick up R_OK, W_OK, X_OK and F_OK */
#define		READ_PERM	R_OK
#define		WRITE_PERM	W_OK
#define		EXEC_PERM	X_OK
#define		EXISTS_PERM	F_OK
#else
#define		READ_PERM	4
#define		WRITE_PERM	2
#define		EXEC_PERM	1
#define		EXISTS_PERM	0
#endif


int
path_exists(char *fn)
{
	return ((access(fn, EXISTS_PERM) == 0) ? 1 : 0);
}


int
path_is_readable(char *fn)
{
	return ((access(fn, READ_PERM) == 0) ? 1 : 0);
}


int
path_is_writeable(char *fn)
{
	return ((access(fn, WRITE_PERM) == 0) ? 1 : 0);
}


int
path_is_executable(char *fn)
{
	return ((access(fn, EXEC_PERM) == 0) ? 1 : 0);
}

int
path_is_directory(char *fn)
{
	return ((do_path_type(fn) == PT_DIR) ? 1 : 0);
}


int
path_is_plainfile(char *fn)
{
	return ((do_path_type(fn) == PT_PLAIN) ? 1 : 0);
}


long
path_size(char *fn)
{
	struct stat	fileinfo;
	int		i;

	i = stat(fn, &fileinfo);
	if (i == 0)
		return ((long)fileinfo.st_size);
	else
		return ((long)-1);
}

long
path_mtime(char *fn)		/* time when data was last modified */
{
	struct stat	fileinfo;
	int		i;

	i = stat(fn, &fileinfo);
	if (i == 0)
		return ((long)fileinfo.st_mtime);
	else
		return ((long)-1);
}



int
path_perms(char *fn)
{
	struct stat	fileinfo;
	int		i;

	i = stat(fn, &fileinfo);
	if (i == 0)
		return ((int)fileinfo.st_mode);
	else
		return ((int)-1);
}


#if	0
ft_inode(char *fn, long *dev, long *ino)
char		*fn;
long		*dev;
long		*ino;
{
	struct stat	fileinfo;
	int		i;

	i = stat(fn, &fileinfo);
	if (i == 0) {
		*dev = (long)fileinfo.st_dev;
		*ino = (long)fileinfo.st_ino;
		return (0);
	}
	else {
		*dev = (long)-1;
		*ino = (long)-1;
		return ((int)-1);
	}
}
#endif


#ifdef	TESTPROG
/*
 * In order to unit test these routines, compile as follows:
 *
 *	cc -o path_type -DTESTPROG path_type.c
 *
 * Run the program wil a list of existent or non-existent files or directories.
 * The test program will run through all of the routines supplied in this
 * module and print the results.
 */


main(int argc, char *argv[])
{
	int		i;
	int		irval;
	long		lrval;
	char		*p;

#define		TF(x)	(x ? "TRUE" : "FALSE")

	for (i = 1; i < argc; i++) {
		p = argv[i];
		printf("Test program trying %s\n", p);
		irval = path_type(p);
		printf("\tpath_type returns %x\n", irval);
		irval = path_exists(p);
		printf("\tpath_exists returns %s\n", TF(irval));
		irval = path_is_readable(p);
		printf("\tpath_is_readable returns %s\n", TF(irval));
		irval = path_is_writeable(p);
		printf("\tpath_is_writeable returns %s\n", TF(irval));
		irval = path_is_executable(p);
		printf("\tpath_is_executable returns %s\n", TF(irval));
		irval = path_is_directory(p);
		printf("\tpath_is_directory returns %s\n", TF(irval));
		lrval = path_size(p);
		printf("\tpath_size returns %ld\n", lrval);
		lrval = path_mtime(p);
		printf("\tpath_mtime returns %ld\n", lrval);
		irval = path_perms(p);
		printf("\tpath_perms returns %o\n", irval);
	}
}
#endif
