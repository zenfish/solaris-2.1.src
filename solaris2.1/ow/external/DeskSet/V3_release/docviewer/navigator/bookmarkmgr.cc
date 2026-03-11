#ident "@(#)bookmarkmgr.cc	1.28 91/03/19 Copyright 1990 Sun Microsystems, Inc."

#include <fcntl.h>
#include <locale.h>
#include <sys/stat.h>
#include <doc/abclient.h>
#include <doc/rpc_clnt.h>
#include <doc/notify.h>
#include <doc/dvlink.h>

#include "bookmark.h"
#include "bookmarkedit.h"
#include "bookmarklist.h"
#include "bookmarkmgr.h"
#include "inputwin.h"

void	EditButtonHandler(Panel_item, int, Event *);
void	DeleteButtonHandler(Panel_item, int, Event *);


BOOKMARKMGR::BOOKMARKMGR()
{
	DbgFunc("BOOKMARKMGR::BOOKMARKMGR\n");

	bmlist = NULL;
	bmwin  = NULL;
	bmedit = NULL;
	bmnew  = NULL;

	create_in_progress = BOOL_FALSE;
	edit_in_progress   = BOOL_FALSE;

	new_bookmark  = NULL;
	edit_bookmark = NULL;

	is_inited = BOOL_FALSE;
}

BOOKMARKMGR::~BOOKMARKMGR()
{
	DbgFunc("BOOKMARKMGR::~BOOKMARKMGR\n");

	if (bmlist)
		delete bmlist;
	if (bmwin)
		delete bmwin;
	if (bmedit)
		delete bmedit;
}

#ifdef	MC
STATUS
BOOKMARKMGR::Init(STRING bookmark_file)

#else	MC
STATUS
BOOKMARKMGR::Init()

#endif	MC	

