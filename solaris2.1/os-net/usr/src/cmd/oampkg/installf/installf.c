/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)installf.c	1.7	92/07/14 SMI"	/* SVr4.0 1.10.1.1	*/

/*  5-20-92	added newroot function */

#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <locale.h>
#include "install.h"

#define LSIZE	1024
#define MALSIZ	164

#define ERR_MEMORY	"memory allocation failure, errno=%d"
#define ERR_MAJOR 	"invalid major number <%s> specified for <%s>"
#define ERR_MINOR 	"invalid minor number <%s> specified for <%s>"
#define ERR_MODE	"invalid mode <%s> specified for <%s>"
#define ERR_RELPATH 	"relative pathname <%s> not permitted"
#define ERR_LINK	"invalid link specification <%s>"
#define ERR_LINKFTYPE	"ftype <%c> does not match link specification <%s>"
#define ERR_LINKARGS	"extra arguments in link specification <%s>"
#define ERR_LINKREL	"relative pathname in link specification <%s>"
#define ERR_FTYPE	"invalid ftype <%c> for <%s>"
#define ERR_ARGC 	"invalid number of arguments for <%s>"
#define ERR_SPECALL	"ftype <%c> requires all fields to be specified"

extern char	*classname;
extern int	errno, eptnum;
extern struct cfent 
		**eptlist;

extern void	*calloc(),
		*realloc(),
		exit(), 
		usage(),
		progerr(),
		quit(),
		canonize(),
		qsort();
extern char	*pathdup();
extern char 	*fixpath(); /* added for newroot */
extern long	strtol();
extern int	gpkgmap();
extern int	no_pathedit;	/* added for newroot */
extern char	*install_root;
static int	validate();
int		cfentcmp();
char		*orig_path ();
char		*basedir;

installf(argc, argv)
int argc;
char *argv[];
{
	struct cfent *new;
	char	line[LSIZE];
	char	*largv[8];
	int	myerror;

	if(strcmp(argv[0], "-")) {
		if(argc < 1)
			usage(); /* at least pathname is required */
		eptlist = (struct cfent **) calloc(2, sizeof(struct cfent *));
		eptlist[0] = new = (struct cfent *) calloc(1, 
			sizeof(struct cfent));
		eptnum = 1;

		/* use command line arguments as entry input */

		argv[0] = orig_path(argv[0]); /* remove newroot */

		if(validate(new, argc, argv))
			quit(1);
		return(0);
	} 

	/* read stdin to obtain entries, which need to be sorted */
	eptnum = 0;
	myerror = 0;
	eptlist = (struct cfent **) calloc(MALSIZ, sizeof(struct cfent *));
	while(fgets(line, LSIZE, stdin) != NULL) {
		argc = 0;
		argv = largv;
		argv[argc++] = strtok(line, " \t\n");
		while(argv[argc] = strtok(NULL, " \t\n"))
			argc++;

		if(argc < 1)
			usage(); /* at least pathname is required */
			
		new = (struct cfent *) calloc(1, sizeof(struct cfent));
		if(new == NULL) {
			progerr(gettext(ERR_MEMORY), errno);
			quit(99);
		}
		if(validate(new, argc, argv))
			myerror++;
		eptlist[eptnum] = new;
		if((++eptnum % MALSIZ) == 0) { 
			eptlist = (struct cfent **) realloc((void *)eptlist, 
			   (unsigned) (sizeof(struct cfent *) * 
			   (eptnum+MALSIZ)));
			if(!eptlist) {
				progerr(gettext(ERR_MEMORY), errno);
				quit(99);
			}
		}
	}
	eptlist[eptnum] = (struct cfent *)NULL;
	qsort((char *)eptlist, (unsigned)eptnum, sizeof(struct cfent *), 
		cfentcmp);
	return(myerror);
}

