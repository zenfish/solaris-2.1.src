#ident "@(#)searchmgr.cc	1.40 92/01/13 Copyright 1990 Sun Microsystems, Inc."


#define	_OTHER_TEXTSW_FUNCTIONS	//XXX see <xview/textsw.h> for clues


#include "searchmgr.h"
#include "searcher.h"
#include "hitlist.h"
#include "query.h"
#include "queryhist.h"
#include "queryprops.h"
#include "inputwin.h"
#include "searchctrl.h"
#include "xview.h"

#ifndef SVR4
#include <doc/timer.h>
#endif

#include <locale.h>
#include <doc/notify.h>


Notify_value
QueryWinHandleEvent(Xv_window		win,
		    Notify_event	event,
		    Notify_arg		arg,
		    Notify_event_type	type);


SEARCHMGR::SEARCHMGR()
{
	DbgFunc("SEARCHMGR::SEARCHMGR\n");

	searcher   = NULL;
	querywin   = NULL;
	queryprops = NULL;
	queryhist  = NULL;
	buttons    = NULL;
	curr_query = NULL;
	hitlist    = NULL;

	is_inited  = BOOL_FALSE;
}

SEARCHMGR::~SEARCHMGR()
{
	DbgFunc("SEARCHMGR::~SEARCHMGR\n");

	if (searcher != NULL)
		delete(searcher);
	if (querywin != NULL)
		delete(querywin);
	if (queryprops != NULL)
		delete(queryprops);
	if (queryhist != NULL)
		delete(queryhist);
	if (buttons != NULL)
		delete(buttons);
	if (hitlist != NULL)
		delete(hitlist);
	if (curr_query != NULL)
		delete(curr_query);
}

STATUS
SEARCHMGR::Init(STRING &clist)
{
	Panel_item	winlabel;	// query window label "Search For:"
	int		x, y;		// x, y coords of item on panel
	int		tmpy;
	Xv_window	win;

	if (IsInited())
		return(STATUS_OK);

	DbgFunc("SEARCHMGR::Init\n");

	collection_list = clist;
	assert(collection_list != NULL_STRING);


	notify->Busy(gettext("Initializing searcher . . ."));


	/*
	 * Search widget panel was created by MODEMGR parent class ...
	 */
	if (panel == NULL)
		goto failure;
	xv_set(panel, XV_HELP_DATA, MODE_SEARCH_HELP, NULL);


	/*
	 * Create and label query window.
	 */
	// Create query window label: "Search For:"
	x = xv_col(panel, 0);
	y = 0;
	winlabel = xv_create(panel, PANEL_MESSAGE,
			XV_X,			x,
			XV_Y,			y,
			PANEL_LABEL_STRING,	gettext("Search For:"),
			PANEL_LABEL_BOLD,	TRUE,
			0);

	x     = xv_col(panel, 0);
	y    += (int) xv_get(winlabel, XV_HEIGHT);
	tmpy  = y + (int) xv_get(panel, XV_Y);	// origin relative to frame

	if ((querywin = new INPUTWIN())  ==  NULL  ||
	     querywin->Init(frame, x, tmpy, 4)  !=  STATUS_OK)
		goto failure;

	querywin->XvSet(WIN_DESIRED_WIDTH, WIN_EXTEND_TO_EDGE);
	querywin->XvHelpData(SEARCH_QUERYWIN_HELP);

	win = querywin->XvViewWindow();
	/*
	 * Set up to handle carriage returns on the query win
	 *
	 * ppk
	 */
	(void) notify_interpose_event_func((Notify_client) win,
					   (Notify_func) QueryWinHandleEvent,
					   NOTIFY_SAFE);

	(void) xv_set(querywin->XvViewWindow(),
		      WIN_CLIENT_DATA,	(caddr_t) this,
		      XV_NULL);


	/*
	 * Create search buttons.
	 * Position them just below the query window we just created.
	 */
	x  = xv_col(panel, 0);
	y += querywin->XvGet(XV_HEIGHT);
	y += 2 * PANEL_ITEM_Y_START;
	if ((buttons = new SEARCHCTRL())  ==  NULL ||
	     buttons->Init(panel, x, y)    != STATUS_OK)
		goto failure;


	/*
	 * Create and label hitlist scrolling list.
	 */
	x  = xv_col(panel, 0);
	y += 2 * (int) xv_get(panel, WIN_ROW_GAP); //XXX: use "buttons" height
	if ((hitlist = new HITLIST())       == NULL  ||
	     hitlist->Init(panel, x, y)  != STATUS_OK)
		goto failure;

	hitlist->XvHelpData(SEARCH_HITLIST_HELP);
	xv_set(hitlist->XvHandle(),
			PANEL_LAYOUT,		PANEL_VERTICAL,
			PANEL_LABEL_STRING,	gettext("Documents Found:"),
			NULL);


	/*
	 * Create query history window.
	 */
	if ((queryhist = new QUERYHIST())  ==  NULL  ||
	     queryhist->Init(frame)        !=  STATUS_OK)
		goto failure;


	/*
	 * Create and initialize search engine.
	 */
	if ((searcher = new SEARCHER())       ==  NULL  ||
	     searcher->Init(collection_list)  !=  STATUS_OK)
		goto failure;


	/*
	 * Create and initialize current query.
	 */
	if ((curr_query = new QUERY())  ==  NULL ||
	     curr_query->Init()         != STATUS_OK)
		goto failure;


	/*
	 * Create and initialize query props sheet.
	 */
	if ((queryprops = new QUERYPROPS())                 ==  NULL  ||
	     queryprops->Init(frame, curr_query, searcher)  !=  STATUS_OK)
		goto failure;


	// Register event handler for query property sheet events
	// (i.e., Apply).
	//
	queryprops->SetEventHandler(SEARCHMGR::QueryPropsEvent, (caddr_t)this);

	// Register event handler for search control events
	// (Full Search, Search Props, etc.).
	//
	buttons->SetEventHandler(SEARCHMGR::SearchCtrlEvent, (caddr_t) this);

	// Register event handler for search hitlist "execute"
	// (double-click) events.
	//
	hitlist->SetEventHandler(SEARCHMGR::HitListEvent, (caddr_t) this);


	// Mission accomplished.
	//
	notify->Done();
	is_inited = BOOL_TRUE;
	return(STATUS_OK);


failure:

	/*
	 * Wrap up after failed initialization.
	 */
	notify->Done();
	notify->Warning(gettext("Can't initialize searcher"));

	return(STATUS_FAILED);
}

