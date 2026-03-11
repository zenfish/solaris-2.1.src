#ident "@(#)tocmgr.cc	1.37 92/04/22 Copyright 1990 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/document.h>
#include "tocmgr.h"
#include "toclist.h"
#include "tochier.h"
#include <locale.h>
#include <doc/notify.h>


TOCMGR::TOCMGR()
{
	DbgFunc("TOCMGR::TOCMGR\n");

	hlist      = NULL;
	clist      = NULL;
	root       = NULL;

	is_inited  = BOOL_FALSE;
}

TOCMGR::~TOCMGR()
{
	DbgFunc("TOCMGR::~TOCMGR\n");

	if (hlist) {
		delete(hlist);
		hlist = NULL;
	}
	if (clist) {
		delete(clist);
		clist = NULL;
	}
	if (root) {
		delete(root);
		root = NULL;
	}
}

STATUS
TOCMGR::Init(STRING &top_level_bookid)
{
	int	x, y;		// x, y coordinates of panel widgets


	if (IsInited())
		return(STATUS_OK);


	assert(answerbook != NULL);
	assert(top_level_bookid != NULL_STRING);


	DbgFunc("TOCMGR::Init\n");
	notify->Busy(gettext("Initializing Table of Contents . . ."));


	/*
	 * TOC widget panel was created by MODEMGR parent class ...
	 */
	if (panel == NULL)
		goto failure;

	xv_set(panel,
			XV_HELP_DATA,		MODE_TOC_HELP,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			NULL);

	/*
	 * Create ancestor list.
	 */
	x = xv_col(panel, 0);
	y = 0;
	if ((hlist = new TOCHIER())    ==  NULL  ||
	     hlist->Init(panel, x, y)  != STATUS_OK)
		goto failure;

	xv_set(hlist->XvHandle(),
			PANEL_LIST_DISPLAY_ROWS, 6,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			PANEL_LABEL_STRING,
					gettext("Location in Collection:"),
			NULL);


	/*
	 * Create contents list below ancestor list.
	 */
	x = xv_col(panel, 0);
	y = hlist->XvGet(XV_HEIGHT) + 2*PANEL_ITEM_Y_START;
	if ((clist = new TOCLIST())  ==  NULL  ||
	     clist->Init(panel, x, y)    != STATUS_OK)
		goto failure;

	xv_set(clist->XvHandle(),
			PANEL_LAYOUT,		PANEL_VERTICAL,
			PANEL_LABEL_STRING,	gettext("Contents:"),
			NULL);


	// Register event handlers for Contents and Ancestor lists.
	//
	clist->SetEventHandler(TOCMGR::ContentsListEvent, (caddr_t)this);
	hlist->SetEventHandler(TOCMGR::AncestorListEvent, (caddr_t)this);


	/*
	 * Retrieve and expand root document.
	 */
	if ((root = answerbook->GetRoot(top_level_bookid))  ==  NULL) {
		DbgHigh("TOCMGR::Init: can't get root doc\n");
		goto failure;
	}

	if (Expand(root) != STATUS_OK) {
		DbgHigh("TOCMGR::Init: can't expand root doc\n");
		goto failure;
	}



	/*
	 * Mission accomplished.
	 */
	notify->Done();
	is_inited = BOOL_TRUE;
	return(STATUS_OK);


failure:

	/*
	 * Cleanup after failed initialization.
	 */
	notify->Done();
	notify->Warning(gettext("Can't initialize Table of Contents"));

	return(STATUS_FAILED);
}

void
TOCMGR::Show(BOOL flag)
{
	DbgFunc("TOCMGR::Show\n");

	xv_set(panel, XV_SHOW, flag, NULL);
	clist->XvShow(flag);
	hlist->XvShow(flag);
}

/*
 * Get document id of current selection.
 */
STRING &
TOCMGR::GetSelection()
{
	int	selection;

	assert(clist != NULL);
	DbgFunc("TOCMGR::GetSelection\n");

	if ((selection = clist->GetSelection())  <  0)
		return(NULL_STRING);

	return(clist->GetEntryId(selection));
}

void
TOCMGR::ContentsListEvent(WINLIST_EVENT event, WINLIST *, caddr_t arg)
{
	TOCMGR	*tocmgr = (TOCMGR *) arg;

	assert(tocmgr != NULL  &&  tocmgr->IsInited());
	DbgFunc("TOCMGR::ContentsListEvent: " << event << endl);


	switch (event) {

	case WINLIST_SELECT_EVENT:
		// ignore - we're not interested
		break;

	case WINLIST_EXECUTE_EVENT:
		tocmgr->ViewEvent();
		break;
	default:
		assert(0);
	}
}

