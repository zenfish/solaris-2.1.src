#ident "@(#)main.c	1.17 92/07/14 SMI"


/*
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */


#include <sys/types.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <assert.h>
#include <fcntl.h> 
#include <signal.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <wire/wire.h>
#include "clock.h"

#if !defined (PATH_MAX)
#   define PATH_MAX  _POSIX_PATH_MAX
#endif

/* textdomain for this program */

static char mytextdomain [] = "tnt.newsclock";

#define VERSION_STRING "version 2.0"

#define allocate_tag(psname, cproc, data) {	\
    int tag = wire_AllocateTags(1);		\
    extern void cproc(int, caddr_t);		\
    ps_set_tag(psname, tag);			\
    wire_RegisterTag(tag, cproc, data);		\
}


struct clockargs {
    char *version_present;
    char *reload_present;
    char *seconds_present;
    char *date_present;
    char *face;
    char *timezone;
    char *twelve_hour;
    char *alarm_setting;
    int alarm_hour;
    int alarm_min;
    char *alarm_cmd;
    char *hour_cmd;
    };


char *progname;
struct clockargs args;
wire_Wire ps_wire;
int clock_inst;
char tzenvbuf[1024];
char curtz[1024];


int want_date = FALSE;
int want_seconds = FALSE;
int twelve_hour_mode = FALSE;

int last_month = -1;
int last_day = -1;
int last_h = -1;
int last_m = -1;

void
set_tz(char *tz) {
    strcpy(curtz, tz);
    sprintf(tzenvbuf, "TZ=%s", tz);
    putenv(tzenvbuf);
    tzset();
    }


void
init_tz() {
    char *c = getenv("TZ");
    set_tz(c ? c : "localtime");
    }

void
props_handler(int tag, caddr_t data) {
    int mode;
    int secs;
    int date;
    char tz[1024];
    char *c;

    mode = wire_ReadInt();
    secs = wire_ReadInt();
    date = wire_ReadInt();
    c = wire_ReadString(tz);

    if (strcmp(c, curtz) != 0 ||
	mode != twelve_hour_mode ||
	secs != want_seconds ||
	date != want_date) {
	set_tz(c);
	twelve_hour_mode = mode;
	want_seconds = secs;
	want_date = date;
	last_month = -1;
	last_day = -1;
	last_h = -1;
	last_m = -1;
	}
    }

void
msg_handler(int tag, caddr_t data) {
    int fatal;
    char msg[1024];
    char *c;

    fatal = wire_ReadInt();
    c = wire_ReadString(msg);

    fprintf(stderr, "%s: %s\n", progname, c);

    if (fatal) exit(1);
    }


void
cmd_handler(int tag, caddr_t data) {
    char buf[1024];
    char *c;
    int pid;

    c = wire_ReadString(buf);

    if (strcmp(c, "") == 0)
	return;

    if ((pid = fork()) == 0) {
	int fd;
	char *sh;

	wire_Close(ps_wire);

	fd = open("/dev/null", O_RDONLY);
	assert(fd > 2);
	dup2(fd, 0);
	close(fd);

	fd = open("/dev/console", O_WRONLY);
	assert(fd > 2);
	dup2(fd, 1);
	dup2(fd, 2);
	close(fd);

	sh = getenv("SHELL");
	if (sh == NULL)
	    sh = "/bin/sh";

	execl(sh, sh, "-ce", c, NULL);

	fprintf(stderr, "%s: could not execute shell.\n", progname);
	exit(1);
	}

    if (pid < 0) {
	fprintf(stderr, "%s: could not fork process.\n", progname);
	return;
	}
    }


void
quit_handler(int tag, caddr_t data) {
    wire_Close(ps_wire);
    exit(0);
    }


void
child_handler(int sig) {
    int sts;
    int pid;

    while (1) {
	pid = waitpid(-1, &sts, WNOHANG);
	if (pid <= 0) return;
	}
    }

void
localechanged_handler(int tag, caddr_t data) {
    wire_ExecuteArguments();
    load_strings();
    update_strings(clock_inst);
    }


void
send_tags(void) {
    ps_namedictbegin("clocktags");

    allocate_tag("props_tag", props_handler, NULL);
    allocate_tag("msg_tag", msg_handler, NULL);
    allocate_tag("cmd_tag", cmd_handler, NULL);
    allocate_tag("localechanged_tag", localechanged_handler, NULL);
    allocate_tag("quit_tag", quit_handler, NULL);

    ps_dictenddef();
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }


void
send_args(void) {
    char *cmd;

    wire_ExecuteArguments();

    ps_namedictbegin("clockargs");

    cmd = progname;

    /* remove slashes from cmd unless path is absolute */

    if (cmd[0] != '/') {
	char *t;
	t = strrchr(cmd, '/');
	if (t != NULL)
	    cmd = t + 1;
    }

    ps_namestringdef("command", cmd);
    ps_namebooleandef("seconds", args.seconds_present);
    ps_namebooleandef("date", args.date_present);
    ps_namestringdef("face", args.face);

    ps_namestringdef("timezone", args.timezone);
    if (strcmp(args.timezone, curtz) != 0) set_tz(args.timezone);

    ps_namebooleandef("12hour", args.twelve_hour);
    ps_namestringdef("setting", args.alarm_setting);
    ps_nameintdef("hour", args.alarm_hour);
    ps_nameintdef("minute", args.alarm_min);
    ps_namestringdef("alarm_command", args.alarm_cmd);
    ps_namestringdef("hour_command", args.hour_cmd);

    ps_dictenddef();
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }


int
begin_packages(int reload) {
    char path[PATH_MAX];
    int sync_tag = wire_AllocateTags(1);
    int path_tag = wire_AllocateTags(1);
    int sts;

    ps_begin_system_packages();

    textdomain(mytextdomain);
    /* this is the magic that gets the path from the resources database */
    ps_getBindPath(path_tag, path);
    if (strlen(path)!=0) (void) bindtextdomain(mytextdomain, path); 
    load_strings();

    if (reload || (ps_need_my_package(sync_tag,&sts),sts))
	ps_send_my_package(reload);

    ps_begin_my_package();

    return(FALSE);
    }


void
init_clock(void) {
    clock_inst = wire_AllocateTokens(ps_wire, 1);
    ps_init_clock(clock_inst);
#ifdef DEBUG
    ps_flush_PostScript();
#endif
    }


void
clock_loop(void) {
    while (TRUE) {
	struct timeval wait_tv;
	time_t cl;
	struct tm *t;
	time(&cl); t = localtime(&cl);

	if (want_date && (t->tm_mday != last_day || t->tm_mon != last_month)) {
	    ps_set_date(clock_inst, t->tm_mon, t->tm_mday, t->tm_wday);
	    last_month = t->tm_mon;
	    last_day = t->tm_mday;
	    last_h = -1;
	    last_m = -1;
	    }

	if (t->tm_min != last_m || t->tm_hour != last_h) {
	    if (want_seconds)
		ps_set_time(clock_inst, t->tm_hour, t->tm_min);
	    else
		ps_change_time(clock_inst, t->tm_hour, t->tm_min);
#ifdef DEBUG
	    ps_flush_PostScript();
#endif
	    last_h = t->tm_hour;
	    last_m = t->tm_min;
	    }

	if (want_seconds) {
	    ps_change_secs(clock_inst, t->tm_sec);
#ifdef DEBUG
	    ps_flush_PostScript();
#endif
	    }

	wait_tv.tv_sec = want_seconds ? 1 : 60 - t->tm_sec;
	wait_tv.tv_usec = 0;

	if (!(wire_Notify(&wait_tv)) &&
	    (wire_Errno != wire_EINTR) &&
	    (wire_Errno != wire_ETIMEOUT)) {
	    fprintf(stderr,"NeWSClock: lost connection to server.\n");
	    exit(1);
	    }
	}
    }


int
main(int argc, char *argv[]) {
    wire_AddOption("-v %-",
	(caddr_t) &args.version_present, NULL,
	"-v - print clock version and exit");

    wire_AddOption("-r %-",
	(caddr_t) &args.reload_present, NULL,
	"-r - force reload of clock software");

    wire_AddOption("-seconds %-",
	(caddr_t) &args.seconds_present, NULL,
	"-seconds - display second hand");

    wire_AddOption("-date %-",
	(caddr_t) &args.date_present, NULL,
	"-date - display date");

    wire_AddOption("-face %s",
	(caddr_t) &args.face, NULL,
	"-face name - select clock face");

    wire_AddOption("-timezone %s",
	(caddr_t) &args.timezone, NULL,
	"-timezone name - select timezone");

    wire_AddOption("-alarm %s %d %d %s",
	(caddr_t) &args.alarm_setting, NULL,
	"-alarm setting hour min cmd - set alarm");

    wire_AddOption("-hour %s",
	(caddr_t) &args.hour_cmd, NULL,
	"-hour cmd - set hour command");

    wire_AddOption("-12 %-",
	(caddr_t) &args.twelve_hour, NULL,
	"-12 - sets digital clock to 12 hour display");

    /* set defaults */

    progname = argv[0];

    memset((char *) &args, 0, sizeof(args));

    args.face = "";

    init_tz();
    args.timezone = curtz;

    args.alarm_setting = "";
    args.alarm_hour = 0;
    args.alarm_min = 0;
    args.alarm_cmd = "";

    args.hour_cmd = "";

    if (!wire_ParseArguments(argc, argv)) exit(1);

    if (args.version_present) {
	printf("%s: %s\n", progname, VERSION_STRING);
	exit(0);
	}

    ps_wire = wire_Open(wire_Display());

    if (ps_wire == wire_INVALID_WIRE) {
	fprintf(stderr, "%s: could not connect to server (%s).\n",
	    progname, wire_ErrorString());
	exit(1);
	}

    ps_set_processname();
    send_tags();
    send_args();

    if (begin_packages(args.reload_present != NULL)) {
	fprintf(stderr, "%s: failed to load my package.\n", progname);
	exit(1);
	}

    init_clock();
    signal(SIGCHLD, child_handler);
    clock_loop();
    wire_Close(ps_wire);
    }

/* end of main.c */
