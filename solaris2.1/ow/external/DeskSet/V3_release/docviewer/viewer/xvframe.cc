#ident "@(#)xvframe.cc	1.57 17 Dec 1991 Copyright 1989 Sun Microsystems, Inc."

#include "xvframe.h"
#include "viewer.h"
#include "spothelp.h"
#include <xview/wmgr.h>

#ifdef SVR4
#include <locale.h>
#endif

static u_short	dvIconBits[] = {
#include <images/dv.icon>
};

static u_short	dvMaskBits[] = {
#include <images/dvmask.icon>
};

static u_short	hvIconBits[] = {
#include <images/hv.icon>
};

static u_short	hvMaskBits[] = {
#include <images/hvmask.icon>
};

// Functions called
#ifdef	DEBUG
extern	void		PrintRect(char *, Xv_opaque);
#define	DbgRect(s, xv)	(debug >= 3 ? (PrintRect((s),(xv)),1) : 0)
#else
#define	DbgRect(s, xv)
#endif	/* DEBUG */

EXTERN_FUNCTION(void frame_get_rect, (Frame frame, Rect *rptr));

XVFRAME::XVFRAME(ViewerType type, VIEWER *viewerArg)
{
	Icon		icon;
	u_short	       *iconBits	= dvIconBits;
	Server_image	iconImage;
	char	       *iconLabel	= gettext("Viewer");
	u_short	       *maskBits	= dvMaskBits;
	Server_image	maskImage;

	DbgFunc("XVFRAME::XVFRAME entered" << endl);

	viewer		= viewerArg;
	ignoreResize	= 5;

	// Create base frame and icon.
	DbgFunc("XVFRAME::XVFRAME: creating frame" << endl);

	frame =		xv_create(XV_NULL,			FRAME,
				  FRAME_SHOW_LABEL,		TRUE,
				  FRAME_NO_CONFIRM,		TRUE,
				  WIN_CLIENT_DATA,		(caddr_t) this,
				  WIN_COLLAPSE_EXPOSURES,	TRUE,
				  XV_HELP_DATA,		VIEWER_FRAME_HELP,
				  XV_NULL);

	if (type == HELPVIEWER) {
		iconBits = hvIconBits;
		maskBits = hvMaskBits;
		iconLabel = gettext("More Help");
	}

	DbgLow("XVFRAME::XVFRAME: creating icon and installing" << endl);

	iconImage =	xv_create(XV_NULL,		SERVER_IMAGE,
				  XV_WIDTH,		64,
				  XV_HEIGHT,		64,
				  SERVER_IMAGE_BITS,	iconBits,
				  XV_NULL);

	maskImage =	xv_create(XV_NULL,		SERVER_IMAGE,
				  XV_WIDTH,		64,
				  XV_HEIGHT,		64,
				  SERVER_IMAGE_BITS,	maskBits,
				  XV_NULL);

	icon =		xv_create(XV_NULL,		ICON,
				  ICON_IMAGE,		iconImage,
				  ICON_MASK_IMAGE,	maskImage,
				  ICON_LABEL,		iconLabel,
				  XV_HELP_DATA,		VIEWER_ICON_HELP,
				  XV_NULL);

	(void)		xv_set(frame, FRAME_ICON, icon, XV_NULL);

#ifdef	undef
	// Put limits on the frame dimensions
	LimitWinDims();
#endif
	// Install our interposer
	notify_interpose_event_func(frame,
				    (Notify_func) XVFRAME::Interposer,
				    NOTIFY_SAFE);

	// Install destruction interposer
	notify_interpose_destroy_func(frame,
				      (Notify_func) XVFRAME::DestroyProc);

	DbgRect("XVFRAME::XVFRAME:frame", frame);
}

void
XVFRAME::ClearAspectRatio()
{
	Display	       *dpy	= (Display *) xv_get(frame, XV_DISPLAY);
	XSizeHints     *hints;
	u_long		usrDef	= NULL;
	Window		xid	= (Window) xv_get(frame, XV_XID);

	if (!(hints = XAllocSizeHints())) {
		DbgHigh("XVFRAME::ClearAspectRatio: XAllocSizeHints failed\n");
		return;
	}

	if (!XGetWMNormalHints(dpy, xid, hints, (long *) &usrDef)) {
		DbgHigh("XVFRAME::ClearAspectRatio: " <<
			"XGetWMNormalHints failed" << endl);
		XFree((char *) hints);
		return;
	}

	// Clear the aspect ratio for this frame
	hints->flags		&= ~PAspect;

	(void) memset(&hints->max_aspect, 0, sizeof(hints->max_aspect));
	(void) memset(&hints->min_aspect, 0, sizeof(hints->min_aspect));
	usrDef = sizeof(hints->max_aspect);
	XSetWMNormalHints(dpy, xid, hints);

	XFree((char *) hints);
}

Notify_value
XVFRAME::DestroyProc(Notify_client	frame,
		     Destroy_status	status)
{
	XVFRAME	       *xvFrame;

	DbgFunc("XVFRAME::DestroyProc: entered" << endl);

	// If this process is really going to die, destroy the whole app.
	switch (status) {

	case DESTROY_PROCESS_DEATH:
	case DESTROY_CLEANUP:

		xvFrame = (XVFRAME *) xv_get(frame, WIN_CLIENT_DATA);

		DbgHigh("XVFRAME::DestroyProc: calling "
			<< "xvFrame->viewer->Exit()" << endl);
		xvFrame->viewer->Exit(BOOL_FALSE);
		return(notify_next_destroy_func(frame, status));
	}

	return(NOTIFY_DONE);
}

