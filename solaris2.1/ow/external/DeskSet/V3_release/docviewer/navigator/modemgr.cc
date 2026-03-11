#ident "@(#)modemgr.cc	1.12 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include "modemgr.h"
#include "winmgr.h"
#include <xview/font.h>
#include <xview/notify.h>

MODEMGR::MODEMGR()
{
	int		fontsize;
	void		SetMinFrameSize(Frame, int, int);

	assert(winmgr->FrameHandle() != NULL);
	assert(winmgr->PanelHandle() != NULL);
	DbgFunc("MODEMGR::MODEMGR\n");

	/*
	 * Create panel upon which all widgets for this mode are placed.
	 */
	panel = xv_create(winmgr->FrameHandle(), PANEL,
			XV_X,			0,
			WIN_BELOW,		winmgr->PanelHandle(),
			WIN_DESIRED_WIDTH,	WIN_EXTEND_TO_EDGE,
			WIN_DESIRED_HEIGHT,	WIN_EXTEND_TO_EDGE,
			WIN_CLIENT_DATA,	(caddr_t) this,
			XV_SHOW,		FALSE,
			NULL);
	notify_interpose_event_func (panel, 
				     (Notify_func) MODEMGR::ModePanelEventProc, 
				     NOTIFY_IMMEDIATE);

	frame = winmgr->FrameHandle();

	event_handler = NULL;
	client_data   = NULL;


	/*
	 * Set the minimum dimensions for this window via the window manager.
	 * XXX	Here we're making some assumptions
	 *	about the size of each mode panel that may not hold
	 *	if the panel layout or widget labels change.
	 *	This should be done dynamically for each mode panel
	 *	but I don't feel like doing that today.
	 */
#define	MIN_FRAME_WIDTH		30	// min width in character units
#define	MIN_FRAME_HEIGHT	25	// min height in character units

	fontsize = (int) xv_get(xv_get(panel, XV_FONT), FONT_SIZE);

	SetMinFrameSize(frame,
			MIN_FRAME_WIDTH  * fontsize,
			MIN_FRAME_HEIGHT * fontsize);
}

MODEMGR::~MODEMGR()
{
	DbgFunc("MODEMGR::~MODEMGR\n");

	if (panel != NULL) {
		xv_destroy_safe(panel);
		panel = NULL;
	}
}

void
MODEMGR::ViewEvent()
{
	DbgFunc("MODEMGR::ViewEvent\n");


	// If there is an event handler registered, call it.
	//
	if (event_handler) {
		(*event_handler)(MODEMGR_VIEW_EVENT, this, client_data);
	}
}

void
MODEMGR::PrintEvent()
{
	DbgFunc("MODEMGR::PrintEvent\n");


	// If there is an event handler registered, call it.
	//
	if (event_handler) {
		(*event_handler)(MODEMGR_PRINT_EVENT, this, client_data);
	}
}

Notify_value
MODEMGR::ModePanelEventProc(Panel panel, Event *event, Notify_arg arg, 
		   Notify_event_type type)
{
	MODEMGR	*modemgr;
	
	Notify_value	value =	NOTIFY_DONE;

//XXX	if (event_action(event) != WIN_RESIZE && event_action(event) != WIN_REPAINT)
	if (event_action(event) != WIN_RESIZE)

		value = notify_next_event_func (panel, (Notify_event) event, 
						arg, type);
	else	{
		DbgFunc("ModePanelEventProc: resize event\n");
		EVENTLOG("resize navigator window");
		modemgr = (MODEMGR *)xv_get(panel, WIN_CLIENT_DATA);
		
		assert(modemgr != NULL);
		
		modemgr->ResizeEvent();
	}
	return (value);
	
}
