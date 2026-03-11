/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)tty_util.c 1.7 92/08/24"
#endif

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <libintl.h>
#include "disk.h"
#include "install.h"
#include "tty_ui.h"

/*
 * exported functions
 */
int             zgetch(void);
int             Zgetch(void);
int             peekch(void);
char            overlay_notice(char *msg, char *prompt, int dflt);
char            overlay_error(char *format,...);
void            cleanup(void);
void            setup(void);
void            die(char *format,...);
void            clear_status_msg(void);
void            status_msg(char *format,...);

/*
 * exported variables
 */
int             BACKSPACE;
int             LINEKILL;

/*
 * local functions
 */
static char     overlay_msg(char *msg, char *prompt);

/*
 * local variables
 */
static int      curseson;	/* 1 -> curses initialized */

static char     validstrchars[] =
"abcedfghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_/+=. ";

/*
 * die() - print an informative message, then exit
 */
/* VARARGS0 */
void 
die(char *format,...)
{
    va_list         args;

    cleanup();
    va_start(args, format);
    (void) fprintf(stderr, "%s:  ", get_progname());
    (void) vfprintf(stderr, format, args);
    (void) fprintf(stderr, "\n");
    va_end(args);
    exec_sh(0);
}

/* When done with curses */

void 
cleanup(void)
{
    if (curseson)
    {
	erase();
	noraw();
	echo();
	move(stdscr->_maxy, 0);
	refresh();
	endwin();
	curseson = 0;
    }
}

int 
zgetch(void)
{
    register int    c = 0;

    do
    {
	if (c == '\014')
	{
	    (void) touchwin(curscr);
	    (void) wrefresh(curscr);
	} else
	    (void) refresh();
	c = getch();
    } while (c == '\014');
    return (c);
}

int 
Zgetch(void)
{
    register int    ch;

    ch = zgetch();

    /*
     * the isalpha() and is_upper() macros don't cope with the keypad (arrow
     * keys), need to do our own uppercase test.
     */
    if (ch >= 'A' && ch <= 'Z')
	return (_tolower(ch));
    else
	return (ch);
}

/* start curses */
void 
setup(void)
{

    curseson = 1;
    (void) initscr();
    raw();
    noecho();
    keypad(stdscr, TRUE);
    LINEKILL = killchar();
    BACKSPACE = erasechar();
}

int 
peekch(void)
{
    static int      ch;

    ch = zgetch();
    ungetch(ch);
    return (ch);
}

static char 
overlay_msg(char *msg, char *prompt)
{
    WINDOW         *msgwin;
    char            ch;
    char           *buf;
    char           *cp, *cp1, *strchr();
    int             row;
    int             nlines;
    int             nlwin;

    /*
     * try to figure out # of lines needed in the overlay window
     */
    nlines = (int) ((int) strlen(msg) / 75);
    nlwin = (LINES - (nlines + 6));

    /*
     * add 2 lines for white space, 2 lines for the border one line for the
     * prompt (e.g.,`Press any key to continue...') and one more for white
     * space between the msg and the prompt
     */
    msgwin = newwin(nlines + 6, COLS, (int) (nlwin / 2), 0);

    wborder(msgwin, '|', '|', '-', '-', '+', '+', '+', '+');

    cp = cp1 = buf = (char *) NULL;
    if ((buf = strdup(msg)) == (char *) NULL)
    {
	die("can't malloc string memory");
    }
    /* replace any newlines with blanks */
    for (cp = buf; *cp; ++cp)
	if (*cp == '\n')
	    *cp = ' ';

    cp = buf;
    while (cp && *cp == ' ')
	++cp;

    row = 2;
    for (; (int) strlen(cp) > 75; row++)
    {
	/* find a space, break line there */
	for (cp1 = cp + 75; cp1 && (*cp1 != ' '); cp1--);

	*cp1 = '\0';
	(void) mvwprintw(msgwin, row, 2, "%s", cp);
	*cp1 = ' ';

	while (cp1 && *cp1 == ' ')
	    ++cp1;
	cp = cp1;
    }
    (void) mvwprintw(msgwin, row++, 2, "%s", cp);
    ++row;
    (void) mvwprintw(msgwin, row, 2, "%s", prompt);

    (void) beep();
    (void) wrefresh(msgwin);
    ch = wgetch(msgwin);

    (void) delwin(msgwin);
    (void) touchwin(stdscr);
    (void) wrefresh(stdscr);

    if (buf && *buf)
	free(buf);

    return ((char) ch);
}

char 
overlay_notice(char *msg, char *prompt, int dflt)
{
    int             ch;

    ch = overlay_msg(msg, prompt);

    if (ch == dflt)
	return (dflt);
    else if (ch == 'y' || ch == 'Y')
	return ((char) 'y');
    else
	return ((char) ch);
}

