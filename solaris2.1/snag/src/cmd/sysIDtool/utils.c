
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		utils.c
 *
 *	Description:	This file contains general utility routines.
 */

#pragma	ident	"@(#)utils.c	1.11	92/04/29 SMI"

#include <unistd.h>
#include <stdlib.h>
#include <menu.h>
#include <locale.h>
#include <malloc.h>

#ifdef SUNOS41
#include <varargs.h>
#else
#include <stdarg.h>
#endif

#include "sysidtool.h"


int	curses_on = FALSE;	/* indicates whether or not curses */
					/* was ever initialized */

extern	char	**format_message();
extern	char	*strdup();





/*
 * print_message_args:
 *
 * 	Routine to display formatted messages.
 *
 *	Similar to print_message() below, but accepts a message code
 *	and variable number of arguments for substitution in the msg.
 */

void
#ifdef __STDC__

print_message_args(
	Sysid_msg	code,		/* message code reference */
	int		row,		/* terminal row to begin printing msg */
	int		*numlines,	/* # of rows used for msg display */
	...)				/* arguments */

#else

print_message_args(code, row, numlines, va_alist)
	Sysid_msg	code;		/* message code reference */
	int		row;		/* terminal row to begin printing msg */
	int		*numlines;	/* # of rows used for msg display */
	va_dcl				/* arguments */

#endif

{
	va_list	args;		/* Varargs argument list pointer */
	char	msgbuf[1024];	/* Local error message buffer */

	/* Position to variable arguments in call list */
#ifdef __STDC__
	va_start(args, numlines);
#else
	va_start(args);
#endif

	/* Get the error message text and substitute arguments */
	vsprintf(msgbuf, SMSG(code), args);
	va_end(args);

	/* Format the message and print it */
	(void) print_message(msgbuf, row, 0, numlines);
}





/*
 * print_message:
 *
 * 	Routine to display formatted messages.
 *
 *	Used in cases where caller already has a message string
 *	and does not require argument substitution (or caller did
 *	that on its own).
 */

void
#ifdef __STDC__

print_message(
	char	*message,	/* actual message string */
	int	row,		/* terminal row to begin printing msg */
	int	col,		/* left margin for message */
	int	*numlines)	/* # of rows used for msg display */

#else

print_message(message, row, col, numlines)
	char	*message;	/* actual message string */
	int	row;		/* terminal row to begin printing msg */
	int	col;		/* left margin for message */
	int	*numlines;	/* # of rows used for msg display */

#endif
{

	char	**msg_array, **p;
	char	*msg;
	int	n;

	/*
	 * Get copy of message, since it might point to static storage,
	 * and fmt() will want to free it up when it formats a new message.
	 */
	msg = strdup(message);
	p = msg_array = format_message(msg, col);

	/* Display the message */
	n = 0;
	while (p && *p) {
		if (curses_on)
			mvprintw(n+row, col, *p);
		else
			printf("\n%s", *p);
		p++;
		n++;
	}
	if (curses_on)
		refresh();

	if (numlines)
		*numlines = n;

	/*
	 * now we have to free all of the strings
	 * BUT, this is only really one string as
	 * far as the malloc/free heap code is concerned
	 * Its address is the first  item in the array...
	 * therefore ONLY the first address has to be freed!
	 */
	free(msg_array[0]);
	free(msg_array);
}



/*
 * start_curses:
 *
 *	If curses isn't on, then turn it on.
 */

void
start_curses()
{
	if (curses_on == TRUE)
		return;

	/* curses initialization */
	initscr ();
	nonl ();
	raw ();
	noecho ();
	clear ();
	set_menu_mark(NULL, ">");

	curses_on = TRUE;
	(void) set_default_msg_width(COLS);
}



/*
 * end_curses:
 *
 *	If curses isn't off, then turn it off.
 */

void
end_curses()
{
	/* curses termination */
	if (curses_on == FALSE)
		return;
	clear();
	refresh();
	endwin ();
	curses_on = FALSE;
}


/*
 * goodbye:
 *
 *	Routine to display standard sysIDtool goodbye message.
 */

void
goodbye(stage_flag)
int	stage_flag;
{
	if (curses_on == FALSE)
		return;

	if(stage_flag == NETINIT)
		(void) print_message(MSG(GOODBYE_NETINIT), 0, 0, NULL);
	else if(stage_flag == NISINIT)
		(void) print_message(MSG(GOODBYE_NISINIT), 0, 0, NULL);
	else
		(void) print_message(MSG(GOODBYE_SYSINIT), 0, 0, NULL);
	(void) sleep(5);

	clear();
	refresh();
}



/*
 * prompt_error
 *
 *	Routine to display an error message, and wait for the user
 *	to hit any key to continue.
 */

void
#ifdef __STDC__

prompt_error(
	Sysid_msg	code,	/* error msg code */
	...)

#else

prompt_error(code, va_alist)
	Sysid_msg	code;	/* error msg code */
	va_dcl			/* argument list */

#endif

{
	va_list	args;		/* Varargs argument list pointer */
	char	msgbuf[1024];	/* Local error message buffer */
	int	n;

	/* Position to variable arguments in call list */
#ifdef __STDC__
	va_start(args, code);
#else
	va_start(args);
#endif

	/* Get the error message text and substitute arguments */
	vsprintf(msgbuf, SMSG(code), args);
	va_end(args);

	/* Format the message and print it */
	(void) print_message(msgbuf, 0, 0, &n);

	/* Hit any key to continue */
	(void) print_message(MSG(CONTINUE_KEY), n+2, 0, NULL);
	getchar();

	/*
	 * Curses may not have been started, as in the case where
	 * we don't know the terminal type.
	 */
	if (curses_on == TRUE) {
		clear();
		refresh();
	}
}
