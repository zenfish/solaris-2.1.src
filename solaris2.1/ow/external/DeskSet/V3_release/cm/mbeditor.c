#ifndef lint
static  char sccsid[] = "@(#)mbeditor.c 1.115 92/09/16 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* mbeditor.c */

#include <stdio.h>
#include <ctype.h>
#include <xview/xview.h>
#include <xview/notice.h>
#include <xview/panel.h>
#include <xview/font.h>
#include <xview/textsw.h>
#include <rpc/types.h> /* need for 4.0 compatibility */
#include <ds_listbx.h>
#include <string.h>
#include "util.h"
#include "graphics.h"
#include "log.h"
#include "timeops.h"
#include "appt.h"
#include "agent.h"
#include "table.h"
#include "props.h"
#include "editor.h"
#include "mbeditor.h"
#include "browser.h"
#include "calendar.h"
#include "ds_popup.h"
#include "select.h"
#include "datefield.h"
#include "gettext.h"
#ifdef SVR4
#include <sys/param.h>
#endif "SVR4"

#define	BEEP	0
#define	FLASH	1
#define OPEN	2
#define MAIL	3
#define SCRIPT	4

#define		NONE		 MGET("None") 

#define choice_on(value, bit)	((value) &(1 <<(bit)))
#define LISTENTRYLEN        31

static Notify_value mb_insert_proc(), mb_delete_proc();
static Notify_value mb_clear_proc(), mb_change_proc();
static void mb_period_notify(), mb_listbox_action();

Appt *mbca;	/* current appointment */
extern void reset_timer();
extern Uid *interest_list;

struct apptowners {
	char *name;
	Uid  *uid;
	struct apptowners *next;
	struct apptowners *prev;
}; 
struct drawind {
	int start, end;
	struct drawind *next;
}; 
struct drawind *index_list;

extern char *repeatstr[];
extern char *repeatval[];
extern char *periodstr[];

/* is 'name' in box ? */
extern int
in_list(box, name, num)
        Panel_item box;
        char *name;
        int *num;
{
        int i;
        char *list_name;

	*num = -1;
        for (i = xv_get(box, PANEL_LIST_NROWS)-1; i >= 0; i--) {
                list_name = (char*)xv_get(box, PANEL_LIST_STRING, i);
                if (strcmp(name, list_name) == 0) {
                        *num = i;
                        return TRUE;
                }
        }
        return FALSE;
}
extern void
mbe_list_flush(list)
        Panel_item list;
{
        int     i;
	struct apptowners *ao, *nextao;

	if (mbca != NULL) {
		destroy_appt(mbca);
		mbca = NULL;
	}
        for (i=xv_get(list, PANEL_LIST_NROWS)-1; i >= 0; i--) {
		ao = (struct apptowners *) xv_get(list, PANEL_LIST_CLIENT_DATA, i);
		while (ao != NULL) {
			nextao = ao->next;
			free(ao->name);
			free(ao->uid);
			free(ao);
			ao = nextao;
		}
		xv_set(list, PANEL_LIST_DELETE, i, NULL);
        }
}

extern Boolean
mbe_showing(e)
        Mbeditor *e;
{
        if (e != NULL && e->frame != NULL && xv_get(e->frame, XV_SHOW))
                return true;
        return false;
}
static Notify_value
mb_done_proc(frame)
        Frame frame;
{
	Browser *b = (Browser*)calendar->browser;

	backup_values(b); 
        xv_set(frame, XV_SHOW, FALSE, NULL);

        return(NOTIFY_DONE);
}
extern Boolean
showing_browser(b, tick)
	Browser *b;
	Tick tick;
{
	if (tick >= b->begin_week_tick && 
		tick < next_ndays(b->begin_week_tick, 7))
		return true;
	return false;
}
extern void
mb_set_defaults(e)
	Mbeditor *e;
{
	int i=0;
	Calendar *c = calendar;
	Props *p = (Props*)c->properties;

	if(e==NULL) return;

	if (p->default_disp_VAL == hour12) {
		cm_strcpy(e->timeval, "9:00");
		cm_strcpy(e->durval,  "10:00");	
	}
	else {
		cm_strcpy(e->timeval, "0900");
		cm_strcpy(e->durval,  "1000");	
	}
	cm_strcpy(e->dateval, "");
	for(i=0; i<5; i++) {
		sprintf(e->what[i].itemval, "");
		xv_set(e->what[i].item ,PANEL_VALUE, e->what[i].itemval, 0);
	}

	e->ampmval=e->minhrval=e->periodval=0;
	e->scopeval=ckalloc(1);
	e->scopeunitval=repeatstr[0];

	xv_set(e->duration, PANEL_VALUE, e->durval, 0);
	xv_set(e->time, PANEL_VALUE, e->timeval, 0);

	xv_set(e->ampm, PANEL_VALUE, e->ampmval, 0);
	xv_set(e->minhr, PANEL_VALUE, e->minhrval, 0);
	xv_set(e->periodunit, PANEL_LABEL_STRING, periodstr[e->periodval],
		 0);
	xv_set(e->scope, PANEL_VALUE, e->scopeval, 0);
	xv_set(e->scopeunit, PANEL_LABEL_STRING, e->scopeunitval,	0);
	xv_set(e->appt_type, PANEL_VALUE, 0, NULL);

	xv_set(e->panel, PANEL_CARET_ITEM, e->what[0].item, 0); 
	xv_set(e->frame, FRAME_LEFT_FOOTER, "", 0);

	(void) mb_period_notify(e);
}


static void
decompose_duration(c, a)
	Calendar *c;  Appt *a;
{
	int i, r, ampm=0, hr, mn;	
	char buf[15];
	Browser *b = (Browser*)c->browser;
	Mbeditor *d = (Mbeditor*)b->editor;
	Props *p = (Props*)c->properties;

	if(d==NULL || a==NULL) return;

	i = a->duration;
	if (i == 0) {
		xv_set(d->duration, PANEL_VALUE, "", 0);
	        xv_set(d->minhr, PANEL_VALUE, ampm, 0);
		return;
	}
	r = i+a->appt_id.tick;
	hr = hour(r);
	mn = minute(r);
	if (p->default_disp_VAL == hour12) {
		if (!adjust_hour(&hr)) 
			ampm=1;
		sprintf(buf, "%2d:%02d", hr, mn);
		xv_set(d->minhr, PANEL_VALUE, ampm, 0);
	}
	else 
		sprintf(buf, "%02d%02d", hr, mn);

	xv_set(d->duration, PANEL_VALUE, buf, 0);
}

/*  called when 'insert' button is hit to consume panel values and
    stuff into an appointment	*/