#define ANY_KEY_TO_CONTINUE gettext("Press any key to continue: ")
char 
overlay_error(char *format,...)
{
    va_list         args;
    char            buf[BUFSIZ];

    va_start(args, format);
    (void) vsprintf(buf, format, args);

    return (overlay_msg(buf, ANY_KEY_TO_CONTINUE));
}

void 
clear_status_msg(void)
{
    move(LINES - 2, 0);
    clrtoeol();
    move(LINES - 2, 0);
    curs_set(1);		/* display cursor */
    refresh();

}

void 
status_msg(char *format,...)
{
    va_list         args;

    move(LINES - 2, 0);
    clrtoeol();

    standout();
    va_start(args, format);
    move(LINES - 2, 2);
    vwprintw(stdscr, format, args);

    va_end(args);
    standend();
    move(LINES - 2, 0);

    curs_set(0);		/* hide cursor */
    refresh();

}

int 
verify_field_input(Field *f, FieldType type, int low, int hi)
{

	char *cp;
	int val;

	if (type == NUMERIC )
	{
		for (cp = f->val; cp && *cp ; ++cp)
			if ( isdigit(*cp) == 0 )
				return(FAILURE);

		val = atoi(f->val);

		if (low && val < low)
			return(FAILURE);
		
		if (hi && val > hi)
			return(FAILURE);


		return(SUCCESS);
	} else if (type == LSTRING || type == RSTRING)
	{	
		return(SUCCESS);
	}
	
}

int 
get_field(Field * fld)
{
    char            buf[BUFSIZ];
    char            clr_fld[BUFSIZ];
    char            dsp_fld[BUFSIZ];
    char           *cp, *cp1;
    int             ch;
    int             scrolled=FALSE;
    int             x = fld->x;
    int             y = fld->y;

    (void) sprintf(clr_fld, "%*.s", fld->len+1, " ");	/* clearing field */

    if (fld->type == LSTRING)
	strcpy(dsp_fld, "%s%-s");
    else
	strcpy(dsp_fld, "%s%s");

    (void) memset(buf, '\0', BUFSIZ);

    strcpy(buf, fld->val);

    if ((int) strlen(buf) > fld->len) {
      scrolled=TRUE;
      cp1=buf+(strlen(buf)-fld->len);     /* cp1 == fld->len characters */
    } else
      cp1 = buf;

    cp = buf + strlen(buf);

    (void) mvprintw(x, y, clr_fld);
    (void) mvprintw(x, y, dsp_fld, scrolled?"<":"", cp1);

    for (;;)
    {

	ch = zgetch();

	if (nav_cmd(ch) || ch == RETURN)
	    break;
	else if (ch == DONE)
	{
	    fflush(stdin);
	    break;
	} else if (ch == BACKSPACE)
	{
	    if (cp > buf)
		*(--cp) = '\0';
	    else
		*cp = '\0';

	    if (scrolled)
	      if (--cp1 == buf)
		scrolled = FALSE;

	} else if (ch == LINEKILL)
	{
	    (void) memset(buf, '\0', BUFSIZ);
	    cp = buf;
	    scrolled=FALSE;
	} else if (strchr(validstrchars, ch))
	{
	    if ((cp - buf) < fld->len)
	    {
	      *(cp++) = (char) ch;
	    } else if ((cp-buf) < fld->maxlen)  /* scroll */
	    {
	        *(cp++) = (char ) ch;
		++cp1;
		scrolled=TRUE;
	    } else
	      beep();

	} else if (nav_cmd(ch))
	    break;

	(void) mvprintw(x, y, clr_fld);
	(void) mvprintw(x, y, dsp_fld, scrolled?"<":"", cp1);
    }

    (void) strcpy(fld->val, buf);

    return (ch);		/* nav cmd or return */
}

void 
clear_nav_prompt(int first)
{
    (void) move(first, 0);
    (void) clrtobot();
}

/*I18N
 * the bracketed words in two lines should exactly line up.
 */
#define NAV_PROMPT1 gettext("Type [Return] to complete a field    or [Esc] if done with all fields")
#define NAV_PROMPT2 gettext("  or [Ctrl-N] to move to next field  or [Ctrl-P] to move to prev field")

void 
show_nav_prompt(int first)
{
    (void) move(first, 0);
    (void) clrtobot();
    (void) mvprintw(first, 4, NAV_PROMPT1);
    (void) mvprintw(first + 1, 4, NAV_PROMPT2);

}

#define	MAXARGS		10

/*
 * Use 'space' to cycle through a list of choices. 
 * Called as cycle(y, x, * prompt, default, choice1, ...choicen, 0) 
 * 		   int	y, x; 
 *		   char	*prompt, *default; 
 *                 <remaining args are "*char *">
 */

