#ifndef lint
static  char sccsid[] = "@(#)editor.c 2.133 92/09/18 Copyr 1991 Sun Microsystems, Inc";
#endif

/* editor.c */

#include <stdio.h>
#include <ctype.h>
#include <rpc/rpc.h>
#include <time.h>
#include <xview/xview.h>
#include <xview/notice.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/textsw.h>
#include <xview/scrollbar.h>
#include <xview/font.h>
#include <xview/svrimage.h>
#include <ds_listbx.h>
#include <string.h>
#include "util.h"
#include "graphics.h"
#include "log.h"
#include "select.h"
#include "timeops.h"
#include "appt.h"
#include "table.h"
#include "props.h"
#include "editor.h"
#include "browser.h"
#include "mbeditor.h"
#include "agent.h"
#include "token.h"
#include "calendar.h"
#include "ds_popup.h"
#include "cm_i18n.h"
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

#define	NONE  MGET("None") 

#define choice_on(value, bit)	((value) &(1 <<(bit)))

extern u_long transient;
extern int debug;

extern void reset_timer();
extern Abb_Appt *paint_day_entries();
extern struct drawind *index_list; /* head of refresh list for browser */

static Notify_value e_delete_proc(), e_change_proc();
static void period_notify(), listbox_action();
static Notify_value reminder_notify(), e_insert_proc(), e_clear_proc();

Appt *ca=NULL;	/* current appointment */
extern char *unitstr[];
Uid *result_list;
char *repeatstr[6];
char *repeatval[] = {"", "365", "52", "26", "12", "2"};
char *periodstr[6];

#ifdef sun386
	struct Mask {
		unsigned bp:   1;
		unsigned fl:   1;
		unsigned op:   1;
		unsigned ml:   1;
		unsigned sc:   1;
		unsigned pad: 27;
	} mask;
#else
	struct Mask {
		unsigned pad: 27;
		unsigned sc:   1;
		unsigned ml:   1;
		unsigned op:   1;
		unsigned fl:   1;
		unsigned bp:   1;
	} mask;
#endif
extern void
flush_list(list)
        Panel_item list;
{
	if (ca != NULL) {
		destroy_appt(ca);
		ca = NULL;
	}
	list_cd_flush(list);
}


extern Boolean
editor_showing(e)
        Editor *e;
{
        if (e != NULL && e->frame != NULL && xv_get(e->frame, XV_SHOW))
                return true;
        return false;
}
extern void
clear_footer(f)
        Frame f;
{
        if (f==NULL) return;
        (void) xv_set(f, FRAME_LEFT_FOOTER, "", 0);
}
static void
reset_mailto(e, p)
	Editor *e;
	Props *p;
{
	char *v=NULL;

	if (mail_on(e)) {
		v = (char*)xv_get(e->to, PANEL_VALUE);
		if (v==NULL || cm_strlen(v)==0) {
			if (e->toval != NULL) free(e->toval);
			e->toval=cm_strdup(p->mailto_VAL);
			xv_set(e->to, PANEL_VALUE, e->toval, 0);
		}
	}
	else {
		if (e->toval != NULL) free(e->toval);
		e->toval=cm_strdup(p->mailto_VAL);
		xv_set(e->to, PANEL_VALUE, e->toval, 0);
	}
}
extern void
set_default_rems_and_scope(e, p)
	Editor *e;
	Props *p;
{
	e->periodval=e->remindval=0;
	e->scopeval=ckalloc(1);
	e->toval=cm_strdup(p->mailto_VAL);
	xv_set(e->to, PANEL_VALUE, e->toval, 0);
	e->scopeunitval=repeatstr[0];

	xv_set(e->periodunit, PANEL_LABEL_STRING,
		periodstr[e->periodval], 0);
	xv_set(e->reminder, PANEL_VALUE, e->remindval, 0);
	xv_set(e->scope, PANEL_VALUE, e->scopeval, 0);
	xv_set(e->scopeunit, PANEL_LABEL_STRING, e->scopeunitval,
0);
	/*      Get reminder defaults from the property sheet   */
	xv_set(e->reminder, PANEL_VALUE, p->reminder_VAL, 0);
	xv_set(e->beepadvance, PANEL_VALUE, p->beepadvance_VAL, 0);
	xv_set(e->flashadvance, PANEL_VALUE, p->flashadvance_VAL, 0);
	xv_set(e->openadvance, PANEL_VALUE, p->openadvance_VAL, 0);
	xv_set(e->mailadvance, PANEL_VALUE, p->mailadvance_VAL, 0);
	xv_set(e->beepunit, PANEL_LABEL_STRING, unitstr[p->beepunit_VAL], 0);
	xv_set(e->flashunit, PANEL_LABEL_STRING, unitstr[p->flashunit_VAL], 0);
	xv_set(e->openunit, PANEL_LABEL_STRING, unitstr[p->openunit_VAL], 0);	
	xv_set(e->mailunit, PANEL_LABEL_STRING, unitstr[p->mailunit_VAL], 0);

	reminder_notify(e->reminder, 0, NULL);
	(void) period_notify(e);
}
extern void
set_defaults(e)
	Editor *e;
{
	int i=0;
	Calendar *c=calendar;
	Props *p = (Props *)c->properties;

	if(e==NULL) return;

	if (p->default_disp_VAL == hour12) {
		cm_strcpy(e->timeval, "9:00");
		cm_strcpy(e->durval,  "10:00");	
		xv_set(e->ampm, XV_SHOW, TRUE, NULL);
		xv_set(e->minhr, XV_SHOW, TRUE, NULL);
	}
	else {
		cm_strcpy(e->timeval, "0900");
		cm_strcpy(e->durval,  "1000");	
		xv_set(e->ampm, XV_SHOW, FALSE, NULL);
		xv_set(e->minhr, XV_SHOW, FALSE, NULL);
	}
	cm_strcpy(e->dateval, "");
	for(i=0; i<5; i++) {
		cm_strcpy(e->what[i].itemval, "");
		xv_set(e->what[i].item ,PANEL_VALUE, e->what[i].itemval, 0);
	}

	e->ampmval=e->minhrval=0;
	xv_set(e->ampm, PANEL_VALUE, 0, 0);
	xv_set(e->minhr, PANEL_VALUE, 0, 0);
	xv_set(e->duration, PANEL_VALUE, e->durval, 0);
	xv_set(e->time, PANEL_VALUE, e->timeval, 0);

	set_default_rems_and_scope(e, p);

	if (c->general->version >= CMS_VERS_3) {
		xv_set(e->private, PANEL_INACTIVE, FALSE, 0);
		xv_set(e->appt_type, PANEL_INACTIVE, FALSE, 0);
	}
	else {
		xv_set(e->private, PANEL_INACTIVE, TRUE, 0);
		xv_set(e->appt_type, PANEL_INACTIVE, TRUE, 0);
	}
	xv_set(e->private, PANEL_VALUE, 0, 0);
	xv_set(e->appt_type, PANEL_VALUE, 0, 0);

/* SCRIPTS
	xv_set(e->unixadvance, PANEL_VALUE, p->unixadvance_VAL, 0);
*/
	xv_set(e->panel, PANEL_CARET_ITEM, e->what[0].item, 0); 
	xv_set(e->frame, FRAME_LEFT_FOOTER, "", 0);
	
	reminder_notify(e->reminder, 0, NULL);
	(void) period_notify(e);
	reset_mailto(e, p);
}

#if 0
static int
mins_on(d)
	Editor *d;
{
	return(((int) xv_get(d->minhr, PANEL_VALUE)) == 0);
}
#endif

static int
mail_on(d)
	Editor *d;
{
	int v = (int) xv_get(d->reminder, PANEL_VALUE);
	return(choice_on(v, MAIL));
}

static int
flash_on(d)
	Editor *d;
{
	int v = (int) xv_get(d->reminder, PANEL_VALUE);
	return(choice_on(v, FLASH));
}

static int
open_on(d)
	Editor *d;
{
	int v = (int) xv_get(d->reminder, PANEL_VALUE);
	return(choice_on(v, OPEN));
}

static int
beep_on(d)
	Editor *d;
{
	int v = (int) xv_get(d->reminder, PANEL_VALUE);
	return(choice_on(v, BEEP));
}

/* SCRIPTS
static int
script_on(d)
	Editor *d;
{
	int v = (int) xv_get(d->reminder, PANEL_VALUE);
	return(choice_on(v, SCRIPT));
}
*/

Uid *interest_list=NULL;

extern void
redisplay()
{
        int topoffset, w, h, margin, x, y, hr, yoff, tick;
        Uid *r, *p;
        Calendar *c;
        Props *props;
	Abb_Appt *list=NULL;
	struct Range range;

        c               = calendar;
        w               = c->view->boxw;
        h               = c->view->boxh;
        margin          = c->view->outside_margin;
        topoffset       = margin + c->view->topoffset;
        props           = (Props *) c->properties;


        r = p = interest_list;
	if (r != NULL)
        	calendar_deselect(c);
        while(r != NULL) {
                tick = r->appt_id.tick;
                switch(c->view->glance) {
                case monthGlance:
                        x = w*dow(tick)+margin+3;
                        y = h*(wom(tick)-1) + topoffset+3;
                        yoff = y + xv_get(c->fonts->lucida12b, 
				FONT_DEFAULT_CHAR_HEIGHT)+
				 xv_get(c->fonts->lucida9,
                                FONT_DEFAULT_CHAR_HEIGHT);
			range.key1 = lowerbound(tick);
			range.key2 = next_ndays(tick, 1);
			range.next = NULL;
			table_abbrev_lookup_range(c->view->current_calendar, 
					&range, &list);
                        paint_day_entries(tick, x, yoff, list);
			calendar_select(c, daySelect, (caddr_t)NULL);
                break;
                case dayGlance:
                        hr = hour(tick);
			if (hr < props->begin_slider_VAL ||  
				hr > props->end_slider_VAL) {
                		p = r->next;
                		free(r);
                		r=p;
				continue;
			}
			y = c->view->topoffset + 2 + 
				h * (hr - props->begin_slider_VAL);
			(void)paint_dayview_hour(c, lower_bound(hr, 
				c->view->date), y); 
                break;
                case weekGlance:
			wk_update_entries(c, r->appt_id.tick);
			calendar_select(c, weekdaySelect, (caddr_t)NULL);
			weekchart_select(c);
                break;
                }
                p = r->next;
                free(r);
                r=p;
        }
        interest_list=NULL;
}

extern void
add_interest(tick)
	int tick;
{
	static Uid *e;
 	Uid	 *p;


	/* dont allow duplicates to minimize repainting */
	for (p = interest_list; p != NULL; p = p->next)
		if (p->appt_id.tick == tick)
			return;

	
	if((e = make_keyentry())==NULL) return;
	e->appt_id.tick = tick;
	p = interest_list;
	if(p==NULL) {
		interest_list=e;
		return;
	}
	while(p->next != NULL) {
		p=p->next;
	}
	p->next = e;
}