Notify_value
XVFRAME::Interposer(Frame		frame,
		    Event	       *event,
		    Notify_arg		arg,
		    Notify_event_type	type)
{
	Notify_value value	= NOTIFY_DONE;

	DbgLow("XVFRAME::Interposer: entered" << endl);

	if (event_action(event) == WIN_RESIZE) {
		XVFRAME	       *xvf;

		xvf  = (XVFRAME *) xv_get(frame, WIN_CLIENT_DATA);

		// If ignoreResize > 0, just return
		if (--xvf->ignoreResize <= 0) {
			const int	hght = (int) xv_get(frame, XV_HEIGHT);
			const int	wdth = (int) xv_get(frame, XV_WIDTH);

			DbgMed("XVFRAME::Interposer: ignoreResize = "
			       << xvf->ignoreResize
			       << " calling PSVIEWER::ResizeHandler("
			       << wdth << ", " << hght << ")" << endl);

			xvf->ignoreResize = 2;

			xvf->viewer->ResizeHandler(wdth, hght);
			value = notify_next_event_func(frame,
						       (Notify_event) event,
						       arg, type);

		}

		DbgMed("XVFRAME::Interposer: ignoreResize = "
		       << xvf->ignoreResize << " - returning" << endl);

		return(value);
	}

	value = notify_next_event_func(frame, (Notify_event) event, arg, type);

	return (value);
}

void
XVFRAME::SetAspectRatio(const int	minx,
			const int	miny,
			const int	maxx,
			const int	maxy)
{
	Display	       *dpy	= (Display *) xv_get(frame, XV_DISPLAY);
	XSizeHints     *hints;
	u_long		usrDef	= NULL;
	Window		xid	= (Window) xv_get(frame, XV_XID);

	if (!(hints = XAllocSizeHints())) {
		DbgHigh("XVFRAME::LimitWinDims: XAllocSizeHints failed\n");
		return;
	}

	if (!XGetWMNormalHints(dpy, xid, hints, (long *) &usrDef)) {
		DbgHigh("XVFRAME::LimitWinDims: XGetWMNormalHints failed\n");
		XFree((char *) hints);
		return;
	}

	// Set the aspect ratio for this frame
	hints->flags		|= PAspect;

	hints->max_aspect.x = maxx;
	hints->max_aspect.y = maxy;
	hints->min_aspect.x = minx;
	hints->min_aspect.y = miny;

	XSetWMNormalHints(dpy, xid, hints);

	XFree((char *) hints);
	return;
}

void
XVFRAME::SetMinSize(const int wdth, const int hght)
{
	DbgFunc("XVFRAME::SetMinSize: entered" << endl);
	assert(frame);

	Display	       *dpy	= (Display *) xv_get(frame, XV_DISPLAY);
	XSizeHints     *hints;
	u_long		usrDef	= NULL;
	Window		xid	= (Window) xv_get(frame, XV_XID);

	if (!(hints = XAllocSizeHints())) {
		DbgHigh("XVFRAME::SetMinSize: XAllocSizeHints failed\n");
		return;
	}

	if (!XGetWMNormalHints(dpy, xid, hints, (long *) &usrDef)) {
		DbgHigh("XVFRAME::SetMinSize: XGetWMNormalHints failed\n");
		XFree((char *) hints);
		return;
	}

	// Set the minimum size for this frame
	hints->flags		|= PMinSize;
	hints->min_width	= wdth;
	hints->min_height	= hght;

	XSetWMNormalHints(dpy, xid, hints);

	XFree((char *) hints);

	return;
}

void
XVFRAME::SetSize(int wdth, int hght)
{
	const int	currHght	= (int) xv_get(frame, XV_HEIGHT);
	const int	currWdth	= (int) xv_get(frame, XV_WIDTH);

	DbgFunc("XVFRAME::SetSize: desired (width, height) = ("
		<< wdth << ", " << hght << ")" << endl);

	DbgMed("XVFRAME::SetSize: current dims:\t(" << currWdth
	       << ", " << currHght << ")" << endl);

	ignoreResize += 2;

	if (wdth && hght && currWdth != wdth && currHght != hght) {
		(void) xv_set(frame,
			      XV_HEIGHT,		hght,
			      XV_WIDTH,			wdth,
			      XV_NULL);
	}
	else if (wdth && currWdth != wdth) {
		(void) xv_set(frame,
			      XV_WIDTH,			wdth,
			      XV_NULL);
	}
	else if (hght && currHght != hght) {
		(void) xv_set(frame,
			      XV_HEIGHT,		hght,
			      XV_NULL);
	}
	else
		ignoreResize -= 2;

	DbgRect("XVFRAME::SetSize:final", frame);

	return;
}

void
XVFRAME::Open()
{
	DbgFunc("XVFRAME::Open: entered" << endl);

	if (window_get(frame, (Window_attribute) FRAME_CLOSED)) {
		DbgMed("XVFRAME::Open: frame was closed ... "
		       << "opening it" << endl);
		(void) xv_set(frame, FRAME_CLOSED, FALSE, 0);
		wmgr_top(frame);
	}

	return;
}

XVFRAME::~XVFRAME()
{
	DbgFunc("XVFRAME::~XVFRAME: entered" << endl);
}