static Appt * 
mbpanel_to_appt(c)
	Calendar *c;
{
	char buf[35];
	Appt	*a;
	Browser	*b;
	Props	*p;
	Mbeditor	*d;
	char	*s1=NULL, *s2=NULL, *s3=NULL, *s4=NULL, *s5=NULL;
	char	*startval=NULL, *endval = NULL, *date = NULL;
	int	l=0, next=0, alert_res=0;
	Boolean	showtime = true;

	/* Start and end times are checked for validity. If they both
		exist and are valid then everything is just honky-dory. 
		If start and end times exist but either is invalid, 
		an error message is generated and routine returns.
		If start time exists and is valid and end time doesn't
		exist, then the end time defaults to start time plus one
		hour. If start time doesn't exist but end time exists,
		then its a error. If neither start nor end times exist,
		then the start time is set to 3:41 am and the end 
		time to 3:41 (magic time) plus one minute.
		Got it??
	*/

	if (c==NULL) return(NULL);
	b = (Browser *) c->browser;
	d = (Mbeditor *) b->editor;
	p = (Props *) c->properties;

	/* Start time */
	startval = (char *) xv_get(d->time, PANEL_VALUE);
	/* End time */
	endval  = (char *) xv_get(d->duration, PANEL_VALUE);
	date = (char *) get_date_str(p, d->date);

	if (startval != NULL && *startval != '\0') {
		if (valid_time(startval)) {
			(void) sprintf(buf, "%s %s", date, startval); 
			if (p->default_disp_VAL == hour12)
				(void)cm_strcat(buf, 
					(xv_get(d->ampm, PANEL_VALUE)? "pm":"am"));
		}
		else { 
			xv_set(d->frame, FRAME_LEFT_FOOTER,
                                 EGET("Error in START Time...") , 0);
                        return(NULL);
                }
		if (endval != NULL && *endval != '\0') {
			if (!valid_time(endval)) {
                		xv_set(d->frame, FRAME_LEFT_FOOTER,
                        		 EGET("Error in END Time...") , 0);
                		return(NULL);
			}
		}
	}
	else if (endval != NULL && *endval != '\0') {
	/* if start time is null but there is an end time: error */
		xv_set(d->frame, FRAME_LEFT_FOOTER,
			 EGET("Specify a START Time...") , 0);
                        return(NULL);
	}
	else {
	/* if start time and end times are null this is a 'to-do' item */
		showtime = false;
		(void) sprintf(buf, "%s 3:41 am", date);
	}

	/* create appt, build up date/time string from panel, send it 
		through parser to get a tick.		 */

	a = make_appt();

	if (xv_get(d->appt_type, PANEL_VALUE))
                a->tag->tag = toDo;

	a->author = cm_strdup((char *)c->user);
	a->appt_id.tick = (int) cm_getdate(buf, NULL);
	if(a->appt_id.tick < 0) {
		destroy_appt(a);
		xv_set(d->frame, FRAME_LEFT_FOOTER,
			 EGET("Error in Date Field...") , 0);
		return(NULL);
	}

	/* stuff in what strings */

	/* optimize this sometime with a loop */
        s1 = (char *) xv_get(d->what[0].item, PANEL_VALUE);
	s2 = (char *) xv_get(d->what[1].item, PANEL_VALUE);
	s3 = (char *) xv_get(d->what[2].item, PANEL_VALUE);
	s4 = (char *) xv_get(d->what[3].item, PANEL_VALUE);
	s5 = (char *) xv_get(d->what[4].item, PANEL_VALUE);

	l = cm_strlen(s1) + cm_strlen(s2) + cm_strlen(s3) + 
		cm_strlen(s4);
	a->what = (char *) ckalloc(l + 10);
	if (s1[0] != '\0') {
		(void) cm_strcat(a->what, s1);
		(void) cm_strcat(a->what, "\n");
	}
	if (s2[0] != '\0') {
		(void) cm_strcat(a->what, s2);
		(void) cm_strcat(a->what, "\n");
	}
	if (s3[0] != '\0') {
		(void) cm_strcat(a->what, s3);
		(void) cm_strcat(a->what, "\n");
	}
	if (s4[0] != '\0') {
		(void) cm_strcat(a->what, s4);
		(void) cm_strcat(a->what, "\n");
	}
	if (s5[0] != '\0') 
		(void) cm_strcat(a->what, s5);
	/* can't have null appt. */
	if (a->what[0] == '\0') {
                a->what[0] = ' ';
                a->what[1] = '\0';
        }

	/* Period Exclusive Choice */

	a->period.period = d->periodval;
	if (a->period.period != single) {
		if (strcmp((char*)xv_get(d->scope, PANEL_VALUE),  
					LGET("forever") )==0) 
			a->ntimes=EOT;
		else {
                        if ((a->ntimes = atoi((char*)xv_get(d->scope, PANEL_VALUE))) 
                                                == 0) {           
				xv_set(d->frame, FRAME_LEFT_FOOTER,
                                         EGET("Error in FOR Field...") , 0);
                                destroy_appt(a);
                                return((Appt*)NULL);
                        }
                }
	}

	/* Duration: */
	if (endval != NULL && *endval != '\0') {
		(void) sprintf(buf, "%s %s", date,  endval);
		if (p->default_disp_VAL == hour12)
			(void)cm_strcat(buf, (xv_get(d->minhr, PANEL_VALUE)?
					"pm":"am"));
		next = (int) cm_getdate(buf, NULL);
		if (next < a->appt_id.tick) {
			alert_res = notice_prompt(d->frame, (Event *)NULL,
			NOTICE_MESSAGE_STRINGS,
				 MGET("This appointment has an end\ntime earlier than its begin\ntime.  Do you want to schedule\nit into the next day?") ,
			0,
			NOTICE_BUTTON_YES,  LGET("Yes") ,
			NOTICE_BUTTON_NO,   LGET("Cancel") ,
			0);
			switch(alert_res) {
				case NOTICE_YES:
					a->duration = (next + daysec) - a->appt_id.tick;
					break;
				case NOTICE_NO:
					destroy_appt(a); 
					return((Appt*)NULL);
			}
		}
		else {
			a->duration = next - a->appt_id.tick;
		}
	}
	/* if start and end times are NULL, this is a to-do item: minute dur */
	else if (!showtime)  {
		a->duration = (long)minsec;
		a->tag->showtime = false;
	}
	else /* NULL end time with valid start time */ 
		a->duration = 0;

	/* don't allow an appt that has an empty What string with No time */
        if (a->what[0] == ' ' && a->what[1] == '\0' && !a->tag->showtime) {
		notice_prompt(d->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                    EGET("Bad Appointment: No START, END, and WHAT specified."),
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
                destroy_appt(a);
                return((Appt*)NULL);
        }

	clear_footer(d->frame);
	return(a);
}
		  
/* ARGSUSED */
static void
listbox_notify(pi, string, cd, op, event, row)
	Panel_item pi;
	char *string;       /* string of row being operated on */
    	Xv_opaque cd;  /* Client data of row */
   	Panel_list_op op;   /* operation */
    	Event *event;
   	int row;		
	
{
        Calendar *c;
        Browser *b;
        Mbeditor *e;

	c = (Calendar *) xv_get(pi, PANEL_CLIENT_DATA);
	b = (Browser *) c->browser;
	e = (Mbeditor *) b->editor;

	if (op == PANEL_LIST_OP_SELECT) {
		xv_set(b->frame, FRAME_BUSY, TRUE, NULL);
		list_cd_flush(e->calbox);
		mb_listbox_action(c, row);
		xv_set(b->frame, FRAME_BUSY, FALSE, NULL);
	}
	else if (op == PANEL_LIST_OP_DESELECT) {
		if (xv_get(pi, PANEL_LIST_FIRST_SELECTED) == -1)
			mb_reset_calbox(c);	
	}

	if (list_num_selected(e->apptbox) == 0)
		xv_set(e->frame, FRAME_LEFT_FOOTER, "", 0);
}

static char *minitem = "00";

/* ARGSUSED */
static void
set_start_hour(m, mi)
	Menu m;
	Menu_item mi;
{
	int t=0, t1=0, h=0, mn=0;
	char *str;
	char buf[35];
	Calendar *c;
	Browser *b;
	Mbeditor *e;
	Props *p;

	c = (Calendar *) calendar;
	b = (Browser *) c->browser;
	e = (Mbeditor *) b->editor;
	p = (Props *) c->properties;

	t = (int) xv_get(mi, MENU_CLIENT_DATA);

	if (p->default_disp_VAL == hour12)
		if (t > 11)
			xv_set(e->ampm, PANEL_VALUE, 1, 0);
		else
			xv_set(e->ampm, PANEL_VALUE, 0, 0);

	str = (char *) xv_get(mi, MENU_STRING, NULL);

	if (t == -1) {
                xv_set(e->time, PANEL_VALUE, "", 0);
                xv_set(e->duration, PANEL_VALUE, "", 0);
                xv_set(e->minhr, PANEL_VALUE, 0, 0);
        }
        else if (t == -2) {
		if (p->default_disp_VAL == hour12) {
                	xv_set(e->time, PANEL_VALUE, "12:00", 0);
                	xv_set(e->duration, PANEL_VALUE, "11:59", 0);
                	xv_set(e->minhr, PANEL_VALUE, 1, 0);
		}
		else {
                	xv_set(e->time, PANEL_VALUE, "0000", 0);
                	xv_set(e->duration, PANEL_VALUE, "2359", 0);
		}
        }
	else {
		cm_strcpy(buf, str);
                cm_strcat(buf, minitem);
                xv_set(e->time, PANEL_VALUE, buf, 0);
        }


	if (t != -1 && t != -2) { /* Not None or All Day*/
		if (p->default_disp_VAL == hour12) {
			if ((t+1) > 11)
				xv_set(e->minhr, PANEL_VALUE, 1, NULL);
			else 
				xv_set(e->minhr, PANEL_VALUE, 0, NULL);
			if ( t == 23  &&  (xv_get(e->ampm, PANEL_VALUE) == 1) )
				/* Start time = 11pm so end time must set to 12am */
				xv_set(e->minhr, PANEL_VALUE, 0, NULL);
		}
		(void) cm_strcpy(buf, (char*)get_date_str(p, e->date));
		(void) cm_strcat(buf, " ");
		(void) cm_strcat(buf, (char *)xv_get(e->time, PANEL_VALUE));
		if (p->default_disp_VAL == hour12)
			(void) cm_strcat(buf, xv_get(e->ampm, PANEL_VALUE)?
					"pm":"am" );
		t = (int) cm_getdate(buf, NULL);
		t1 = t + hrsec;
		t1 = adjust_dst(t, t1);
		h = hour(t1);
		mn = minute(t1);
		if (p->default_disp_VAL == hour12) {
			adjust_hour(&h);
			sprintf(buf, "%2d:%02d", h, mn);
		}
		else
			sprintf(buf, "%02d%02d", h, mn);

		xv_set(e->duration, PANEL_VALUE, buf, 0);
	}
}

/* ARGSUSED */
static void
set_end_hour(m, mi)
	Menu m;
	Menu_item mi;
{
	int t;
	char *str;
	char buf[10];
	Calendar *c;
	Browser *b;
	Mbeditor *e;
	Props *p;

	c = (Calendar *) calendar;
	b = (Browser *) c->browser;
	e = (Mbeditor *) b->editor;
	p = (Props *) c->properties;

	t = (int) xv_get(mi, MENU_CLIENT_DATA);
	if (p->default_disp_VAL == hour12) 
		if (t > 11)
			xv_set(e->minhr, PANEL_VALUE, 1, 0);
		else
			xv_set(e->minhr, PANEL_VALUE, 0, 0);

	str = (char *) xv_get(mi, MENU_STRING, NULL);

	if (t != -1) {  /* None */
		cm_strcpy(buf, str);
		cm_strcat(buf, minitem);
	}
	else 
		buf[0] = '\0';

	xv_set(e->duration, PANEL_VALUE, buf, 0);
}

/* ARGSUSED */
static void
set_min(m, mi)
	Menu m;
	Menu_item mi;
{
        Menu_item time_item;
	Menu parent_menu=NULL;

	minitem = (char *) xv_get(mi, MENU_STRING, NULL);
        time_item = (Menu_item)xv_get(m, MENU_PARENT, NULL);
	set_start_hour (parent_menu, time_item);
        minitem = "00";
        
}

/* ARGSUSED */
static void
set_scope(m, mi)
	Menu m;
	Menu_item mi;
{
	Mbeditor *e;

	e = (Mbeditor *) xv_get(m, MENU_CLIENT_DATA);
	xv_set(e->scope, PANEL_VALUE,
		(char *) xv_get(mi, MENU_STRING, NULL), 0);

}
	
static Menu
mb_make_scope_menu(e)
	Mbeditor *e;
{
	Menu scopemenu;

	if (e==NULL) return(NULL);
	scopemenu = menu_create(
		/* MENU_NOTIFY_PROC, set_scope, */
		MENU_CLIENT_DATA, e,
		MENU_ITEM,
			MENU_STRING, "2",
			MENU_VALUE, 2,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "3",
			MENU_VALUE, 3,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "4",
			MENU_VALUE, 4,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "5",
			MENU_VALUE, 5,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "6",
			MENU_VALUE, 3,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "7",
			MENU_VALUE, 7,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "8",
			MENU_VALUE, 8,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "9",
			MENU_VALUE, 9,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "10",
			MENU_VALUE, 10,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "11",
			MENU_VALUE, 11,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "12",
			MENU_VALUE, 12,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "13",
			MENU_VALUE, 13,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING, "14",
			MENU_VALUE, 14,
			MENU_ACTION_PROC, set_scope,
			0,
		MENU_ITEM,
			MENU_STRING,  LGET("forever") ,
			MENU_VALUE, EOT,
			MENU_ACTION_PROC, set_scope,
			0,
		0);
	return(scopemenu);
}

static char *duritem = "00";

/* ARGSUSED */
static void
set_dur(m, mi)
	Menu m;
	Menu_item mi;
{
        Menu_item time_item;
	Menu parent_menu=NULL;
        static void set_duration();

	duritem = (char *) xv_get(mi, MENU_STRING, NULL);
        time_item = (Menu_item)xv_get(m, MENU_PARENT);
	set_duration (parent_menu, time_item);
        duritem = "00";
}

/* ARGSUSED */
static void
set_duration(m, mi)
	Menu m;
	Menu_item mi;
{
	int t;
        char *str;
        char buf[10];
        Calendar *c;
        Browser *b;
        Mbeditor *e;
        Props *p;

        c = (Calendar *) calendar;
        b = (Browser *) c->browser;
        e = (Mbeditor *) b->editor;
	p = (Props *) c->properties;

        str = (char *) xv_get(mi, MENU_STRING, NULL);
        cm_strcpy(buf, str);
        cm_strcat(buf, duritem);
        xv_set(e->duration, PANEL_VALUE, buf, 0);
        t = (int) xv_get(mi, MENU_CLIENT_DATA);
	if (p->default_disp_VAL == hour12)
        	if (t > 11)
                	xv_set(e->minhr, PANEL_VALUE, 1, 0);
        	else      
                	xv_set(e->minhr, PANEL_VALUE, 0, 0);
}

extern Menu
mb_make_duration_menu(e)
	Mbeditor *e;
{
	int i=0, j=0;
	char buf[10];
	char *val;
	Props *p=NULL;
	Menu timemenu;
	Menu minutemenu;
	Menu_item item;
	
	if (e==NULL) return(NULL);

	p = (Props *) calendar->properties;
	timemenu = (Menu) xv_get(e->durationstack, PANEL_ITEM_MENU, 0);
	if (timemenu != NULL) {
	/* space leak: child menu left dangling */
		menu_destroy(timemenu);
	}

	minutemenu = menu_create(
		MENU_CLIENT_DATA, calendar,
		MENU_NOTIFY_PROC, set_dur,
		MENU_ITEM, 
			MENU_STRING, "00",
			MENU_VALUE, 0,
			MENU_ACTION_PROC, set_dur,
			0,
		MENU_ITEM, 
			MENU_STRING, "15",
			MENU_VALUE, 15,
			MENU_ACTION_PROC, set_dur,
			0,
		MENU_ITEM, 
			MENU_STRING, "30",
			MENU_VALUE, 30,
			MENU_ACTION_PROC, set_dur,
			0,
		MENU_ITEM, 
			MENU_STRING, "45",
			MENU_VALUE, 45,
			MENU_ACTION_PROC, set_dur,
			0,
		0);
		
	timemenu = menu_create(
		MENU_CLIENT_DATA, calendar,
		MENU_NOTIFY_PROC, set_duration,
		MENU_NOTIFY_STATUS, XV_ERROR,
		0);

	i = p->begin_slider_VAL;
	j = p->end_slider_VAL;

	for(; i < j; i++) {
		if (p->default_disp_VAL == hour12) {
			if (i > 12)
                       		 sprintf(buf, "%2d:", i-12);
                	else
                       		 if (i == 0)
                               		 cm_strcpy(buf, "12:");
                	else
                       		 sprintf(buf, "%2d:", i);
		}
		else
			sprintf(buf, "%02d", i);
		val = cm_strdup(buf);
		item = menu_create_item(MENU_PULLRIGHT_ITEM,
				val, minutemenu,
				MENU_ACTION_PROC, set_end_hour,
				0);
		menu_set(item, MENU_CLIENT_DATA, i, 0);
		menu_set(timemenu,
				MENU_APPEND_ITEM, item,
				0);
	}
	item = menu_create_item(MENU_STRING, NONE,
					MENU_CLIENT_DATA,  -1,
					MENU_ACTION_PROC, set_end_hour,
					NULL);
	menu_set(timemenu,
			MENU_APPEND_ITEM, item,
		NULL);

	return(timemenu);
}
static void
mb_set_period(m, mi)
	Menu m;
	Menu_item mi;
{
	Mbeditor *e;

	e = (Mbeditor*)xv_get(m, MENU_CLIENT_DATA); 
	e->periodval = (int)xv_get(mi, MENU_VALUE);
	xv_set(e->periodunit, PANEL_LABEL_STRING, 
		(char*)xv_get(mi, MENU_STRING), NULL);
	mb_period_notify(e);
	
}
static Menu
mb_make_period_menu(e)
        Mbeditor *e;
{
        static Menu pmenu;

        if (e==NULL) return(NULL);

        pmenu = menu_create(
                MENU_CLIENT_DATA, e,
                MENU_NOTIFY_PROC, mb_set_period,
                MENU_NOTIFY_STATUS, XV_ERROR,
                MENU_ITEM,
                        MENU_STRING,  LGET("None") ,
                        MENU_VALUE, 0,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Daily") ,
                        MENU_VALUE, 1,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Weekly") ,
                        MENU_VALUE, 2,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Biweekly") ,
                        MENU_VALUE, 3,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Monthly") ,
                        MENU_VALUE, 4,
                        0,
                MENU_ITEM,
                        MENU_STRING,  LGET("Yearly") ,
                        MENU_VALUE, 5,
                        0,
                XV_HELP_DATA, "cm:UnitMenu",
                0);

        return(pmenu);
}
 
	
extern Menu
mb_make_time_menu(e)
	Mbeditor *e;
{
	int i=0, j=0;
	char buf[10];
	char *val;
	Props *p=NULL;
	Menu minutemenu;
        Menu timemenu;
	Menu_item item;
	
	if (e==NULL) return(NULL);

	p = (Props *) calendar->properties;
	timemenu = (Menu) xv_get(e->timestack, PANEL_ITEM_MENU, 0);
	if (timemenu != NULL) {
	/* space leak: child menu left dangling */
		menu_destroy(timemenu);
	}

	minutemenu = menu_create(
		MENU_CLIENT_DATA, calendar,
		MENU_NOTIFY_PROC, set_min,
		MENU_ITEM, 
			MENU_STRING, "00",
			MENU_VALUE, 0,
			MENU_ACTION_PROC, set_min,
			0,
		MENU_ITEM, 
			MENU_STRING, "15",
			MENU_VALUE, 15,
			MENU_ACTION_PROC, set_min,
			0,
		MENU_ITEM, 
			MENU_STRING, "30",
			MENU_VALUE, 30,
			MENU_ACTION_PROC, set_min,
			0,
		MENU_ITEM, 
			MENU_STRING, "45",
			MENU_VALUE, 45,
			MENU_ACTION_PROC, set_min,
			0,
		XV_HELP_DATA, "cm:ApptTime",
		0);
		
	timemenu = menu_create(
		MENU_CLIENT_DATA, calendar,
		MENU_NOTIFY_PROC, set_start_hour,
		MENU_NOTIFY_STATUS, XV_ERROR,
		XV_HELP_DATA, "cm:ApptTime",
		0);

	i = p->begin_slider_VAL;
	j = p->end_slider_VAL;

	for(; i < j; i++) {
		if (p->default_disp_VAL == hour12) {
			if (i > 12)
                       		 sprintf(buf, "%2d:", i-12);
                	else
                        	if (i == 0)
                                	cm_strcpy(buf, "12:");
                	else
                       		 sprintf(buf, "%2d:", i);	
		}
		else
			sprintf(buf, "%02d", i);
		val = cm_strdup(buf);
		item = menu_create_item(MENU_PULLRIGHT_ITEM,
				val, minutemenu,
				MENU_ACTION_PROC, set_start_hour,
				0);
		menu_set(item, MENU_CLIENT_DATA, i, 0);
		menu_set(timemenu,
				MENU_APPEND_ITEM, item,
				0);
	}
	item = menu_create_item( MENU_STRING,  LGET("None") ,
					MENU_CLIENT_DATA,  -1,
					MENU_ACTION_PROC, set_start_hour,
				NULL);
	menu_set(timemenu,
			MENU_APPEND_ITEM, item,
		NULL);

	item = menu_create_item( MENU_STRING,  LGET("All Day") ,
                                        MENU_CLIENT_DATA,  -2,
                                        MENU_ACTION_PROC, set_start_hour,
                                NULL);
        menu_set(timemenu,
                        MENU_APPEND_ITEM, item,
                NULL);

	return(timemenu);
}
extern void
mb_hide_ampm(c)
        Calendar *c;
{
        Props *p = (Props*)c->properties;
        Browser *b = (Browser*)c->browser;
        Mbeditor *mbe;

	if (b == NULL || b->frame == NULL)
		return;

	mbe = (Mbeditor*)b->editor;
        if (mbe == NULL || mbe->frame == NULL)
                return;

        if (p->default_disp_VAL == hour24) {
                xv_set(mbe->ampm, XV_SHOW, FALSE, NULL);
                xv_set(mbe->minhr, XV_SHOW, FALSE, NULL);
                xv_set(mbe->time, PANEL_VALUE_DISPLAY_LENGTH, 5, NULL);
                xv_set(mbe->duration, PANEL_VALUE_DISPLAY_LENGTH, 5, NULL);
        }
        else {
                xv_set(mbe->ampm, XV_SHOW, TRUE, NULL);
                xv_set(mbe->minhr, XV_SHOW, TRUE, NULL);
                xv_set(mbe->time, PANEL_VALUE_DISPLAY_LENGTH, 6, NULL);
                xv_set(mbe->duration, PANEL_VALUE_DISPLAY_LENGTH, 6, NULL);
        }
}

extern void
make_mbeditor(c)
	Calendar *c;
{
	int x_gap, y_gap, i;
	char *t;
	Font_string_dims dims;
	struct pr_size size1, size2, size3, size4, size5, size6;
	Xv_Font	pf;
	Rect *rect;
	int wd, tmp = 0;
	Mbeditor *e;
	int old_win_row_gap;
	Browser *b = (Browser*)c->browser;
	Props *p = (Props*)c->properties;
	int col_setting, max_wid, minhr_wid, ampm_wid, pfdef_wid, pvdl;

	e = (Mbeditor *) ckalloc(sizeof(Mbeditor));
	e->datefield = ckalloc(sizeof(DateField));
	b->editor = (caddr_t) e;

	pf = xv_get(c->frame, XV_FONT);
#ifdef OW_I18N
        if ( strcmp("C", (char *)xv_get(calendar->frame, XV_LC_DISPLAY_LANG)) ) {
                pfdef_wid             = xv_get(pf, FONT_COLUMN_WIDTH);
        } else {    /* in C locale */
                pfdef_wid = (int)xv_get(pf, FONT_DEFAULT_CHAR_WIDTH);
        }
#else
        pfdef_wid = (int)xv_get(pf, FONT_DEFAULT_CHAR_WIDTH);
#endif

	e->frame = xv_create(b->frame, FRAME_CMD,
		FRAME_SHOW_LABEL, TRUE,
		FRAME_CMD_PUSHPIN_IN, TRUE,
		FRAME_SHOW_FOOTER, TRUE,
		XV_LABEL,  LGET("CM Browser editor") ,
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		FRAME_DONE_PROC, mb_done_proc,		
		XV_HELP_DATA, "cm:EdFrame",
		0);
        e->panel = xv_get(e->frame, FRAME_CMD_PANEL);
	xv_set(e->panel,
		WIN_X, 0,
		WIN_Y, 0,
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		XV_HELP_DATA, "cm:EdPanel",
		0);

	t =  MGET("Date:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size1.x = dims.width;
	size1.y = dims.height;
	t =  MGET("Start:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size2.x = dims.width;
	size2.y = dims.height;
	t =  MGET("End:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size3.x = dims.width;
	size3.y = dims.height;
	t =  MGET("What:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size4.x = dims.width;
	size4.y = dims.height;
	t =  MGET("Repeat:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size5.x = dims.width;
	size5.y = dims.height;
	t =  MGET("For:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size6.x = dims.width;
	size6.y = dims.height;

	wd = max(max(max(max(max(size1.x, size2.x), size3.x), size4.x), 
			size5.x), size6.x) + c->view->outside_margin;
	x_gap = 10;

	old_win_row_gap = xv_get(e->panel, WIN_ROW_GAP);
        xv_set(e->panel, WIN_ROW_GAP, 0, NULL);
	t =  MGET("Date:") ;
	e->datestr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size1.x,
		XV_Y, xv_row(e->panel, 1),
		XV_HELP_DATA, "cm:DateField",
		0);
	e->date = xv_create(e->panel, PANEL_TEXT,
		XV_SHOW, TRUE,
		PANEL_READ_ONLY, /* TRUE, */ FALSE,
		XV_X, (int)xv_get(e->datestr, XV_X) + size1.x + x_gap,
		XV_Y, xv_get(e->datestr, XV_Y),
		PANEL_NOTIFY_STRING, "\n\r\t",
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_NOTIFY_PROC, date_notify,
		XV_HELP_DATA, "cm:DateField",
		0);
	create_datelabel(e->panel, xv_get(e->date, XV_X),
                         c->fonts->lucida9, e->datefield);
	set_date_labels(e->datefield, p->ordering_VAL, p->separator_VAL);
	xv_set(e->panel, WIN_ROW_GAP, old_win_row_gap, NULL);

	t =  MGET(" Start:") ;
	e->timestr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size2.x - 2,
		XV_Y, xv_row(e->panel, 2),
		XV_HELP_DATA, "cm:ApptTime",
		0);
	e->timestack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(e->date, XV_X),
		XV_Y, xv_row (e->panel, 2),
		XV_HELP_DATA, "cm:ApptTime",
		0);

	xv_set(e->timestack, PANEL_ITEM_MENU, mb_make_time_menu(e), 0);

	rect = (Rect *) xv_get(e->timestack, PANEL_ITEM_RECT);
	e->time = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 6,
		XV_SHOW, TRUE,
		XV_X, xv_get(e->timestack, XV_X) + 
			rect->r_width + x_gap,
		XV_Y, xv_row(e->panel, 2),
		XV_HELP_DATA, "cm:ApptTime",
		0);
	rect = (Rect *) xv_get(e->time, PANEL_ITEM_RECT);
	e->ampm = xv_create(e->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS,  MGET(" AM ") ,  MGET(" PM ") , 0,
		XV_X, xv_get(e->time, XV_X) +
			rect->r_width + x_gap,
		XV_Y, xv_row(e->panel, 2),
		XV_HELP_DATA, "cm:ApptTimeUnit",
		0);

	t =  MGET("End:") ;
	e->durstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size3.x,
		XV_Y, xv_row(e->panel, 3),
		XV_HELP_DATA, "cm:ApptDuration",
        	0);
	e->durationstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(e->timestack, XV_X),
		XV_Y, xv_row(e->panel, 3),
		XV_HELP_DATA, "cm:ApptDuration",
		0);

	/*add_duration_strings(p);*/
	xv_set(e->durationstack, PANEL_ITEM_MENU, mb_make_duration_menu(e), 0);

	e->duration = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 6,
		XV_X, xv_get(e->time, XV_X),
		XV_Y, xv_row(e->panel, 3),
		XV_HELP_DATA, "cm:ApptDuration",
		0);
        e->minhr = xv_create(e->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS,  MGET(" AM ") , MGET(" PM ") , 0,
		XV_X, xv_get(e->ampm, XV_X),
		XV_Y, xv_row(e->panel, 3),
		XV_HELP_DATA, "cm:ApptDurationUnit",
         	0);

	mb_hide_ampm(c);

	ampm_wid = xv_get(e->ampm, XV_X) + xv_get(e->ampm, XV_WIDTH);
	minhr_wid = xv_get(e->minhr, XV_X) + xv_get(e->minhr, XV_WIDTH);
	if (ampm_wid > minhr_wid) {
		max_wid = ampm_wid - xv_get(e->timestack, XV_X);
		col_setting = ampm_wid + 20;
	}
	else {
		max_wid = minhr_wid - xv_get(e->timestack, XV_X);
		col_setting = minhr_wid + 20;
	}
	pvdl = (double)max_wid/pfdef_wid+1;
                
	xv_set(e->date, PANEL_VALUE_DISPLAY_LENGTH, pvdl, NULL);

	t =  MGET("What:") ;
	e->whatstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size4.x,
		XV_Y, xv_row(e->panel, 4),
		XV_HELP_DATA, "cm:WhatField",
		0);
	y_gap = 4;
	e->what[0].item = xv_create(e->panel, PANEL_TEXT,
			XV_WIDTH, max_wid,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->date, XV_X),
			XV_Y, xv_get(e->whatstr, XV_Y),
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[1].item = xv_create(e->panel, PANEL_TEXT,
			XV_WIDTH, max_wid,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->date, XV_X),
			XV_Y, xv_get(e->what[0].item, XV_Y) +
				xv_get(e->what[0].item, XV_HEIGHT) + y_gap,
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[2].item = xv_create(e->panel, PANEL_TEXT,
			XV_WIDTH, max_wid,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->date, XV_X),
			XV_Y, xv_get(e->what[1].item, XV_Y) + 
				xv_get(e->what[1].item, XV_HEIGHT) + y_gap,
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[3].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->date, XV_X),
			XV_Y, xv_get(e->what[2].item, XV_Y) +
				xv_get(e->what[2].item, XV_HEIGHT) + y_gap,
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[4].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_SHOW,    FALSE,
			XV_X, xv_get(e->date, XV_X),
			XV_Y, xv_get(e->what[3].item, XV_Y) + 
				xv_get(e->what[3].item, XV_HEIGHT) + y_gap,
			XV_HELP_DATA, "cm:WhatField",
			0);

	for (i=0; i<5; i++) 
		e->what[i].itemval[0] = NULL;
	xv_set(e->panel, PANEL_DEFAULT_ITEM, e->what[0].item, NULL);

	t =  MGET("Repeat:") ;
	e->periodstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t, 
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size5.x,
		XV_Y, xv_get(e->what[3].item, XV_Y) + 
			2*xv_get(e->what[3].item, XV_HEIGHT),
		XV_HELP_DATA, "cm:RepeatStyle",
         	0);
        e->periodstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		PANEL_ITEM_MENU, mb_make_period_menu(e),
		PANEL_VALUE, periodstr[(int)e->periodval],
		XV_X, xv_get(e->timestack, XV_X),
		XV_Y, xv_get(e->periodstr, XV_Y),
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:RepeatStyle",
		0);
	e->periodunit = xv_create(e->panel, PANEL_MESSAGE,
                PANEL_VALUE_DISPLAY_LENGTH, 4,
                XV_X, xv_get(e->time, XV_X),
		XV_Y, xv_get(e->periodstr, XV_Y),
		PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:BeepUnit",
                 0);
	t =  MGET("For:") ;
	e->scopestr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t, 
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size6.x,
		XV_Y, xv_get(e->periodstr, XV_Y) +
			 2*xv_get(e->periodstr, XV_HEIGHT),
		XV_HELP_DATA, "cm:RepeatTimes",
         	0);
	e->scopestack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
                XV_X, xv_get(e->periodstack, XV_X),
                XV_Y, xv_get(e->scopestr, XV_Y),
                PANEL_ITEM_MENU, mb_make_scope_menu(e),
		XV_HELP_DATA, "cm:RepeatTimes",
                0);
	rect = (Rect *) xv_get(e->scopestack, PANEL_ITEM_RECT, 0);
	e->scope = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 8,
		XV_X, xv_get(e->periodunit, XV_X),
		XV_Y, xv_get(e->scopestr, XV_Y),
		XV_HELP_DATA, "cm:RepeatTimes",
		0);

	rect = (Rect *) xv_get(e->scope, PANEL_ITEM_RECT, 0);
	e->scopeunit = xv_create(e->panel, PANEL_MESSAGE,
/*              PANEL_LABEL_STRING,  LGET("days") ,  */
                PANEL_LABEL_BOLD, TRUE,
                XV_X, xv_get(e->scope, XV_X) + rect->r_width + 2,
		XV_Y, xv_get(e->scopestr, XV_Y),
		XV_HELP_DATA, "cm:RepeatTimes",
                0);

        y_gap = 9;

	e->apptbox = (Panel_item) xv_create(e->panel, PANEL_LIST,
		PANEL_LIST_DISPLAY_ROWS,	4, 
		PANEL_LIST_WIDTH,    26* pfdef_wid,
		XV_X,	col_setting,	
      		XV_Y,		(int)xv_get(e->date, XV_Y) - y_gap,
		PANEL_CHOOSE_NONE,	TRUE,
		PANEL_NOTIFY_PROC,	listbox_notify, 
		PANEL_ITEM_MENU,	(Menu)menu_create(NULL),
		PANEL_CLIENT_DATA, c,
		PANEL_LIST_TITLE,  MGET("          Appointments") ,
		XV_HELP_DATA,		"cm:BrAppointmentList",
		0);

	e->calbox = (Panel_item) xv_create(e->panel, PANEL_LIST,
		PANEL_LIST_DISPLAY_ROWS,	4, 
		PANEL_LIST_WIDTH, 26* pfdef_wid,	
		XV_X,	xv_get(e->apptbox, XV_X),
      		XV_Y,	xv_get(e->apptbox, XV_Y) +
			xv_get(e->apptbox, XV_HEIGHT) + y_gap,
		PANEL_CHOOSE_ONE,		FALSE,
		PANEL_CHOOSE_NONE,		TRUE,
		PANEL_ITEM_MENU,		(Menu)menu_create(NULL),
		PANEL_CLIENT_DATA,		 c,
		PANEL_LIST_TITLE, 		 MGET("Calendars   Insert Access") ,
		XV_HELP_DATA,			"cm:CalList",
		0);
	e->appt_type = xv_create(e->panel, PANEL_CHOICE,
                PANEL_CHOICE_STRINGS,  LGET(" Appt ") ,  LGET(" ToDo ") , 0,
                PANEL_VALUE, 0,
		XV_X, xv_get(e->calbox, XV_X),
		XV_Y, xv_get(e->calbox, XV_Y) + 
			 xv_get(e->calbox, XV_HEIGHT) + y_gap,
		PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:BrApptTodoToggle",
                0);

	e->insert_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET("  Insert  ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, mb_insert_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:mbInButton",
		0);

	e->delete_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Delete ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, mb_delete_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:mbDelButton",
		0);

	e->change_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Change ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, mb_change_proc, 
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:mbChButton",
		0);

	e->clear_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Clear ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, mb_clear_proc, 
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:EdClearButton",
		0);

	i = xv_get(e->apptbox, XV_X) + xv_get(e->apptbox, XV_WIDTH);
	if (tmp < i) 
		tmp = i;
	i = xv_get(e->clear_button, XV_X) + 
			xv_get(e->clear_button, XV_WIDTH);
	if (tmp < i) 
		tmp = i;
	xv_set(e->panel, XV_WIDTH, tmp + 8, NULL);

	ds_center_items(e->panel, 11, e->insert_button, e->delete_button, 
			e->change_button, e->clear_button, NULL);

	xv_set(e->panel, XV_HEIGHT,
		 xv_get(e->insert_button, XV_Y) + 
		xv_get(e->insert_button, XV_HEIGHT), NULL);

	i = (int)xv_get(e->clear_button, XV_X) +
                 (int)xv_get(e->clear_button, XV_WIDTH);
        if (i > (int)xv_get(e->panel, XV_WIDTH)) {
                xv_set(e->panel, XV_WIDTH, i+10, NULL);
		xv_set(e->calbox, PANEL_LIST_WIDTH, 
                        i - xv_get(e->calbox, XV_X) - 10,
                        NULL);
		xv_set(e->apptbox, PANEL_LIST_WIDTH,
                        i - xv_get(e->apptbox, XV_X) - 10,
                        NULL);
	}

	window_fit(e->frame); 
	mb_set_defaults(e);
	ds_position_popup(b->frame, e->frame, DS_POPUP_LOR);
	xv_set(e->frame, XV_SHOW, TRUE, NULL);
}

