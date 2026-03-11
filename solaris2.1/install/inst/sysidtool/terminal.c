
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		get_terminal.c
 *
 *	Description:	This file contains the routines needed to get the
 *			terminal type.
 */

#pragma	ident	"@(#)terminal.c	1.12	92/02/26 SMI"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <malloc.h>
#include <string.h>
#include "sysidtool.h"

#ifdef sun386
#include <ctype.h>
#endif

struct  term_id {
	Sysid_msg	msgid;	/* id of internationalized text message */
	char		*name;	/* actual value for TERM environment variable */
};

extern	char		*getenv();
extern	int		putenv();
extern	int		tgetent();

static	void		verify_term_list();
static	void		print_list();
static	void		print_other();

#ifdef __STDC__
extern	int		read(int, char *, int);
static	void		set_term_type(char *);
static struct term_id  *verify_selection(char *);
static	void		get_stdin(char *);
#else
extern	int		read();
static	void		set_term_type();
static	struct term_id	*verify_selection();
static	void		get_stdin();
#endif


/*
 * Any terminal that you want to display in the selection list,
 * need only be added to this list, with values as specified
 * by the `term_id' structure, above.
 */
static	struct term_id  term_list[] = {
	{TAG(ANSI),		"ansi"		},
	{TAG(VT52),		"vt52"		},
	{TAG(VT100),		"vt100"		},
	{TAG(H19),		"h19"		},
	{TAG(ADM31),		"adm31"		},
	{TAG(SUN_WORKSTATION),	"sun"		},
	{TAG(TELEVIDEO_910),	"tvi910+"	},
	{TAG(TELEVIDEO_925),	"925"		},
	{TAG(WYSE_50),		"wyse50"	}, 

	/*
	 * Add new terminal entries above here.  Don't touch
	 * anything below here.
	 */
	{TAG(OTHER_TERMINAL),	NULL	},	/* used for manual entry */
};

static	int	*term_index;
static	int	term_size;	/* size of term_list */
static	int	num_terms;	/* # terminal entries in term_list that */
				/* exist in terminfo database			*/

static	char	term[MAX_TERM];	/* for setting TERM environment var */


/*
 * prompt_terminal:
 *
 *	This routine is the client interface routine
 *	used for retrieving the console terminal type.
 *
 *	Input:  pointer to character buffers in which to place the
 *		terminal type.
 */

void
#ifdef __STDC__
prompt_terminal(
	char		*termtype)

#else

prompt_terminal(termtype)
	char		*termtype;

#endif
{
	char		buf[BUFSIZ];		/* input buffer */
	int		done = 0;		/* got terminal yet? */
	int		i;
	struct term_id	*selected;


	/*
	 * Pick one of the entries and make sure we can open
	 * the terminfo file.  If we can't, we should be able to
	 * proceed with an ugly interface using printf.  That's
	 * the fallback strategy eventually, but doesn't work now.
	 */
	if (tgetent(buf, term_list[0].name) == -1) {
		termtype[0] = NULL;
		return;
	}

	/*
	 * For each terminal in term_list that has a terminfo entry,
	 * save it's index.
	 */
	term_size = sizeof (term_list) / sizeof (struct term_id);
	term_index = (int *)malloc(term_size * sizeof (int));
	verify_term_list();

	/* main loop */
	do {
		/*
		 * Print terminal selection list only if there are valid
		 * terminfo entries for the selection.  Otherwise, force
		 * manual entry of terminal.
		 */
		if ((num_terms <= 1) || (term_list[0].name == NULL)) {
			/* Force manual entry */
			for (i=0; i < term_size; i++)
				if (term_list[i].msgid == TAG(OTHER_TERMINAL))
					break;
			selected = &term_list[i];
		} else {
			/* Present terminal selection list */
			print_list();
			get_stdin(buf);

			/*
			 * Make sure user entered only a number as specified
			 * in the list.  Valid selection will return pointer
			 * to corresponding term_list entry.
			 */
			selected = verify_selection(buf);
			if (!selected)
				continue;
		}

		/* Check for list terminal selection or manual entry */
		if (selected->msgid == TAG(OTHER_TERMINAL)) {

			/* Prompt for manual entry */
			print_other();
			get_stdin(buf);
			(void) strcpy(termtype, buf);

			/* Error if nothing entered */
			if (buf[0] == NULL) {
				(void) print_message(
					MSG(NO_TTY_ENTERED),
					0, 0, NULL);
				continue;
			}


			/*
			 * Verify that there is a terminfo entry
			 */
			switch (tgetent(buf, termtype)) {

			case 0:		/* no terminfo entry */
				(void) print_message(
				    MSG(TERMINAL_TYPE_NOT_FOUND),
				    0, 0, NULL);
				termtype[0] = NULL;
				break;

			case 1:		/* terminfo entry found */
				done = 1;
				break;
			}
		} else {
			/* Valid terminal selection from list */
			(void) strcpy(termtype, selected->name);
			done = 1;
		}

	} while (!done);

	/* Cleanup, and set TERM environment variable */
	free(term_index);
	set_term_type(termtype);
}



