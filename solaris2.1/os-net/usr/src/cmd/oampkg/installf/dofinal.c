/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)dofinal.c	1.7	92/07/14 SMI"	/* SVr4.0 1.10.1.1	*/

/*  5-20-92 	added newroot functions */

#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <locale.h>
#include "install.h"


extern struct cfent 
		**eptlist;
extern char	errbuf[],
		*errstr,
		*prog,
		*basedir,
		*client_basedir,
		*pkginst;
extern int	errno,
		sortflag,
		warnflag,
		pkg_admin_server;

extern struct pinfo
		*eptstat();
extern void	progerr(),
		logerr(),
		quit();
extern int	finalck(),
		srchcfile(),
		putcfile();
extern char	*getenv(),
		*get_mount_point(),
		*get_remote_path();

#define ERR_WRITE \
"write of intermediate contents file failed"

static char *fixpath();

dofinal(fp, fpo, rmflag, myclass)
FILE	*fp;
FILE	*fpo;
int	rmflag;
char	*myclass;
{
	struct cfent entry;
	struct pinfo *pinfo;
	int	n, indx, dbchg;
	char	*save_path, *special, *mountp;
	char	path[PATH_MAX];

	entry.pinfo = NULL;
	indx = 0;
	while(eptlist && eptlist[indx] && (eptlist[indx]->ftype == 'i'))
		indx++;

	dbchg = 0;
	while(n = srchcfile(&entry, "*", fp, fpo)) {
		if(n < 0) {
			progerr(gettext("bad entry read in contents file"));
			logerr("pathname=%s", entry.path);
			logerr("problem=%s", errstr);
			quit(99);
		}
		if(myclass && strcmp(myclass, entry.pkg_class)) {
			if(putcfile(&entry, fpo)) {
				progerr(gettext(ERR_WRITE));
				quit(99);
			}
			continue;
		}

		pinfo = entry.pinfo;
		while(pinfo) {
			if(!strcmp(pkginst, pinfo->pkg))
				break;
			pinfo = pinfo->next;
		}
		if(pinfo) {
			if(rmflag && (pinfo->status == '-')) {
				dbchg++;
				(void) eptstat(&entry, pkginst, '@');
				if(entry.npkgs)
					if(putcfile(&entry, fpo)) {
						progerr(gettext(ERR_WRITE));
						quit(99);
					}
				continue;
			} else if(!rmflag && (pinfo->status == '+')) {
				dbchg++;

				/*
				 * Don't install or verify objects for remote,
				 * read-only filesystems.  We need only flag
				 * them as shareable from some server.  Otherwise,
				 * ok to do final check.
				 */
				n = fsys(fixpath(entry.path));
				if (is_remote_fs(n) && !is_fs_writeable(n))
					pinfo->status = '%';
				else{
					save_path = entry.path;
					entry.path = fixpath(entry.path);
					pinfo->status = (finalck(&entry, 1, 1) ?
						'!' : '\0');
					entry.path = save_path;
					save_path = NULL;
				}
			}
		}

		/*********************************************/
		/*
		 * IMPORTANT!  This code block is very similar
		 * to a code block in pkginstall/instvol.c.  If
		 * you make changes here, you must make a similar
		 * change there, also.
		 */

		save_path = NULL;
		special = NULL;		/* basedir, relative to client */
		mountp = NULL;		/* client's mount point */

		/*
		 * If object is to reside on a remote filesystem,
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
		 * are recorded in the client's pkg database.
		 */
		n = fsys(fixpath(entry.path));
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
		 * to record, then we need to strip the server-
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
			for( ; entry.path[n] == '/'; n++);

			/* Replace with client-relative prefix */
			if (strcmp(special, "/"))
				sprintf(path, "%s/%s", special,
						&entry.path[n]);
			else
				sprintf(path, "/%s", &entry.path[n]);
			save_path = entry.path;

			/* Path to record in database */
			entry.path = path;

			/*
			 * A final sort of the database is required
			 * because client paths recorded at finalization
			 * time will be different that the paths recorded
			 * during the preliminary installf.
			 */
			sortflag++;
		}

		/* Output entry to contents file. */
		if(putcfile(&entry, fpo)) {
			progerr(gettext(ERR_WRITE));
			quit(99);
		}

		/* Restore original server-relative path, if needed */
		if (save_path != NULL) {
			entry.path = save_path;
			save_path = NULL;
		}
		/*********************************************/
	}
	return(dbchg);
}

/*
   this routine returns a path with the correct basedir appended.
 	if the pathin already has basedir on it it just returns.
	if the pathin does not then the prepend is done.
*/

extern char *install_root;
extern char *get_origpath ();

char
*fixpath(char *path)
{

	char *tmppath, *tmp2path;

	if (!install_root)
		return(path);

	if((tmppath = (char *) calloc(1, (strlen(path)+strlen(install_root))))
		== NULL){
		progerr(gettext("memory allocation error in do final"));
		quit(99);
	}
	(void) strcpy(tmppath, install_root);
	(void) strcat(tmppath, path);
	return (tmppath);
}

