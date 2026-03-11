/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef lint
#ident "@(#)tty_ui.h 1.6 92/08/24"
#endif

#include <curses.h>
#include <termios.h>
#include <sys/ttychars.h>

/*
 * various keystroke definitions for user input
 */
#define		L_ARROW	KEY_LEFT/* from curses.h */
#define		R_ARROW KEY_RIGHT	/* from curses.h */
#define		U_ARROW	KEY_UP	/* from curses.h */
#define		D_ARROW	KEY_DOWN/* from curses.h */

#ifdef SVR4
#define		DONE    0x1b	/* CTRL('d') */
#define		CTRL_F	CTRL('f')
#define		CTRL_B	CTRL('b')
#define		CTRL_U	CTRL('u')
#define		CTRL_N	CTRL('n')
#define		CTRL_P	CTRL('p')
#define		CTRL_Z	CTRL('z')
#define		CTRL_C  CTRL('c')
#else
#define		DONE	0x1b	/* ASCII ESC */
#define		CTRL_F	CTRL(f)
#define		CTRL_B	CTRL(b)
#define		CTRL_U	CTRL(u)
#define		CTRL_D	CTRL(d)
#define		CTRL_N	CTRL(n)
#define		CTRL_P	CTRL(p)
#define		CTRL_Z	CTRL(z)
#define		CTRL_C  CTRL(c)
#endif

#define		RETURN	0x0a	/* ASCII RETURN */
#define		TAB	0x09	/* ASCII TAB */
#define		SPACE   0x20	/* ASCII SPACE */

/*
 * macros to interpret field navigation commands
 */
#define		fwd_cmd(c)	(c == R_ARROW || c == D_ARROW || \
				 c == CTRL_F  || c == CTRL_N  || \
				 c == TAB     || c == SPACE   )

#define		bkw_cmd(c)	(c == L_ARROW || c == U_ARROW || \
				 c == CTRL_B  || c == CTRL_P  )

#define 	nav_cmd(c)	(fwd_cmd(c) || bkw_cmd(c))
/*
 * for field editing in various curses screens:
 */

typedef enum fieldtype
{
    RSTRING = 0,
    LSTRING = 1,
    NUMERIC = 2
} FieldType;

struct field
{
    int             x;		/* row */
    int             y;		/* col */
    int             len;	/* viewable field width */
    int             maxlen;	/* maximum string length */
    int             type;	/* { RSTRING | LSTRING } */
    char           *val;	/* opaque ptr to current val */
};

typedef struct field Field;

struct rc
{
    int             x, y;
};

typedef struct rc RowCol;

extern int      BACKSPACE;	/* BKSP, CTRL-H, DELETE, ERASE */
extern int      LINEKILL;	/* ala CTRL-U, LINEKILL */

extern int      zgetch(void);
extern int      Zgetch(void);
extern int      peekch(void);
extern char     overlay_notice(char *msg, char *prompt, int dflt);
extern char     overlay_error(char *format,...);
extern void     cleanup(void);
extern void     setup(void);
extern void     die(char *format,...);
extern int      get_field(Field * fld);
extern char    *cycle(...);
extern void     show_nav_prompt(int first);
extern void     clear_nav_prompt(int first);
extern void     install_menu(void);	/* menu.c */
extern void     clear_status_msg(void);
extern void     status_msg(char *format,...);
