/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)instvol.c	1.9	92/08/02 SMI"	  /* SVr4.0 1.17.1.2 */

/*  5-20-92	add newroot functions */

#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <sys/types.h>
#include <locale.h>
#include <pkgstrct.h>
#include <pkgdev.h>
#include <pkglocs.h>
#include "install.h"
#include <archives.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <stdlib.h>
#include <unistd.h>
#define		CPIOPROG	"/usr/bin/cpio"
#define		ZCATPROG	"/usr/bin/zcat"
static		int	do_cpio(char *, int *);
extern		char	*rw_block_size;
extern		int	debug;
extern		char	*basedir;

extern struct pkgdev
		pkgdev;
extern struct cfent 
		**eptlist;
extern struct mergstat
		*mstat;
extern char	tmpdir[],
		pkgsav[],
		pkgbin[],
		errbuf[],
		instdir[],
		*errstr,
		*pkginst,
		**class;
extern unsigned nclass;
extern int	dbchg,
		errno,
		nosetuid,
		nocnflct,
		warnflag,
		pkg_admin_server;

extern char	*qstrdup(),
		*srcpath(),
		*get_remote_path(),
		*get_mount_point(),
		*getenv();
extern struct pinfo
		*eptstat();
extern void	*calloc(),
		progerr(),
		logerr(),
		ckreturn(),
		pkgvolume(),
		backup(),
		echo(),
		quit();
extern int	access(),
		chdir(),
		cppath(),
		averify(),
		cverify(),
		finalck(),
		ocfile(),
		srchcfile(),
		swapcfile(),
		putcfile(),
		pkgexecl(),
		fsys(),
		is_remote_fs(),
		is_fs_writeable();

extern char	*install_root;

#define ck_efile(s, p)	\
		((p->cinfo.modtime >= 0) && \
		p->ainfo.local && \
		cverify(0, &p->ftype, s, &p->cinfo))

#define LSIZE	(2*PATH_MAX+1)

#define ERR_CASFAIL	"class action script did not complete successfully"
#define ERR_TMPFILE	"unable to open temp file <%s>"
#define ERR_CORRUPT	"source path <%s> is corrupt"
#define ERR_CHDIR	"unable to change directory to <%s>"
#define ERR_CFBAD	"bad entry read of contents file"
#define ERR_CFMISSING	"missing entry in contents file for <%s>"
#define ERR_CPIO_OPEN	"do_cpio(): open(%s) failed!"
#define ERR_CPIO_GETWD	"do_cpio(): getwd(%s) failed!"
#define ERR_CPIO_CHDIR	"do_cpio(): chdir(%s) failed!"
#define ERR_DO_CPIO	"do_cpio() failed!"
#define ERR_CPIO_FAIL	"do_cpio(): %s returned a non-zero status!"
#define ERR_CPIO_BADSYS "do_cpio(): system(%s) failed!"
#define ERR_CPIO_FORK	"do_cpio(): fork() failed!"
#define ERR_CPIO_EXECL	"do_cpio(): execl() failed!"
#define ERR_CPIO_EXECV	"do_cpio(): execv() failed!"
#define ERR_CPIO_WAITPID	"do_cpio(): waitpid(%d) failed!"
#define ERR_CPIO_LSEEK	"do_cpio(): lseek(%s) failed!"
/* bug id 1094301  */
#define WRN_PKG		"<%s not installed read only file system>"

static char	**script;
static int	eocflag;
static int	domerg();
static void	findscripts(), endofclass();
static void	fix_attributes (); /* bug id 1096956 */

