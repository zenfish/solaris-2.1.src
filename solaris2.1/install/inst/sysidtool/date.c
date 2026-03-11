
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */


/*
 *	File:		get_date_time.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user for the date and time.
 */

#pragma	ident	"@(#)date.c	1.7	92/06/19 SMI"

#include <stdio.h>
#include <string.h>
#include <form.h>
#include <ctype.h>
#include "sysidtool.h"

static Field_desc	dateinfo[] = {
	{TAG(YEAR),   NULL, 4,	MAX_YEAR,   0, 9999, O_AUTOSKIP, NULL},
	{TAG(MONTH),  NULL, 2,	MAX_MONTH,  1, 12,   O_AUTOSKIP, NULL},
	{TAG(DAY),    NULL, 2,	MAX_DAY,    1, 31,   O_AUTOSKIP, NULL},
	{TAG(HOUR),   NULL, 2,	MAX_HOUR,   0, 23,   O_AUTOSKIP, NULL},
	{TAG(MINUTE), NULL, 2,	MAX_MINUTE, 0, 59,   O_AUTOSKIP, NULL},
};


/*
 * update_date:
 *
 *	This routine refreshes the date and time line that is displayed
 *	at the top of the date and time form.  It is used to refresh
 *	the date and time after the user leaves any field of the form.
 */

static
void
#ifdef __STDC__

update_date(FORM *form)

#else

update_date(form)
	FORM *form;

#endif

{
	char *year;
	char *month;
	char *day;
	char *hour;
	char *minute;
	FIELD **fields;
	char date[64];
	struct tm tm;

	fields = form_fields(form);
	if (fields != NULL) {
		year   = field_buffer(*(fields + 1), 0);
		month  = field_buffer(*(fields + 3), 0);
		day    = field_buffer(*(fields + 5), 0);
		hour   = field_buffer(*(fields + 7), 0);
		minute = field_buffer(*(fields + 9), 0);
	} else {
		year = month = day = hour = minute = "  ";
	}

	tm.tm_year = atoi(year+2);
	tm.tm_mon = atoi(month)-1;
	tm.tm_mday = atoi(day);
	tm.tm_hour = atoi(hour);
	tm.tm_min = atoi(minute);
	strftime(date, sizeof(date), "%x %R", &tm);
	move(top_of_form, left_of_form);
	clrtoeol();
	print_message(date, top_of_form, left_of_form, NULL);
	refresh();

	return;
}


/*
 * prompt_date:
 *
 *	This routine is the client interface routine
 *	used for retrieving the date & time information from the user.
 *
 *	Input:	pointers to character buffers in which to place the
 *		values for the various components of date & time.
 */

void
#ifdef __STDC__

prompt_date(
	char	*year,
	char	*month,
	char	*day,
	char	*hour,
	char	*minute)

#else

prompt_date (year, month, day, hour, minute)
	char	*year;
	char	*month;
	char	*day;
	char	*hour;
	char	*minute;

#endif

{
	Field_desc	*d = &dateinfo[0];

	dateinfo[0].value = year;
	dateinfo[1].value = month;
	dateinfo[2].value = day;
	dateinfo[3].value = hour;
	dateinfo[4].value = minute;

	(void) do_form(TAG(PLEASE_ENTER_DATE_AND_TIME), d,
		sizeof (dateinfo) / sizeof (Field_desc), 0, update_date);
}
