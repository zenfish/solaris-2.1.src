/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)main.c	1.10	92/07/14 SMI"	/* SVr4.0  1.13.2.2	*/ 

/*  5-20-92	added newroot function */

#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <pkgstrct.h>
#include <pkginfo.h>
#include <pkglocs.h>
#include <locale.h>
#include "install.h"

extern struct cfent
		**eptlist;
extern int	eptnum;
extern int	optind, errno;
extern int	pkg_admin_server;
extern char	*optarg, *pkgdir;
extern char	**environ;

extern void	free(), exit(), trap(),
		rckdepend(), rckpriv(),
		rckrunlevel(), predepend(),
		setadmin(), delmap(),
		putparam(), lockinst(),
		progerr(), echo(),
		quit();
extern int	access(), chdir(),
		rmdir(), getopt(),
		creat(), unlink(),
		pkgexecl(), setlist(),
		rrmdir();
extern char	*pkgparam(), *getenv(),
		*fpkgparam(), *tempnam(),
		*qstrdup();

#define DEFPATH		"/sbin:/usr/sbin:/usr/bin"
#define ERR_LOCKFILE	"unable to create lockfile <%s>"
#define ERR_CHDIR	"unable to change directory to <%s>"
#define ERR_PKGINFO	"unable to process pkginfo file <%s>"
#define ERR_CLASSES	"CLASSES parameter undefined in <%s>"
#define ERR_TMPFILE	"unable to establish temporary file"
#define ERR_WTMPFILE	"unable to write temporary file <%s>"
#define ERR_RMDIR	"unable to remove directory <%s>"
#define ERR_RMPATH	"unable to remove <%s>"
#define ERR_PREREMOVE	"preremove script did not complete successfully"
#define ERR_POSTREMOVE	"postremove script did not complete successfully"
#define ERR_CASFAIL	"class action script did not complete successfully"
#define MSG_NOTEMPTY	"%s <non-empty directory not removed>"
#define MSG_DIRBUSY	"%s <mount point not removed>"
#define MSG_SHARED	"%s <shared pathname not removed>"
#define MSG_SERVER	"%s <server package pathname not removed>"

struct admin
	adm;		/* holds info about installation admin */
int	reboot;		/* non-zero if reboot required after installation */
int	ireboot;	/* non-zero if immediate reboot required */
int	failflag;	/* non-zero if fatal error has occurred */
int	warnflag;	/* non-zero if non-fatal error has occurred */
int	nointeract;	/* non-zero if no interaction with user should occur */
int	started;
int	nodelete = 0;	/* do not delete file or run scripts */

char	*pkginst;	/* current package (source) instance to process */
char	*prog;		/* the basename of argv[0] */
char	*client_mntdir;	/* mount point for client's basedir */
char	*client_basedir; /* basedir relative to the client */

int	dbchg;
char	*msgtext;
char	pkgloc[PATH_MAX];

static char	pkgbin[PATH_MAX],
		rlockfile[PATH_MAX],
		*admnfile,	/* file to use for installation admin */
		*tmpdir,	/* location to place temporary files */
		**classlist;

static void	rmclass(),
		ckreturn(),
		usage();

extern	char	*get_PKGADM(),
		*get_PKGLOC();
extern void	set_PKGpaths();
static	char	*install_root = NULL;

