/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)ui.h 1.2 92/07/16"

/*	"$SunId: @(#)ui.h 1.3 92/03/30 SMI [RMTC] $"	*/

#ifndef SWM_UI_H
#define	SWM_UI_H

#include "defs.h"
#ifdef XVIEW
#include "xview.h"
#endif

u_long	Basescreen;
u_long	Loadscreen;
u_long	Adminscreen;
u_long	Hostscreen;
u_long	Termscreen;

int	show_notice;
int	restart_notifier;

#define	SWM_LOCALE_DIR		"/usr/snadm/classes/locale"

/*
 * Generic user interface declarations.  The
 * definitions must be provided by each of the
 * different ui modules (i.e., tty_, xv_, etc.).
 */
int	erasech;			/* single character erase */
int	killch;				/* line kill character */

#ifdef __STDC__
extern void init_config_menu(void);
extern void run_config_menu(void);
extern void show_install_menu(void);
extern void show_remove_menu(void);
extern void show_create_menu(void);
extern int edit_host_list(void);
extern void menu_init(void);
extern void menu_run(void);
extern void print_help(char *);
/*PRINTFLIKE3*/
extern void msg(u_long, int, char *, ...);
extern void begin_wait(u_long, char *, char *);
extern void end_wait(void);
extern void incr_wait(void);
extern int tty_busy(void);
extern void tty_free(void);
extern int run_cmd(char *, Notify_value (*)(), int);
/*PRINTFLIKE2*/
extern void asktoproceed(u_long, char *, ...);
/*PRINTFLIKE4*/
extern int confirm(u_long, char *, char *, char *, ...);
extern void ask_for_mode(void);
extern int ask_for_mount(char *, char *, char *, char *);
extern char *getfilename(char *);
extern void ui_set_mode(Function);
#else
extern void init_config_menu();
extern void run_config_menu();
extern void show_install_menu();
extern void show_remove_menu();
extern void show_create_menu();
extern int edit_host_list();
extern void menu_init();
extern void menu_run();
extern void print_help();
extern void msg();
extern void begin_wait(u_long, char *);
extern void end_wait(u_long, char *);
extern void incr_wait();
extern int tty_busy();
extern void tty_free();
extern int run_cmd();
extern void asktoproceed();
extern int confirm();
extern void ask_for_mode();
extern int ask_for_mount();
extern char *getfilename();
extern void ui_set_mode();
#endif

#endif	/* !SWM_UI_H */
