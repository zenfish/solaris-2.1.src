#ifndef lint
static  char sccsid[] = "@(#)browser.c 2.129 92/09/21 Copyr 1991 Sun Microsystems, Inc.";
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
#include <ctype.h>
#include <rpc/rpc.h>
#include <netdb.h>
#include "appt.h"
#include <sys/param.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/file.h>
#ifdef SVR4
#include <sys/utsname.h> /* SYS_NMLN */
#include <sys/systeminfo.h>
#endif "SVR4"
#include <xview/xview.h>
#include <xview/xv_xrect.h>
#include <xview/cms.h>
#include <xview/frame.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/textsw.h>
#include <xview/scrollbar.h>
#include <ds_listbx.h>
#include "util.h"
#include "timeops.h"
#include "props.h"
#include "token.h"
#include "graphics.h"
#include "browser.h"
#include "agent.h"
#include "editor.h"
#include "mbeditor.h"
#include "ds_popup.h"
#include "select.h"
#include "calendar.h"
#include "table.h"
#include "todo.h"
#include "alist.h"
#include "mail.h"
#include "datefield.h"
#include "gettext.h"
#ifdef SVR4
extern int sprintf(char *, const char *, ...);
#else
extern char *sprintf();		/* LINT */
#endif "SVR4"

extern int	debug;
extern Calendar *calendar;

#define BOX_ROWS 7
#define NO_TZ -1
#define DATESIZ 40
#define NUM_MITEMS_PERCOL 30

static unsigned short mb_server_image[] = {
#include "mbrowse.icon"
};
static unsigned short mb_mask_image[] = {
#include "mbrowse.mask.icon"
};
static unsigned short busy_icon_image[] = {
#include "check.icon"
};
extern Boolean
browser_showing(b)
        Browser *b;
{
        if (b != NULL && b->frame != NULL && xv_get(b->frame, XV_SHOW))
                return true;
        return false;
}

/* ARGSUSED */
extern void
deregister_names(table, name, row)
        Panel_item table; 
        char *name; 
        int row; 
{ 
	Calendar *c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);

	/* cannot deregister if current calendar is name */
	if (strcmp(c->view->current_calendar, name) == 0) 
		return;

	/* clear client data; cuz could change from the time we deregister
		to the next time we register  */
	free((char*)xv_get(table, PANEL_LIST_CLIENT_DATA, row));
	xv_set(table, PANEL_LIST_CLIENT_DATA, row, 0, NULL); 
	(void)request_deregistration(name);
}

static void
mb_destroy_editor(e)
	Mbeditor *e;
{
	if (e != NULL) {
		mbe_list_flush(e->apptbox);
        	list_cd_flush(e->calbox);
		free(e->scopeval);
		free(e->datefield);
		xv_destroy(e->frame);
		free(e);
	}
}
static void
mb_destroy_browser(b)
	Browser *b;
{
	if (b != NULL) {
		list_items_selected(b->box, deregister_names);
		free(b->xcontext->gcvals);
		free(b->xcontext);
		free(b->multi_array);
		free(b);
	}
}

static Notify_value
mb_destroy_proc(client, status)
        Notify_client   client;
        Destroy_status  status;
{
	Calendar *c;
	Browser *b;

	if (status == DESTROY_CLEANUP) {
		c = (Calendar*)xv_get((Frame)client, WIN_CLIENT_DATA);
		b = (Browser*)c->browser;
		mb_destroy_editor((Mbeditor*)b->editor);
		mb_destroy_browser(b);
		c->browser = NULL;
		return(notify_next_destroy_func(client, status));
	}
	return NOTIFY_DONE;
}
static void
mb_resize_proc(canvas, width, height)
        Canvas canvas;
        int width, height;
{
        Calendar *c = (Calendar *)xv_get(canvas, WIN_CLIENT_DATA);
        Browser *b = (Browser *)c->browser;

        /*      This is gross.  Do this to get around the fact
                the resize proc is called before window_main_loop
                when everything is set up correctly.    */

        if (b == NULL || (XContext*)b->xcontext == NULL)
		 return;
        gr_clear_area((XContext*)b->xcontext, 0, 0, width, height);

}
extern void
initialize_array(array, num_segs)
	char *array;
	int num_segs;
{
	register int i;

	for (i = 0; i < num_segs; i++)
                array[i] = 0;
}
extern void
mb_clearchart(b)
	Browser *b;
{
	XContext *xc = b->xcontext;

	gr_clear_area(xc, 0, 0, b->canvas_w, b->canvas_h);
}
static void 
mb_display_footermess(b)
	Browser *b;
{
	int num_cals;
	char buf[32];

	num_cals = list_num_selected(b->box);
	if (num_cals == 1)
		sprintf(buf,  MGET("%d Calendar Displayed") , num_cals);
	else
		sprintf(buf,  MGET("%d Calendars Displayed") , num_cals);
	xv_set(b->frame, FRAME_LEFT_FOOTER, buf, NULL);
}
/* ARGSUSED */
static void
mb_repaint_proc(canvas, paintw, dpy, xwin, area)
        Canvas canvas;
        Xv_Window paintw;
        Display *dpy;
        Window xwin;
        Xv_xrectlist *area;
{
        Calendar *c;
        Browser *b;
	/* Stuff to compress exposures */
        XRectangle *xr  = area->rect_array;
        XEvent ev;
        XRectangle clip;
        int i;
	XContext *xc;
        int minx        = xr->x;
        int miny        = xr->y;
        int maxx        = minx + xr->width;
        int maxy        = miny + xr->height;

        if ((c = (Calendar *) xv_get(canvas, WIN_CLIENT_DATA))==NULL)
                return;
	b = (Browser*)c->browser;
	if ((xc = b->xcontext)==NULL)
		return;
	/* look through this expose event building the bbox */
        for (i = 1, xr++; i < area->count; i++, xr++) {
                if (xr->x < minx)
                        minx = xr->x;
                if (xr->y < miny)
                        miny = xr->y;
                if ((int) (xr->x + xr->width) > maxx)
                        maxx = xr->x + xr->width;
                if ((int) (xr->y + xr->height) > maxy)
                        maxy = xr->y + xr->height;
        }
	/* look through pending expose events building the bbox */

        while (XEventsQueued(dpy, QueuedAfterFlush) &&
            (XPeekEvent(dpy, &ev), (ev.xexpose.type == Expose && ev.xexpose.window == xc->xid))) {
                XNextEvent(dpy, &ev);
                if (ev.xexpose.x < minx)
                        minx = ev.xexpose.x;
                if (ev.xexpose.y < miny)
                        miny = ev.xexpose.y;
                if ((int) (ev.xexpose.x + ev.xexpose.width) > maxx)
                        maxx = ev.xexpose.x + ev.xexpose.width;
                if ((int) (ev.xexpose.y + ev.xexpose.height) > maxy)
                        maxy = ev.xexpose.y + ev.xexpose.height;
        }
 
        /* confine drawing to the extent of the damage */
        clip.x = minx;
        clip.y = miny;
        clip.width = maxx - minx;
        clip.height = maxy - miny;
 
	gr_set_clip_rectangles(xc, 0, 0, &clip, 1, Unsorted);
 
	mb_clearchart(b);
	mb_paint_canvas(b);

	gr_clear_clip_rectangles(xc);
        XSync(dpy, 0);
}

static void 
new_cdata(cd) 
        Cdata **cd; 
{ 
        *cd = (Cdata*)ckalloc(sizeof(Cdata)); 
        (*cd)->tz_data = NO_TZ;
        (*cd)->data_version = 0;
} 

static void
mb_tz_data(table, entry_text, row)
        Panel_item table;
        char *entry_text;
        int row;
{
	char *host=NULL;	
	Cdata *cd;

        cd = (Cdata*)xv_get(table, PANEL_LIST_CLIENT_DATA, row);
	/* Does it have the time zone? */
	if (cd == NULL || cd->tz_data == NO_TZ) {
		if (cd == NULL)
			new_cdata(&cd);
		host = (char*)str_to_host(entry_text);
		cd->tz_data = (int)table_gmtoff(host);
		free(host);
		xv_set(table, PANEL_LIST_CLIENT_DATA, row, cd, NULL);
        }
}