char           *
cycle(...)
{
    va_list         ap;

    int             y;
    int             x;
    char           *prompt;
    char           *defval;
    char           *args[MAXARGS];
    char          **app = args;
    int             len, ch;

    va_start(ap,);
    y = va_arg(ap, int);
    x = va_arg(ap, int);
    prompt = va_arg(ap, char *);
    defval = va_arg(ap, char *);
    while ((*app = va_arg(ap, char *)) != (char *) 0)
	app++;
    va_end(ap);

#define CYCLE_BAD_ARG_MSG gettext("PANIC: bad default specified to cycle()\n")
#define CYCLE_PROMPT3 gettext("Type [Space] to cycle through the available choices")
#define CYCLE_PROMPT2 gettext("or [Return] to select the choice shown")
#define CYCLE_PROMPT1 gettext("or [Esc] to restore initial value and edit next field.")

    len = strlen(prompt);
    for (app = args; *app; app++)
	if (strcoll(*app, defval) == 0)
	    break;
    if (*app == (char *) 0)
	die(CYCLE_BAD_ARG_MSG);

    move(LINES - 5, 0);
    clrtobot();
    mvprintw(LINES - 4, 2, CYCLE_PROMPT3);
    mvprintw(LINES - 3, 4, CYCLE_PROMPT2);
    mvprintw(LINES - 2, 4, CYCLE_PROMPT1);

    for (;;)
    {
	move(y, x + len + strlen(*app));
	ch = zgetch();
	if (ch == ' ')
	{
	    if (*++app == (char *) 0)
		app = args;
	    mvprintw(y, x + len, *app);
	    clrtoeol();
	} else if (ch == '\n')
	{
	    break;
	} else if (ch == '\033')
	{
	    app = &defval;
	    break;
	} else
	    beep();
    }

    /* fix prob #2 */
    move(y, x + len);
    clrtoeol();

    mvprintw(y, x + len, *app);
    return (*app);
}

#ifdef notdef

static int      killch;		/* line kill character */
static int      erasech;	/* backspace character */

/*
 * wmvgets -- move to specified spot in specified window and retrieve a line
 * of input.  Like gets, wmvgets throws away the trailing newline character.
 * The user's erase character backspaces and the line kill character erases
 * all input and starts over.  The escape key aborts the routine restoring
 * the original default value. The input buffer must be initialized with a
 * null- terminated string (buf[0] = '\0' is ok).
 */
void 
mvgets(starty, startx, prompt, buf, len)
    int             starty, startx;
    char           *prompt;
    char           *buf;
    int             len;
{
    char            scratch[1024];
    char           *bp = scratch;
    int             c;
    int             count;
    int             promptlen = strlen(prompt);
    int             x = startx + promptlen;
    int             y = starty;

    if (erasech == 0)
    {
	erasech = erasechar();
	killch = killchar();
    }
    if (len > sizeof(scratch))
    {
	count = len = sizeof(scratch);
    } else
	count = len;

#define GETS_PROMPT3 gettext("Enter a new value after the above prompt.")
#define GETS_PROMPT2 gettext("Type [Return] when your response is complete")
#define GETS_PROMPT1 gettext("or [ESC] to abort your response and restore initial value.")

    move(LINES - 5, 0);
    clrtobot();
    mvprintw(LINES - 4, 2, GETS_PROMPT3);
    mvprintw(LINES - 3, 2, GETS_PROMPT2);
    mvprintw(LINES - 2, 4, GETS_PROMPT1);

    move(starty, 0);
    clrtoeol();
    mvprintw(starty, startx, "%s%s", prompt, buf);

    (void) strncpy(scratch, buf, len);
    bp = &scratch[strlen(buf)];
    x += strlen(buf);

    while (--count > 0 && (c = getch()) != ERR)
    {
	if (c == erasech)
	{
	    if (bp == scratch)
		continue;
	    if (--x < 0 && y > starty)
	    {
		x = COLS - 1;
		y--;
	    }
	    move(y, x);
	    *--bp = '\0';
	    ++count;
	    clrtoeol();
	} else if (c == killch || c == '\033')
	{
	    while (y != starty)
	    {
		move(y--, 0);
		clrtoeol();
	    }
	    x = startx + promptlen;
	    move(y, x);
	    clrtoeol();
	    bp = scratch;
	    *bp = '\0';
	} else if (c == '\014')
	{
	    refresh();
	    ++count;		/* adjust count */
	    move(y, x);
	} else
	{
	    if (c == '\n' || c == '\r' || c == EOF)
		break;
	    addch(c);
	    clrtoeol();
	    *bp++ = (char) c;
	    *bp = '\0';
	    if (++x > (COLS - 1))
	    {
		x = 0;
		y++;
	    }
	}
    }
    (void) strncpy(buf, scratch, len);
}

#endif
