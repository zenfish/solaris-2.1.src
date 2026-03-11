/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)main.c	1.7	92/07/14 SMI"       /* SVr4.0 1.13.3.1 */

/*  5-20-92	added newroot function */

#include <stdio.h>
#include <fcntl.h>
#include <ctype.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/errno.h>
#include <pkginfo.h>
#include <limits.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <pkglocs.h>
#include <locale.h>
#include "install.h"


extern char	*optarg, *errstr;
extern char	dbst;
extern int	optind;
extern int	errno;
extern int	pkg_admin_server;

extern void	*calloc();
extern int	pkgnmchk(),
		pkgdbmerg(),
		ocfile(),
		swapcfile(),
		averify(),
		installf(),
		dofinal(),
		unlink(),
		getopt();
extern long	atol();
extern void	progerr(),
		logerr(),
		removef(),
		canonize(),
		exit();
extern char	*mktemp(), 
		*getenv(), 
		*pkgparam(), 
		*fpkginst();

int		no_pathedit;
extern char	*get_PKGADM(),
		*get_PKGLOC();
extern void	set_PKGpahts();


#define BASEDIR	"/BASEDIR/"

#define INSTALF	(*prog == 'i')
#define REMOVEF	(*prog == 'r')

#define ERR_CLASSLONG	"classname argument too long"
#define ERR_CLASSCHAR	"bad character in classname"
#define ERR_INVAL	"package instance <%s> is invalid"
#define ERR_NOTINST	"package instance <%s> is not installed"
#define ERR_MERG	"unable to merge contents file"
#define ERR_SORT	"unable to sort contents file"

#define	CMD_SORT	"sort +0 -1"

char	*prog;
char	*classname = NULL;
char	*basedir;
char	*client_basedir;

struct cfent
	**eptlist;
char	*pkginst;
int	eptnum,
	warnflag,
	sortflag,
	nointeract,
	nosetuid, 
	nocnflct;

void	quit(),
	usage();

char	*get_remote_path();
char 	*install_root = NULL;