extern void
reset_values(b)
	Browser *b;
{
        int  hr, end_hr;
	Mbeditor *e = (Mbeditor*)b->editor;
	Props *p = (Props*)calendar->properties;
 
	if (e == NULL) {
		format_date2(b->begin_hr_tick, Order_MDY, 
				Separator_Slash, b->dateval);
		hr = hour(b->begin_hr_tick);
		b->ampmval = b->minhrval = false;
		b->timeval[0] = '\0';
		b->durval[0] = '\0';

		if (hr >= 12)
			b->ampmval = b->minhrval = true;
		end_hr = hr+1;
		if (p->default_disp_VAL == hour12) {
			if (!adjust_hour(&hr))
				b->ampmval = true;
			sprintf(b->timeval, "%d:00", hr);
			if (!adjust_hour(&end_hr))
                        	b->minhrval = true;
			sprintf(b->durval, "%d:00", end_hr);
		}
		else {
			sprintf(b->timeval, "%02d00", hr);
			if (end_hr >= 24) end_hr -= 24;
			sprintf(b->durval, "%02d00", end_hr);
		}

		b->whatval[0][0] ='\0';
		b->whatval[1][0] ='\0';
		b->whatval[2][0] ='\0';
		b->whatval[3][0] ='\0';
		return;
	}

	format_date2(b->begin_hr_tick, Order_MDY, 
			Separator_Slash, e->dateval);
	hr = hour(b->begin_hr_tick);
	e->ampmval = e->minhrval = false;
	e->timeval[0] = '\0';
	e->durval[0] = '\0';
	end_hr = hr+1;
	if (p->default_disp_VAL == hour12) {
		if (!adjust_hour(&hr))
			e->ampmval = true;
		sprintf(e->timeval, "%d:00", hr);
		if (!adjust_hour(&end_hr))
			e->minhrval = true;
		sprintf(e->durval, "%d:00", end_hr);
	}
	else {
		sprintf(e->timeval, "%02d00", hr);
		if (end_hr >= 24) end_hr -= 24;
		sprintf(e->durval, "%02d00", end_hr);
	}

	e->what[0].itemval[0] ='\0';
	e->what[1].itemval[0] ='\0';
	e->what[2].itemval[0] ='\0';
	e->what[3].itemval[0] ='\0';
	
}
extern void 
backup_values(b) 
	Browser *b;
{
	int i;
	char *val;
	Calendar *c = calendar;
	Mbeditor *d = (Mbeditor*)b->editor;
	Props *p = (Props*)c->properties;

	if (!mbe_showing(d)) {
		if (b != NULL)
			reset_values(b);
		return;
	}

	for (i=0; i<5; i++) {
		cm_strcpy(d->what[i].itemval, 
		(char *) xv_get(d->what[i].item, PANEL_VALUE));
	}

	cm_strcpy(d->dateval, (char *) get_date_str(p, d->date));

	cm_strcpy(d->timeval, (char *) xv_get(d->time, PANEL_VALUE));

	d->ampmval = (int) xv_get(d->ampm, PANEL_VALUE);

	cm_strcpy(d->durval, (char *) xv_get(d->duration, PANEL_VALUE));

	d->minhrval = (int) xv_get(d->minhr, PANEL_VALUE);

	d->periodval = periodstr_to_int((char*)xv_get(d->periodunit, PANEL_LABEL_STRING));
	val = (char *) xv_get(d->scope, PANEL_VALUE);
	if (d->scopeval != NULL) free(d->scopeval);
	d->scopeval = cm_strdup(val);
/* SCRIPTS
	val = (char *) xv_get(d->unixcmd, PANEL_VALUE);
	if (d->unixcmdval != NULL) free(d->unixcmdval);
	d->unixcmdval = cm_strdup(val);
*/
}

