
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */


/*
 *	File:		confirm.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user for confirmation of their previous
 *			input.
 */

#pragma	ident	"@(#)confirm.c	1.3	92/02/26 SMI"

#include <menu.h>
#include <form.h>
#include <sys/types.h>
#include <ctype.h>
#include <string.h>
#include "sysidtool.h"


#ifdef __STDC__

static int max_width(Confirm_data *, int, int *);

#else

static int max_width();

#endif


/*
 * prompt_confirm:
 *
 *	This routine is the client interface routine used for
 *	for confirming previous input.
 *
 *	Input:  data_list = Data being confirmed.
 *
 *		num_items = Number of items in data_list to be confirmed.
 *
 *	Returns: 1 if the input is correct, otherwise 0.
 */

static	Menu_desc	confirm[] = {
	{TAG(NO_THE_INPUT_IS_INCORRECT), NULL},
	{TAG(YES_THE_INPUT_IS_CORRECT),	NULL},
};

int
#ifdef __STDC__
prompt_confirm(
	Confirm_data *data_list,
	int num_items)
#else
prompt_confirm(data_list, num_items)
	Confirm_data *data_list;
	int num_items;
#endif
{
	char *inp;
	char *outp;
	int indent;		/* Indentation for confirmation list */
	char msg[4096];		/* 4K buffer for display message */
	int i, j, n;

	/*
	 * Construct confirmation header.
	 */

	outp = msg;
	inp = MSG(CONFIRM);
	while (*inp != NULL) {
		*outp++ = *inp++;
	}

	/*
	 * Fill in the information to confirm.
	 */

/********
 *
 * The following statement can be used to center the list of
 * configuration information displayed to the user.
 *
	indent = (get_default_msg_width()
	       - max_width(data_list, num_items, &max_id)
	       - 2) / 2;
 *
 */
	indent = 0;
	for (i = 0; i < num_items; i++) {
		for (j = 0; j < indent; j++) {		/* Indent */
			*outp++ = ' ';
		}
		j = 0;
		inp = data_list[i].field_id;		/* Field tag */
		while (*inp != NULL) {
			j++;
			*outp++ = *inp++;
		}
/********
 *
 * Some alignment stuff to go along with the indentation
 * stuff.
 *
		while (j < max_id) {
			j++;
			*outp++ = ' ';
		}
 *
 */
		*outp++ = ' ';				/* 2 space sep. */
		*outp++ = ' ';
		inp = data_list[i].value;		/* Field value */
		while (*inp != NULL) {
			*outp++ = *inp++;
		}
		*outp++ = '\n';
	}

	*outp = NULL;

	/*
	 * Prompt for user confirmation.
	 */

	n = do_menu2(msg, confirm, sizeof (confirm) / sizeof (Menu_desc), 0);

	switch (confirm[n].msgid) {

	case TAG(YES_THE_INPUT_IS_CORRECT):
		return (1);

	case TAG(NO_THE_INPUT_IS_INCORRECT):
	default :
		return (0);
	}

}


/*
 * max_width:
 *
 *	Compute the maximum width needed to hold both the largest
 *	item tag and largest item value in the specified list of
 *	configuration data.
 *
 *	Input: list_data = List of data being confirmed.
 *
 *	       num_items = Number of items in list.
 *
 *	Output: Maximum width (length of largest tag + length of
 *		largest value).
 *
 *		*max_id is set to the length of the largest item tag
 *		in the list of configuration information.
 */

static
int
#ifdef __STDC__
max_width(
	Confirm_data *list_data,
	int num_items,
	int *max_id)
#else
max_width(list_data, num_items, max_id);
	Confirm_data *list_data;
	int num_itmes;
	int *max_id;
#endif
{
	int max_value;
	int len;
	int i;

	*max_id = 0;
	max_value = 0;
	for (i = 0; i < num_items; i++) {
		len = strlen(list_data[i].field_id);
		if (len > *max_id) {
			*max_id = len;
		}
		len = strlen(list_data[i].value);
		if (len > max_value) {
			max_value = len;
		}
	}

	return(*max_id + max_value);
}

