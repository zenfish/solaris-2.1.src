#ifndef lint
static  char sccsid[] = "@(#)convmain.c 2.4 91/04/16 Copyr 1991 Sun Microsystems, Inc.";
#endif

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.  Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
	Government is subject to restrictions as set forth in subparagraph 
	(c)(1)(ii) of the Rights in Technical Data and Computer Software 
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
	NASA FAR Supplement. */

/* 
 * Utility routines that don't involve window code,
 * mostly dealing with appts.  Shared between sched and edsched
 */

#include <stdio.h>
#include <pwd.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#ifdef SVR4
#include <sys/utsname.h> /* SYS_NMLN */
#include <sys/systeminfo.h>
#endif "SVR4"
#include <rpc/rpc.h>
#include <dirent.h>
#include "sched.h"
#include "util.h"
#include "appt.h"

#define lower(c) ((c) | 040)

static int	beep_tool;
static int	open_tool;
static int	flash_tool;
static int	from_today;
static int	behavior;
static time_t	today;
static char	scheddir_name[256];
static char	callog_name[256];
static char	full_name[1024];

static int     yeartime;
static int     weektime;
int   mnth, wdy, dy, yr;

extern char	*getenv();
extern char	*strtok();

static struct Attribute *attr_list;

remove_times(source, dest)

char	*source;
char	*dest;

{
	char	*scanner;
	char	*s_p;
	int	times = 0;
	int	date = FALSE;
	int	date_found = FALSE;
	int	time_found;
	int	i;
	char	*p;

	dest[0] = NULL;

	scanner = strtok(source, " \n");

	while (scanner)
	{
		if (times < 2)
		{
			time_found = FALSE;
			if (p = index(scanner, ':'))
			{
				time_found = TRUE;
				s_p = scanner;
				while (*s_p)
				{
					if (!isdigit(*s_p) && (*s_p != '-') && (*s_p != ':'))
					{
						time_found = FALSE;
						break;
					}
					s_p++;
				}
			}

			if (time_found)
			{
				times++;
				scanner = strtok(NULL, " \n");
				continue;
			}
		}

		if (!date)
		{

			date_found = FALSE;
			for (i = 1; i < 8; i++)
				if (!strcmp(wdaynames[i], scanner) || !strcmp(lwdaynames[i], scanner))
				{
					date_found = TRUE;
					date = TRUE;
					break;
				}

			if (date_found)
			{
				scanner = strtok(NULL, " \n");
				continue;
			}

		}
		
		cm_strcat(dest, scanner);
		cm_strcat(dest, " ");
	

		scanner = strtok(NULL, " \n");
	}
}

statweekly(path)
        char    *path;
{
        struct  stat sbuf;

        stat(path, &sbuf);
        weektime = sbuf.st_mtime;
}

statyearly(path)
        char    *path;
{
        struct  stat sbuf;

        stat(path, &sbuf);
        yeartime = sbuf.st_mtime;
}

convert_day(year, month, day, appt_file)

char	*year;
char	*month;
char	*day;
char	*appt_file;

{
	struct appts	*day_appts;
	struct appts	*save_appts;
	time_t		beginning_time;
	struct tm	conv_tm;
	time_t		duration;
	Appt		appointment;
	char		*scanner;
	int		i;
	extern	char	*monthnames[];
	char		local_buf[8192];

	conv_tm.tm_sec = 0;
	conv_tm.tm_min = 0;
	conv_tm.tm_hour = 0;
	conv_tm.tm_mday = atoi(day);
	
	for (i = 1; i < 13; i++)
		if (!strcmp(monthnames[i], month))
		{
			conv_tm.tm_mon = i - 1;
			break;
		}
	conv_tm.tm_year = atoi(year) - 1900;


	save_appts = day_appts = getappts(appt_file, 0);

	if (day_appts)
	{
		while (day_appts->a_msg)
		{
			if (day_appts->a_time1 < workday)
				day_appts->a_time1 += 720;

			if (day_appts->a_time2 != MAXINT) 
			{
				if ((day_appts->a_time2 < day_appts->a_time1) &&
				    (day_appts->a_time2 < 720))
					day_appts->a_time2 += 720;

				duration = (day_appts->a_time2 - day_appts->a_time1) * 60;
				if (duration < 0)
					duration = 3600;
			}
			else
				duration = 3600;

			if (day_appts->a_clock && (day_appts->a_time1 == MAXINT))
				sleep(0);

			conv_tm.tm_min = day_appts->a_time1 % 60;
			conv_tm.tm_hour = day_appts->a_time1 / 60;

#ifdef SVR4
			beginning_time = time(&conv_tm);
#else
			beginning_time = timelocal(&conv_tm);
#endif "SVR4"

			if (from_today && beginning_time < today)
				 continue;

			/* eliminate quotes from within message */

			scanner = day_appts->a_msg;
			while (*scanner)
			{
				if (*scanner == '"')
					*scanner = '\'';
				scanner++;
			}

			remove_times(day_appts->a_msg, local_buf);

			/* create the appointment struct */

			appointment.tag = 0;
			appointment.appt_id.tick = beginning_time;
			appointment.next = NULL;
			appointment.duration = duration;
			appointment.cancelled = 0; 
			appointment.what = local_buf;
			appointment.details = NULL;
			appointment.mailto = NULL;
			appointment.period = single;
			appointment.ntimes = NULL;
			appointment.author = full_name;
			appointment.owner = full_name;
			appointment.script = NULL;
			appointment.exception = NULL;
			appointment.attr = attr_list;

			/* enter it in the database */

			if (append_log(callog_name, &appointment, add)==EOF) {
				fprintf(stderr, "sched_to_cm: error on file %s during conversion\n", callog_name);
				return;
			}

			/* destroy the struct */

			/* go on to the next appt. */

			day_appts++;
		}
		freeappts(save_appts);
	}
}

