#ident "@(#)winmgr.cc	1.152 92/04/22 Copyright 1990 Sun Microsystems, Inc."


#include <doc/abclient.h>
#include <doc/bookfinder.h>
#include <doc/rpc_clnt.h>
#include <doc/dvlink.h>
#include <doc/console.h>
#include "winmgr.h"
#include "winctrl.h"
#include "winframe.h"
#include "tocmgr.h"
#include "searchmgr.h"
#include "bookmarkmgr.h"
#include "printwin.h"
#include "propsheet.h"
#include <doc/notify.h>


WINMGR::WINMGR()
{
	toc_mgr      = NULL;
	search_mgr   = NULL;
	bookmark_mgr = NULL;
	winframe     = NULL;
	winctrl      = NULL;
	printwin     = NULL;
	properties   = NULL;

	curr_mode_mgr = NULL;
	curr_mode     = MODE_NONE;

	is_inited = BOOL_FALSE;
}

WINMGR::~WINMGR()
{
	if (toc_mgr) {
		delete(toc_mgr);
		toc_mgr = NULL;
	}
	if (search_mgr) {
		delete(search_mgr);
		search_mgr = NULL;
	}
	if (bookmark_mgr) {
		delete(bookmark_mgr);
		bookmark_mgr = NULL;
	}
	if (winctrl) {
		delete winctrl;
		winctrl = NULL;
	}
	if (printwin) {
		delete printwin;
		printwin = NULL;
	}
	if (properties) {
		delete properties;
		properties = NULL;
	}
	if (winframe) {
		delete winframe;
		winframe = NULL;
	}
}

STATUS
WINMGR::Init(STRING &answerbook_id, STRING &language)
{
	STRING		frame_label;
	extern char	*navigator_version;	// version string; generated
						// by Makefile


	if (IsInited())
		return(STATUS_OK);


	assert(answerbook == NULL);
	DbgFunc("WINMGR Initialize\n");


	/*
	 * Create top level window data structures.
	 */
	if ((winframe = new WINFRAME())             ==  NULL          ||
	     winframe->Init()                       ==  STATUS_FAILED ||
	    (winctrl  = new WINCTRL())              ==  NULL          ||
	     winctrl->Init(FrameHandle())           ==  STATUS_FAILED ||
	    (notify   = new NOTIFY(FrameHandle()))  ==  NULL) {

		console.Message(gettext("out of memory"));
		return(STATUS_FAILED);
	}


	/*
	 * Label window frame.
	 */
	frame_label  = gettext("Navigator");
	frame_label += " ";
	frame_label += navigator_version;
	notify->Title(frame_label);


	/*
	 * Create print window.
 	 * Don't initialize it - that will happen when it's
	 * used for the first time.
	 */
	if ((printwin = new PRINTWIN())  ==  NULL) {
		console.Message(gettext("out of memory"));
		return(STATUS_FAILED);
	}


	// Register window control event handler
	// (Mode Select, New Bookmark, etc.).
	//
	winctrl->SetEventHandler(WINMGR::WinControlEvent, (caddr_t) this);


#ifdef	MC
	// Tell window controller the list of AnswerBook names
	//
	collections = answerbook->GetCollectionInfo();
	winctrl->SetCollList(collections, collection_id);
#endif	MC

	is_inited = BOOL_TRUE;		// mission accomplished


	// Load AnswerBook.
	//
	return(LoadAnswerBook(answerbook_id, language));
}

