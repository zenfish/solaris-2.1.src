#ident "@(#)form.c 1.3 92/03/18 SMI"

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */


/*
 *	File:		form.c
 *
 *	Description:	This file contains the routines needed to display
 *			an ETI form.
 */

#include <form.h>
#include <sys/types.h>
#include <ctype.h>
#include <string.h>
#include "tthostmgr.h"

#define	QUIT		(MAX_COMMAND + 1)
#define	CR		(QUIT + 1)
#define	KEY_RETURN_TO_MAIN	(CR+1)
#define	MAX(a, b)	(((a)>(b))?(a):(b))
#define	MIN(a, b)	(((a)<(b))?(a):(b))


#ifdef __STDC__
extern	void	*malloc(size_t);
static	int	get_request(WINDOW *, int);
static	int	my_driver(FORM *, int);

#else

extern	void	*malloc();

static	int	get_request();
static	int	my_driver();
#endif

/*
 * The following flags are used for forcing a return to the main menu.
 * A return is only possible if the program is in a certain state; 
 * hence, the possible_return flag is set by a caller. Once this is
 * set and the user types Control Q, the return_to_main flag is set
 * and the caller takes appropriate actions to re-display the main menu.
 */
extern	int	possible_return; /* Flag = TRUE, can return to main */
extern	int	return_to_main;	/* Flag = TRUE, return to main menu*/



/*
 * form_show:
 *
 *	This routine is the main driver for form display and
 *	keyboard interaction.
 *
 *	Input:  handle of form to display, and row position on
 *		the screen at which to display the form.
 */

void
#ifdef __STDC__

form_show(
	FORM	*form,		/* form handle */
	int	row_pos)	/* row position to display form */

#else

form_show(form, row_pos)
	FORM	*form;		/* form handle */
	int	row_pos;	/* row position to display form */

#endif
{
	WINDOW	*w;
	int	nrows, ncols;
	int	col_pos;
	int	done = FALSE;
	int	c, ret;
	int	last_index;
	int	border_flg = 1;	/* 1=show border, 0=no border */

	/* Get smallest window size */
	scale_form(form, &nrows, &ncols);

	/*
	 * Clip row position to ensure that at least one
	 * form field, plus border (if any) is displayed.
	 */
	if (row_pos >= (LINES-2*border_flg))
		row_pos = LINES - 2*border_flg;


	/* Create the form */
	col_pos = (COLS - ncols - 2*border_flg)/2 - 1;
	w = newwin(nrows+2*border_flg + 2, ncols+2*border_flg + 2,
	    row_pos, col_pos);

	set_form_win(form, w);
	set_form_sub(form, derwin(w, nrows, ncols, 2, 2));

	/* Enable arrow keys on keypad */
	keypad(w, 1);

	/* Show border if needed */
	if (border_flg)
		box(w, 0, 0);

	/* Display the form */
	post_form(form);
	wrefresh(w);

	/*
	 * Event loop.  For multi-field forms, we let the RETURN key
	 * be used to move from one field to another, EXCEPT, on the
	 * last field, in which we allow the menu to be exitted.
	 */
	last_index = field_count(form) - 1;
	while (! done) {

		/* Determine what the RETURN key should do */
		if (last_index  == field_index(current_field(form)))
			ret = QUIT;
		else
			ret = REQ_NEXT_FIELD;

		switch (form_driver (form, c = get_request (w, ret))) {

			case E_OK:
				break;

			case E_UNKNOWN_COMMAND:
				done = my_driver(form, c);
				break;

			default:
				beep ();	/* signal error */
				break;
		}
	}

	/* Bring down the form and cleanup */
	unpost_form(form);
	werase(w);
	wrefresh(w);
	delwin(form_sub(form));
	delwin(w);
}




/*
 * my_driver:
 *
 *	Handle application-specific events.
 */

static int
#ifdef __STDC__

my_driver(
	FORM	*f,
	int	c)

#else

my_driver(f, c)
	FORM	*f;
	int	c;

#endif
{
	switch (c) {

	case QUIT:
		if (form_driver(f, REQ_VALIDATION) == E_OK)
			return (TRUE);
		break;

	case KEY_RETURN_TO_MAIN:
		if(possible_return == TRUE) {
			return_to_main = TRUE;
			return(TRUE);
		} else {
			break;
		}

	}

	beep(); /* signal error */
	return (FALSE);
}




/*
 *	get_request:
 *
 *		Virtual key mapping to define application commands
 */

static int
#ifdef __STDC__

get_request(
	WINDOW	*w,	/* window in which the event occurred */
	int	ret)	/* CR return request code */

#else

get_request (w, ret)
	WINDOW	*w;	/* window in which the event occurred */
	int	ret;	/* CR return request code */

