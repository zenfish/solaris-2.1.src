#ident "@(#)utils.cc	1.30 10 Mar 1992 Copyright 1989 Sun Microsystems, Inc."

#include <sys/param.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "common.h"
#include <xview/xview.h>
#include <X11/Xlib.h>
#include <doc/string.h>

/*
 * We have to undef all the macros defined in varargs.h (va_alist, va_arg,
 * va_dcl, va_end, va_list, and va_start) because we want to use the defines
 * in stdarg.h and XView wants to use varargs.h and the two of them
 * (varargs.h and stdargs.h) won't play together.
 */

#ifdef _sys_varargs_h
#undef va_alist
#undef va_arg
#undef va_dcl
#undef va_end
#undef va_list
#undef va_start
#endif /* _sys_varargs_h */

#include <stdarg.h>

// Useful defines for double click
#define		DEFAULT_MULTICLICK_TIMEOUT	5
#define		MILLION				1000000.0
#define		ONE_SEC				1000000

// Other defines
#define		NEWLINE			(char) 0x0a

// Typedefs
typedef struct timeval TimeVal;


// Local (to this file) static variables
static TimeVal	clickInterval = { (long) 0, (long) 0 };
static STRING	savedCmd;

// Routines used
extern "C" {
	extern void	frame_get_rect(Frame, Rect *);
	extern void	frame_set_rect(Frame, Rect *);
};

static TimeVal	       *GetTimeDiff(register TimeVal *, register TimeVal *);

#ifdef SVR4
static Notify_value	Wait3Handler(Notify_client, int, int *, struct rusage *);
#else
static Notify_value	Wait3Handler(Notify_client, int, union wait *, struct rusage *);
#endif

// see basename(1)
char *
BaseName(char *path)
{
	register char *ptr;

	if ((ptr = strrchr(path, SLASH)) != NULL) {
		ptr++;
	}
	else {
		ptr = path;
	}

	return(ptr);
}

// Centers frame on parent frame
void
CenterFrame(Frame frame)
{
	Rect		fRect;			// Rectangle for frame
	Rect		pRect;			// Rectangle for parent Window

	// Get parent rect
	frame_get_rect((Xv_window) xv_get(frame, XV_OWNER), &pRect);

	// Get frame rect
	frame_get_rect(frame, &fRect);

	// Calculate coordinates and place the window
	fRect.r_left	= nint((pRect.r_width - fRect.r_width) / 2.0);
	fRect.r_top	= nint((pRect.r_height - fRect.r_height) / 2.0);

	(void) frame_set_rect(frame, &fRect);

	return;
}

void
NewHandler()
{
	console.Message(gettext("out of memory"));
	exit(ENOMEM);
}

static TimeVal *
GetTimeDiff(register TimeVal *t2, register TimeVal *t1)
{
	TimeVal		       *temp;
	static TimeVal		timeDiff;

	register TimeVal       *ptrToTimeDiff = &timeDiff;
	
	if (timercmp(t2, t1, <)) {
		temp = t1;
		t1 = t2;
		t2 = temp;
	}

	ptrToTimeDiff->tv_sec = t2->tv_sec - t1->tv_sec;
	ptrToTimeDiff->tv_usec = t2->tv_usec - t1->tv_usec;

	if (ptrToTimeDiff->tv_usec < 0) {
		ptrToTimeDiff->tv_sec--;
		ptrToTimeDiff->tv_usec += ONE_SEC;
	}
	return(ptrToTimeDiff);
}

// Recognizes double clicks