// Load an AnswerBook into the Navigator.
// Create TOC, Search, and Bookmark windows.
// Handle the case where we're replacing an existing AnswerBook
// and don't blow the existing AnswerBook away if we're unable to
// load the new one.
//
STATUS
WINMGR::LoadAnswerBook(STRING &answerbook_id, STRING &language)
{
	ABCLIENT	*new_answerbook;
	NAVMODE		save_mode;		// current navigational mode


	assert(IsInited());
	assert(answerbook_id != NULL_STRING);
	DbgFunc("WINMGR::LoadAnswerBook:"
		<< " id="	<< answerbook_id
		<< " language="	<< language
		<< endl);

	// Create and initialize connection to answerbook's server.
	//
	if ((new_answerbook = new ABCLIENT())  ==  NULL) {
		notify->Warning(gettext("Out of memory"));
		return(STATUS_FAILED);
	}

	if (new_answerbook->Init(answerbook_id, language)  !=  STATUS_OK) {
		notify->Warning(
			gettext("Can't initialize '%s' (check $BOOKINFO)"),
			~answerbook_id);
		return(STATUS_FAILED);
	}

	// Replace old AnswerBook with this one.
	//
	if (answerbook != NULL)
		delete(answerbook);
	answerbook = new_answerbook;


#ifdef	MC
	// Find bookmark file for this AnswerBook.
	//
	bookmark_file = info->BookMarkFile();
#endif	MC
	

#ifdef	MC
	// Tell window controller whether search is allowed or not
	//
	if (index_list == NULL)
		winctrl->SetModeChoices (BOOL_FALSE);
	else
		winctrl->SetModeChoices (BOOL_TRUE);
#endif	MC
	

	// Delete any existing mode managers so they'll get reinitialized
	// using the new AnswerBook.
	//
	if (toc_mgr)
		delete(toc_mgr);
	if (search_mgr)
		delete(search_mgr);
	if (bookmark_mgr)
		delete(bookmark_mgr);

	toc_mgr       = NULL;
	search_mgr    = NULL;
	bookmark_mgr  = NULL;
	curr_mode_mgr = NULL;
	save_mode     = (curr_mode == MODE_NONE ? MODE_TOC : curr_mode);
	curr_mode     = MODE_NONE;


	// Restore Navigator to whatever mode it was in when we began
	// this operation, but with the new AnswerBook.
	// If this doesn't work, try putting it in TOC mode.
	//
	if (SetNavMode(save_mode) != STATUS_OK	&&
	    (save_mode == MODE_TOC  ||  SetNavMode(MODE_TOC) != STATUS_OK)) {
		return(STATUS_FAILED);
	}

	// Set book title in the footer.
	//
	notify->Mode(gettext("AnswerBook: %s"),
			~answerbook->GetAnswerBookTitle());

	return(STATUS_OK);
}

void
WINMGR::MainLoop()
{
	assert(IsInited());

	winframe->EnterEventLoop();
}

/*
 * Display document in Viewer window.
 */
void
WINMGR::ViewDocument(STRING &cookie)
{
	DVLINK		link(cookie);
	DOCUMENT	*doc;
	STRING		title;		// title of current selection
	STATUS		status;


	assert(rpcmgr != NULL);
	assert(curr_mode_mgr != NULL);


	if ( ! link.IsValid()  ||  link.LinkType() != DVLINK_VIEWOBJECT) {
		DbgHigh("WINMGR::ViewDocument: invalid docid\n");
		notify->Warning(gettext("No document to view"));
		return;
	}


	/*
	 * Get document's record.
	 */
	if ((doc = answerbook->GetDocById(link.ViewObject()))  ==  NULL) {
		STRING		docid    = link.ViewObject();
		STRING		bookname = GetBookIdFromDocId(docid);
		STRING		bookid   = MakeDocId(bookname, NULL_STRING); 
		DOCUMENT	*bookdoc;

		if ((bookdoc = answerbook->GetDocById(bookid))  ==  NULL) {
		    console.Message(gettext(
			"Can't view document '%s': can't find book '%s'."),
			~docid,
			~bookname);
		    console.Message(gettext(
			"Check answerbook configuration file ($BOOKINFO)."));

		} else {
		    console.Message(gettext(
		    "Can't view document '%s': not present in book '%s' (%s)"),
			~docid,
			~bookdoc->Title(),
			~bookname);
		    delete(bookdoc);
		}

		notify->Warning(gettext("Can't view document"));
		return;
	}


	/*
	 * If document is a link (reference) to another book,
	 * resolve that link first.  Unresolved book links do not
	 * contain necessary information like view methods.
	 */
	if (doc->IsBookLink()) {

		DOCUMENT	*linkdest;

		if ((linkdest = answerbook->ResolveBookLink(doc))  ==  NULL) {
		    console.Message(gettext(
			"Can't view document '%s': can't find book '%s'."),
			~doc->Title(),
			~doc->ChildId());
		    console.Message(gettext(
			"Check answerbook configuration file ($BOOKINFO)."));
		    notify->Warning(gettext("Can't view document '%s'"),
					~doc->Title());
		    return;
		}

		delete(doc);
		doc = linkdest;
		link.SetCookie(MakeViewObjectLink(doc->Id()));
	}

	/*
	 * Get document title
	 */
	if ((title = doc->Title()) == NULL_STRING)
		title = gettext("(No Title)");


	/*
	 * Verify that document has a viewing method.
	 * It's ok if certain documents in the TOC don't have
	 * view methods (i.e., all documents above the 'book' level).
	 * All other documents should have a view method.
	 */
	if (doc->ViewMethod()  ==  NULL_STRING) {
		DbgHigh("WINMGR::ViewDocument: no view method: "
			<< *doc << endl);
		if (winctrl->GetMode() != MODE_TOC)
			notify->Warning(gettext("Document not viewable: %s"),
					~title);
		return;
	}


	delete(doc);		// clean up after ourselves


	EVENTLOG1("view document", "%s", ~title);
	DbgFunc("WINMGR::ViewDocument: "
		<< title << " (" << link.GetCookie() << ")" << endl);


        /*
	 * Send a hypertext 'view' link to the Viewer.
	 * The Viewer will see this as an 'object' link,
	 * get this document's view method, and execute the view method.
	 *
	 * Note that we could get this doc's view method ourselves and just
	 * send that to the Viewer, but then the Viewer would not know
	 * which object it's currently displaying, which it needs to know
	 * to support things like bookmarks.
	 */
	if ( ! rpcmgr->ViewerPresent()) {

		notify->Busy(gettext("Starting new Viewer . . ."));
		status = rpcmgr->StartViewer(
				link.GetCookie(),
				answerbook->GetAnswerBookId(),
				answerbook->GetPrimaryLanguage(),
				(CALLBACK) WINMGR::StartViewerEvent,
				(caddr_t)  this);

		if (status != STATUS_OK) {
			notify->Done();
			notify->Warning(gettext("Could not start new Viewer"));
		}

	} else {
		notify->Busy(gettext("Viewing %s"), 
			     ~title);
		status = rpcmgr->ExecuteLink(link.GetCookie());
		notify->Done();
		if (status != STATUS_OK)
			notify->Warning(gettext("Could not display document"));
	}


}