main(argc, argv)
int	argc;
char	*argv[];
{
	FILE	*fp;
	char	*value, *pt;
	char	script[PATH_MAX],
		path[PATH_MAX],
		param[64];
	int	i, c;
	void	(*func)();

	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	(void)umask(0022);
	prog = strrchr(argv[0], '/');
	if(!prog++)
		prog = argv[0];

	install_root = getenv("PKG_INSTALL_ROOT");

	while ((c = getopt(argc,argv,"Fa:nN:R:?")) != EOF) {
		switch(c) {
		  case 'a':
			admnfile = optarg;
			break;

		  case 'n':
			nointeract++;
			break;

		  case 'N':
			prog = optarg;
			break;
	
		  case 'R':
			install_root = optarg;
			break;

		  case 'F': /* bugid 1092795 */
			nodelete++;
			break;

		  default:
			usage();
		}
	}
	
	set_PKGpaths(install_root);

	lockinst();

	func = signal(SIGINT, trap);
	if(func != SIG_DFL)
		(void) signal(SIGINT, func);
	(void) signal(SIGHUP, trap);

	pkginst = argv[optind++];
	if(optind != argc)
		usage();

	tmpdir = getenv("TMPDIR");
	if(tmpdir == NULL)
		tmpdir = P_tmpdir;

	/*
	 * initialize installation admin parameters 
	 */
	setadmin(admnfile);

	(void) sprintf(pkgloc, "%s/%s", get_PKGLOC(), pkginst);
	(void) sprintf(pkgbin, "%s/install", pkgloc);
	(void) sprintf(rlockfile, "%s/!R-Lock!", pkgloc);

	if(chdir(pkgbin)) {
		progerr(gettext(ERR_CHDIR), pkgbin);
		quit(99);
	}

	echo("\n## Removing installed package instance <%s>", pkginst);
	if(access(rlockfile, 0) == 0)
		echo("(A previous attempt may have been unsuccessful.)");

	/*
	 * process all parameters from the pkginfo file
	 * and place them in the execution environment
	 */
	(void) sprintf(path, "%s/pkginfo", pkgloc);
	if((fp = fopen(path, "r")) == NULL) {
		progerr(gettext(ERR_PKGINFO), path);
		quit(99);
	}

	/* Read the mount table */
	get_mntinfo();

	/* Get mount point of client */
	client_mntdir = getenv("CLIENT_MNTDIR");

	environ = NULL;
	param[0] = '\0';
	while(value = fpkgparam(fp, param)) {
		if(strcmp(param, "PATH"))
			putparam(param, value);
		free(value);
		param[0] = '\0';
	}

	/* If client mount point, add it to pkgremove environment */
	if (client_mntdir != NULL)
		putparam("CLIENT_MNTDIR", client_mntdir);

	/* Get client-relative basedir */
	client_basedir = getenv("CLIENT_BASEDIR");

	(void) fclose(fp);

	if(value = getenv("CLASSES"))
		(void) setlist(&classlist, qstrdup(value));
	else {
		progerr(gettext(ERR_CLASSES), path);
		quit(99);
	}

	(void) sprintf(path, "%s:%s", DEFPATH, PKGBIN);
	putparam("PATH", path);
	putparam("TMPDIR", tmpdir);

#ifndef SUNOS41
	/*
	 *  make sure current runlevel is appropriate
	 */
	rckrunlevel();
#endif

	/*
	 * determine if any packaging scripts provided with
	 * this package will execute as a priviledged user
	 */
	rckpriv();

	/*
	 *  verify package dependencies
	 */
	rckdepend();

	/*
	 *  create lockfile to indicate start of installation
	 */
	started++;
	if(creat(rlockfile, 0644) < 0) {
		progerr(gettext(ERR_LOCKFILE), rlockfile);
		quit(99);
	}

	echo("## Processing package information.");
	delmap(0);

	/*
	 *  execute preremove script, if any
	 */
	(void) sprintf(script, "%s/preremove", pkgbin);
	if(access(script, 0) == 0) {
		echo("## Executing preremove script.");
		ckreturn(pkgexecl(NULL, NULL, SHELL, script, NULL), 
			ERR_PREREMOVE);
	}

	/* reverse order of classes */
	for(i=0; classlist[i]; i++)
		;
	while(--i >= 0)
		if(!nodelete)
			rmclass(classlist[i]);

	if(!nodelete)
		rmclass(NULL);

	/*
	 *  execute postremove script, if any
	 */
	(void) sprintf(script, "%s/postremove", pkgbin);
	if((access(script, 0) == 0) && !nodelete) {
		echo("## Executing postremove script.");
		ckreturn(pkgexecl(NULL, NULL, SHELL, script, NULL),
			ERR_POSTREMOVE);
	}

	echo("## Updating system information.");
	delmap(1);

	if(!warnflag && !failflag) {
		if(pt = getenv("PREDEPEND"))
			predepend(pt);
		(void) chdir("/");
		if(rrmdir(pkgloc))
			warnflag++;
	}
	quit(0);
	/*NOTREACHED*/
}

