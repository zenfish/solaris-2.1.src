/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)cl_printer_impl.h 1.10 92/10/13 SMI"

#ifndef _cl_printer_impl_h
#define _cl_printer_impl_h

#define PRT_MAXSTRLEN 256
#define PRT_UNIVERSAL_ADDR_SIZE	33

#define PRT_SUCCESS		0
#define PRT_METHODFAIL		1

#define	PRT_LPSYSTEM		"lpsystem"
#define	PRT_LPSYSTEM_A		"lpsystem -A"
#define PRT_LPFILTER		"lpfilter"
#define	PRT_LPADMIN		"lpadmin"
#define PRT_SACADM		"sacadm"
#define PRT_PMADM		"pmadm"
#define PRT_TCP_PORTMON		"tcp"
#define	PRT_CHOWN		"chown"
#define	PRT_CHMOD		"chmod"


#define	PRT_LPSTAT_ACCEPT	"lpstat -a"
#define	PRT_LPSTAT_LIST		"lpstat -p -D"
#define	PRT_LPSTAT_LIST_NODESC	"lpstat -p"
#define	PRT_LPSTAT_LIST_DEVS	"lpstat -s"
#define	PRT_LPSTAT_VIEW		"lpstat -D -l -p"
#define	PRT_LPSTAT_VIEW_DEFAULT	"lpstat -d"
#define PRT_SACADM_LIST		"sacadm -l"
#define PRT_PMADM_LIST		"pmadm -l"
#define	PRT_SAC_TCP_CREATE	"sacadm -a -p tcp -t listen -c \"/usr/lib/saf/listen tcp\" -v `nlsadmin -V`"

#define PRT_PM_ADD		"pmadm -a -p tcp -s %s -i root"
#define	PRT_PM_LS5		PRT_PM_ADD" -m `nlsadmin -o /var/spool/lp/fifos/listenS5` -v `nlsadmin -V`"
#define	PRT_PM_LBSD		PRT_PM_ADD" -m `nlsadmin -o /var/spool/lp/fifos/listenBSD -A '\\x%s'` -v `nlsadmin -V`"

#define	PRT_PM_L0		PRT_PM_ADD" -m `nlsadmin -c /usr/lib/saf/nlps_server -A '\\x%s'` -v `nlsadmin -V`"

#define PRT_PM_VERSION		" -v `nlsadmin -V`"

#define	PRT_FILTERDIR		"/etc/lp/fd"

#define	PRT_LP			"lp"
#define PRT_LPD			"lpd"
#define	PRT_SVC0		"0"

#define	PRT_PORT_ACLS		"600"
#define	PRT_PORT_ACLS_ORIG	"666"

#define	PRT_LINEPRINTER_PORT_NUM	"0203"
#define	PRT_SERVICE0_PORT_NUM		"0ACE"

#define	PRT_DEF_RESTARTS		"999"

#define	PRT_LISTENBSD		"listenBSD"
#define	PRT_LISTENS5		"listenS5"
#define PRT_LISTEN0		"nlps_server"


#define	PRT_LISTING_PRINTER	"printer"
#define PRT_LISTING_BOGUS_PRT	"new printer"
#define	PRT_LISTING_DESCRIPTION	"Description:"
#define	PRT_PRINTER_PATH	"/etc/lp/printers"
#define	PRT_REMOTE_KEYWORD	"system for"
#define	PRT_LOCAL_KEYWORD	"device for"
#define	PRT_VIEW_PRINTER_TYPE	"Printer types"
#define PRT_VIEW_PRINTER_INTERFACE	"Interface"
#define PRT_INTERFACE_NEWSPRINT	"/etc/lp/model/newsprint"
#define	PRT_VIEW_CONTENT_TYPE	"Content types"
#define	PRT_VIEW_USERS		"Users allowed"
#define PRT_VIEW_BANNER		"Banner"
#define	PRT_VIEW_FAULT_NOT	"On fault"
#define	PRT_VIEW_DEFAULT	"system default destination:"
#define	PRT_VIEW_USERS_ALL	"(all)"
#define	PRT_VIEW_ENABLED	"enabled since"
#define	PRT_VIEW_REJECTED	"not accepting requests"