void
WINMGR::StartViewerEvent(STATUS status)
{
	DbgFunc("WINMGR::StartViewerEvent: " << status << endl);

	notify->Done();

	if (status != STATUS_OK)
		notify->Warning(gettext("Could not start new Viewer"));
}

void
WINMGR::PrintDocument(STRING &cookie)
{
	DVLINK		link(cookie);
	DOCUMENT	*doc;
	STRING		title;		// title of current selection


	assert(rpcmgr != NULL);
	assert(curr_mode_mgr != NULL);


	if ( ! link.IsValid() || link.LinkType() != DVLINK_VIEWOBJECT) {
		DbgHigh("WINMGR::PrintDocument: invalid docid\n");
		notify->Warning(gettext("No document to print"));
		return;
	}


	/*
	 * Get document's record.
	 */
	if ((doc = answerbook->GetDocById(link.ViewObject()))  ==  NULL) {
		DbgHigh("WINMGR::PrintSelection: can't get document: "
			<< link.ViewObject() << endl);
		notify->Warning(gettext("Can't print document: invalid id %s"),
				~link.ViewObject());
		return;
	}


	/*
	 * If document is a link (reference) to another book,
	 * resolve that link first.  Unresolved book links do not
	 * contain necessary information like print methods.
	 */
	if (doc->IsBookLink()) {

		DOCUMENT	*linkdest;

		if ((linkdest = answerbook->ResolveBookLink(doc))  ==  NULL) {
			notify->Warning(
				gettext("Can't view %s: can't find book %s"),
					~doc->Title() ,
					~doc->ChildId());
			return;
		}

		delete(doc);
		doc = linkdest;
		link.SetCookie(MakeViewObjectLink(doc->Id()));
	}


	/*
	 * Get document title
	 */
	if ((title = doc->Title()) == NULL_STRING)
		title = gettext("(No Title)");


	/*
	 * Verify that document has a print method.
	 */
	if (doc->PrintMethod()  ==  NULL_STRING) {
		DbgHigh("WINMGR::PrintSelection: no print method: "
			<< doc << endl);
		notify->Warning(gettext("Document not printable: %s") ,
				~title);
		return;
	}


	EVENTLOG1("print document", "%s", ~title);

	DbgMed("WINMGR::PrintSelection: " << title << endl);


	/*
	 * Print document.
	 */
	assert(printwin != NULL);
	if ( ! printwin->IsInited()  &&
	       printwin->Init(FrameHandle()) != STATUS_OK) {
		notify->Warning(gettext("Can't create print window"));
		return;
	}

	printwin->PrintDocument(link.GetCookie());

	delete(doc);		// clean up after ourselves

}

