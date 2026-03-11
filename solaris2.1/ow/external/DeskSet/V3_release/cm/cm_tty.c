#ifndef lint
static  char sccsid[] = "@(#)cm_tty.c 1.23 92/08/27 Copyr 1991 Sun Microsystems, Inc.";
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
#include <string.h>
#include <rpc/rpc.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include "util.h"
#include "appt.h"
#include "table.h"
#include "timeops.h"

#define		MAX_TIME	365

static char* empty_string();
static int mins_to_seconds();
static void format_menu_item();		/* format date lines */
static void formatheader();		/* format time into ascii date */
static Uid* cm_list[256];		/* list of Uid(tick) pointers for */
					/* each appointment */
static Boolean valid_time();		/* validate time string */
static void real_newline();		/* realize newlines */

static void
format_date(t, order, buf, and_day)
	Tick t; 
	Ordering_Type order;
	char *buf; 
	int and_day;
{
	int m, d, y, wd;
	struct tm *tm;

	buf[0]=NULL;
	tm = localtime(&t);
	m = tm->tm_mon+1;
	d = tm->tm_mday;
	y = tm->tm_year + 1900;
	wd = tm->tm_wday;

	switch(order) {
                case Order_DMY:     
			if (and_day) 
			/* STRING_EXTRACTION cm.messages :
			 *
			 * %s, %d %s %4d is a form of the date format. 
			 * Change this to reflect your local convention.
			 * eg. In the German locale, "%s, %d %s %4d" may be changed
			 * to "%s. %d %s %4d".
			 */
				(void)sprintf(buf, "%s, %d %s %4d", 
						days[wd], d, months[m], y);
			else 
				(void) sprintf(buf, "%s %4d", months[m], y);
                        break;
                case Order_YMD:    
			if (and_day) 
				(void)sprintf(buf, "%s, %4d %s %d", 
						days[wd], y, months[m], d);
			else 
				(void) sprintf(buf, "%4d %s", y, months[m]);
                        break;
                case Order_MDY:   
                default:
			if (and_day) 
				(void)sprintf(buf, "%s, %s %d %4d", 
						days[wd], months[m], d, y);
			else 
				(void) sprintf(buf, "%s %4d", months[m], y);
                        break;
	}

}

int
cm_tty_lookup(target,date,view)
char* target;
char* date;
char* view;
{
	char *buf;
	char date_str[256];
	Abb_Appt *a, *head;
	Range range;
	Lines *lines=NULL;
	Uid* client_data;
	Uid** list  = cm_list;
	int tick;
	int lineno;
	int span = 1;			/* default to single day */
	int day = 0;
	int last_day = -1;
	static char def_view[] = "day";
	int appt_total = 0;
	char default_target[256];

	if (!target) {
		cm_strcpy(default_target,table_get_credentials());
		target = default_target;
	}					/* get user@host name */
	if (!date) tick = now();
	else tick = cm_getdate(date,NULL);
	if (!view) view = def_view;
	if (!strcmp(view,"day")) {
		day = 0;
		span = 1;
	}
	if (!strcmp(view,"week")) {
		day = dow(tick);	/* 0=Sun, 1=Mon,  etc. */
		span = 7;
	}
	if (!strcmp(view,"month")) {
		day = dom(tick) - 1;	/* 1- 31, adjust for no day 0 */
		span = monthlength(tick);
	}
		
	range.key1 = lowerbound(tick - (day * daysec));
	range.key2 = next_ndays(range.key1+1, span);
	range.next = NULL;
	table_abbrev_lookup_range(target, &range, &a);

	head = a;
	lineno = 1;
	memset((char*) cm_list, 0, sizeof cm_list);
					/* clean table for load */
	formatheader(range.key1+1,date_str);
	while(a!=NULL && a->appt_id.tick < range.key2) { 
		appt_total++;
		day = dow(a->appt_id.tick);
		if(day != last_day) {
			formatheader(a->appt_id.tick,date_str);
			fprintf(stdout,	"\nAppointments for %s:\n",date_str);
		}
		last_day = day;
		a->what = empty_string(a->what);
		lines = text_to_lines(a->what,5);
		if (lines != NULL) {
			if (lines->s != NULL) {
				buf = (char *) ckalloc(cm_strlen(lines->s) + 15); 
				buf [0] = '\0';
				format_menu_item(a, buf);
				client_data = (Uid*)ckalloc(sizeof(Uid));
				client_data->appt_id.tick = a->appt_id.tick;
				client_data->appt_id.key = a->appt_id.key;
				client_data->next = NULL;
				*list++ = client_data;
				fprintf(stdout,	"\t%d) %s\n",lineno++,buf);
				while(lines->next) {
					fprintf(stdout,	"\t         %s\n",lines->next->s);
					lines = lines->next;
				}
				fprintf(stdout,	"\n");
				free(buf); buf=NULL;
			}
			destroy_lines(lines); lines=NULL;
		}
		a = a->next;
	}
	destroy_abbrev_appt(head); 
	if(!appt_total) {
		fprintf(stdout,	"\nNo Appointments for %s:\n",date_str);
	}
}