static void
decompose_duration(c, a)
	Calendar *c;  Appt *a;
{
	int i, r, ampm=0, hr, mn;	
	char buf[15];
	Editor *d = (Editor*)c->editor;
	Props *p = (Props*)c->properties;

	if (d==NULL || a==NULL) 
		return;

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

extern Boolean
valid_time(time_str)
char *time_str;
{
	char 	*ptr;
	register int num_colons=0, n=0;
	Props *p = (Props*)calendar->properties;

	for (ptr = time_str; ptr != NULL && *ptr != '\0'; ptr++) {
		if (p->default_disp_VAL == hour12 && *ptr == ':') {
			if ( (++num_colons) > 1 )
				return false;
			continue;
		}
		if (*ptr != ' ' && (*ptr < '0' || *ptr > '9') )
			return false;
	}
	if (p->default_disp_VAL == hour12 && ((int)atoi(time_str) > 12) )
		return false; 

	return true;
}

extern int
periodstr_to_int(ps)
char *ps;
{
	int per_val = single;

	if (strcmp(ps, LGET("None")) == 0)
		per_val = single;
	else if (strcmp(ps, LGET("Daily")) == 0)
		per_val = daily;
	else if (strcmp(ps, LGET("Weekly")) == 0)
		per_val = weekly;
	else if (strcmp(ps, LGET("Biweekly")) == 0)
		per_val = biweekly;
	else if (strcmp(ps, LGET("Monthly")) == 0)
		per_val = monthly;
	else if (strcmp(ps, LGET("Yearly")) == 0)
		per_val = yearly;

	return per_val;
}
static int
seconds_to_units(item, secs)
	Panel_item item;
	int secs;
{
	char *unit_str;
	int unit;
 
        unit_str = (char*)xv_get(item, PANEL_LABEL_STRING);

	if (strcmp(unit_str, MGET("mins")) == 0)
                unit = seconds_to_minutes(secs);
        else if (strcmp(unit_str, MGET("hrs")) == 0)
                unit = seconds_to_hours(secs);
        else if (strcmp(unit_str, MGET("days")) == 0)
                unit = seconds_to_days(secs);
	   else 
                unit = seconds_to_minutes(secs);
 
        return unit;
}

static Advunit
units_to_val(item)
	Panel_item item;
{
	char *unit_str;
	Advunit val;

	unit_str = (char*)xv_get(item, PANEL_LABEL_STRING);

	if (strcmp(unit_str, MGET("mins")) == 0)
		val = minsunit;
	else if (strcmp(unit_str, MGET("hrs")) == 0)
		val = hrsunit;
	else if (strcmp(unit_str, MGET("days")) == 0)
		val = daysunit;
	else
		val = minsunit;

	return val;
}
extern int
units_to_secs(unit, adv)
	Advunit unit;
	char *adv;
{
	int secs;

	switch(unit) {
		case minsunit: 
			secs = minutes_to_seconds( atoi(adv));
			break;
		case hrsunit:
			secs = hours_to_seconds( atoi(adv));
			break; 
		case daysunit:
			secs = days_to_seconds( atoi(adv));
			break; 
	}

	return secs;
}

/*  called when 'insert' button is hit to consume panel values and
    stuff into an appointment	*/
extern Appt * 
panel_to_appt(c)
	Calendar *c;
{
	char buf[35];
	Appt	*a;
	Editor	*d;
	Props	*p;
	Editor	*e;
	Attribute *attr;
	char	*s1=NULL, *s2=NULL, *s3=NULL, *s4=NULL, *s5=NULL;
	char	*m1=NULL, *adv=NULL;
	char	*startval=NULL, *endval = NULL, *date = NULL;
	int	l=0, secs=0, next=0, alert_res=0;
	Boolean	showtime = true;

	/* Start and end times are checked for validity. If they both
		exist and are valid then everything is just honky-dory. 
		If start and end times exist but either is invalid, 
		an error message is generated and routine returns.
		If start time exists and is valid and end time doesn't
		exist, then the end time defaults to start time plus one
		hour. If start time doesn't exist but end time exists,
		then its a error. If neither start nor end times exist,
		then it is a 'to-do item, whereby the start time is
		set to 3:41 am and the end time to 3:41 plus one minute.
		Got it??
	*/

	if (c==NULL) return(NULL);
	d = (Editor *) c->editor;
	p = (Props *) c->properties;
	e = (Editor *) c->editor;

	/* Start time */
	startval = (char *) xv_get(d->time, PANEL_VALUE);
	/* End time */
	endval  = (char *) xv_get(d->duration, PANEL_VALUE);
	if ( (date = (char*)get_date_str(p, e->datetext)) == NULL ) {
		xv_set(d->frame, FRAME_LEFT_FOOTER,
			 EGET("Error in Date Field...") , 0);
		return(NULL);
	}

	if (startval != NULL && *startval != '\0') {
		if (valid_time(startval)) {
			(void) sprintf(buf, "%s %s", date, startval); 
			if (p->default_disp_VAL == hour12)
				(void)cm_strcat(buf, xv_get(d->ampm, PANEL_VALUE)? 
					"pm" : "am" );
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
	/* if start time and end times are null, then no showtime */
		showtime = false;
		(void) sprintf(buf, "%s 3:41 am", date);
	}

	/* create appt, build up date/time string from panel, send it 
		through parser to get a tick.		 */

	a = make_appt();
/*	NOT NEEDED --- NOT TRUSTED BY BACKEND 
 *	a->author = cm_strdup((char *)c->user);
 */
	if (c->general->version >= CMS_VERS_3) {
		/* if to-do item */
		if (xv_get(d->appt_type, PANEL_VALUE))
			a->tag->tag = toDo;
		if (xv_get(d->private, PANEL_VALUE))
			a->privacy = private;
	}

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
		cm_strlen(s4) + 4;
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
		if(strcmp((char*)xv_get(d->scope, PANEL_VALUE), 
				LGET("forever"))==0) 
			a->ntimes=EOT;
		else {
			if ((a->ntimes =
				 atoi((char*)xv_get(d->scope, PANEL_VALUE)))==0) {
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
			(void) cm_strcat(buf, (xv_get(d->minhr, PANEL_VALUE)? 
				"pm" : "am") );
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
		else 
			a->duration = next - a->appt_id.tick;
	}
	/* if start and end times are NULL, no showtime */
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

	/* Reminder Non-exclusive Choice */
	if (beep_on(d)) {
		attr = make_attr();
		attr->attr = cm_strdup("bp");
		adv = (char*)xv_get(d->beepadvance, PANEL_VALUE);
		d->beepunitval = units_to_val(d->beepunit);
		secs = units_to_secs(d->beepunitval, adv);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}
	if (flash_on(d)) {
		attr = make_attr();
		attr->attr = cm_strdup("fl");
		adv = (char*)xv_get(d->flashadvance, PANEL_VALUE);
		d->flashunitval = units_to_val(d->flashunit);
		secs = units_to_secs(d->flashunitval, adv);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}
	if (open_on(d)) {
		attr = make_attr();
		attr->attr = cm_strdup("op");
		adv = (char*)xv_get(d->openadvance, PANEL_VALUE);
		d->openunitval = units_to_val(d->openunit);
		secs = units_to_secs(d->openunitval, adv);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}
	if (mail_on(d)) {
		/* To Field */
		m1 = (char *) xv_get(d->to, PANEL_VALUE);
		l = cm_strlen(m1);
		if(l) {
			attr = make_attr();
			attr->attr = cm_strdup("ml");
			adv = (char*)xv_get(d->mailadvance, PANEL_VALUE);
			d->mailunitval = units_to_val(d->mailunit);
			secs = units_to_secs(d->mailunitval, adv);
			sprintf(buf, "%d", secs);
			attr->value = cm_strdup(buf);
			attr->clientdata= cm_strdup(m1);
			attr->next = a->attr;
			a->attr = attr;
		}
	}
/* Script Field */
/* SCRIPTS
	if (script_on(d)) {
		m1 = (char *) xv_get(d->unixcmd, PANEL_VALUE);
		l = cm_strlen(m1);
		if(l) {
			a->script = (char *) ckalloc(l+1);
			(void) cm_strcat(a->script, m1);
			attr = make_attr();
			attr->attr = cm_strdup("sc");
			secs = hours_to_seconds(atoi(xv_get(d->unixadvance, PANEL_VALUE)));
			sprintf(buf, "%d", secs);
			attr->value = cm_strdup(buf);
			attr->next = a->attr;
			a->attr = attr;
		}
	}
*/

	clear_footer(d->frame);
	return(a);
}
		  

/* ARGSUSED */
extern Notify_value
date_notify(item, event)
	Panel_item item; Event *event;
{
	return((Notify_value)panel_text_notify(item, event));
}

static void
listbox_table(table, i)
	Panel_item table;
	int i;
{
	Calendar *c;
        Uid *k;

	if (ca != NULL) {
		destroy_appt(ca);
		ca = NULL;
	}
        if (table==NULL) return;
        c = (Calendar *) xv_get(table, PANEL_CLIENT_DATA);
        k = (Uid*)list_client_data(table, i);
	if (k == NULL  || k->appt_id.tick == EOT) 
           return;
        table_lookup(c->view->current_calendar, k, &ca); 
}

/* ARGSUSED */
static void
list_get_proc(table, entry_text, ordinal_val)
	Panel_item table; 
	char *entry_text; 
	int ordinal_val;
{
	Calendar *c;
	Uid *cd;

	if(table==NULL) return;
	c = (Calendar *) xv_get(table, PANEL_CLIENT_DATA);
        cd = (Uid*)list_client_data(table, ordinal_val);
	listbox_action(c, cd);
}

/* ARGSUSED */
static void
e_listbox_notify(pi, string, cd, op, event, row)
	Panel_item pi;
	char *string;       /* string of row being operated on */
    	Xv_opaque cd;  /* Client data of row */
   	Panel_list_op op;   /* operation */
    	Event *event;
   	int row;		
	
{
	list_get_proc(pi, string, row);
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
	Editor *e;
	Props  *p;

	c = (Calendar *) calendar;
	e = (Editor *) c->editor;
	p = (Props *) c->properties;

	t = (int) xv_get(mi, MENU_CLIENT_DATA);

	if (p->default_disp_VAL == hour12)
		if (t > 11)
			xv_set(e->ampm, PANEL_VALUE, 1, 0);
		else
			xv_set(e->ampm, PANEL_VALUE, 0, 0);

	str = (char *) xv_get(mi, MENU_STRING);

	if (t == -1) { /* none */
		xv_set(e->time, PANEL_VALUE, "", 0);
		xv_set(e->duration, PANEL_VALUE, "", 0);
		xv_set(e->minhr, PANEL_VALUE, 0, 0);
	}
	else if (t == -2) { /* All day */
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
			if ( (t == 23) && (xv_get(e->ampm, PANEL_VALUE) == 1) ) {
				/* Start time = 11pm so end time must set to 12am */
				xv_set(e->minhr, PANEL_VALUE, 0, NULL);
			}
		}
		(void)cm_strcpy(buf, (char *)get_date_str(p, e->datetext));
		(void) cm_strcat(buf, " ");
		(void) cm_strcat(buf, (char *)xv_get(e->time, PANEL_VALUE));
		if (p->default_disp_VAL == hour12) 
			(void) cm_strcat(buf, xv_get(e->ampm, PANEL_VALUE)? 
				"pm" : "am" );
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
	Editor *e;
	Props *p;

	c = (Calendar *) calendar;
	e = (Editor *) c->editor;
	p = (Props *) c->properties;

	t = (int) xv_get(mi, MENU_CLIENT_DATA);
	if (p->default_disp_VAL == hour12) {
		if (t > 11)
			xv_set(e->minhr, PANEL_VALUE, 1, 0);
		else
			xv_set(e->minhr, PANEL_VALUE, 0, 0);
	}

	str = (char *) xv_get(mi, MENU_STRING);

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
	Menu parent_menu = NULL;

	minitem = (char *) xv_get(mi, MENU_STRING);
        time_item = (Menu_item)xv_get(m, MENU_PARENT);
	set_start_hour (parent_menu, time_item);
        minitem = "00";
        
}

/* ARGSUSED */
static void
set_scope(m, mi)
	Menu m;
	Menu_item mi;
{
	Calendar *c;
	Editor *e;

	c = (Calendar *) xv_get(m, MENU_CLIENT_DATA);
	e = (Editor *) c->editor;
	xv_set(e->scope, PANEL_VALUE,
		(char *) xv_get(mi, MENU_STRING), 0);

}
	
extern Menu
e_make_scope_menu(e)
	Editor *e;
{
	Menu scopemenu;

	if (e==NULL) return(NULL);
	scopemenu = menu_create(
		/* MENU_NOTIFY_PROC, set_scope, */
		MENU_CLIENT_DATA, calendar,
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
	Menu parent_menu = NULL;
        static void set_duration();

	duritem = (char *) xv_get(mi, MENU_STRING);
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
        Calendar *c = (Calendar *) calendar;
        Editor *e = (Editor *) c->editor;
        Props *p = (Props *) c->properties;

        str = (char *) xv_get(mi, MENU_STRING);
        cm_strcpy(buf, str);
        cm_strcat(buf, duritem);
        xv_set(e->duration, PANEL_VALUE, buf, 0);
        t = (int) xv_get(mi, MENU_CLIENT_DATA);
	if (p->default_disp_VAL == hour12) { 
        	if (t > 11)
                	xv_set(e->minhr, PANEL_VALUE, 1, 0);
        	else      
                	xv_set(e->minhr, PANEL_VALUE, 0, 0);
	}
}

extern Menu
e_make_duration_menu(e)
	Editor *e;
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
		xv_destroy(timemenu);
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
		menu_set(item, MENU_CLIENT_DATA, i, MENU_RELEASE, 0);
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
extern void
e_set_adv_unit(m, mi)
	Menu m;
	Menu_item mi;
{
	Panel_item pi;

	pi = (Panel_item)xv_get(m, MENU_CLIENT_DATA); 
	xv_set(pi, PANEL_LABEL_STRING, (char*)xv_get(mi, MENU_STRING), 
			NULL);
}


extern Menu
e_make_unit_menu(pi)
	Panel_item pi;
{
        static Menu unitmenu;
	
	if (pi==NULL) return(NULL);

	unitmenu = menu_create(
		MENU_CLIENT_DATA, pi,
		MENU_NOTIFY_PROC, e_set_adv_unit,
		MENU_NOTIFY_STATUS, XV_ERROR,
		MENU_ITEM, 
			MENU_STRING,  LGET("mins") ,
			MENU_VALUE, 0,
			0,
		MENU_ITEM, 
			MENU_STRING,  LGET("hrs") ,
			MENU_VALUE, 1,
			0,
		MENU_ITEM, 
			MENU_STRING,  LGET("days") ,
			MENU_VALUE, 2,
			0,
		XV_HELP_DATA, "cm:AlarmUnitMenu",
		0);
		
	return(unitmenu);
}
static void
e_set_period(m, mi)
	Menu m;
	Menu_item mi;
{
	Editor *e;

	e = (Editor*)xv_get(m, MENU_CLIENT_DATA); 
	e->periodval = (int)xv_get(mi, MENU_VALUE);
	xv_set(e->periodunit, PANEL_LABEL_STRING, 
		periodstr[e->periodval], NULL);
	period_notify(e);
	
}
static Menu
e_make_period_menu(e)
        Editor *e;
{
        static Menu pmenu;

        if (e==NULL) return(NULL);

        pmenu = menu_create(
                MENU_CLIENT_DATA, e,
                MENU_NOTIFY_PROC, e_set_period,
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
e_make_time_menu(e)
	Editor *e;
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
		xv_destroy(timemenu);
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
			else if (i == 0)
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
		menu_set(item, MENU_CLIENT_DATA, i, MENU_RELEASE, 0);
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

extern Notify_value
done_proc(frame)
	Frame frame;
{
	xv_set(frame, XV_SHOW, FALSE, 0);
	return(NOTIFY_DONE);
}
extern void
e_hide_ampm(c)
	Calendar *c;
{
	Editor *e = (Editor*)c->editor;
	Props *p = (Props*)c->properties;

	if (p->default_disp_VAL == hour24) {
		xv_set(e->ampm, XV_SHOW, FALSE, NULL);
		xv_set(e->minhr, XV_SHOW, FALSE, NULL);
		xv_set(e->time, PANEL_VALUE_DISPLAY_LENGTH, 5, NULL);
		xv_set(e->duration, PANEL_VALUE_DISPLAY_LENGTH, 5, NULL);
	}
	else {
		xv_set(e->ampm, XV_SHOW, TRUE, NULL);
		xv_set(e->minhr, XV_SHOW, TRUE, NULL);
		xv_set(e->time, PANEL_VALUE_DISPLAY_LENGTH, 6, NULL);
		xv_set(e->duration, PANEL_VALUE_DISPLAY_LENGTH, 6, NULL);
	}
}

/* ARGSUSED */
static Panel_setting
validate_num(item, event)
        Panel_item      item;
        Event           *event;
{
        char    *input_str = (char*)xv_get(item, PANEL_VALUE);
        Editor   *e;
	Boolean  error = false;
	char save_str[BUFSIZ];

        /* event proc gets called for down and up event */
        if (event_is_down(event) 
		|| input_str == NULL || input_str[0] == '\0')
                return(panel_text_notify(item, event));

	cm_strcpy(save_str, input_str);
        while (input_str != NULL && input_str[0] != '\0') {
                if (!iscntrl(*input_str) && !isdigit(*input_str)) {
                	e = (Editor *) xv_get(item, PANEL_CLIENT_DATA);
                		notice_prompt(e->frame, (Event *)NULL,
                       		NOTICE_MESSAGE_STRINGS,  MGET("Invalid Input"),
                        	0,
                        	NOTICE_BUTTON_YES,  LGET("Continue") ,
                        0);
			/* overwrite input error */
			save_str[cm_strlen(save_str)-1] = '\0';
			xv_set(item, PANEL_VALUE, save_str, NULL); 
                	return(PANEL_NONE);
		}
		input_str++;
        }
        return(panel_text_notify(item, event));
}

#define TOGGLE_GAP 8
#define COL_GAP    20 

extern caddr_t
make_editor(c)
	Calendar *c;
{

	int x_gap, y_gap, tmp=0, tmp2;
	char *t, wd;
	Font_string_dims dims, dims2, dims3;
	struct pr_size size, size1, size2, size3, size4, size5;
	Xv_Font	pf;
	Rect *rect;
	Props *p = (Props *)c->properties; 
	int row = 1, i;
	int old_win_row_gap, xv_x;
	char label[BUFSIZ];
	int col_setting, max_wid, minhr_wid, ampm_wid, pfdef_wid, pvdl;

	Editor *e = (Editor *) ckalloc(sizeof(Editor));
	e->datefield = ckalloc(sizeof(DateField));
	c->editor = (caddr_t)e;

	repeatstr[0] = "";
	repeatstr[1] = MGET("days");
	repeatstr[2] = MGET("weeks");
	repeatstr[3] = MGET("biweeks");
	repeatstr[4] = MGET("months");
	repeatstr[5] = MGET("years");

	periodstr[0] = MGET("None");
	periodstr[1] = MGET("Daily");
	periodstr[2] = MGET("Weekly");
	periodstr[3] = MGET("Biweekly");
	periodstr[4] = MGET("Monthly");
	periodstr[5] = MGET("Yearly");

	pf = xv_get(c->frame, XV_FONT);
#ifdef OW_I18N
     pfdef_wid = xv_get(pf, FONT_COLUMN_WIDTH);
#else
     pfdef_wid = (int)xv_get(pf, FONT_DEFAULT_CHAR_WIDTH);
#endif

	e->fulleditor = true;
	sprintf(label, "%s %s", 
		MGET("CM Appointment Editor: "), c->view->current_calendar);
	e->frame = xv_create(c->frame, FRAME_CMD,
#ifdef OW_I18N
		WIN_USE_IM, TRUE,
#endif
		FRAME_SHOW_LABEL, TRUE,
		FRAME_CMD_PUSHPIN_IN, TRUE,
		FRAME_SHOW_FOOTER, TRUE,
		XV_LABEL,  label,
		XV_SHOW, FALSE,
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		FRAME_DONE_PROC, done_proc,		
		0);
        e->panel = xv_get(e->frame, FRAME_CMD_PANEL);
	xv_set(e->panel,
		WIN_X, 0,
		WIN_Y, 0,
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		XV_HELP_DATA, "cm:ApptPanel",
		0);

	t =  MGET("Date:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size1.x = dims.width;
	size1.y = dims.height;

	/* STRING_EXTRACTION cm.messages :
	 *
	 * Start = The start or begin time of a calendar appointment.
	 */
	t =  MGET("Start:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size2.x = dims.width;
	size2.y = dims.height;

	/* STRING_EXTRACTION cm.messages :
	 *
	 * End = The end or finish time of a calendar appointment.
	 */
	t =  MGET("End:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size3.x = dims.width;
	size3.y = dims.height;

	/* STRING_EXTRACTION cm.messages :
	 *
	 * What = An appointment; a calendar event. 
	 */
	t =  MGET("What:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size4.x = dims.width;
	size4.y = dims.height;

	t =  MGET("Alarm:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size5.x = dims.width;
	size5.y = dims.height;

	wd = max(max(max(max(size1.x, size2.x), size3.x), size4.x), size5.x) 
			+ c->view->outside_margin;
	x_gap = 10;

	old_win_row_gap = xv_get(e->panel, WIN_ROW_GAP);
	xv_set(e->panel, WIN_ROW_GAP, 0, NULL);
	t = MGET("Date:");
	e->datestr = xv_create(e->panel, PANEL_MESSAGE,
			PANEL_LABEL_STRING, t,
			PANEL_LABEL_BOLD, TRUE,
			XV_X, wd - size1.x,
			XV_Y, xv_row(e->panel, 1),
			XV_HELP_DATA, "cm:DateField",
			0);
	e->datetext = xv_create(e->panel, PANEL_TEXT,
                XV_SHOW, TRUE,
                PANEL_READ_ONLY, /* TRUE, */ FALSE,
                XV_X, (int)xv_get(e->datestr, XV_X) + size1.x + x_gap,
                XV_Y, xv_get(e->datestr, XV_Y),
                PANEL_NOTIFY_STRING, "\n\r\t",
                PANEL_NOTIFY_LEVEL, PANEL_ALL,
                PANEL_NOTIFY_PROC, date_notify,
                XV_HELP_DATA, "cm:DateField",
                0);

	create_datelabel(e->panel, xv_get(e->datetext, XV_X),
                         c->fonts->lucida9, e->datefield);
	set_date_labels(e->datefield, p->ordering_VAL, p->separator_VAL);
	xv_set(e->panel, WIN_ROW_GAP, old_win_row_gap, NULL);

	t =  MGET(" Start:") ;
	e->timestr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size2.x - 2,
		XV_Y, xv_row(e->panel, ++row),
		XV_HELP_DATA, "cm:ApptTime",
		0);
	e->timestack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(e->timestr, XV_X) + size2.x + x_gap,
		XV_Y, xv_row(e->panel, row),
		XV_HELP_DATA, "cm:ApptTime",
		0);

	xv_set(e->timestack, PANEL_ITEM_MENU, e_make_time_menu(e), 0);

	rect = (Rect *) xv_get(e->timestack, PANEL_ITEM_RECT);
	e->time = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 6,
		XV_SHOW, TRUE,
		XV_X, xv_get(e->timestack, XV_X) + 
			rect->r_width + x_gap,
		XV_Y, xv_row(e->panel, row),
		XV_HELP_DATA, "cm:ApptTime",
		0);
	e->ampm = xv_create(e->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS,  MGET(" AM ") ,  MGET(" PM ") , 0,
		XV_X, xv_get(e->time, XV_X) + 
			xv_get(e->time, XV_WIDTH) + x_gap,
		XV_Y, xv_row(e->panel, row),
		XV_HELP_DATA, "cm:ApptTimeUnit",
		0);

	t =  MGET("End:") ;
	e->durstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size3.x,
		XV_Y, xv_row(e->panel, ++row),
		XV_HELP_DATA, "cm:ApptDuration",
        	0);
	e->durationstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(e->timestack, XV_X),
		XV_Y, xv_row(e->panel, row),
		XV_HELP_DATA, "cm:ApptDuration",
		0);

	/*add_duration_strings(e);*/
	xv_set(e->durationstack, PANEL_ITEM_MENU, e_make_duration_menu(e), 0);

	e->duration = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 6,
		XV_X, xv_get(e->time, XV_X),
		XV_Y, xv_row(e->panel, row),
		XV_HELP_DATA, "cm:ApptDuration",
		0);
        e->minhr = xv_create(e->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS,  MGET(" AM ") , MGET(" PM ") , 0,
		XV_X, xv_get(e->ampm, XV_X),
		XV_Y, xv_row(e->panel, row),
		XV_HELP_DATA, "cm:ApptDurationUnit",
         	0);

	e_hide_ampm(c);

	ampm_wid = xv_get(e->ampm, XV_X) + xv_get(e->ampm, XV_WIDTH);
        minhr_wid = xv_get(e->minhr, XV_X) + xv_get(e->minhr, XV_WIDTH);
	if (ampm_wid > minhr_wid) {
                max_wid = ampm_wid - xv_get(e->timestack, XV_X);
		col_setting = ampm_wid + COL_GAP;
	}
        else {
                max_wid = minhr_wid - xv_get(e->timestack, XV_X);
		col_setting = minhr_wid + COL_GAP;
	}
        pvdl = (double)max_wid/pfdef_wid+1;
                
        xv_set(e->datetext, PANEL_VALUE_DISPLAY_LENGTH, pvdl, NULL);

	t =  MGET("What:") ;
	e->whatstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size4.x,
		XV_Y, xv_row(e->panel, ++row),
		XV_HELP_DATA, "cm:WhatField",
		0);

	y_gap = 4;
	e->what[0].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->whatstr, XV_X) + size4.x + x_gap,
			XV_Y, xv_get(e->whatstr, XV_Y),
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[1].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->what[0].item, XV_X),
			XV_Y, xv_get(e->what[0].item, XV_Y) + 
				xv_get(e->what[0].item, XV_HEIGHT) + y_gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[2].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->what[0].item, XV_X), 
			XV_Y, xv_get(e->what[1].item, XV_Y) + 
				xv_get(e->what[1].item, XV_HEIGHT) + y_gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[3].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_X, xv_get(e->what[0].item, XV_X), 
			XV_Y, xv_get(e->what[2].item, XV_Y) +
				xv_get(e->what[2].item, XV_HEIGHT) + y_gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);
	e->what[4].item = xv_create(e->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, pvdl,
			PANEL_VALUE_STORED_LENGTH, WHAT_LEN,
			XV_SHOW, FALSE,
			XV_X, xv_get(e->what[3].item, XV_X),
			XV_Y, xv_get(e->what[3].item, XV_Y) +
				xv_get(e->what[3].item, XV_HEIGHT) + y_gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);

	for (i=0; i<5; i++) 
		e->what[i].itemval[0] = NULL;
	xv_set(e->panel, PANEL_DEFAULT_ITEM, e->what[0].item, NULL);

	y_gap = 9;
	e->box = (Panel_item) xv_create(e->panel, PANEL_LIST,
		PANEL_LIST_DISPLAY_ROWS,	6, 
		XV_X, col_setting,    
		XV_Y, xv_row(e->panel, 1) - y_gap,
		PANEL_CHOOSE_NONE,		TRUE,
		PANEL_NOTIFY_PROC,		e_listbox_notify, 
		PANEL_ITEM_MENU,		(Menu)menu_create(NULL),
		PANEL_CLIENT_DATA,		 c,
		PANEL_LIST_TITLE, 		 MGET("           Appointments") , 
		XV_HELP_DATA,			"cm:AppointmentList",
		0);

	   /* STRING_EXTRACTION cm.labels :
	    *
	    * Appt = Abbreviation for "appointment".
	    *
	    * ToDo = A calendar to-do item, not an appointment but it is like
	    * a reminder, like a list of things to do. 
	    *
	    * My Eyes Only = A "My Eyes Only" calendar appointment can only be
	    * seen or viewed by the owner of that appointment, like a private
	    * appointment.
	    */
        e->appt_type = xv_create(e->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS,  LGET("Appt") ,  LGET("ToDo") , 0,
		PANEL_VALUE, 0,
		XV_Y, xv_get(e->box, XV_Y)+xv_get(e->box, XV_HEIGHT)+10,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptTodoToggle",
         	0);

        e->private = xv_create(e->panel, PANEL_TOGGLE,
		PANEL_CHOICE_STRINGS,  LGET("My Eyes Only") , 0,
		PANEL_VALUE, 0,
		XV_Y, xv_get(e->appt_type, XV_Y),
		XV_HELP_DATA, "cm:Private",
         	0);

	x_gap = 15;
	e->insert_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Insert ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, e_insert_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptAdd",
		0);
	e->delete_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Delete ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, e_delete_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptDelete",
		0);

	e->change_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Change ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, e_change_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptChange",
		0);

	e->clear_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET(" Clear ") ,
		PANEL_LABEL_BOLD, TRUE,
		PANEL_NOTIFY_PROC, e_clear_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptDefaults",
		0);
	e->full_editor_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET("Full Size") ,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, xv_get(e->clear_button, XV_X) + 
			xv_get(e->clear_button, XV_WIDTH) +  x_gap,
		XV_Y, xv_get(e->clear_button, XV_Y), 
		PANEL_NOTIFY_PROC, e_show_full_editor, 
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptFull",
		0);
	tmp2 = (int)xv_get(e->full_editor_button, XV_X) +
		 (int)xv_get(e->full_editor_button, XV_WIDTH); 
	if (tmp < tmp2)
		tmp = tmp2;
	e->abbrev_editor_button = xv_create(e->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,  LGET("Restore Size") ,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, xv_get(e->clear_button, XV_X) + 
			xv_get(e->clear_button, XV_WIDTH) +  x_gap,
		XV_Y, xv_get(e->insert_button, XV_Y), 
		PANEL_NOTIFY_PROC, e_show_abbrev_editor, 
		PANEL_CLIENT_DATA, c,
		XV_SHOW, FALSE,
		XV_HELP_DATA, "cm:ApptAbbrev",
		0);
	tmp2 = (int)xv_get(e->abbrev_editor_button, XV_X) +
		 (int)xv_get(e->abbrev_editor_button, XV_WIDTH); 
	if (tmp < tmp2)
		tmp = tmp2;

	t =  MGET("Alarm:") ;
	e->alarmstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size5.x,
		XV_Y, xv_get(e->what[3].item, XV_Y) +
			 2*xv_get(e->what[3].item, XV_HEIGHT),
		XV_HELP_DATA, "cm:ReminderToggle",
		0);

	e->reminder = xv_create(e->panel, PANEL_TOGGLE,
		PANEL_CHOICE_STRINGS,  LGET("Beep") ,  LGET("Flash") ,  
				LGET("PopUp") ,  LGET("Mail") ,  0,
		XV_X, xv_get(e->what[0].item, XV_X),
		XV_Y, xv_get(e->alarmstr, XV_Y), 
		PANEL_LAYOUT, PANEL_VERTICAL,
		PANEL_FEEDBACK, PANEL_INVERTED,
		PANEL_NOTIFY_PROC, reminder_notify,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ReminderToggle",
		0);

	x_gap = 12;
	y_gap = xv_get(e->reminder, XV_HEIGHT)/4 + 1;
	e->beepadvance = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 3,
		XV_X, xv_get(e->reminder, XV_X)  + 
			xv_get(e->reminder, XV_WIDTH) + x_gap, 
		XV_Y, xv_get(e->reminder, XV_Y) + 8,
		PANEL_NOTIFY_PROC, validate_num,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_CLIENT_DATA, e,
		XV_HELP_DATA, "cm:BeepAdvance",
		0);
	e->beepunitstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(e->beepadvance, XV_X) + 
			xv_get(e->beepadvance, XV_WIDTH) + x_gap,
		XV_Y, xv_get(e->beepadvance, XV_Y),    
                XV_HELP_DATA, "cm:BeepUnit",
                0);

	e->beepunit = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_VALUE_DISPLAY_LENGTH, 4,
		XV_X, xv_get(e->beepunitstack, XV_X) + 
			xv_get(e->beepunitstack, XV_WIDTH) + x_gap,
		XV_Y, xv_get(e->beepadvance, XV_Y),     
		XV_HELP_DATA, "cm:BeepUnit",
		0);
	xv_set(e->beepunitstack, PANEL_ITEM_MENU, 
		e_make_unit_menu(e->beepunit), NULL);

	e->flashadvance = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 3,
		XV_X, xv_get(e->beepadvance, XV_X),
		XV_Y, xv_get(e->beepadvance, XV_Y) + y_gap,
		PANEL_NOTIFY_PROC, validate_num,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_CLIENT_DATA, e,
		XV_HELP_DATA, "cm:FlashAdvance",
		0);
	e->flashunitstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
                XV_X, xv_get(e->beepunitstack, XV_X),
		XV_Y, xv_get(e->flashadvance, XV_Y),
                XV_HELP_DATA, "cm:FlashUnit",
                0);
	e->flashunit = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_VALUE_DISPLAY_LENGTH, 4,
		XV_X, xv_get(e->beepunit, XV_X),
		XV_Y, xv_get(e->flashadvance, XV_Y),
		XV_HELP_DATA, "cm:FlashUnit",
		0);
	xv_set(e->flashunitstack, PANEL_ITEM_MENU,
			 e_make_unit_menu(e->flashunit), NULL);

	e->openadvance = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 3,
		XV_X, xv_get(e->beepadvance, XV_X),
		XV_Y, xv_get(e->flashadvance, XV_Y) + y_gap,
		PANEL_NOTIFY_PROC, validate_num,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_CLIENT_DATA, e,
		XV_HELP_DATA, "cm:OpenAdvance",
		0);
        e->openunitstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
                XV_X, xv_get(e->beepunitstack, XV_X),
		XV_Y, xv_get(e->openadvance, XV_Y),  
                XV_HELP_DATA, "cm:OpenUnit",
                0);
	e->openunit = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_VALUE_DISPLAY_LENGTH, 4,
		XV_X, xv_get(e->beepunit, XV_X),
		XV_Y, xv_get(e->openadvance, XV_Y),  
		XV_HELP_DATA, "cm:OpenAdvance",
		0);
	xv_set(e->openunitstack, PANEL_ITEM_MENU,
                         e_make_unit_menu(e->openunit), NULL);

	e->mailadvance = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 3,
		XV_X, xv_get(e->beepadvance, XV_X),
		XV_Y, xv_get(e->openadvance, XV_Y) + y_gap,
		PANEL_NOTIFY_PROC, validate_num,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_CLIENT_DATA, e,
		XV_HELP_DATA, "cm:MailAdvance",
		0);
        e->mailunitstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
                XV_X, xv_get(e->beepunitstack, XV_X),
		XV_Y, xv_get(e->mailadvance, XV_Y),  
                XV_HELP_DATA, "cm:MailUnit",
                0);
	e->mailunit = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_VALUE_DISPLAY_LENGTH, 4,
		XV_X, xv_get(e->beepunit, XV_X),
		XV_Y, xv_get(e->mailadvance, XV_Y),  
                XV_HELP_DATA, "cm:MailUnit",
                0);
	xv_set(e->mailunitstack, PANEL_ITEM_MENU, 
                         e_make_unit_menu(e->mailunit), NULL); 