static int
validate(ept, argc, argv)
struct cfent *ept;
int	argc;
char	*argv[];
{
	char	*ret, *pt;
	int	n, allspec;

	/* initialize cfent structure */
	ept->pinfo = (struct pinfo *) 0;
	(void) gpkgmap(ept, NULL);

	n = allspec = 0;
	if(classname)
		(void) strncpy(ept->pkg_class, classname, CLSSIZ);

	ept->path = pathdup(argv[n++]);
	canonize(ept->path);
	if(ept->path[0] != '/') {
		progerr(gettext(ERR_RELPATH), ept->path);
		return(1);
	}
	if(pt = strchr(ept->path, '=')) {
		/* links specifications should be handled right here */
		ept->ftype = ((n >= argc) ? 'l' : argv[n++][0]);
		if(!pt[1]) {
			progerr(gettext(ERR_LINK), ept->path);
			return(1);
		}
		if(argc != n) {
			progerr(gettext(ERR_LINKARGS), ept->path);
			return(1);
		}
		if(!strchr("sl", ept->ftype)) {
			progerr(gettext(ERR_LINKFTYPE), ept->ftype, ept->path);
			return(1);
		}
		ept->ainfo.local = pathdup(pt+1);
		canonize(ept->ainfo.local);
		if(ept->ainfo.local[0] != '/') {
			progerr(gettext(ERR_LINKREL), ept->path);
			return(1);
		}
		*pt = '\0'; /* cut off pathname at the = sign */
		return(0);
	} else if(n >= argc) {
		/* we are expecting to change object's contents */
		return(0);
	}

	ept->ftype = argv[n++][0];
	if(strchr("sl", ept->ftype)) {
		progerr(gettext(ERR_LINK), ept->path);
		return(1);
	} else if(!strchr("?fvedxcbp", ept->ftype)) {
		progerr(gettext(ERR_FTYPE), ept->ftype, ept->path);
		return(1);
	}

	if(ept->ftype == 'b' || ept->ftype == 'c') {
		if(n < argc) {
#ifdef SUNOS41
			ept->ainfo.xmajor = strtol(argv[n++], &ret, 0);
#else
			ept->ainfo.major = strtol(argv[n++], &ret, 0);
#endif
			if(ret && *ret) {
				progerr(gettext(ERR_MAJOR), argv[n-1], ept->path);
				return(1);
			}
		} 
		if(n < argc) {
#ifdef SUNOS41
			ept->ainfo.xminor = strtol(argv[n++], &ret, 0);
#else
			ept->ainfo.minor = strtol(argv[n++], &ret, 0);
#endif
			if(ret && *ret) {
				progerr(gettext(ERR_MINOR), argv[n-1], ept->path);
				return(1);
			}
			allspec++;
		} 
	} 

	allspec = 0;
	if(n < argc) {
		ept->ainfo.mode = strtol(argv[n++], &ret, 8);
		if(ret && *ret) {
			progerr(gettext(ERR_MODE), argv[n-1], ept->path);
			return(1);
		}
	}
	if(n < argc)
		(void) strncpy(ept->ainfo.owner, argv[n++], ATRSIZ);
	if(n < argc) {
		(void) strncpy(ept->ainfo.group, argv[n++], ATRSIZ);
		allspec++;
	}
	if(strchr("dxbcp", ept->ftype) && !allspec) {
		progerr(gettext(ERR_ARGC), ept->path);
		progerr(gettext(ERR_SPECALL), ept->ftype);
		return(1);
	}
	if(n < argc) {
		progerr(gettext(ERR_ARGC), ept->path);
		return(1);
	}
	return(0);
}

int
cfentcmp(ept1, ept2)
struct cfent **ept1, **ept2;
{
	return(strcmp((*ept1)->path, (*ept2)->path));
}

char *orig_path(char *path)
{
/*
   this routine takes path and removes install_root from the path
   if it has already been appended.  To determine if install_root 
   has been appended first check for basedir.  If basedir is in
   the path remove install_root from the path.
*/
	if (no_pathedit || !install_root || (install_root[0] == NULL))
		return(path);
	if (strstr(path, basedir) != path)
		return(path);
	if (strstr(path, install_root) == path)
		return (path+strlen(install_root));
	else 
		return (path);
}