static void
mb_period_notify(d)
	Mbeditor *d;
{
	switch((int)d->periodval) {
		case single:
/*			xv_set(d->scope, PANEL_VALUE, "0", NULL); */
			xv_set(d->scope, PANEL_INACTIVE, TRUE, 0);
			xv_set(d->scopestr, PANEL_INACTIVE, TRUE, 0);
			xv_set(d->scopestack, PANEL_INACTIVE, TRUE, 0);
			xv_set(d->scopeunit, PANEL_INACTIVE, TRUE, 0);
			break;
		default:
/*			xv_set(d->scope, PANEL_VALUE,  LGET("forever") , NULL); */
			xv_set(d->scope, PANEL_INACTIVE, FALSE, 0);
			xv_set(d->scopestr, PANEL_INACTIVE, FALSE, 0);
			xv_set(d->scopestack, PANEL_INACTIVE, FALSE, 0);
			xv_set(d->scopeunit, PANEL_INACTIVE, FALSE, 0);
			break;
	}
	xv_set(d->scope, PANEL_VALUE, repeatval[(int)d->periodval], 0);
	xv_set(d->scopeunit, PANEL_LABEL_STRING, repeatstr[(int)d->periodval], 0);
}
static Boolean
has_access(list, access, username, name_no_host)
        Access_Entry   *list;
        int            access;
        char            *username, *name_no_host;
{
 
        while (list != NULL) {
                if (strcmp(list->who, username) == 0 ||
			strcmp(list->who, name_no_host) == 0 ||
                        strcmp(list->who, WORLD) == 0)
                        if (list->access_type & access)
                                return true;
                list = list->next;
        }
        return false;
}
#define STR_LEN 20