void
instvol(srcinst, part, nparts)
char	*srcinst;
int	part;
int	nparts;
{
	FILE	*listfp;
	int	i, n, count, tcount;
	int	c;
	char	*listfile,
		*srcp,
		*dstp;
	int	cpio_done = 0;

	if(part == 1) {
		pkgvolume(&pkgdev, srcinst, part, nparts);
		findscripts();
	}

	if (!do_cpio(instdir, &cpio_done)) {
	    progerr(gettext(ERR_DO_CPIO));
	    quit(99);
	}

	if (cpio_done) /* bug id 1096956 */
		fix_attributes ();

	tcount = 0;
	for(i=0; i < nclass; i++) {
		eocflag = count = 0;
		listfp = (FILE *) 0;
		for(;;) {
			n = domerg((count ? 0 : part), nparts, class[i], 
				&srcp, &dstp);
			if(n < 0)
				break; /* no more entries to process */
			if(!tcount++) {
				/* first file to install */
				echo("## Installing part %d of %d.", 
					part, nparts);
			}
			count++;
			if(script[i] && !listfp) {
				/* create list file */
				listfile = tempnam(tmpdir, "list");
				if((listfp = fopen(listfile, "w")) == NULL) {
					progerr(gettext(ERR_TMPFILE), listfile);
					quit(99);
				}
			}
			pkgvolume(&pkgdev, srcinst, part, nparts);
			if(script[i] || strchr("en", eptlist[n]->ftype)) {
				if(ck_efile(srcp, eptlist[n])) {
					progerr(gettext(ERR_CORRUPT), srcp);
					logerr(errbuf);
					warnflag++;
					continue;
				}
			}
			if(script[i]) {
				/* just collect names in a temporary file 
				 * that will be used as the stdin when the
				 * class action script is invoked
				 */
				(void) fprintf(listfp, "%s %s\n", 
					(srcp ? srcp: "/dev/null"), dstp);
			} else {

				/*
				 * For read-only remote filesystems, don't
				 * don't attempt to install the file.
				 */
				c = fsys(dstp);
				if (is_remote_fs(c) &&
				    !is_fs_writeable(c)) {
					mstat[n].attrchg = 0;
					mstat[n].contchg = 0;
					/* bug id 1094301 */
					echo(WRN_PKG, dstp);
					continue;
				}
				/* bug id 1094301 */
				echo(dstp);

				if(srcp) {
				    /* copy from source media to target
				     * path and fix file mode and
				     * permission now in case installation
				     * is halted
				     */
				    if (cpio_done) {
					if(!finalck(eptlist[n], 1, 1)) {
					    /* everything checks here */
					    mstat[n].attrchg = 0;
					    mstat[n].contchg = 0;
					}
				    } else {
					if(cppath(1, srcp, dstp))
						warnflag++;
					else if(!finalck(eptlist[n], 1, 1)) {
					    /* everything checks here */
					    mstat[n].attrchg = 0;
					    mstat[n].contchg = 0;
					}
				    }
				}
			}
		}

		/* we have now completed processing of all pathnames
		 * associated with this volume and class
		 */

		if(script[i]) {
			/* 
			 * execute appropriate class action script
			 * with list of source/destination pathnames
			 * as the input to the script
			 */
			if(chdir(pkgbin)) {
				progerr(gettext(ERR_CHDIR), pkgbin);
				quit(99);
			}
			if(listfp) 
				(void) fclose(listfp);
			if(eocflag) {
				/* since there are no more volumes which
				 * contain pathnames associated with this
				 * class, execute class action script with
				 * the ENDOFCLASS argument; we do this even
				 * if none of the pathnames associated with
				 * this class and volume needed installation
				 * to guarantee the class action script is
				 * executed at least once during package
				 * installation
				 */
				n = pkgexecl((listfp ? listfile : "/dev/null"), 
				   NULL, SHELL, script[i], "ENDOFCLASS", NULL);
				ckreturn(n, ERR_CASFAIL);
			} else if (count) {
				/* execute class action script */
				n = pkgexecl(listfile, NULL, SHELL, script[i], 
					NULL);
				ckreturn(n, ERR_CASFAIL);
			}
		}

		if(eocflag) {
			/* 
			 * finalize merg; this checks to make sure file 
			 * attributes are correct and any links specified
			 * are created
			 */
			endofclass(class[i], (script[i] ? 0 : 1));
		}
	}
	if(tcount == 0)
		echo("## Installation of part %d of %d is complete.", 
			part, nparts);
}

