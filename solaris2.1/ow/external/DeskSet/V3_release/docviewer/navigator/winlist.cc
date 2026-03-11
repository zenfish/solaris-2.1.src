#ident "@(#)winlist.cc	1.68 92/01/13 Copyright 1990 Sun Microsystems, Inc."

#include "winlist.h"
#include <doc/itimer.h>
#include <doc/console.h>
#include <locale.h>


WINLIST::WINLIST()
{
	DbgFunc("WINLIST::WINLIST\n");

	win_list       = NULL;
	bold_font      = NULL;
	regular_font   = NULL;
	timer          = NULL;

	event_handler = NULL;
	event_arg     = NULL;

	last_selection = 0;
	last_time_selected.tv_sec = last_time_selected.tv_usec = 0;
	
	num_entries = 0;

	is_inited = BOOL_FALSE;
}

WINLIST::~WINLIST()
{
	DbgFunc("WINLIST::~WINLIST\n");

	if (timer) {
		delete(timer);
		timer = NULL;
	}
	if (win_list) {
		xv_destroy_safe(win_list);
		win_list = NULL;
	}
}

/*
 * Initialize winlist.
 */
STATUS
WINLIST::Init(Xv_opaque panel, int x, int y)
{
	if (IsInited())
		return(STATUS_OK);

	DbgFunc("WINLIST::Init\n");


	/*
	 * Create XView scrolling list object.
	 * Note that initially XV_SHOW is false.
	 */
	win_list = xv_create(panel, PANEL_LIST,
			XV_X,			x,
			XV_Y,			y,
			XV_SHOW,		FALSE,
			PANEL_CHOOSE_NONE,	FALSE,
			PANEL_CHOOSE_ONE,	TRUE,
			PANEL_READ_ONLY,	TRUE,
			PANEL_NOTIFY_PROC,	WINLIST::NotifyProc,
			PANEL_CLIENT_DATA,	(caddr_t) this,
			NULL);


	/*
	 * Find the bold and regular fonts for this panel.
	 * We use these to create bold entry titles.
	 */
	if ((regular_font = (Xv_Font) xv_get(panel, XV_FONT))  ==  XV_NULL) {
		console.Message(gettext("Can't get font for scrolling list"));
		return(STATUS_FAILED);
	}

	bold_font = (Xv_Font) xv_find(panel, FONT,
			FONT_FAMILY,	xv_get(regular_font, FONT_FAMILY),
			FONT_SIZE,	xv_get(regular_font, FONT_SIZE),
			FONT_STYLE,	FONT_STYLE_BOLD,
			NULL);

	if (bold_font == XV_NULL) {
		console.Message(
			gettext("Can't get bold font for scrolling list"));
		bold_font = regular_font;
	}


	/*
	 * Get list's scrollbar.
	 */
	scrollbar = (Scrollbar) XvGet(PANEL_LIST_SCROLLBAR);


	/*
	 * Create timer object.
	 */
	timer = new ITIMER();


	/*
	 * Make sure we've got everything we need.
	 */
	if (win_list     == NULL  ||
	    scrollbar    == NULL  ||
	    bold_font    == NULL  ||
	    regular_font == NULL)
		return(STATUS_FAILED);


	/*
	 * Mission accomplished.
	 */
	is_inited = BOOL_TRUE;

	return(STATUS_OK);
}

/*
 * Add entry to list.
 */
void
WINLIST::InsertEntry(int entry, caddr_t cookie, STRING &label, BOOL bold,
			GLYPH glyph)
{
	Xv_font	font = (bold ? bold_font : regular_font);
	char	*lbl = (label == NULL_STRING  ?  ""  :  (char *)label);


	assert(IsInited());
	assert(font != NULL);
	DbgFunc("WINLIST::InsertEntry " << lbl << endl);


	if (glyph == NULL) {

		xv_set(win_list,
			PANEL_LIST_INSERT,	entry,
			PANEL_LIST_STRING,	entry,	lbl,
			PANEL_LIST_FONT,	entry,	font,
			PANEL_LIST_CLIENT_DATA,	entry,	cookie,
			NULL);
	} else {

		xv_set(win_list,
			PANEL_LIST_INSERT,	entry,
			PANEL_LIST_STRING,	entry,	lbl,
			PANEL_LIST_FONT,	entry,	font,
			PANEL_LIST_CLIENT_DATA,	entry,	cookie,
			PANEL_LIST_GLYPH,	entry,	glyph,
			NULL);
	}


	++num_entries;
}

/*
 * Update specified list entry (version 1 - update string only)
 */
void
WINLIST::UpdateEntry(int entry, STRING &label, BOOL bold)
{
	Xv_font	font = (bold ? bold_font : regular_font);
	char	*lbl = (label == NULL_STRING  ?  ""  :  (char *)label);


	assert(IsInited());
	DbgFunc("WINLIST::UpdateEntry " << lbl << endl);


	if (entry < 0)
		return;
	assert(entry < num_entries);

	xv_set(win_list,
		PANEL_LIST_STRING,	entry,	(char*)lbl,
		PANEL_LIST_FONT,	entry,	font,
		NULL);
}

/*
 * Update specified list entry (version 2 - update glyph only)
 */