{
	int	x, y;


	if (IsInited()) {
		return(STATUS_OK);
        }

	DbgFunc("BOOKMARKMGR::Init\n");
	assert(rpcmgr != NULL  &&  answerbook != NULL);


#ifdef	MC
	if (SetUpBookmarkDir() != STATUS_OK) {
		return (STATUS_FAILED);
	}

	
	/*
	 * Append bookmark file name to ~/.bookmark_dir
	 */
	bmfile  = getenv("HOME");	//XXX check for no HOME
	bmfile += "/.bookmark_dir/";
	bmfile += bookmark_file;

#else	MC
  	/*
 	 * Default bookmark file is "~/.bookmarks".
  	 */
#ifdef	HELIOS
	if ((bmfile = getenv("BOOKMARKS"))  ==  NULL_STRING) {
	  	bmfile  = getenv("HOME");	//XXX check for no HOME
	 	bmfile += "/.bookmarks";
	}
#else	HELIOS
  	bmfile  = getenv("HOME");	//XXX check for no HOME
 	bmfile += "/.bookmarks";
#endif	HELIOS
#endif 	MC

	notify->Busy(gettext("Reading bookmarks from %s") ,
		     (char *) bmfile);


	/*
	 * Bookmark widget panel was created by MODEMGR parent class ...
	 */
	if (panel == NULL)
		goto failure;
	xv_set(panel, XV_HELP_DATA, MODE_BOOKMARK_HELP, NULL);

	x = xv_col(panel, 0);
	y = 0;

	/*
	 * Create new bookmark list.
	 */
	if ((bmlist = new BOOKMARKLIST())  ==  NULL  ||
	     bmlist->Init(panel, x, y) !=  STATUS_OK)
		goto failure;

	bmlist->XvHelpData(BOOKMARK_LIST_HELP);
	xv_set(bmlist->XvHandle(),
	       PANEL_LAYOUT,		PANEL_VERTICAL,
	       PANEL_LABEL_STRING,	gettext("Existing Bookmarks:"),
	       NULL);


	// Register event handler for bookmark list "execute"
	// (double-click) and "select" (single-click) events.
	//
	bmlist->SetEventHandler(BOOKMARKMGR::BookmarkListEvent,
						(caddr_t) this);

	/*
	 * Create bookmark "Edit" and "Delete" buttons.
	 */
	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, 0);

	edit_button = xv_create(panel, PANEL_BUTTON,
			XV_X,			xv_col(panel,0),
			PANEL_LABEL_STRING,	gettext("Edit Bookmark..."),
			PANEL_NOTIFY_PROC,	EditButtonHandler,
			PANEL_CLIENT_DATA,	(caddr_t)this,
			XV_HELP_DATA,		BOOKMARK_EDIT_BUTTON_HELP,
			NULL);

	delete_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Delete Bookmark"),
			PANEL_NOTIFY_PROC,	DeleteButtonHandler,
			PANEL_CLIENT_DATA,	(caddr_t)this,
			XV_HELP_DATA,		BOOKMARK_DELETE_BUTTON_HELP,
			NULL);

	xv_set(panel, PANEL_LAYOUT, PANEL_VERTICAL, 0);


	/*
	 * Label comment window.
	 */
	winlabel = xv_create(panel, PANEL_MESSAGE,
			XV_X,			xv_col(panel,0),
			PANEL_LABEL_STRING,	gettext("Comment:"),
			PANEL_LABEL_BOLD,	TRUE,
			0);


	x = xv_col(panel, 0);
	y = 0;
	
	/*
	 * Create new bookmark comment window.
	 */
	if ((bmwin = new INPUTWIN())  ==  NULL  ||
	     bmwin->Init(frame, x, y, 6)  !=  STATUS_OK)
		goto failure;

	bmwin->XvSet(WIN_DESIRED_WIDTH, WIN_EXTEND_TO_EDGE);
	bmwin->XvHelpData(BOOKMARK_COMMENT_HELP);
	bmwin->TextReadOnly();	// look, but don't touch


	/*
	 * Create bookmark creation and editing windows,
	 * but we won't initialize them until they are first used.
	 */
	if ((bmnew  = new BOOKMARKEDIT())  ==  NULL  ||
	    (bmedit = new BOOKMARKEDIT())  ==  NULL)
		goto failure;


	/*
	 * Load bookmarks from bookmark file.
	 */
	bmlist->Load(bmfile);
	notify->Done();


	/*
	 * If there are no bookmarks,
	 * grey out widgets as appropriate.
	 *
	 * Otherwise, set selection and generate a select event so that
	 * the comment window, etc., will get synched up.
	 */
	if (bmlist->NumEntries()  ==  0) {
		DbgMed("BOOKMARKMGR::Init: no bookmarks" << endl);
		NoBookmarks();
	} else {
		bmlist->SetSelection(0);
		SelectEvent();
		notify->StatusLine("Read %d bookmarks from %s.",
			bmlist->NumEntries(), (char *)bmfile);
	}


	/*
	 * Mission accomplished.
	 */
	is_inited = BOOL_TRUE;
	return(STATUS_OK);


failure:

	/*
	 * Cleanup after failed initialization.
	 */
	notify->Done();
	notify->Warning(gettext("Can't create bookmark window."));

	if (panel)
		xv_destroy_safe(panel);
	if (bmwin)
		delete(bmwin);
	if (bmlist)
		delete(bmlist);

	return(STATUS_FAILED);
}

// Handle events from bookmark editor.
//
void
BOOKMARKMGR::BookmarkEditEvent(
	BMEDIT_EVENT event,
	BOOKMARKEDIT *bmedit,
	caddr_t client_data)
{
	BOOKMARKMGR	*bookmarkmgr = (BOOKMARKMGR *)client_data;
	BOOKMARK	*bookmark = bmedit->GetBookmark();

	assert(bookmarkmgr != NULL);
	assert(bookmark != NULL);
	DbgFunc("BOOKMARKMGR::BookmarkEditEvent: " << event << endl);


	switch (event) {

	case BMEDIT_SAVE_EVENT:
		bookmarkmgr->SaveEvent(bookmark);
		break;
	case BMEDIT_CANCEL_EVENT:
		bookmarkmgr->CancelEvent(bookmark);
		break;
	default:
		break;
	}
}

