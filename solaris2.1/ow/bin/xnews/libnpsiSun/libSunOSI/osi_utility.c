#ident "@(#)osi_utility.c	1.9 91/12/08"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <server/osi.h>

#include <stdarg.h>
#include <errno.h>

extern int errno;

/*
**	General server-wide output methods
*/

#if defined(MAIN)
char *servername;
#    include <stdio.h>
#    define psio_fprintf	fprintf
#    define psio_stderr		stderr
#    define psio_flush		fflush
#    define	exit(value)	myexit(value)
void
myexit( int value)
{
	fprintf(stderr,"exit(%d) called\n", value);
}
const char xnews_builddate[] = "test build";
#else
extern char *servername;
#    include <NeWS/psio.h>
extern const char xnews_builddate[];		/* from xnews/date.c */
#endif

#ifndef BUFSIZ
#	define BUFSIZ	1024
#endif

extern void  restore_keyboard();		/* from libSunOSI/miscOS.c */
extern void  shutdownserver( int error );	/* from libnucleus/sched.c */
extern char *expand_errno( const char *fmt, int local_errno);	/* static  */

static int server_is_up = 0;

void
osi_server_is_running( int up )   /* messages may be redirected from stderr */
{
	server_is_up = up;
}

/*
**	Use this function to shut the server down cleanly
*/

void
osi_server_shutdown(unsigned int flags, const char *reason, const char *fromwhere)
{
	const char *reason_message    = "Server exiting because: %s\n";
	const char *fromwhere_message = "Shutdown from: %s\n";
	const char *builddate_message = "%s\n";
	int saved_errno		      = errno;

	restore_keyboard();
	/* restore_fbs(); */

	if (flags != SHUTDOWN_FATAL &&
	    flags != SHUTDOWN_ABORT &&
	    flags != SHUTDOWN_NORMAL) {
		flags = SHUTDOWN_ABORT;
	}

	if (flags == SHUTDOWN_NORMAL) {
		shutdownserver(0);
		/* NOTREACHED */
		exit(1);
	}
	if (reason && *reason) {
		psio_fprintf(psio_stderr, reason_message,
				expand_errno(reason, saved_errno));
	}
#ifndef PRODUCTION
	if (fromwhere && *fromwhere) {
		psio_fprintf(psio_stderr, fromwhere_message, fromwhere);
	}
	psio_fprintf(psio_stderr, builddate_message, xnews_builddate);
#endif
	psio_flush(psio_stderr);
	if (flags == SHUTDOWN_ABORT) {
		abort();
		/* NOTREACHED */
	}
	if (flags == SHUTDOWN_FATAL) {
		exit(1);
		/* NOTREACHED */
	}
}

/*
** Temp output method.  This is OBSOLETE - Do Not Use This Interface
*/
void
FatalError(const char *fmt, ...)
{
	va_list args;
	char bp[BUFSIZ];

	va_start(args, fmt);
	vsprintf(bp, fmt, args);
	osi_server_message(MESSAGE_ERROR,"%s", bp);
	osi_server_shutdown(SHUTDOWN_ABORT, "Fatal server bug!",
					    "osi_utility.c:FatalError()");
}


/*
**	Use this function to print messages from within the server
*/


void
osi_server_message(unsigned int priority, const char *fmt, ...)
{
	va_list args;
	int     saved_errno;
	char   *expandedfmt;
	char   bp[BUFSIZ];
	const char *error_message   = "%s: Error: ";
	const char *warning_message = "%s: Warning: ";
	const char *info_message    = "";

	saved_errno = errno;

	va_start(args, fmt);

	/* REMIND: todo syslog
	**	Don't call psio_fprintf(), use sprintf() and syslog()
	*/

	/* REMIND: todo I18N
	**	Get the current locale (from a server atom?)
	**	Translate the headings, if locale has changed from last time
	**	Translate the caller's message
	*/

	if (priority == 0) {	/* Default */
		priority = MESSAGE_INFO;
	}

	if (priority == MESSAGE_ERROR) {
		psio_fprintf(psio_stderr, error_message, servername);
	} else if (priority == MESSAGE_WARNING) {
		psio_fprintf(psio_stderr, warning_message, servername);
	} else if (priority == MESSAGE_INFO) {
		psio_fprintf(psio_stderr, info_message, servername);
	}
/*
	expandedfmt = expand_errno(gettext(fmt), saved_errno);
*/
	expandedfmt = expand_errno(fmt, saved_errno);
	vsprintf(bp, expandedfmt, args);
	psio_fprintf(psio_stderr,"%s", bp);
	if (fmt[ strlen(fmt) - 1 ] != '\n') {
		psio_fprintf(psio_stderr,"\n");
	}
	psio_flush(psio_stderr);
	va_end(args);
}

