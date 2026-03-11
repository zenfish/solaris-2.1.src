
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		form.c
 *
 *	Description:	This file contains the routines needed to display
 *			an ETI form.
 */

#pragma	ident	"@(#)form.c	1.14	92/06/19 SMI"

#include <form.h>
#include <sys/types.h>
#include <ctype.h>
#include <string.h>
#include <malloc.h>
#include "sysidtool.h"

#define	QUIT		(MAX_COMMAND + 1)
#define	CR		(QUIT + 1)
#define	MAX(a, b)	(((a)>(b))?(a):(b))
#define	MIN(a, b)	(((a)<(b))?(a):(b))
#define PAD_CHAR	'_'


#ifdef __STDC__
extern	void	*malloc(size_t);
extern	int	_ovl_mode(FORM *);

static	int	get_request(FORM *, WINDOW *, int);
static	int	my_driver(FORM *, int);

#else

extern	int	_ovl_mode();
extern	void	*malloc();

static	int	get_request();
static	int	my_driver();
#endif

/*
 * Shared variables.
 */

int	top_of_form;		/* Top line of displayed form */
int	left_of_form;		/* Left most column in form */
int	error_row;		/* Line on which to display errors */
int	clear_error;		/* Keystrokes since error was displayed */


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
	int	i, c, ret;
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
	left_of_form = col_pos + 2*border_flg;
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
	clear_error = CLEAR_ERR + 1;	/* No need to clear until error */
	last_index = field_count(form) - 1;
	while (! done) {

		/* Determine what the RETURN key should do */
		if (last_index  == field_index(current_field(form)))
			ret = QUIT;
		else
			ret = REQ_NEXT_FIELD;

		switch (form_driver (form, c = get_request (form, w, ret))) {

			case E_OK:
				clear_error++;
				break;

			case E_UNKNOWN_COMMAND:
				clear_error++;
				done = my_driver(form, c);
				break;

			default:
				beep ();	/* signal error */
				break;
		}

		/*
		 * Clear error line if we've reached the keystroke
		 * threshhold for displaying errors.
		 */

		if (clear_error == CLEAR_ERR) {
			for (i = 0; i < ERR_ROWS; i++) {
				move(error_row + i, 0);
				clrtoeol();
			}
			refresh();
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

	}

	beep(); /* signal error */
	return (FALSE);
}




/*
 *	get_request:
 *
 *		Virtual key mapping to define application commands
 */

static int	mode	= REQ_OVL_MODE;

static int
#ifdef __STDC__

get_request(
	FORM    *form,	/* form being processed */
	WINDOW	*w,	/* window in which the event occurred */
	int	ret)	/* CR return request code */

#else

get_request (form, w, ret)
	FORM    *form;	/* form being processed */
	WINDOW	*w;	/* window in which the event occurred */
	int	ret;	/* CR return request code */

#endif
{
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
		case 0x7f:	/* DELETE */
		case 0x08:	/* ^H */

			/*
			 * If at first character of the field, then
			 * translate the delete request to a request
			 * to move to the beginning of the field.  This
			 * will keep the cursor at the current field,
			 * and prevent the form driver from attempting
			 * to move up to the previous field.
			 */

			return (((form->curcol == 0) && (form->currow == 0)) ?
					REQ_BEG_FIELD : REQ_DEL_PREV);

		case 0x19:	/* ^Y */	return	REQ_DEL_LINE;
		case 0x03:	/* ^C */	return	REQ_CLR_EOL;
		case 0x0b:	/* ^K */	return	REQ_CLR_EOF;
		case 0x18:	/* ^X */	return	REQ_CLR_FIELD;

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
	Sysid_msg	msg,		/* msg id of screen message */
	Field_desc	*desc,		/* form field descriptions */
	int		size,		/* number of edittable fields */
	int		skips,		/* Extra blank lines before form */
	void 		(*init_field)(FORM *)) /* Field init routine */

#else

