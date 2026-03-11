#ident "@(#)bookmarkedit.cc	1.16 91/02/28 Copyright 1990 Sun Microsystems, Inc."

#include "bookmarkedit.h"
#include "bookmark.h"
#include "inputwin.h"
#include <locale.h>
#include <doc/notify.h>


static int	OBJ_KEY   = (int) xv_unique_key();


BOOKMARKEDIT::BOOKMARKEDIT()
{
	DbgFunc("BOOKMARKEDIT::BOOKMARKEDIT\n");

	bookmark = NULL;
	frame    = NULL;
	panel    = NULL;
	editwin  = NULL;
	bmnotify = NULL;

	event_handler = NULL;
	client_data     = NULL;
	
	is_inited = BOOL_FALSE;
}

BOOKMARKEDIT::~BOOKMARKEDIT()
{
	DbgFunc("BOOKMARKEDIT::~BOOKMARKEDIT\n");

	if (frame)
		xv_destroy_safe(frame);
	if (editwin)
		delete(editwin);
	if (bmnotify)
		delete(bmnotify);
}

STATUS
BOOKMARKEDIT::Init(Xv_opaque parent, BOOL nflag)
{
	int	x, y;
	char	*help;


	DbgFunc("BOOKMARKEDIT::Init\n");
	if (IsInited()) {
		return(STATUS_OK);
	}


	newflag = nflag;


	/*
	 * Create popup command frame for edit window.
	 */
	frame = xv_create(parent, FRAME_CMD,
			XV_WIDTH,		xv_get(parent, XV_WIDTH),
			XV_HEIGHT,		200,		//XXX
			FRAME_SHOW_RESIZE_CORNER, TRUE,
			FRAME_DONE_PROC,	BOOKMARKEDIT::FrameDoneProc,
			XV_KEY_DATA,		OBJ_KEY,	this,
			NULL);

	if (frame == NULL)
		goto failure;


	/*
	 * Get the frame's command panel and whip it into shape.
	 */
	if ((panel = xv_get(frame, FRAME_CMD_PANEL))  ==  NULL)
		goto failure;

	help = (newflag ? BMNEW_HELP : BMEDIT_HELP);
	xv_set(panel,
			WIN_DESIRED_WIDTH,	WIN_EXTEND_TO_EDGE,
			WIN_DESIRED_HEIGHT,	WIN_EXTEND_TO_EDGE,
			XV_KEY_DATA,		OBJ_KEY,	this,
			WIN_EVENT_PROC,		BOOKMARKEDIT::WinEventProc,
			XV_HELP_DATA,		help,
			NULL);

	/*
	 * Create bookmark label: "Bookmark for Foobars".
	 */
	name_widget = xv_create(panel, PANEL_MESSAGE,
			XV_X,			xv_col(panel, 0),
			XV_Y,			xv_row(panel, 0),
			PANEL_LABEL_STRING,	gettext("Comment:"),
			PANEL_LABEL_BOLD,	TRUE,
			NULL);

	/*
	 * Create "Title" field.
	 */
	help = (newflag ? BMNEW_TITLE_HELP : BMEDIT_TITLE_HELP);
	title_widget = xv_create(panel, PANEL_TEXT,
			PANEL_LABEL_STRING,	gettext("Title:"),
			PANEL_LABEL_BOLD,	TRUE,
			PANEL_VALUE_STORED_LENGTH, 200,
			PANEL_CLIENT_DATA,	(caddr_t)this,
			PANEL_NOTIFY_PROC,	BOOKMARKEDIT::TitleNotifyProc,
			XV_HELP_DATA,		help,
			NULL);

	/*
	 * Create "Comment:" label.
	 */
	label_widget = xv_create(panel, PANEL_MESSAGE,
			PANEL_LABEL_STRING,	gettext("Comment:"),
			PANEL_LABEL_BOLD,	TRUE,
			NULL);


	if (name_widget        == NULL ||
	    title_widget       == NULL ||
	    label_widget       == NULL)
		goto failure;

	/*
	 * Create comment window.
	 */
	x  = xv_col(panel, 0),
	y  = (int) xv_get(label_widget, XV_Y);
	y += (int) xv_get(label_widget, XV_HEIGHT);

	if ((editwin = new INPUTWIN())  ==  NULL  ||
	     editwin->Init(frame, x, y, 6)  !=  STATUS_OK)
		goto failure;

	help = (newflag ? BMEDIT_COMMENT_HELP : BMNEW_COMMENT_HELP);
	editwin->XvHelpData(help);
	editwin->XvSet(WIN_DESIRED_WIDTH, WIN_EXTEND_TO_EDGE);
	editwin->Show();


	/*
	 * Create "Save" button.
	 */
	help = (newflag ? BMNEW_CREATE_BUTTON_HELP : BMEDIT_SAVE_BUTTON_HELP);
	save_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,
				newflag ? gettext("Create") : gettext("Save"),
			PANEL_CLIENT_DATA,	(caddr_t)this,
			PANEL_NOTIFY_PROC,	BOOKMARKEDIT::ButtonEvent,
			XV_HELP_DATA,		help,
			NULL);

	if (save_button == NULL)
		goto failure;


	/*
	 * Create message handler.
	 */
	if ((bmnotify = new NOTIFY(frame))  ==  NULL)
		goto failure;

	if (newflag)
		bmnotify->Title(gettext("New Bookmark"));
	else
		bmnotify->Title(gettext("Edit Bookmark"));


	is_inited = BOOL_TRUE;
	return(STATUS_OK);