/* SCRIPTS
	e->unixadvance = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 3,
		XV_X, xv_get(e->mailadvance, XV_X, 0),
		XV_Y, xv_row(e->panel, 15),
		XV_HELP_DATA, "cm:ScriptAdvance",
		0);
	e->unixunitlabel = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING,  LGET("hours") ,
		PANEL_LABEL_BOLD, TRUE,
		XV_SHOW, TRUE,
		XV_X, xv_get(e->unixadvance,XV_X, 0) + 
			rect->r_width + 10,
		XV_Y, xv_row(e->panel, 15),
		XV_HELP_DATA, "cm:ScriptAdvance",
		0);
*/

/* SCRIPTS

	t =  MGET("Script: ") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	e->unixscriptstr = xv_create(e->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING,  LGET("Script: ") ,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, xv_get(e->appt_type, XV_X),
		XV_Y, xv_row(e->panel, 15),
		XV_HELP_DATA, "cm:ScriptName",
		0);
	e->unixcmd = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 20,
		XV_X, xv_get(e->unixscriptstr, XV_X) + size.x +
			10,
		XV_Y, xv_get(e->unixscriptstr, XV_Y),
		XV_HELP_DATA, "cm:ScriptName",
		0);
*/

	x_gap = 5;

	/* STRING_EXTRACTION cm.messages :
	 *
	 * Repeat = The number of times this calendar event occurs.
	 */
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("mins"), &dims);
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("hrs"), &dims2);
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("days"), &dims3);
	i = max(max(dims.width, dims2.width), dims3.width);

	if ((xv_x = ((int)xv_get(e->beepunit, XV_X) + i + COL_GAP - 2)) < 
		(int)xv_get(e->box, XV_X))
		xv_x = (int)xv_get(e->box, XV_X);
	t =  MGET("Repeat:") ;
        e->periodstack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		PANEL_LABEL_STRING, t,
		XV_X, xv_x,
		XV_Y, xv_get(e->appt_type, XV_Y) + 
			xv_get(e->appt_type, XV_HEIGHT) + COL_GAP - 2,
		PANEL_ITEM_MENU, e_make_period_menu(e),
		XV_HELP_DATA, "cm:RepeatStyle",
		PANEL_VALUE, periodstr[(int)e->periodval],
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:RepeatStyle",
		0);
	xv_set(e->appt_type, XV_X, 
		(int)xv_get(e->periodstack, XV_X), NULL);
	xv_set(e->private, XV_X, 
		xv_get(e->appt_type, XV_X) +
		 xv_get(e->appt_type, XV_WIDTH)+TOGGLE_GAP, NULL);
	i = xv_get(e->private, XV_X) + xv_get(e->private, XV_WIDTH) + TOGGLE_GAP;
	/* i18n layout */
	if (tmp < i)
		tmp = i;

	e->periodunit = xv_create(e->panel, PANEL_MESSAGE,
                PANEL_VALUE_DISPLAY_LENGTH, 4,
                XV_X, xv_get(e->periodstack, XV_X) +
                        xv_get(e->periodstack, XV_WIDTH) + x_gap,
		XV_Y, xv_get(e->periodstack, XV_Y),
		PANEL_CLIENT_DATA, c,
                XV_HELP_DATA, "cm:BeepUnit",
                 0);

	/* STRING_EXTRACTION cm.messages :
	 *
	 * For = How long
	 */
	t =  MGET("For:") ;
	e->scopestack = xv_create(e->panel, PANEL_ABBREV_MENU_BUTTON,
		PANEL_LABEL_STRING, t, 
                XV_X, xv_get(e->periodstack, XV_X),
                XV_Y, xv_get(e->periodstack, XV_Y)
                	+ xv_get(e->periodstack, XV_HEIGHT) + 15,
                PANEL_ITEM_MENU, e_make_scope_menu(e),
		XV_HELP_DATA, "cm:RepeatTimes",
                0);
	rect = (Rect *) xv_get(e->scopestack, PANEL_ITEM_RECT, 0);
	e->scope = xv_create(e->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 8,
		XV_X, xv_get(e->scopestack, XV_X) + rect->r_width + 
				x_gap,
		XV_Y, xv_get(e->scopestack, XV_Y),
		XV_HELP_DATA, "cm:RepeatTimes",
		0);

	rect = (Rect *) xv_get(e->scope, PANEL_ITEM_RECT, 0);
	e->scopeunit = xv_create(e->panel, PANEL_MESSAGE,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, xv_get(e->scope, XV_X) + rect->r_width,
		XV_Y, xv_get(e->scopestack, XV_Y),
		XV_HELP_DATA, "cm:RepeatTimes",
                0);

	t =  MGET("Mail To:") ;
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	e->to = xv_create(e->panel, PANEL_TEXT,
		PANEL_LABEL_STRING,  t,
		PANEL_VALUE_DISPLAY_LENGTH, 15,
		PANEL_VALUE_STORED_LENGTH, BUFSIZ,
		XV_X, xv_get(e->periodstack, XV_X),
		XV_Y, xv_get(e->mailadvance, XV_Y),
		XV_HELP_DATA, "cm:MailAddress",
		0);
	i = (int)xv_get(e->to, XV_X) + (int)xv_get(e->to, XV_WIDTH); 
	if (tmp < i)
		tmp = i;

	(void)xv_get(pf, FONT_STRING_DIMS, MGET("None"), &dims);
	tmp2 = xv_get(e->periodunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("Daily"), &dims);
	tmp2 = xv_get(e->periodunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("Weekly"), &dims);
	tmp2 = xv_get(e->periodunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("Monthly"), &dims);
	tmp2 = xv_get(e->periodunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("Yearly"), &dims);
	tmp2 = xv_get(e->periodunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("days"), &dims);
	tmp2 = xv_get(e->scopeunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("weeks"), &dims);
	tmp2 = xv_get(e->scopeunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("biweeks"), &dims);
	tmp2 = xv_get(e->scopeunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("months"), &dims);
	tmp2 = xv_get(e->scopeunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;
	(void)xv_get(pf, FONT_STRING_DIMS, MGET("years"), &dims);
	tmp2 = xv_get(e->scopeunit, XV_X) + dims.width;
	if (tmp < tmp2)
		tmp = tmp2;

	(void)set_defaults(e);
	xv_set(e->box, PANEL_LIST_WIDTH,  
		tmp - xv_get(e->box, XV_X) + 15, 
		NULL);
	tmp2 = xv_get(e->box, XV_X) + xv_get(e->box, XV_WIDTH);
	if ( tmp < tmp2 ) {
		tmp = tmp2;
	}
	xv_set(e->panel, XV_WIDTH, tmp+40, NULL);
	xv_set(e->frame, XV_WIDTH, tmp+40, NULL);

	ds_position_popup(c->frame, e->frame, DS_POPUP_LOR);

	return (caddr_t)e;
}

