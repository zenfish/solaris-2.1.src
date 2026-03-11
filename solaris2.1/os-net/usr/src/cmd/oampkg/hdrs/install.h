/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)install.h	1.6	92/07/14 SMI"	/* SVr4.0 1.3	*/

#include <sys/types.h>
#include <limits.h>

#define MAILCMD	"/usr/bin/mail"
#define DATSTRM	"datastream"
#define SHELL	"/sbin/sh"
#define PKGINFO	"pkginfo"
#define PKGMAP	"pkgmap"

struct mergstat {
	char	*setuid;
	char	*setgid;
	char	contchg;
	char	attrchg;
	char	shared;
};

struct admin {
	char	*mail;
	char	*instance;
	char	*partial;
	char	*runlevel;
	char	*idepend;
	char	*rdepend;
	char	*space;
	char	*setuid;
	char	*conflict;
	char	*action;
	char	*basedir;
};


struct fstable {
	char	name[PATH_MAX]; /* name of filesystem, (mount point) */
	u_long	bsize;	/* fundamental file system block size */
	u_long	bfree;	/* total # of free blocks */
	u_long	bused;	/* total # of free blocks */
	u_long	ffree;	/* total # of free file nodes */
	u_long	fused;	/* total # of free file nodes */
	short	writeable;  /* access permission, 1=read/write, 0=read */
	char	fstype[10]; /* type of filesystem - nfs, lo, ... */
	char	remote_name[PATH_MAX]; /* client's mounted filesystem */
};


#define ADM(x, y)	((adm.x != NULL) && (y != NULL) && !strcmp(adm.x, y))
#define	RELATIVE(x)	(x[0] != '/')
#define NFSYS		100
