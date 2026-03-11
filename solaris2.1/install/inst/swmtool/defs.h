/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)defs.h 1.2 92/07/09"

/*	"$SunId: @(#)defs.h 1.11 92/04/16 SMI [RMTC] $"	*/

#ifndef SWM_DEFS_H
#define	SWM_DEFS_H

#include <stdio.h>
#include <locale.h>
#include <sys/types.h>
/*
 * Program functions:
 *	install software
 *	remove software
 *	define clusters
 */
typedef enum function {
	INSTALL,
	REMOVE,
	DEFINE
} Function;

/*
 * Used for showing running totals of
 * file system free space and usage.
 */
typedef struct fslist {
	char	*fs_mountp;	/* real mount point name */
	char	*fs_name;	/* displayed (abbrev) name */
	int	fs_index;	/* index of mount point, see below */
	long	fs_used;	/* space used, in Kbytes */
	long	fs_free;	/* space available, in Kbytes */
	long	fs_size;	/* total size of file system, in Kbytes */
	u_long	fs_frsize;	/* fragment size of file system */
	u_long	fs_frshift;	/* roundup uses multiply then divide */
} FSlist;

#define	THEO_MP		0		/* index of theoretical mount point */
#define	REAL_MP		1		/* get index of actual mount point */

/*
 * File system indecies -- software info requires
 * 2D index since package may have both relocatable
 * and non-relocatable components.  Next index is
 * used as pointer to mount point.
 */
#define	ABS		0
#define	REL		1

#define	FS_MNTP		-1		/* f/s is a mount point */

#define	FS_ROOT		0		/* f/s part of root */
#define	FS_USR		1		/* f/s part of /usr */
#define	FS_OPT		2		/* f/s part of /opt */
#define	FS_VAR		3		/* f/s part of /var */
#define	FS_EXPORT	4		/* f/s part of /export */
#define	FS_USROWN	5		/* f/s part of /xxx/openwin */
#define	FS_ETC		6		/* not really used */

#define	FS_MAX		6

/*
 * This structure is dynamically allocated by mopen and
 * destroyed by mclose.  It is used to optimize reads from
 * the CD-ROM as much as possible.
 */
#ifdef MMAP
typedef	struct memory_file {
	int	m_fd;			/* file descriptor */
	size_t	m_size;			/* size of file in bytes */
	caddr_t	m_base;			/* base [mapped] address */
	caddr_t	m_ptr;			/* currently addressed offset in file */
} MFILE;
#else
typedef	FILE	MFILE;
#endif

extern char	*progname;		/* our program name */
extern char	thishost[];		/* our host name */

extern int	eject_on_exit;		/* eject mounted CD before exiting */
extern int	verbose;		/* print all [non-fatal] error msgs */

extern char	*device_name;		/* initial load device */

#ifdef DEMO
extern int	reset_basedir;		/* XXX for UI design */
#endif

#ifdef lint
#define	gettext(x)	(x)
#endif

#ifdef __STDC__
/*PRINTFLIKE1*/
extern void die(char *format, ...);
extern char *get_value(char *, int);
extern void *xmalloc(size_t);
extern void *xrealloc(void *, size_t);
extern char *xstrdup(char *);
extern void xfree(void *);
extern MFILE *mopen(char *);
extern void mclose(MFILE *);
extern char *mgets(char *, int, MFILE *);
extern int ok_device(char *);
extern int ok_directory(char *, int);
extern int mk_directory(char *);
extern int rm_directory(char *);
extern char *rawname(char *);
extern void stderr_off(void);
extern void stderr_on(void);
extern void set_mode(Function);
extern Function get_mode(void);
extern int mount_fs(char *, char *, char *);
extern int umount_fs(char *);
extern int rmount_fs(char *);
extern int rumount_fs(char *);
extern int share_fs(char *);
extern int unshare_fs(char *);
extern int proc_walk(int (*)(int, char *), char *);
extern int proc_running(int, char *);
extern int proc_kill(int, char *);
extern FSlist *update_space_usage(char *, Function);
extern FSlist *init_fs_list(void);
extern FSlist *update_fs_list(void);
extern int diskless_exec(char *, char *, Function);
extern int diskless_setup(char *, char *);
extern void diskless_undo(int);
#else
extern void die();
extern char *get_value();
extern void *xmalloc();
extern void *xrealloc();
extern char *xstrdup();
extern void xfree(void *);
extern MFILE *mopen();
extern void mclose();
extern char *mgets();
extern int ok_device();
extern int ok_directory();
extern int mk_directory();
extern int rm_directory();
extern char *rawname();
extern void stderr_off();
extern void stderr_on();
extern void set_mode();
extern Function get_mode();
extern int mount_fs();
extern int umount_fs();
extern int rmount_fs();
extern int rumount_fs();
extern int share_fs(char *);
extern int unshare_fs(char *);
extern int proc_walk();
extern int proc_running();
extern int proc_kill();
extern FSlist *update_space_usage();
extern FSlist *init_fs_list();
extern FSlist *update_fs_list();
extern int diskless_exec();
extern int diskless_setup();
extern void diskless_undo();
#endif

#endif	/* !SWM_DEFS_H */
