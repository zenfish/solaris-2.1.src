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
#include <xview/frame.h>
#include <xview/font.h>
#include <xview/cms.h>
#include <xview/canvas.h>
#include <xview/panel.h>
#include <xview/xv_xrect.h>
#include "appt.h"
#include "util.h"
#include "timeops.h"
#include "graphics.h"
#include "calendar.h"
#include "ds_popup.h"
#include "find.h"
#include "select.h"
#include "props.h"
#include "table.h"
#include "editor.h"
#include "gettext.h"
#include "weekglance.h"
#include "yearglance.h"

static Notify_value
find_done_proc(frame)
	Frame frame;
{
	Calendar *c = (Calendar*)xv_get(frame, WIN_CLIENT_DATA);
	Find *f = (Find*)c->find;

	f->no_months = (int)xv_get(f->months, PANEL_VALUE);
	xv_set(frame, XV_SHOW, FALSE, NULL);
	xv_destroy_safe(frame);
	f->frame = NULL;
        return NOTIFY_DONE;
}
static void
paint_selection(c)
	Calendar *c;
{
	Props  *p = (Props*)c->properties;
	Selection *sel;
	int d, mo;
	Week *w = (Week *)c->view->week_info;
	struct pr_pos xy;

	switch ((Glance)c->view->glance) {
		case monthGlance:
			calendar_select(c, daySelect, (caddr_t)NULL);
			break;
		case dayGlance:
			sel = (Selection *) c->view->current_selection;
        		sel->row = hour(c->view->date) - p->begin_slider_VAL;
			calendar_select(c, hourSelect, (caddr_t)NULL);
			break;
		case weekGlance:
			sel = (Selection*)w->current_selection;
        		sel->col =  (d = dow(c->view->date)) == 0 ? 6 : --d;
			calendar_select(c, weekdaySelect, (caddr_t)NULL);
			break;
		case yearGlance:
			mo = month(c->view->date);
			xy.y = month_row_col[mo-1][ROW];
                	xy.x = month_row_col[mo-1][COL];
			calendar_select(c, monthSelect, (caddr_t)&xy);
			break;
	}
}
static void
get_dayrange(date, keyrange)
        Tick date;
        Keyrange *keyrange;
{
	Props *p = (Props*)calendar->properties;

	keyrange->tick1 = lowerbound(date) + (hrsec*p->begin_slider_VAL);
	keyrange->tick2 = next_nhours(keyrange->tick1, p->end_slider_VAL - 
					p->begin_slider_VAL);
}