void
TOCMGR::AncestorListEvent(TOCHIER_EVENT event, TOCHIER *, caddr_t arg)
{
	TOCMGR	*tocmgr = (TOCMGR *) arg;

	assert(tocmgr != NULL  &&  tocmgr->IsInited());
	DbgFunc("TOCMGR::AncestorListEvent: " << event << endl);


	switch (event) {

	case TOCHIER_SELECT_EVENT:
		tocmgr->SelectEvent();
		break;
	default:
		assert(0);
	}
}

// 'View' current selection in Contents window.
// If current selection is a non-terminal (i.e. has children),
// expand it.  Then call View Event Proc, if one has been registered.
//
void
TOCMGR::ViewEvent()
{
	DOCUMENT	*doc;		// currently selected document
	int		selection;


	assert(clist != NULL);
	DbgFunc("TOCMGR::ViewEvent\n");


	// Get currently selected document.
	// There are certain circumstances wherein the contents list
	// could be empty, e.g., all entries at this level are
	// "nodisplay = true".  We accomodate these cases by
	// checking for "selection < 0".
	//
	selection = clist->GetSelection();
	if (selection < 0) {
		notify->Warning("No document to display");
		return;
	}

	doc = (DOCUMENT *) clist->GetEntryCookie(selection);
	assert(doc != NULL);


	// Invoke the default event handler for this event.
	//
	MODEMGR::ViewEvent();


	// If document has children, expand it.
	//
	if ( ! doc->IsLeaf())
		Expand(doc);
}

void
TOCMGR::SelectEvent()
{
	DOCUMENT	*doc;
	int		level;


	/*
	 * Get current selection in Hierarchy list.
	 */
	level = hlist->GetSelection();
	doc = (DOCUMENT *) hlist->GetEntryCookie(level);


	assert(level >= 0  &&  level <= LastLevel());
	assert(doc != NULL);
	DbgFunc("TOCMGR::SelectEvent: " << " level=" << level << " "
		<< *doc << endl);


	/*
	 * If user selected current level, don't do anything.
	 */
	if (level == LastLevel())
		return;


	/*
	 * Display expanded document in contents window.
	 */
	notify->Busy("");
	hlist->DeleteLevelsBelow(level);
	clist->Display(doc, level + 1);
	notify->Done();


	EVENTLOG1("toc", "show contents of %s", (char *)doc->Title());
}

STATUS
TOCMGR::Expand(DOCUMENT *doc)
{
	DbgFunc("TOCMGR::Expand: " << *doc << endl);
	assert(clist != NULL  &&  hlist != NULL);
	assert( ! doc->IsExpanded());


	notify->Busy(gettext("Displaying contents of %s") ,
		     ~doc->Title());
	EVENTLOG1("toc", "expanding %s", (char *)doc->Title());


	/*
	 * If document isn't already in the hierarchy list
	 * somewhere, expand it (i.e., retrieve its children).
	 */
	if (answerbook->Expand(doc)  !=  STATUS_OK) {
		DbgHigh("TOCLIST::Display: can't expand "<<*doc<<endl);
		EVENTLOG1("expand failed", "%s", (char *)doc->Title());
		notify->Done();
		notify->Warning(gettext("Can't find contents of %s") ,
				~doc->Title());
		return(STATUS_FAILED);
	}

	/*
	 * Add document to the hierarchy list.
	 */
	(void) hlist->AddLevel(doc);


	/*
	 * Display expanded document in hierarchy and contents windows.
	 * Make sure the current document is highlighted in the hierarchy list.
	 */
	hlist->SetSelection(LastLevel());
	(void) clist->Display(doc, LastLevel() + 1);

	notify->Done();
	return(STATUS_OK);
}

void
TOCMGR::ResizeEvent()
{
	int	width  = (int) xv_get(panel, XV_WIDTH);
	int	height = (int) xv_get(panel, XV_HEIGHT);

	DbgFunc("TOCMGR::ResizeEvent\n");

	/*
	 * Make sure we've had time to set up to handle resize events.
	 */
	if ( ! IsInited())
		return;


	/*
	 * Make ancestor and contents lists as wide as the panel.
	 */
	hlist->FitWidth(width - (int)hlist->XvGet(XV_X));
	clist->FitWidth(width - (int)clist->XvGet(XV_X));

	/*
	 * Extend contents list to the bottom of the panel.
	 */
	clist->FitHeight(height - clist->XvGet(XV_Y));
}
