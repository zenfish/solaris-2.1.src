#ifndef	_XVFRAME_H_
#define	_XVFRAME_H_

#ident "@(#)xvframe.h	1.40 17 Dec 1991 Copyright 1989, 1990 Sun Microsystems, Inc."

#include "common.h"
#include <xview/xview.h>
#include <xview/svrimage.h>
#include <xview/icon.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

// Forward declarations.
class	VIEWER;

/*
 * DocViewer XView frame class.
 *
 * A DocViewer XView frame consists of a base frame, button panel, icon, 
 * and a viewer that operates within this frame.
 */
class	XVFRAME {

    private:

	Frame		frame;		// handle to XView base frame
	int		ignoreResize;
	VIEWER	       *viewer;		// manager of this frame

	// Private functions

	static Notify_value	DestroyProc(Notify_client	client,
					    Destroy_status	status);

	static Notify_value	Interposer(Frame		frame,
					   Event	       *event,
					   Notify_arg		arg,
					   Notify_event_type	type);

    public:
	// Public routines
	XVFRAME(ViewerType, VIEWER *);
	~XVFRAME();


	void			ClearAspectRatio();

	Frame			GetXvHandle() { return(frame); }

	void			SetMinSize(const int	minWdth,
					   const int	minHght);

	void			SetAspectRatio(const int	minaspectx,
					       const int	minaspecty,
					       const int	maxaspectx,
					       const int	maxaspecty);

	void			Open();
	void			SetSize(int wdth, int hght);
};

#endif	/* _XVFRAME_H_ */