static void
m_add_entry_to_box(box, font, name, str, index)
        Panel_item      box;
        Xv_Font         font;
        char    *name, *str;
        int      index;
{
	char    access_entry[LISTENTRYLEN];
        int     i;

        access_entry[0] = '\0';
        strncpy (access_entry, name, STR_LEN);
        access_entry[STR_LEN] = '\0';
        for (i = cm_strlen(access_entry); i <= STR_LEN; i++)
                access_entry[i] = ' ';
        access_entry[i] = '\0';
        cm_strcat (access_entry, str);
        /* must cm_strdup(name) cuz is actually toolkit memory and we're
        storing it here as client data and the name could potentially
        get deleted from toolkit. We free it when the list gets flushed.*/
        list_add_entry_font(box, access_entry, cm_strdup(name), index,
                                font, TRUE);
}

extern void
add_to_calbox(c, name)
	Calendar *c;
	char *name;
{
	Browser *b = (Browser*)c->browser;
	Mbeditor *e = (Mbeditor*)b->editor;
	int row, vers;
	Access_Entry    *list = NULL;
	char *name_no_host, *host;
	extern void destroy_access_list();
	Stat stat;
	Xv_Font font = c->fonts->fixed12;

	row = xv_get(e->calbox, PANEL_LIST_NROWS);
	if (strcmp(c->user, name) == 0) {
		m_add_entry_to_box(e->calbox, font, name, MGET("Y"), row);
		list_entry_select_n(e->calbox, row++);
		return;
	}
	stat = table_get_access(name, &list);

	/* check to see if backend version is incompatible */
	if (stat == status_ok && list == NULL) {
		host = str_to_host(name);
		vers = table_version(host);
                free(host);
		if (vers < CM_VERSION) {
			m_add_entry_to_box(e->calbox, font, name,
                                MGET("?") , row);
			list_entry_select_n(e->calbox, row);
			return;
		}
	}
	name_no_host = (char*)str_to_name(c->user);
	if (has_access(list, access_write, c->user, name_no_host)) {
		m_add_entry_to_box(e->calbox, font, name, 
				MGET("Y"), row);
		list_entry_select_n(e->calbox, row);
	}
	else
		m_add_entry_to_box(e->calbox, font, name,  
				MGET("N") , row);
	free(name_no_host); 
	destroy_access_list(list);
}