int
cm_delete(target,index)
char* target;				/* target calendar (daemon db) */
int index;				/* index into Uid appt table */
{
	Appt *ca = NULL;		/* dynamic appt ptr */
        int     ntimes=0,j=0;
	Tick	tick=0;
	Appt	*p=NULL;
	Period interval;
	Boolean delete_succeeded = false, single_deleted=true;
	char default_target[256];	

	if (!target) {
		cm_strcpy(default_target,table_get_credentials());
		target = default_target;
	}				/* get user@host name */

        if (--index < 0) return(-1);	/* adjust for 0 based table */

	table_lookup(target, cm_list[index], &ca); 
					/* get appt */
	if(ca != NULL && ca->appt_id.tick != EOT) {
               	if (ca->period.period == single) {
        	       	if (table_delete(target, 
			    &ca->appt_id, &p) == status_denied) {
				if (ca->what[0] == '\0')
					fprintf(stderr,
					"Delete Access Denied: Appointment Not Deleted\n");
				else
					fprintf(stderr, 
					"Delete Access Denied: '%s' Not Deleted\n", ca->what);
			}
                }
                else {
			fprintf(stderr,
                                "The appointment %s",ca->what);
			fprintf(stderr,
				"is part of a repeating series.\n");
			fprintf(stderr,
				"Do you want to delete all of them?\n");

                       	switch(getc(stdin)) {
                        case 'y':
                        case 'Y':
                        	if (table_delete(target,
					 &ca->appt_id, &p) == status_denied) {
					if (ca->what[0] == '\0')
						fprintf(stdout,
						"Delete Access Denied: Appointment Not Deleted\n");
					else
						fprintf(stdout,
						"Delete Access Denied: '%s' Not Deleted\n", ca->what);
				}
				else single_deleted = false;
                                break;
			default:
                		if (table_delete_instance(target, 
					&ca->appt_id, &p) == status_denied) {
					if (ca->what[0] == '\0')
						fprintf(stdout,
						"Delete Access Denied: Appointment Not Deleted\n");
					else
						fprintf(stdout, 
						"Delete Access Denied: '%s' Not Deleted\n", ca->what);
				}
                                break;
                        }
		}
	}
	if (p != NULL) {
		if (!single_deleted) {
			tick = p->appt_id.tick;
			ntimes = p->ntimes;
			interval = p->period;
			for(j = 0; j <= ntimes; j++) {
				tick = next_tick(tick, interval);
			}
		}
		destroy_appt(p);
		p = NULL;
		delete_succeeded = true;
	}
	return(0);
}

static void
format_menu_item(a, b)
	Abb_Appt *a; char *b;
{
	int endhr, endmn, hr, mn, tick;
	Lines *lines=NULL;

	if(a==NULL || b==NULL) return;
	tick = a->appt_id.tick;
  	hr = hour(tick);
  	mn = minute(tick);
  	endhr = hour(tick+a->duration);
	endmn = minute(tick+a->duration);
	if (a->tag->showtime && !magic_time(tick)) {
		hr = hours_to_ampm(hr,0);
		endhr = hours_to_ampm(endhr,0);
					/* convert to AM/PM time */
		sprintf(b, "%2d:%02d-%d:%02d ", hr, mn, endhr, endmn);
	}
	a->what = empty_string(a->what);
	lines = text_to_lines(a->what, 1);
	if (lines != NULL) {
		if (lines->s != NULL) {
			(void) cm_strcat(b, lines->s); 
		}
		destroy_lines(lines);
	}
}