extern char *dgettext(const char *filename, const char *message);

#ifdef SYSV
extern int _sys_num_err;
extern const char _sys_errs[];
extern const int _sys_index[];
#else	/* SunOS 4.x */
extern int sys_nerr;
extern char *sys_errlist[];
#endif

static const char *
error_message(int local_errno)
{
	const char *message;
	const char *localized_message;

	message = "Unknown error";
#ifdef SYSV
	if (local_errno < _sys_num_err && local_errno >= 0) {
		message = &_sys_errs[_sys_index[local_errno]];
	}
	localized_message =  dgettext("perror.mo",message);
#else
	if (local_errno < sys_nerr && local_errno >= 0) {
		message = sys_errlist[local_errno];
	}
	localized_message =  message;
#endif
	return localized_message;
}


static char *
expand_errno( const char *fmt, int local_errno)
{
	static char *myfmt = NULL;
        char fmtcopy[BUFSIZ];
	char errorname[BUFSIZ];
        char *sp,
             *macro;
	const char *errno_format = "[errno=%d, %s]";

	if (myfmt == NULL)
		myfmt = (char *)malloc(BUFSIZ);

	sprintf(errorname, errno_format,
				local_errno, error_message( local_errno) );
	
	strcpy(fmtcopy, fmt);
	myfmt[0]   = '\0';
	sp         = fmtcopy;
	macro      = sp;
	while ( (macro = (char *)strchr(macro, '%')) ) {
		if (*(macro + 1) != 'm') {
			if (*(macro + 1) == '\0')
				macro += 1;
			else
				macro += 2;
			continue;
		}
                /*
		** fmtcopy:
                ** "Message of the day: %m: failed"
                **  ^
                **  +---- *sp
		**
		**  myfmt:
		**  ""
                */

		if (macro != sp) {      /* if not at current position */

			/*
			** fmtcopy:
			** "Message of the day: %m: failed"
			**  ^                   ^
			**  +---- *sp           +-- *macro
			**
			**  myfmt:
			**  ""
			*/
			char savech = *macro;
			*macro = '\0';  /* copy non-macro text to this point */
			strcat(myfmt, sp);
			*macro = savech;
			sp     = macro +2;
			macro  = sp;
		}

		/*
		** fmtcopy:
		** "Message of the day: %m: failed"
		**  ^                     ^
		**  +---- *sp             +-- *macro
		**
		**  myfmt:
		**  "Message of the day: "
		*/

		strcat(myfmt, errorname);

		/*
		** fmtcopy:
		** "Message of the day: %m: failed"
		**  ^                     ^
		**  +---- *sp             +-- *macro
		**
		**  myfmt:
		**  "Message of the day: Errno Specific String"
		*/
	}
	if (*sp != '\0') {
		strcat(myfmt, sp);
	}
	return myfmt;

}

#ifdef MAIN

char *
dgettext(const char *filename, const char *message)
{
	return (char *)message;
}

void
restore_keyboard(__VOID__)
{
}

void
shutdownserver(int status)
{
}

int
main(int argc, char **argv)
{
	servername = "xgnus";
	osi_server_message(MESSAGE_INFO,    "Test %d, %s\n", 20, "Info");
	osi_server_message(MESSAGE_WARNING, "Test %d, %s\n", 30, "Warning");
	osi_server_message(MESSAGE_ERROR,   "Test %d, %s\n", 40, "Error");

	errno  = EAGAIN;
	osi_server_message(MESSAGE_ERROR,   "Test %m: %s\n", "Error & Perror");
#if 0
	osi_server_shutdown(SHUTDOWN_NORMAL, "Test 1", "Somewhere...");
	osi_server_shutdown(SHUTDOWN_FATAL,  "Test 2", "...over the rainbow");
#endif
}
#endif