do_weekly()

{
	struct appts	*scanner;
	struct tm	conv_tm;
	struct tm	*now;
	char		*c_scanner;
	long		duration;
	long		beginning_time;
	Appt		appointment;
	time_t		local_time;
	time_t		repeater;
	time_t		base;
	char		local_buf[8192];

	local_time = time(0);
	now = localtime(&local_time);
	conv_tm = *now;

	conv_tm.tm_sec = 0;
	conv_tm.tm_min = 0;
	conv_tm.tm_hour = 0;

	base = timelocal(&conv_tm);

	getweekly();

	scanner = weeklymeetings;

	if (scanner)
	{
		while (scanner->a_msg)
		{
			if (scanner->a_time1 < workday)
				scanner->a_time1 += 720;

			if (scanner->a_time2 != MAXINT) 
			{
				if ((scanner->a_time2 < scanner->a_time1) &&
				    (scanner->a_time2 < 720))
					scanner->a_time2 += 720;

				duration = (scanner->a_time2 - scanner->a_time1) * 60;
				if (duration < 0)
					duration = 3600;
			}
			else
				duration = 3600;

			repeater = base  - (conv_tm.tm_wday * (60*60*24)) + (scanner->a_clock - SUNDAY);
			repeater += scanner->a_time1 * 60;

			/* eliminate quotes from within message */

			c_scanner = scanner->a_msg;
			while (*c_scanner)
			{
				if (*c_scanner == '"')
					*c_scanner = '\'';
				c_scanner++;
			}

			remove_times(scanner->a_msg, local_buf);
			/* create the appointment struct */

			appointment.tag = 0;
			appointment.appt_id.tick = repeater;
			appointment.next = NULL;
			appointment.duration = duration;
			appointment.what = local_buf;
			appointment.details = NULL;
			appointment.mailto = NULL;
			appointment.period = weekly;
			appointment.cancelled = 0;
			appointment.ntimes = 999999999;
			appointment.author = full_name;
			appointment.owner = full_name;
			appointment.script = NULL;
			appointment.exception = NULL;
			appointment.attr = attr_list;

			/* enter it in the database */

			append_log(callog_name, &appointment, add);

			/* destroy the struct */

			/* go on to the next appt. */

			scanner++;
		}
	}
}

traverse_tree(year_name)

char	*year_name;

