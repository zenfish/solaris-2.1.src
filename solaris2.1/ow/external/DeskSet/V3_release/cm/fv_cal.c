#ifndef lint
static  char sccsid[] = "@(#)fv_cal.c 2.26 92/02/20 Copyr 1991 Sun Microsystems, Inc.";
#endif

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include <rpc/rpc.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/textsw.h>
#include <xview/scrollbar.h>
#include <xview/notice.h>
#include <xview/font.h>
#include <ds_listbx.h>
#include "util.h"
#include "log.h"
#include "editor.h"
#include "appt.h"
#include "table.h"
#include "graphics.h"
#include "calendar.h"
#include "timeops.h"
#include "browser.h"
#include "mbeditor.h"
#include "props.h"
#include "gettext.h"

#ifdef __STDC__
#include <stdarg.h>     /* for variable length declarations */
#endif /* __STDC__ */

#ifdef SVR4
#include <sys/param.h>
#endif "SVR4"

extern Calendar *calendar;
extern char	*sys_errlist[];
extern int units_to_secs();
extern int cm_get_boolean_property();


static int
blank_line(l)
	char *l;
{
	char *temp;
	char *copy;

	if (l==NULL) 
		return FALSE;
	copy = cm_strdup(l);
	
	temp = (char *) strtok(copy, " \t");
	free(copy);
	if (temp == NULL)
		return FALSE;
	if (strcmp(temp, "\n")==0)
		return TRUE;
	return FALSE;
}

/*
 * Warn the user about an error.
 */
/* VARARGS1 */
int
#ifdef __STDC__
error_alert(Frame frame, ...)
#else /*  __STDC__ */
error_alert(frame, va_alist)
	Frame		frame;
	va_dcl
#endif /*  __STDC__ */
{
	va_list         args;
	Event           ie;
	char		*p;
	int	status, i;
	char	*array[10];

	i = 0;
#ifdef __STDC__
	va_start(args, frame);
#else /*  __STDC__ */
	va_start(args);
#endif  /*  __STDC__ */
    	while ((p = va_arg(args, char *)) != (char *) 0) 
		array[i++] = p;
	va_end(args);
	array[i] = (char *) 0;
	status = notice_prompt(frame,
		&ie,
		NOTICE_MESSAGE_STRINGS_ARRAY_PTR, array,
		NOTICE_BUTTON_YES,  LGET("Continue") ,
		0);
	switch (status) {
		case NOTICE_YES: return;
		case NOTICE_TRIGGERED: return; 
		case NOTICE_FAILED: alert_failed( EGET("Could not put up alert to warn user of the following condition:\n"), array, "");
			return;
	}
}
static Appt *
get_appointment(a, c)
	Appt **a;
	Calendar	*c;
{
	/*
	 * Get an appointment struct to schedule a dropped appointment message
	 */
	if ((*a = (Appt *) make_appt()) == NULL) {
		error_alert(calendar->frame,  EGET("Unable to allocate appointment") ,
			0);
		return(NULL);
	}
	(*a)->author = cm_strdup((char *)c->user);
}
static void
schedule_appt(c, a, date_buf)
	Calendar	*c;
	Appt		*a;
	char		*date_buf;

{
	Appt	*na=NULL;
	char	buf[100];
	int start_ind, end_ind;
	extern struct drawind *index_list; 
	Browser *b = (Browser*)c->browser;
	Editor *e = (Editor*)c->editor;
	Keyrange kr;

	index_list = NULL;

	if (table_insert(c->view->current_calendar, a, &na)
			 != status_ok) {
		xv_set(e->frame, FRAME_LEFT_FOOTER,
			EGET("Insert Access Denied: Appointment Not Inserted.") , 0);             
		destroy_appt(a); destroy_appt(na);
		return;
	} else {
		sprintf(buf,  MGET("Appointment scheduled:  %s\n") , date_buf);
		xv_set(c->frame, FRAME_LEFT_FOOTER, buf, 0);
	}
	paint_canvas(c);
	if (browser_showing(b) && showing_browser(b, na->appt_id.tick)) {
		xv_set(b->box, XV_KEY_DATA, KEY_ADD_OR_DELETE, true, 
                                NULL);
		mb_update_segs(b, na->appt_id.tick, na->duration, &start_ind, &end_ind);
		mb_add_index(start_ind, end_ind);
		if (index_list != NULL) mb_redisplay(b);
                if (mbe_showing((Mbeditor*)b->editor)) {
			kr.tick1 = b->begin_day_tick;
			kr.tick2 = b->end_day_tick;
			kr.next = NULL;
			if (in_range(&kr, a->appt_id.tick)) 
				reset_scrolling_lists(c);
		}
                list_items_selected(b->box, mb_update_busyicon);
        }
	if (editor_showing(e))
		add_times(e->box);
	if (na != NULL) {
                if (na->tag->tag == appointment && alist_showing(c->alist))
                        a_update_alist(c);
                if (na->tag->tag == toDo && todo_showing(c->todo))
                        t_update_todo_list(c);
        }
	c->view->next_alarm = NULL;
	reset_timer();
	destroy_appt(na); destroy_appt(a);
}