main(argc,argv)
int	argc;
char	**argv;
{
	FILE	*mapfp, *tmpfp, *pp;
	struct mergstat *mstat;
	char	*pt;
	int	c, n, dbchg;
	int	fflag = 0;
	char	*cmd;
	char	line[1024];

	char 	*pout; /* bug id 1081605 */
	char	outbuf[PATH_MAX];
	char 	basepath[PATH_MAX];

	(void) signal(SIGHUP, exit);
	(void) signal(SIGINT, exit);
	(void) signal(SIGQUIT, exit);

	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	get_mntinfo();

	/* Get the install root and orig_basedir  (added for newroot option) */

	install_root = getenv("PKG_INSTALL_ROOT");

	/* Get BASEDIR, default to /  */
	basedir = getenv("BASEDIR");

	/* Get CLIENT_BASEDIR, default to BASEDIR  */
	client_basedir = getenv("CLIENT_BASEDIR");
	if (!pkg_admin_server || !client_basedir || (client_basedir[0] == NULL))
		client_basedir = basedir;


	prog = strrchr(argv[0], '/');
	if(!prog++)
		prog = argv[0];

	while ((c = getopt(argc,argv,"c:fR:?")) != EOF) {
		switch(c) {
		  case 'f':
			fflag++;
			break;

		  case 'c':
			classname = optarg;
			/* validate that classname is acceptable */
			if(strlen(classname) > (size_t)CLSSIZ) {
				progerr(gettext(ERR_CLASSLONG));
				exit(1);
			}
			for(pt=classname; *pt; pt++) {
				if(!isalpha(*pt) && !isdigit(*pt)) {
					progerr(gettext(ERR_CLASSCHAR));
					exit(1);
				}
			}
			break;

		  case 'R':	/* added for newroot option */
			no_pathedit++;
			install_root = optarg;
			break;

		  default:
			usage();
		}
	}

	/* the following is used to setup the environment.  */

	if (!basedir || (basedir[0] == NULL)){
		basedir = "/";
		if (install_root && (install_root[0] != NULL)){
			(void) sprintf(basepath, "%s/%s",install_root, basedir);
			canonize(basepath);
			basedir = basepath;
		}
	}

	(void)set_PKGpaths(install_root);

	sortflag = 0;
	pkginst = argv[optind++];
	if(fflag) {
		/* installf and removef must only have pkginst */
		if(optind != argc)
			usage();
	} else {
		/* installf and removef must have at minimum
		 * pkginst & pathname specified on command line 
		 */
		if(optind > argc)
			usage();
	}
	if(REMOVEF) {
		if(classname)
			usage();
	}
	if(pkgnmchk(pkginst, "all", 0)) {
		progerr(gettext(ERR_INVAL), pkginst);
		exit(1);
	}
	if(fpkginst(pkginst, NULL, NULL) == NULL) {
		progerr(gettext(ERR_NOTINST), pkginst);
		exit(1);
	}

	if(ocfile(&mapfp, &tmpfp))
		exit(1);

	if(fflag)
		dbchg = dofinal(mapfp, tmpfp, REMOVEF, classname);
	else {
		if(INSTALF) {
			dbst = '+';
			if(installf(argc-optind, &argv[optind]))
				quit(1);
		} else {
			dbst = '-';
			removef(argc-optind, &argv[optind]);
		}

		/*
		 * alloc an array to hold information about how each
		 * entry in memory matches with information already
		 * stored in the "contents" file
		 */
		mstat = (struct mergstat *) calloc((unsigned int)eptnum, 
			sizeof(struct mergstat));

		dbchg = pkgdbmerg(mapfp, tmpfp, eptlist, mstat, 0);
		if(dbchg < 0) {
			progerr(gettext(ERR_MERG));
			quit(99);
		}
	}
	(void) fclose(mapfp);
	if(dbchg) {
		if(swapcfile(tmpfp, pkginst))
			quit(99);
	}

	if(REMOVEF && !fflag) {
		for(n=0; eptlist[n]; n++) {
			if(!mstat[n].shared) {
				/*
				 * Only output paths that can be deleted.
				 * so need to skip if the object is owned
				 * by a remote server.
				 */
				if (eptlist[n]->pinfo &&
				    (eptlist[n]->pinfo->status == '%'))
					continue;

				c = 0;
				if (client_basedir && !install_root){
					c = strlen(client_basedir);
					(void) sprintf(outbuf, "%s/%s\n", 
				     	     basedir, &(eptlist[n]->path[c]));
				}
				else if (install_root)
					(void) sprintf(outbuf, "%s/%s\n",
					  install_root, &(eptlist[n]->path[c]));
				else
					(void) sprintf(outbuf, "%s\n", 
					     &(eptlist[n]->path[c]));
				canonize(outbuf);
                                printf("%s",outbuf);
			}
		}
	} else if(INSTALF && !fflag) {
		for(n=0; eptlist[n]; n++) {
			if(strchr("dxcbp", eptlist[n]->ftype)) {
				(void) averify(1, &eptlist[n]->ftype, 
				   eptlist[n]->path, &eptlist[n]->ainfo);
			}
		}
	}

	/* Sort the contents files if needed */
	if (sortflag) {
		warnflag = ocfile(&mapfp, &tmpfp);
		if (!warnflag) {
			cmd = (char *)malloc(strlen(CMD_SORT) +
				strlen(get_PKGADM()) + strlen("/contents") + 5);
			sprintf(cmd, "%s %s/contents", CMD_SORT, get_PKGADM());
			pp = popen(cmd, "r");
			if (pp == NULL) {
				(void) fclose(mapfp);
				(void) fclose(tmpfp);
				free(cmd);
				progerr(gettext(ERR_SORT));
				return (1);
			}
			while (fgets(line, 1024, pp) != NULL) {
				if (line[0] != '#')
					fputs(line, tmpfp);
			}
			(void) fclose(mapfp);
			free(cmd);
			pclose(pp);
			if (swapcfile(tmpfp, pkginst))
				quit(99);
		}
	}
	return(warnflag ? 1 : 0);
}

void
quit(n)
int n;
{
	exit(n);
}

void
usage()
{
	if(REMOVEF) {
		(void) fprintf(stderr, gettext("usage:\n\
\t%s pkginst path [path ...]\n\
\t%s -f pkginst\n"),
			       prog, prog);
	} else {
		(void) fprintf(stderr, gettext("usage:\n\
\t%s [-c class] <pkginst> <path>\n\
\t%s [-c class] <pkginst> <path> <specs>\n\
\t   where <specs> may be defined as:\n\
\t\tf <mode> <owner> <group>\n\
\t\tv <mode> <owner> <group>\n\
\t\te <mode> <owner> <group>\n\
\t\td <mode> <owner> <group>\n\
\t\tx <mode> <owner> <group>\n\
\t\tp <mode> <owner> <group>\n\
\t\tc <major> <minor> <mode> <owner> <group>\n\
\t\tb <major> <minor> <mode> <owner> <group>\n\
\t\ts <path>=<srcpath>\n\
\t\tl <path>=<srcpath>\n\
\t%s [-c class] -f pkginst\n"),
			       prog, prog, prog);
	}
	exit(1);
}