void
SEARCHMGR::Show(BOOL flag)
{
	DbgFunc("SEARCHMGR::Show\n");
	xv_set(panel, XV_SHOW, flag, NULL);
	querywin->Show(flag);
	hitlist->XvShow(flag);

	/*
	 * Give keyboard focus to query window.
	 */
	querywin->XvSetFocus();
}

/*
 * Get document id of current selection.
 */
STRING &
SEARCHMGR::GetSelection()
{
	int	selection;

	assert(hitlist != NULL);
	DbgFunc("SEARCHMGR::GetSelection\n");

	if ((selection = hitlist->GetSelection())  <  0)
		return(NULL_STRING);

	return(hitlist->GetEntryId(selection));
}

// Handle hitlist events.
//
void
SEARCHMGR::HitListEvent(
	WINLIST_EVENT event,
	WINLIST *winlist,
	caddr_t arg)
{
	SEARCHMGR	*searchmgr = (SEARCHMGR *)arg;

	assert(searchmgr != NULL);
	assert(winlist != NULL);
	DbgFunc("SEARCHMGR::HitListEvent: " << event << endl);


	switch (event) {

	case WINLIST_SELECT_EVENT:
		// ignore - we're not interested
		break;
	case WINLIST_EXECUTE_EVENT:
		searchmgr->ViewEvent();
		break;
	default:
		assert(0);
	}
}

// Handle Search Control Panel events.
//
void
SEARCHMGR::SearchCtrlEvent(
	SEARCH_EVENT event,
	SEARCHCTRL *searchctrl,
	caddr_t client_data)
{
	SEARCHMGR	*searchmgr = (SEARCHMGR *)client_data;

	assert(searchmgr != NULL);
	assert(searchctrl != NULL);
	DbgFunc("SEARCHMGR::SearchCtrlEvent: " << event << endl);


	switch (event) {

	case FULL_SEARCH_EVENT:
		searchmgr->SearchEvent();
		break;
	case PARTIAL_SEARCH_EVENT:
		searchmgr->SearchEvent();
		break;
	case SEARCH_PROPS_EVENT:
		assert(searchmgr->queryprops != NULL);
		searchmgr->queryprops->Show();
		break;
	case SEARCH_HISTORY_EVENT:
		assert(searchmgr->queryhist != NULL);
		searchmgr->queryhist->Show();
		break;
	default:
		assert(0);
	}
}

// Handle Query Property Sheet events.
//
void
SEARCHMGR::QueryPropsEvent(
	QUERYPROPS_EVENT event,
	QUERYPROPS *queryprops,
	caddr_t client_data)
{
	SEARCHMGR	*searchmgr = (SEARCHMGR *)client_data;

	assert(searchmgr != NULL);
	assert(queryprops != NULL);
	DbgFunc("SEARCHMGR::QueryPropsEvent: " << event << endl);

	switch (event) {

	case QUERYPROPS_APPLY_EVENT:
		searchmgr->ApplyPropsEvent();
		break;
	default:
		assert(0);
	}
}

void
SEARCHMGR::ResizeEvent()
{
	int	width  = (int) xv_get(panel, XV_WIDTH);
	int	height = (int) xv_get(panel, XV_HEIGHT);

	DbgFunc("SEARCHMGR::ResizeEvent\n");

	/*
	 * Make sure we've had time to set up to handle resize events.
	 */
	if ( ! IsInited())
		return;


	/*
	 * Extend hit list to bottom of panel and make it
	 * as wide as the panel.
	 */
	hitlist->FitHeight(height - (int)hitlist->XvGet(XV_Y));
	hitlist->FitWidth(width   - (int)hitlist->XvGet(XV_X));
}

