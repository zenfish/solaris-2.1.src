/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

/*	"@(#)tty.h 1.8 92/04/03"	*/

#ifndef	SWM_TTY_H
#define	SWM_TTY_H

#include <curses.h>
#include <sys/ttychars.h>
/*
 * various keystroke definitions for user input
 */
#ifndef KEY_LEFT	/* from 5include/curses.h */
#define	KEY_DOWN	0402		/* Sent by terminal down arrow key */
#define	KEY_UP		0403		/* Sent by terminal up arrow key */
#define	KEY_LEFT	0404		/* Sent by terminal left arrow key */
#define	KEY_RIGHT	0405		/* Sent by terminal right arrow key */
#define	KEY_HOME	0406		/* Sent by home key. */
#define	KEY_BACKSPACE	0407		/* Sent by backspace key */
#define	KEY_END		0550		/* end key */
#endif
#define	L_ARROW		KEY_LEFT	/* from curses.h */
#define	R_ARROW		KEY_RIGHT	/* from curses.h */
#define	U_ARROW		KEY_UP		/* from curses.h */
#define	D_ARROW		KEY_DOWN	/* from curses.h */
#define	HOME		KEY_HOME	/* from curses.h */
#define	END		KEY_END		/* from curses.h */
#ifdef SVR4
#define	CTRL_F		CTRL('f')
#define	CTRL_B		CTRL('b')
#define	CTRL_U		CTRL('u')
#define	CTRL_D		CTRL('d')
#define	CTRL_N		CTRL('n')
#define	CTRL_P		CTRL('p')
#define	CTRL_Z		CTRL('z')
#define	CTRL_C 		CTRL('c')
#define	CTRL_A 		CTRL('a')
#define	CTRL_R 		CTRL('r')
#else
#define	CTRL_F		CTRL(f)
#define	CTRL_B		CTRL(b)
#define	CTRL_U		CTRL(u)
#define	CTRL_D		CTRL(d)
#define	CTRL_N		CTRL(n)
#define	CTRL_P		CTRL(p)
#define	CTRL_Z		CTRL(z)
#define	CTRL_C 		CTRL(c)
#define	CTRL_A 		CTRL(a)
#define	CTRL_R 		CTRL(r)
#endif
#define	RETURN		0x0a		/* ASCII RETURN */
#define	TAB		0x09		/* ASCII TAB */
#define	ESCAPE		0x1b		/* ASCII ESCAPE */
#define	SPACE  		0x20		/* ASCII SPACE */
#define	DONE		0x0a		/* ASCII RETURN */

#if !defined(NOMACROS) && !defined(beep)
#define	beep()		(void) printf("\007");
#endif

/*
 * macros to interpret field navigation commands
 */
#define		fwd_cmd(c)	((c) == R_ARROW || (c) == D_ARROW || \
				    (c) == CTRL_F || (c) == CTRL_N || \
				    (c) == TAB || (c) == SPACE)
				 
#define		bkw_cmd(c)	((c) == L_ARROW || (c) == U_ARROW || \
				    (c) == CTRL_B || (c) == CTRL_P)

#define		sel_cmd(c)	((c) == RETURN)

#define		esc_cmd(c)	((c) == ESCAPE)

#define		help_cmd(c)	((c) == '?')

#define		nav_cmd(c)	(fwd_cmd(c) || bkw_cmd(c) || \
				    sel_cmd(c) || esc_cmd(c))

#define	MINLINES	24
#define	MINCOLS		80

#define	NCMDLINES	9

#define	TABSTOP		8		/* spaces per tab */

/*
 * this is a temporary flag to see if I like reverse video when
 * editing fields
 */
extern int use_standout;

extern int	modlines;	/* number of lines in module display */
extern int	cmdy;		/* first command line */

extern int	topline;	/* menu first line (for big screens) */

extern WINDOW	*modwin;	/* module display sub-window */

#ifdef __STDC__
extern void show_install_menu(void);
extern void show_remove_menu(void);
extern void show_create_menu(void);
extern void show_host_menu(void);
extern int zgetch(void);
extern void setup(void);
extern int peekch(void);
/* VARARGS5 */
extern char *cycle(int, int, char *, char *, char *, ...);
extern void mvgets(int, int, int, char *, char *, char *, int);
/* PRINTFLIKE5 */
extern int mvfmtw(int, int, int, int, char *, ...);
#else
extern void show_install_menu();
extern void show_remove_menu();
extern void show_create_menu();
extern void show_host_menu();
extern int zgetch();
extern void setup();
extern int peekch();
extern char *cycle();
extern void mvgets();
extern int mvfmtw();
#endif

#endif	/* !SWM_TTY_H */