failure:

	if (frame)
		xv_destroy_safe(frame);
	if (editwin)
		delete(editwin);
	if (bmnotify)
		delete(bmnotify);

	frame = NULL;
	editwin = NULL;
	bmnotify = NULL;

	return(STATUS_FAILED);
}

void
BOOKMARKEDIT::Edit(BOOKMARK *edit)
{
	STRING	comment_label;


	assert(IsInited());
	assert(edit != NULL);
	DbgFunc("BOOKMARKEDIT::Edit\n");

	bookmark = edit;


	/*
	 * Show bookmark name: "Bookmark for Foobars".
	 */
	comment_label = gettext("Comment for ") + bookmark->Title();
	xv_set(name_widget, PANEL_LABEL_STRING, (char *)comment_label, NULL);


	/*
	 * Initialize "Title" field.
	 */
	xv_set(title_widget, PANEL_VALUE, (char *)bookmark->Title(), NULL);


	/*
	 * Initialize comment window.
	 * Set frame's title bar.
	 * Display correct 'action' button.
	 */
	if (newflag) {
		editwin->ClearText();
	} else {
		editwin->SetText(bookmark->Annotation());
	}


	/*
	 * Display editing window.
	 */
	ResizeEvent();	// make sure all the widgets are in the right place
	Show();
}

void
BOOKMARKEDIT::SaveEvent()
{
	STRING	title;		// bookmark comment field
	STRING	comment;	// bookmark title field


	assert(IsInited());
	assert(bookmark != NULL);
	DbgFunc("BOOKMARKEDIT::SaveEvent\n");


	/*
	 * Use the values from the panel items
	 * to update the bookmark 'title' and 'comment' fields.
	 */
	title = (char *) xv_get(title_widget, PANEL_VALUE);
	comment = editwin->GetText(BM_MAXCOMMENT);

	bookmark->SetTitle(title);
	bookmark->SetAnnotation(comment);


	// Invoke handler for this event, if one has been registerd.
	//
	if (event_handler != NULL)
		(*event_handler)(BMEDIT_SAVE_EVENT, this, client_data);


	/*
	 * Take the window down.
	 */
	Show(BOOL_FALSE);
}

void
BOOKMARKEDIT::CancelEvent()
{
	assert(IsInited());
	assert(bookmark != NULL);
	DbgFunc("BOOKMARKEDIT::CancelEvent\n");


	// Invoke handler for this event, if one has been registerd.
	//
	if (event_handler != NULL)
		(*event_handler)(BMEDIT_CANCEL_EVENT, this, client_data);


	// Take down the window (the pushpin is already out - that's why
	// we got called to begin with).
	//
	Show(BOOL_FALSE);
}