/*
*	Build ascii date/time line from integer (tick)
*/
static void
formatheader(tick, buf)
	Tick tick; char *buf;
{
	int mn, dm, dy, yr;
	if (buf==NULL) return;
	
	dy	= dow(tick);
	mn	= month(tick);
	dm	= dom(tick);
	yr	= year(tick);
	buf[0]	= NULL;
	(void) sprintf(buf, "%s %s %d, %d", days2[dy], months[mn], dm, yr);
}
	
int 
cm_tty_insert(target,date,start,end,what)
char* target;
char* date;
char* start;
char* end;
char* what;
{
	static char empty[] = "\0";
	static char scope[] = "forever";
	char date_str[256];
	char buf[35];
	char default_target[256];
	int tick;
        Appt    *a, *p;
	Attribute *attr;
	Lines *lines=NULL;
	char	*s1=NULL, *s2=NULL, *s3=NULL, *s4=NULL, *s5=NULL;
	char	*m1=NULL;
	char	*startval=NULL, *endval = NULL;
	int	l=0, secs=0, next=0, alert_res=0;

	int	beep_advance = 5;
	int	flash_advance = 5;
	int	open_advance = 5;
	int	mail_advance = 5;
	int	beep_on = 1;
	int	flash_on = 1;
	int	open_on = 1;
	int	mail_on = 0;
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

	if (!target) {
		cm_strcpy(default_target,table_get_credentials());
		target = default_target;
	}				/* get user@host name */

	if (!date) tick = now();
	else tick = cm_getdate(date,NULL);

	startval = start;
	endval  = end;
	formatheader(tick,date_str);

	if (startval != NULL && *startval != '\0') {
		if (valid_time(startval)) 
			(void) sprintf(buf, "%s %s", date_str, startval);

		else { 
			fprintf(stderr,
				"Error in Starting Time...");
                        return(-1);
                }
		if (endval != NULL && *endval != '\0') {
			if (!valid_time(endval)) {
                		fprintf(stderr,
                        		"Error in Ending Time...");
                		return(-1);
			}
		}
	}
	else if (endval != NULL && *endval != '\0') {
	/* if start time is null but there is an end time: error */
		fprintf(stderr,
			"Specify a Starting Time...");
                        return(-1);
	}
	else {
	/* if start time and end times are null then showtime is false */
		showtime = false;
		(void) sprintf(buf, "%s 3:41 am", date_str);
	}

	/* create appt, build up date/time string from panel, send it 
		through parser to get a tick.		 */

	a = make_appt(appointment);
	a->author = target;
	a->appt_id.tick = (int) cm_getdate(buf, NULL);
	if(a->appt_id.tick < 0) {
		destroy_appt(a);
		fprintf(stderr,
			"Error in Date Field...");
		return(-1);
	}

	/* stuff in what strings */

	real_newline(what);		/* realize newlines */
	what = empty_string(what);
	l = cm_strlen(what);
	a->what = (char *) ckalloc(l + 15);
	cm_strcpy(a->what,what);
	empty_string(a->what);

	/* Period Exclusive Choice */
	a->period.period = single;
	if (a->period.period != single) {
		if(strcmp(scope, "forever")==0) {
			a->ntimes=EOT;
		}
		else {
			a->ntimes = atoi(scope);
		}
	}

	/* Duration: */
	if (endval != NULL && *endval != '\0') {
		(void) sprintf(buf, "%s %s", date_str,  endval);

		next = (int) cm_getdate(buf, NULL);
		if (next < a->appt_id.tick) {
			fprintf(stderr,
				"This appointment has an end\n");
			fprintf(stderr,
				"time earlier than its begin\n");
			fprintf(stderr,
				"time.  Do you want to schedule\n");
			fprintf(stderr,
				"it into the next day?  ");
			alert_res = getchar();
			switch(alert_res) {
				case 'y':
					next = next_ndays(a->appt_id.tick, 1);
					format_date(next, Order_MDY, buf, 1);
					(void) cm_strcat(buf, " ");
					(void) cm_strcat(buf, endval);
					a->duration =
						(int)cm_getdate(buf, NULL) - a->appt_id.tick;
					break;
				default:
					destroy_appt(a); 
					return(-1);
			}
		}
		else {
			a->duration = next - a->appt_id.tick;
		}
	}
	/* start and end times are NULL. */
	else if (!showtime)  {
		a->duration = (long)minsec;
		a->tag->showtime = false;
	}
	else /* NULL end time with valid start time */ 
		a->duration = 0;


	/* Reminder Non-exclusive Choice */
	if (beep_on) {
		attr = make_attr();
		attr->attr = cm_strdup("bp");
		secs = mins_to_seconds(beep_advance);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}
	if (flash_on) {
		attr = make_attr();
		attr->attr = cm_strdup("fl");
		secs = mins_to_seconds(flash_advance);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}
	if (open_on) {
		attr = make_attr();
		attr->attr = cm_strdup("op");
		secs = mins_to_seconds(open_advance);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
		}
	if (mail_on) {
		/* To Field */
		m1 = target;
		l = cm_strlen(m1);
		if(l) {
			attr = make_attr();
			attr->attr = cm_strdup("ml");
			secs = hours_to_secs(mail_advance);
			sprintf(buf, "%d", secs);
			attr->value = cm_strdup(buf);
			attr->clientdata = cm_strdup(m1);
			attr->next = a->attr;
			a->attr = attr;
		}
	}
        if (table_insert(target, a, &p) == status_denied) {
			fprintf(stderr,
				"Insert Access Denied: ");
			fprintf(stderr,
				"Appointment Not Inserted.\n");
			return(-1);
	}
	return(0);
}