static void
findscripts()
{
	int	i;
	char	path[PATH_MAX];

	script = (char **) calloc(nclass, sizeof(char *));
	for(i=0; i < nclass; i++) {
		/* 
		 * locate appropriate installation class action script, if any;
		 * look on media for script, since it might be on the system due
		 * to a previous installation
		 */
		(void) sprintf(path, "%s/install/i.%s", instdir, class[i]);
		if(access(path, 0x01) == 0) {
			(void) sprintf(path, "%s/i.%s", pkgbin, class[i]);
			script[i] = qstrdup(path);
			continue;
		}

		(void) sprintf(path, "%s/i.%s", PKGSCR, class[i]);
		if(access(path, 0x01) == 0) {
			script[i] = qstrdup(path);
			continue;
		}
		script[i] = NULL;
	}
}

static int
domerg(part, nparts, myclass, srcp, dstp)
int	part, nparts;
char	*myclass;
char	**srcp, **dstp;
{
	static int	svindx = 0;
	static int	svpart = 0;
	static int	maxvol = 0;
	int	i, n;

	if(part) {
		maxvol = 0;
		svindx = 0;
		svpart = part;
	} else {
		i = svindx;
		part = svpart;
	}

	for(i=svindx; eptlist[i]; i++) {
		if(eptlist[i]->ftype == 'i')
			continue; /* ignore information files */
		if(strcmp(myclass, eptlist[i]->pkg_class))
			continue;
		if(eptlist[i]->volno > maxvol)
			maxvol = eptlist[i]->volno;
		if(part != eptlist[i]->volno)
			continue;
			
		if(nosetuid && (mstat[i].setuid || mstat[i].setgid)) {
			echo("%s <setuid/setgid process ignored>", 
				eptlist[i]->path);
			continue;
		}
		if(nocnflct && mstat[i].shared) {
			if(mstat[i].contchg || mstat[i].attrchg) {
				echo("%s <shared pathname ignored>", 
					eptlist[i]->path);
			}
			continue;
		}

		switch(eptlist[i]->ftype) {
		  case 'l':
			continue; /* defer to final proc */

		  case 's':
			if(averify(0, &eptlist[i]->ftype, eptlist[i]->path, 
			&eptlist[i]->ainfo))
				echo("%s <symbolic link>", eptlist[i]->path);

			/* fall through */
		  case 'd':
		  case 'x':
		  case 'c':
		  case 'b':
		  case 'p':
			/*
			 * For read-only remote filesystems, don't
			 * don't attempt to install the file.
			 */
			n = fsys(eptlist[i]->path);
			if (is_remote_fs(n) && !is_fs_writeable(n)) {
				mstat[i].attrchg = 0;
				mstat[i].contchg = 0;
				break;
			}

			if(averify(1, &eptlist[i]->ftype, eptlist[i]->path, 
				&eptlist[i]->ainfo) == 0) {
				mstat[i].contchg = mstat[i].attrchg = 0;
			}
		}

		if(mstat[i].contchg) {
			*dstp = eptlist[i]->path;
			if(strchr("fev", eptlist[i]->ftype)) {
				*srcp = eptlist[i]->ainfo.local;
				if(*srcp[0] == '~') {
					/* translate source pathname */
					*srcp = srcpath(instdir,
						&(eptlist[i]->ainfo.local[1]), 
						part, nparts);
				}
			} else
				*srcp = NULL;
			svindx = i+1;
			backup(*dstp, 1);
			return(i);
		}
		if(mstat[i].attrchg) {
			backup(eptlist[i]->path, 0);
			echo("%s <attribute change only>", eptlist[i]->path);
			/* fix the attributes now for robustness sake */
			if(averify(1, &eptlist[i]->ftype, eptlist[i]->path, 
				&eptlist[i]->ainfo) == 0) {
				mstat[i].attrchg = 0;
			}
		}
	}
	if(maxvol == part)
		eocflag++; /* endofclass */
	return(-1); /* no entry on this volume */
}