{
	DIR		*year_dir;
	DIR		*month_dir;
	DIR		*day_dir;
	struct dirent	*year_entry;
	struct dirent	*month_entry;
	struct dirent	*day_entry;
	char		month_name[512];
	char		day_name[512];
	char		appt_file[512];
	struct stat	statbuf;
	char		*s_p;
	int		i;

	/* open up the year directory, and walk thru the years */

	if (access(year_name, R_OK))
	{
		printf("skipping year directory %s, could not read\n", year_name);
		return(0);
	}

	year_dir = opendir(year_name);

	/* discard . and .. files */
	readdir(year_dir);
	readdir(year_dir);

	while (year_entry = readdir(year_dir))
	{

		/* validate that the name is an 
		   actual number for a year */

		s_p = year_entry->d_name;

		while (*s_p)
		{
			if (!isdigit(*s_p++))
				break;
		}

		if (*s_p)
			continue;

		sprintf(month_name, "%s/%s", year_name, year_entry->d_name);

		if (access(month_name, R_OK))
		{
			printf("skipping year directory %s, could not read\n", year_entry->d_name);
			continue;
		}

		stat(month_name, &statbuf);
		if (!(statbuf.st_mode & S_IFDIR))
		{
			continue;
		}

		month_dir = opendir(month_name);

		/* discard . and .. files */
		readdir(month_dir);
		readdir(month_dir);

		while (month_entry = readdir(month_dir))
		{

			/* make sure we have a legal month name */
	
			for (i = 1; i < 13; i++)
				if (!strcmp(monthnames[i], month_entry->d_name))
					break;

			if (i == 13)
				continue;

			sprintf(day_name, "%s/%s", month_name, month_entry->d_name);
	
			if (access(day_name, R_OK))
			{
				printf("skipping month directory %s, could not read\n", day_name);
				continue;
			}

			stat(day_name, &statbuf);
			if (!(statbuf.st_mode & S_IFDIR))
			{
				continue;
			}

			printf("processing %s, %s...\n", month_entry->d_name, year_entry->d_name);

			day_dir = opendir(day_name);

			/* discard . and .. files */
			readdir(day_dir);
			readdir(day_dir);

			while (day_entry = readdir(day_dir))
			{

				/* validate that the name is an 
				   actual number for a day */

				s_p = day_entry->d_name;

				while (*s_p)
				{
					if (!isdigit(*s_p++))
						break;
				}
				if (*s_p)
					continue;

				sprintf(appt_file, "%s/%s", day_name, day_entry->d_name);
				convert_day(year_entry->d_name, month_entry->d_name, day_entry->d_name, appt_file);
			}
			closedir(day_dir);
		}
		closedir(month_dir);
	}
	closedir(year_dir);
}



parse_opts(argc, argv)

int	argc;
char	**argv;

{
	scheddir_name[0] = NULL;

	while (argc--)
	{
		if (**argv == '-')
			switch ((*argv)[1]) {

			case 'b' : 	beep_tool = TRUE;
			      		break;

			case 'f' : 	flash_tool = TRUE;
			      		break;

			case 'o' : 	open_tool = TRUE;
			      		break;

			case 'n' : 	from_today = TRUE;
					today = time(0);
			      		break;
			}
		else
			cm_strcpy(scheddir_name, *argv);

		argv++;
	}
	
	if (!scheddir_name[0])
	{
		if (getenv("SCHEDDIR") && *getenv("SCHEDDIR"))
			cm_strcpy(scheddir_name, getenv("SCHEDDIR"));
		else
			sprintf(scheddir_name, "%s/%s", getenv("HOME"), ".scheddir");
	}
}

main(argc, argv)

int	argc;
char	**argv;

{
	struct Attribute *a_p;
	char	machname_buf[65];
	char	user_name[1024];

	parse_opts(--argc, ++argv);

	readrc();

	getdir();

	behavior = 0;
	if (beep_tool)
		behavior |= 0x1;
	if (flash_tool)
		behavior |= 0x2;
	if (open_tool)
		behavior |= 0x4;

	/* if no command line override, use .schedrc options */
	
	if (!behavior)
	{
		if (beepon)
			behavior |= 0x1;
		if (flashon)
			behavior |= 0x2;
		if (autoopen)
			behavior |= 0x4;
	}

	attr_list = NULL;
	if (behavior & 0x1)
	{
		a_p = (struct Attribute *) malloc(sizeof(struct Attribute));
		a_p->next = NULL;
		a_p->attr = "bp";
		a_p->value = "5";
		if (!attr_list)
			attr_list = a_p;
		else
		{
			a_p ->next = attr_list;
			attr_list = a_p;
		}
	}
	if (behavior & 0x2)
	{
		a_p = (struct Attribute *) malloc(sizeof(struct Attribute));
		a_p->next = NULL;
		a_p->attr = "fl";
		a_p->value = "5";
		if (!attr_list)
			attr_list = a_p;
		else
		{
			a_p ->next = attr_list;
			attr_list = a_p;
		}
	}
	if (behavior & 0x4)
	{
		a_p = (struct Attribute *) malloc(sizeof(struct Attribute));
		a_p->next = NULL;
		a_p->attr = "op";
		a_p->value = "5";
		if (!attr_list)
			attr_list = a_p;
		else
		{
			a_p ->next = attr_list;
			attr_list = a_p;
		}
	}

	cm_strcpy(callog_name, get_log(getenv("LOGNAME")));

	if (access(scheddir_name, R_OK))
	{
		printf("cannot read your %s directory\n", scheddir_name);
		exit(1);
	}

	if (access(callog_name, F_OK))
	{
#ifdef SVR4
		(void)sysinfo(SI_HOSTNAME,machname_buf, 65);
#else
		(void)gethostname(machname_buf, 65);
#endif "SVR4"
		sprintf(full_name , "%s@%s", getenv("LOGNAME"), machname_buf);
		start_log(full_name, callog_name);
	}

	/* start walking the tree */

	traverse_tree(scheddir_name);

	/* enter weekly meetings */

	do_weekly();

}