extern void
add_times(box)
	Panel_item box;
{
	int k;
	char *buf;
	char *date;
	Abb_Appt *a=NULL, *head=NULL;
	Editor *e;
	Props *p;
	Range range;
	Lines *lines=NULL;
	Uid 	*client_data;

	e = (Editor *) calendar->editor;
	p = (Props *) calendar->properties;

	if ( (date = (char *)get_date_str(p, e->datetext)) == NULL ) {
		return;
	}
	k = (int) cm_getdate((char *)date, NULL);

	xv_set(box, XV_SHOW, FALSE, NULL);
	flush_list(box);

	range.key1 = lowerbound(k);
	range.key2 = next_ndays(k, 1);
	range.next = NULL;
	table_abbrev_lookup_range( calendar->view->current_calendar, 
			&range, &a);

	head = a;
	while(a!=NULL && a->appt_id.tick < range.key2) { 
		lines = text_to_lines(a->what,1);
		if (lines != NULL && lines->s != NULL) {
			buf = (char *) ckalloc(cm_strlen(lines->s) + 18); 
			destroy_lines(lines); lines=NULL;
		}
		else
			buf = (char *) ckalloc(15); 
		format_abbrev_appt(a, buf, false, p->default_disp_VAL);
		client_data = (Uid*)ckalloc(sizeof(Uid));
		client_data->appt_id.tick = a->appt_id.tick;
		client_data->appt_id.key = a->appt_id.key;
		client_data->next = NULL;
		list_add_entry(box, buf, (Pixrect *)NULL, client_data,
			 (int)xv_get(box, PANEL_LIST_NROWS), TRUE);
		free(buf); buf=NULL;
		a = a->next;
	}
	destroy_abbrev_appt(head); 
	xv_set(box, XV_SHOW, TRUE, NULL);
}