/*
 * get_stdin
 *
 *	Read stdin, and remove any leading or trailing blanks.
 *
 *	Input: buffer to receive user input.
 */

static	void
#ifdef __STDC__
get_stdin(
	char	*buf)

#else

get_stdin(buf)
	char	*buf;

#endif
{
	int	i;
	char	tmp[BUFSIZ];

	/* Read stdin, return if nothing entered */
	i = read(0, buf, BUFSIZ);
	buf[i] = NULL;
	if (i == 0)
		return;

	/* Delete leading blanks */
	for (i=0; i<(int)strlen(buf); i++) {
		if (!isspace(buf[i]))
			break;
	}

	/* Refresh buf */
	(void) strcpy(tmp, &buf[i]);
	(void) strcpy(buf, tmp);

	/* Delete trailing blanks */
	for (i=strlen(buf)-1; i>=0; i--)
		if (!isspace(buf[i]))
			break;

	if (i >= 0)
		buf[i+1] = NULL;
}



/*
 * verify_selection
 *
 *	Syntax check on user input.  Make sure user entered only
 *	a valid digit from the selection list.
 *
 *	Input:  pointer to buffer containing user character input.
 *
 *	Returns: pointer to `term_id' structure of selected terminal,
 *	otherwise returns NULL.
 */

static struct term_id *
#ifdef __STDC__
verify_selection(
	char	*buf)
#else

verify_selection(buf)
	char	*buf;

#endif
{
	int	i;

	/* Error if nothing entered */
	if (buf[0] == NULL) {
		(void) print_message(MSG(NOTHING_SELECTED), 0, 0, NULL);
		return (NULL);
	}

	/* Verify selection syntax */
	for (i=0; buf[i]; i++) {
		if (!isdigit(buf[i])) {
			(void) print_message(MSG(NOT_A_DIGIT), 0, 0, NULL);
			return (NULL);
		}
	}

	/* Verify that the selection was proper */
	i = atoi(buf);
	if (i > num_terms) {
		(void) print_message(MSG(INVALID_NUMBER), 0, 0, NULL);
		return (NULL);
	}

	/* return address of selected entry */
	return (&term_list[term_index[i-1]]);
}



/*
 * set_term_type
 *
 *	Set TERM environment variable
 */

static void
#ifdef __STDC__
set_term_type(
	char	*termtype)

#else

set_term_type(termtype)
	char	*termtype;

#endif
{
	sprintf(term, "TERM=%s", termtype);
	putenv(term);
}



/*
 * verify_term_list
 *
 *	For each entry in default terminal selection
 *	list, make sure it has a terminfo entry, other-
 *	wise, we don't display it.
 */

static void
verify_term_list()
{
	int	i;
	char	buf[BUFSIZ];

	for (num_terms=0, i=0; i < term_size; i++) {

		if (term_list[i].name != NULL) {

			switch (tgetent(buf, term_list[i].name)) {

			case 1:		/* terminfo entry found, record index */
				term_index[num_terms++] = i;
				break;

			case 0:		/* no terminfo entry */
				break;
			}
		}
		else
			/* We want the manual selection to always display */
			term_index[num_terms++] = i;
	}
}




/*
 * print_list
 *
 *	Print the list of supported terminal types.
 */

static  void
print_list()
{
	int	i;
	char	*buf, *p;

#define	LIST_FMT	" %d) %s"

	/* First, print the selection list. */
	(void) print_message(MSG(SELECT_TERMINAL_TYPE), 0, 0, NULL);

	for (i=0; i<num_terms; i++) {
		p = SMSG(term_list[term_index[i]].msgid);
		buf = (char *)malloc(strlen(LIST_FMT) + strlen(p) + 1);
		sprintf(buf, LIST_FMT, i+1, p);
		(void) print_message(buf, 0, 0, NULL);
		free(buf);
	}

	/* Then, print the manual selection entry */
	(void) print_message(MSG(TYPE_TERM_NUMBER), 0, 0, NULL);
	(void) fflush(stdout);
}




/*
 * print_other
 *
 *	Print the manual entry prompt.
 */

static  void
print_other()
{
	(void) print_message(MSG(ENTER_TERMINAL_TYPE), 0, 0, NULL);
	(void) fflush(stdout);
}