// Handle events from bookmark list.
//
void
BOOKMARKMGR::BookmarkListEvent(
	WINLIST_EVENT event,
	WINLIST *winlist,
	caddr_t client_data)
{
	BOOKMARKMGR	*bookmarkmgr = (BOOKMARKMGR *)client_data;

	assert(bookmarkmgr != NULL);
	assert(winlist != NULL);
	DbgFunc("BOOKMARKMGR::BookmarkListEvent: " << event << endl);


	switch (event) {

	case WINLIST_SELECT_EVENT:
		bookmarkmgr->SelectEvent();
		break;
	case WINLIST_EXECUTE_EVENT:
		bookmarkmgr->ViewEvent();
		break;
	default:
		assert(0);
	}
}

void
BOOKMARKMGR::SelectEvent()
{
	BOOKMARK	*bookmark;
	int		selected;	// currently selected bookmark
	STRING		comment_label;


	assert(bmwin  != NULL);
	assert(bmlist != NULL);
	assert(bmlist->NumEntries() > 0);


	/*
	 * Show the annotation and title of the selected bookmark.
	 */
	selected = bmlist->GetSelection();
	bookmark = (BOOKMARK *)bmlist->GetEntryCookie(selected);
	assert(bookmark != NULL);

	bmwin->SetText(bookmark->Annotation());

	comment_label = gettext("Comment for ") + bookmark->Title();
	xv_set(winlabel, PANEL_LABEL_STRING, (char *) comment_label, NULL);
}

void
BOOKMARKMGR::DeleteEvent()
{
	int		selected;
	BOOKMARK	*bookmark;
	BOOL		really_delete;
	STRING		yes_string, no_string;


	DbgFunc("BOOKMARKMGR::DeleteEvent\n");
	EVENTLOG("delete bookmark");
	assert(bmlist->NumEntries() > 0);


	/*
	 * Find the selected bookmark.
	 */
	selected = bmlist->GetSelection();
	bookmark = (BOOKMARK *) bmlist->GetEntryCookie(selected);


	/*
	 * Make sure its not the bookmark we're currently editing.
	 */
	if (edit_in_progress  &&  bookmark == edit_bookmark) {
		notify->Alert(
			gettext("You are currently editing that bookmark."));
		return;
	}


	/*
	 * Find the selected bookmark and delete it from the bookmark list.
	 */
	yes_string = gettext("Yes");
	no_string  = gettext("No");
	really_delete = notify->AlertPrompt(
					(char *)yes_string,
					(char *)no_string ,
					gettext("Really delete bookmark?"));

	if ( ! really_delete)
		return;


	/*
	 * Delete the selected bookmark from the bookmark list.
	 */
	notify->Busy(gettext("Deleting bookmark . . ."));
	bmlist->DeleteEntry(selected);


	/*
	 * Re-synch the bookmark list and comment window.
	 */
	if (bmlist->NumEntries()  >  0) {

		/*
		 * Set selection and generate a select event so that
		 * the comment window, etc., will get synched up.
		 */
		bmlist->SetSelection(selected);
		SelectEvent();
	} else {
		NoBookmarks();
	}


	/*
	 * Update bookmark file.
	 */
	bmlist->Save(NULL_STRING);
	notify->Done();

	notify->StatusLine(
		gettext("Bookmark deleted; updated bookmark file %s"),
		(char *)bmfile);
}

void
BOOKMARKMGR::EditEvent()
{
	int	selected;
	BOOL	newflag;


	assert(bmlist->NumEntries() > 0);
	DbgFunc("BOOKMARKMGR::EditEvent\n");
	EVENTLOG("edit bookmark");


	/*
	 * If we're already in the process of editing a bookmark ...
	 */
	if (edit_in_progress) {
		notify->Alert(
			gettext("You are already editing a bookmark"));
		return;
	}


	/*
	 * Initialize bookmark editing window if necessary.
	 */
	assert(bmedit != NULL);
	if ( ! bmedit->IsInited()) {

		if (bmedit->Init(frame, newflag=BOOL_FALSE) != STATUS_OK) {
			notify->Warning(gettext("Internal error: can't create bookmark editing window."));
			return;
		}

		// Register event handler for bookmark editor.
		//
		bmedit->SetEventHandler(BOOKMARKMGR::BookmarkEditEvent,
						(caddr_t) this);
	}

	selected = bmlist->GetSelection();
	edit_bookmark = (BOOKMARK *)bmlist->GetEntryCookie(selected);
	assert(edit_bookmark != NULL);

	edit_in_progress = BOOL_TRUE;
	bmedit->Edit(edit_bookmark);
}

