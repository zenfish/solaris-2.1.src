/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

/*	"@(#)admin.h 1.2 92/04/01"	*/

#ifndef SWM_ADMIN_H
#define	SWM_ADMIN_H

#include <sys/param.h>
#include "host.h"

#define	ADMIN_DEFAULT	"/var/sadm/install/admin/default"
#define	CONFIG_DEFAULT	"./.swmrc"
#define	SPOOL_DEFAULT	"/var/spool/pkg"
#define	RMNT_DEFAULT	"/tmp_mnt/nfs"

#define	MAIL_DEFAULT	"root"

/*
 * XXX values used as indices
 * for admin file action strings
 */
typedef enum admin_action {
	NOCHECK = 0,
	NOCHANGE = 1,
	UNIQUE = 2,
	OVERWRITE = 3,
	QUIT = 4,
	ASK = 5,
	YES = 6,
	NO = 7,
	ENDAA = 8
} AdminAction;

#define	MAXMAIL		1024
/*
 * The two structures used to hold administrative
 * configuration info
 */
typedef struct admin {
	char	*mail;		/* list of mail recipients */
	char	*instance;	/* package instance already installed */
	char	*partial;	/* allow partial installations? */
	char	*runlevel;	/* run-level checking */
	char	*idepend;	/* installation dependency checking */
	char	*rdepend;	/* removal dependency checking */
	char	*space;		/* controls space checking */
	char	*setuid;	/* allow install of set-id programs */
	char	*action;	/* set-id pre/postinstall scripts ok */
	char	*conflict;	/* target file already installed */
	char	*basedir;	/* default base directory */
} Admin;

typedef struct config {
	Admin	admin;		/* stuff that goes in pkg admin file */
	char	*showcr;	/* show copyrights during installs? */
	char	*askok;		/* allow interactive package commands */
	char	*spooldirs;	/* candidate spool directories */
	char	*rmntdir;	/* remote mount point for pkg spool dir */
	char	*eject;		/* eject last mounted CD on close? */
	char	*hosts;		/* target host list */
	int	saved;		/* =1 if this configuration saved to file */
} Config;

#ifdef __STDC__
extern void	config_init(void);
extern int	config_read(char *, Config *);
extern int	config_write(char *, Config *);
extern int	config_save(Config *);
extern void	config_set(Config *);
extern void	config_get(Config *);
extern char	*get_spooldir(void);
extern char	*get_rmntdir(void);
extern int	get_interactive(void);
extern int	get_showcr(void);
extern char	*config_file(char *);
extern int	admin_write(char *, Admin *);
extern void	admin_set(Admin *);
extern void	admin_get(Admin *);
extern char	*admin_file(char *);
extern char	*admin_tmp(Admin *);
#else
extern void	config_init();
extern int	config_read();
extern int	config_write();
extern int	config_save();
extern void	config_set();
extern void	config_get();
extern char	*get_spooldir();
extern char	*get_rmntdir();
extern int	get_interactive();
extern int	get_showcr();
extern char	*config_file();
extern int	admin_write();
extern void	admin_set();
extern void	admin_get();
extern char	*admin_file();
extern char	*admin_tmp();
#endif

#endif	/* !SWM_ADMIN_H */
