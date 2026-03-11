#ifndef lint
static char rcsid[] = "@(#)subr.c 1.5 92/04/03";
#endif

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <curses.h>
#include <sys/termios.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include "install.h"

static int  curseson;		       /* 1 -> curses initialized */
static struct termios termios;	       /* to learn kill character */

/*
 * prompt() prints a nice message and reads a line of terminal input
 */
char       *
prompt(char *str, char *def)
{
    char       *ret;
    char        buf[BUFSIZE];

    for (;;) {
	if (def == NULL)
	    (void) printf("%s: ", str);
	else
	    (void) printf("%s [%s]: ", str, def);
	(void) fflush(stdout);
	if (gets(buf) == NULL)
	    die("prompt: read error or EOF\n");
	if (buf[0] == '\0') {
	    if (def != NULL) {
		(void) strcpy(buf, def);
		break;
	    }
	} else
	    break;
    }

    ret = strdup(buf);
    if (ret == NULL)
	die("prompt: strdup failed\n");

    return (ret);
}

/*
 * get_diskspace() returns the amount of free space on a file system
 */
int
get_diskspace(char *dir)
{
    struct statvfs st;

    if (statvfs(dir, &st) < 0)
	die("get_diskspace: statfs failed\n");

    return (st.f_bavail * 1024);
}

/*
 * isfile() checks to see if its argument exists
 */
int
isfile(char *path)
{
    if (access(path, F_OK) == 0)
	return (1);
    else
	return (0);
}

/*
 * isdir() checks to see if its argument is a directory
 */
int
isdir(char *path)
{
    struct stat st;

    if (stat(path, &st) != 0)
	return (0);

    if (S_ISDIR(st.st_mode))
	return (1);
    else
	return (0);
}

/*
 * addnode() adds a node to a list, and sets the name and type fields
 */
struct node *
addnode(struct node **listp, char *name, int type)
{
    struct node *p, *q;

    if ((p = (struct node *) malloc(sizeof(struct node))) == NULL)
	die("addnode: malloc failed\n");
    p -> type = type;
    if ((p -> name = strdup(name)) == NULL)
	die("addnode: strdup failed\n");
    p -> next = NULL;

    if (*listp == NULL)
	*listp = p;
    else {
	for (q = *listp; q -> next != NULL; q = q -> next)
	     /* do nothing */ ;
	q -> next = p;
    }

    return (p);
}

/*
 * dot_to_underscore() returns its argument with all dots converted to
 * underscores
 */
char       *
dot_to_underscore(char *str)
{
    char       *cp, *ret;

    if ((ret = strdup(str)) == NULL)
	die("dot_to_underscore: strdup failed\n");
    while ((cp = strchr(ret, '.')) != NULL)
	*cp = '_';
    for (cp = ret; *cp != '\0'; cp++)
	*cp = tolower(*cp);

    return (ret);
}

/*
 * die() - print an informative message, then exit
 */
/* VARARGS0 */
void
die(char *format, ...)
{
    va_list     args;

    cleanup(0);
    va_start(args, format);
    (void) fprintf(stderr, "%s:  ", progname);
    (void) vfprintf(stderr, format, args);
    va_end(args);
    exit(1);
}

/* When done with curses */
void
cleanup(int doexit)
{
    if (curseson) {
	noraw();
	echo();
	move(stdscr -> _maxy, 0);
	refresh();
	endwin();
    }
    if (doexit)
	exit(0);
}

char
confirm(char *message)
{
    WINDOW     *confirmwin;
    int         i, start;
    char        stars[SCREENWID + 1], t;
    char        buf[BUFSIZE];

    (void) sprintf(buf, " %s:    ", message);
    start = (SCREENWID - (int) strlen(buf)) / 2;

    confirmwin = newwin(0, 0, 19, 0);
    for (i = 0; i < SCREENWID; i++)
	stars[i] = '*';
    stars[i] = '\0';
    (void) mvwprintw(confirmwin, 0, 0, "%s", stars);
    (void) mvwprintw(confirmwin, 1, 0, "%s", stars);
    (void) mvwprintw(confirmwin, 2, 0, "%s", stars);
    (void) mvwprintw(confirmwin, 3, 0, "%s", stars);
    (void) mvwprintw(confirmwin, 4, 0, "%s", stars);
    (void) mvwprintw(confirmwin, 2, start, buf);
    (void) wrefresh(confirmwin);
    t = getch();
    touchwin(stdscr);
    delwin(confirmwin);
    (void) wrefresh(stdscr);
    return t;
}

int
zgetch(void)
{
    int         c;
    char        t;

    for (;;) {
	(void) fflush(stdout);
	refresh();
	c = getch();
	if (c == '\014') {	       /* control-L -- replot */
	    (void) wrefresh(curscr);
	    continue;
	}
	if (c == termios.c_cc[VSUSP]) {/* control-Z -- suspend */
	    (void) kill(getpid(), SIGTSTP);
	    continue;
	}
	if (c != termios.c_cc[VINTR])  /* control-c or whatever */
	    return c;

	if (num_selected == 0 || ((t = confirm(
	    "Do you really wish to exit and discard your changes (y/n)")) ==
				  'y' || t == 'Y'))
	    cleanup(1);
    }
}

/* start curses */
void
setup(void)
{
    if (ioctl(0, TCGETS, &termios) == -1)
	die("ioctl to get terminal char's failed\n");
    curseson = 1;
    (void) initscr();
    raw();
    noecho();
}