/*  consume panel values and store into their respective variables;  used
    for restoration & comparison */

static void 
e_backup_values(d) 
	Editor *d;
{
	int i;
	char *val;
	Calendar *c;

	if(d==NULL) return;
	c  = calendar;
	for (i=0; i < 4; i++) {
		cm_strcpy(d->what[i].itemval, 
		(char *) xv_get(d->what[i].item, PANEL_VALUE));
	}

	cm_strcpy(d->dateval, get_date_str(c->properties, d->datetext));
	cm_strcpy(d->timeval, (char *) xv_get(d->time, PANEL_VALUE));
	d->ampmval = (int) xv_get(d->ampm, PANEL_VALUE);
	cm_strcpy(d->durval, (char *) xv_get(d->duration, PANEL_VALUE));
	d->minhrval = (int) xv_get(d->minhr, PANEL_VALUE);
	d->periodval = periodstr_to_int((char*)xv_get(d->periodunit, PANEL_LABEL_STRING));
	d->remindval = (int) xv_get(d->reminder, PANEL_VALUE);
	val = (char *) xv_get(d->to, PANEL_VALUE);
	if (d->toval != NULL) free(d->toval);
	d->toval = cm_strdup(val);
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
period_notify(d)
	Editor *d;
{


	switch((int)d->periodval) {
		case single:
/*			xv_set(d->scope, PANEL_VALUE, "0", NULL); */
			xv_set(d->scope, PANEL_INACTIVE, TRUE, 0);
			xv_set(d->scopestack, PANEL_INACTIVE, TRUE, 0);
			xv_set(d->scopeunit, PANEL_INACTIVE, TRUE, 0);
			break;
		default:
/*			xv_set(d->scope, PANEL_VALUE,  LGET("forever") , NULL); */
			xv_set(d->scope, PANEL_INACTIVE, FALSE, 0);
			xv_set(d->scopestack, PANEL_INACTIVE, FALSE, 0);
			xv_set(d->scopeunit, PANEL_INACTIVE, FALSE, 0);
			break;
	}
	xv_set(d->scope, PANEL_VALUE, repeatval[(int)d->periodval], 0);
	xv_set(d->scopeunit, PANEL_LABEL_STRING, repeatstr[(int)d->periodval], 0);
}

/* ARGSUSED */
static Notify_value
reminder_notify(item, value, event)
	Panel_item item;
	int	value;
	Event *event;
{
	Calendar *c;
	Editor *e;
	Props *p;
	Boolean set_val = true;

	c = (Calendar *) xv_get(item, PANEL_CLIENT_DATA);
	e = (Editor *) c->editor;
	p = (Props *) c->properties;

	if (mail_on(e)) 
		set_val = false;
	xv_set(e->to, PANEL_INACTIVE, set_val, 0);
	xv_set(e->mailadvance, PANEL_INACTIVE, set_val, 0);
	xv_set(e->mailunit, PANEL_INACTIVE, set_val, 0);
	xv_set(e->mailunitstack, PANEL_INACTIVE, set_val, 0);

	set_val = true;
	if (beep_on(e))
		set_val = false;
	xv_set(e->beepadvance, PANEL_INACTIVE, set_val, 0);
	xv_set(e->beepunit, PANEL_INACTIVE, set_val, 0);
	xv_set(e->beepunitstack, PANEL_INACTIVE, set_val, 0);

	set_val = true;
	if (flash_on(e))
		set_val = false;
	xv_set(e->flashadvance, PANEL_INACTIVE, set_val, 0);
	xv_set(e->flashunit, PANEL_INACTIVE, set_val, 0);
	xv_set(e->flashunitstack, PANEL_INACTIVE, set_val, 0);

	set_val = true;
	if (open_on(e))
		set_val = false;
	xv_set(e->openadvance, PANEL_INACTIVE, set_val, 0);
	xv_set(e->openunit, PANEL_INACTIVE, set_val, 0);
	xv_set(e->openunitstack, PANEL_INACTIVE, set_val, 0);

/* SCRIPTS
	set_val = true;
	if (script_on(e))
		set_val = false;
	xv_set(e->unixscriptstr, PANEL_INACTIVE, set_val, 0);
	xv_set(e->unixcmd, PANEL_INACTIVE, set_val, 0);
	xv_set(e->unixadvance, PANEL_INACTIVE, set_val, 0);
	xv_set(e->unixunitlabel, PANEL_INACTIVE, set_val, 0);
*/

	return(NOTIFY_DONE);
}

static void
set_editor_vals(d, a)
	Editor *d;
	Appt *a;
{
	Attribute *p=NULL;
	char buf[40];
	int i;
	Calendar *c = calendar;
	Props *pr = (Props*)c->properties;

	union {
		int	i;
		struct  Mask	mask;
	} mask_u;

        memset((char *)&mask_u.mask, 0, sizeof(mask));

	xv_set(d->periodunit, PANEL_LABEL_STRING, periodstr[(int)a->period.period], 0);
	xv_set(d->scopeunit, PANEL_LABEL_STRING, repeatstr[(int)a->period.period], 0);
	d->periodval = a->period.period;
	(void) period_notify(d); 
	p = a->attr;
	if (p==NULL) {
		xv_set(d->beepadvance, PANEL_VALUE, "", 0);
		xv_set(d->flashadvance, PANEL_VALUE,"", 0);
		xv_set(d->openadvance, PANEL_VALUE, "", 0);
		xv_set(d->mailadvance, PANEL_VALUE, "", 0);
/* SCRIPTS
		xv_set(d->unixadvance, PANEL_VALUE, "", 0);
*/
	}
		
	while(p != NULL) {
		if (strcmp(p->attr, "bp")==0) {
			i = seconds_to_units(d->beepunit, atoi(p->value));
			sprintf(buf, "%d", i);
			mask_u.mask.bp=1;
			xv_set(d->beepadvance, PANEL_VALUE, buf, 0);
		}
		else if (strcmp(p->attr, "fl")==0) {
			i = seconds_to_units(d->flashunit, atoi(p->value));
			sprintf(buf, "%d", i);
			mask_u.mask.fl=1;
			xv_set(d->flashadvance, PANEL_VALUE, buf, 0);
		}
		else if (strcmp(p->attr, "op")==0) {
			i = seconds_to_units(d->openunit, atoi(p->value));
			sprintf(buf, "%d", i);
			mask_u.mask.op=1;
			xv_set(d->openadvance, PANEL_VALUE, buf, 0);
		}
		else if (strcmp(p->attr, "ml")==0) {
			i = seconds_to_units(d->mailunit, atoi(p->value));
			sprintf(buf, "%d", i);
			mask_u.mask.ml=1;
			xv_set(d->mailadvance, PANEL_VALUE, buf, 0);
			if (p->clientdata != NULL)
				xv_set(d->to, PANEL_VALUE, p->clientdata, 0);
			else
				xv_set(d->to, PANEL_VALUE, "", 0);
		}
/* SCRIPTS
		else if (strcmp(p->attr, "sc")==0) {
			i = seconds_to_hours(atoi(p->value));
			sprintf(buf, "%d", i);
			mask_u.mask.sc=1;
			xv_set(d->unixadvance, PANEL_VALUE, buf, 0);
		}
*/
		p = p->next;
	}
	xv_set(d->reminder, PANEL_VALUE, mask_u.i, 0);
	reminder_notify(d->reminder, mask_u.i, NULL);

	if(a->ntimes == EOT) {
			xv_set(d->scope, PANEL_VALUE,  LGET("forever") , 0);
	}
	else {
		switch(a->ntimes) {
		case 0:
			xv_set(d->scope, PANEL_VALUE, "", 0);
			break;
		default:
			sprintf(buf, "%d", a->ntimes);
			xv_set(d->scope, PANEL_VALUE, buf, 0);
			break;
		}
	}
	if (a->tag->tag == toDo)
		xv_set(d->appt_type, PANEL_VALUE, 1, NULL);
	else
		xv_set(d->appt_type, PANEL_VALUE, 0, NULL);
	if (a->privacy == private)
		xv_set(d->private, PANEL_VALUE, 1, NULL);
	else
		xv_set(d->private, PANEL_VALUE, 0, NULL);

	sprintf(buf,  MGET("Author: %s") , a->author);
	xv_set(d->frame, FRAME_LEFT_FOOTER, buf, 0);

	e_backup_values(d);
}

static void
listbox_action(c, k)
	Calendar *c; Uid *k;
{
	int i;
	Appt *a = NULL;
	Editor *d = (Editor *)c->editor;
	Props *p = (Props *)c->properties;
	int h = hour(k->appt_id.tick);
	int ampm = 0;
	int mn = minute(k->appt_id.tick);
	Lines *lines=NULL, *headlines=NULL;
	char	buf[WHAT_LEN+1];

	if(k == NULL || k->appt_id.tick == EOT) {
		(void)set_defaults(d);
		return;
	}

	if (ca != NULL) {
		destroy_appt(ca);
		ca = NULL;
	}
	table_lookup(c->view->current_calendar, k, &a); 

	ca = a;
	if (a == NULL) {
		(void)set_defaults(d);
		return;
	}

	headlines = lines = text_to_lines(a->what, 5);
	for (i=0; i < 5; i++) {
		if (lines != NULL) {
			if (lines->s != NULL) {
				cm_strcpy(d->what[i].itemval, lines->s);
				xv_set(d->what[i].item, PANEL_VALUE, d->what[i].itemval, 0);
			}
			lines = lines->next;
		}
		else {
			xv_set(d->what[i].item, PANEL_VALUE, "", 0);
		}
	}
	destroy_lines(headlines); headlines=NULL;
	if (p->default_disp_VAL == hour12) {
		if (!adjust_hour(&h)) 
			ampm=1;
		sprintf(buf, "%2d:%02d", h, mn);
		xv_set(d->ampm, PANEL_VALUE, ampm, 0);
	}
	else
		sprintf(buf, "%02d%02d", h, mn);

	if (!a->tag->showtime || magic_time(a->appt_id.tick)) {
		xv_set(d->time, PANEL_VALUE, "", 0);
		xv_set(d->duration, PANEL_VALUE, "", 0);
	}
	else {
		xv_set(d->time, PANEL_VALUE, buf, 0);
		decompose_duration(c, a);
	}

	set_editor_vals(d, a);
/* SCRIPTS
	if (a->script != NULL) {
		xv_set(d->unixcmd, PANEL_VALUE, a->script, 0);
	}
	else {
		xv_set(d->unixcmd, PANEL_VALUE, "", 0);
	}
*/
	set_date_on_panel(a->appt_id.tick, d->datetext, 
			p->ordering_VAL, p->separator_VAL);
}

extern Boolean
showing(tick)
        Tick tick;
{
        int m, mm, y, yy;
        Tick current, day_of_week, montick, suntick;
        struct tm *tm;
	Glance	glance;
	Boolean	is_showing = false;

        current = calendar->view->date;
        tm      = localtime(&tick);
        m       = tm->tm_mon; y = tm->tm_year;
        tm      = localtime(&current);
        mm      = tm->tm_mon; yy = tm->tm_year;
	
	glance = calendar->view->glance;

	switch (glance) {
		case monthGlance:
         		if ((m == mm) && (y == yy))
				is_showing = true;
			break;
		case dayGlance:
			if (m == mm && y == yy && 
				dow(current) == dow(tick))
				is_showing = true;
			break;
		case weekGlance:
			if (y == yy) {
				if ((day_of_week = dow(current)) == 0)
					day_of_week = 7;
				montick = last_ndays(current, day_of_week-1);
				suntick = next_ndays(current, 8-day_of_week); 
				if (tick >= montick && tick <= suntick)
					is_showing = true;
			}
			break;
		case yearGlance:
			is_showing = false;
			break;
		default:
			is_showing = true;
			break;
	}
	return is_showing;
}
static void
display_msg(frame)
	Frame frame;
{
	char	buf[MAXNAMELEN];

	if (ca->what[0] == NULL)
		cm_strcpy(buf,  EGET("Delete Access Denied: Appointment Not Deleted") );
	else
		sprintf(buf,  EGET("Delete Access Denied: '%s' Not Deleted") , ca->what);

	xv_set(frame, FRAME_LEFT_FOOTER, buf, NULL);
}
static void
display_msg2(frame)
	Frame frame;
{
	xv_set(frame, FRAME_LEFT_FOOTER,  EGET("Error in Deletion: Appointment not Deleted") , NULL);
}
extern void
get_range(glance, date, keyrange)
	Glance glance;
	Tick date;
	Keyrange *keyrange;
{
	int day_of_week;
	
	switch(glance) {
		case monthGlance:
			keyrange->tick1 = lowerbound(last_ndays(date, dom(date)-1));
			keyrange->tick2 = next_ndays(keyrange->tick1, monthdays[month(date)-1]+1);
			break;
		case weekGlance:
			day_of_week = (((day_of_week = dow(date)) == 0) ? 6 : 
					--day_of_week);
			keyrange->tick1 = lowerbound(date - (day_of_week * daysec));
			keyrange->tick2 = next_ndays(keyrange->tick1, 8);
			break;
		case dayGlance:
			keyrange->tick1 = lowerbound(date);
			keyrange->tick2 = next_nhours(keyrange->tick1, 25);
			break;
		case yearGlance:
			keyrange->tick1 = lowerbound(jan1(date));
			keyrange->tick2 = lowerbound(nextjan1(date));
			break;
		default:
			keyrange->tick1 = lowerbound(jan1(date));
			keyrange->tick2 = lowerbound(nextjan1(date));
			break;
	}	
}
extern void
update_redisplay_lists(c, list, brlist, addit)
	Calendar *c;
	Abb_Appt *list, *brlist;
	Boolean addit;
{
	Abb_Appt *a = NULL;
	Browser *b = (Browser*)c->browser;
	int start_ind, end_ind;

	/* add appts to interest and index list */

	if (list != NULL) {
		for(a = list; a != NULL;  a = a->next) 
			add_interest(a->appt_id.tick);
		destroy_abbrev_appt(list);
	}


	if (brlist != NULL) {
		for(a = brlist; a != NULL;  a = a->next)  {
			xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE,
					addit, NULL);
			mb_update_segs(b, a->appt_id.tick, a->duration, 
					&start_ind, &end_ind); 
			mb_add_index(start_ind, end_ind); 
		}
		destroy_abbrev_appt(brlist);
	}

		
}
static void
do_lookup(target, keyrange, list)
	char *target; 
	Keyrange *keyrange;
	Abb_Appt **list;

