/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)getbase.c	1.9	92/08/02 SMI"       /* SVr4.0 1.8.2.1 */

/*  5-20-92	added newroot functions */

#include <stdio.h>
#include <limits.h>
#include <valtools.h>
#include <string.h>
#include <locale.h>
#include "install.h"

extern struct admin
		adm;

extern char	*msgtext,
		pkgloc[],
		*pkginst;

extern int	nointeract,
		pkg_admin_server;

extern void	progerr(),
		quit(),
		echo(),
		ptext(),
		putparam(),
		mappath();
extern int	isdir(),
		is_remote_fs(),
		ckyorn(),
		ckpath(),
		mkdir();
extern char	*qstrdup(),
		*get_remote_path(),
		*pkgparam(),
		*getenv();

extern char	*install_root;

/*  This strange code is to get around a BUG in the optimizer for 
    JUPITER FCS c compiler.   */

char		Orig_basedir[PATH_MAX];
char		*orig_basedir = Orig_basedir;

#define MSG_REQBASEDIR \
"Installation of this package requires a base directory."

#define MSG_MUSTEXIST \
"\\nThe selected base directory <%s> must exist \
before installation is attempted."

#define MSG_YORNPRMPT \
"Do you want this directory created now"

#define MSG_PROMPT \
"Enter path to package base directory"

#define MSG_HELP \
"Installation of this package requires that \
a UNIX directory be available for installation \
of appropriate software.  This directory may \
be part of any mounted filesystem, or may \
itself be a mount point.  In general, it is \
unwise to select a base directory which already \
contains other files and/or directories."

#define	ERR_MEMORY "getbase: insuffient memory"

char	*basedir = NULL;
char	bdir[PATH_MAX];

static void	mkbasedir();
static char	*expand_path();

void
getbase() 
{
	char	path[PATH_MAX];
	int	n;

	/* check to see if the package BASEDIR was
	 * already defined during a previous installation
	 * of this package instance
	 */
	basedir = pkgparam(pkginst, "BASEDIR");
	if((basedir != NULL) && basedir[0]) {
		basedir = expand_path(basedir);
		canonize(basedir);
		strcpy(orig_basedir, basedir);
		if (install_root){ /* added for newroot functions */
			(void)sprintf(bdir,"%s%s",install_root, basedir);
			basedir = bdir;
			canonize(basedir);
			putparam("BASEDIR", basedir);
		}
		mkbasedir(0);	/* no interaction */
		return;
	}

	/* check to see if the package developer thought
	 * this package was relocatable by providing a
	 * default value for BASEDIR
	 */
	basedir = getenv("BASEDIR");
	if((basedir == NULL) || !basedir[0])
		return;

	basedir = expand_path(basedir);
	canonize(basedir);
	if(install_root){
		(void)sprintf(bdir,"%s%s",install_root, basedir);
		strcpy(orig_basedir, basedir);
		basedir = bdir;
		canonize(basedir);
		putparam("BASEDIR", basedir);
	}

	/* check package administration to see if
	 * the basedir admin parameter was provided
	 */
	if((adm.basedir != NULL) && strcmp(adm.basedir, "ask")) {
		if(strcmp(adm.basedir, "default")) {
			basedir = adm.basedir;
			basedir = expand_path(basedir);
			canonize(basedir);
			if (install_root){ /* added for newroot functions */
				(void)sprintf(bdir,"%s%s",install_root, basedir);
				strcpy(orig_basedir, basedir);
				basedir = bdir;
				canonize(basedir);
			}
			mappath(2, basedir); /* expand any package variables */
		} else
			/*
			 * If we get here, we'll be using the BASEDIR
			 * env. variable, which `basedir' currently
			 * points to.  BUT the memory for that variable
			 * will be re-allocated in the routine putparam(),.
			 * Thus, we need to get a copy.
			 */
			basedir = qstrdup(basedir);

		mkbasedir(0);
		return;
	} else if(nointeract) {
		msgtext = MSG_REQBASEDIR;
		ptext(stderr, msgtext);
		quit(5);
	}

	mappath(2, basedir); /* expand any package variables */

	/* interact with user to determine base directory */
	if(n = ckpath(path, P_ABSOLUTE|P_DIR|P_WRITE, basedir, 
	   NULL, gettext(MSG_HELP), gettext(MSG_PROMPT)))
		quit(n);
	basedir = qstrdup(path);
	mkbasedir(1);
}

static void
mkbasedir(flag) 
int	flag;
{
	char	ans;
	int	n;

	basedir = expand_path(basedir);

	if(isdir(basedir)) {
		if(flag) {
			/* interact to confirm directory creation */
			ptext(stderr, MSG_MUSTEXIST, basedir);
			if(nointeract)
				quit(5);

			if(n = ckyorn(&ans, NULL, NULL, NULL, gettext(MSG_YORNPRMPT)))
				quit(n);
			if(ans != 'y')
				quit(3);
		}
		if(mkdir(basedir, 0755)) {
			progerr(gettext("unable to make directory <%s>"), basedir);
			quit(99);
		}
	}

	echo("Using <%s> as the package base directory.", basedir);
	putparam("BASEDIR", basedir);
}


getbase_client()
{
	char	*client_basedir;
	char	*basedir;
	int	n;

	basedir = getenv("BASEDIR");
	if((basedir == NULL) || !basedir[0])
		return;

	if (!pkg_admin_server) {
		if (install_root)
			putparam("CLIENT_BASEDIR", orig_basedir);
		else
			putparam("CLIENT_BASEDIR", basedir);
		return;
	}

	client_basedir = getenv("CLIENT_BASEDIR");
	if (!client_basedir || (client_basedir[0] == NULL)) {
		n = fsys(basedir);
		if (is_remote_fs(n))
			putparam("CLIENT_BASEDIR", get_remote_path(n));
		else {
			if (install_root)
				putparam("CLIENT_BASEDIR", orig_basedir);
			else
				putparam("CLIENT_BASEDIR", basedir);
		}
	}
}

/*  bug id 1088906  */
static char
*expand_path(path)
char	*path;
{
	int	i = 0;
	char	spt[PATH_MAX];
	char	*pt, *pt1, *insert_point, *pval;

	if ((pt = strchr(path, '$')) == NULL)
		return (path);

	insert_point = pt;
	pt++;

	for (;;){
		if ((*pt != '/') && (*pt != NULL)){
			spt[i++] = *pt++;
		}else {
			pt1 = pt++;
			break;
		}
	}

	if (spt[0] == NULL)
		return (path);

	spt[i] = NULL;
	pval = getenv(spt);
	if (!pval || (pval[0] == NULL))
		return (path);

	i = insert_point - path;
	pt = (char *) malloc (i + strlen(pval) + strlen(path - i) + 1);
	
	if (pt){
		progerr(gettext(ERR_MEMORY));
		quit (99);
	}

	if (i > 0)
		(void) strncpy(pt, path, i);
	(void) strcat(pt, pval);
	if ((int) strlen(pt1) > 0)
		(void) strcat(pt, pt1);

	return (pt);
}