static void
endofclass(myclass, ckflag)
char	*myclass;
int	ckflag;
{
	struct cfent entry;
	struct pinfo *pinfo;
	int	n, indx, flag;
	FILE	*fp;
	FILE	*fpo;
	char	*save_path, *special, *mountp;
	char	path[PATH_MAX];
	char	*temppath;

	if(ocfile(&fp, &fpo))
		quit(99);

	echo("[ verifying class <%s> ]", myclass);

	entry.pinfo = NULL;
	for(indx=0; ;indx++) {
		/* find next package object in this class */
		while(eptlist[indx]) {
			if((eptlist[indx]->ftype != 'i') && 
			   !strcmp(myclass, eptlist[indx]->pkg_class))
				break;
			indx++;
		}

		if (install_root)
			temppath = eptlist[indx] ? eptlist[indx]->path +
				 strlen(install_root): NULL;
		else
			temppath = eptlist[indx] ? eptlist[indx]->path : NULL;

		n = srchcfile(&entry, 
			(eptlist[indx] ? temppath : NULL), fp, fpo);

		if(n == 0)
			break;
		else if(n < 0) {
			progerr(gettext(ERR_CFBAD));
			logerr("pathname=%s", entry.path);
			logerr("problem=%s", errstr);
			quit(99);
		} else if(n != 1) {
			/* check if path should not be in the contents file */
			if((mstat[indx].setuid && nosetuid) ||
			(mstat[indx].setgid && nosetuid) ||
			(mstat[indx].shared && nocnflct)) 
				continue;
			progerr(gettext(ERR_CFMISSING), eptlist[indx]->path);
			quit(99);
		} 

		/*
		 * validate this entry and change the status
		 * flag in the 'contents' file
		 */
		if(eptlist[indx]->ftype == '-')
			(void) eptstat(&entry, pkginst, '@');
		else {
			if(eptlist[indx]->ftype == 'l') {
				if(averify(0, &eptlist[indx]->ftype, 
				eptlist[indx]->path, &eptlist[indx]->ainfo)) {
					echo("%s <linked pathname>", 
						eptlist[indx]->path);
					mstat[indx].attrchg++;
				}
			}

			/*
			 * Don't install or verify objects for remote,
			 * read-only filesystems.  We need only flag
			 * them as shareable from some server.	Otherwise,
			 * ok to do final check.
			 */
			n = fsys(eptlist[indx]->path);
			if (is_remote_fs(n) && !is_fs_writeable(n))
				flag = -1;
			else
				flag = finalck(eptlist[indx], mstat[indx].attrchg, 
				(ckflag ? mstat[indx].contchg : (-1)));

			pinfo = entry.pinfo;
			while(pinfo) {
				if(!strcmp(pkginst, pinfo->pkg))
					break;
				pinfo = pinfo->next;
			}
			if(pinfo)
				if (flag < 0)
					pinfo->status = '%'; /* network object */
				else
					pinfo->status = (flag ? '!' : '\0');
		}

		if(entry.npkgs) {

			/*********************************************/
			/*
			 * IMPORTANT!  This code block is very similar
			 * to a code block in installf/dofinal.c.  If
			 * you make changes here, you must make a similar
			 * change there, also.
			 */

			save_path = NULL;
			special = NULL;	  /* basedir, relative to client */
			mountp = NULL;	  /* client's mount point */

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
			n = fsys(entry.path);
			if (pkg_admin_server && is_remote_fs(n)) {
				save_path = entry.path;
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
					n = strlen(getenv("BASEDIR"));

				/* Strip server-relative prefix */
				for( ; entry.path[n] == '/'; n++);

				/* Replace with client-relative prefix */
				if (strcmp(special, "/"))
					sprintf(path, "%s/%s", special,
						&entry.path[n]);
				else
					sprintf(path, "/%s",
						&entry.path[n]);

				/* Path to record in database */
				entry.path = path;
			}

			if(putcfile(&entry, fpo))
				quit(99);

			/* Restore original server-relative path, if needed */
			if (save_path) {
				entry.path = save_path;
				save_path = NULL;
			}
			/*********************************************/
		}
	}
	(void) fclose(fp);
	if(swapcfile(fpo, (dbchg ? pkginst : NULL)))
		quit(99);
}