static Boolean
valid_time(time_str)
	char *time_str;
{
	char 	*ptr;
	int 	time;

	for (ptr = time_str; ptr != NULL && *ptr != '\0'; ptr++) {
		if (*ptr == ':' || *ptr == ' ') continue;	
		if (!strcmp(ptr,"am")) break;
		if (!strcmp(ptr,"AM")) break;
		if (!strcmp(ptr,"pm")) break;
		if (!strcmp(ptr,"PM")) break;
		if (*ptr <  '0' || *ptr > '9')
			return false;
	}
	return true;
}

/*
*	Realize newlines in what string
*/

static void
real_newline(string)
char* string;
{
	char* from = string;
	char* to = string;

	while (*from) {
		switch (*from++) {
		case '\\':		/* handle backslash escapes */
			switch (*from++) {
			case 'n':
				*to++ = '\n';
				break;
			case 't':
				*to++ = '\t';
				break;
			default:
				*to++ = *(from-1);
			}
			break;
		default:
			*to++ = *(from-1);
					/* just copy existing character */
			break;
		}
	}
	*to = '\0';			/* tag end of string */
}

static int
hours_to_secs(n)
        int n;
{
        return(n *(int)hrsec);
}

static int
mins_to_seconds(n)
	int n;
{
	return(n *(int)minsec);
}

/*
*	Convert 24 hour time to meridian (AM/PM) time
*/

extern int
hours_to_ampm(hour,ampm)
int hour;
int* ampm;
{

	int dummy = 0;

	if (!ampm) ampm = &dummy;	/* they don't care about ampm */

	if (hour<0) return 0;		/* no negative time */
	if (hour<12) {
		*ampm = 0;		/* 0 = AM */
		if (hour == 0) hour = 12;
					/* zero is 12:00 AM (midnight) */
		return(hour);
	}
	if (hour<24) {
		*ampm = 1;		/* 1 = PM */
		hour-=12;		/* adjust for PM */
		if (hour == 0) hour = 12;
					/* zero is 12:00 PM (noon) */
		return(hour);
	}
	return(0);			/* range error */
}

static char*
empty_string(str)
	char *str;
{
	if (str==NULL) return(NULL);
	if (str[0] == '\0') {
		str[0] = ' ';
		str[1] = '\0';
	}
	return str;
}
extern void
init_strings()
{
        days2[0] = "Sunday";
        days2[1] = "Monday";
        days2[2] = "Tuesday";
        days2[3] = "Wednesday";
        days2[4] = "Thursday";
        days2[5] = "Friday";
        days2[6] = "Saturday";
        days2[7] = "Sunday";

        months[1] = "January";
        months[2] = "February";
        months[3] = "March";
        months[4] = "April";
        months[5] = "May";
        months[6] = "June";
        months[7] = "July";
        months[8] = "August";
        months[9] = "September";
        months[10] ="October";
        months[11] ="November";
        months[12] = "December";
}