static void
mb_listbox_action(c, row)
	Calendar *c; 
	int row;
{
	char buf[WHAT_LEN+1];
	Appt *a=NULL;
	Browser *b = (Browser *)c->browser;
	Mbeditor *e = (Mbeditor *)b->editor;
	Props *p = (Props *)c->properties;
	int h, i;
	int ampm = 0, num_names=0, mn;
	Lines *lines=NULL, *headlines= NULL;
	struct apptowners *ao=NULL, *aolist=NULL;

	/* get item selected and get names to add to cal box */
	aolist = (struct apptowners*)xv_get(e->apptbox, 
		PANEL_LIST_CLIENT_DATA, row);
	for (ao = aolist; ao != NULL; ao=ao->next) {
		add_to_calbox(c, ao->name);
		num_names++;
	}
	if(aolist->uid == NULL || aolist->uid->appt_id.tick == EOT) {
		mb_set_defaults(e);
		return;
	}
	
	if (mbca != NULL) 
		destroy_appt(mbca);

	table_lookup(aolist->name, aolist->uid, &a); 

	mbca = a;
	if (a == NULL) {
		mb_set_defaults(e); 
                return;
	}

	/* may be more than one author for multiple appts */
	if (num_names == 1) {  
		sprintf(buf,  MGET("Author: %s") , a->author);
		xv_set(e->frame, FRAME_LEFT_FOOTER, buf, 0);
	}

	i=0;
	headlines = lines = text_to_lines(a->what, 5);
	for (i=0; i<5; i++) {
		if (lines != NULL) {
			if (lines->s != NULL) {
				sprintf(e->what[i].itemval, "%s", lines->s);
				xv_set(e->what[i].item, PANEL_VALUE, e->what[i].itemval, 0);
			}
			lines = lines->next;
		}
		else {
			xv_set(e->what[i].item, PANEL_VALUE, "", 0);
		}
	}
	destroy_lines(headlines); headlines=NULL;

	/* set up time values */
	h = hour(aolist->uid->appt_id.tick);
	mn = minute(aolist->uid->appt_id.tick);
	if (p->default_disp_VAL == hour12) {
		if (!adjust_hour(&h)) 
			ampm=1;
		sprintf(buf, "%2d:%02d", h, mn);
		xv_set(e->ampm, PANEL_VALUE, ampm, 0);
	}
	else
		sprintf(buf, "%02d%02d", h, mn);

	if (!a->tag->showtime || magic_time(a->appt_id.tick)) {
		xv_set(e->time, PANEL_VALUE, "", 0);
		xv_set(e->duration, PANEL_VALUE, "", 0);
	}
	else {
		xv_set(e->time, PANEL_VALUE, buf, 0);
		decompose_duration(c, a);
	}
	xv_set(e->periodunit, PANEL_LABEL_STRING, 
		periodstr[(int)a->period.period], 0);
	xv_set(e->scopeunit, PANEL_LABEL_STRING, 
		repeatstr[(int)a->period.period], 0);
	e->periodval = a->period.period;
	(void) mb_period_notify(e); 

	if(a->ntimes == EOT) 
		xv_set(e->scope, PANEL_VALUE,  LGET("forever") , 0);
	else {
		switch(a->ntimes) {
		case 0:
			xv_set(e->scope, PANEL_VALUE, "", 0);
			break;
		default:
			sprintf(buf, "%d", a->ntimes);
			xv_set(e->scope, PANEL_VALUE, buf, 0);
			break;
		}
	}
	if (a->tag->tag == toDo)
		xv_set(e->appt_type, PANEL_VALUE, 1, NULL);
	else
		xv_set(e->appt_type, PANEL_VALUE, 0, NULL);

	set_date_on_panel(a->appt_id.tick, e->date, 
		p->ordering_VAL, p->separator_VAL);
}
static void
failed_msg(mbe, name, op)
	Mbeditor *mbe;
	char *name;
	Editor_op op;
{
	char buf[MAXNAMELEN];

	switch ((Editor_op)op) {
		case DELETION:
			fprintf(stderr,  EGET("CM: DELETION failed for calendar '%s'\n") , name);
			sprintf(buf, 
			 EGET("See Console For Calendars That Failed DELETION") );
			break;
		case INSERTION:
			fprintf(stderr,  EGET("CM: INSERTION failed for calendar '%s'\n") , name);
			sprintf(buf, 
			 EGET("See Console For Calendars That Failed INSERTION") );
			break;
		case CHANGE:
			fprintf(stderr,  EGET("CM: CHANGE failed for calendar '%s'\n") , name);
			sprintf(buf, 
			 EGET("See Console For Calendars That Failed CHANGE") );
			break;

	}
	xv_set(mbe->frame, FRAME_LEFT_FOOTER, buf, NULL);
}
extern void
mb_add_index(start, end)
	int start, end;
{
	struct drawind *ptr, *index_ptr;

	/* indexes out of visible range */
	if (start == -1 || end == -1)
		return;
	/* dont allow duplicates to minimize repainting */
	for(ptr = index_list; ptr != NULL; ptr = ptr->next) {
		if (start == ptr->start && end == ptr->end)
			return;
        }
	index_ptr = (struct drawind*)ckalloc(sizeof(struct drawind));
	index_ptr->start = start;
	index_ptr->end = end;
	index_ptr->next = NULL;

	if (index_list == NULL) {
		index_list = index_ptr;
		return;
	}
	ptr = index_list;
	while(ptr->next != NULL) {
                ptr = ptr->next;
        }
        ptr->next = index_ptr;
}
extern void
mb_redisplay(b)
	Browser *b;
{
	struct drawind *ind, *save;

	ind = index_list;
	while (ind != NULL) {
		(void)mb_draw_appts(b, ind->start, ind->end);
		save = ind;
		ind = ind->next;
		free(save);
	}
	(void)mb_draw_chartgrid(b);
}
static void
cleanup(list, list2)
	Abb_Appt *list, *list2;
{
	destroy_abbrev_appt(list);
	destroy_abbrev_appt(list2);
}
static void
update_display(b, p, refresh_cm, addit)
	Browser *b;
	Appt *p;
	Boolean refresh_cm, addit;
{
	int start_ind, end_ind;

	/* update current calendar */
	if (refresh_cm && showing(p->appt_id.tick)) 
		(void)add_interest (p->appt_id.tick);
	/* update browser */
	if (showing_browser(b, p->appt_id.tick)) {
		xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, addit, NULL);
		(void)mb_update_segs(b, p->appt_id.tick, p->duration, 
				&start_ind, &end_ind);
		(void)mb_add_index(start_ind, end_ind);
	}
}
static Boolean
do_delete(c, alert_res, name, cm_rpc_stat, br_rpc_stat)
	Calendar *c;
	int alert_res;
	char *name;
        Boolean *cm_rpc_stat, *br_rpc_stat;
{
	Browser *b = (Browser*)c->browser;
	Mbeditor *e = (Mbeditor *) b->editor;
	Appt *p = NULL;
	Abb_Appt  *list=NULL, *brlist=NULL;
	Boolean delete_ok = false, refresh_cm = false;
	Uid uid;
	Stat st;

	if (xv_get(c->frame, XV_SHOW) && 
			strcmp(name, c->view->current_calendar) == 0) 
			refresh_cm = true;
	if(mbca != NULL && mbca->appt_id.tick != EOT) {
		uid.appt_id = mbca->appt_id;
		uid.next = NULL;
		if (mbca->period.period == single) {
			if ((st = table_delete(name, &uid, &p)) != status_ok) { 
				if (st == status_denied) {
					failed_msg(e, name, DELETION);
                			notice_prompt(e->frame, (Event *)NULL,
                    				NOTICE_MESSAGE_STRINGS,
                     				MGET("You Do Not Have Delete Access to Calendar:"),
						name,
                    				0,
                    				NOTICE_BUTTON_YES,  
							LGET("Continue") ,
                    				NULL);
					return delete_ok;
				}
			}
			if (p == NULL) {
				failed_msg(e, name, DELETION);
				return delete_ok;
			}
			delete_ok = true;
			update_display(b, p, refresh_cm, false);
		}
		/* delete all in repeating series */
		else if (alert_res ==  NOTICE_NO) {
			setup_redisplay_lists(name, c, mbca, true,
				 refresh_cm, &list, &brlist, cm_rpc_stat,
				br_rpc_stat);
			if ((st = table_delete(name, &uid, &p)) != status_ok) {
				if (st == status_denied) {
					failed_msg(e, name, DELETION);
                			notice_prompt(e->frame, (Event *)NULL,
                    				NOTICE_MESSAGE_STRINGS,
                     				MGET("You Do Not Have Delete Access to Calendar:"),
						name,
                    				0,
                    				NOTICE_BUTTON_YES,  
							LGET("Continue") ,
                    				NULL);
					cleanup(list, brlist);
					return delete_ok;
				}
                        }
			if (p == NULL) {
				failed_msg(e, name, DELETION);
				cleanup(list, brlist);
				return delete_ok;
			}
			delete_ok = true;
			/* update cm and browser */
			update_redisplay_lists(c, list, brlist, false);
                }
		/* delete one in a series */
		else if (alert_res == NOTICE_YES) {
			if ((st = table_delete_instance(name, &uid, &p)) 
					!= status_ok) {
				if (st == status_denied) {
					failed_msg(e, name, DELETION); 
                			notice_prompt(e->frame, (Event *)NULL,
                    				NOTICE_MESSAGE_STRINGS,
                     				MGET("You Do Not Have Delete Access to Calendar:"),
						name,
                    				0,
                    				NOTICE_BUTTON_YES,  
							LGET("Continue") ,
                    				NULL);
					return delete_ok;
				}
			}
			if (p == NULL) {
				failed_msg(e, name, DELETION); 
				return delete_ok;
			}
			update_display(b, p, refresh_cm, false);
			delete_ok = true;
		}
		if (p != NULL)
			destroy_appt(p);
	}

	return delete_ok;
}
/* ARGSUSED */
extern void
mb_add_times(table, name, row)
        Panel_item table;
        char *name;
        int row;
{
	Appt        *list, *a;
        Calendar      *c;
        Mbeditor      *e;
        Browser      *b;
        Range   range;
	static void add_to_apptbox();
	Lines *lines=NULL;
	char *buf;

        c = (Calendar*)xv_get(table, PANEL_CLIENT_DATA);
        b = (Browser*)c->browser;
        e = (Mbeditor*)b->editor;

        range.key1 = b->begin_day_tick;
        range.key2 = b->end_hr_tick;
        range.next = NULL;
        table_lookup_range(name, &range, &list);
        for(a = list; a != NULL && a->appt_id.tick < range.key2; 
			a = a->next) {
		if (a->appt_id.tick+1 <= b->end_hr_tick &&
			(a->appt_id.tick+a->duration-1) >= b->begin_hr_tick) {
			lines = text_to_lines(a->what,1);
			if (lines != NULL && lines->s != NULL) {
				buf = (char *) ckalloc(cm_strlen(lines->s) + 18); 
				destroy_lines(lines); lines = NULL;
			}
			else 
				buf = (char *) ckalloc(15); 
			add_to_apptbox(e, a, name, buf);
		}
        }
        destroy_appt(list);

}
static void
rm_name_from_aolist(box, aolist, ao, row)
	Panel_item box;
	struct apptowners **aolist, *ao;
	int row;
{
	if (ao->prev != NULL)
		(ao->prev)->next = ao->next;
	else {
		*aolist = ao->next;
		xv_set(box, PANEL_LIST_CLIENT_DATA, row, *aolist, NULL);
	}
	if (ao->next != NULL)
		(ao->next)->prev = ao->prev;
	free(ao->name);
	free(ao->uid);
	free (ao);
	if (*aolist == NULL)
		xv_set(box, PANEL_LIST_CLIENT_DATA, row, 0, NULL);
}
extern void
mbe_fillup_calbox(c)
	Calendar *c;
{
	int i;
	char *name;
	Browser *b = (Browser*)c->browser;
	Mbeditor *e;

	if (b == NULL) return;
	e = (Mbeditor*)b->editor;
	if (e == NULL) return;
	list_cd_flush(e->calbox);
        i = xv_get(b->box, PANEL_LIST_FIRST_SELECTED);
        while (i != -1) {
                name = (char*)xv_get(b->box, PANEL_LIST_STRING, i);
                add_to_calbox(c, name);
                i = xv_get(b->box, PANEL_LIST_NEXT_SELECTED, i);
        }
}

#define NOTICE_CANCEL 69

/* ARGSUSED */
static Notify_value
mb_delete_proc(item, event)
        Panel_item item;
        Event *event;
{
        Calendar *c;
	Mbeditor *e;
	Editor *ed;
	Browser  *b;
        int     row = -1, i = 0, alert_res = 1;
	struct apptowners *ao, *aolist;
	char *entry_string, *name;
	Boolean delete_ok = false, cm_rpc_stat = false, br_rpc_stat = false;

	c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
        b = (Browser *)c->browser;
	e = (Mbeditor*)b->editor;
	ed = (Editor*)c->editor;
	interest_list = NULL; index_list = NULL;

	if ((row = xv_get(e->apptbox, PANEL_LIST_FIRST_SELECTED)) == -1) {
		notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     MGET("Select an Appointment and DELETE again.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
        	return(NOTIFY_DONE);
	} 
	if ((i = xv_get(e->calbox, PANEL_LIST_FIRST_SELECTED)) == -1) {
                notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     MGET("No Calendars Specifed for Deletion.\nSelect Calendars in Browser.\nThen highlight in Calendar List.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
                return(NOTIFY_DONE);
	}

	if (( aolist = (struct apptowners*)xv_get(e->apptbox, PANEL_LIST_CLIENT_DATA, row)) 
		== NULL)
		return NOTIFY_DONE;
	
	ao = aolist;
	if (ao->uid != NULL && ao->uid->appt_id.tick != EOT) {
		if (mbca != NULL) destroy_appt(mbca);
		table_lookup(ao->name, ao->uid, &mbca);
	}
	if (mbca != NULL && mbca->appt_id.tick != EOT && mbca->period.period != single) {
		entry_string =  (char*)xv_get(e->apptbox, 
			PANEL_LIST_STRING, row);
		alert_res = notice_prompt (e->frame, (Event *)NULL,
			NOTICE_MESSAGE_STRINGS, 
			 MGET("The appointment") , entry_string,    
			 MGET("is part of a repeating series.\nDo you want to delete?") ,
			0,
			NOTICE_BUTTON_YES,  LGET("This One Only") , 
			NOTICE_BUTTON_NO,   LGET("All") ,
			NOTICE_BUTTON,      LGET("Cancel") , 
			NOTICE_CANCEL,
			0);
	}
	xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
	while (i != -1) {
		name = (char*)xv_get(e->calbox, PANEL_LIST_CLIENT_DATA, i);
                /* get selected name from ao list */
                for (ao = aolist; ao != NULL; ao = ao->next) 
                        if (strcmp(ao->name, name) == 0) 
                                break;
		/* do table lookup to get appt */
                if (ao != NULL && ao->uid != NULL
                        && ao->uid->appt_id.tick != EOT) {
			if (mbca != NULL) destroy_appt(mbca);
                        table_lookup(ao->name, ao->uid, &mbca);
		}
                else {
                        i = xv_get(e->calbox, PANEL_LIST_NEXT_SELECTED, i);                    
                        continue;
                }
		if (do_delete(c, alert_res, ao->name, &cm_rpc_stat, &br_rpc_stat)) {
			delete_ok = true;
			rm_name_from_aolist(e->apptbox, &aolist, ao, row);
		}
		i = xv_get(e->calbox, PANEL_LIST_NEXT_SELECTED, i);
	}

	/* current calendar is showing */
	if (interest_list != NULL || cm_rpc_stat) {
		if (interest_list != NULL)
			redisplay();
		else
			paint_canvas(c);
		add_times(ed->box);
	}
	c->view->next_alarm = NULL;
	reset_timer();

	if (delete_ok) {
		xv_set(e->apptbox, XV_SHOW, FALSE, NULL);
		xv_set(b->box, XV_SHOW, FALSE, NULL);
		xv_set(e->calbox, XV_SHOW, FALSE, NULL);
		/* reset browser editor */
		mbe_list_flush(e->apptbox);
		list_items_selected(b->box, mb_add_times);
		mbe_fillup_calbox(c);	
        	list_items_selected(b->box, mb_update_busyicon); 
		if (br_rpc_stat)
			mb_paint_canvas(b);
		else
			mb_redisplay(b);
		xv_set(e->apptbox, XV_SHOW, TRUE, NULL);
		xv_set(b->box, XV_SHOW, TRUE, NULL);
		xv_set(e->calbox, XV_SHOW, TRUE, NULL);
	}
	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);

        return(NOTIFY_DONE);
}

/* ARGSUSED */
static Notify_value
mb_clear_proc(item, event)
	Panel_item item;
	Event *event;
{
	Calendar *c;
	Browser *b;
	Mbeditor *e;
	char *name;
	int i;

	c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
	b = (Browser*)c->browser;
	e = (Mbeditor*)b->editor;

	mb_set_defaults(e);
	list_deselect_all(e->apptbox);
	mbe_fillup_calbox(c);

	if (mbca != NULL) {
		destroy_appt(mbca);
		mbca = NULL;
	}

	return NOTIFY_DONE;
}
static void
mb_reset_boxes(c, a)
	Calendar *c;
	Appt *a;
{
	char *buf;
	Lines *lines=NULL;
	struct apptowners *ao=NULL, *aolist=NULL;
	Browser *b = (Browser*)c->browser;
	Mbeditor *e = (Mbeditor*)b->editor;
	Props *p = (Props*)c->properties;
	int i;

	list_cd_flush(e->calbox);
	/* select recently changed appt */
	lines = text_to_lines(a->what,1);
	if (lines != NULL && lines->s != NULL) {
		buf  = (char *) ckalloc(cm_strlen(lines->s) + 18);
		destroy_lines(lines);
	}
	else
		buf  = (char *) ckalloc(15);
	format_appt(a, buf, p->default_disp_VAL);
	for (i = xv_get(e->apptbox, PANEL_LIST_NROWS) - 1; i >= 0; i--)
		if (strcmp(buf, (char*)xv_get(e->apptbox, PANEL_LIST_STRING, i)) == 0) {
			xv_set(e->apptbox, PANEL_LIST_SELECT, i, TRUE, NULL);
			mbca = a;
			/* get names to add to cal box */
			aolist = (struct apptowners*)xv_get( e->apptbox,
					 PANEL_LIST_CLIENT_DATA, i);
			for (ao = aolist; ao != NULL; ao=ao->next) 
				add_to_calbox(c, ao->name);
			break;
	}
	free(buf);
}
static Boolean
do_insert(c, name, appt, cm_rpc_stat, br_rpc_stat)
	Calendar *c;
	char *name;
	Appt *appt;
	Boolean *cm_rpc_stat, *br_rpc_stat;
{
	Appt *p = NULL;
	Abb_Appt *list = NULL, *brlist = NULL;
	Browser *b = (Browser*)c->browser;
	Mbeditor *mbe;
	Boolean insert_ok = false, no_todo = false;
	Stat st;
	Boolean refresh_cm = false;
	Cdata *cd;
	int num;

	mbe = (Mbeditor*)b->editor;

	xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, false, NULL);
	in_list(b->box, name, &num);
        cd = (Cdata*)xv_get(b->box, PANEL_LIST_CLIENT_DATA, num);
	if (cd != NULL && cd->data_version <=  CMS_VERS_2)  
		if (appt->tag->tag == toDo) {
			appt->tag->tag = appointment;
			no_todo = true;
	}

	if ((st = table_insert(name, appt, &p)) != status_ok) {
		if (st == status_denied) {
			failed_msg(mbe, name, INSERTION);
                	notice_prompt(mbe->frame, (Event *)NULL,
                    		NOTICE_MESSAGE_STRINGS,
                     		MGET("You Do Not Have Insert Access to Calendar:"),
				name,
                    		0,
                    		NOTICE_BUTTON_YES,  LGET("Continue") ,
                    		NULL);
			return insert_ok;
		}
	}
	if (p == NULL) {
		failed_msg(mbe, name, INSERTION);
		return insert_ok;
	}
	if (xv_get(c->frame, XV_SHOW) && 
			strcmp(name, c->view->current_calendar) == 0) 
			refresh_cm = true;
	/* successful insert; add to mbrowse */
	if (p->period.period == single) {
		update_display(b, p, refresh_cm, true);
        }
	else {
		setup_redisplay_lists(name, c, p, true, refresh_cm, 
				&list, &brlist, cm_rpc_stat, br_rpc_stat);
		update_redisplay_lists(c, list, brlist, true);
	}
	insert_ok = true;

	if (p != NULL)
		destroy_appt(p);

	if (no_todo)
		notice_prompt(mbe->frame, (Event *)NULL,
			NOTICE_MESSAGE_STRINGS,
			MGET("The Calendar:"),
			name,
			MGET("Does Not Support Todo Items.\nEntered as an Appointment."),
			0,
			NOTICE_BUTTON_YES,  LGET("Continue") ,
			NULL);

	return insert_ok;
}

