/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)admin.h 1.1 92/06/23"

/*	"$SunId: @(#)admin.h 1.2 92/04/01 SMI [RMTC] $"	*/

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
 * This structure allows us to display
 * choices in localized format and write
 * out config files using C locale keywords.
 * The value field is unique to each admin
 * structure; the rest of the values are
 * shared/copied.  A value of -1 during a
 * copy operation leaves the existing value
 * unchanged.
 */
#define	MAXCHOICE	4

typedef struct admin_choice {
	int	value;			/* value of choice */
	int	nchoice;		/* the number of choice strings */
	char	*keywords[MAXCHOICE];	/* C locale keywords */
	char	*cprompts[MAXCHOICE];	/* C locale prompts */
	char	*prompts[MAXCHOICE];	/* translated prompt strings */
} Choice;

#define	MAXMAIL		1024
/*
 * The two structures used to hold administrative
 * configuration info
 */
typedef struct admin {
	char	*mail;		/* list of mail recipients */
	Choice	instance;	/* package instance already installed */
	Choice	partial;	/* allow partial installations? */
	Choice	runlevel;	/* run-level checking */
	Choice	idepend;	/* installation dependency checking */
	Choice	rdepend;	/* removal dependency checking */
	Choice	space;		/* controls space checking */
	Choice	setuid;		/* allow install of set-id programs */
	Choice	action;	 	/* set-id pre/postinstall scripts ok */
	Choice	conflict;	/* target file already installed */
	char	*basedir;	/* default base directory */
} Admin;

typedef struct config {
	Admin	admin;		/* stuff that goes in pkg admin file */
	Choice	showcr;		/* show copyrights during installs? */
	Choice	askok;		/* allow interactive package commands */
	Choice	eject;		/* eject last mounted CD on close? */
	Choice	gui_mode;	/* display format (GUI only) */
	Choice	namelen;	/* name length */
	Choice	ncols;		/* number of columns */
	Choice	notice;		/* display start-up notice */
	char	*spooldirs;	/* candidate spool directories */
	char	*rmntdir;	/* remote mount point for pkg spool dir */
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
extern int	choice_value(char *, char **, int);

#ifdef XVIEW
/*
 * UI routines
 */
extern void	GetAdmin(void);
extern void	SetAdmin(void);
extern void	AddMail(void);
extern void	DeleteMail(void);
extern void	ChangeMail(void);
extern void	ConfigInit(Config *);
#endif	/* XVIEW */
#else	/* !__STDC__ */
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
extern int	choice_value();
#ifdef XVIEW
/*
 * UI routines
 */
extern void	GetAdmin();
extern void	SetAdmin();
extern void	AddMail();
extern void	DeleteMail();
extern void	ChangeMail();
extern void	ConfigInit();
#endif	/* XVIEW */
#endif

#endif	/* !SWM_ADMIN_H */