extern void
mb_update_segs(b, tick, dur, start_index, end_index)
	Browser *b;
	Tick tick, dur;
	int *start_index, *end_index;
{
	int	i, start, start_hour, duration, nday;
	Props *p;
	Boolean addto = false;

	p = (Props*)calendar->properties;

	start_hour = hour(tick);
        
	if (start_hour >= p->end_slider_VAL) {
		*start_index = -1;
		*end_index = -1;
		return;
	}

	if (start_hour < p->begin_slider_VAL) {
		start = 0;
		duration = dur - ((double)(p->begin_slider_VAL - 
                 ((double)start_hour + (double)minute(tick)/(double)60)) 
			* (double)hrsec);
	} else{
		start = ((double)(start_hour - p->begin_slider_VAL) * 
			(double)60 + (double)minute(tick));
		duration = dur;
	}

	if (duration <= 0) {
		*start_index = -1;
		*end_index = -1;
		return;
	}
	
	nday = (nday=dow(tick))==0? 6: nday-1;
	*start_index = start / MINS_IN_SEG + (nday * (b->segs_in_array/7));
	*end_index = (duration / 60 / MINS_IN_SEG) + *start_index;
	if (*end_index > ((nday + 1) * (b->segs_in_array / 7))) 
		*end_index = (nday + 1) * (b->segs_in_array / 7);

	addto = xv_get(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE);
	for (i = *start_index; i < *end_index; i++) 
		if (addto) 
			b->multi_array[i]++;
		else if (b->multi_array[i] > 0)
			b->multi_array[i]--;
}
static void
mb_display_busyicon(table, entry_text, row)
        Panel_item table;
        char *entry_text;
        int row;
{
	Abb_Appt        *list=NULL, *a;
        Calendar      *c;
        Browser      *b;
        Range   range;
	Boolean has_appt = false;
	Cdata *cd;

        c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);
        b = (Browser*)c->browser;

        /* must get day range for overlapping appts. */
	cd = (Cdata*)xv_get(b->box, PANEL_LIST_CLIENT_DATA, row);
	if (cd == NULL) new_cdata(&cd);
	if (cd->tz_data == b->curr_tz || cd->tz_data == NO_TZ) {
        	range.key1 = b->begin_day_tick-1;
        	range.key2 = b->end_hr_tick;
	}
	else {
		range.key1 = b->begin_day_tick - (b->curr_tz - cd->tz_data)-1;
		range.key2 = b->end_hr_tick - (b->curr_tz - cd->tz_data);
	}
        range.next = NULL;
        (void)table_abbrev_lookup_range(entry_text, &range, &list);
        for (a = list; a != NULL; a = a->next) {
		if (a->appt_id.tick+1 <= b->end_hr_tick &&
			(a->appt_id.tick+a->duration-1) >= 
				b->begin_hr_tick) {
			if (!xv_get(b->box, PANEL_LIST_GLYPH, row)) 
				xv_set(b->box, PANEL_LIST_GLYPH, row, 
					b->busy_icon, NULL);
				has_appt = true;
				break;
		}
        }
        destroy_abbrev_appt(list);
	if (!has_appt && xv_get(b->box, PANEL_LIST_GLYPH, row)) 
		xv_set(b->box, PANEL_LIST_GLYPH, row, NULL, NULL);
}
extern void
mb_update_array(table, entry_text, row)
	Panel_item table; 
	char *entry_text; 
	int row;
{
	Abb_Appt	*list=NULL, *a;
	Browser	*b;
	Calendar	*c;
	Range	range;
	int start_ind, end_ind;
	Cdata *cd;

	c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);
	b = (Browser*)c->browser;

	cd = (Cdata*)xv_get(b->box, PANEL_LIST_CLIENT_DATA, row);
	if (cd == NULL) new_cdata(&cd);
	if (cd->tz_data == b->curr_tz || cd->tz_data == NO_TZ) {
		range.key1 = b->begin_week_tick-1;
		range.key2 = next_ndays(b->begin_week_tick, 7);
	}
	else {
		range.key1 = b->begin_week_tick - (b->curr_tz - cd->tz_data)-1;
		range.key2 = next_ndays(b->begin_week_tick, 7) - 
					(b->curr_tz - cd->tz_data);
	}
	range.next = NULL;  
	table_abbrev_lookup_range(entry_text, &range, &list);	

	for(a= list; a != NULL;  a = a->next) 
		mb_update_segs(b, a->appt_id.tick, a->duration, &start_ind, 
				&end_ind);

	destroy_abbrev_appt(list);
}
extern void
mb_update_busyicon(table, entry_text, row)
        Panel_item table;
        char *entry_text;
        int row;
{
	Calendar        *c;
	Browser *b;
	Boolean selected = false;

	selected = xv_get(table, PANEL_LIST_SELECTED, row);

	c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);
	b = (Browser*)c->browser;

	/* remove glyph */
	if (selected)  
		mb_display_busyicon(table, entry_text, row);
	else 
		if (xv_get(b->box, PANEL_LIST_GLYPH, row)) 
			xv_set(b->box, PANEL_LIST_GLYPH, row, NULL, NULL);
}

static Notify_value
mb_main_frame_event_proc(client, event, arg, when)
        Notify_client     client;
        Event             *event;
        Notify_arg        arg;
        Notify_event_type when;
{
        int wid;
        Calendar      *c;
        Browser      *b;

	c = (Calendar*)xv_get(client, WIN_CLIENT_DATA);
	b = (Browser*)c->browser;

        if (event_action(event) == WIN_RESIZE) {
                wid = (int)xv_get(b->panel, XV_WIDTH) -
                       ((int)xv_get(b->box, XV_X) * 2) - 18;
                if (wid <= 0) wid = 1;
                xv_set(b->box, PANEL_LIST_WIDTH, wid, NULL);
                xv_set(b->box, PANEL_LIST_DISPLAY_ROWS, BOX_ROWS,
			 NULL);
        }
        return (notify_next_event_func(client, (Notify_event)event, 
		arg, when));
}
static void
reset_ticks(b, p)
	Browser *b;
	Props *p;
{
	int day_of_week;

	day_of_week = (((day_of_week = dow(b->date)) == 0) ? 6 : --day_of_week);                                
        b->begin_week_tick = lowerbound(b->date - (day_of_week*daysec))+1;
	b->begin_day_tick = next_ndays(b->begin_week_tick, b->col_sel)-1;
	b->end_day_tick = next_nhours(b->begin_day_tick, 
				p->end_slider_VAL);
	b->date = b->begin_hr_tick = next_nhours(b->begin_day_tick,
				p->begin_slider_VAL+b->row_sel+1);
	b->end_hr_tick = next_nhours(b->begin_hr_tick, 1);
}
static void
reset_mbe_time(c)
	Calendar *c;
{
	Browser *b = (Browser*)c->browser;
	Mbeditor *e = (Mbeditor*)b->editor;
	Props *p = (Props*)c->properties;
	int am = 1, hr;
	char start_time[8], end_time[8];
	
	hr = hour(b->begin_hr_tick);
	start_time[0] = '\0';
	if (p->default_disp_VAL == hour12) {
		if (!xv_get(e->ampm, XV_SHOW))
			mb_hide_ampm(c);
		am = adjust_hour(&hr);
		(void)sprintf(start_time, "%d:00", hr);
		xv_set(e->ampm, PANEL_VALUE, am ? 0 : 1, NULL);
	}
	else {
		if (xv_get(e->ampm, XV_SHOW))
			mb_hide_ampm(c);
		(void)sprintf(start_time, "%02d00", hr);
	}

	xv_set(e->time, PANEL_VALUE, start_time, NULL);

	am = true;
	hr = hour(b->end_hr_tick);
	end_time[0] = '\0';
	if (p->default_disp_VAL == hour12) {
		am = adjust_hour(&hr);
		(void)sprintf(end_time, "%d:00", hr);
		xv_set(e->minhr, PANEL_VALUE, am ? 0 : 1, 0);
	}
	else
		(void)sprintf(end_time, "%02d00", hr);

	xv_set(e->duration, PANEL_VALUE, end_time, NULL);

	set_date_on_panel(b->date, e->date, p->ordering_VAL, 
				p->separator_VAL);
	set_date_labels(e->datefield, p->ordering_VAL, p->separator_VAL);
}
extern void
reset_scrolling_lists(c)
	Calendar *c;
{
	Browser *b = (Browser*)c->browser;
	Mbeditor *e = (Mbeditor*)b->editor;

	if (e != NULL) {
		mbe_list_flush(e->apptbox);
        	list_items_selected(b->box, mb_add_times);
		mbe_fillup_calbox(c);
	}
}
static Notify_value
mb_canvas_notify(client, event, arg, when)
        Notify_client     client;
        Event             *event;
        Notify_arg        arg;
        Notify_event_type when;
{
        Calendar *c = (Calendar*)xv_get(client, WIN_CLIENT_DATA);
        Browser *b = (Browser*)c->browser;
	Mbeditor	*e;
	Props	*p = (Props*)c->properties;
        int x, y;
	struct pr_pos xy;
	static Event last_event;

	if (b == NULL) 
        	return (notify_next_event_func(client, 
			(Notify_event)event, arg, when));
	e = (Mbeditor*)b->editor;
	x = event_x(event);
	y = event_y(event);
        if (event_id (event) == MS_LEFT && event_is_down(event)) 
	{
		if (x > b->chart_x && y > b->chart_y && 
			x < (b->chart_x + b->chart_width) 
			&& y < (b->chart_y + b->chart_height)) 
		{
			browser_deselect(b);
			b->col_sel = (x - b->chart_x) / b->boxw;
			b->row_sel = (y - b->chart_y) / b->boxh;
			xy.x = b->col_sel;
			xy.y = b->row_sel;
			browser_select(b, &xy);

			if (ds_is_double_click(&last_event, event)) { 
				if (e == NULL) {
					make_mbeditor(c);
					new_mbeditor(b->schedbutton, NULL);
				}
				else xv_set(e->frame, XV_SHOW, true, NULL); 
			}
			else { 
				reset_ticks(b, p);
				list_items_selected(b->box, mb_display_busyicon);
				if (e != NULL) {
					mb_set_defaults(e);
					reset_mbe_time(c);
					reset_scrolling_lists(c);
				}
				backup_values(b);
                	}
		}
	}
	last_event = *event;
 
        return (notify_next_event_func(client, (Notify_event)event, arg, when));
}

