#ifndef lint
static  char sccsid[] = "@(#)schedule.c 2.18 92/07/29 Copyright Sun Micro";
#endif

/*
 * This file contains the routines that are
 * called by the schedule option in sundiag.
 */

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include "sundiag.h"
#include "sundiag_msg.h"

static int yeartable[2][13] = {
	{ 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
	{ 0, 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
};

struct times { /* To hold the data entered in by the user */
	int	tm_sec;
	int	tm_min;
	int	tm_hour;
	int	tm_mday;
	int	tm_mon;
	int	tm_year;
	int	tm_wday;
	int	tm_yday;
	int	tm_isdst;
	char	*tm_zone;
	long	tm_gmtoff;
} start, stop;

static long timetostart;	/* start time in seconds since Jan. 1,1970 */
static long timetostop; 	/* stop time in seconds since Jan. 1,1970 */

long runtime;	 		/* run time in seconds from now */
long get_run_time();

Frame ttime_frame=NULL;
extern	frame_destroy_proc();		/* declared in panelprocs.c */
static Panel ttime_panel;

Panel_item	schedule_item;
Panel_item	run_time_item;
Panel_item	start_date_item;
Panel_item	start_time_item;
Panel_item	stop_date_item;
Panel_item	stop_time_item;

/******************************************************************************
 * Notify procedure for the "Schedule" button.				      *
 ******************************************************************************/

 /***** global flag(switch) variables. ******/

 int schedule_file		= 0;

 char run_time_file[10]		= "hhh:mm:ss";
 char start_time_file[10]	= "hh:mm:ss";
 char stop_time_file[10]	= "hh:mm:ss";

 char start_date_file[10]	= "mm/dd/yy";
 char stop_date_file[10]	= "mm/dd/yy";


/******* forward references ************/

static ttime_done_proc();
static ttime_cancel_proc();

static get_start_date();
static get_start_time();

static get_stop_date();
static get_stop_time();

/*ARGSUSED*/

ttime_proc()
{
	int which_row=1;
	if (running == GO) return(NOTIFY_DONE);

	if (ttime_frame != NULL)
	  return(NOTIFY_DONE);		/* already up */
	
	ttime_frame = xv_create(sundiag_frame, FRAME_CMD,
		FRAME_SHOW_LABEL, TRUE,
		XV_LABEL,	"Test Schedule Menu",
		WIN_X, (int)((STATUS_WIDTH+PERFMON_WIDTH)*frame_width)+8,
		WIN_Y,	28,
		FRAME_DONE_PROC, frame_destroy_proc, 0);

	ttime_panel = xv_get(ttime_frame, FRAME_CMD_PANEL, 0);

	schedule_item = xv_create(ttime_panel, PANEL_CHOICE,
            	PANEL_LABEL_STRING,     "Schedule Feature:",
	    	PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    	PANEL_VALUE,		schedule_file,
                PANEL_VALUE_X,          xv_col(ttime_panel, 18),
            	XV_Y,                	xv_row(ttime_panel, which_row++), 
	        XV_HELP_DATA,		"sundiag:ScheduleItem",
            	0);

	++which_row;

	run_time_item = xv_create(ttime_panel, PANEL_TEXT,
		PANEL_LABEL_STRING,	"Run Time:",
		PANEL_VALUE,		run_time_file,
		PANEL_VALUE_DISPLAY_LENGTH,	9,
		PANEL_VALUE_STORED_LENGTH,	9,
                PANEL_VALUE_X,          xv_col(ttime_panel, 18),
                XV_Y,                	xv_row(ttime_panel, which_row++), 
	        XV_HELP_DATA,		"sundiag:RunTimeItem",
		0);

	++which_row;

	start_date_item = xv_create(ttime_panel, PANEL_TEXT,
		PANEL_LABEL_STRING,	"Start Date:",
		PANEL_VALUE,		start_date_file,
		PANEL_VALUE_DISPLAY_LENGTH,	8,
		PANEL_VALUE_STORED_LENGTH,	8,
                PANEL_VALUE_X,          xv_col(ttime_panel, 18),
                XV_Y,                	xv_row(ttime_panel, which_row++), 
	        XV_HELP_DATA,		"sundiag:StartDateItem",
		0);

	start_time_item = xv_create(ttime_panel, PANEL_TEXT,
		PANEL_LABEL_STRING,	"Start Time:",
		PANEL_VALUE,		start_time_file,
		PANEL_VALUE_DISPLAY_LENGTH,	8,
		PANEL_VALUE_STORED_LENGTH,	8,
                PANEL_VALUE_X,          xv_col(ttime_panel, 18),
                XV_Y,                	xv_row(ttime_panel, which_row++), 
	        XV_HELP_DATA,		"sundiag:StartTimeItem",
		0);

	++which_row;

	 stop_date_item = xv_create(ttime_panel, PANEL_TEXT,
		PANEL_LABEL_STRING,	"Stop Date:",
		PANEL_VALUE,		stop_date_file,
		PANEL_VALUE_DISPLAY_LENGTH,	8,
		PANEL_VALUE_STORED_LENGTH,	8,
                PANEL_VALUE_X,          xv_col(ttime_panel, 18),
                XV_Y,                	xv_row(ttime_panel, which_row++), 
	        XV_HELP_DATA,		"sundiag:StopDateItem",
		0);

	 stop_time_item = xv_create(ttime_panel, PANEL_TEXT,
		PANEL_LABEL_STRING,	"Stop Time:",
		PANEL_VALUE,		stop_time_file,
		PANEL_VALUE_DISPLAY_LENGTH,	8,
		PANEL_VALUE_STORED_LENGTH,	8,
                PANEL_VALUE_X,          xv_col(ttime_panel, 18),
                XV_Y,                	xv_row(ttime_panel, which_row++), 
	        XV_HELP_DATA,		"sundiag:StopTimeItem",
		0);

	++which_row;

	(void)xv_create(ttime_panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,	"Reset", 
                XV_X,               	xv_col(ttime_panel, 5),
                XV_Y,                	xv_row(ttime_panel, which_row), 
		PANEL_NOTIFY_PROC,	ttime_cancel_proc,
	        XV_HELP_DATA,		"sundiag:SchedResetItem",
		0);
	(void)xv_create(ttime_panel, PANEL_BUTTON,
		PANEL_LABEL_STRING,	"Apply", 
                XV_X,               	xv_col(ttime_panel, 20),
		PANEL_NOTIFY_PROC,	ttime_done_proc,
	        XV_HELP_DATA,		"sundiag:SchedApplyItem",
		0);
	
	window_fit(ttime_panel);
	window_fit(ttime_frame);
	(void)xv_set(ttime_frame, WIN_SHOW, TRUE, 0);
}

/*
 * Come here if cancel key is pressed.
 */
static
ttime_cancel_proc()
{
  	/* if the pushpin is not in then destroy the frame otherwise noop */
  	if ((int)xv_get(ttime_frame, FRAME_CMD_PUSHPIN_IN) == FALSE)
	  frame_destroy_proc(ttime_frame);
}

/* 
 * Process the various values in the scheduler menu.
 */
ttime_process_proc()
{
	if (!run_time_valid(run_time_file))
	{	/* Error */
		(void)confirm("Invalid run time format!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if (!valid(start_date_file, '/'))
	{
		(void)confirm("Invalid start date format!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if (!valid(start_time_file, ':'))
	{	/* Error */
		(void)confirm("Invalid start time format!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if (!valid(stop_date_file, '/'))
	{	/* Error */
		(void)confirm("Invalid stop date format!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if (!valid(stop_time_file, ':'))
	{	/* Error */
		(void)confirm("Invalid stop time format!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}

   if (schedule_file  == TRUE)
   {
	init_times();     /* initialize start and stop structs */
	if ( (get_start_date() == -1) )
	{
		(void)confirm("Invalid start date!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	
	if ( (get_stop_date() == -1) )
	{
		(void)confirm("Invalid stop date!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if ( (get_start_time() == -1) )
	{
		(void)confirm("Invalid start time!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if ( (get_stop_time() == -1) )
	{
		(void)confirm("Invalid stop time!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
	if ( (runtime = get_run_time()) == -1 )
	{
		(void)confirm("Invalid run time!", TRUE);
		schedule_file=FALSE;
		goto format_err;
	}
#ifndef SVR4
	if (timetostart == 0)
		timetostart = timelocal(&start);
	if (timetostop == 0)
		timetostop = timelocal(&stop);
#endif SVR4
	if ( timetostart == timetostop )
		timetostart = timetostop = -1;
   }

format_err:
	if (!tty_mode)
	{
  	  /* if the pushpin is not in then destroy the frame otherwise noop */
  	  if ((int)xv_get(ttime_frame, FRAME_CMD_PUSHPIN_IN) == FALSE)
	    frame_destroy_proc(ttime_frame);
  	}
}


/*
 * Initialize start and stop time 
 * structures to current time.
 */

init_times()
{ 
	struct tm *log_time;
	struct timeval time;

	if ( gettimeofday(&time, (struct timezone *)NULL) < 0 )
	{
		perror("gettimeofday");
		exit(-1);
	}

	log_time = localtime(&time.tv_sec);
	start.tm_sec = stop.tm_sec = log_time->tm_sec;
	start.tm_min = stop.tm_min = log_time->tm_min;
	start.tm_hour = stop.tm_hour = log_time->tm_hour;
	start.tm_mday = stop.tm_mday = log_time->tm_mday;
	start.tm_mon = stop.tm_mon = log_time->tm_mon;
	start.tm_year = stop.tm_year = log_time->tm_year;
	start.tm_wday = stop.tm_wday = log_time->tm_wday;
	start.tm_yday = stop.tm_yday = log_time->tm_yday;
	start.tm_isdst = stop.tm_isdst = log_time->tm_isdst;
#ifndef SVR4
	start.tm_zone = stop.tm_zone = log_time->tm_zone;
	start.tm_gmtoff = stop.tm_gmtoff = log_time->tm_gmtoff;
#endif SVR4
}

/*
 * Is a year a leap year?
 */
isleap(year)
int year;

{
	return((year%4 == 0 && year%100 != 0) || year%100 == 0);
}

/*
 * Determine the day of year given
 * a month and day of month value.
 */
countdays(month, day, year)
int month;
int day;
int year;
{
	int leap;			/* are we dealing with a leap year? */
	int dayofyear;			/* the day of year after conversion */
	int monthofyear;		/* the month of year that we are
					   dealing with */

	/*
	 * Are we dealing with a leap year?
	 */
	leap = isleap(year);

	monthofyear = month;
	dayofyear = day;

	/*
	 * Determine the day of year.
	 */
	while (monthofyear > 0)
		dayofyear += yeartable[leap][monthofyear--];

	return(dayofyear);
}

long
get_run_time()
{
	int hour=0, minute=0, second=0;
	if (!strcmp(run_time_file, "") || !strcmp(run_time_file, "hhh:mm:ss"))
		return(-2);     /* Not an error */
	sscanf(run_time_file,"%03d:%02d:%02d", &hour, &minute, &second);
	if ( hour > 999 || minute > 59 || second > 59 )
		return (-1);	/* Invalid entry */
	else if ( hour == 999 )
		if ( minute || second )
			return -1;	/* Invalid entry */
	second = hour*3600 + minute*60 + second;
	return(second);
}

static
get_start_date()
{
	int month , mday, year;
	if (!strcmp(start_date_file, "") || !strcmp(start_date_file, "mm/dd/yy"))
	{
		timetostart=-1;
		return(0);
	}
	sscanf(start_date_file,"%2d/%2d/%2d", &month, &mday, &year);
	if (month > 12 || year > 99 || (mday > yeartable[isleap(year)][month])) 
		return (-1);	/* Invalid entry */
	start.tm_mon = month-1; /* Since the count starts from 0 */
	start.tm_mday = mday;
	start.tm_year = year;
	start.tm_yday = countdays(month,mday,year);
	timetostart=0;
	return(0);
}

static
get_stop_date()
{
	int month , mday, year;
	if (!strcmp(stop_date_file, "") || !strcmp(stop_date_file, "mm/dd/yy"))
	{
		timetostop=-1;
		return(0);
	}
	sscanf(stop_date_file,"%2d/%2d/%2d", &month, &mday, &year);
	if (month > 12 || year > 99 || (mday > yeartable[isleap(year)][month])) 
		return (-1);	/* Invalid entry */
	stop.tm_mon = month-1;	/* Since the count starts from 0 */
	stop.tm_mday = mday;
	stop.tm_year = year;
	stop.tm_yday = countdays(month,mday,year);
	timetostop=0;
	return(0);
}
static
get_start_time()
{
	int hour=0, minute=0, second=0;
	if (!strcmp(start_time_file, "") || !strcmp(start_time_file, "hh:mm:ss"))
	{
		timetostart=-1;
		return(0);
	}
	sscanf(start_time_file,"%2d:%2d:%2d", &hour, &minute, &second);
	if ( hour > 24 || minute > 59 || second > 59 )
		return (-1);	/* Invalid entry */
	else if ( hour == 24 )
		if ( minute || second )
			return (-1);	/* Invalid entry */
	start.tm_hour = hour;
	start.tm_min = minute;
	start.tm_sec = second;
	timetostart=0;
	return(0);
}

static
get_stop_time()
{
	int hour=0, minute=0, second=0;
	if (!strcmp(stop_time_file, "") || !strcmp(stop_time_file, "hh:mm:ss"))
	{
		timetostop=-1;
		return(0);
	}
	sscanf(stop_time_file,"%2d:%2d:%2d", &hour, &minute, &second);
	if ( hour > 24 || minute > 59 || second > 59 )
		return (-1);	/* Invalid entry */
	else if ( hour == 24 )
		if ( minute || second )
			return (-1);	/* Invalid entry */
	stop.tm_hour = hour;
	stop.tm_min = minute;
	stop.tm_sec = second;
	timetostop=0;
	return(0);
}

/*
 * Returns TRUE if  NULL string or Format is correct, FALSE otherwise.
 */

valid(ptr,ch)
char *ptr;
char ch;
{
	if ( *ptr == 0 ||  ( ch == '/' && !strcmp(ptr, "mm/dd/yy") ) || 
	( ch == ':' && !strcmp(ptr,"hh:mm:ss")) )
		return TRUE; /* If there is no change OR.. */
	else if ( isdigit( ptr[0] ) && isdigit( ptr[1] ) && 
	ptr[2] == ch && isdigit(ptr[3]) && isdigit(ptr[4]) && 
	ptr[5] == ch && isdigit(ptr[6]) && isdigit(ptr[7]) )
		return TRUE; /* .. if its a valid change, return TRUE */
	else
		return FALSE; /* If not its an error. */
}

/*
 * Returns TRUE if  NULL string or Format is correct, FALSE otherwise.
 */

run_time_valid(ptr)
char *ptr;
{
	if ( (*ptr == 0) || !strcmp(ptr,"hhh:mm:ss") )
		return TRUE; /* If there is no change OR.. */
	else if ( isdigit( ptr[0] ) && isdigit( ptr[1] ) && 
	isdigit(ptr[2])  && (ptr[3] == ':') && isdigit(ptr[4]) && 
	isdigit(ptr[5]) && (ptr[6] == ':') &&isdigit(ptr[7]) &&
	isdigit(ptr[8]) ) 
		return TRUE; /* .. if its a valid change, return TRUE */
	else
		return FALSE; /* If not its an error. */
}

/*
 * Read in the entries from the scheduler menu.
 */
static
ttime_done_proc()
{
	sprintf(run_time_file,"%s",(char *)xv_get(run_time_item, PANEL_VALUE));
	sprintf(start_date_file,"%s",(char *)xv_get(start_date_item, PANEL_VALUE));
	sprintf(start_time_file,"%s",(char *)xv_get(start_time_item, PANEL_VALUE));
	sprintf(stop_date_file,"%s",(char *)xv_get(stop_date_item, PANEL_VALUE));
	sprintf(stop_time_file,"%s",(char *)xv_get(stop_time_item, PANEL_VALUE));
   	schedule_file = (int)xv_get(schedule_item, PANEL_VALUE);
	ttime_process_proc();
}

/*
 * Process start,stop and run times.
 */
sched_proc(elapse_count, current_time)
long elapse_count;
long current_time;
{
	static long run_time = 0;
	switch(running)
	{
	case GO:
		run_time += 2;
		if (run_time >= runtime && runtime > 0)
		{
			logmsg(schedule_stop_info, 1, SCHEDULE_STOP_INFO);
			timetostart = -1;
			timetostop = -1;
			stop_proc();
		} else if (current_time >= timetostop)
		{
                    if (timetostop > 0) 
		    {
			logmsg(schedule_stop_info, 1, SCHEDULE_STOP_INFO);
			timetostart = -1;
			timetostop = -1;
			stop_proc();
		    }
		}
		
		break;
	case IDLE:
		run_time = 0;
		if ( current_time >= timetostart)
		{
		    if ( timetostop > 0 && 
			(timetostop <= timetostart ||
			 timetostop <= current_time) )
				break;
                    if (timetostart > 0) 
		    {
			logmsg(schedule_start_info, 1, SCHEDULE_START_INFO);
			timetostart = -1;
			start_proc();
		    }
		}
		break;
	}
}
