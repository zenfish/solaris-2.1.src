/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

/*	"@(#)ui.h 1.3 92/03/30"	*/

#ifndef SWM_UI_H
#define	SWM_UI_H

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
extern void cleanup(int);
extern void print_help(char *);
/*PRINTFLIKE2*/
extern void msg(int, char *, ...);
extern void tty_mode(void);
extern void scr_mode(void);
/*PRINTFLIKE1*/
extern void asktoproceed(char *, ...);
/*PRINTFLIKE1*/
extern int confirm(char *, ...);
extern int ask_for_mount(char *, char *, char *, char *);
extern char *getfilename(char *);
#else
extern void init_config_menu();
extern void run_config_menu();
extern void show_install_menu();
extern void show_remove_menu();
extern void show_create_menu();
extern int edit_host_list();
extern void menu_init();
extern void menu_run();
extern void cleanup();
extern void print_help();
extern void msg();
extern void tty_mode();
extern void scr_mode();
extern void asktoproceed();
extern int confirm();
extern int ask_for_mount();
extern char *getfilename();
#endif

#endif	/* !SWM_UI_H */