/* ARGSUSED */
static Notify_value
mb_insert_proc(item, event)
        Panel_item item;
        Event *event;
{
        Appt    *a=NULL;
        Calendar*c;
	Mbeditor	*e;
	Browser	*b;
	Editor	*ed;
	char *name;
	int i = -1;
	char *access, *newname;
	Boolean insert_ok = false, cm_rpc_stat = false, br_rpc_stat = false;

	c = (Calendar *)xv_get(item, PANEL_CLIENT_DATA);
	b = (Browser*)c->browser;
	e = (Mbeditor*)b->editor;
	ed = (Editor*)c->editor;
	interest_list = NULL; index_list = NULL;
        
	if ((a = mbpanel_to_appt(c)) == NULL) 
		return false;
	if (xv_get(e->calbox, PANEL_LIST_FIRST_SELECTED) == -1) {
                notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     MGET("No Calendars Specifed for Insertion.\nSelect Calendars in Browser.\nThen highlight in Calendar List.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
                return(NOTIFY_DONE);
	}
	xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
	i = xv_get(e->calbox, PANEL_LIST_FIRST_SELECTED);
	while (i != -1) {
		name = (char*)xv_get(e->calbox, PANEL_LIST_STRING, i);
		str_to_entry(name, &newname, &access);
		if (*access == 'N') {
			failed_msg(e, newname, INSERTION);
			i = xv_get(e->calbox, PANEL_LIST_NEXT_SELECTED, i);
                	notice_prompt(e->frame, (Event *)NULL,
                    		NOTICE_MESSAGE_STRINGS,
                     		MGET("You Do Not Have Insert Access to Calendar:"),
				newname,
                    		0,
                    		NOTICE_BUTTON_YES,  LGET("Continue") ,
                    		NULL);
			free(newname); free(access);
			continue;
		}
		free(newname); free(access);
		newname = (char*)xv_get(e->calbox, PANEL_LIST_CLIENT_DATA, i);
		if (do_insert(c, newname, a, &cm_rpc_stat, &br_rpc_stat))
			insert_ok = true;
		i = xv_get(e->calbox, PANEL_LIST_NEXT_SELECTED, i);
	}

	if (interest_list != NULL || cm_rpc_stat) {
		if (interest_list != NULL)
			redisplay();
		else
			paint_canvas(c);
		add_times(ed->box);
	}
	c->view->next_alarm = NULL;
	reset_timer();

	if (insert_ok) {
		xv_set(e->apptbox, XV_SHOW, FALSE, NULL);
		xv_set(b->box, XV_SHOW, FALSE, NULL);
		xv_set(e->calbox, XV_SHOW, FALSE, NULL);
		/* reset browser editor */
		mbe_list_flush(e->apptbox);
		b->begin_day_tick = lowerbound(a->appt_id.tick);
		b->begin_hr_tick = next_nhours(b->begin_day_tick, 
				hour(a->appt_id.tick)+1);
		b->end_hr_tick = next_nhours(b->begin_day_tick, 
				hour(a->appt_id.tick)+2);
                list_items_selected(b->box, mb_add_times);
                mb_reset_boxes(c, a);
        	list_items_selected(b->box, mb_update_busyicon); 
		if (br_rpc_stat)
			mb_paint_canvas(b);
		else
			mb_redisplay(b);
		xv_set(e->apptbox, XV_SHOW, TRUE, NULL);
		xv_set(b->box, XV_SHOW, TRUE, NULL);
		xv_set(e->calbox, XV_SHOW, TRUE, NULL);
        }
	else
		destroy_appt(a);
	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);

        return(NOTIFY_DONE);
}
static void
update_scope(e)
	Mbeditor *e;
{
	xv_set(e->periodunit, PANEL_LABEL_STRING, NONE, NULL);
	xv_set(e->scope, PANEL_VALUE, "", NULL);
	xv_set(e->scopeunit, PANEL_LABEL_STRING, "", NULL);
        e->periodval = single; 
	mb_period_notify(e);
}
static Boolean
do_change(c, e, appt, name, alert_res, cm_rpc_stat, br_rpc_stat)
	Calendar *c;
	Mbeditor *e;
        Appt *appt;
        char *name;
        int alert_res;
	Boolean *cm_rpc_stat, *br_rpc_stat;
{
	Appt    *p=NULL;
	Abb_Appt *list = NULL, *brlist = NULL;
	Boolean change_ok = false, refresh_cm = false, no_todo = false;
	Browser *b = (Browser*)c->browser;
	Stat st;
	Cdata *cd;
	int num;

	if (xv_get(c->frame, XV_SHOW) &&
			strcmp(name, c->view->current_calendar) == 0) 
			refresh_cm = true;
	in_list(b->box, name, &num);
	cd = (Cdata*)xv_get(b->box, PANEL_LIST_CLIENT_DATA, num);
	if (cd != NULL && cd->data_version <=  CMS_VERS_2)
                if (appt->tag->tag == toDo) {
                        appt->tag->tag = appointment;
                        no_todo = true;
        }
	/* changed one instance of repeating series */
	if (mbca != NULL && mbca->period.period != single && 
					alert_res == NOTICE_YES) {
		appt->period.period = single;
		appt->ntimes = 0;
		if ((st = table_change_instance(name, &mbca->appt_id, appt, &p)) 
				!= status_ok) {
			if (st == status_denied) {
				failed_msg(e, name, CHANGE);
                		notice_prompt(e->frame, (Event *)NULL,
                    			NOTICE_MESSAGE_STRINGS,
                     			MGET("You Do Not Have Access to Calendar:"),
					name,
                    			0,
                    			NOTICE_BUTTON_YES,  LGET("Continue") ,
                    			NULL);
				cleanup(list, brlist);
				return change_ok;
			}
		}
		if (p == NULL) { 
			failed_msg(e, name, CHANGE);
			cleanup(list, brlist);
			return change_ok;
		}

		/* changed the time, so must repaint old and new blocks */
		if ((mbca->appt_id.tick != appt->appt_id.tick) || 
			(mbca->duration != appt->duration) ) {
			update_display(b, mbca, refresh_cm, false);
			update_display(b, appt, refresh_cm, true);
		}
		update_scope(e);
	}
	/* changed a single appt, and not repeating info  */
	else if (mbca != NULL && mbca->period.period == single && 
					appt->period.period == single) {
		if ((st = table_change(name, &mbca->appt_id, appt, &p))
					 != status_ok) {
			if (st == status_denied) {
				failed_msg(e, name, CHANGE); 
                		notice_prompt(e->frame, (Event *)NULL,
                    			NOTICE_MESSAGE_STRINGS,
                     			MGET("You Do Not Have Access to Calendar:"),
					name,
                    			0,
                    			NOTICE_BUTTON_YES,  LGET("Continue") ,
                    			NULL);
				cleanup(list, brlist);
				return change_ok;
			}
		}
		if (p == NULL) {
			failed_msg(e, name, CHANGE); 
			cleanup(list, brlist);
			return change_ok;
		}
		/* changed the time, so must repaint old and new blocks */
		if ( (mbca->appt_id.tick != appt->appt_id.tick) || 
			(mbca->duration != appt->duration) ) {
			update_display(b, mbca, refresh_cm, false);
			update_display(b, appt, refresh_cm, true);
		}
	}
	/* repeating series */
	else {
		setup_redisplay_lists(name, c, mbca, true, refresh_cm, 
				&list, &brlist, cm_rpc_stat, br_rpc_stat);
		if ((st = table_change(name, &mbca->appt_id, appt, &p))
					 != status_ok) {
			if (st == status_denied) {
				failed_msg(e, name, CHANGE); 
                		notice_prompt(e->frame, (Event *)NULL,
                    			NOTICE_MESSAGE_STRINGS,
                     			MGET("You Do Not Have Access to Calendar:"),
					name,
                    			0,
                    			NOTICE_BUTTON_YES,  LGET("Continue") ,
                    			NULL);
				cleanup(list, brlist);
				return change_ok;
			}
		}
		if (p == NULL) {
			failed_msg(e, name, CHANGE);
			cleanup(list, brlist);
			return change_ok;
		}
		/* remove old appts */
		update_redisplay_lists(c, list, brlist, false);
		setup_redisplay_lists(name, c, p, true, refresh_cm, 
				&list, &brlist, cm_rpc_stat, br_rpc_stat);                     
		update_redisplay_lists(c, list, brlist, true);
	}
	change_ok = true;

	if (p != NULL)
		destroy_appt(p);

	if (no_todo)
		notice_prompt(e->frame, (Event *)NULL,
                NOTICE_MESSAGE_STRINGS,
                MGET("The Calendar:"),
                name,
                MGET("Does Not Support Todo Items.\nEntered as an Appointment."),
                0,
                NOTICE_BUTTON_YES,  LGET("Continue") ,
                NULL);

	return change_ok;
}