{
	Range     *range;
	Abb_Appt *a=NULL, *last_appt=NULL, *tmp_list= NULL;

	/* initialize */
	if (list != NULL) *list = NULL;
	range = (Range*)ckalloc(sizeof(Range));
	range->key1 = keyrange->tick1;
	range->key2 = keyrange->tick2;
	range->next = NULL;
	table_abbrev_lookup_range(target, range, &tmp_list);
	for (a = tmp_list; a != NULL; a = a->next) {
		if (a->appt_id.key == keyrange->key) {
			if (*list == NULL) { 
				*list = copy_single_abbrev_appt(a);
				last_appt = *list;
			}
			else { /* link in new appt */
				last_appt->next = copy_single_abbrev_appt(a);
				last_appt = last_appt->next;
			}
		}
	}
	free(range);
	destroy_abbrev_appt(tmp_list);
}
	
extern void
setup_redisplay_lists(name, c, p, brshowing, cmshowing, list, brlist, cm_rpc_stat, br_rpc_stat)
	char *name;
	Calendar *c;
	Appt *p;
	Boolean brshowing, cmshowing;
	Abb_Appt **list, **brlist; /* return lists */
	Boolean *cm_rpc_stat, *br_rpc_stat;
{
	Keyrange keyrange;
	Browser *b = (Browser*)c->browser;
	int	vers = 0;
	char	*host;

	/* initialize */
	if (list != NULL) *list = NULL;
	if (brlist != NULL) *brlist = NULL;
	/* get cm list */
	if (cmshowing) {
		keyrange.key = p->appt_id.key;
		keyrange.next = NULL;
		get_range(c->view->glance, c->view->date, &keyrange);
		host = str_to_host(name);
                vers = table_version(host);
                free(host);
		if (vers >= CMS_VERS_3) {
			if (table_abbrev_lookup_key_range(
				c->view->current_calendar,
				&keyrange, list) == status_rpc)
				*cm_rpc_stat = true;
		}
		else 
			do_lookup(c->view->current_calendar, keyrange, list); 
	}

	/* get browser list */
	if (brshowing) {
		keyrange.key = p->appt_id.key;
		keyrange.next = NULL;
		get_range((Glance)(weekGlance), b->date, &keyrange);
		if (vers == 0) {
			host = str_to_host(name);
                	vers = table_version(host);
                	free(host);
		}
		if (vers >= CMS_VERS_3) {
			if (table_abbrev_lookup_key_range(name, &keyrange, 
				brlist) == status_rpc) 
				*br_rpc_stat = true;
		}
		else 
			do_lookup(name, keyrange, brlist); 
	}
}
static void
cleanup(a, list, brlist, reset)
	Appt *a;
	Abb_Appt *list, *brlist;
	Boolean reset;
{
	Calendar *c = calendar;
	Editor *e = (Editor*)c->editor;

	if (reset) {
		c->view->next_alarm=NULL;
		reset_timer();
	}
	if (a != NULL)
		destroy_appt(a);
	if (list != NULL)
		destroy_abbrev_appt(list);
	if (brlist != NULL)
		destroy_abbrev_appt(brlist);
	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
}