void
WINLIST::UpdateEntry(int entry, GLYPH glyph)
{
	assert(IsInited());
	DbgFunc("WINLIST::UpdateEntry" << endl);

	if (entry < 0)
		return;
	assert(entry < num_entries);

	xv_set(win_list,
		PANEL_LIST_GLYPH,	entry,	glyph,
		NULL);
}

/*
 * Delete entry from list.
 */
void
WINLIST::DeleteEntry(int entry)
{
	assert(IsInited());
	DbgFunc("WINLIST::DeleteEntry\n");

	assert(entry < num_entries);
	
	XvSet(PANEL_LIST_DELETE, entry);

	--num_entries;
}

/*
 * Clear the list (delete all entries).
 */
void
WINLIST::ClearList()
{
	assert(IsInited());
	DbgFunc("WINLIST::ClearList\n");

	for ( ; num_entries > 0; num_entries--)
		XvSet(PANEL_LIST_DELETE, 0);
}

caddr_t
WINLIST::GetEntryCookie(int entry)
{
	caddr_t	select;

	assert(IsInited());
	DbgFunc("WINLIST::GetEntryCookie\n");
	assert(entry >= 0  &&  entry < NumEntries());

	select = (caddr_t)xv_get(win_list, PANEL_LIST_CLIENT_DATA, entry);

	return(select);
}

/*
 * Get the entry number of the currently selected entry.
 * Returns -1 if there are no entries.
 */
int
WINLIST::GetSelection()
{
	int	entry;

	if (num_entries == 0)
		return(-1);

	for (entry = 0 ; entry < num_entries; entry++) {
		if ((BOOL)xv_get(win_list, PANEL_LIST_SELECTED, entry)
		    ==  BOOL_TRUE)
			break;
	}

	if (entry >= num_entries)
		return(-1);

	return(entry);
}

/*
 * Set the current selection to 'entry'.
 */
void
WINLIST::SetSelection(int entry)
{
	if (NumEntries() == 0)
		return;

	assert(entry >= 0);

	if (entry >= NumEntries())
		entry = NumEntries() - 1;

	xv_set(win_list,
		PANEL_LIST_SELECT, entry, TRUE,
		NULL);
}

/*
 * Fit list into specified width.
 */
void
WINLIST::FitWidth(int width)
{
	DbgFunc("WINLIST::FitWidth: " << width << endl);

	width -= (int) xv_get(scrollbar, XV_WIDTH);
	if (width < 100)
		width = 100;
	XvSet(PANEL_LIST_WIDTH, width);
}

/*
 * Fit list into specified height.
 */
void
WINLIST::FitHeight(int height)
{
	int	nrows;

	DbgFunc("WINLIST::FitHeight: " << height << endl);

	/*
	 * If list has a label, subtract the label height before
	 * calculating how many rows would fit into the specified height.
	 */
	if ((char *) XvGet(PANEL_LABEL_STRING)  !=  NULL) {
		height -= (int) xv_get(bold_font, FONT_SIZE);
		height -= 6;	//XXX fudge
	}

	nrows   = height / (int)XvGet(PANEL_LIST_ROW_HEIGHT);
	if (nrows < 4)
		nrows = 4;
	SetViewNumRows(nrows - 1);
}

/*
 * Set the entry currently at the top of the display window.
 */
void
WINLIST::SetViewTop(int entry)
{
	DbgFunc("WINLIST::SetViewTop: " << entry << endl);

	if (entry >= NumEntries())
		entry = NumEntries() - 1;
	else if (entry < 0);
		entry = 0;

	xv_set(scrollbar, SCROLLBAR_VIEW_START, entry, NULL);
}

/*
 * Selection callback routine for single and double click panel list events.
 * XXX	The TimeOut is a workaround for an XView panel list selection bug.
 *	Otherwise, we would simply invoke the callbacks directly from here.
 */
void
WINLIST::NotifyProc(
	Panel_list_item item,
	char *,
	int data,
	Panel_list_op op,
	Event *event)
{
	WINLIST	*winlist;
	caddr_t	cookie = (caddr_t)data;

	winlist = (WINLIST *) xv_get(item, PANEL_CLIENT_DATA);
	assert(winlist != NULL);

        if (op != PANEL_LIST_OP_SELECT)
                return;
 
        if ((cookie == winlist->last_selection) &&
            (IsDoubleClick(winlist->last_time_selected, event_time(event)))) {
                winlist->last_selection = NULL;
                winlist->XXXevent = WINLIST_EXECUTE_EVENT;
        } else {
                winlist->last_selection = cookie;
                winlist->last_time_selected = event_time(event);
                winlist->XXXevent = WINLIST_SELECT_EVENT;
        }

	if (winlist->event_handler != NULL) {
		//XXX workaround for XView panel list bug
		winlist->timer->TimeOut(0, 1000,
				(CALLBACK) WINLIST::XXXTimerEvent,
				(caddr_t) winlist);
//XXX		(*winlist->event_handler)(event, winlist, winlist->event_arg);
	}
}

void
WINLIST::XXXTimerEvent(WINLIST *winlist)
{
	DbgFunc("WINLIST::XXXTimerEvent" << endl);
	assert(winlist != NULL  &&  winlist->IsInited());

	if (winlist->event_handler != NULL)
		(*winlist->event_handler)(winlist->XXXevent,
					  winlist,
					  winlist->event_arg);
}