void
BOOKMARKEDIT::ResizeEvent()
{
	int	x, y;		// x, y coordinates of 'Save' button
	int	height;		// height of comment window


	assert(IsInited());
	DbgFunc("BOOKMARKEDIT::ResizeEvent\n");


	/*
	 * Position 'Save' button in middle of window at the bottom.
	 */
	x  = (int)xv_get(panel, XV_WIDTH) - (int)xv_get(save_button, XV_WIDTH);
	x /= 2;
	y  = (int)xv_get(panel, XV_HEIGHT) - PANEL_ITEM_Y_START;
	y -= (int)xv_get(save_button, XV_HEIGHT);

	if (x < 0) x = 0;		// watch out for really small window
	if (y < 0) y = 0;		// watch out for really small window
	xv_set(save_button, XV_X, x, XV_Y, y, NULL);


	/*
	 * Adjust comment window so that it doesn't obscure 'Save' button.
	 */
	height  = (int)xv_get(save_button, XV_Y)  -  (int)editwin->XvGet(XV_Y);
	height -= (int)xv_get(panel, WIN_ROW_GAP);
	if (height < 20) height = 20;	// watch out for really small window

	editwin->XvSet(XV_HEIGHT, height);


	/*
	 * Adjust width of Title field.
	 */
	int nchars = (int) editwin->XvGet(WIN_COLUMNS) - 10;
	if (nchars < 3) nchars = 3;	// watch out for really small window
	xv_set(title_widget, PANEL_VALUE_DISPLAY_LENGTH, nchars, NULL);
}

/*
 * Display/hide bookmark window.
 */
void
BOOKMARKEDIT::Show(BOOL flag)
{
	assert(IsInited());

	if (flag == BOOL_TRUE) {
		xv_set(frame, XV_SHOW, TRUE, NULL);
		// Initially set cursor focus in comment editing window.
		//XXX this does not work.  I don't know why.
		editwin->XvSetFocus();
	} else {
		xv_set(frame,
			FRAME_CMD_PUSHPIN_IN,	FALSE,
			XV_SHOW,		FALSE,
			NULL);
	}
}

void
BOOKMARKEDIT::ButtonEvent(Panel_item button, Event *)
{
	BOOKMARKEDIT	*bmedit;

	DbgFunc("BOOKMARKEDIT::ButtonEvent\n");

	bmedit = (BOOKMARKEDIT*) xv_get(button, PANEL_CLIENT_DATA);
	assert(bmedit != NULL);

	bmedit->SaveEvent();
}

// This event handler gets called when user explicitly takes out
// the pushpin.
//
void
BOOKMARKEDIT::FrameDoneProc(Frame frame)
{
	BOOKMARKEDIT	*bmedit;

	DbgFunc("BOOKMARKEDIT::FrameDoneProc" << endl);

	bmedit = (BOOKMARKEDIT *) xv_get(frame, XV_KEY_DATA, OBJ_KEY);
	assert(bmedit != NULL);

	bmedit->CancelEvent();
}

void
BOOKMARKEDIT::WinEventProc(Panel panel, Event *event)
{
	BOOKMARKEDIT	*bmedit;

	if (event_action(event) != WIN_RESIZE)
		return;

	DbgFunc("BOOKMARKEDIT::WinEventProc: resize event\n");
	EVENTLOG("resize bookmark edit window");

	bmedit = (BOOKMARKEDIT *) xv_get(panel, XV_KEY_DATA, OBJ_KEY);
	assert(bmedit != NULL);

	bmedit->ResizeEvent();
}

Panel_setting
BOOKMARKEDIT::TitleNotifyProc(Panel_item title, Event *)
{
	BOOKMARKEDIT	*bmedit = (BOOKMARKEDIT*) xv_get(title, PANEL_CLIENT_DATA);

	DbgFunc("BOOKMARKEDIT::TitleNotifyProc\n");
	assert(bmedit != NULL);

	/*
	 * Advance cursor to comment editing window.
	 */
	bmedit->editwin->XvSetFocus();

	return(PANEL_NONE);
}