do_form(msg, desc, size, skips, init_field)
	Sysid_msg	msg;		/* msg id of screen message */
	Field_desc	*desc;		/* form field descriptions */
	int		size;		/* number of edittable fields */
	int		skips;		/* Extra blank lines before form */
	void 		(*init_field)(FORM *)); /* Field init routine */

#endif
{
	int		numlines;
	FIELD		**fields, **f;
	FORM		*form;
	FIELDTYPE	**ftypes, **ftpp;
	char		*label;
	int		len;
	int		i, n;
	int		prec;
	Field_desc	*d;

	/* Make sure libcurses has been initialized */
	(void) start_curses();

	/* Introduction to date & time screen */
	(void) print_message(SMSG(msg), 0, 0, &n);
	top_of_form = n + 1;
	numlines = top_of_form + skips;

	/*
	 * Loop thru the information desired, and create a read-only label
	 * field and an edittable field.  Use double spacing between
	 * label/edittable-field pair.
	 */
	f = fields = (FIELD **)malloc((2*size+1) * sizeof (FIELD *));
	ftpp = ftypes = (FIELDTYPE **)malloc((size+1) * sizeof(FIELDTYPE *));
	for (d=desc, n=0; n < size; d++, n++) {

		/* Read-only label */
		label = SMSG(d->label);
		*f = new_field(1, (int)strlen(label), 2*n, 0, 0, 0);
		set_field_buffer(*f, 0, label);
		field_opts_off(*f, O_ACTIVE);
		f++;

		/* User edittable field.  */
		*f = new_field(1, d->field_length, 2*n, strlen(label)+2, 0, 0);
		field_opts_off(*f, d->no_opts);
		set_max_field(*f, d->value_length + 1);
		set_field_pad(*f, PAD_CHAR);

		set_field_userptr(*f, (char *)d);
		if (d->vmax >= 0) {
			if (d->vmin < 0)
				prec = d->field_length - 1;
			else
				prec = d->field_length;

			set_field_type(*f, TYPE_INTEGER,
				prec, (long)(d->vmin), (long)(d->vmax));
		}
		if (d->validate != NULL) {
			*ftpp = new_fieldtype(d->validate, NULL);
			set_field_type(*f, *ftpp);
			ftpp++;
		}
		f++;
	}
	*f = NULL;
	*ftpp = NULL;

	error_row = numlines+(2*n)+5;
	if (size == 1)
		(void) print_message(MSG(SINGLE_FIELD_INTERACTION),
			error_row+ERR_ROWS+0, 0, &n);
	else
		(void) print_message(MSG(MULTI_FIELD_INTERACTION),
			error_row+ERR_ROWS+0, 0, &n);

	/* Create the form and display it */
	form = new_form(fields);
	if (init_field != NULL) {
		set_field_init(form, init_field);
	}
	for (d=desc, f=fields, n=0; n < size; d++, f+=2, n++) {
		if (d->value != NULL)
			set_field_buffer(*(f+1), 0, d->value);
	}
	if (mode == REQ_OVL_MODE) {
		(void) _ovl_mode(form);
	}
	form_show(form, numlines+1);

	/* Retrieve form values and Cleanup */
	for (ftpp = ftypes; *ftpp != NULL; *ftpp++) {
		free_fieldtype(*ftpp);
	}
	free(ftypes);
	free_form(form);
	f = fields;
	while (*f != NULL) {
		if (d = (Field_desc *)field_userptr(*f)) {
			(void) strcpy(d->value, field_buffer(*f, 0));

			/* Remove trailing blanks */
			for (len = strlen(d->value)-1;
			    (len >=0) && isspace(d->value[len]);
			    len--)
				d->value[len] = NULL;

			/* Change spaces back to the pad character. */
			for (i = 0; d->value[i] != NULL; i++) {
				if (d->value[i] == ' ') {
					d->value[i] = PAD_CHAR;
				}
			}
		}
		free_field(*f++);
	}

	clear();
	refresh();
}