static void
rmclass(class)
char	*class;
{
	struct cfent	*ept;
	FILE	*fp;
	char	*tmpfile;
	char	script[PATH_MAX];
	char	path[PATH_MAX];
	int	i, n;
	char	tmp_path[PATH_MAX];
	char	*save_path = NULL;	

	if(class == NULL) {
		for(i=0; i < eptnum; i++) {
			if(eptlist[i] != NULL)
				rmclass(eptlist[i]->pkg_class);
		}
		return;
	}

	/* locate class action script to execute */
	(void) sprintf(script, "%s/r.%s", pkgbin, class);
	if(access(script, 0)) {
		(void) sprintf(script, "%s/r.%s", PKGSCR, class);
		if(access(script, 0))
			script[0] = '\0';
	}
	if(script[0]) {
		tmpfile = tempnam(tmpdir, "RMLIST");
		if(tmpfile == NULL) {
			progerr(gettext(ERR_TMPFILE));
			quit(99);
		}
		if((fp = fopen(tmpfile, "w")) == NULL) {
			progerr(gettext(ERR_WTMPFILE), tmpfile);
			quit(99);
		}
	}
	echo("## Removing pathnames in <%s> class", class);

	/* process paths in reverse order */
	i = eptnum;
	while(--i >= 0) {
		ept = eptlist[i];
		if((ept == NULL) || strcmp(class, ept->pkg_class))
			continue;
		
		/* save the path, and prepend the install_root */

		if(install_root && (install_root[0] != NULL)){
			save_path = ept->path;
			strcpy(tmp_path, install_root);
			strcat(tmp_path, ept->path);
			ept->path = tmp_path;
		}

		if(!ept->ftype)
			echo(MSG_SHARED, ept->path);
		else if(script[0]) {
			(void) fprintf(fp, "%s\n", ept->path);
		     }
		else if(strchr("dx", ept->ftype)) {
			strcpy(path, ept->path);

			/*
			 * If we do have a client-relative path, then
			 * we need to strip the client-relative basedir
			 * that is prepended to the object path, and
			 * replace it with the client's mount point
			 * on the server.
			 */
			if (pkg_admin_server && client_mntdir && client_basedir) {
				n = strlen(client_basedir);
				for( ; ept->path[n] == '/'; n++);
				sprintf(path, "%s/%s", client_mntdir, &ept->path[n]);
			}

			if(rmdir(path)) {
				/* remove directory */
				if (ept->pinfo->status == '%')
					/*
					 * Directory is owned by a server
					 * on the network.
					 */
					echo(MSG_SERVER, path);
				else if(errno == EBUSY)
					echo(MSG_DIRBUSY, path);
				else if(errno == EEXIST)
					echo(MSG_NOTEMPTY, path);
				else if(errno != ENOENT) {
					progerr(gettext(ERR_RMDIR), path);
					warnflag++;
				}
			} else
				echo("%s", path);

		} else {
			strcpy(path, ept->path);

			/*
			 * If we do have a client-relative path, then
			 * we need to strip the client-relative basedir
			 * that is prepended to the object path, and
			 * replace it with the client's mount point
			 * on the server.
			 */
			if (pkg_admin_server && client_mntdir && client_basedir) {
				n = strlen(client_basedir);
				for( ; ept->path[n] == '/'; n++);
				sprintf(path, "%s/%s", client_mntdir, &ept->path[n]);
			}

			if(unlink(path)) {
				if (ept->pinfo->status == '%')
					/*
					 * File does not exist.  Note
					 * if it is owned by a server.
					 */
					echo(MSG_SERVER, path);
				else if(errno != ENOENT) {
					progerr(gettext(ERR_RMPATH), path);
					warnflag++;
				}
			} else
				echo("%s", path);
		}
		
		/* restore the original path */

		if (install_root && (install_root[0] != NULL))
			ept->path = save_path;

		/* free memory allocated for this entry;
		 * memory used for pathnames will be freed
		 * later by a call to pathdup() */
		free(ept);
		eptlist[i] = NULL;
	}
	if(script[0]) {
		(void) fclose(fp);
		ckreturn(pkgexecl(tmpfile, NULL, SHELL, script, NULL),
			ERR_CASFAIL);
	}
}

static void
ckreturn(retcode, msg)
int	retcode;
char	*msg;
{
	switch(retcode) {
	  case 2:
	  case 12:
	  case 22:
		warnflag++;
		/* fall through */
		if(msg)
			progerr(gettext(msg));
	  case 10:
	  case 20:
		if(retcode >= 10)
			reboot++;
		if(retcode >= 20)
			ireboot++;
		/* fall through */
	  case 0:
		break; /* okay */

	  case -1:
		retcode = 99;
	  case 99:
	  case 1:
	  case 11:
	  case 21:
	  case 4:
	  case 14:
	  case 24:
	  case 5:
	  case 15:
	  case 25:
		if(msg)
			progerr(gettext(msg));
		/* fall through */
	  case 3:
	  case 13:
	  case 23:
		quit(retcode);
		/* NOT REACHED */
	  default:
		if(msg)
			progerr(gettext(msg));
		quit(1);
	}
}

static void
usage()
{
	(void) fprintf(stderr, gettext("usage: %s [-a admin] [-n] pkginst\n"), prog);
	exit(1);
}