/*
 * Change navigator mode (Contents, Search, Bookmark).
 * If successfull, returns new mode.
 * Otherwise, returns current mode.
 */
STATUS
WINMGR::SetNavMode(NAVMODE new_mode)
{
	MODEMGR		*new_mode_mgr = NULL;


	assert(IsInited());


	if (new_mode == curr_mode)
		return(STATUS_OK);


	switch (new_mode) {

	case MODE_TOC:
		new_mode_mgr = GetTocMgr();
		EVENTLOG("toc mode");
		break;

	case MODE_SEARCH:
		new_mode_mgr = GetSearchMgr();
		EVENTLOG("search mode");
		break;

	case MODE_BOOKMARK:
		new_mode_mgr = GetBookmarkMgr();
		EVENTLOG("bookmark mode");
		break;

	case MODE_NONE:
	default:
		assert(0);
		break;
	}


	if (new_mode_mgr == NULL) {
		if (curr_mode != MODE_NONE)
			winctrl->SetMode(curr_mode);
		return(STATUS_FAILED);
	}


	/*
	 * Take down old lists and windows
	 * and put up the new ones.
	 * Send a resize event to the new mode panel just in case
	 * it hasn't gotten one yet (i.e., when the first time).
	 * This is redundant, but it's cheap and it gets the job done
	 * (previously we were missing initial resize events under some
	 * circumstances).
	 */
	if (curr_mode_mgr)
		curr_mode_mgr->Show(BOOL_FALSE);
	new_mode_mgr->Show();
	new_mode_mgr->ResizeEvent();


	// Set event handler for mode manager "View" and "Print" events.
	// This only needs to be done once (right after the 'Init()')
	// but it's easier to do it here, and it won't hurt
	// to do it every time.
	//
	new_mode_mgr->SetEventHandler(WINMGR::ModeMgrEvent, (caddr_t) this);

	assert(new_mode != MODE_NONE);
	winctrl->SetMode(new_mode);

	curr_mode     = new_mode;
	curr_mode_mgr = new_mode_mgr;

	DbgFunc("WINMGR::SetNavMode: " <<  new_mode << endl ) ;
	return(STATUS_OK);
}

// Initialize TOC manager.
//
TOCMGR *
WINMGR::GetTocMgr()
{
	assert(answerbook != NULL);
	DbgFunc("WINMGR::GetTocMgr" << endl);

	
	// If this is the first time,
	// create and initialize the toc manager.
	//
	if (toc_mgr == NULL  &&  (toc_mgr = new TOCMGR())  ==  NULL) {
		notify->Warning(gettext("Out of memory"));
		return(NULL);
	}

	if ( ! toc_mgr->IsInited()	&&
	    toc_mgr->Init(answerbook->GetAnswerBookId()) == STATUS_FAILED) {
		delete(toc_mgr);
		return(toc_mgr = NULL);
	}

	return(toc_mgr);
}

// Initialize Search manager.
//
SEARCHMGR *
WINMGR::GetSearchMgr()
{
	STRING	search_index;

	assert(answerbook != NULL);
	DbgFunc("WINMGR::GetSearchMgr" << endl);

	// If there are no indices to search, don't bother.
	//
	if ((search_index = answerbook->GetAnswerBookIndex()) == NULL_STRING) {
		notify->Warning(gettext("AnswerBook not searchable: %s"),
				~answerbook->GetAnswerBookTitle());
		return(NULL);
	}


	// If this is the first time,
	// create and initialize the search manager.
	//
	if (search_mgr == NULL  &&  (search_mgr = new SEARCHMGR())  ==  NULL) {
		notify->Warning(gettext("Out of memory"));
		return(NULL);
	}

	if ( ! search_mgr->IsInited()	&&
	    search_mgr->Init(search_index) == STATUS_FAILED) {
		delete(search_mgr);
		return(search_mgr = NULL);
	}

	return(search_mgr);
}