static void
attach_default_reminders(a)
	Appt *a;
{
	char buf[35];
	Attribute *attr;
	int secs;
	Props *p = (Props*)calendar->properties;

	/* Attach default reminders to appt */
	if ( cm_get_boolean_property(property_names[CP_BEEPON]) ) {
		/* allocate space for attr and value */
		attr = make_attr();
		attr->attr = cm_strdup("bp");
		secs = units_to_secs(p->beepunit_VAL, p->beepadvance_VAL);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}
	if ( cm_get_boolean_property(property_names[CP_FLASHON]) ) {
		attr = make_attr();
		attr->attr = cm_strdup("fl");
		secs = units_to_secs(p->flashunit_VAL, p->flashadvance_VAL);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}

	if ( cm_get_boolean_property(property_names[CP_OPENON]) ) {
		attr = make_attr();
		attr->attr = cm_strdup("op");
		secs = units_to_secs(p->openunit_VAL, p->openadvance_VAL);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->next = a->attr;
		a->attr = attr;
	}

	if ( cm_get_boolean_property(property_names[CP_MAILON]) ) {
		attr = make_attr();
		attr->attr = cm_strdup("ml");
		secs = units_to_secs(p->mailunit_VAL, p->mailadvance_VAL);
		sprintf(buf, "%d", secs);
		attr->value = cm_strdup(buf);
		attr->clientdata = (Buffer)malloc(sizeof(char)*cm_strlen(p->mailto_VAL)+1);
		cm_strcpy(attr->clientdata, p->mailto_VAL);
		attr->next = a->attr;
		a->attr = attr;
	}
}