/* ARGSUSED */
static Notify_value
mb_change_proc(item, event)
        Panel_item item;
        Event *event;
{
	Calendar *c;
        Mbeditor *e;
        Editor *ed;
        Browser  *b;
        Props  *p;
	int alert_res = 1, i = -1;
	struct apptowners *ao, *aolist;
        char    newdate[50], olddate[50];
	char *bname;
	Appt *a=NULL;
	Boolean change_ok = false, cm_rpc_stat = false, br_rpc_stat = false;
        
        c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
	b = (Browser *)c->browser;
        e = (Mbeditor*)b->editor;
        ed = (Editor*)c->editor;
        p = (Props*)c->properties;
        interest_list = NULL; index_list = NULL;
	

	if ((i = xv_get(e->apptbox, PANEL_LIST_FIRST_SELECTED)) == -1) {
                notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     MGET("Select an Appointment and CHANGE again.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
                return(NOTIFY_DONE);
        }
	if (xv_get(e->calbox, PANEL_LIST_FIRST_SELECTED) == -1) {
                notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     MGET("No Calendars Specifed for Changing.\nSelect Calendars in Browser.\nThen highlight in Calendar List.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
                return(NOTIFY_DONE);
	}
	if ((a = mbpanel_to_appt(c)) == NULL)
		return(NOTIFY_DONE);

	if ((aolist = (struct apptowners*)xv_get(e->apptbox,
					 PANEL_LIST_CLIENT_DATA, i)) 
		== NULL) {
		destroy_appt(a);
		return(NOTIFY_DONE);
	}
	ao = aolist; 
	if (ao->uid != NULL && ao->uid->appt_id.tick != EOT) {
		if (mbca != NULL) destroy_appt(mbca);
		table_lookup(ao->name, ao->uid, &mbca);
	}

        if (mbca != NULL && mbca->appt_id.tick != EOT &&
				mbca->period.period != single) {
                        alert_res = notice_prompt(ed->frame, (Event *)NULL,
                                NOTICE_MESSAGE_STRINGS,
				 MGET("This appointment is part of a\nrepeating series.  Change\njust this one or entire series?") ,
                                0,
                                NOTICE_BUTTON_YES,  LGET("This One Only") ,
				NOTICE_BUTTON_NO,   LGET("All") ,
				NOTICE_BUTTON,	    LGET("Cancel") , NOTICE_CANCEL,
                                0);
	}
	/* changing date on repeating series : illegal */
	if (mbca != NULL && mbca->period.period != single && 
						alert_res == NOTICE_NO) { 
		cm_strcpy(newdate, (char*)xv_get(e->date, PANEL_VALUE));
		format_date2(mbca->appt_id.tick, p->ordering_VAL, 
				p->separator_VAL, olddate);
		if (strcmp(olddate, newdate) != 0) {
			xv_set(e->frame, FRAME_LEFT_FOOTER,
				 MGET("Cannot Change Date on Repeating Series. Delete and Insert New Appt.") , NULL);
			destroy_appt(a);
			return NOTIFY_DONE;
		}
	}
	if (alert_res == NOTICE_CANCEL) {
		destroy_appt(a);
		return(NOTIFY_DONE);
	}

	xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
	i = xv_get(e->calbox, PANEL_LIST_FIRST_SELECTED);
	while (i != -1) {
		bname = (char*)xv_get(e->calbox, PANEL_LIST_CLIENT_DATA, i);
		/* get selected name from ao list */
		for (ao = aolist; ao != NULL; ao = ao->next)
			if (strcmp(bname, ao->name) == 0) {
				break;
			}
		/* do table lookup to get appt */
		if (ao != NULL && ao->uid != NULL 
			&& ao->uid->appt_id.tick != EOT) {
			if (mbca != NULL) destroy_appt(mbca);
			table_lookup(ao->name, ao->uid, &mbca);
		}
		else {
			i = xv_get(e->calbox, PANEL_LIST_NEXT_SELECTED, i);
			continue;
		}
		if (do_change(c, e, a, ao->name, alert_res, &cm_rpc_stat, 
				&br_rpc_stat))
			change_ok = true;
		i = xv_get(e->calbox, PANEL_LIST_NEXT_SELECTED, i);
	}

	if (interest_list != NULL || cm_rpc_stat) {
		if (interest_list != NULL)
			redisplay();
		else
			paint_canvas(c);
		add_times(ed->box);
	}
	c->view->next_alarm = NULL;
	reset_timer();

	if (change_ok) {
		xv_set(e->apptbox, XV_SHOW, FALSE, NULL);
		xv_set(b->box, XV_SHOW, FALSE, NULL);
		xv_set(e->calbox, XV_SHOW, FALSE, NULL);
		/* reset browser editor */
		mbe_list_flush(e->apptbox);
		b->begin_day_tick = lowerbound(a->appt_id.tick);
		b->begin_hr_tick = next_nhours(b->begin_day_tick, 
				hour(a->appt_id.tick)+1);
		b->end_hr_tick = next_nhours(b->begin_day_tick, 
				hour(a->appt_id.tick)+2);
		list_items_selected(b->box, mb_add_times);
		mb_reset_boxes(c, a);
        	list_items_selected(b->box, mb_update_busyicon); 
		if (br_rpc_stat)
			mb_paint_canvas(b);
		else
			mb_redisplay(b);
		xv_set(e->apptbox, XV_SHOW, TRUE, NULL);
		xv_set(b->box, XV_SHOW, TRUE, NULL);
		xv_set(e->calbox, XV_SHOW, TRUE, NULL);
	}
	else
		destroy_appt(a);
	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
	
        return(NOTIFY_DONE);
}
static void
store_names(box, row, name, uid)
	Panel_item box;
	int row;
	char *name;
	Uid *uid;
{
	struct apptowners *ao, *newa;

	newa = (struct apptowners *) ckalloc(sizeof(struct apptowners));
	newa->name =  name;
	newa->uid = uid;
	ao = (struct apptowners *)xv_get(box, PANEL_LIST_CLIENT_DATA, row);
	newa->next = ao;
	if (ao != NULL)
		ao->prev = newa;
	newa->prev = NULL;
	xv_set(box, PANEL_LIST_CLIENT_DATA, row, newa, NULL);
}

static void
add_to_apptbox(e, a, entry_text, buf)
	Mbeditor *e;
	Appt        *a;
	char *entry_text, *buf;
{
	Uid     *client_data;
	int numitems, i;
	char *name;
	Props *p = (Props*)calendar->properties;

	name = cm_strdup(entry_text);
	format_appt(a, buf, p->default_disp_VAL);
	client_data = (Uid*)ckalloc(sizeof(Uid));
	client_data->appt_id.tick = a->appt_id.tick;
	client_data->appt_id.key = a->appt_id.key;
	client_data->next = NULL;
	numitems = (int)xv_get(e->apptbox, PANEL_LIST_NROWS);

	/* I do my own list_dup cuz I need to know the row number
	and so it's not done again in the list_add_entry call */
	for (i = xv_get(e->apptbox, PANEL_LIST_NROWS)-1; i >= 0; i--)
		if (strcmp(buf, (char*)xv_get(e->apptbox,
			 PANEL_LIST_STRING, i))==0) {
			store_names(e->apptbox, i, name, client_data);
			free(buf);
			return;
		}

	list_add_entry(e->apptbox, buf, (Pixrect *)NULL, 0, numitems, TRUE);

	store_names(e->apptbox, numitems, name, client_data);
	free(buf);
	
}
	
/* ARGSUSED */
extern void
new_mbeditor(pi, event)
        Panel_item pi;
        Event *event;
{
        Calendar *c;
        Browser *b;
        Mbeditor *e;
        Props *p;
        int hr, endhr, i = 0 ;
	char *name;
 
        c = (Calendar *) xv_get(pi, PANEL_CLIENT_DATA);
        b = (Browser *) c->browser;
        e = (Mbeditor *) b->editor;
        p = (Props*) calendar->properties;
 
        mb_set_defaults(e);
        xv_set(e->frame, FRAME_LEFT_FOOTER, "", 
		 XV_SHOW, TRUE, 
		FRAME_CMD_PUSHPIN_IN, TRUE, 0);
        hr = p->begin_slider_VAL + b->row_sel;
        e->ampmval = e->minhrval = 0;
        endhr = hr + 1;
	if (p->default_disp_VAL == hour12) {
		if (!adjust_hour(&hr))
			e->ampmval = true;
        	(void)sprintf(e->timeval, "%d:00", hr);
        	(void)xv_set(e->ampm, PANEL_VALUE, e->ampmval, 0);
		if (!adjust_hour(&endhr))
			e->minhrval = true;
		(void)xv_set(e->minhr, PANEL_VALUE, e->minhrval, 0);
        	(void)sprintf(e->durval, "%d:00", endhr);
		if (!xv_get(e->ampm, XV_SHOW))
			mb_hide_ampm(c);
	}
	else {
        	(void)sprintf(e->timeval, "%02d00", hr);
		if (endhr >= 24) endhr -= 24;
        	(void)sprintf(e->durval, "%02d00", endhr);
		if (xv_get(e->ampm, XV_SHOW))
			mb_hide_ampm(c);
	}

        (void)xv_set(e->time, PANEL_VALUE, e->timeval, 0);
        (void)xv_set(e->duration, PANEL_VALUE, e->durval, 0);
 
        b->date = b->begin_week_tick + b->col_sel * daysec;
        format_date2(b->date, p->ordering_VAL, p->separator_VAL, e->dateval);
	set_date_on_panel(b->date, e->date, p->ordering_VAL,
                                p->separator_VAL);
	/* must store in cm_getdate() format for cm template */
        format_date2(b->date, Order_MDY, Separator_Slash, e->dateval);
	set_date_labels(e->datefield, p->ordering_VAL, p->separator_VAL);

	mbe_list_flush(e->apptbox);
	list_items_selected(b->box, mb_add_times);
	mbe_fillup_calbox(c);

	backup_values(b);
}

/* ARGSUSED */
extern Notify_value
sched_proc(item, event)
        Panel_item item;
        Event *event;
{
        Calendar *c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
        Browser *b = (Browser*)c->browser;

        if (b->editor == NULL) 
                make_mbeditor(c);
	new_mbeditor(item, NULL);

	return NOTIFY_DONE;
}