void
SEARCHMGR::SearchEvent()
{
#ifndef	SVR4
        TIMER	tim;
#endif	SVR4
	int	hitcount;	// how many documents found
	BOOL	isscoped;	// is the search scope limited?
	BOOL	titlesonly;	// is this a titles-only search?
	STRING	isscoped_string,
		titlesonly_string;


	DbgFunc("SEARCHMGR::Search\n");


	notify->Busy(gettext("Searching . . ."));


	/*
	 * Get query text from query window.
	 */
	*curr_query = querywin->GetText(MAX_QUERY_SIZE);


	/*
	 * Workaround for SDR dv237.
	 * Query textsw's in-memory edit log was filling up,
	 * resulting in impolite alert boxes saying "Insertion failed"
	 * whenever user attempted to enter a new query.
	 * Calling querywin->SetText() in turn calls textsw_reset(),
	 * which clears out textsw's edit log.
	 */
	STRING qtext = querywin->GetText(MAX_QUERY_SIZE);
	querywin->SetText(qtext);


	titlesonly = (curr_query->GetTitleState() ? BOOL_TRUE : BOOL_FALSE);
	isscoped   = (curr_query->GetSearchMode() == SEARCH_ALL  ?
			BOOL_FALSE  :  BOOL_TRUE);

	EVENTLOG2("search", "%s, %s",
	     isscoped ? "full" : "scoped",
	     titlesonly ? "titles only" : "text and titles");
		
	

	/*
	 * Do the search.
	 */
#ifndef SVR4
        tim.Start();
#endif SVR4
	if (searcher->DoSearch(curr_query)  !=  STATUS_OK) {
		notify->Done();
		notify->Warning(gettext("Search error."));
		return;
	}
#ifndef	SVR4
        tim.Stop();
#endif	SVR4


	/*
	 * Display hit list.
	 * If the user has selected the auto-launch-first document
	 * in list "execute" the top entry as though the user had
	 * double clicked on the first entry in the list.
	 */
	hitlist->Display(curr_query);
	hitcount = curr_query->HitCount();
	if (hitcount > 0  &&  curr_query->GetFirstDoc())
		ViewEvent();


	/*
	 * Add query to query history.
	 */
	queryhist->AddQuery(curr_query->GetText());


	EVENTLOG2("search", "query text = <<%s>>, # hits = %d",
		(char *) curr_query->GetText(), hitcount);

	notify->Done();

	titlesonly_string = titlesonly ?
					gettext("titles") :
					gettext("documents");
	isscoped_string = isscoped ?
					gettext("partial") :
					gettext("full");
	if (hitcount) {
		notify->StatusLine(gettext("Found %d %s in %s search"),
			hitcount,
			(char *) titlesonly_string,
			(char *) isscoped_string);
	} else {
		notify->StatusLine(gettext(
			"Search unsuccessful: no %s found in %s search"),
			(char *) titlesonly_string,
			(char *) isscoped_string);
	}

#ifndef	SVR4
#ifdef DEBUG
        /*
         * If the profiling option is enabled 
         * output a brief elapsed and cpu timimg message.
         */
        if(profile)
		notify->StatusLine((char*) tim);
#endif DEBUG
#endif SVR4
}

/*
 * User hit RETURN in query window.
 * Do some fancy things in the query window,
 * then initiate a search.
 */
void
SEARCHMGR::ReturnEvent()
{
	/*
	 * Erase the RETURN.
	 */
	textsw_edit(querywin->XvHandle(), TEXTSW_UNIT_IS_CHAR, 1, 1);

	/*
	 * Select query window text with 'pending delete'
	 * so that it will disappear next time the user types
	 * in the window.
	 */
//XXX	textsw_set_selection(querywin->XvHandle(), 0, TEXTSW_INFINITY, 17);

	/*
	 * Initiate the search.
	 */
	SearchEvent();
}
void
SEARCHMGR::ApplyPropsEvent()
{
	DbgFunc("SEARCHMGR::ApplyPropsEvent\n");
	EVENTLOG("search props");

	buttons->SetSearchMode(curr_query->GetSearchMode());
}

Notify_value
QueryWinHandleEvent(Xv_window		win,
		    Notify_event	event,
		    Notify_arg		arg,
		    Notify_event_type	type)
{
	const Notify_value	value =
		notify_next_event_func(win, event, arg, type);

	DbgFunc("searchmgr.cc:QueryWinEventHandler: entered" << endl);

	// If it is a carriage return, start searching
	if (event_is_down((Event *) event) &&
	    event_is_ascii((Event *) event) &&
	    event_id((Event *) event) == (char) 0x0d) {
		SEARCHMGR      *searchMgr =
			(SEARCHMGR *) xv_get(win, WIN_CLIENT_DATA);

		DbgLow("searchmgr.cc:QueryWinEventHandler: got a return"
		       << endl);
		searchMgr->ReturnEvent();
	}

	return(value);
}