/*
 * Compressed File Header.
 */
unsigned char magic_header[] = { "\037\235" };	    /* 1F 9D */

/*
 * Defines for third byte of compression header.
 */
#define BIT_MASK	0x1f
#define BLOCK_MASK	0x80

/* Max Arguments */
#define ARGS_VEC 100

static int
do_cpio(char *from_base, int *cpio_done)
{
    static char buf[MAXPATHLEN];
    static char path2ck[MAXPATHLEN];
    static char *names[] = {
	"root",
	"reloc",
	"root.Z",
	"reloc.Z",
	0
    };

    static union {
	short int   b_magic;
	char	    c_magic[CMS_LEN];
    }		cpio_magic;

    char      **np;
    char       *args[ARGS_VEC + 1];
    char       *cur_dir, *new_dir, *cp;

    struct stat statb;
    int		aidx = 0;
    int		zcat[2];
    int		fd;
    int		retval = 0;
    int		uncomp = 0;
    int		cpiopid, zcatpid, cpiostat;

    for (np = names; *np != NULL; np++) {
	(void) sprintf(path2ck, "%s/%s", from_base, *np);
	if (iscpio(path2ck, &uncomp)) {
	    /*
	     * Find out where we are.
	     */
	    if ((cur_dir = getcwd(NULL, MAXPATHLEN)) == NULL) {
		progerr(gettext(ERR_CPIO_GETWD));
		logerr(errbuf);
		(void) close(fd);
		retval++;
		break;
	    }
	    new_dir = basedir;
	    if (strncmp(*np, "root", 4) == 0)
		new_dir = "/";

	    /*
	     * Move to the directory where the files will be
	     * installed
	     */
	    if (chdir(new_dir) == -1) {
		progerr(gettext(ERR_CPIO_CHDIR), new_dir);
		logerr(errbuf);
		(void) close(fd);
		retval++;
		break;
	    }
	    /*
	     * Open fd to the file that will be uncompressed/uncpio'ed.
	     */
	    if ((fd = open(path2ck, O_RDONLY, 0)) == -1) {
		progerr(gettext(ERR_CPIO_OPEN), path2ck);
		logerr(errbuf);
		retval++;
		break;
	    }
	    /*
	     * If the archive is compressed, we need to create a pipe
	     * from zcat for cpio.
	     */
	    if (uncomp) {
		if (pipe(zcat) == -1) {
		    perror("pipe");
		    exit(1);
		}
		/*
		 * Start the zcat process.
		 */
		switch ((zcatpid = fork())) {
		  case -1:
		    progerr(gettext(ERR_CPIO_FORK));
		    logerr(errbuf);
		    (void) close(fd);
		    retval++;
		    break;

		  case 0:     /* CHILD */
		    (void) close(zcat[0]);	/* We aren't the reader */
		    (void) close(0);	/* Child STDIN */
		    (void) dup(fd);	/* Attach to fd */
		    (void) close(1);	/* Child STDOUT */
		    (void) dup(zcat[1]);	/* Attach to write side */
		    (void) close(zcat[1]);
		    (void) close(fd);
		    (void) execl(ZCATPROG, ZCATPROG, 0);
		    progerr(gettext(ERR_CPIO_EXECL));
		    logerr(errbuf);
		    retval++;
		    break;

		  default:    /* PARENT */
		    break;
		}
	    }
	    /*
	     * Set up the argument vector for cpio invocation.
	     */
	    args[aidx++] = CPIOPROG;
	    args[aidx++] = "-idum";
	    /*
	     * If we are not compressed, then allow user specified
	     * block size to use when reading the cpio archive, if no
	     * user specified block size, use 8k, which seems to be
	     * good.
	     * 
	     * If we are compressed, use 'B' option to cpio to use a
	     * 5120 block size, which is conveniently PIPE_MAX.
	     */
	    if (!uncomp) {
		args[aidx++] = "-C";
		if (rw_block_size != NULL &&
		    (cpiopid = atoi(rw_block_size)) > 0) {
		    sprintf(buf, "%d", cpiopid);
		    args[aidx++] = buf;
		} else {
		    args[aidx++] = "8192";	/* 8k worked in cppath */
		}
	    } else {
		args[aidx++] = "-B";	/* -B == 5120 == PIPE_MAX */
	    }
	    args[aidx++] = NULL;

	    /*
	     * Start cpio, either attached to zcat output, or to the
	     * file descriptor that was opened earlier.
	     */
	    switch ((cpiopid = fork())) {
	      case -1:
		progerr(gettext(ERR_CPIO_FORK));
		logerr(errbuf);
		(void) close(fd);
		retval++;
		break;

	      case 0:	       /* CHILD */
		(void) close(0);	/* Child STDIN */
		if (uncomp) {
		    (void) dup(zcat[0]);	/* Attach to pipe */
		    (void) close(zcat[0]);
		    (void) close(zcat[1]);
		} else {
		    (void) dup(fd);	/* Attach to file desc. */
		    (void) close(fd);
		}
		(void) execv(CPIOPROG, args);
		progerr(gettext(ERR_CPIO_EXECV));
		logerr(errbuf);
		retval++;
		break;
	      default:	       /* PARENT */
		break;
	    }

	    if (uncomp) {
		(void) close(zcat[0]);
		(void) close(zcat[1]);
	    }
	    (void) close(fd);

	    /*
	     * Wait for the cpio to complete.
	     */
	    if (waitpid(cpiopid, &cpiostat, 0) == -1) {
		progerr(gettext(ERR_CPIO_WAITPID), cpiopid);
		logerr(errbuf);
		retval++;
		break;
	    }
	    /*
	     * Make sure the cpio completed OK.
	     */
	    if (cpiostat) {
		progerr(gettext(ERR_CPIO_FAIL), CPIOPROG);
		logerr(errbuf);
		retval++;
		break;
	    } else {
		(*cpio_done)++;
	    }

	    /*
	     * Reap any processes that were might have been left
	     * around by the zcat invocation.
	     */
	    if (uncomp)
		(void) waitpid(zcatpid, 0, 0);

	    /*
	     * Make sure we are back where we started.
	     */
	    if (chdir(cur_dir) == -1) {
		progerr(gettext(ERR_CPIO_CHDIR), cur_dir);
		logerr(errbuf);
		retval++;
		break;
	    }
	}
    }				       /* for() end */
    return (retval > 0) ? 0 : 1;
}

void
fix_attributes()	/* bug id 1096956 */
{

	struct cfent *cf;
	int i;	

	for (i = 0; eptlist[i] ; i++){
		/* if (strchr("d", eptlist[i]->ftype)) */
			if (mstat[i].attrchg || mstat[i].contchg)
				if(averify(1, &eptlist[i]->ftype, eptlist[i]->path, 
				    &eptlist[i]->ainfo) == 0) {
					mstat[i].contchg =  0;
					mstat[i].attrchg = 0;
				}
	}
}