// Initialize bookmark manager.
//
BOOKMARKMGR *
WINMGR::GetBookmarkMgr()
{
	assert(answerbook != NULL);
	DbgFunc("WINMGR::GetBookMarkMgr" << endl);

#ifdef	MC
	if (bookmark_file == NULL) {
		notify->Warning(gettext("is not bookmark-able %s") ,
				~answerbook->GetAnswerBookTitle());
		return(NULL);
	}
#endif	MC

	// If this is the first time,
	// create and initialize the bookmark manager.
	//
	if (bookmark_mgr == NULL	&&
	   (bookmark_mgr = new BOOKMARKMGR())  ==  NULL) {
		notify->Warning(gettext("Out of memory"));
		return(NULL);
	}

	if ( ! bookmark_mgr->IsInited()	&&
#ifdef	MC
	    bookmark_mgr->Init(bookmark_file) == STATUS_FAILED) {
#else	MC
	    bookmark_mgr->Init()              == STATUS_FAILED) {
#endif	MC
		delete(bookmark_mgr);
		bookmark_mgr = NULL;
		return(NULL);
	}

	return(bookmark_mgr);
}

// Initialize Property Sheet.
//
PROPSHEET *
WINMGR::GetPropSheet()
{
	DbgFunc("WINMGR::GetPropSheet" << endl);

	
	// If this is the first time,
	// create and initialize a Property Sheet.
	//
	if (properties == NULL	&&  (properties = new PROPSHEET()) == NULL) {
		notify->Warning(gettext("Out of memory - can't display Property Sheet"));
		return(NULL);
	}

	if ( ! properties->IsInited()	&&
	    properties->Init(FrameHandle()) != STATUS_OK) {
		notify->Warning(gettext("Can't initialize Property Sheet"));
		delete(properties);
		return(properties = NULL);
	}


	// Have Property Sheet notify us when user clicks on
	// "Reset" or "Apply" buttons so we can do the right thing.
	//
	properties->SetEventHandler(WINMGR::PropSheetEvent, (caddr_t) this);

	return(properties);
}

// Dispatch Window Control events.
void
WINMGR::WinControlEvent(WC_EVENT event, WINCTRL *winctrl, caddr_t arg)
{
	WINMGR	*winmgr = (WINMGR *)arg;


	assert(winmgr != NULL);
	DbgFunc("WINMGR::WinControlEvent: " << event << endl);


	switch (event) {

	case WC_MODE_EVENT:
		winmgr->SetNavMode(winctrl->GetMode());
		EVENTLOG("press VIEW button");
		break;

	case WC_VIEW_EVENT:
		assert(winmgr->curr_mode_mgr != NULL);
		winmgr->curr_mode_mgr->ViewEvent();
		EVENTLOG("press VIEW button");
		break;

	case WC_PRINT_EVENT:
		assert(winmgr->curr_mode_mgr != NULL);
		winmgr->curr_mode_mgr->PrintEvent();
		EVENTLOG("select PRINT menu item");
		break;

	case WC_PRINT_PAGE_EVENT:
		winmgr->PrintPageEvent();
		EVENTLOG("select PRINT PAGE menu item");
		break;

	case WC_BOOKMARK_EVENT:
		if (winmgr->GetBookmarkMgr() != NULL)
			winmgr->GetBookmarkMgr()->NewEvent();
		EVENTLOG("press NEW BOOKMARK button");
		break;

	case WC_PROPS_EVENT:
		if (winmgr->GetPropSheet() != NULL)
			winmgr->GetPropSheet()->Show();
		EVENTLOG("press PROPERTIES button");
		break;
#ifdef	MC
	case WC_COLL_LOAD_EVENT:
//XXX		winmgr->LoadAnswerBook();
		break;
#endif	MC
	default:
		assert(0);
		break;
	}
}

// Dispatch Property Sheet events.
//
void
WINMGR::PropSheetEvent(PROPS_EVENT event, PROPSHEET *, caddr_t client_data)
{
	WINMGR	*winmgr = (WINMGR *) client_data;

	assert(winmgr != NULL);
	DbgFunc("WINMGR::PropSheetEvent: " << event << endl);

	switch (event) {

	case PROPS_APPLY_EVENT:
		winmgr->PropsApplyEvent();
		EVENTLOG("press PROPS APPLY button");
		break;
	case PROPS_RESET_EVENT:
		winmgr->PropsResetEvent();
		EVENTLOG("press PROPS RESET button");
		break;
	default:
		assert(0);
	}
}

