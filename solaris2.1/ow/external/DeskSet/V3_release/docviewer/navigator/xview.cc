#ident "@(#)xview.cc	1.30 91/05/29 Copyright 1990 Sun Microsystems, Inc."


#include "common.h"
#include "xview.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>


void
WinInit(int *argc, char **argv, char *bind_home)
{
	xv_init(XV_INIT_ARGC_PTR_ARGV, argc, argv,
		XV_USE_LOCALE, TRUE,
		XV_LOCALE_DIR, bind_home,
		0);
}

BOOL
IsDoubleClick(struct timeval &first, struct timeval &next)
{
	static long	double_click_usecs = -1;	// double-click timeout
	long		diff;


	/*
	 * Get the default double click timeout from the X resource database.
	 * The default is DEFAULT_DOUBLE_CLICK.
	 * Units are 1/10 sec.
	 */
	if (double_click_usecs < 0) {
		double_click_usecs = defaults_get_integer(
					"openwindows.multiclicktimeout",
					"OpenWindows.MultiClickTimeout",
					DEFAULT_DOUBLE_CLICK);
		double_click_usecs *= 100000;	// cvt from 1/10 sec to usec

		DbgPrint("IsDoubleClick: timeout = "
				<< double_click_usecs << endl);
	}

	diff = next.tv_sec - first.tv_sec;
	diff *= 1000000;
	diff += next.tv_usec - first.tv_usec;

	if (diff < 0)
	   return( BOOL_FALSE );

	return( (BOOL) (diff <= double_click_usecs) );
}

void
SetMinFrameSize(Frame frame, int width, int height)
{
	XSizeHints	hints;

	DbgMed("SetMinFrameSize:"
		<< "  min width = "	<< width
		<< ", min height = "	<< height
		<< endl);

	hints.flags      = PMinSize;
	hints.min_width  = width;
	hints.min_height = height;

	XSetWMNormalHints(	(Display *) xv_get(frame, XV_DISPLAY),
				(Window)    xv_get(frame, XV_XID),
				&hints);
}
