/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)tty_subr.c 1.9 92/04/03"

#include "software.h"
#include "admin.h"
#include "tty.h"
#include "ui.h"
#include <stdio.h>
#include <ctype.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/filio.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#ifdef __STDC__
#include <stdarg.h>
#else
#include <varargs.h>
#endif

int	modlines;			/* number of lines in module display */
int	cmdy;				/* first command line */

WINDOW	*modwin;			/* sub-window for module display */

static WINDOW	*helpwin;		/* window for displaying help text */

static int curseson;			/* 1 -> curses initialized */

#ifdef __STDC__
static void cycle_instructions(int);
static void mvgets_instructions(int);
/*
 * XXX missing in header files
 */
extern int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
#else
static void cycle_instructions();
static void mvgets_instructions();
extern int select();
#endif

#ifdef __STDC__
void
msg(int new, char *fmt, ...)
{
	va_list ap;
	char	buf[BUFSIZ];

	va_start(ap, fmt);
#else
void
msg(va_alist)
	va_dcl
{
	va_list ap;
	int	new;
	char	*fmt;
	char	buf[BUFSIZ];

	va_start(ap);
	new = va_arg(ap, int);
	fmt = va_arg(ap, char *);
#endif
	if (fmt != (char *)0)
		(void) vsprintf(buf, fmt, ap);

	if (curseson) {
		int	x, y;

		if (new) {
			y = cmdy + 3;
			x = 8;
			(void) move(y, x);
			(void) clrtobot();
			if (fmt != (char *)0)
				(void) mvfmtw(y, x,
				    LINES - y, COLS - 8, "%s", buf);
		} else {
			getyx(stdscr, y, x);
			if (x >= (COLS - 8)) {
				y++;
				x = 8;
			}
			(void) mvprintw(y, x, "%s", buf);
		}
		(void) refresh();
	} else
		if (fmt != (char *)0)
			(void) fprintf(stderr, "%s", buf);
	(void) fflush(stdout);
	(void) fflush(stderr);
	va_end(ap);
}

#ifdef __STDC__
static void (*savesig)(int);
#else
static void (*savesig)();
#endif

void
#ifdef __STDC__
tty_mode(void)
#else
tty_mode()
#endif
{
	if (curseson) {
		curseson = 0;
		/*
		 * If we don't do this, foregrounding
		 * the process puts us back in curses!
		 */
		savesig = signal(SIGTSTP, SIG_DFL);
		endwin();
	}
}

void
#ifdef __STDC__
scr_mode(void)
#else
scr_mode()
#endif
{
	if (curseson == 0) {
		curseson = 1;
		/*
		 * re-install curses' handler
		 */
		(void) signal(SIGTSTP, savesig);
		(void) fflush(stdout);
		(void) fflush(stderr);
		(void) refresh();
	}
}

/* When done with curses */
void
cleanup(doexit)
	int	doexit;
{
	char	*spooldir = get_spooldir();

	if (curseson)
	{
		(void) erase();
		(void) nocbreak();
		(void) echo();
		(void) move(stdscr->_maxy, 0);
		(void) refresh();
		curseson = 0;
		(void) endwin();
		(void) fflush(stdout);
		(void) fflush(stderr);
	}
	(void) rumount_fs(spooldir);
	(void) unshare_fs(spooldir);
	unload_media(CDROM, (char *)0, (char *)0,
		(char *)0, (char *)0, (char *)0);
	if (doexit)
		exit (0);
}

int
#ifdef __STDC__
zgetch(void)
#else
zgetch()
#endif
{
	int	c = 0;

	do {
		if (c == '\014') {
			(void) touchwin(curscr);
			(void) wrefresh(curscr);
		} else
			(void) refresh();
		c = getch();
	} while (c == '\014');
	return (c);
}

/* start curses */
void
#ifdef __STDC__
setup(void)
#else
setup()
#endif
{
	curseson = 1;
	(void) initscr();
	(void) cbreak();
	(void) noecho();

	modlines = LINES - (NCMDLINES + 2);
	modwin = subwin(stdscr, modlines, COLS, 2, 0);
	if (modwin == (WINDOW *)0)
		die("cannot create module sub-window\n");

	helpwin = newwin(0, 0, 0, 0);
	if (helpwin == (WINDOW *)0)
		die("cannot create help window\n");

	cmdy = modlines + 2;

	(void) leaveok(stdscr, FALSE);
	(void) scrollok(stdscr, FALSE);
#ifdef SVR4
	(void) keypad(stdscr, TRUE);
	(void) typeahead(-1);
#endif
	if (LINES < MINLINES || COLS < MINCOLS)
		die("The screen must have at least %d rows and %d columns.\n\
Your current screen has %d rows and %d columns.\n",
			MINLINES, MINCOLS, LINES, COLS);
	erasech = erasechar();
	killch = killchar();
}

void
print_help(text)
	char	*text;
{
	int	x, y;

	(void) wclear(helpwin);
	(void) wmove(helpwin, 6, 0);
	if (text != (char *)0) {
		(void) wprintw(helpwin, text);
		(void) wprintw(helpwin,
		    "\n\n        Type any character to proceed: ");
		getyx(helpwin, y, x);
		(void) wrefresh(helpwin);
		(void) move(y, x);
		(void) zgetch();
	} else
		asktoproceed("No help is available for this topic\n");
	(void) wclear(helpwin);
	(void) touchwin(stdscr);
	(void) refresh();
}

static void
cycle_instructions(help_available)
	int	help_available;
{
	int	cmdline;

	cmdline = cmdy + 3;
	(void) move(cmdline, 0);
	(void) clrtobot();
	(void) mvprintw(cmdline++, 8,
		"Type [Space] to cycle forward through the available choices");
	(void) mvprintw(cmdline++, 8,
		"  or [Control-B] to cycle backward through the choices");
	(void) mvprintw(cmdline++, 8,
		"  or [Esc] to restore the initial value");
	if (help_available)
		(void) mvprintw(cmdline++, 8,
			"  or [?] for help specific to this field");
	(void) mvprintw(cmdline++, 8,
		"  or [Return] to select the choice shown.");
}

#define	MAXARGS		100

#ifdef __STDC__
char *
cycle(int y, int x, char *help, char *prompt, char *defval, ...)
{
	va_list ap;
	char	**last, **defp;
	char	*args[MAXARGS];
	char	**app = args;
	int	len, ch;

	va_start(ap, defval);
#else
char *
cycle(va_alist)
	va_dcl
{
	va_list ap;
	int	y;
	int	x;
	char	*help;
	char	*prompt;
	char	*defval;
	char	**last, **defp;
	char	*args[MAXARGS];
	char	**app = args;
	int	len, ch;

	va_start(ap);
	y = va_arg(ap, int);
	x = va_arg(ap, int);
	help = va_arg(ap, char *);
	prompt = va_arg(ap, char *);
	defval = va_arg(ap, char *);
#endif
	while ((*app = va_arg(ap, char *)) != (char *)0) {
		last = app;
		app++;
	}
	va_end(ap);

	len = prompt ? strlen(prompt) : 0;
	for (app = args; *app; app++)
		if (strcmp(*app, defval) == 0) {
			defp = app;
			break;
		}
	if (*app == (char *)0)
		die("PANIC: bad default (\"%s\") specified to cycle()\n",
			defval);

	cycle_instructions(help != (char *)0);

	for (;;) {
		(void) mvprintw(y, x + len, *app);
		(void) clrtoeol();
		ch = zgetch();
		if (fwd_cmd(ch)) {
			if (*++app == (char *)0)
				app = args;
		} else if (bkw_cmd(ch)) {
			if (app == args)
				app = last;
			else
				--app;
		} else if (sel_cmd(ch))
			break;
		else if (esc_cmd(ch))
			app = defp;
		else if (help_cmd(ch)) {
			int	sx, sy;

			getyx(stdscr, sy, sx);
			print_help(help);
			cycle_instructions(help != (char *)0);
			(void) move(sy, sx);
		} else
			beep();
	}
	return (*app);
}

static void
mvgets_instructions(help_available)
	int	help_available;
{
	int	cmdline;

	cmdline = cmdy + 3;
	(void) move(cmdline, 0);
	(void) clrtobot();
	(void) mvprintw(cmdline++, 8,
	    "Type your line kill character to erase the entire input line");
	(void) mvprintw(cmdline++, 8,
	    "  or [Backspace] to erase one character");
	(void) mvprintw(cmdline++, 8,
	    "  or [Esc] to restore the initial input value");
	(void) mvprintw(cmdline++, 8,
	    "  or [Return] when your response is complete");
	if (help_available)
		(void) mvprintw(cmdline++, 8,
		    "  or [?] for help specific to this field");
	(void) mvprintw(cmdline++, 8,
	    "  or any other character to add text at the cursor.");
}

/*
 * mvgets -- move to specified spot in specified window and retrieve
 *	a line of input.  Like gets, mvgets throws away the trailing
 *	newline character.  The cursor is placed following the initial
 *	value in 'buf' (buf must contain a null-terminated string).
 *	The user's erase character backspaces and the line kill character
 *	re-starts the input line.  The Escape key aborts the routine
 *	leaving the original input buffer unchanged and restoring the
 *	value on the screen to the initial contents of the buffer.
 *	This routine handles multi-line input correctly.
 */
void
mvgets(starty, startx, lines, help, prompt, buf, len)
	int	starty, startx;	/* starting x and y coordinates */
	int	lines;		/* number of lines available to field */
	char	*help;
	char	*prompt;
	char	*buf;
	int	len;
{
	char	scratch[1024];	/* user input buffer */
	char	*bp;		/* buffer pointer */
	int	c;		/* current input character */
	int	count;		/* current character count */
	int	promptlen;	/* length of prompt (can be 0) */
	int	x, y = starty;	/* current x, y coordinates */
	int	inputx;		/* y coordinate of start of input area */

	if (len > sizeof (scratch))
		len = sizeof (scratch);	/* adjust for size of input buffer */

	if (prompt) {
		promptlen = strlen(prompt);
		(void) mvprintw(starty, startx, "%s", prompt);
	} else
		promptlen = 0;

	mvgets_instructions(help != (char *)0);

	inputx = startx + promptlen;

	(void) mvfmtw(starty, inputx, lines, COLS, "%s", buf);
	getyx(stdscr, y, x);
	(void) clrtoeol();
	(void) refresh();

	(void) move(y, x);

	(void) strncpy(scratch, buf, len);
	bp = &scratch[strlen(buf)];
	count = len - (bp - scratch);	/* adjust for initial value */

	while ((c = zgetch()) != ERR) {
		if (c == erasech) {
			if (bp == scratch)
				continue;
			if (*--bp == TAB || (--x < inputx && y > starty)) {
				*bp = '\0';
				(void) mvfmtw(starty, inputx, lines, COLS,
					"%s", scratch);
				getyx(stdscr, y, x);
			} else
				*bp = '\0';
			move(y, x);
			(void) clrtoeol();
		} else if (c == killch) {
			while (y != starty) {
				(void) move(y--, 0);
				(void) clrtoeol();
			}
			x = inputx;
			(void) move(y, x);
			(void) clrtoeol();
			bp = scratch;
			*bp = '\0';
			count = len;
		} else if (c == '\033') {
			if (prompt)
				(void) mvprintw(starty, startx, "%s", prompt);
			(void) mvfmtw(starty, inputx, lines, COLS, "%s", buf);
			getyx(stdscr, y, x);
			(void) clrtoeol();
			(void) move(y, x);
			(void) strncpy(scratch, buf, len);
			bp = &scratch[strlen(buf)];
			count = len - (bp - scratch);
		} else if (c == '?') {
			int	sx, sy;

			getyx(stdscr, sy, sx);
			print_help(help);
			mvgets_instructions(help != (char *)0);
			(void) move(sy, sx);
		} else {
			if (c == '\n' || c == '\r' || c == EOF || --count <= 0)
				break;
			addch(c);
			(void) clrtoeol();
			*bp++ = (char)c;
			*bp = '\0';
			if (c == TAB)
				/* NB:  integer divide */
				x = ((x / TABSTOP) * TABSTOP) + TABSTOP;
			else
				x += 1;
			if (x > (COLS - 1)) {
				x = inputx;
				(void) move(++y, x);
			}
		}
		(void) refresh();
	}
	(void) strncpy(buf, scratch, len);
}

/*
 * mvfmtw -- like mvprintw, except that is neatly formats
 *	blocks of output by wrapping lines at the end of
 *	the display and using the x value as the righ-hand
 *	margain.  Returns ERR if any movement or output
 *	routine fails, 0 otherwise.
 */
#ifdef __STDC__
int
mvfmtw(int starty, int startx, int lines, int linelen, char *fmt, ...)
{
	va_list ap;
	char	buf[BUFSIZ];
	char	*bp = buf;
	int	cc, y;

	va_start(ap, defval);
#else
int
mvfmtw(va_alist)
	va_dcl
{
	va_list ap;
	int	starty;
	int	startx;
	int	lines;
	int	linelen;
	char	*fmt;
	char	buf[BUFSIZ];
	char	*bp = buf;
	int	cc, y;

	va_start(ap);
	starty = va_arg(ap, int);
	startx = va_arg(ap, int);
	lines = va_arg(ap, int);
	linelen = va_arg(ap, int);
	fmt = va_arg(ap, char *);
#endif
	y = starty;

	(void) vsprintf(buf, fmt, ap);

	va_end(ap);

	cc = strlen(buf);

	if (move(y, startx) == ERR)
		return (ERR);

	while (cc > 0) {
		register char *cp, *ws;
		register int x;
		int	in_ws;		/* in contiguous white-space? */
		int	x_ws;		/* x coord of beginning of w/s */

		cp = bp;		/* chars from start of line */
		x = startx;		/* x at start of line */
		ws = (char *)0;		/* first char of last group... */
					/* ...of white space on line */
		in_ws = 0;		/* haven't seen any white space */
		x_ws = 0;

		/*
		 * All this is necessary to get tab
		 * expansion to work properly.  We
		 * have to move x to the next tab
		 * stop if we ever see a tab char.
		 */
		while (cc-- > 0 && x < linelen) {
			if (isspace((u_char)*cp)) {
				if (!in_ws) {
					ws = cp;
					x_ws = x;
					in_ws = 1;
				}
				if (*cp == TAB)
					x = ((x / TABSTOP) * TABSTOP) + TABSTOP;
				else if (*cp == '\n') {
					*cp = ' ';
					x++;
				} else
					x++;
				cp++;
			} else {
				x++;
				cp++;
				in_ws = 0;
			}
		}

		/*
		 * If we saw white space before the token
		 * that's crossing a line boundary, we'll
		 * break there, otherwise we break at the
		 * end of the line.
		 */
		if (ws != (char *)0 &&
		    ((x >= linelen && in_ws == 0) ||	/* token at wrap */
		    (x > linelen && in_ws == 1))) {	/* w/s (tab) at wrap */
			cc = ws - bp;
			x = x_ws;
		} else
			cc = cp - bp;

		if (printw("%.*s", cc, bp) == ERR)
			return (ERR);

		bp += cc;		/* advance buffer pointer */
		cc = strlen(bp);	/* and obtain new character count */

		if (cc > 0 || x >= linelen) {
			if (move(++y, startx) == ERR)
				return (ERR);
			if (cc > 0 && y >= starty + lines) {
				/*
				 * Print xxx... if more
				 * text would follow
				 */
				if (x > COLS - 3)
					x = COLS - 3;
				(void) mvprintw(y - 1, x, "...");
				break;	/* ran out of display space */
			}
			/*
			 * Start printing again with
			 * 1st non-white space char
			 */
			while (cc > 0 && isspace((u_char)*bp)) {
				--cc;
				bp++;
			}
		}
	}
	return (0);
}

#ifdef __STDC__
void
asktoproceed(char *fmt, ...)
{
	va_list ap;
	char	buf[BUFSIZ];

	va_start(ap, fmt);
#else
void
asktoproceed(va_alist)
	va_dcl
{
	va_list ap;
	char	*fmt;
	char	buf[BUFSIZ];

	va_start(ap);
	fmt = va_arg(ap, char *);
#endif

	if (fmt != (char *)0)
		(void) vsprintf(buf, fmt, ap);

	if (curseson) {
		if (fmt != (char *)0) {
			int     x, y;

			y = cmdy + 3;
			x = 8;
			(void) move(y, x);
			(void) clrtobot();
			(void) mvfmtw(y, x, LINES - y, COLS - 8, "%s", buf);
		}

		(void) move(LINES-1, 0);
		(void) standout();
		(void) printw("Type any key to proceed");
		(void) standend();
		beep();
		(void) zgetch();
	} else {
		if (fmt != (char *)0)
			(void) fprintf(stderr, "%s", buf);
		(void) fprintf(stderr, "Press Return to proceed\007 ");
		while (getchar() != '\n')
			;
	}
	va_end(ap);
}

#ifdef __STDC__
int
confirm(char *fmt, ...)
{
	va_list ap;
	char	buf[BUFSIZ];
	char	*yes = "yY";
	int	c, x, y;

	va_start(ap, fmt);
#else
void
confirm(va_alist)
	va_dcl
{
	va_list ap;
	char	*fmt;
	char	buf[BUFSIZ];
	char	*yes = "yY";
	int	c, x, y;

	va_start(ap);
	fmt = va_arg(ap, char *);
#endif

	if (fmt != (char *)0)
		(void) vsprintf(buf, fmt, ap);

	if (curseson) {
		if (fmt != (char *)0) {
			y = cmdy + 3;
			x = 8;
			(void) move(y, x);
			(void) clrtobot();
			(void) mvfmtw(y, x, LINES - y, COLS - 8, "%s", buf);
		}
		getyx(stdscr, y, x);

		(void) move(y + 2, 8);
		(void) printw("Confirm by typing 'y' or 'Y': ");
		beep();
		c = zgetch();
	} else {
		if (fmt != (char *)0)
			(void) fprintf(stderr, "%s", buf);
		(void) fprintf(stderr, "Confirm by typing 'y' or 'Y': ");
		c = getchar();
		while (getchar() != '\n')
			;
	}
	va_end(ap);
	if (strchr(yes, (u_char)c))
		return (1);
	return (0);
}

/*
 * Prompt user to insert a CD-ROM.  We can specify
 * nothing about the volume, a specific volume, or
 * a volume containing specified pieces of software.
 */
int
ask_for_mount(host, device, volume, contents)
	char	*host;
	char	*device;
	char	*volume;
	char	*contents;
{
	char	prompt[1024];
	int	ch, y;
	int	fakedlabel = 0;
	u_long	size, time;

	if (volume != (char *)0 && sscanf(volume, "%lu:%lu", &size, &time) == 2)
		fakedlabel = 1;

	if (volume != (char *)0 && volume[0] != '\0' && !fakedlabel) {
		(void) sprintf(prompt,
		    "Place the disk with label:\n            `%.*s'\n\
        in a disk caddy and insert the caddy in the CD-ROM drive\n\
        `%s' on host `%s'.",
			COLS - 20, volume, device, host);
		y = 7;
	} else if (contents != (char *)0 && contents[0] != '\0') {
		(void) sprintf(prompt,
	    "Place the disk containing `%.*s'\n\
        in a disk caddy and insert the caddy in the CD-ROM drive\n\
        `%s' on host `%s'.",
			COLS - 40, contents, device, host);
		y = 7;
	} else {
		(void) sprintf(prompt,
	    "Place the disk containing the software you wish to install\n\
        in a disk caddy and insert the caddy in the CD-ROM drive\n\
        `%s' on host `%s'.",
			device, host);
		y = 7;
	}

	for (;;) {
		(void) move(cmdy, 0);
		(void) clrtobot();
		(void) mvprintw(cmdy + 3, 8, prompt);
		(void) mvprintw(cmdy + y, 8,
		    "Are you ready to continue? [y] ");

		(void) move(cmdy + y, 39);
		ch = zgetch();
		if (ch == '\n' || ch == 'y')
			break;
		else {
			(void) mvprintw(cmdy + y, 8,
		"Abort this operation and return to the previous menu? [y] ");

			(void) move(cmdy + y, 66);
			ch = zgetch();
			if (ch == '\n' || ch == 'y')
				return (0);
		}
	}
	return (1);
}

char *
getfilename(val)
	char	*val;
{
	static char filename[MAXPATHLEN];
	int     cmdline = cmdy + 2;

	if (val == (char *)0)
		filename[0] = '\0';
	else
		(void) strncpy(filename, val, sizeof (filename));

	(void) move(cmdline, 0);
	(void) clrtobot();

	(void) mvgets(cmdline, 8, 1, (char *)0,
		"Save As: ", filename, sizeof (filename));

#ifdef DEMO
	{
		char	*cp;

		cp = strrchr(filename, '/');
		if (cp++ == (char *)0)
			cp = filename;
		if (getuid() && strcmp(cp, ".swmrc")) {
			asktoproceed(
	"Sorry, for this demo version you are only allowed to create\n\
configuration files named \".swmrc\" when you run the program as\n\
a non super-user.\n");
			filename[0] = '\0';
		}
	}
#endif

	(void) move(cmdline, 0);
	(void) clrtobot();

	return (filename);
}
