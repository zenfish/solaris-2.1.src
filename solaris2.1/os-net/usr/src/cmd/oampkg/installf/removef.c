/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)removef.c	1.6	92/07/14 SMI"	/* SVr4.0 1.8.1.1	*/

/*  5-20-92	added newroot function */

#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <locale.h>
#include "install.h"

#define MALSIZ	64
#define ERR_MEMORY	"memory allocation failure, errno=%d"
#define ERR_RELPATH	"ERROR: relative pathname <%s> ignored"

extern struct cfent 
		**eptlist;
extern int	errno,
		eptnum,
		warnflag,
		pkg_admin_server;
extern void	*calloc(),
		*realloc();
extern void	progerr(),
		logerr(),
		quit(),
		canonize(),
		free(),
		qsort();
extern int	cfentcmp();
extern char	*pathdup(),
		*get_remote_path(),
		*get_mount_point(),
		*getenv();

extern char	*basedir;
extern char	*orig_path();

void
removef(argc, argv)
int argc;
char *argv[];
{
	struct cfent *new;
	char	path[PATH_MAX];
	int	flag, n;
	char	*special, *save_path, *mountp;

	flag = !strcmp(argv[0], "-");

	/* read stdin to obtain entries, which need to be sorted */
	eptlist = (struct cfent **) calloc(MALSIZ, 
		sizeof(struct cfent *));

	eptnum = 0;
	new = NULL;
	for(;;) {
		if(flag) {
			if(fgets(path, PATH_MAX, stdin) == NULL)
				break;
		} else {
			if(argc-- <= 0)
				break;
			(void) strcpy(path, orig_path(argv[argc]));
		}
		canonize(path);
		if(path[0] != '/') {
			logerr(ERR_RELPATH, path);
			if(new)
				free(new);
			warnflag++;
			continue;
		}
		new = (struct cfent *) calloc(1, sizeof(struct cfent));
		if(new == NULL) {
			progerr(gettext(ERR_MEMORY), errno);
			quit(99);
		}
		new->ftype = '-';

		/*********************************************/
		/*
		 * IMPORTANT!  This code block is very similar
		 * to a code block in installf/dofinal.c.  If
		 * you make changes here, you must make a similar
		 * change there, also.
		 */
		save_path = strdup(path);
		special = NULL;		/* basedir, relative to client */
		mountp = NULL;		/* client's mount point */

		/*
		 * If object resides on a remote filesystem,
		 * then get the installation path relative to the
		 * remote client.  That path, by default, is
		 * retrieved from the mount table, but can be
		 * overridden by the CLIENT_BASEDIR environment
		 * variable, which needs to be used when installing
		 * diskless/dataless clients from a server, but
		 * can in effect be used for diskfull clients
		 * as well.
		 *
		 * The purpose for this is so that the correct
		 * installation paths, relative to the *client*,
		 * can be found in the client's pkg database.
		 */
		n = fsys(save_path);
		if (pkg_admin_server && is_remote_fs(n)) {
			special = getenv("CLIENT_BASEDIR");
			if (!special || (special[0] == NULL) ||
			    !strcmp(special, getenv("BASEDIR"))) {
				special = get_remote_path(n);
				mountp = get_mount_point(n);
			}
		}

		/*
		 * If we do have a client-relative basedir to
		 * to find, then we need to strip the server-
		 * relative basedir that is prepended to the 
		 * object path, and replace it with the client-
		 * relative basedir.
		 */
		if (special) {

			/*
			 * Server-relative basedir is either BASEDIR
			 * or the mount point ('cause the mount point
			 * will already include BASEDIR in its path.
			 */
			if (mountp)
				n = strlen(mountp);
			else
				n = strlen(basedir);

			/* Strip server-relative prefix */
			for( ; save_path[n] == '/'; n++);

			/* Replace with client-relative prefix */
			if (strcmp(special, "/"))
				sprintf(path, "%s/%s", special,
						&save_path[n]);
			else
				sprintf(path, "/%s", &save_path[n]);
		}
		free(save_path);
		new->path = pathdup(path);
		/*********************************************/

		eptlist[eptnum] = new;
		if((++eptnum % MALSIZ) == 0) { 
			eptlist = (struct cfent **) realloc((void *)eptlist, 
			   (unsigned) (sizeof(struct cfent)*(eptnum+MALSIZ)));
			if(!eptlist) {
				progerr(gettext(ERR_MEMORY), errno);
				quit(99);
			}
		}
	}
	eptlist[eptnum] = (struct cfent *)NULL;

	qsort((char *)eptlist, 
		(unsigned)eptnum, sizeof(struct cfent *), cfentcmp);
}