/*
 * Create a bookmark to the document currently displayed in the Viewer.
 * Add it to user's bookmark list.
 */
void
BOOKMARKMGR::NewEvent()
{
	DOCUMENT	*doc;		// document we're marking
	DVLINK		whereami;
	STRING		title;		// title of currently display document
	STRING		annot;		// bookmark comment
	BOOL		newflag;
	char		buf[1000];

	DbgFunc("BOOKMARKMGR::NewEvent\n");


	/*
	 * If we're already in the process of creating a bookmark ...
	 */
	if (create_in_progress) {
		notify->Alert(gettext("You are already creating a new bookmark"));
		return;
	}


	/*
	 * Initialize bookmark editing window if necessary.
	 */
	assert(bmnew != NULL);
	if ( ! bmnew->IsInited()) {

		if (bmnew->Init(frame, newflag=BOOL_TRUE) != STATUS_OK) {
			notify->Warning(gettext("Internal error: can't create bookmark editing window."));
			return;
		}

		// Register event handler for bookmark editor.
		//
		bmnew->SetEventHandler(BOOKMARKMGR::BookmarkEditEvent,
						(caddr_t) this);
	}


	/*
	 * Make sure there's a Viewer out there ...
	 */
	if ( ! rpcmgr->ViewerPresent()) {
		notify->Warning(gettext("You must be viewing a document first."));
		return;
	}


	/*
	 * Determine which document we're currently viewing.
	 */
	whereami.SetCookie(rpcmgr->WhereAmI());

	if (!whereami.IsValid()  ||  whereami.LinkType() != DVLINK_VIEWOBJECT){
		DbgHigh("BOOKMARKMGR::NewEvent: where am I?\n");
		notify->Warning(gettext("Unable to create bookmark to current page."));
		return;
	}


	/*
	 * Get document's title.
	 * The only way to do this is to actually retrieve the
	 * document from the bookdb and look at the title field.
	 */
	if ((doc = answerbook->GetDocById(whereami.ViewObject()))  ==  NULL) {
		notify->Alert(gettext("Internal error: can't create bookmark."));
		return;
	}

	if (doc->Title() != NULL_STRING)
		title = doc->Title();
	else
		title = gettext("[No Title]");

	sprintf(buf, gettext("Page %d of %s"),
		whereami.ViewPage(), (char *)title);

	title = buf;

	delete(doc);		// all done


	EVENTLOG1("new bookmark", "%s", (char *)title);

	/*
	 * Create new bookmark object.
	 * Initialize fields.
	 */
	if ((new_bookmark = new BOOKMARK(whereami.GetCookie()))  ==  NULL) {
		DbgHigh("BOOKMARKMGR::NewEvent: out of memory\n");
		return;
	}

	new_bookmark->SetTitle(title);
	new_bookmark->SetDocTitle(title);
	new_bookmark->SetAnnotation(annot = gettext("(none)"));


	/*
	 * Load bookmark text into bookmark window for editing.
	 */
	create_in_progress = BOOL_TRUE;
	bmnew->Edit(new_bookmark);
}

void
BOOKMARKMGR::SaveEvent(BOOKMARK *bookmark)
{
	STRING	status;


	DbgFunc("BOOKMARKMGR::SaveEvent\n");

	assert(create_in_progress || edit_in_progress);
	assert(bookmark != NULL);
	assert(bookmark == new_bookmark  ||  bookmark == edit_bookmark);


	if (bookmark == edit_bookmark) {

		notify->Busy(gettext("Editing bookmark ..."));

		/*
		 * Determine where bookmark is in the list.
		 * XXX There should be a 'WINLIST::FindEntry()' method
		 * XXX that does this for us.
		 */
		for (int i = 0; i < bmlist->NumEntries(); i++) {
			if (bookmark == (BOOKMARK *) bmlist->GetEntryCookie(i))
				break;
		}
		assert(i < bmlist->NumEntries());


		/*
		 * Update bookmark list entry for edited bookmark.
		 * If edited entry is currently selected, then its
		 * comment is currently displayed, so update the
		 * comment window too.
		 */
		bmlist->UpdateEntry(i);
		if (i == bmlist->GetSelection())
			SelectEvent();

		edit_in_progress = BOOL_FALSE;
		edit_bookmark = NULL;

		/*
		 * Update bookmark file.
		 */
		bmlist->Save(NULL_STRING);
		notify->Done();

		status = gettext("Changes to bookmark saved; updated bookmark file ") + bmfile;
		notify->StatusLine(status);

	} else {

		notify->Busy(gettext("Creating new bookmark ..."));

		/*
		 * Add bookmark to the end of the list.
		 * Highlight the new entry.
		 * Have 'SelectEvent()' synch up the comment window.
		 */
		if (bmlist->NumEntries() == 0)
			SomeBookmarks();
		bmlist->Add(bookmark);
		bmlist->SetSelection(bmlist->NumEntries() - 1);
		SelectEvent();

		//XXX need to make sure entry is visible

		create_in_progress = BOOL_FALSE;
		new_bookmark = NULL;

		/*
		 * Update bookmark file.
		 */
		bmlist->Save(NULL_STRING);
		notify->Done();

		status = gettext("New bookmark created; updated bookmark file ") + bmfile;
		notify->StatusLine(status);
	}
}

