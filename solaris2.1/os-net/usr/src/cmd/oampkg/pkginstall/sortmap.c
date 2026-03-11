/*      Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*        All Rights Reserved   */

/*      THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T     */
/*      The copyright notice above does not evidence any        */
/*      actual or intended publication of such source code.     */

#ident	"@(#)sortmap.c	1.5	92/07/14 SMI"       /* SVr4.0 1.11.1.1 */

/*  5-20-92	add newroot functions */


/*
 *	warning     Warning      WARNING      !!!! WARNING !!!!
 *
 *  	warning will robinson.....dr smith is at it again.
 *
 *	The following code works in a strange and convoluted way.  It
 *	checks to see if install_root is being used.  IF not it just
 *	merges the pkgmap and contents file using pkgdbmerg.
 *
 *	If install_root is being used, the original basedir is 
 *	is used by setting basedir to original basedir, and doing
 * 	a putparam on BASEDIR.  Then the normal sortmap and pkgdbmerg
 *	are done.  This gets the contents file updated with the correct
 *	paths.  Then the basedir is restored to the install_root/basedir
 * 	and BASEDIR is replaced in the environment using putparam.  Now
 *	the pkgmap is rewound, and reread into the eptlist structure.
 *	
 *	This way eptlist contains actual install paths, and the content
 *	file contains the correct path relative to the client.
 *
 *	The main reason this was done was to keep the library routines as
 *	close to unchanged as possible.  This minimizes changes in the
 *	other packaging utilities.
*/

#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <pkglocs.h>
#include <locale.h>
#include "install.h"
struct cfent	
		**eptlist;
struct mergstat
		*mstat;

extern char	**class;
extern int	dbchg;

extern void	*calloc(),
		free(),
		progerr(),
		quit(),
		echo();
extern int	pkgdbmerg();

extern char	*get_PKGADM();  /* added for newroot function */

extern struct cfent	**procmap();

extern char	*install_root;
extern char	*basedir;
int
sortmap(pkgmapfp, mapfp, tmpfp)
FILE	*pkgmapfp, *mapfp, *tmpfp;
{
	int	i, n, nparts;
	char	t_contents[PATH_MAX];
	char	*basedir_save = NULL;
	
	echo("## Processing package information.");
	
	if (install_root){
		basedir_save = basedir;
		basedir = basedir + strlen(install_root);
		set_fixpath(install_root);
		putparam("BASEDIR", basedir);
	}
	/*
	 * read the pkgmap provided by this package into
	 * memory; map parameters specified in the pathname
	 * and sort in memory by pathname
	 */
	(void) fseek(pkgmapfp, 0L, 0); /* rewind input file */
	eptlist = procmap(pkgmapfp, 2);
	if(eptlist == NULL) {
		progerr(gettext("unable to process pkgmap"));
		quit(99);
	}

	echo("## Processing system information.");

	/* 
	 * calculate the number of parts in this package
	 * by locating the entry with the largest "volno"
	 * associated with it
	 */
	nparts = 0;
	for(i=0; eptlist[i]; i++) {
		n = eptlist[i]->volno;
		if(n > nparts)
			nparts = n;
	}

	/*
	 * alloc an array to hold information about how each
	 * entry in memory matches with information already
	 * stored in the "contents" file
	 */
	if(mstat)
		free(mstat);
	mstat = (struct mergstat *)calloc((unsigned)i, sizeof(struct mergstat));

	/* truncate the t.contents file to 0 length */
	(void) sprintf(t_contents, "%s/t.contents", get_PKGADM());
	if(truncate(t_contents, 0) != 0) {
		progerr(gettext("unable to truncate temporary contents file"));
		quit(99);
	}	
	dbchg = pkgdbmerg(mapfp, tmpfp, eptlist, mstat, 60);
	if(dbchg < 0) {
		progerr(gettext("unable to merge package and system information"));
		quit(99);
	}
	if (install_root){
		basedir = basedir_save;
		putparam ("BASEDIR", basedir);
		(void) fseek(pkgmapfp, 0L, 0); /* rewind input file */
		eptlist = procmap(pkgmapfp, 2);
		if(eptlist == NULL) {
			progerr(gettext("unable to process pkgmap"));
			quit(99);
		}
	}
	return(nparts);
}