BOOL
IsDblClick(register TimeVal *thisClick)
{
	register TimeVal       *diff;
	register long		gpl;	// General Purpose Long
	static TimeVal		prevClick = { (long) 0, (long) 0 };
	float			timeout;

	// If clickInterval is not set, set it
	if (!timerisset(&clickInterval)) {
		Display  *dpy =
			(Display *) xv_get(xv_default_server, XV_DISPLAY);

		const char     *str =
			XGetDefault(dpy, "OpenWindows", "MultiClickTimeout");

		gpl = (str) ? atol(str) : DEFAULT_MULTICLICK_TIMEOUT;

		/*
		 * OW specifies the timeout in tenths of a second. Convert it
		 * to a TimeVal struct
		 */

		clickInterval.tv_sec =
			(long) (((timeout = gpl/10.0) > 1) ? timeout : 0);
		clickInterval.tv_usec =
			(long) ((timeout - clickInterval.tv_sec) * MILLION);

		DbgLow("utils.cc:IsDblClick: clickInterval wasn't set; "
		       << "click interval is:\n" << clickInterval.tv_sec
		       << " secs + " << clickInterval.tv_usec << " usecs"
		       << endl);
	}

	// Get the difference between this and the previous click
	diff = GetTimeDiff(thisClick, &prevClick);

	// Save the current click time
	prevClick.tv_sec = thisClick->tv_sec;
	prevClick.tv_usec = thisClick->tv_usec;

	// Is the difference less than the timeout?
	return((BOOL) timercmp(diff, &clickInterval, <));
}
#ifdef	undef
BOOL
PeekForDblClick(register TimeVal *click)
{
	register TimeVal	*diff;
	
	diff = GetTimeDiff(click, &prevClick);
	return((BOOL)timercmp(diff, &clickInterval, <));
}
#endif	/* undef */
#ifdef DEBUG
void
PrintRect(register char *str, Xv_opaque xvobj)
{
	Rect		rect;
	Rect	       *ptr	= &rect;
	const Xv_pkg   *type	= (Xv_pkg *) xv_get(xvobj, XV_TYPE);

	if (type == FRAME_CLASS) {
		frame_get_rect(xvobj, ptr);
	}
	else {
		ptr = (Rect *) xv_get(xvobj, XV_RECT);
	}

	if (!ptr) {
		DbgHigh("PrintRect: rect is null!" << endl);
		return;
	}

	DbgMed(str << ": r_left = " << ptr->r_left << ", r_top = "
	       << ptr->r_top << ", r_width = " << ptr->r_width
	       << ", r_height = " << ptr->r_height << endl);

	return;
}
#endif /* DEBUG */

Notify_value
SigIgnore(Notify_client, int, Notify_signal_mode)
{
	return(NOTIFY_IGNORED);
}

/*
 * We cannot use the libc version of system() with the Notifier, so I am
 * rolling my own
 */
STATUS
System(STRING &cmd_str, STRING &dir)
{
	// Local variables
	int			pid;

	static int		dummy_client_obj;
	static Notify_client	dummyPtr = (Notify_client) &dummy_client_obj;

#ifdef SVR4
	if ((pid = (int) fork()) == 0) {
#else
	if ((pid = fork()) == 0) {
#endif
		DbgMed("utils.cc:System: changing dir to \""
		       << dir << "\"" << endl);

		if (dir != NULL_STRING)
			(void) chdir(dir);

		(void) execl("/bin/sh", "sh", "-c", (char *)cmd_str, NULL);
		console.Perror(gettext("shell command failed '%s'"),
			       NULL_PTR_CHECK((char *) cmd_str));
		_exit(0x7f);
	}
	else if (pid < 0)
	{
		console.Perror(gettext("can't fork shell command"));
		return(STATUS_FAILED);
	}
	else {
		savedCmd = cmd_str;
		(void) notify_set_wait3_func(dummyPtr,
					     (Notify_func) Wait3Handler, pid);
	}
	return(STATUS_OK);
}



// Get around differences between SunOS and SVR4 wait3() interfaces.
//
#ifdef	SVR4
typedef	int WAIT_STATUS;
#define	WAIT_RETCODE(status)	(*status)
#else	SVR4
typedef	union wait WAIT_STATUS;
#define	WAIT_RETCODE(status)	((int) (status)->w_retcode)
#endif	SVR4

static Notify_value
Wait3Handler(Notify_client, int, WAIT_STATUS *status, struct rusage *)
{
	if (WIFEXITED(*status)) {
		if (WAIT_RETCODE(status) != 0) {
			console.Message(
				gettext("command exited with status %d: '%s'"),
				WAIT_RETCODE(status),
				savedCmd);
		}
		return(NOTIFY_DONE);

	} else {
		return(NOTIFY_IGNORED);
	}
}