/* ARGSUSED */
static Boolean
register_names(table, name, row)
	Panel_item table;
	char *name;
	int row;
{
	Register_Status status;
	Browser *b;
	Calendar *c;
	char    buf[MAXPATHLEN];
	char *host;
	Cdata *cd;

	if (name != NULL && name[0] != '\0') {
		host = str_to_host(name);
		status = request_registration(name);
		if (status != register_succeeded) {
			(void) sprintf(buf,  EGET("Unable to access %s  ...") , name);
			c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);
			b = (Browser*)c->browser;
			(void) xv_set(b->frame, FRAME_LEFT_FOOTER, buf, 0);
			xv_set(table, PANEL_LIST_SELECT, row, FALSE, NULL);
			return false;
                }
		cd = (Cdata*)xv_get(table, PANEL_LIST_CLIENT_DATA, row);
		if (cd == NULL) new_cdata(&cd);
		cd->data_version = table_version(host);
		free(host);
		xv_set(table, PANEL_LIST_CLIENT_DATA, row, cd, NULL);
		mb_tz_data(table, name, row);
	}
	return true;
}
extern void
mb_reset_calbox(c)
	Calendar *c;
{
	Mbeditor *e;
	Browser *b;
	int i;
	char *string;

	b = (Browser*)c->browser;
	e = (Mbeditor*)b->editor;

	if (!mbe_showing(e)) return;

	/* only do this if nothing selected in appt. box */
	if (xv_get(e->apptbox, PANEL_LIST_FIRST_SELECTED) == -1) 
		mbe_fillup_calbox(c);
}
/* ARGSUSED */
static Notify_value 
mb_box_notify(pi, string, cd, op, event, row)
	Panel_item pi; 
	char *string;       /* string of row being operated on */
    	Xv_opaque cd;  /* Client data of row */
    	Panel_list_op op;   /* operation */
    	Event *event;
    	int row;		
{
	Browser      *b;
	Calendar      *c;
	Boolean addto = false;

	c = (Calendar*)xv_get(pi, PANEL_CLIENT_DATA);
	b = (Browser*)c->browser;

	if (string != NULL && string[0] != '\0') {
		xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
		if (op == PANEL_LIST_OP_SELECT) {
			if (!register_names(pi, string, row)) {
				mb_reset_calbox(c);
				xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
				xv_set(b->name, PANEL_VALUE, string, NULL);
				return NOTIFY_DONE;
			}
		}
		else if (op == PANEL_LIST_OP_DESELECT) 
			deregister_names(pi, string, row);
	}
	else 
		return NOTIFY_DONE;

	/* add or delete from browser array ? */
	addto = (Boolean)xv_get(pi, PANEL_LIST_SELECTED, row);
	xv_set(pi, XV_KEY_DATA, KEY_ADD_OR_DELETE, addto, NULL);
		
	mb_update_array(pi, string, row);
	mb_update_busyicon(pi, string, row);
	mb_paint_canvas(b);
	mb_reset_calbox(c);
	xv_set(b->name, PANEL_VALUE, string, NULL);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	return NOTIFY_DONE;

}

extern void
mb_init_menu(c)
	Calendar *c;
{

	char    *tmp, *name, *namelist;
        Menu            menu;
        Menu_item       mi, menu_item;
        void change_it();
	Props *p = (Props*)calendar->properties;

	tmp = cm_get_property(property_names[CP_DAYCALLIST]);
	namelist =  (char*)ckalloc(cm_strlen(tmp)+1);
	strcpy(namelist, tmp);
	menu = xv_get(c->items->button4, PANEL_ITEM_MENU);
	if (namelist != NULL && *namelist != NULL)
	{
		name = (char *)strtok(namelist, " ");
		while(name!= NULL) {
			if (strcmp(name, p->defcal_VAL) == 0) {
				name = (char *) strtok((char *)NULL, " ");
				continue;
			}
			menu_item = menu_create_item( MENU_STRING,
				cm_strdup(name),
				MENU_ACTION_PROC, change_it, 
				MENU_RELEASE,
				XV_HELP_DATA, "cm:BrowseCalendar",
				NULL);
			(void) menu_set(menu, MENU_APPEND_ITEM, menu_item, 0);
			name = (char *) strtok((char *)NULL, " ");
		}
	}
	free(namelist);
	xv_set(menu, MENU_NCOLS, 
		((int)xv_get(menu, MENU_NITEMS) / NUM_MITEMS_PERCOL)+1, NULL);
}

extern void
init_browser(c)
	Calendar *c;
{
	char	*tmp, *name, *namelist;
	Browser *b = (Browser*)c->browser;
	Props  *p = (Props*)c->properties;
	int position, hr, day_of_week;
	Abb_Appt *list = NULL, *a = NULL;
	Range   range;

	tmp = cm_get_property(property_names[CP_DAYCALLIST]);
	namelist =  (char*)ckalloc(cm_strlen(tmp)+1);
	strcpy(namelist, tmp);
	if (namelist != NULL && *namelist != NULL ) {
                name = (char *) strtok(namelist, " ");
                while(name != NULL) {
                        /* user name added when menu created */
                        position = xv_get(b->box, PANEL_LIST_NROWS);
                        list_add_entry(b->box, name, (Pixrect*)NULL, 
					NULL, position, FALSE);
                        name = (char *) strtok((char *)NULL, " ");
                }
        }
	free(namelist);
	/* I do this the first time to ensure an hour selected with appt */
	b->row_sel = ((Selection*)b->current_selection)->row = 
			hour(b->date) - p->begin_slider_VAL;;
	b->col_sel = ((Selection*)b->current_selection)->col = day_of_week = 
		(((day_of_week = dow(b->date)) == 0) ? 6 : --day_of_week);
	range.key1 = lowerbound(b->date - (day_of_week * daysec))+1;
	range.key2 = next_ndays(range.key1, 7);
	range.next = NULL;
	table_abbrev_lookup_range(p->defcal_VAL, &range, &list);
	for(a = list; a != NULL;  a = a->next) {
		hr = hour(a->appt_id.tick);
		if (hr >= p->end_slider_VAL || hr < p->begin_slider_VAL)
			continue;
		b->row_sel = ((Selection*)b->current_selection)->row =
                        hr - p->begin_slider_VAL;
		day_of_week = (((day_of_week = dow(a->appt_id.tick)) == 0) ? 6 :
				 --day_of_week);
		b->col_sel = ((Selection*)b->current_selection)->col = day_of_week;
        	((Selection*)b->current_selection)->nunits = 1;
		b->date = a->appt_id.tick;
		break;
	}

	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	reset_ticks(b, p);
	backup_values(b);
	mb_update_array(b->box, p->defcal_VAL, 0);
	mb_update_busyicon(b->box, p->defcal_VAL, 0);
	mb_clearchart(b);
	mb_paint_canvas(b);
	/* set date to selected row/col */
	if (a != NULL)
		b->date = a->appt_id.tick;
	destroy_abbrev_appt(list);
	if (strcmp(c->view->current_calendar, p->defcal_VAL) != 0) 
		register_names(b->box, p->defcal_VAL, 0); 
}

