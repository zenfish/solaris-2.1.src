#ident "@(#)winframe.cc	1.41 91/08/21 Copyright 1990 Sun Microsystems, Inc."


#include "winframe.h"
#include <locale.h>


static u_short	iconBits[] = {
#include <images/gator.icon>
};

static u_short	maskBits[] = {
#include <images/gatormask.icon>
};


WINFRAME::WINFRAME()
{
	frame = NULL;

	is_inited = BOOL_FALSE;
}

WINFRAME::~WINFRAME()
{
	/*
	 * Destroy this frame and all its children.
	 */
	xv_destroy_safe(frame);
}

STATUS
WINFRAME::Init()
{
	Icon		icon;
	Server_image	icon_image;
	Server_image	mask_image;


	if (IsInited())
		return(STATUS_OK);

	DbgFunc("WINFRAME::Init\n");


	/*
	 * Create main window frame.
	 * Note: frame dimensions are set in WINCTRL::Init().
	 */
	frame = xv_create(NULL, FRAME,
			FRAME_SHOW_LABEL,	TRUE,
			FRAME_NO_CONFIRM,	TRUE,
			FRAME_SHOW_FOOTER,	TRUE,
			0);

	if (frame == NULL) {
		DbgHigh("WINFRAME::Init: xv_create failed" << endl);
		return(STATUS_FAILED);
	}

	icon_image =	xv_create(NULL, SERVER_IMAGE,
				  XV_WIDTH,		64,
				  XV_HEIGHT,		64,
				  SERVER_IMAGE_BITS,	iconBits,
				  0);

	mask_image =	xv_create(NULL, SERVER_IMAGE,
				  XV_WIDTH,		64,
				  XV_HEIGHT,		64,
				  SERVER_IMAGE_BITS,	maskBits,
				  0);

	icon =		xv_create(frame, ICON,
				ICON_IMAGE,		icon_image,
				ICON_MASK_IMAGE,	mask_image,
				ICON_LABEL,		gettext("Navigator"),
				0);

	if (icon_image == NULL ||
	    mask_image == NULL ||
	    icon       == NULL) {
		DbgHigh("WINFRAME::Init: xv_create failed" << endl);
		return(STATUS_FAILED);
	}

	(void) xv_set(frame, FRAME_ICON, icon, 0);

	return(STATUS_OK);
}

STATUS
WINFRAME::EnterEventLoop()
{
	xv_main_loop(frame);

	return(STATUS_OK);
}
