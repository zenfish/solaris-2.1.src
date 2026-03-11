#ident "@(#)mklink.c 1.5 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 *	Name:		mklink.c
 *
 *	Description:	Make 'link_path' a symbolic link to 'path'.  Use
 *		mkdir_path to make any new directories needed in 'link_path'.
 *		This routine should not use dirname() since it might be
 *		called with the return value of dirname() call.
 */

#include <errno.h>
#include <sys/param.h>

/*
 *	External functions:
 */
extern	char *		strncpy();
extern	char *		strrchr();




int
mklink(char *path, char *link_path)
{
	char *last_p;			/* ptr to last path part */
	char	parent[MAXPATHLEN];	/* parent's pathname */


	/*
	 *	Assuming that 'path' exists, a link to itself is already done.
	 */
	if (strcmp(path, link_path) == 0)
		return (0);

	/*
	 *	Find last part of the pathname.
	 */
	last_p = strrchr(link_path, '/');
	if (last_p == (char *) NULL)
		last_p = link_path;

	(void) strncpy(parent, link_path, last_p - link_path);
	parent[last_p - link_path] = '\0';	/* force NULL termination */

	mkdir_path(parent);

	if (symlink(path, link_path) != 0 && errno != EEXIST) {
		return (-1);
	} else {
		return (0);
	}
} /* end mklink() */