#endif
{
	static int	mode	= REQ_INS_MODE;
	int		c	= wgetch (w);	/* read a character */

	switch (c)
	{

		/* Move between pages */
		case 0x06:	/* ^F */	return	REQ_NEXT_PAGE;
		case 0x02:	/* ^B */	return	REQ_PREV_PAGE;

		/*
		 * Move between fields.  Note that CR has special
		 * meaning when invoked on last field of form - it
		 * causes the form to exit, see above.
		 */
		case 0x0d:	/* ^M or CR */	return	ret;
		case 0x09:	/* TAB */	return	REQ_NEXT_FIELD;
		case 0x0e:	/* ^N */	return	REQ_NEXT_FIELD;
		case 0x04:	/* ^D */	return	REQ_DOWN_FIELD;
		case 0x10:	/* ^P */	return	REQ_PREV_FIELD;
		case 0x0c:	/* ^L */	return	REQ_LEFT_FIELD;
		case 0x12:	/* ^R */	return	REQ_RIGHT_FIELD;
		case KEY_HOME:			return	REQ_FIRST_FIELD;
		case KEY_LL:			return	REQ_LAST_FIELD;

		/*
		 * Field editting keys.  Note that we try to emulate
		 * the same editting keys (cntl-U & co) as supported
		 * in SunOS.
		 */
		case 0x15:	/* ^U */	return	REQ_DEL_LINE;
		case 0x17:	/* ^W */	return	REQ_DEL_WORD;
		case 0x14:	/* ^T */	return	REQ_PREV_WORD;
		case 0x13:	/* ^S */	return	REQ_BEG_FIELD;
		case 0x05:	/* ^E */	return	REQ_END_FIELD;
		case KEY_LEFT:			return	REQ_LEFT_CHAR;
		case KEY_RIGHT:			return	REQ_RIGHT_CHAR;
		case KEY_DOWN:			return	REQ_DOWN_CHAR;
		case KEY_UP:			return	REQ_UP_CHAR;
		case 0x0f:	/* ^O */	return	REQ_INS_LINE;
		case 0x16:	/* ^V */	return	REQ_DEL_CHAR;
		case 0x19:	/* ^Y */	return	REQ_DEL_LINE;
		case 0x03:	/* ^C */	return	REQ_CLR_EOL;
		case 0x0b:	/* ^K */	return	REQ_CLR_EOF;
		case 0x18:	/* ^X */	return	REQ_CLR_FIELD;

		case 0x7f:	/* DELETE */
		case 0x08:	/* ^H */	return	REQ_DEL_PREV;

		/*
		 * Control Q causes a return to the main menu.
		 */
		case 0x11:	/* ^Q */	return	KEY_RETURN_TO_MAIN;

		/*
		 * ESC toggles INSERT and OVERLAY mode, as seen in many
		 * text editors
		 */
		case 0x1b:	/* ESC */
			if (mode == REQ_INS_MODE)
				return (mode = REQ_OVL_MODE);
			else
				return (mode = REQ_INS_MODE);
	}
	return (c);
}






/*
 * do_form:
 *
 *	Generic routine to handle form creation & destruction
 *	and retrieval of form values.
 */

void
#ifdef __STDC__

do_form(
	Hostid_msg	msgid,		/* msg id of screen message */
	Field_desc	*desc,		/* form field descriptions */
	int		size,		/* number of edittable fields */
	Hostid_msg	interaction,	/* msg id of interaction message */
	Info_header	info_strings)	/* additional header info string */

#else

do_form(msg, desc, size, interaction, info_strings)
	Hostid_msg	msgid;		/* msg id of screen message */
	Field_desc	*desc;		/* form field descriptions */
	int		size;		/* number of edittable fields */
	Hostid_msg	interaction;	/* msg id of interaction message */
	Info_header	info_strings;	/* additional header info string */

#endif
{
	int		numlines;
	FIELD		**fields, **f;
	FORM		*form;
	char		*label;
	int		len;
	int		j,n;
	int		prec;
	Field_desc	*d;

	/* Make sure libcurses has been initialized */
	(void) start_curses();

	/* Print instructions for the attribute being solicitted */
        j = (COLS - strlen(SMSG(msgid))) / 2;
        (void) print_message(SMSG(msgid), 0, &n, j);
        numlines = n + 1;

        /* Print any additional informational header strings */
        for(j=0; j< info_strings.numstr; j++) {
                /* Print canned string if it exists */
                if( info_strings.substrings[j].msgid != INVALID_MSGID) {
                        (void) print_message(SMSG
                                (info_strings.substrings[j].msgid), numlines,
                                &n, 0);
                } else {         /* Otherwise, print string passed in */
                        (void) print_message(info_strings.substrings[j].token,
                                numlines, &n, 0);
                }
                numlines = numlines + n;
        }
      
	/*
	 * Loop thru the information desired, and create a read-only label
	 * field and an edittable field.  Use double spacing between
	 * label/edittable-field pair.
	 */
	f = fields = (FIELD **)malloc((2*size+1) * sizeof (FIELD *));
	for (d=desc, n=0; n < size; d++, n++) {

		/* Read-only label */
		label = SMSG(d->label);
		*f = new_field(1, (int)strlen(label), 2*n, 0, 0, 0);
		set_field_buffer(*f, 0, label);
		field_opts_off(*f, O_ACTIVE);
		*f++;

		/* User edittable field.  */
		*f = new_field(1, d->field_length, 2*n, strlen(label)+2, 0, 0);
		field_opts_off(*f, d->no_opts);
		set_max_field(*f, d->value_length + 1);
		set_field_pad(*f, '_');
		if (d->value != NULL)
			set_field_buffer(*f, 0, d->value);

		set_field_userptr(*f, (char *)d);
		if (d->vmax >= 0) {
			if (d->vmin < 0)
				prec = d->field_length - 1;
			else
				prec = d->field_length;

			set_field_type(*f, TYPE_INTEGER,
				prec, (long)(d->vmin), (long)(d->vmax));
		}
		*f++;
	}
	*f = NULL;

        /* Print instructions for menu interaction */
        (void) print_message(SMSG(interaction), numlines+n+10, &n, 0);

	/* Create the form and display it */
	form = new_form(f = fields);
	form_show(form, numlines+2);

	/* Retrieve form values and Cleanup */
	free_form(form);
	while (*f) {
		if (d = (Field_desc *)field_userptr(*f)) {
			(void) strcpy(d->value, field_buffer(*f, 0));

			/* Remove trailing blanks */
			for (len = strlen(d->value)-1;
			    (len >=0) && isspace(d->value[len]);
			    len--)
				d->value[len] = NULL;
		}
		free_field(*f++);
	}

	clear();
	refresh();
}