extern void
mb_write_names(c)
	Calendar *c;
{
        int     bufsiz = BUFSIZ;
        int     bufused = 0, i = 0, j = 0;
        char    *buf = (char *) ckalloc(bufsiz);
	Browser *b = (Browser*)c->browser;
	Props 	*p = (Props*)c->properties; 
	Menu bmenu;
	Menu_item mi;
	char    *name;

	bmenu = (Menu)xv_get(c->items->button4, PANEL_ITEM_MENU);
	if (browser_showing(b)) {
		for (i = xv_get(b->box, PANEL_LIST_NROWS); j < i; j++) {
			name = (char*)list_get_entry(b->box, j);
			if (strcmp(p->defcal_VAL, name) == 0)
				continue;
			/* see if we have enough space to add it.  If not
			then realloc the buffer bigger */
			if ((bufused + cm_strlen(name) + 3) > bufsiz)
				buf = (char*)realloc(buf, 
						(unsigned)(bufsiz += BUFSIZ));
			(void) cm_strcat(buf, name);
			(void) cm_strcat(buf, " ");
			bufused += cm_strlen(name) + 1;
		}
	}
	else {
		for (i = xv_get(bmenu, MENU_NITEMS)+1, j = 2; j < i; j++) {
			mi = xv_get(bmenu, MENU_NTH_ITEM, j);
			if (mi != NULL)
				name = (char*)xv_get(mi, MENU_STRING);
			if (strcmp(p->defcal_VAL, name) == 0)
				continue;
			/* see if we have enough space to add it.  If not
			then realloc the buffer bigger */
			if ((bufused + cm_strlen(name) + 3) > bufsiz)
				buf = (char*)realloc(buf, 
						(unsigned)(bufsiz += BUFSIZ));
			(void) cm_strcat(buf, name);
			(void) cm_strcat(buf, " ");
			bufused += cm_strlen(name) + 1;
		}
	}
	buf[cm_strlen(buf)-1] = '\0';
	cal_update_props();
	cal_set_property(property_names[CP_DAYCALLIST], buf); 
	cal_set_properties();
	free(buf);
	xv_set(bmenu, MENU_NCOLS, (i/NUM_MITEMS_PERCOL)+1, NULL);
}

/* ARGSUSED */
static Notify_value
mb_add_pi(item, event)
	Panel_item item;
	Event *event;
{
	char		*name=NULL;
	char		*target=NULL;
	char		*val=NULL;
	Browser		*b=NULL;
	Calendar	*c=NULL;
	Menu		menu;
	Menu_item	menu_item;

	void change_it();
	
	c = (Calendar *) xv_get(item, PANEL_CLIENT_DATA);
	b = (Browser *) c->browser;

	val = (char *) xv_get(b->name, PANEL_VALUE);
	if (val != NULL && *val != '\0') {
		target = str_to_host(val);
		if (target==NULL) {
			target = (char *) ckalloc (MAXHOSTNAMELEN);
#ifdef SVR4
			(void) sysinfo(SI_HOSTNAME, target, MAXHOSTNAMELEN);
#else
			(void) gethostname(target, MAXHOSTNAMELEN);
#endif "SVR4"
			name = ckalloc(cm_strlen(val) + cm_strlen(target) + 5);
			cm_strcat(name, val);
			cm_strcat(name, "@");
			cm_strcat(name, target);
		}
		else {
			name = cm_strdup(val);
		}

                /* if not duplicate */
		if (list_add_entry(b->box, name, (Pixrect*)NULL, 
				NULL, 1, FALSE)) {
			menu = xv_get(c->items->button4, PANEL_ITEM_MENU);
			menu_item = menu_create_item( MENU_STRING, 
				cm_strdup(name), MENU_ACTION_PROC, change_it,
				MENU_RELEASE,
				XV_HELP_DATA, "cm:BrowseCalendar",
			0);
			(void) menu_set(menu, MENU_APPEND_ITEM, menu_item, 0);
			mb_write_names(c);
                }

		if (cm_strlen(target))
			free(target);
		if (cm_strlen(name))
			free(name);
	}

	return(NOTIFY_DONE);
}

static int
self(s)
	char *s;
{
	Props *p = (Props*)calendar->properties;

	return(strcmp(s, p->defcal_VAL)==0);
}
	
static Notify_value
mb_delete_cal_proc(table, entry_text, row)
	Panel_item table; char *entry_text; int row;
{
	Browser *b;
	Calendar *c;
	Menu menu;
	Menu_item menu_item;

	if (table==NULL) 
		return NOTIFY_DONE;

	c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);
	b = (Browser *) c->browser;
	if (!self(entry_text)) {
		menu = xv_get(c->items->button4, PANEL_ITEM_MENU);
		menu_item = menu_find(menu, MENU_STRING, entry_text, 0);
		if (menu_item != NULL)
			(void) menu_set(menu, MENU_REMOVE_ITEM, menu_item, 0);
		free((char*)xv_get(b->box, PANEL_LIST_CLIENT_DATA, row));
		xv_set(b->box, PANEL_LIST_DELETE, row, 
			PANEL_LIST_CLIENT_DATA, row, 0, NULL);
	}
	else {
		notice_prompt(b->frame, (Event *)NULL,
			NOTICE_MESSAGE_STRINGS,  EGET("Cannot Remove Default Calendar...") ,
			0,
			NOTICE_BUTTON_YES,  LGET("Continue") ,
		0);
	}
	return (NOTIFY_DONE);
}
/* is 'name' selected in box ? */
static Boolean
is_selected(box, name)
	char *name;
{
	int i;
	char *list_name;

	i = xv_get(box, PANEL_LIST_FIRST_SELECTED);
	while (i != -1) {
		list_name = (char*)xv_get(box, PANEL_LIST_STRING, i);
		if (strcmp(name, list_name) == 0)
			return true;
		i = xv_get(box, PANEL_LIST_NEXT_SELECTED, i);
	}
	return false;
}

/* ARGSUSED */
extern void
change_it(m, mi)
	Menu m;
	Menu_item mi;
{
	char	*new_calendar;
	void	switch_it();
	Calendar *c = calendar;

	new_calendar = (char*)xv_get(mi, MENU_STRING);	
	if (new_calendar == NULL) return;

	/* already browsing it */
	if (strcmp(new_calendar, c->view->current_calendar) == 0) {
		notice_prompt(c->frame, (Event *)NULL,
			NOTICE_MESSAGE_STRINGS,
			EGET("You Are Already Browsing"),
			new_calendar,
			0,
                    	NOTICE_BUTTON_YES,  LGET("Continue"),
		0);
		return;
	}
	switch_it(new_calendar);
}

