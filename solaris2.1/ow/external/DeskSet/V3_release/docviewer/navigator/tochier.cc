#ident "@(#)tochier.cc	1.21 91/10/03 Copyright 1990 Sun Microsystems, Inc."

#include <doc/document.h>
#include <doc/notify.h>
#include "tochier.h"

static short select_bits[16] = {
#include <images/arrow.pr>
};

static short deselect_bits[16] = {
#include <images/blank.pr>
};

static Server_image	select_glyph;
static Server_image	deselect_glyph;


TOCHIER::TOCHIER()
{
	DbgFunc("TOCHIER::TOCHIER\n");

	selected = -1;

	event_handler = NULL;
	event_arg     = NULL;

	is_inited  = BOOL_FALSE;
}

TOCHIER::~TOCHIER()
{
	DbgFunc("TOCHIER::~TOCHIER\n");
}

STATUS
TOCHIER::Init(Xv_opaque panel, int x, int y)
{
	DbgFunc("TOCHIER::Init\n");

	if (IsInited())
		return(STATUS_OK);


	if (WINLIST::Init(panel, x, y) != STATUS_OK)
		return(STATUS_FAILED);

	XvHelpData(TOC_ANCESTOR_HELP);
	XvSet(PANEL_CHOOSE_ONE,  FALSE);
	XvSet(PANEL_CHOOSE_NONE, TRUE);


	select_glyph = xv_create(NULL, SERVER_IMAGE,
			XV_WIDTH,		16,
			XV_HEIGHT,		16,
			SERVER_IMAGE_BITS,	select_bits,
			NULL);

	deselect_glyph = xv_create(NULL, SERVER_IMAGE,
			XV_WIDTH,		16,
			XV_HEIGHT,		16,
			SERVER_IMAGE_BITS,	deselect_bits,
			NULL);

	if (select_glyph == NULL  ||  deselect_bits == NULL)
		return(STATUS_FAILED);


	// We want to 'interpose' on panel list selection events
	// in order to implement a custom selection UI.
	// We will treat 'select' and 'execute' (double-click) events
	// as equivalent.
	//
	WINLIST::SetEventHandler(TOCHIER::WinListEvent, (caddr_t)this);


	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

/*
 * Add level (document) to the TOC hierarchy.
 */
STATUS
TOCHIER::AddLevel(DOCUMENT *doc)
{
	STRING	title;
	STRING	istring;


	assert(IsInited());
	assert(doc != NULL);
	DbgFunc("TOCHIER::AddDocToHier: "
		<< "depth=" << NumLevels() << " "
		<< *doc << endl);


	/*
	 * Determine correct level of indentation.
	 */
	for (int i = 0; i < NumLevels(); i++)
		istring += "  ";


	/*
	 * Add document to hierarchy list.
	 */
	title = istring + doc->Title();
	if (doc->DocLabel() != NULL_STRING)
		title += " (" + doc->DocLabel() + ")";

	AppendEntry((caddr_t)doc, title, BOOL_TRUE, deselect_glyph);


	return(STATUS_OK);
}

void
TOCHIER::SetSelection(int level)
{
	DbgFunc("TOCHIER::SetSelection: " << level << endl);
	assert(level    >= 0  &&  level    < NumLevels());
	assert(                   selected < NumLevels());


	/*
	 */
	if (level != selected  &&  selected >= 0) {
		xv_set(XvHandle(),
			PANEL_LIST_SELECT,	level,		FALSE,
			PANEL_LIST_GLYPH,	level,		select_glyph,
			PANEL_LIST_GLYPH,	selected,	deselect_glyph,
			NULL);

	} else if (level != selected  &&  selected < 0) {
		xv_set(XvHandle(),
			PANEL_LIST_SELECT,	level,		FALSE,
			PANEL_LIST_GLYPH,	level,		select_glyph,
			NULL);

	} else {
		xv_set(XvHandle(),
			PANEL_LIST_SELECT,	level,		FALSE,
			NULL);
	}


	/*
	 * Remember new selection.
	 */
	selected = level;


	/*
	 * Since this is a multiple-selection list,
	 * sometimes we get multiple selections outstanding
	 * (though I'm not exactly sure why).
	 * Make sure that all entries other than 'level' are deselected.
	 */
	int	entry;
	while ((entry = WINLIST::GetSelection()) >= 0) {
		xv_set(XvHandle(),
			PANEL_LIST_SELECT,	entry,		FALSE,
			NULL);
	}
}

/*
 * Delete all levels of the TOC hierarchy below specified level.
 * Collapse documents at each deleted level.
 */
void
TOCHIER::DeleteLevelsBelow(int below)
{
	DOCUMENT	*doc;


	DbgFunc("TOCHIER::DeleteLevelsBelow: " << below << endl);


	if (below < 0  ||  NumLevels() <= below+1)
		return;


	/*
	 * Turn off list to prevent flicker.
	 */
	XvShow(BOOL_FALSE);


	/*
	 * Collapse documents below 'below'.
	 */
	doc = (DOCUMENT *) GetEntryCookie(below + 1);
	assert(doc != NULL  &&  doc->IsExpanded());
	doc->Collapse();


	/*
	 * Delete list entries below 'below'
	 */
	while (NumLevels()  >  below + 1)
		DeleteEntry(below + 1);


	/*
	 * Turn list back on.
	 */
	XvShow(BOOL_TRUE);


	/*
	 * Note if we deleted 'current level'.
	 */
	if (selected >= NumLevels())
		selected = -1;
}

STRING &
TOCHIER::GetEntryId(int entry)
{
	DOCUMENT	*doc;

	doc = (DOCUMENT *) GetEntryCookie(entry);
	assert(doc != NULL);

	DbgFunc("TOCHIER::GetEntryId: " << doc->Id() << endl);

	return(doc->Id());
}

// We want to 'interpose' on panel list selection events
// in order to implement a custom selection UI.
// We will treat 'select' and 'execute' (double-click) events
// as equivalent.
//
void
TOCHIER::WinListEvent(WINLIST_EVENT event, WINLIST* winlist, caddr_t arg)
{
	TOCHIER	*tochier = (TOCHIER *) arg;

	assert(tochier != NULL  &&  tochier->IsInited());
	DbgFunc("TOCHIER::WinListEvent: " << event << endl);


	switch (event) {

	case WINLIST_SELECT_EVENT:
	case WINLIST_EXECUTE_EVENT:
		tochier->SelectEvent();
		break;
	default:
		assert(0);
	}
}

void
TOCHIER::SelectEvent()
{
	int	newsel = WINLIST::GetSelection();


	assert(newsel < NumLevels());
	DbgFunc("TOCHIER::SelectEvent: " << newsel << endl);


	/*
	 * XXX	Sometimes it appears that there is no current selection.
	 *	I don't understand this, but can imagine it's some kind of
	 *	race condition.  In these cases, will it do any harm
	 *	to simply ignore the selection event?  We'll give it a try.
	 */
	if (newsel < 0) {
		DbgHigh("TOCHIER::SelectEvent: no selection" << endl);
		return;
	}


	SetSelection(newsel);


	// If someone has registered an event handler, invoke it.
	//
	if (event_handler != NULL)
		(*event_handler)(TOCHIER_SELECT_EVENT, this, event_arg);
}
