#ifndef	_WINCTRL_H
#define	_WINCTRL_H

#ident "@(#)winctrl.h	1.6 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "xview.h"

#ifdef	MC
#include "coll_list.h"
#endif	MC

typedef	enum {
	MODE_NONE	= 99,
	MODE_TOC	= 0,
	MODE_SEARCH	= 1,
	MODE_BOOKMARK	= 2
} NAVMODE;


typedef enum {
	WC_MODE_EVENT,
	WC_VIEW_EVENT,
	WC_PRINT_EVENT,
	WC_PRINT_PAGE_EVENT,
	WC_BOOKMARK_EVENT,
	WC_PROPS_EVENT,
#ifdef	MC
	WC_COLL_LOAD_EVENT,
#endif	MC
} WC_EVENT;

// Forward references
class	WINCTRL;

// Event handler for WinControl events.
typedef void (*WC_EVENT_HANDLER)(WC_EVENT, WINCTRL *, caddr_t arg);

class WINCTRL {

    private:

	Panel		panel;
	Panel_item	view_button;
	Panel_item	print_button;
	Panel_item	bookmark_button;
	Panel_item	props_button;

	Xv_opaque	print_menu;

	Panel_item	mode_choice;

#ifdef	MC
	COLL_LIST	*collection_list;
	Panel_item	file_button;
	Xv_opaque	file_menu;
	BOOL		has_search_index;
#endif	MC
	
	BOOL		is_inited;	// has Init() been called successfully?


	WC_EVENT_HANDLER event_handler;
	caddr_t		event_arg;


	/*
	 * Event handlers.
	 */
	static void	WidgetEvent(Panel_item, Event *);
	static void	MenuEvent(Menu, Menu_item);
#ifdef	MC
	friend void 	ShowCollsProc(Menu, Menu_item);
#endif	MC

    public:

	WINCTRL();
	~WINCTRL();

	STATUS		Init(Xv_opaque frame);
	BOOL		IsInited()	{ return(is_inited); }


	
	void		SetMode(NAVMODE);
	NAVMODE		GetMode();

	void		SetEventHandler(WC_EVENT_HANDLER func, caddr_t arg)
				{ event_handler = func; event_arg = arg; }

#ifdef	MC
	void		SetModeChoices(BOOL);
	void		SetCollList(COLLECTIONS *, STRING	&);
#endif	MC
	
	Xv_opaque	XvHandle()	{ return((Xv_opaque)panel); }
};


inline BOOL
IsWinCtrlEvent(int event)
{
	switch (event) {
	case WC_MODE_EVENT:
	case WC_VIEW_EVENT:
	case WC_PRINT_EVENT:
	case WC_PRINT_PAGE_EVENT:
	case WC_BOOKMARK_EVENT:
	case WC_PROPS_EVENT:
#ifdef	MC
	case WC_COLL_LOAD_EVENT:
#endif	MC
		break;
	default:
		return(BOOL_FALSE);
	}

	return(BOOL_TRUE);
}

#endif	_WINCTRL_H