static void
switch_it (new_calendar)
char	*new_calendar;
{
	char	buf[MAXPATHLEN];
	Calendar *c = calendar;
	Browser *b = (Browser*)c->browser;
	Todo *t = (Todo*)c->todo;
	Editor *e = (Editor*)c->editor;
	Alist *al = (Alist*)c->alist;
	Register_Status status;
	extern void paint_monthview(), reset_timer();
	char *user_name, *new_name, *host;
	char label[BUFSIZ];
	Boolean dereg = false;

	xv_set(c->frame, FRAME_LEFT_FOOTER, "", 0);
	xv_set(c->frame, FRAME_BUSY, TRUE, 0);

	/* dont deregister if selected in browser */
	if (b == NULL || b->frame == NULL ||
		!is_selected(b->box, c->view->current_calendar)) {
		dereg = request_deregistration(c->view->current_calendar);
	}

	/* get version of cms */ 
	host = str_to_host(new_calendar);
	c->general->version = table_version(host);
	free(host);
	/* Register myself to the new calendar. */
	status = request_registration(new_calendar);
	if (status != register_succeeded) {
		(void) sprintf(buf,  EGET("Unable to access %s  ..."),
			 new_calendar);
		(void) xv_set(c->frame, FRAME_LEFT_FOOTER, buf, 0);
		if (dereg == de_registered)
			request_registration(c->view->current_calendar);
		xv_set(c->frame, FRAME_BUSY, FALSE, NULL);
		return;
	}

	if (c->view->current_calendar != NULL) 
		free(c->view->current_calendar);
	c->view->current_calendar = cm_strdup(new_calendar);
	switch(c->view->glance) {
		case monthGlance:
			calendar_deselect(c);
			paint_monthview(c);
			calendar_select(c, daySelect, NULL);
			break;
		case dayGlance:
			calendar_deselect(c);
			paint_dayview(c, false);
			calendar_select(c, hourSelect, NULL);
			break;
		case weekGlance:
			calendar_deselect(c);
			paint_weekview(c);
			break;
		default:
			break;
	}

	user_name = str_to_name(calendar->user);
        new_name = str_to_name(new_calendar);
        /* if names are same, user browsing their own calendar on remote */
	/* machine.  Store the alarm for reset later, and reset timer */
        if (strcmp(user_name, new_name) == 0) { 
		c->view->next_alarm = NULL;
		(void) reset_timer();
	}
	free(user_name);
	free(new_name);

	set_defaults(e);
	flush_list(((Editor *)c->editor)->box);

	(void) sprintf(buf, "%s: %s", (char*)cm_get_relname(), new_calendar);
	(void) xv_set(c->frame, XV_LABEL, buf, 0);

	/* if todo list or appt list showing, reset to new calendar */
	if (todo_showing(t))
		t_create_todolist(c, t->glance);
	if (alist_showing(al))
		a_create_alist(c, al->glance);
	sprintf(label, "%s %s", MGET("CM Appointment Editor: "), 
		c->view->current_calendar);
	xv_set(e->frame, XV_LABEL, label, NULL);
	xv_set(c->frame, FRAME_BUSY, FALSE, NULL);
}
/* ARGSUSED */
static void
mb_delete_mi(m, mi)
	Menu	m;
	Menu_item	mi;
{
	Browser		*b=NULL;
	Calendar	*c=NULL;
	char 		*name, *cal_name;
	int 		row=-1;
	Menu		menu;
	Menu_item	menu_item;

	c = (Calendar *) xv_get(m, MENU_CLIENT_DATA);
	b = (Browser *) c->browser;

	cal_name = (char*)xv_get(b->name, PANEL_VALUE);
	if (cal_name == NULL || *cal_name == NULL) {
                notice_prompt(b->frame, (Event *)NULL,
                        NOTICE_MESSAGE_STRINGS,  EGET("No Calendar Name Specified.") ,
                        0,
                        NOTICE_BUTTON_YES,  LGET("Continue") ,
                0);
		return;
	}

	/* in the list box? */
	in_list(b->box, cal_name, &row);

	/* not in list */
	if (row < 0) {
                notice_prompt(b->frame, (Event *)NULL,
                        NOTICE_MESSAGE_STRINGS,  EGET("Calendar Name Not in List.") ,
                        0,
                        NOTICE_BUTTON_YES,  LGET("Continue") ,
                0);
		return;
	}
	if (self(cal_name)) {
                notice_prompt(b->frame, (Event *)NULL,
                        NOTICE_MESSAGE_STRINGS,  EGET("Cannot Remove Default Calendar...") ,
                        0,
                        NOTICE_BUTTON_YES,  LGET("Continue") ,
                0);
		return;
        }
	menu = xv_get(c->items->button4, PANEL_ITEM_MENU);
	menu_item = menu_find(menu, MENU_STRING, cal_name, 0);
	(void) menu_set(menu, MENU_REMOVE_ITEM, menu_item, 0);
	/* if selected then must delete data from browser array */
	if (xv_get(b->box, PANEL_LIST_SELECTED, row)) {
		xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
		deregister_names(b->box, cal_name, row);
		/* key data to indicate deletion from browser array */
		xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, false, NULL); 
		mb_update_array(b->box, cal_name, row);
		list_delete_entry_n(b->box, row);
		mb_paint_canvas(b);
		mb_reset_calbox(c);
		xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	}
	else
		list_delete_entry_n(b->box, row);

	/* update .rc file */
	mb_write_names(c);
}

/* ARGSUSED */
static void
mb_add_mi(m, mi)
	Menu	m;
	Menu_item	mi;
{
	char		*name=NULL;
	char		*target=NULL;
	char		*val=NULL;
	Browser		*b=NULL;
	Calendar	*c=NULL;
	Menu		menu;
	Menu_item	menu_item;

	void change_it();
	
	c = (Calendar *) xv_get(m, MENU_CLIENT_DATA);
	b = (Browser *) c->browser;

	val = (char *) xv_get(b->name, PANEL_VALUE);
	if (cm_strlen(val) != 0) {
		target = str_to_host(val);
		if (target==NULL) {
			target = (char *) ckalloc (MAXHOSTNAMELEN);
#ifdef SVR4
			(void) sysinfo(SI_HOSTNAME, target, MAXHOSTNAMELEN);
#else
			(void) gethostname(target, MAXHOSTNAMELEN);
#endif "SVR4"
			name = ckalloc(cm_strlen(val) + cm_strlen(target) + 5);
			cm_strcat(name, val);
			cm_strcat(name, "@");
			cm_strcat(name, target);
		}
		else {
			name = cm_strdup(val);
		}
		if (cm_strlen(name) > 80)
			notice_prompt(b->frame, (Event *)NULL,
                                NOTICE_MESSAGE_STRINGS,
                                  EGET("Calendar Name May Not Exceed 80 Chars.") ,
                                0,
                                NOTICE_BUTTON_YES,  LGET("Continue") ,
                        0);
		else if (list_add_entry(b->box, name, (Pixrect*)NULL, 
				NULL, 1, FALSE)) {

			menu = xv_get(c->items->button4, PANEL_ITEM_MENU);
			menu_item = menu_create_item(
				MENU_STRING, cm_strdup(name), 
				MENU_ACTION_PROC, change_it,
				MENU_RELEASE,
				XV_HELP_DATA, "cm:BrowseCalendar",
			0);
			(void) menu_set(menu, MENU_APPEND_ITEM, menu_item, 0);
			mb_write_names(c);
                }
		else 
			notice_prompt(b->frame, (Event *)NULL,
                       		NOTICE_MESSAGE_STRINGS,
                                  EGET("Calendar is Already in List.") ,
                        	0,
                        	NOTICE_BUTTON_YES,  LGET("Continue") ,
                        0);

		if (cm_strlen(target))
			free(target);
		if (cm_strlen(name))
			free(name);
	}
}

/* ARGSUSED */
static void
mb_delete_selected(menu, mi)
        Menu    menu;
	Menu_item mi;
{
        Calendar *c = (Calendar *) xv_get (menu, MENU_CLIENT_DATA);
	Browser *b = (Browser *) c->browser;
	int not_val;

	not_val = notice_prompt(b->frame, NULL,
                    NOTICE_MESSAGE_STRINGS,
                     MGET("Do You Really Want To Delete\nAll Selected Items in List?") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Delete Selected") ,
                    NOTICE_BUTTON_NO,  LGET("Cancel") ,
                    0);

	if (not_val == NOTICE_YES) {
		xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
		list_items_selected(b->box, deregister_names);
		list_items_selected(b->box, mb_delete_cal_proc);
		initialize_array(b->multi_array, b->segs_in_array);

                /* put back 'self' */
                xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, 
			NULL);
                list_items_selected(b->box, mb_update_array);

		mb_paint_canvas(b);
		mb_reset_calbox(c);
		mb_write_names(c);
		xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	}
}