#define NOTICE_CANCEL 69

/* ARGSUSED */
static Notify_value
e_delete_proc(item, event)
        Panel_item item;
        Event *event;
{
        int     alert_res=0, i=0;
	char 	*entry_string=NULL;
	Appt	*p = NULL;
        Calendar*c=NULL;
	Editor	*e=NULL;
	Browser	*b=NULL;
	Mbeditor *mbe=NULL;
	Boolean delete_succeeded = false;
	Boolean brshowing = false, cm_rpc_stat = false, br_rpc_stat = false;
	Abb_Appt *list = NULL, *brlist = NULL;
	int start_ind, end_ind;
	Stat stat;
	Uid uid;
	char *user_name, *curr_name;

        c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
        e = (Editor *)c->editor;
        b = (Browser *)c->browser;

	index_list = NULL;
	brshowing = browser_showing(b);

	if ((i = (int)xv_get(e->box, PANEL_LIST_FIRST_SELECTED)) == -1) {
		notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     EGET("Select an Appointment and DELETE again.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
        	return(NOTIFY_DONE);
	}
	listbox_table(e->box, i);
	if(ca == NULL || ca->appt_id.tick == EOT) 
		return NOTIFY_DONE;
	/* set up uid for table_delete */
	uid.appt_id = ca->appt_id;
	uid.next = NULL;
	xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
	if (ca->period.period == single) { /* single appointment */
		if ((stat = table_delete(c->view->current_calendar, &uid, 
					&p)) == status_denied) {
			display_msg(e->frame);
    			xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
			return NOTIFY_DONE;
		}
		if (p == NULL) {
			display_msg2(e->frame);
    			xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
			c->view->next_alarm=NULL;
                	reset_timer();
			return NOTIFY_DONE;
		}
		if (showing(ca->appt_id.tick))
			add_interest (ca->appt_id.tick);
		if (brshowing && showing_browser(b, ca->appt_id.tick)) {
			xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE,
				false, NULL);
			mb_update_segs(b, ca->appt_id.tick,
			 ca->duration, &start_ind, &end_ind);
			mb_add_index(start_ind, end_ind);
		}
		delete_succeeded = true;
	}
	else { /* repeating series */
		entry_string =  (char*)xv_get(e->box, PANEL_LIST_STRING,i);
		alert_res = notice_prompt(e->frame, (Event *)NULL,
			NOTICE_MESSAGE_STRINGS, EGET("The appointment") ,
			entry_string, EGET("is part of a repeating series.\nDo you want to delete?") ,
			0,
			NOTICE_BUTTON_YES,  LGET("This One Only") ,
			NOTICE_BUTTON_NO,   LGET("All") ,
			NOTICE_BUTTON,      LGET("Cancel") , NOTICE_CANCEL,
			0);
		switch(alert_res) {
		case NOTICE_YES:
			if ((stat = table_delete_instance(c->view->current_calendar, 
			    &uid, &p)) == status_denied) { 
				display_msg(e->frame);
    				xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
				return NOTIFY_DONE;
			}
			if (p == NULL) {
				display_msg2(e->frame);
    				xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
				c->view->next_alarm=NULL;
                		reset_timer();
				return NOTIFY_DONE;
			}
			if (showing(ca->appt_id.tick))
				add_interest (ca->appt_id.tick);
			if (brshowing && showing_browser(b, ca->appt_id.tick)) {
				xv_set(b->box, XV_KEY_DATA, 
					KEY_ADD_OR_DELETE, false, NULL);
				mb_update_segs(b, ca->appt_id.tick,
					ca->duration, &start_ind, &end_ind);
				mb_add_index(start_ind, end_ind);
			}
			delete_succeeded = true;
			break;
		case NOTICE_NO:
			setup_redisplay_lists(c->view->current_calendar, 
				c, ca, brshowing, true, &list, &brlist,
				&cm_rpc_stat, &br_rpc_stat);
			if (stat = table_delete(c->view->current_calendar,
				 &uid, &p) == status_denied) {
				display_msg(e->frame);
				cleanup(NULL, list, brlist, false);
				return NOTIFY_DONE;
			}
			if (p == NULL) {
				display_msg2(e->frame);
				cleanup(NULL, list, brlist, true);
				return NOTIFY_DONE;
			}
			update_redisplay_lists(c, list, brlist, false);
			delete_succeeded = true;
			break;
		case NOTICE_CANCEL:
			break;
		}
	}
	if (p != NULL) { 
		if (p->tag->tag == appointment && alist_showing(c->alist)) 
			a_update_alist(c); 
		if (p->tag->tag == toDo && todo_showing(c->todo)) 
			t_update_todo_list(c); 
		destroy_appt(p);
	}

    	/* do this only if at least one delete succeeded */
    	if (delete_succeeded) {
		if (interest_list != NULL)
			redisplay();
		else if (cm_rpc_stat) /* new version acessing old */
			paint_canvas(c);
		add_times(e->box);
		if (index_list != NULL || (brshowing && br_rpc_stat)) {
			if (index_list != NULL)
				mb_redisplay(b);
			else
				mb_paint_canvas(b);
			mbe = (Mbeditor*)b->editor;
			if (mbe_showing(mbe)) {
				mbe_list_flush(mbe->apptbox);
				list_items_selected(b->box, mb_add_times);
				mbe_fillup_calbox(c);
			}
			list_items_selected(b->box, mb_update_busyicon);
		}
    	}

	/* reset alarm only if you are calendar owner */
    	user_name = str_to_name(c->user);
    	curr_name = str_to_name(c->view->current_calendar);
    	if (strcmp(curr_name, user_name) == 0) {
		c->view->next_alarm=NULL;
                reset_timer();
    	}
    	free(user_name); free(curr_name);
    	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
	
    	return(NOTIFY_DONE);
}

/* ARGSUSED */
static Notify_value
e_clear_proc(item, event)
	Panel_item item;
	Event *event;
{
	Calendar *c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
	Editor *d = (Editor*)c->editor;

	(void)set_defaults(d);
	list_deselect_all(d->box);
	if (ca != NULL) {
		destroy_appt(ca);
		ca = NULL;
	}

	return NOTIFY_DONE;
}

/* ARGSUSED */
static Notify_value
e_insert_proc(item, event)
        Panel_item item;
        Event *event;
{
        Appt    *a, *p;
	Lines *lines=NULL;
        Calendar*c;
	Editor	*e;
	Browser	*b;
	Mbeditor *mbe;
	Props *pr;
	Abb_Appt  *list = NULL, *brlist = NULL;
	int start_ind, end_ind, i;
	Boolean brshowing = false, cm_rpc_stat = false, br_rpc_stat = false;
	char 	*buf;
	char *user_name, *curr_name;

        c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);;
	e = (Editor *)c->editor;
	b = (Browser *)c->browser;
	pr = (Props *)c->properties;
	index_list = NULL;
        
        if ((a = panel_to_appt(c)) == NULL)
		return NOTIFY_DONE;


	a->appt_id.key = 0;
	xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
	if (table_insert(c->view->current_calendar, a, &p) == status_denied) {
		xv_set(e->frame, FRAME_LEFT_FOOTER, 
		 EGET("Insert Access Denied: Appointment Not Inserted.") , 0);
		destroy_appt(a);
		xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
		return(NOTIFY_DONE);
	}
	if (p == NULL) {
		xv_set(e->frame, FRAME_LEFT_FOOTER, 
		 EGET("Error in Insertion: Appointment Not Inserted.") , 0);
		xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
		c->view->next_alarm = NULL;
		reset_timer();
		return(NOTIFY_DONE);
	}
	
	brshowing = browser_showing(b);

	if (p->period.period == single) {
		if (showing(a->appt_id.tick))
			add_interest(a->appt_id.tick);
		if (brshowing && showing_browser(b, a->appt_id.tick)) {
			xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, 
				NULL);
			mb_update_segs(b, a->appt_id.tick, a->duration, 
					&start_ind, &end_ind);
			mb_add_index(start_ind, end_ind);
		}
	}
	else {
		setup_redisplay_lists(c->view->current_calendar, c, p,
			 brshowing, true, &list, &brlist, 
			&cm_rpc_stat, &br_rpc_stat);
		update_redisplay_lists(c, list, brlist, true);
	}
	if (index_list != NULL || (brshowing && br_rpc_stat)) {
		if (index_list != NULL)
			mb_redisplay(b);
		else
			mb_paint_canvas(b);
		mbe = (Mbeditor*)b->editor;
		if (mbe_showing(mbe)) {
			mbe_list_flush(mbe->apptbox);
                	list_items_selected(b->box, mb_add_times);
			mbe_fillup_calbox(c);
		}
		list_items_selected(b->box, mb_update_busyicon);
	}
	if (interest_list != NULL)
		redisplay();
	else if (cm_rpc_stat)
		paint_canvas(c);
	add_times(e->box);
	/* select recently inserted appt */
	lines = text_to_lines(a->what,1);
	if (lines != NULL && lines->s != NULL) {
		buf  = (char *) ckalloc(cm_strlen(lines->s) + 18);
		destroy_lines(lines);
	}
	else 
		buf  = (char *) ckalloc(15);
	format_appt(a, buf, pr->default_disp_VAL);
	for (i = xv_get(e->box, PANEL_LIST_NROWS) - 1; i >= 0; i--)
		if (strcmp(buf, (char*)xv_get(e->box, PANEL_LIST_STRING, i)) == 0) {
			xv_set(e->box, PANEL_LIST_SELECT, i, TRUE, NULL);
			if (ca != NULL) 
				destroy_appt(ca);
			ca = p;
			break;
		}
	free(buf);

	user_name = str_to_name(c->user);
	curr_name = str_to_name(c->view->current_calendar);
	if (strcmp(curr_name, user_name) == 0) {
		c->view->next_alarm=NULL;
                reset_timer();
	}
	free(user_name);
	free(curr_name);
	if (p != NULL) {
		if (p->tag->tag == appointment && alist_showing(c->alist)) 
			a_update_alist(c); 
		if (p->tag->tag == toDo && todo_showing(c->todo)) 
			t_update_todo_list(c); 
	}
	
	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);
	
        return(NOTIFY_DONE);
}

static void
update_scope(e)
	Editor *e;
{
	xv_set(e->periodunit, PANEL_LABEL_STRING, NONE, NULL);
	xv_set(e->scope, PANEL_VALUE, "", NULL);
	xv_set(e->scopeunit, PANEL_LABEL_STRING, "", NULL);
	e->periodval = single;
	period_notify(e);
}