extern int 
drag_load_proc(filename) 
        char *filename;
{ 
        register FILE    *f; 
	register short	nwhat_lines = 0;
	char	*temp, *temp2;
	int	what_len = 0;
	Boolean	set_date=false, set_time=false;
        char    line[200];
	char	date_buf[100];
	char	tmp_buf[100];
	char	lower_case[15];
	char	file[MAXNAMELEN], *ptr;
	int	i;
	Appt    *a;
	Tick 	enddate;
	
	/*
	 * We've had a file dropped on us.  Parse the file to schedule
	 * appointments. 
	 */
	date_buf[0] = '\0';
	for(ptr = filename, i=0; ptr != NULL && *ptr != '\t' && 
		*ptr != ' ' && *ptr != '\0'; i++, ptr++)
		file[i] = *ptr;
	file [i] = '\0';
	while (file != NULL && *file != '\0') {
        	if ((f = fopen(file, "r")) == NULL) {
			error_alert(calendar->frame,  EGET("Unable to open file.") ,
			sys_errlist[errno], 0);
			return(-1); 
		}

		xv_set(calendar->frame, FRAME_BUSY, TRUE, 0);
		if (get_appointment(&a, calendar) == NULL) {
			fclose(f);
			xv_set(calendar->frame, FRAME_BUSY, FALSE, 0);
			return(-1);
		}

		while (fgets (line, sizeof(line), f)) {
		/*
		 * Skip blank lines and lines without leading whitespace
		 */
			if ((*line != ' ' && *line != '\t') || blank_line(line)) {
				nwhat_lines = 0;
				continue;
			}

			/*
			 * Get lower case version of first word on line
			 */
			if ((temp = (char *) strtok(line, " \t")) == NULL)
				continue;
			
			strncpy(lower_case, temp, sizeof(lower_case));
			lowercase(lower_case);

			/*
			 * Check first word
			 */
			if (strcmp(lower_case,  "date:" ) == 0) {
				if (set_date) {
				/*
				 * We've reached another appointment.
				 * Schedule the current and reset.
				 */
					if (!set_time)
						goto ERROR_EXIT;
					attach_default_reminders(a);
					schedule_appt(calendar, a, date_buf);
					if (get_appointment(&a, calendar) == NULL){
						fclose(f);
						xv_set(calendar->frame, FRAME_BUSY,
							FALSE, 0);
						return(-1);
					}
					set_date = set_time = false;
					*date_buf = '\0';
				}
				temp = (char *)strtok(NULL, "\n");
				if (temp != NULL) {
					cm_strcat(date_buf, temp);
					set_date=true;
			}
				nwhat_lines = 0;
	
			} else if (strcmp(lower_case,  "time:" ) == 0 ||
				   strcmp(lower_case,  "start:" ) == 0 ||
				   strcmp(lower_case,  "from:" ) == 0) {
				if (!set_date)
						goto ERROR_EXIT;
				temp = (char *)strtok(NULL, "\n");
				if (temp != NULL) {
					cm_strcpy(tmp_buf, date_buf);
					cm_strcat(tmp_buf, " ");
					cm_strcat(tmp_buf, temp);
					a->appt_id.tick = (int) cm_getdate (tmp_buf, NULL);
					if (a->appt_id.tick < 0)
						goto ERROR_EXIT;
					set_time=true;
				}
				nwhat_lines = 0;

			} else if (strcmp(lower_case,  "end:" ) == 0 ||
				   strcmp(lower_case,  "until:" ) == 0 ||
			   	strcmp(lower_case,  "to:" ) == 0) {
				temp = (char *)strtok(NULL, "\n");
				if (temp != NULL) {
					cm_strcpy(tmp_buf, date_buf);
					cm_strcat(tmp_buf, " ");
					cm_strcat(tmp_buf, temp);
					enddate = cm_getdate(tmp_buf, NULL); 
					if ((a->duration = enddate - a->appt_id.tick) < 0)
						a->duration = (enddate + daysec) - a->appt_id.tick;
				}
				nwhat_lines = 0;

			} else if (strcmp(lower_case,  "duration:" )==0) {
				temp = (char *)strtok(NULL, "\n");
				if (temp != NULL) {
					if ((a->duration = getduration(temp)) < 0)
						goto ERROR_EXIT;
				}
				nwhat_lines = 0;
	
			} else  if (strcmp(lower_case,  "what:" )==0) {
				if ((temp = (char *)strtok(NULL,"\n")) != NULL)
					while (*temp == ' ' || *temp == '\t')
						temp++;
	
				if (a->what != NULL)
					free(a->what);
	
				if (temp == NULL)
					what_len = 3;
				else
					what_len = cm_strlen(temp) + 2;
				a->what = (Buffer) ckalloc(what_len);
				if (temp != NULL)
					cm_strcpy (a->what, temp);
				else 
					a->what[0] = ' ';
				cm_strcat(a->what, "\n");
				nwhat_lines = 1;
			} else if (nwhat_lines > 0 && nwhat_lines < 5) {
				what_len += cm_strlen(temp) + 2;
				temp2 = (char *)strtok(NULL,"\n");
				if (temp2 != NULL)
					what_len += cm_strlen(temp2) + 2;
				a->what = (char *)realloc(a->what, what_len);
	
				cm_strcat (a->what, temp);
				if (temp2 != NULL) {
					cm_strcat (a->what, " ");
					cm_strcat (a->what, temp2);
					cm_strcat(a->what, "\n");
				}
				nwhat_lines++;
			}
		}
		/* more than one name */
		if (ptr != NULL && *ptr != '\0') {
			for(i=0, ptr++; ptr != NULL && *ptr != '\t' && 
				*ptr != ' ' && *ptr != '\0'; i++, ptr++)
				file[i] = *ptr;
			file [i] = '\0';
			set_date = set_time = false;
			attach_default_reminders(a);
			schedule_appt(calendar, a, date_buf);
			*date_buf = '\0';
		}
		else 
			file[0] = '\0';
		fclose(f);
	}
	
	if (!set_date || !set_time)
		goto ERROR_EXIT;
	
	attach_default_reminders(a);
	schedule_appt(calendar, a, date_buf);
	
	xv_set(calendar->frame, FRAME_BUSY, FALSE, 0);
	return(0);

ERROR_EXIT:
	destroy_appt(a);
	error_alert(calendar->frame,  EGET("Unable to schedule appointment.") ,
			 EGET("Invalid appointment format.") , 0);

	xv_set(calendar->frame, FRAME_BUSY, FALSE, 0);
	return(-1);
}


static
getduration(buffer)

	char	*buffer;

{
	register char	*p;
		 char	c;
		 int	n;

	/*
	 * Toss leading white space
	 */
	while (*buffer == ' ' || *buffer == '\t')
		buffer++;

	/*
	 * Get number
	 */
	p = buffer;
	while (isdigit(*p))
		p++;
	if (p == buffer)
		return(-1);
	c = *p;
	*p = '\0';
	n = atoi(buffer);
	*p = c;

	/*
	 * Toss white space between number and unit
	 */
	while (*p == ' ' || *p == '\t')
		p++;

	switch(*p) {

	case 'h':
	case 'H':
		n *= 3600;
		break;
	default:
		n *= 60;
		break;
	}

	return(n);
}

alert_failed(str1, array, str2)
	char	*str1, *str2;
	char	*array[];
{
	int	i = 0;
	(void) fprintf(stderr, str1);
	for (i = 0; array[i] != (char *) 0; i++)
		(void) fprintf(stderr, array[i]);
	(void) fprintf(stderr, str2);
}