/* ARGSUSED */
static void
mb_select_all(menu, mi)
        Menu    menu;
        Menu_item mi;
{
        Calendar *c;
	Browser *b;

        c = (Calendar *) xv_get (mi, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;

	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	xv_set(b->box, XV_SHOW, FALSE, NULL);
        list_select_all(b->box);
	list_items_selected(b->box, mb_tz_data);
	initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	list_items_selected(b->box, mb_update_array);
	list_items_selected(b->box, register_names);
	list_items_selected(b->box, mb_update_busyicon);
	mb_paint_canvas(b);
	mb_reset_calbox(c);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	xv_set(b->box, XV_SHOW, TRUE, NULL);
}

/* ARGSUSED */
static void
mb_deselect_all(menu, mi)
        Menu    menu;
        Menu_item mi;
{
        Calendar *c;
	Browser *b;
	register int i;

        c = (Calendar *) xv_get (mi, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;

	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	xv_set(b->box, XV_SHOW, FALSE, NULL);
	list_items_selected(b->box, deregister_names);
        list_deselect_all(b->box);
	initialize_array(b->multi_array, b->segs_in_array);
	for (i = xv_get(b->box, PANEL_LIST_NROWS)-1; i >= 0; i--)
		if (xv_get(b->box, PANEL_LIST_GLYPH, i)) 
			xv_set(b->box, PANEL_LIST_GLYPH, i, NULL, NULL);
	mb_paint_canvas(b);
	mb_reset_calbox(c);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	xv_set(b->box, XV_SHOW, TRUE, NULL);

}
/* ARGSUSED */
static void
mb_sort_alpha(m, mi)
	Menu	m;
	Menu_item	mi;
{
        Calendar *c;
        Browser *b;
        Props *p;
	int selected = 0;
	Cdata *cd;
	Pixrect *glyph = 0;

        c = (Calendar*)xv_get(mi, MENU_CLIENT_DATA);
        p = (Props*)c->properties;
	b = (Browser*)c->browser;

	/* save user's stuff */
	cd = (Cdata*)xv_get(b->box, PANEL_LIST_CLIENT_DATA, 0);
	glyph = (Pixrect*)xv_get(b->box, PANEL_LIST_GLYPH, 0);
	selected = xv_get(b->box, PANEL_LIST_SELECTED, 0);
	xv_set(b->box, PANEL_LIST_DELETE, 0, 
		PANEL_LIST_SORT, PANEL_FORWARD, NULL);
	list_add_entry(b->box, p->defcal_VAL, (Pixrect*)glyph, cd, 
		0, FALSE);
	xv_set(b->box, PANEL_LIST_SELECT, 0, selected, NULL);
	mb_write_names(c);
	
}
/* ARGSUSED */
static void
prev_week_proc(item, event)
        Menu_item item;
        Event      *event;
{
        char buf[DATESIZ];
        Calendar *c;
        Browser *b;
        Props *p;
 
        c = (Calendar*)xv_get(item, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;
	p = (Props*)c->properties;

	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	b->date = last_ndays(b->date, 7);
	reset_ticks(b, p);

        format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
        xv_set(b->datetext, PANEL_VALUE, buf, NULL);

	initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	list_items_selected(b->box, mb_update_array);
	list_items_selected(b->box, mb_update_busyicon);
	mb_paint_canvas(b);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	backup_values(b);
}
/* ARGSUSED */
static void
next_week_proc(item, event)
        Menu_item item;
        Event      *event;
{
        char buf[DATESIZ];
        Calendar *c;
        Browser *b;
        Props *p;
 
        c = (Calendar*)xv_get(item, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;
	p = (Props*)c->properties;
 
	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	b->date = next_ndays(b->date, 7);
	reset_ticks(b, p);

        format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
        xv_set(b->datetext, PANEL_VALUE, buf, NULL);

	initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	list_items_selected(b->box, mb_update_array);
	list_items_selected(b->box, mb_update_busyicon);
	mb_paint_canvas(b);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	backup_values(b);
}
/* ARGSUSED */
static void
this_week_proc(item, event)
        Menu_item item;
        Event      *event;
{
        char buf[DATESIZ];
        Calendar *c;
        Browser *b;
        Props *p;
 
        c = (Calendar*)xv_get(item, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;
	p = (Props*)c->properties;
 
	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	b->date = now();
	reset_ticks(b, p);

        format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
        xv_set(b->datetext, PANEL_VALUE, buf, NULL);

	initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	list_items_selected(b->box, mb_update_array);
	list_items_selected(b->box, mb_update_busyicon);
	mb_paint_canvas(b);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	backup_values(b);
}
/* ARGSUSED */
static void
prev_month_proc(item, event)
        Menu_item item;
        Event      *event;
{
        char buf[DATESIZ];
        Calendar *c;
        Browser *b;
        Props *p;
 
        c = (Calendar*)xv_get(item, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;
	p = (Props*)c->properties;

	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	b->date = last_ndays(b->date, monthdays[month(b->date)-1]);
	reset_ticks(b, p);

        format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
        xv_set(b->datetext, PANEL_VALUE, buf, NULL);

	initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	list_items_selected(b->box, mb_update_array);
	list_items_selected(b->box, mb_update_busyicon);
	mb_paint_canvas(b);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	backup_values(b);
}
/* ARGSUSED */
static void
next_month_proc(item, event)
        Menu_item item;
        Event      *event;
{
        char buf[DATESIZ];
        Calendar *c;
        Browser *b;
        Props *p;
 
        c = (Calendar*)xv_get(item, MENU_CLIENT_DATA);
	b = (Browser*)c->browser;
	p = (Props*)c->properties;

	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
	b->date = next_ndays(b->date, monthdays[month(b->date)-1]);
	reset_ticks(b, p);

        format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
        xv_set(b->datetext, PANEL_VALUE, buf, NULL);

	initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
	list_items_selected(b->box, mb_update_array);
	list_items_selected(b->box, mb_update_busyicon);
	mb_paint_canvas(b);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	backup_values(b);
}
static void
set_entry_date(c)
	Calendar* c;
{
        char *buf;
        Browser *b;
	Props *p;

	b = (Browser*)c->browser;
        p = (Props*)c->properties;
 
    if ( (buf = (char*)get_date_str(p, b->datetext)) == NULL ) {
		xv_set(b->frame, FRAME_LEFT_FOOTER, EGET("Error in Goto Date Field..."), 0);
		return;
	}
    b->date = cm_getdate(buf, NULL);
	xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
 
        reset_ticks(b, p);
 
        initialize_array(b->multi_array, b->segs_in_array);
	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL); 
        list_items_selected(b->box, mb_update_array);
        list_items_selected(b->box, mb_update_busyicon);
        mb_paint_canvas(b);
	xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	backup_values(b);
}
/* ARGSUSED */
static void
date_menu_proc(m, mi)
        Menu m;
        Menu_item      *mi;
{
        Calendar *c;
 
        c = (Calendar*)xv_get(m, MENU_CLIENT_DATA);

	set_entry_date(c);
}
/* ARGSUSED */
static void
date_entry_proc(item, event)
        Panel_item item;
        Event      *event;
{
        Calendar *c;
 
        c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);

	set_entry_date(c);
}

extern void
init_array(b, begin, end)
	Browser *b;
	int begin, end;
{
	b->segs_in_array = BOX_SEG * (end - begin) * 7;
	b->multi_array = (char*)ckalloc(b->segs_in_array);
	initialize_array(b->multi_array, b->segs_in_array);
}
Menu
make_box_menu(c)
	Calendar *c;
{
	Menu box_menu;

        box_menu = menu_create(
                MENU_TITLE_ITEM,  LGET("Calendar") ,
                MENU_CLIENT_DATA,       c,
		MENU_NOTIFY_STATUS, XV_ERROR,
                MENU_ITEM,
                        MENU_STRING,  LGET("Add Calendar") ,
                        MENU_ACTION_PROC, mb_add_mi,
                        MENU_CLIENT_DATA,       c,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Delete Calendar") ,
                        MENU_ACTION_PROC, mb_delete_mi,
                        MENU_CLIENT_DATA,       c,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Delete Selected") ,
                        MENU_ACTION_PROC, mb_delete_selected,
                        MENU_CLIENT_DATA,       c,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Select All") ,
                        MENU_ACTION_PROC, mb_select_all,
                        MENU_CLIENT_DATA,       c,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Deselect All") ,
                        MENU_ACTION_PROC, mb_deselect_all,
                        MENU_CLIENT_DATA,       c,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Sort List") ,
                        MENU_ACTION_PROC, mb_sort_alpha,
                        MENU_CLIENT_DATA,       c,
                        0,
                NULL);

		return box_menu;
}
extern caddr_t
make_browser(c)
	Calendar *c;
{
	Menu m, goto_menu;
        char    buf[DATESIZ];
        char *t, *host = NULL;
	Cms     cms;
	Browser	*b;
	Props *p;
	Icon Tool_icon;
	Server_image Mb_server_image, Mb_mask_image;
	int x_gap, y_gap;
	Panel_item tmp_button;
	extern Notify_value mail_proc();
	Cdata *cd;

	p = (Props*) c->properties;
	b = (Browser*) ckalloc(sizeof(Browser));

	init_array(b, p->begin_slider_VAL, p->end_slider_VAL);
	b->date = c->view->date;
	b->current_selection = (caddr_t) ckalloc(sizeof(Selection));

	Mb_server_image = xv_create(0, SERVER_IMAGE,
                SERVER_IMAGE_BITS, mb_server_image,
                SERVER_IMAGE_DEPTH, 1,
                XV_WIDTH, 64,
                XV_HEIGHT, 64,
                0);
	Mb_mask_image = xv_create(0, SERVER_IMAGE,
                SERVER_IMAGE_BITS, mb_mask_image,
                SERVER_IMAGE_DEPTH, 1,
                XV_WIDTH, 64,
                XV_HEIGHT, 64,
                0);
	b->busy_icon = xv_create(0, SERVER_IMAGE,
                SERVER_IMAGE_BITS, busy_icon_image,
		SERVER_IMAGE_DEPTH, 1,
                XV_WIDTH, 16,
                XV_HEIGHT, 16,
                0);
	
	Tool_icon = (Icon) xv_create(0, ICON,
                        ICON_IMAGE, Mb_server_image,
                        ICON_MASK_IMAGE, Mb_mask_image,
			ICON_TRANSPARENT, TRUE,
                        XV_LABEL,  LGET("CMBrowser") ,
                        0);
	b->frame = (Frame) xv_create(NULL, FRAME_BASE,
		FRAME_WM_COMMAND_ARGC_ARGV, NULL, -1, 
		WIN_CMS,     (Cms)xv_get(c->frame, WIN_CMS),
		XV_HEIGHT, 580, 
                WIN_ROW_GAP, 4,
		FRAME_SHOW_RESIZE_CORNER,       TRUE,
                FRAME_SHOW_LABEL, TRUE,
                FRAME_ICON, Tool_icon,
                WIN_CLIENT_DATA, c,
                FRAME_SHOW_FOOTER, TRUE,
		FRAME_CLOSED, FALSE,
                FRAME_NO_CONFIRM, TRUE,
                XV_HELP_DATA, "cm:BrFrame",
                0);

	b->panel = xv_create(b->frame, PANEL,
                XV_X, 0,
                XV_Y, 0,
                WIN_ROWS, 9,
                PANEL_CLIENT_DATA, c,
                OPENWIN_SHOW_BORDERS, FALSE,
                XV_HELP_DATA, "cm:BrPanel",
                0);
	goto_menu = menu_create(
                MENU_CLIENT_DATA, c,
                MENU_APPEND_ITEM, menu_create_item(
                        MENU_STRING,  LGET("Entry") ,
                        MENU_ACTION_PROC, date_menu_proc,
                        XV_HELP_DATA, "cm:BrGoto",
                        0),
                MENU_APPEND_ITEM, menu_create_item(
                        MENU_STRING,  LGET("Prev Week") ,
                        MENU_ACTION_PROC, prev_week_proc,
                        XV_HELP_DATA, "cm:BrGoto",
                        0),
                MENU_APPEND_ITEM, menu_create_item(
                        MENU_STRING,  LGET("This Week") ,
                        MENU_ACTION_PROC, this_week_proc,
                        XV_HELP_DATA, "cm:BrGoto",
                        0),
                MENU_APPEND_ITEM, menu_create_item(
                        MENU_STRING,  LGET("Next Week") ,
                        MENU_ACTION_PROC, next_week_proc,
                        XV_HELP_DATA, "cm:BrGoto",
                        0),
                MENU_APPEND_ITEM, menu_create_item(
                        MENU_STRING,  LGET("Prev Month") ,
                        MENU_ACTION_PROC, prev_month_proc,
                        XV_HELP_DATA, "cm:BrGoto",
                        0),
                MENU_APPEND_ITEM, menu_create_item(
                        MENU_STRING,  LGET("Next Month") ,
                        MENU_ACTION_PROC, next_month_proc,
                        XV_HELP_DATA, "cm:BrGoto",
                        0),
                0);

	b->schedbutton = xv_create(b->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET("Schedule...") ,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, xv_col(b->panel,1),
                XV_Y, xv_row(b->panel,0),
                PANEL_NOTIFY_PROC, sched_proc,
		PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:SchedButton",
                0);

	x_gap = 18;
	b->mailbutton = xv_create(b->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET("Mail...") ,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, xv_get(b->schedbutton, XV_X) + 
			xv_get(b->schedbutton, XV_WIDTH) + x_gap,
                XV_Y, xv_row(b->panel,0), 
                PANEL_NOTIFY_PROC, mail_proc,
		PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:MailButton",
                0);
	   /* STRING_EXTRACTION cm.labels :
	    *
	    * Goto = Go to or view the specified date. 
	    */
        b->datestr = xv_create(b->panel, PANEL_BUTTON,
                PANEL_LABEL_STRING,  LGET("Goto:") ,
                PANEL_CLIENT_DATA, c,
                PANEL_ITEM_MENU, goto_menu,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, xv_get(b->mailbutton, XV_X) +
			xv_get(b->mailbutton, XV_WIDTH) + x_gap,
                XV_Y, xv_row(b->panel,0),
                XV_HELP_DATA, "cm:BrGoto",
                0);
        format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
        b->datetext = xv_create(b->panel, PANEL_TEXT,
                XV_SHOW, TRUE,
                XV_X, xv_get(b->datestr, XV_X) +
                        xv_get(b->datestr, XV_WIDTH) + 2,
                XV_Y,xv_row(b->panel,0),
                PANEL_READ_ONLY,  FALSE,
                PANEL_VALUE_DISPLAY_LENGTH, 11,
                PANEL_VALUE,   buf,
		PANEL_NOTIFY_PROC, date_entry_proc,
		PANEL_CLIENT_DATA,       c,
                XV_HELP_DATA, "cm:dateStr",
                0);
 
	xv_create(b->panel, PANEL_MESSAGE,
		XV_X, 23,
                XV_Y, xv_row (b->panel, 1) - 5,
		PANEL_LABEL_IMAGE,   b->busy_icon,
                XV_HELP_DATA, "cm:CalBusy",
		NULL);

	xv_create(b->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING,   MGET(" = Calendars Busy At Time Selected") ,
		XV_X, 42,
		XV_Y, 35,
                XV_HELP_DATA, "cm:CalBusy",
		NULL);
 
        b->box = xv_create(b->panel, PANEL_LIST,
                PANEL_LIST_DISPLAY_ROWS,        BOX_ROWS,
#if 0
                PANEL_LIST_WIDTH,    xv_get(b->datetext, XV_X)+
	                       xv_get(b->datetext, XV_WIDTH) - 20,
#endif
                PANEL_LIST_WIDTH,    -1,
                XV_X, xv_col (b->panel, 1),
                XV_Y, xv_row (b->panel, 2)-15,
                PANEL_CHOOSE_ONE,               FALSE,
                PANEL_CHOOSE_NONE,              TRUE,
                PANEL_NOTIFY_PROC,              mb_box_notify,
                PANEL_ITEM_MENU,                m = (Menu)make_box_menu(c),
                PANEL_CLIENT_DATA,              c,
                XV_HELP_DATA, "cm:BrBox",
        	NULL);

	host = (char*)str_to_host(p->defcal_VAL);
	b->curr_tz = (int)table_gmtoff(host);
	new_cdata(&cd);
	cd->data_version = table_version(host);
	free(host);
	cd->tz_data = b->curr_tz; 
	list_add_entry(b->box, p->defcal_VAL, (Pixrect*)NULL, cd, 0, 
			FALSE);
        list_entry_select_n(b->box, 0);
        
	y_gap = 10;
        t =  MGET("Calendar:") ;
        tmp_button = xv_create(b->panel, PANEL_BUTTON,
                PANEL_LABEL_STRING, t,
                PANEL_LABEL_BOLD, TRUE,
                PANEL_ITEM_MENU, m,
                XV_X,xv_col(b->panel,1),
                XV_Y,xv_get(b->box, XV_Y) + 
			xv_get(b->box, XV_HEIGHT) + y_gap,
                XV_HELP_DATA, "cm:BrName",
                0);
 
        b->name = xv_create (b->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 26,
                PANEL_NOTIFY_PROC, mb_add_pi,
                PANEL_CLIENT_DATA, c,
		PANEL_VALUE,	p->defcal_VAL,
                XV_X, xv_get(tmp_button, XV_X) + 
			xv_get(tmp_button, XV_WIDTH) + 2,
                XV_Y, xv_get(b->box, XV_Y) +
                        xv_get(b->box, XV_HEIGHT) + y_gap,
                XV_HELP_DATA, "cm:BrName",
                0);
	xv_set(b->panel, XV_HEIGHT, xv_get(b->name, XV_Y) +
		xv_get(b->name, XV_HEIGHT)+10, NULL);

	b->canvas = (Canvas) xv_create(b->frame, CANVAS,
#ifdef OW_I18N
				WIN_USE_IM, FALSE,
#endif
                XV_X, 0,
                CANVAS_FIXED_IMAGE, FALSE,
                CANVAS_RETAINED, FALSE,
                WIN_BIT_GRAVITY, ForgetGravity,
                CANVAS_NO_CLIPPING, TRUE,
                CANVAS_X_PAINT_WINDOW, TRUE,
                CANVAS_REPAINT_PROC, mb_repaint_proc,
                CANVAS_RESIZE_PROC, mb_resize_proc,
                OPENWIN_AUTO_CLEAR, TRUE,
                WIN_BELOW, b->panel,
                WIN_CONSUME_KBD_EVENTS, WIN_UP_EVENTS, 0,
                WIN_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:BrCanvas",
                0);

	b->xcontext = gr_create_xcontext(b->canvas,
			canvas_paint_window(b->canvas), gr_color);
	xv_set(b->xcontext->drawable, WIN_CLIENT_DATA, c, 0);
	(void)gr_init(b->xcontext);

	(void) notify_interpose_event_func(b->xcontext->drawable,
                        mb_canvas_notify, NOTIFY_SAFE);
	(void) notify_interpose_destroy_func(b->frame, mb_destroy_proc);
#if 0
        (void) notify_interpose_event_func(b->frame,
                        mb_main_frame_event_proc, NOTIFY_SAFE);
#endif

        (void)xv_set(b->frame, XV_LABEL,  LGET("CM Multi-Browser") , 0);
        (void)xv_set(b->frame, XV_WIDTH, xv_get(b->datetext, XV_X)+
			xv_get(b->datetext, XV_WIDTH)+10, NULL);

	backup_values(b);

	return (caddr_t)b;
}

extern void
init_browchart(b)
 	Browser *b; 
{
	int	char_width, char_height, i, day_of_week;
	char	*date;
	int	label_height, label_width;
	Calendar *c;
	Props	*p;
	char buf[DATESIZ];


	c = (Calendar*)xv_get(b->box, PANEL_CLIENT_DATA);
	p = (Props*)c->properties;

	date = (char*)get_date_str(p, b->datetext);
	if (date != NULL) {
	       b->date = cm_getdate(date, NULL)+(b->row_sel+p->begin_slider_VAL)
				*hrsec;
		if (b->date < 0) {	
			notice_prompt(b->frame, (Event *)NULL,
                        NOTICE_MESSAGE_STRINGS,
                                  EGET("Error in  date field.\nUsing Current Date.") , 
                        0,
                        NOTICE_BUTTON_YES,  LGET("Continue") ,
                        0);
			b->date = c->view->date;
                       format_date2(b->date, p->ordering_VAL, p->separator_VAL, buf);
                       xv_set(b->datetext, PANEL_VALUE, buf, NULL);
                }
	}
	else b->date = c->view->date;
		
	day_of_week = (((day_of_week = dow(b->date)) == 0) ? 6 : --day_of_week);
	b->begin_week_tick = lowerbound(b->date - (day_of_week * daysec))+1;
	b->begin_day_tick = next_ndays(b->begin_week_tick, b->col_sel);
	b->end_day_tick = next_nhours(b->begin_day_tick, p->end_slider_VAL);
	b->begin_hr_tick = next_nhours(b->begin_day_tick,
			p->begin_slider_VAL+b->row_sel);
	b->end_hr_tick = next_nhours(b->begin_hr_tick, 1);

	b->canvas_w = (int)xv_get(b->canvas, XV_WIDTH);
	b->canvas_h = (int)xv_get(b->canvas, XV_HEIGHT);
	char_height = xv_get(c->fonts->lucida12b, FONT_DEFAULT_CHAR_HEIGHT);
        char_width = xv_get(c->fonts->lucida12b, FONT_DEFAULT_CHAR_WIDTH);
	label_height = char_height * 2;
	label_width = char_width + 2;
	b->chart_height = b->canvas_h - (c->view->outside_margin * 2)
			 - label_height - 5;
	b->chart_width = b->canvas_w - (c->view->outside_margin * 2) 
			- label_width;
	b->boxw = b->chart_width / 7;
	b->chart_width = b->boxw * 7;
	i = p->end_slider_VAL - p->begin_slider_VAL;
	b->boxh = b->chart_height / i;
	/* make sure boxh is evenly divisble by BOX_SEG */
	b->boxh -= (b->boxh % BOX_SEG);
	b->chart_height = b->boxh * i;
	b->chart_x = c->view->outside_margin + label_width;
	b->chart_y = c->view->outside_margin + label_height + 
			char_height ;
	

}
extern void
mb_paint_canvas(b)
	Browser *b;
{
	init_browchart(b);
	mb_draw_appts(b, 0, b->segs_in_array);
	mb_draw_chartgrid(b);
	mb_display_footermess(b);
}

extern void
mb_draw_chartgrid(b)
        Browser *b;
{
        int    x, y;
        int     n;
	Calendar	*c = (Calendar*)xv_get(b->box, PANEL_CLIENT_DATA);
	Props	*p = (Props*)c->properties;
        int     char_width_small = xv_get(c->fonts->lucida10, FONT_DEFAULT_CHAR_WIDTH)-3;
        int     char_height = xv_get(c->fonts->lucida12b, FONT_DEFAULT_CHAR_HEIGHT);
        int     char_width = xv_get(c->fonts->lucida12b, FONT_DEFAULT_CHAR_WIDTH);
        char    label[5], buf[160];
        XContext *xc = b->xcontext;
	int dayy, dayx, dayweek;
	Tick daytick;


        /*      Draw chart. It'll be filled in later.
                Draw grid lines and hourly labels.      */
        x = b->chart_x;
        y = b->chart_y;

	/* clear header */
	gr_clear_area(xc, 0, 0, b->canvas_w, b->chart_y);
	label[0] = '\0';

	/* draw hour labels */
        for (n = p->begin_slider_VAL; n <= p->end_slider_VAL; n++) {
		if (p->default_disp_VAL == hour12)
                	sprintf(label, "%2d", n > 12 ? n - 12 : n);
		else
                	sprintf(label, "%2d", n);
                gr_text(xc, c->view->outside_margin-char_width_small-3, y+3,
                        c->fonts->lucida10b, label);
                gr_draw_line(xc, x, y, x + b->chart_width,
			 y, gr_solid);
                y += b->boxh;
        }

        /*
         * Draw vertical lines and day labels
         */
        y = b->chart_y;
	dayy = y - char_height - 4; 
	dayweek = dow(b->date);
	daytick = last_ndays(b->date, dayweek == 0 ? 6 : dayweek-1);
	x = gr_center(b->boxw, days3[n+1], c->fonts->lucida12b) - char_width/2;
	dayx = gr_center(b->boxw, numbers[n+1], c->fonts->lucida12b);

	/* draw month */
	format_date(b->begin_week_tick, p->ordering_VAL, buf, 0);
	gr_text(xc, c->view->outside_margin+4,
			 dayy-char_height-4, c->fonts->lucida12b, buf);

        for (n = 0; n < 7; n++) {
                gr_text(xc, b->chart_x + (b->boxw * n) + dayx,
                        dayy, c->fonts->lucida12b, days3[n+1]);
                gr_text(xc, b->chart_x + (b->boxw * n) + x,
                        y - char_height / 2, c->fonts->lucida12b, 
			numbers[dom(daytick)]);
		daytick += daysec;
                gr_draw_line(xc, b->chart_x + (b->boxw * n),
                        y, b->chart_x + (b->boxw * n),
                        y + b->chart_height, gr_solid);
        }

        /*
         * Draw box around the whole thing.
         */
        gr_draw_box(xc, b->chart_x, b->chart_y, b->chart_width, b->chart_height);      
        gr_draw_box(xc, b->chart_x-1, b->chart_y-1, b->chart_width+2, b->chart_height+2);      
}
extern void
mb_draw_appts(b, start, end)
	Browser *b;
	int start, end;
{
	Calendar *c = (Calendar*)xv_get(b->frame, WIN_CLIENT_DATA);
	int x, y, h, i;
	int end_of_day;
	
	h = (b->boxh/BOX_SEG);
	end_of_day = (b->segs_in_array / 7);

        y = b->chart_y + (start % end_of_day) * h;
        x = b->chart_x + (start/end_of_day * b->boxw);

	i = start;
	while (i < end) {
		if (b->multi_array[i] <= 0) {
			gr_clear_area(b->xcontext, x, y, b->boxw, h);
			y += h;
			i++;
		}
		else if (b->multi_array[i] == 1) {
			/* batch up for one repaint */
			if ( ((i+1) < b->segs_in_array)
				 && b->multi_array[i+1] == 1 && 
				( ((i+1) % end_of_day) != 0)) {
				h += (b->boxh/BOX_SEG);
				if (++i < end)
					continue;
			}
			if (c->xcontext->screen_depth < 8)
				gr_make_gray(b->xcontext, x, y, b->boxw, h, 25);
			else
				gr_make_grayshade(b->xcontext, x, y, b->boxw, h, 
							LIGHTGREY);
			y += h;
			h = (b->boxh/BOX_SEG);
			i++;
		}
		else if (b->multi_array[i] == 2) {
			/* batch up for one repaint */
			if ( ((i+1) < b->segs_in_array)
				 && b->multi_array[i+1] == 2 && 
				( ((i+1) % end_of_day) != 0) ) {
				h += (b->boxh/BOX_SEG);
				if (++i < end)
					continue;
			}
			if (c->xcontext->screen_depth < 8)
				gr_make_gray(b->xcontext, x, y, b->boxw, h, 50);
			else
				gr_make_rgbcolor(b->xcontext, x, y, b->boxw, h, 
							MIDGREY, MIDGREY, MIDGREY);		
			y += h;
			h = (b->boxh/BOX_SEG);
			i++;
		}
		else if (b->multi_array[i] >= 3) {
			/* batch up for one repaint */
			if ( ((i+1) < b->segs_in_array) 
				&& b->multi_array[i+1] >= 3 && 
				( ((i+1) % end_of_day) != 0) ) {
				h += (b->boxh/BOX_SEG);
				if (++i < end)
					continue;
			}
			if (c->xcontext->screen_depth < 8)
				gr_make_gray(b->xcontext, x, y, b->boxw, h, 75);
			else
				gr_make_grayshade(b->xcontext, x, y, b->boxw, h, 
							DIMGREY);
			y += h;
			h = (b->boxh/BOX_SEG);
			i++;
		}
		if (i != 0 && ((i % end_of_day) == 0)) {
                        x += b->boxw;
                        y = b->chart_y;
			h = (b->boxh/BOX_SEG);
                }
	}
	browser_select(b, NULL);

}