/* ARGSUSED */
static Notify_value
e_change_proc(item, event)
        Panel_item item;
        Event *event;
{
        int     alert_res=0, i;
        char    newdate[50], olddate[50];
        Editor  *e=NULL;
        Calendar*c=NULL;
        Browser*b=NULL;
        Mbeditor*mbe=NULL;
        Props *pr;
        Appt    *a=NULL, *p=NULL;
        Boolean  edit_instance = false; /* one in a series */ 
	char *buf;
        Lines *lines=NULL;
	Stat stat;
	char *user_name, *curr_name;
	Uid     *cd;
        
        c = (Calendar*)xv_get(item, PANEL_CLIENT_DATA);
        e = (Editor *) c->editor;
	b = (Browser *)c->browser;
	pr = (Props *)c->properties;
	interest_list = NULL;
	index_list = NULL;

	if (xv_get(e->box, PANEL_LIST_FIRST_SELECTED) == -1) {
                notice_prompt(e->frame, (Event *)NULL,
                    NOTICE_MESSAGE_STRINGS,
                     EGET("Select an Appointment and CHANGE again.") ,
                    0,
                    NOTICE_BUTTON_YES,  LGET("Continue") ,
                    NULL);
                return(NOTIFY_DONE);
        } 
	if ((a = panel_to_appt(c)) == NULL)
		return NOTIFY_DONE;

        if (ca != NULL && ca->appt_id.tick != EOT) {
                if (ca->period.period != single) {
                        alert_res = notice_prompt(e->frame, (Event *)NULL,
                                NOTICE_MESSAGE_STRINGS,
				 EGET("This appointment is part of a\nrepeating series.  Change\njust this one or entire series?") ,
                                0,
                                NOTICE_BUTTON_YES,  LGET("This One Only") ,
				NOTICE_BUTTON_NO,   LGET("All") ,
				NOTICE_BUTTON,	    LGET("Cancel") , NOTICE_CANCEL,
                                0);

			if (alert_res == NOTICE_CANCEL) { 
				destroy_appt(a);
				return(NOTIFY_DONE);
                        }
			if (alert_res == NOTICE_YES) {
				if (ca->period.period == a->period.period) 
					a->period.period = single;
				if (ca->ntimes == a->ntimes) 
					a->ntimes = 0;
				edit_instance = true;
			}
			else {
				/* changed date ? */
				cm_strcpy(newdate, (char*)xv_get(
					e->datetext, PANEL_VALUE));
				format_date2(ca->appt_id.tick, 
					pr->ordering_VAL, pr->separator_VAL,
					olddate);
				if (strcmp(olddate, newdate) != 0) {
					xv_set(e->frame, FRAME_LEFT_FOOTER,
					 EGET("Cannot Change Date on Repeating Series. Delete and Insert New Appt.") , NULL);
					destroy_appt(a);
					return NOTIFY_DONE;
				}
			}
                }
 
		/* editted one of a repeating series */
		if (edit_instance) { 
			xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
			if ((stat = table_change_instance(c->view->current_calendar, 
				&ca->appt_id, a, &p)) == status_denied) {
				xv_set(e->frame, FRAME_LEFT_FOOTER,
				 EGET("Access Denied: Appointment Not Changed") , 0);
				return NOTIFY_DONE;
			}
			if (p == NULL) {
				xv_set(e->frame, FRAME_LEFT_FOOTER,
				 EGET("Error in Change: Appointment Not Changed") , 0);
                                return NOTIFY_DONE;
			}
			update_scope(e);
		}
		else { /* repeating series or single appointment */
			xv_set(e->frame, FRAME_BUSY, TRUE, NULL);
			if ((stat = table_change(c->view->current_calendar, &ca->appt_id, a, 
				&p)) == status_denied) {
				xv_set(e->frame, FRAME_LEFT_FOOTER,
				 EGET("Access Denied: Appointment Not Changed.") , 0); 
				return NOTIFY_DONE; 
			}
			if (p == NULL) {
				xv_set(e->frame, FRAME_LEFT_FOOTER,
				 EGET("Error in Change: Appointment Not Changed") , 0);
                                return NOTIFY_DONE;
			}
		}
	}
	paint_canvas(c);
	add_times(e->box);
	lines = text_to_lines(a->what,1);
        if (lines != NULL && lines->s != NULL) {
                buf  = (char *) ckalloc(cm_strlen(lines->s) + 18);
		destroy_lines(lines);
	}
	else
                buf  = (char *) ckalloc(15);
	format_appt(a, buf, pr->default_disp_VAL);
	for (i = xv_get(e->box, PANEL_LIST_NROWS) - 1; i >= 0; i--)
		if (strcmp(buf, (char*)xv_get(e->box, PANEL_LIST_STRING, i)) == 0) {
			xv_set(e->box, PANEL_LIST_SELECT, i, TRUE, NULL);
			cd = (Uid *)list_client_data(e->box, i);
			if (ca != NULL)
				destroy_appt(ca);
			ca = a;
			/* must do this because of edit instance */
			/* key data changes when 'exception' made */
			ca->appt_id.tick = cd->appt_id.tick;
			ca->appt_id.key = cd->appt_id.key;
			break;
		}
	free(buf);
		
	if (browser_showing(b)) {
		mb_paint_canvas(b);
		mbe = (Mbeditor*)b->editor;
		if (mbe_showing(mbe)) {
			mbe_list_flush(mbe->apptbox);
                	list_items_selected(b->box, mb_add_times);
                	mbe_fillup_calbox(c);
		}
		list_items_selected(b->box, mb_update_busyicon);
	}

	if (p != NULL) {
		if (p->tag->tag == appointment && alist_showing(c->alist)) 
			a_update_alist(c); 
		if (p->tag->tag == toDo && todo_showing(c->todo)) 
			t_update_todo_list(c); 
		destroy_appt(p);
	}

	user_name = str_to_name(c->user);
	curr_name = str_to_name(c->view->current_calendar);
	if (strcmp(curr_name, user_name) == 0) { 
		c->view->next_alarm=NULL;
                reset_timer();
	}
	free(user_name);
	free(curr_name);
	xv_set(e->frame, FRAME_BUSY, FALSE, NULL);

        return(NOTIFY_DONE);
}

/* ARGSUSED */
extern Notify_value
update_handler(me, fd)
        Notify_client me;
        int fd;
{
	Calendar *c = calendar;
	Editor *e= (Editor *)c->editor;
	Browser *b= (Browser *)c->browser;
	Mbeditor *mbe = NULL;

	paint_canvas(c);
	add_times(e->box);
	c->view->next_alarm = NULL;
	reset_timer(); 

	if (b != NULL && b->frame != NULL) {
		initialize_array(b->multi_array, b->segs_in_array);
		xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, NULL);
		list_items_selected(b->box, mb_update_array);
		list_items_selected(b->box, mb_update_busyicon);
		mb_clearchart(b);
		mb_paint_canvas(b);
		if (b->editor != NULL)
			mbe = (Mbeditor*)b->editor;
		if (mbe != NULL && mbe->frame != NULL) {
			mbe_list_flush(mbe->apptbox);
			list_items_selected(b->box, mb_add_times);
                	mbe_fillup_calbox(c);
		}
	}
        return(NOTIFY_DONE);
}

/*      The server calls this routine when an update
        event occurs;  
        It's job is to notify CM asynchronously that an
        update has occurred.  It has to do it this
	way (i.e. raise a signal) because the client
	can't make an rpc call until this procedure call has
	returned to the server.		*/
 
/* ARGSUSED */
extern Update_Status *
update_callback_1(t)
        Table_Res *t;
{
	/*	I should probably put the list of Uids in shared memory;
		It's not doing me much good to drop them on the
		floor.
	*/
	Update_Status status = update_succeeded;
	int pid = getpid();

#if 0
	cm_strcpy(callback_name, t->name);
#endif

	/*
	 * Nuke contents of all caches since the calendar has been modified
	 * We do not know which calendar this notification was for so we
	 * flush all of them.
	 *
	 * XXX dipol: This should be pushed down into the library.  This
	 *	      is the only client code which knows about the cache.
	 */
	 abbcache_flush_all();

	kill(pid, SIGUSR1);
	return (&status);
}

static void
show_editor_items(p, show)
	Editor *p;
{
	xv_set(p->alarmstr, XV_SHOW, show, NULL);
	xv_set(p->reminder, XV_SHOW, show, NULL);
	xv_set(p->beepadvance, XV_SHOW, show, NULL);
	xv_set(p->beepunitstack, XV_SHOW, show, NULL);
	xv_set(p->beepunit, XV_SHOW, show, NULL);
	xv_set(p->flashadvance, XV_SHOW, show, NULL);
	xv_set(p->flashunitstack, XV_SHOW, show, NULL);
	xv_set(p->flashunit, XV_SHOW, show, NULL);
	xv_set(p->openadvance, XV_SHOW, show, NULL);
	xv_set(p->openunitstack, XV_SHOW, show, NULL);
	xv_set(p->openunit, XV_SHOW, show, NULL);
	xv_set(p->mailadvance, XV_SHOW, show, NULL);
	xv_set(p->mailunitstack, XV_SHOW, show, NULL);
	xv_set(p->mailunit, XV_SHOW, show, NULL);
	xv_set(p->alarmstr, XV_SHOW, show, NULL);
	xv_set(p->periodstack, XV_SHOW, show, NULL);
	xv_set(p->periodunit, XV_SHOW, show, NULL);
	xv_set(p->scopestack, XV_SHOW, show, NULL);
	xv_set(p->scope, XV_SHOW, show, NULL);
	xv_set(p->scopeunit, XV_SHOW, show, NULL);
	xv_set(p->to, XV_SHOW, show, NULL);
}

/* ARGSUSED */
extern Notify_value
e_show_full_editor(item, event)
        Panel_item item;
        Event *event;
{
	Calendar *c = (Calendar *) xv_get(item, PANEL_CLIENT_DATA);
	Editor *e = (Editor*)c->editor;
	Props *p = (Props*)c->properties;
	Rect 	e_rect;
	int 	x, y;

	e->fulleditor = true;
	xv_set(e->insert_button, XV_SHOW, false, NULL);
	xv_set(e->delete_button, XV_SHOW, false, NULL);
	xv_set(e->change_button, XV_SHOW, false, NULL);
	xv_set(e->clear_button, XV_SHOW, false, NULL);
	xv_set(e->full_editor_button, XV_SHOW, false, NULL);

	show_editor_items(e, true);

	ds_center_items(e->panel, 12, e->insert_button, e->delete_button,
			e->change_button, e->clear_button, 
			e->abbrev_editor_button, NULL);

	xv_set(e->panel, XV_HEIGHT, xv_get(e->insert_button, XV_Y) +
			xv_get(e->insert_button, XV_HEIGHT)+5, NULL);

	x = (int)xv_get(e->abbrev_editor_button, XV_X) +
		 (int)xv_get(e->abbrev_editor_button, XV_WIDTH); 
	if (x > (int)xv_get(e->panel, XV_WIDTH)) {
		xv_set(e->panel, XV_WIDTH, x+10, NULL);
		xv_set(e->box, PANEL_LIST_WIDTH,  
			x - xv_get(e->box, XV_X) - 25, 
			NULL);
	}

	if (xv_get(e->box, PANEL_LIST_FIRST_SELECTED) == -1) 
		set_default_rems_and_scope(e, p);
	else
		set_editor_vals(e, ca);

	window_fit(e->frame); 

	xv_set(e->insert_button, XV_SHOW, true, NULL);
	xv_set(e->delete_button, XV_SHOW, true, NULL);
	xv_set(e->change_button, XV_SHOW, true, NULL);
	xv_set(e->clear_button, XV_SHOW, true, NULL);
	xv_set(e->abbrev_editor_button, XV_SHOW, true, NULL);


	frame_get_rect(e->frame, &e_rect);
	x = (int)e_rect.r_left;
	y = (int)e_rect.r_top;
	ds_force_popup_on_screen(&x, &y, c->frame, e->frame);

	return NOTIFY_DONE;
}
/* ARGSUSED */
extern Notify_value
e_show_abbrev_editor(item, event)
        Panel_item item;
        Event *event;
{
	Calendar *c = (Calendar *) xv_get(item, PANEL_CLIENT_DATA);
	Editor *e = (Editor*)c->editor;
	Props *p = (Props*)c->properties;
	int x;
	
	e->fulleditor = false;
	show_editor_items(e, false);

	ds_center_items(e->panel, 8, e->insert_button, e->delete_button,
			e->change_button, e->clear_button, 
			e->full_editor_button, NULL);
	x = (int)xv_get(e->full_editor_button, XV_X) +
		 (int)xv_get(e->full_editor_button, XV_WIDTH); 
	if (x > (int)xv_get(e->panel, XV_WIDTH)) {
		xv_set(e->panel, XV_WIDTH, x+10, NULL);
		xv_set(e->box, PANEL_LIST_WIDTH,  
			x - xv_get(e->box, XV_X) - 25, 
			NULL);
	}

	xv_set(e->panel, XV_HEIGHT, xv_get(e->insert_button, XV_Y) +
			xv_get(e->insert_button, XV_HEIGHT)+5, NULL);

	xv_set(e->abbrev_editor_button, XV_SHOW, FALSE, NULL);
	xv_set(e->full_editor_button, XV_SHOW, TRUE, NULL);

	window_fit(e->frame); 


	return NOTIFY_DONE;
}