void
BOOKMARKMGR::CancelEvent(BOOKMARK *bookmark)
{
	DbgFunc("BOOKMARKMGR::CancelEvent\n");

	assert(create_in_progress || edit_in_progress);
	assert(bookmark != NULL);
	assert(bookmark == new_bookmark  ||  bookmark == edit_bookmark);

	if (bookmark == edit_bookmark) {

		edit_in_progress = BOOL_FALSE;
		edit_bookmark = NULL;

	} else {

		create_in_progress = BOOL_FALSE;
		new_bookmark = NULL;

		/*
		 * Delete new bookmark that we created in 'NewEvent()'.
		 */
		delete(new_bookmark);
	}
}

void
BOOKMARKMGR::Show(BOOL flag)
{
	DbgFunc("BOOKMARKMGR::Show\n");
	xv_set(panel, XV_SHOW, flag, NULL);
	bmwin->Show(flag);
	bmlist->XvShow(flag);
}

/*
 * Adjust UI to indicate there are no bookmarks in the list.
 */
void
BOOKMARKMGR::NoBookmarks()
{
	xv_set(winlabel,      PANEL_INACTIVE, TRUE, NULL);
	xv_set(edit_button,   PANEL_INACTIVE, TRUE, NULL);
	xv_set(delete_button, PANEL_INACTIVE, TRUE, NULL);

	bmwin->ClearText();
	xv_set(winlabel, PANEL_LABEL_STRING, gettext("Comment for:") , NULL);
	notify->StatusLine( gettext("(No bookmarks)") );
}

/*
 * Adjust UI to indicate there are some bookmarks in the list.
 */
void
BOOKMARKMGR::SomeBookmarks()
{
	xv_set(winlabel,      PANEL_INACTIVE, FALSE, NULL);
	xv_set(edit_button,   PANEL_INACTIVE, FALSE, NULL);
	xv_set(delete_button, PANEL_INACTIVE, FALSE, NULL);
}

/*
 * Get document id of current selection.
 */
STRING &
BOOKMARKMGR::GetSelection()
{
	int	selection;

	assert(bmlist != NULL);
	DbgFunc("BOOKMARKMGR::GetSelection\n");

	if ((selection = bmlist->GetSelection())  <  0)
		return(NULL_STRING);

	return(bmlist->GetEntryId(selection));
}

