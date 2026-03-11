#ifndef lint
static  char sccsid[] = "@(#)datefield.c 1.7 92/09/18 Copyr 1991 Sun Microsystems, Inc.";
#endif
/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */
#include <stdio.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/font.h>
#include "util.h"
#include "graphics.h"
#include "timeops.h"
#include "props.h"
#include "editor.h"
#include "calendar.h"
#include "datefield.h"
#include "gettext.h"

static int
parse_datefield(p, date, m, d, y)
        Props *p;
        char *date;
        char *m, *d, *y;
{
        char separator[2];
        char *first, *second, *third;
        char *tmp_date;
 
        tmp_date = strdup(date);
        get_label_separator(p->separator_VAL, separator);
        first = strtok(tmp_date, separator);
	   if ( strcoll(first, date) == 0 ) {    /* separator not found */
			free(tmp_date);
			return 0;	
	   }
        second = strtok(NULL, separator);
        third = strtok(NULL, separator);
        if (p->ordering_VAL == Order_MDY) {
                cm_strcpy(m, first);
                cm_strcpy(d, second);
                cm_strcpy(y, third);
        }
        else if (p->ordering_VAL == Order_DMY) {
                cm_strcpy(m, second);
                cm_strcpy(d, first);
                cm_strcpy(y, third);
        }
        else if (p->ordering_VAL == Order_YMD) {
                cm_strcpy(m, second);
                cm_strcpy(d, third);
                cm_strcpy(y, first);
        }
        free(tmp_date);
	   return 1;
}
/* Returns a date string that parser can handle */
extern char *
get_date_str(p, pi)
        Props *p;
	Panel_item pi;
{
        char mo[3], day[3], yr[5];
        char *date;
        static char buf[80];
 
        date = (char*)xv_get(pi, PANEL_VALUE);
        /* cm_getdate() likes m/d/y format */
	if (date == NULL || *date == '\0')
		format_date2(calendar->view->date, Order_MDY,
			Separator_Slash, buf);
        if  (p->ordering_VAL == Order_MDY &&
                        p->separator_VAL == Separator_Slash)
                cm_strcpy(buf, date);
        else {
                if ( parse_datefield(p, date, mo, day, yr) ) {
                	sprintf(buf, "%s/%s/%s", mo, day, yr);
			 } else {
					return ((char *)NULL);
			 }
        }
        return buf;
}
extern void
set_date_on_panel(t, pi, order, separator)
	Tick t;
	Panel_item pi;
	Ordering_Type order;
	Separator_Type separator;
{
	char buf[15];

	format_date2(t, order, separator, buf);
	xv_set(pi, PANEL_VALUE, buf, NULL);
}
extern void
set_date_labels(df, order, separator)
	DateField *df;
	Ordering_Type order;
	Separator_Type separator;
{
	Rect *rect;
	int x_gap = 10;

	switch (order) {
                case Order_DMY: 
                        xv_set(df->label_1, PANEL_LABEL_STRING, MGET("Day"), 
				NULL);
                        xv_set(df->label_2, PANEL_LABEL_STRING, MGET("Month"), 				NULL);
                        xv_set(df->label_3, PANEL_LABEL_STRING, MGET("Year"),
				NULL);
                        break;
                case Order_YMD: 
                        xv_set(df->label_1, PANEL_LABEL_STRING, MGET("Year"),
				NULL);
                        xv_set(df->label_2, PANEL_LABEL_STRING, MGET("Month"), 				NULL);
                        xv_set(df->label_3, PANEL_LABEL_STRING, MGET("Day"), 
				NULL);
                        break;
                case Order_MDY: 
                default:
                        xv_set(df->label_1, PANEL_LABEL_STRING, MGET("Month"),
				NULL);         
                        xv_set(df->label_2, PANEL_LABEL_STRING, MGET("Day"), 
				NULL);           
                        xv_set(df->label_3, PANEL_LABEL_STRING, MGET("Year"),
				NULL);          
                        break;
	}
	switch (separator) {
                case Separator_Slash:
                        xv_set(df->separator_1, PANEL_LABEL_STRING, SEPARATOR_SLASH,
                                PANEL_LABEL_BOLD, FALSE, NULL);
                        xv_set(df->separator_2, PANEL_LABEL_STRING, SEPARATOR_SLASH,
                                PANEL_LABEL_BOLD, FALSE, NULL);
                        break;
                case Separator_Dot:
                        xv_set(df->separator_1, PANEL_LABEL_STRING, SEPARATOR_DOT,
                                PANEL_LABEL_BOLD, TRUE, NULL);
                        xv_set(df->separator_2, PANEL_LABEL_STRING, SEPARATOR_DOT,
                                PANEL_LABEL_BOLD, TRUE, NULL);
                        break;
                case Separator_Dash:
                        xv_set(df->separator_1, PANEL_LABEL_STRING, SEPARATOR_DASH,
                                PANEL_LABEL_BOLD, FALSE, NULL);
                        xv_set(df->separator_2, PANEL_LABEL_STRING, SEPARATOR_DASH,
                                PANEL_LABEL_BOLD, FALSE, NULL);
                        break;
                case Separator_Blank:
                default:
                        xv_set(df->separator_1, PANEL_LABEL_STRING, SEPARATOR_BLANK, NULL);
                        xv_set(df->separator_2, PANEL_LABEL_STRING, SEPARATOR_BLANK, NULL);
                        break;
	}
	rect = (Rect *)xv_get(df->label_1, PANEL_ITEM_RECT);
	xv_set(df->separator_1,
			XV_X, xv_get(df->label_1, XV_X) 
			+ rect->r_width + x_gap, NULL);
	rect = (Rect *)xv_get(df->separator_1, PANEL_ITEM_RECT);
	xv_set(df->label_2,  
			XV_X, xv_get(df->separator_1, XV_X) +
			rect->r_width + x_gap, NULL);
	rect = (Rect *)xv_get(df->label_2, PANEL_ITEM_RECT);
	xv_set(df->separator_2,
			XV_X, xv_get(df->label_2, XV_X) +
			rect->r_width + x_gap, NULL);
	rect = (Rect *)xv_get(df->separator_2, PANEL_ITEM_RECT);
	xv_set(df->label_3,
			XV_X, xv_get(df->separator_2, XV_X) +
			rect->r_width + x_gap, NULL);
}
extern void
create_datelabel(panel, x, font, df) 
	Panel panel;
	int  x;
	Xv_Font font;
	DateField *df;
{
	Xv_Font old_font;
	int x_gap = 10, y_gap = 3;

	old_font = (Xv_Font)xv_get(panel, XV_FONT);
	xv_set(panel, XV_FONT, font, NULL);

	df->label_1 = xv_create(panel, PANEL_MESSAGE,
			XV_X, x,
			XV_Y, xv_row(panel, 2),
			NULL);
	df->separator_1 = xv_create(panel, PANEL_MESSAGE,
			XV_Y, xv_row(panel, 2) - y_gap,
			PANEL_LABEL_STRING, SEPARATOR_SLASH,
			NULL);
	df->label_2 = xv_create(panel, PANEL_MESSAGE,
			XV_Y, xv_row(panel, 2),
			NULL);
	df->separator_2 = xv_create(panel, PANEL_MESSAGE,
			XV_Y, xv_row(panel, 2) - y_gap,
			PANEL_LABEL_STRING, SEPARATOR_SLASH,
			NULL);
	df->label_3 = xv_create(panel, PANEL_MESSAGE,
			XV_Y, xv_row(panel, 2),
			NULL);
	xv_set(panel, XV_FONT, old_font, NULL);
}