/* ARGSUSED */
static Notify_value
f_find_fwd(item, event)
        Panel_item item; Event *event;
{
	Calendar *c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
	Props *p = (Props*)c->properties;
	Find *f = (Find*)c->find;
	int mos, i, j;
	char *astr;
	Range range;
	Abb_Appt   *list = NULL, *a = NULL;
	Keyrange keyrange;
	char buf[WHAT_LEN+1];
	char str_to_match[WHAT_LEN+1], what_str[(WHAT_LEN*4)+4];
	
	buf[0] = NULL;
	mos = (int)xv_get(f->months, PANEL_VALUE);
	astr = (char*)xv_get(f->apptstr, PANEL_VALUE);

	if (astr == NULL || *astr == NULL) {
                xv_set(f->frame, FRAME_LEFT_FOOTER,
			MGET("Specify Appt String to Match."), NULL);
		return NOTIFY_DONE;
	}
	/* convert to lowercase */
	for(i=0; astr[i] != NULL; i++) 
                str_to_match[i] = tolower(astr[i]);
	str_to_match[i] = '\0';

	if (mos <=0 ) mos = 1;
	range.key1 = c->view->date+1;
	range.key2 = nextmonth_exactday(range.key1);
	range.next = NULL;

	for (i = 0; i < mos; i++) {
		table_abbrev_lookup_range(c->view->current_calendar, 
				&range, &list);
		for(a = list; a != NULL;  a = a->next) {
			for(j=0; a->what[j] != NULL; j++) 
                		what_str[j] = tolower(a->what[j]);
			what_str[j] = '\0';
			for (j=0; what_str[j] != NULL; j++) {
				if (str_to_match[0] == what_str[j] && 
					strncmp(str_to_match, &(what_str[j]),
					cm_strlen(str_to_match)) == 0) {
					format_abbrev_appt(a, buf, true, 
						p->default_disp_VAL);
					xv_set(f->frame, FRAME_LEFT_FOOTER, buf, NULL);
					if (c->view->glance == dayGlance)
						get_dayrange(c->view->date, &keyrange);
					else
						get_range(c->view->glance, c->view->date, &keyrange);
					if (in_range(&keyrange, a->appt_id.tick)) {
						calendar_deselect(c);
                                                c->view->olddate = c->view->date;
						c->view->date = a->appt_id.tick;
						paint_selection(c);
					}
					else {
                                                c->view->olddate = c->view->date;
						c->view->date = a->appt_id.tick;
						gr_clear_area(c->xcontext, 0, 0, 
							xv_get(c->canvas, XV_WIDTH),
							xv_get(c->canvas, XV_HEIGHT));
						if (c->view->glance == dayGlance)
							paint_selection(c);
						paint_canvas(c);
					}
					destroy_abbrev_appt(list);
					return NOTIFY_DONE;
				}
			}
		}
		range.key1 = range.key2+1; 
        	range.key2 = nextmonth_exactday(range.key1);    
	}
	xv_set(f->frame, FRAME_LEFT_FOOTER, MGET("Appointment Not Found."),
			NULL);
	destroy_abbrev_appt(list);
	return NOTIFY_DONE;
	
}
/* ARGSUSED */
static Notify_value
f_find_back(item, event)
        Panel_item item; Event *event;
{
	Calendar *c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
	Find *f = (Find*)c->find;
	Props *p = (Props*)c->properties;
	int mos, i, j;
	char *astr;
	Range range;
	Abb_Appt   *save_a = NULL, *list = NULL, *a = NULL;
	Boolean found = false;
	Keyrange keyrange;
	char buf[WHAT_LEN+1];
	char str_to_match[WHAT_LEN+1], what_str[(WHAT_LEN*4)+4];
	
	buf[0] = NULL;
	mos = (int)xv_get(f->months, PANEL_VALUE);
	astr = (char*)xv_get(f->apptstr, PANEL_VALUE);

	if (astr == NULL || *astr == NULL) {
                xv_set(f->frame, FRAME_LEFT_FOOTER,
			MGET("Specify Appt String to Match."), NULL);
		return NOTIFY_DONE;
	}
	/* convert to lowercase */
	for(i=0; astr[i] != NULL; i++) 
                str_to_match[i] = tolower(astr[i]);
	str_to_match[i] = '\0';

	if (mos <=0 ) mos = 1;
	range.key1 = prevmonth_exactday(c->view->date);
	range.key2 = c->view->date-1;
	range.next = NULL;
	for (i = 0; i < mos; i++) {
		table_abbrev_lookup_range(c->view->current_calendar, 
				&range, &list);
		for(a = list; a != NULL;  a = a->next) {
			for(j=0; a->what[j] != NULL; j++) 
                		what_str[j] = tolower(a->what[j]);
			what_str[j] = '\0';
			for (j=0; what_str[j] != NULL; j++) {
				if (str_to_match[0] == what_str[j] && 
					strncmp(str_to_match, &(what_str[j]),
						 cm_strlen(str_to_match)) == 0) {
					save_a = a;
					found = true;
				}
			}
		}
		if (found) {
			format_abbrev_appt(save_a, buf, true, 
					p->default_disp_VAL);
			xv_set(f->frame, FRAME_LEFT_FOOTER, buf, NULL);
			if (c->view->glance == dayGlance)
				get_dayrange(c->view->date, &keyrange);
			else
				get_range(c->view->glance, c->view->date, &keyrange);
			if (in_range(&keyrange, save_a->appt_id.tick)) {
				calendar_deselect(c);
                                c->view->olddate = c->view->date;
				c->view->date = save_a->appt_id.tick;
				paint_selection(c);
			}
			else {
                                c->view->olddate = c->view->date;
				c->view->date = save_a->appt_id.tick;
				gr_clear_area(c->xcontext, 0, 0, 
					xv_get(c->canvas, XV_WIDTH),
					xv_get(c->canvas, XV_HEIGHT));
				if (c->view->glance == dayGlance)
					paint_selection(c);
				paint_canvas(c);
			}
			destroy_abbrev_appt(list);
			return NOTIFY_DONE;
		}
		range.key2 = range.key1-1; 
        	range.key1 = prevmonth_exactday(range.key1);    
	}
	xv_set(f->frame, FRAME_LEFT_FOOTER, MGET("Appointment Not Found."),
			NULL);
	destroy_abbrev_appt(list);
	return NOTIFY_DONE;

}
static Panel_setting
f_text_notify_proc(item, event)

        Panel_item      item;
        Event           *event;