void
BOOKMARKMGR::ResizeEvent()
{
	int	winy;			// annotation window y origin
	int	labely;			// annotation window label y origin
	int	buttony;		// button y origin
	int	listheight, listwidth;	// height, width of bookmark list

	DbgFunc("BOOKMARKMGR::ResizeEvent\n");

	/*
	 * Make sure we've had time to set up to handle resize events.
	 */
	if ( ! IsInited())
		return;


	/*
	 * Position annotation window at the bottom of the panel.
	 */
	winy = (int) xv_get(panel, XV_HEIGHT) - bmwin->XvGet(XV_HEIGHT);
	bmwin->XvSet(XV_Y, winy + (int)xv_get(panel,XV_Y));


	/*
	 * Position window label just above annotation window.
	 */
	labely = winy - (int)xv_get(winlabel, XV_HEIGHT);
	xv_set(winlabel, XV_Y, labely, NULL);


	/*
	 * Position buttons a bit above window label.
	 */
	buttony  = labely - (int)xv_get(edit_button, XV_HEIGHT);
	buttony -= 2 * PANEL_ITEM_Y_START;
	xv_set(edit_button, XV_Y, buttony, NULL);
	xv_set(delete_button, XV_Y, buttony, NULL);


	/*
	 * Resize bookmark list to fit into remaining room above
	 * the buttons.
	 */
	listheight = buttony - 2*PANEL_ITEM_Y_START - (int)bmlist->XvGet(XV_Y);
	listwidth  = (int) xv_get(panel, XV_WIDTH);
	listwidth -= (int) bmlist->XvGet(XV_X);
	bmlist->Fit(listwidth, listheight);
 	/*
 	 * Workaround for SDR #dv226.
 	 * When window shrinks, the order in which we redraw widgets (above)
 	 * causes the buttons and labels to get trashed.
 	 * So we redraw them here to insure they are properly rendered.
 	 */
	xv_set(edit_button,	XV_SHOW, TRUE, NULL);
	xv_set(delete_button,	XV_SHOW, TRUE, NULL);
	xv_set(winlabel,	XV_SHOW, TRUE, NULL);
	
}

void
EditButtonHandler(Panel_item button, int, Event *)
{
	BOOKMARKMGR	*mgr = (BOOKMARKMGR *)xv_get(button,PANEL_CLIENT_DATA);

	assert(mgr != NULL);
	mgr->EditEvent();
}

void
DeleteButtonHandler(Panel_item button, int, Event *)
{
	BOOKMARKMGR	*mgr = (BOOKMARKMGR *)xv_get(button,PANEL_CLIENT_DATA);

	assert(mgr != NULL);
	mgr->DeleteEvent();
}

#ifdef	MC
/*
 * Check if ~/.bookmarks exists - Test 1
 * Check if ~/.bookmark_dir exists - Test 2
 * If neither exist, create ~/.bookmark_dir
 * If Test 1 passes and Test 2 fails, create ~/.bookmark_dir and copy .bookmarks
 * into it
 * If Test 2 passes and Test 1 fails, do nothing, we're all set up.
 * If Test 1 and Test 2 pass, do nothing
 */
STATUS
BOOKMARKMGR::SetUpBookmarkDir()
{
	BOOL	file_exists = BOOL_TRUE, dir_exists = BOOL_TRUE;
	STRING	home_dir = getenv ("HOME"); 	// XXX check for no HOME
	STRING	old_bmfile = home_dir + "/.bookmark";
	STRING	bmdir = home_dir + "/.bookmark_dir";
	int	err;
	
	// check file_exists
	int fd = open ((char *)old_bmfile, O_RDWR);
	if (fd == -1)	{
		err = errno;
		
		if (err == ENOENT)
			file_exists = BOOL_FALSE;
	}
	else
		close (fd);
	
	// check dir_exists
	int dd = open ((char *)bmdir, O_RDONLY);
	if (dd == -1)	{
		err = errno;
		if (err == ENOENT)
			dir_exists = BOOL_FALSE;
	}
	else
		close (dd);
	
	// if file_exists and dir_exists are false
	if (file_exists == BOOL_FALSE && dir_exists == BOOL_FALSE)	{
		if ((mkdir ((char *)bmdir, 
			    S_IRWXU|S_IRGRP|S_IXGRP|S_IROTH|S_IXOTH))== -1)
			return (STATUS_FAILED);
		return (STATUS_OK);
	}
	
	// if file_exists and !dir_exists, create the dir and link the file to it
	if (file_exists == BOOL_TRUE && dir_exists == BOOL_FALSE)	{
		if ((mkdir ((char *)bmdir, 
			    S_IRWXU|S_IRGRP|S_IXGRP|S_IROTH|S_IXOTH))== -1)
			return (STATUS_FAILED);
		// build the target path for the link command
		STRING	new_bookmark = bmdir + "/bookmarks";
		if ((link ((char *)old_bmfile, (char *)new_bookmark)) == -1)
			return (STATUS_FAILED);
		return (STATUS_OK);
	}

}
#endif	MC