#define	PRT_PRINTER_NOT_FOUND	1
#define	PRT_PRINTER_FOUND	2
#define	PRT_PRINTER_ERROR	3
/* returns from setup_network_access: */
#define	PRT_L0_CREATE_FAILED		1
#define	PRT_SAC_LIST_FAILED		2
#define	PRT_TCP_PM_CREATE_FAILED	3
#define	PRT_PM_LIST_FAILED		4
#define	PRT_LS5_CREATE_FAILED		5
#define	PRT_LPSYSTEM_FAILED		6
#define	PRT_LBSD_CREATE_FAILED		7


/* returns from do_user_list */
#define	PRT_DIR_OPEN_FAILED		1
#define	PRT_OPEN_USERS_FAILED		2
#define	PRT_MALLOC_FAILED		3

#define	PRT_SERIAL_PORT_DIRECTORY	"/dev/term"
#define	PRT_DEVICE_DIRECTORY		"/dev"
#define	PRT_DEV_PATH_LEN		20

#define PARENT_DIRECTORY	".."
#define CURRENT_DIRECTORY	"."


/* stuff for nisplus table manipulation */
#define	PRT_NIS_TABLE_NAME		"printers.org_dir"
#define PRT_NIS_EXISTING_TABLE_NAME	"hosts.org_dir"
#define	PRT_NIS_TABLE_COLUMN_NUMBER	3
#define	PRT_NIS_TABLE_SEPARATOR		'\t'
#define	PRT_DOTDOMAIN			"."

/* from nisplus routines: */
#define	PRT_NO_MEMORY		0xC001

#define	DOTDOMAIN	"."

/*
 * To get "timestamp"s from top-level method printed on stdout:
 *
 * 1) Be sure this header file is included in your code.  
 * 2) Define TIMESTAMP _before_ the first #include, 
 *    either by adding -DTIMESTAMP to the CFLAGS environment variable
 *    or by putting an explicit #define TIMESTAMP at the top of the source file.  
 * 3) Sprinkle calls like this throughout:
 *     timestamp("Kilroy was here in", cityname, TS_NOELAPSED);
 * 4) To get total elapsed time in the routine, make the last call
 *     timestamp("Kilroy is leaving", cityname, TS_ELAPSED);
 */
#ifdef TIMESTAMP

#include <sys/time.h>

static struct timeval ts_start, ts_now, ts_elapsed, ts_previous = { 0 };

enum { TS_NOELAPSED, TS_ELAPSED };

#define timestamp(message,variable,totalflag) {				\
		gettimeofday(&ts_now, "");				\
		if (ts_previous.tv_sec == 0) {				\
			/* first time */				\
			ts_start = ts_now;				\
			ts_elapsed = ts_now;				\
		} else {						\
			ts_elapsed.tv_sec =				\
			    (ts_now.tv_sec - ts_previous.tv_sec);	\
			ts_elapsed.tv_usec =				\
			    (ts_now.tv_usec - ts_previous.tv_usec);	\
		}							\
		if (ts_elapsed.tv_usec < 0) {				\
			ts_elapsed.tv_sec -= 1;				\
			ts_elapsed.tv_usec += 1000000L;			\
		} else if (ts_elapsed.tv_usec > 999999L) {		\
			ts_elapsed.tv_sec += 1;				\
			ts_elapsed.tv_usec -= 1000000L;			\
		}							\
		printf("%9.1d.%03d %.80s %.80s\n", ts_elapsed.tv_sec,	\
		    (ts_elapsed.tv_usec/1000L),				\
		    message ? message : "(null)", variable);		\
		if ((totalflag) == TS_ELAPSED) {			\
			ts_previous = ts_start;				\
			ts_elapsed.tv_sec =				\
			    (ts_now.tv_sec - ts_previous.tv_sec);	\
			ts_elapsed.tv_usec =				\
			    (ts_now.tv_usec - ts_previous.tv_usec);	\
			if (ts_elapsed.tv_usec < 0) {			\
				ts_elapsed.tv_sec -= 1;			\
				ts_elapsed.tv_usec += 1000000L;		\
			} else if (ts_elapsed.tv_usec > 999999L) {	\
				ts_elapsed.tv_sec += 1;			\
				ts_elapsed.tv_usec -= 1000000L;		\
			}						\
			printf("%9.1d.%03d Total Elapsed Time\n",	\
			    ts_elapsed.tv_sec,				\
			    (ts_elapsed.tv_usec/1000L));		\
		}							\
		ts_previous = ts_now;					\
		fflush(stdout);						\
	}
#else
#define timestamp(message,variable,totalflag)
#endif

#endif /* !_cl_printer_impl_h */