// Dispatch Mode Manager Sheet events.
//
void
WINMGR::ModeMgrEvent(MODEMGR_EVENT event, MODEMGR *modemgr,caddr_t client_data)
{
	WINMGR	*winmgr = (WINMGR *) client_data;
	STRING	docid;

	assert(winmgr != NULL);
	DbgFunc("WINMGR::ModeMgrEvent: " << event << endl);


	switch (event) {

	case MODEMGR_VIEW_EVENT:
		docid = modemgr->GetSelection();
		winmgr->ViewDocument(docid);
		break;

	case MODEMGR_PRINT_EVENT:
		docid = modemgr->GetSelection();
		winmgr->PrintDocument(docid);
		break;

	default:
		assert(0);
	}
}

/*
 * Handle "Print Page" events (user just selected the "Print Page" menu item).
 * Ask the Viewer which page (document) is currently displayed,
 * then print it.
 */
void
WINMGR::PrintPageEvent()
{
	DVLINK	whereami;


	assert(rpcmgr != NULL);
	DbgFunc("WINMGR::PrintPageEvent\n");


	/*
	 * Make sure there's a Viewer out there ...
	 */
	if ( ! rpcmgr->ViewerPresent()) {
		notify->Warning(gettext("You must be viewing a document first"));
		return;
	}
	

	/*
	 * Determine which document we're currently viewing.
	 */
	whereami.SetCookie(rpcmgr->WhereAmI());

	if (!whereami.IsValid()  ||  whereami.LinkType() != DVLINK_VIEWOBJECT){
		DbgHigh("WINMGR::PrintPageEvent: where am I?\n");
		notify->Warning(gettext("Can't find current page"));
		return;
	}


	/*
	 * Print the document.
	 */
	PrintDocument(whereami.GetCookie());
}

// Event handler for "Reset" event from Property Sheet.
// Reset Property Sheet values to their defaults.
//
STATUS
WINMGR::PropsResetEvent()
{
	assert(IsInited());
	assert(properties != NULL);
	DbgFunc("WINMGR::PropsResetEvent" << endl);

	// XXX - we don't need to do anything here for the time being.

	return(STATUS_OK);
}

// Event handler for "Apply" event from Property Sheet.
// Apply new Property Sheet values.
//
STATUS
WINMGR::PropsApplyEvent()
{
	STRING	language;

	assert(IsInited());
	assert(properties != NULL);
	DbgFunc("WINMGR::PropsApplyEvent" << endl);

	language = properties->GetLanguageChoice();
	if (SetPreferredLanguage(language) != STATUS_OK)
		return(STATUS_FAILED);

	return(STATUS_OK);
}

// Set Preferred Language for this session.
//
STATUS
WINMGR::SetPreferredLanguage(STRING &language)
{
	STRING	answerbook_id;
	STRING	curr_language;

	assert(IsInited());
	assert(answerbook != NULL);
	DbgFunc("WINMGR::SetPreferredLanguage:" << language << endl);


	// If new language is same as current, don't bother.
	//
	curr_language = answerbook->GetPrimaryLanguage();
	if (language == curr_language)
		return(STATUS_OK);

	// Do a preliminary check to see if this answerbook supports
	// the language.  This is only preliminary.  The real action
	// happens in 'LoadAnswerBook()'.
	//
	if (answerbook->SetPrimaryLanguage(language) != STATUS_OK) {
		notify->Warning(gettext("Can't set language: %s"),
			~language);
		return(STATUS_FAILED);
	}

	// Reload AnswerBook to pick up new language.
	//
	answerbook_id = answerbook->GetAnswerBookId();
	if (LoadAnswerBook(answerbook_id, language)  !=  STATUS_OK) {
		answerbook->SetPrimaryLanguage(curr_language);
		return(STATUS_FAILED);
	}

	// Tell Viewer to use new language, too.
	//
	if ((rpcmgr->ViewerPresent()) != BOOL_TRUE)
		return(STATUS_OK);	// no viewer present - no problem.
	if (rpcmgr->SetPreferredLanguage(language) != STATUS_OK) {
		notify->Warning(gettext("Can't set language in Viewer: %s"),
			~language);
	}


	return(STATUS_OK);
}

Xv_opaque
WINMGR::FrameHandle()
{
	assert(winframe->XvHandle() != NULL);
	return(winframe->XvHandle());
}

Xv_opaque
WINMGR::PanelHandle()
{
	assert(winctrl->XvHandle() != NULL);
	return(winctrl->XvHandle());
}