{
	Calendar *c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);

        /* * If field is empty advance to next field.  Else do find
		forward */
        if (*((char *)xv_get(item, PANEL_VALUE)) == '\0')
                return(panel_text_notify(item, event));
        else
		f_find_fwd(((Find*)c->find)->ff_button, (Event*)NULL);

        return (PANEL_NONE);
}
extern caddr_t
make_find(c)
	Calendar *c;
{
	Find *f;
	int wd, gap = 5;
	char *t;
        Font_string_dims dims;
        struct pr_size size1, size2;
	Xv_Font pf;

	if (c->find == NULL) {
		c->find = (caddr_t)ckalloc(sizeof(Find));
		f = (Find*)c->find;
		f->no_months = 6;
	}
	else
		f = (Find*)c->find;

	pf = xv_get(c->frame, XV_FONT);
	f->frame = xv_create(c->frame, FRAME_CMD,
#ifdef OW_I18N
		WIN_USE_IM, TRUE,
#endif
		FRAME_INHERIT_COLORS, TRUE,
                FRAME_SHOW_LABEL, TRUE,
                FRAME_CMD_PUSHPIN_IN, TRUE,
                FRAME_SHOW_FOOTER, TRUE,
                FRAME_DONE_PROC, find_done_proc,
		WIN_CMS,     (Cms)xv_get(c->frame, WIN_CMS),
                WIN_CLIENT_DATA, c,
		XV_LABEL,  MGET("CM Find") ,
		XV_WIDTH,  200, 
		XV_HEIGHT, 70,
		XV_HELP_DATA, "cm:FindHelp",
                0);
	f->panel = xv_get(f->frame, FRAME_CMD_PANEL);

	xv_set(f->panel, 
                XV_X, 0,
                XV_Y, 1,
                PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:FindHelp",
                0);

	t =  MGET("Match Appt:") ;
        (void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
        size1.x = dims.width;
        size1.y = dims.height;

	t =  MGET("Months:") ;
        (void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
        size2.x = dims.width;
        size2.y = dims.height;

	wd = max(size1.x, size2.x) + c->view->outside_margin;

	f->apptstr = xv_create(f->panel, PANEL_TEXT,
                PANEL_LABEL_STRING,  LGET("Match Appt:") ,
                PANEL_VALUE_DISPLAY_LENGTH, 15,
                PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
                PANEL_NOTIFY_PROC, f_text_notify_proc,
		PANEL_CLIENT_DATA, c,
		XV_Y, xv_row(f->panel, 0),
		PANEL_VALUE_X, wd + gap,
                XV_HELP_DATA, "cm:FindAppt",
                0);
	f->months = xv_create(f->panel, PANEL_NUMERIC_TEXT,
                PANEL_LABEL_STRING,  LGET("Months:") ,
                PANEL_VALUE_DISPLAY_LENGTH, 6,
		PANEL_VALUE, f->no_months,
		XV_Y, xv_row(f->panel, 1),
		PANEL_VALUE_X, wd + gap,
                XV_HELP_DATA, "cm:FindMonths",
                0);
	f->ff_button = xv_create(f->panel, PANEL_BUTTON,
                PANEL_LABEL_STRING,  LGET("Find Forward") ,
                PANEL_LABEL_BOLD, TRUE,
                PANEL_NOTIFY_PROC, f_find_fwd,
		XV_X, 15,
		XV_Y, xv_row(f->panel, 2),
                PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:FindFwd",
                0);
	xv_create(f->panel, PANEL_BUTTON,
                PANEL_LABEL_STRING,  LGET("Find Backward") ,
                PANEL_LABEL_BOLD, TRUE,
                PANEL_NOTIFY_PROC, f_find_back,
		XV_Y, xv_row(f->panel, 2),
		XV_X, xv_get(f->ff_button, XV_X) +
			 xv_get(f->ff_button, XV_WIDTH) + 10,
                PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:FindBack",
                0);

	ds_position_popup(c->frame, f->frame, DS_POPUP_LOR);

	window_fit(f->panel);
	window_fit(f->frame);

	xv_set(f->panel, PANEL_DEFAULT_ITEM, f->apptstr, NULL);

	return (caddr_t)f;
}
