#ident "@(#)psviewer.cc	1.134 10 Mar 1992 Copyright 1989, 1990 Sun Microsystems, Inc."

//XXX DO NOT INCLUDE ANY OF THE FILES IN doc BELOW ANY FILES IN xview
#ifndef SVR4
#include "common.h"
#endif

#include <doc/abclient.h>

#ifndef SVR4
#include <doc/pathlist.h>
#endif

#include <doc/notify.h>
#include "psviewer.h"

#ifdef SVR4
#include <locale.h>
#endif


#define	DV_DEFAULT_MAG		"1.39"
#define	HV_DEFAULT_MAG		"1.00"
#define	DV_PANEL_HGHT		34
#define	MAG_INCREMENT		10
#define	NO_CHANGE		-1

// Functions used
extern	char   *BaseName(char *);
extern	BOOL	IsDblClick(TimeVal *clickTime);

#ifndef	xview_defaults_DEFINED
EXTERN_FUNCTION(char *defaults_get_string, (char *name, char *cclass, char *ddefault));
#endif	/* xview_defaults_DEFINED */

PSVIEWER::PSVIEWER(ViewerType	viewerTypeArg,
		   VIEWMGR     *viewMgrArg)
{
	DbgFunc("PSVIEWER::PSVIEWER: entered" << endl);

	viewMgr		= viewMgrArg;

	activeLink	= NULL;
	currDocId	= NULL_STRING;
	currPage	= 0;
	defaultHght	= 11.0;
	defaultWdth	= 8.5;
	docfinder	= NULL;
	docinfo		= NULL;
	document	= NULL;
	dvPanelHght	= DV_PANEL_HGHT;
	frame		= NULL;
	inEventLoop	= BOOL_FALSE;
	modeLineStr	= NULL_STRING;
	sentProlog	= BOOL_FALSE;
	setWinDims	= BOOL_FALSE;
	showLinks	= BOOL_TRUE;
	viewMode	= FULL_PAGE;
	viewerType	= viewerTypeArg;
	vuBox		= new BBox;

	// viewerType must be set before we call InitDefaultMagValue
	magFactor = defaultMag = InitDefaultMagValue();

	if (answerbook)
		docfinder = new DOCFINDER();
}

void
PSVIEWER::CreateWinObjs()
{
	// Local variables
	STRING	i18n_version;
	int	pixHght = nint(GetMagFactor()*DocHght(vuBox));
	int	pixWdth = nint(GetMagFactor()*DocWdth(vuBox));
	STRING	title;

	DbgLow("PSVIEWER::CreateWinObjs: creating frame" << endl);
	frame = new XVFRAME(viewerType, this);

	DbgLow("PSVIEWER::CreateWinObjs: creating notify object" << endl);
	notify = new NOTIFY(GetFrameXViewHandle());

	// Set the frame label
	title = (viewerType == HELPVIEWER) ? gettext("Help Viewer") :
					     gettext("Viewer");
	i18n_version = gettext( ab_version );
	notify->Title("%s %s",
		      NULL_PTR_CHECK((char *) title),
		      NULL_PTR_CHECK((char *) i18n_version));

	DbgLow("PSVIEWER::CreateWinObjs: creating frame panel" << endl);
	panel = new XVPANEL(GetFrameXViewHandle(), viewerType, this);

	dvPanelHght = (int) xv_get(panel->GetXViewHandle(), XV_HEIGHT);

	if (panel->MinWidth() > pixWdth) {
		pixWdth		= panel->MinWidth();
		magFactor	= nint(pixWdth/(float)DocWdth(vuBox));
		pixHght		= nint(GetMagFactor()*DocHght(vuBox));
	}

	DbgLow("PSVIEWER::CreateWinObjs: creating canvas" << endl);
	canvas = new XVCANVAS(GetFrameXViewHandle(),
			      pixWdth, pixHght, dvPanelHght, this);

	DbgLow("PSVIEWER::CreateWinObjs: setting the frame size" << endl);
	frame->SetSize(pixWdth, pixHght+dvPanelHght);
	panel->SetWidth(pixWdth);

	DbgLow("PSVIEWER::CreateWinObjs: creating goback stack" << endl);
	goback = new HIST_STACK(this);
}

BOOL
PSVIEWER::DocWinDimsChgd()
{
	// Local variables
	int		newHght;
	int		newWdth;
	BOOL		chgWinDims;
	int		currHght;
	const int	currWdth	= GetCanvasPixelWidth();

	DbgFunc("PSVIEWER::DocWinDimsChgd: entered" << endl);

	/*
	 * This is a little obscure. If the window size for this doc is
	 * different from the canvas size, change the canvas size. In this
	 * case, the window system will automatically call Repaint() (see
	 * xvcanvas.cc). On the other hand, if the window size is already at
	 * the document size, the window system will not call Repaint().
	 * Therefore, it must be called explicitly.
	 */

	if (GetViewMode() == FULL_PAGE) {

		newHght		= nint(GetMagFactor()*DocHght(vuBox));
		newWdth		= nint(GetMagFactor()*DocWdth(vuBox));
		currHght	= GetCanvasPixelHeight();

		// Does the canvas size need to be changed?
		chgWinDims = (BOOL) (currWdth != newWdth ||
				     currHght != newHght);

		if (chgWinDims)
			SetViewSize(newWdth, newHght);
	}
	else {
		// Do not change the width, but change the magFactor
		magFactor = currWdth/(float) DocWdth(vuBox);

		chgWinDims = BOOL_FALSE;
	}

	return(chgWinDims);
}

STATUS
PSVIEWER::ClearStack()
{
	DbgFunc("PSVIEWER::ClearStack: entered" << endl);
	
	// delete the stack object and re-create it
	if (goback)
		delete (goback);
	goback = new HIST_STACK (this);
	panel->DisableGoBack (BOOL_TRUE);
	
	return (STATUS_OK);
	
}
	
void
PSVIEWER::DrawLinks(register PSLINK *lnk)
{
	DbgFunc("PSVIEWER::DrawLinks: entered" << endl);

	if (lnk) {
		DbgLow("PSVIEWER::DrawLinks: drawing links" << endl);

		// Draw boxes around the links except the activeLink
		for (; lnk; lnk = lnk->Next()) {

			if (lnk == activeLink)
				continue;

			canvas->DrawBox(lnk->GetBBox(), OutLineBox);
		}
	}
}

void
PSVIEWER::EnterEventLoop()
{
	DbgFunc("PSVIEWER::EnterEventLoop: entered" << endl);

	inEventLoop = BOOL_TRUE;

	xv_main_loop(GetFrameXViewHandle());

	// XXX - We get here only after "this" has been destroyed
}

void
PSVIEWER::Exit(BOOL destroyFrame)
{
	/*
	 * There are two ways that this routine can be called. If the XVFRAME
	 * object calls this routine, then, xv_destroy_safe need not be
	 * called, otherwise it does.
	 */

	DbgFunc("PSVIEWER::Exit: entered" << endl);

	if (inEventLoop) {
		inEventLoop = BOOL_FALSE;
		if (destroyFrame) {
			DbgHigh("PSVIEWER::Exit: calling xv_destroy_safe"
				<< endl);
			xv_destroy_safe(GetFrameXViewHandle());
		}
		delete(this);
	}
}

STATUS
PSVIEWER::ExecuteSelection()
{
	/*
	 * NOTE: a PSLINK (activeLink) will cough up its link-cookie when
	 * cast to a (char *)
	 */
	GENERIC_LINK	genLink(viewMgr, *activeLink);
	STATUS		status;

	DbgFunc("PSVIEWER::ExecuteSelection: entered" << endl);

	status = genLink.ExecuteLink();
	activeLink = NULL;
	panel->EnableFollowLinkItem(BOOL_FALSE);

	if (status != STATUS_OK)
		notify->Warning(gettext("Can't execute hypertext link"));

	return(status);
}

BBox *
PSVIEWER::GetSelectedBBox(register int xloc, register int yloc)
{
	PSLINK *pslink;

	DbgFunc("PSVIEWER::GetSelectedBBox: entered" << endl);

	if (!(pslink = GetSelectedPSLink(xloc, yloc))) {
		DbgLow("PSVIEWER::GetSelectedBBox: No link under selection"
		       << endl);
	}
	else {
		return(pslink->GetBBox());
	}

	return(NULL);
}

PSLINK *
PSVIEWER::GetSelectedPSLink(register int xloc, register int yloc)
{
	const int		canHght	= nint(GetMagFactor()*DocHght(vuBox));
	register PSLINK	       *linkList;

	DbgFunc("PSVIEWER::GetSelectedPSLink: entered" << endl);

	assert(canHght);

	/*
	 * Convert the event coordinates from the XView coordinate system to
	 * the PostScript coordinate system.
	 */
	xloc = vuBox->ll_x + nint(xloc/GetMagFactor());

	yloc = vuBox->ll_y + nint((canHght - yloc)/GetMagFactor());

	DbgLow("PSVIEWER::GetSelectedPSLink: PS-Coords=("
	       << xloc << ", " << yloc << ")" << endl);

	if (!(linkList = document->GetLinkList(currPage))) {
		DbgLow("PSVIEWER::GetSelectedPSLink: no links on this page"
			<< endl);
		return(NULL);
	}

	/*
	 * Do any of the link BBoxes include this point?  If so, return the
	 * PSLINK that does.
	 */
	for (; linkList; linkList = linkList->Next()) {
		if (psBBox_includespoint(linkList->GetBBox(), xloc, yloc)) {
			DbgLow("PSVIEWER::GetSelectedPSLink: found BBox: "
			       << linkList->GetBBox()->ll_x << " "
			       << linkList->GetBBox()->ll_y << " "
			       << linkList->GetBBox()->ur_x << " "
			       << linkList->GetBBox()->ur_y << endl);
			return(linkList);
		}
	}

	DbgLow("PSVIEWER::GetSelectedPSLink: no link under selection"
	       << endl);
	return(NULL);
}

STATUS
PSVIEWER::GoBack()
{
	const STATUS	status = goback->Exec();

	DbgFunc("PSVIEWER::GoBack: entered" << endl);

	EVENTLOG("GOBACK");

	if (goback->GetStackSize() <= 0) {
		panel->DisableGoBack(BOOL_TRUE);
	}

	return(status);
}

STATUS
PSVIEWER::GotoPage(int pageNum)
{
	BOOL		repaintWin = BOOL_TRUE;

	DbgFunc("PSVIEWER::GotoPage: page=" << pageNum << endl);

	assert(document->IsValid());

	if (pageNum < 1)
		pageNum = 1;
	else if (pageNum > GetNumPages())
		pageNum = GetNumPages();

	// Reset the activeLink
	activeLink = NULL;
	panel->EnableFollowLinkItem(BOOL_FALSE);

	/*
	 * If currPage == 0, the viewer has just loaded in a document.
	 * LoadDocument has already saved the current viewer state and saving
	 * it again here is an error.
	 */
	if (currPage) {
		goback->Push(currDocId, GetDocName(), currPage);
	}

	// If there is stuff to GoBack to, highlight goback button
	if (goback->GetStackSize() == 1)
		panel->DisableGoBack(BOOL_FALSE);

	currPage = pageNum;

	// If the window size for this doc has not been set, do it
	if (!setWinDims) {

		/*
		 * If the window size changed, don't do a repaint, XView will
		 * call the repaint procedure automatically. Otherwise, call
		 * Repaint() to show the new page.
		 */
		repaintWin = (BOOL) !DocWinDimsChgd();
		setWinDims = BOOL_TRUE;
	}

	if (repaintWin)
		Repaint();

	// The frame might be closed, tell it UnIconify itself
	frame->Open();
		
	DbgFunc("PSVIEWER::GotoPage: finished" << endl);
	return (STATUS_OK);
}

STATUS
PSVIEWER::GotoNextPage()
{
	STRING	docid;
	STRING	link;
	STATUS	status = STATUS_FAILED;


	EVENTLOG("NEXT_PAGE");


	if (currPage < GetNumPages())
		return(GotoPage(currPage + 1));


	/*
	 * This is the last page in the file.
	 * Load the next file by creating and executing
	 * a "view:docid:first" link.
	 */
	if (docfinder && (docid = docfinder->GetNextFile()) != NULL_STRING) {

		link = "view:" + docid + ":first";

		GENERIC_LINK	next(viewMgr, link);

		status = next.ExecuteLink();
	}
		
	if (status != STATUS_OK)
		notify->Warning(gettext("End of book, cannot turn page"));

	return(status);
}

STATUS
PSVIEWER::GotoPrevPage()
{
	STRING	docid;
	STRING	link;
	STATUS	status = STATUS_FAILED;


	EVENTLOG("PREV_PAGE");


	if (currPage > 1)
		return(GotoPage(currPage - 1));


	/*
	 * This is the first page in the file.
	 * Load the previous file by creating and executing
	 * a "view:docid:last" link.
	 */
	if (docfinder && (docid = docfinder->GetPrevFile()) != NULL_STRING) {

		link = "view:" + docid + ":last";

		GENERIC_LINK	prev(viewMgr, link);

		status = prev.ExecuteLink();
	}
		
	if (status != STATUS_OK)
		notify->Warning(gettext("No previous page"));

	return(status);
}

STATUS
PSVIEWER::GotoNextDoc()
{
	STRING	docid;
	STRING	link;
	STATUS	status = STATUS_FAILED;


	EVENTLOG("NEXT_DOC");


	/*
	 * If there is no next file,
	 * just go to the last page of the current file.
	 */
	if (!docfinder || (docid = docfinder->GetNextFile()) == NULL_STRING) {
		if (currPage < GetNumPages())
			return(GotoLastPage());
		return(STATUS_OK);
	}


	/*
	 * This is the last page in the file.
	 * Load the next file by creating and executing
	 * a "view:docid:first" link.
	 */
	link = "view:" + docid + ":first";

	GENERIC_LINK	next(viewMgr, link);

	if (next.ExecuteLink()  !=  STATUS_OK) {
		notify->Warning(gettext("Unable to go to next document"));
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

STATUS
PSVIEWER::GotoPrevDoc()
{
	STRING	docid;
	STRING	link;


	EVENTLOG("PREV_DOC");


	/*
	 * If we're not on the first page of this document,
	 * just go there.
	 */
	if (currPage > 1)
		return(GotoFirstPage());


	/*
	 * Get the preceding file.
	 */
	if (!docfinder || (docid = docfinder->GetPrevFile()) == NULL_STRING) {
		notify->Warning(gettext("Beginning of document"));
		return(STATUS_FAILED);
	}


	/*
	 * Load the preceding file by creating and executing
	 * a "view:docid:first" link.
	 */
	link = "view:" + docid + ":first";

	GENERIC_LINK	next(viewMgr, link);

	if (next.ExecuteLink()  !=  STATUS_OK) {
		notify->Warning(gettext("Unable to go to previous document"));
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

// Hide Links
void
PSVIEWER::HideLinks()
{
	DbgFunc("PSVIEWER::HideLinks: entered" << endl);
	DrawLinks(document->GetLinkList(currPage));
	showLinks = BOOL_FALSE;
}

void
PSVIEWER::HiliteLink(register PSLINK *lnk, HiliteType hlType)
{
	DbgFunc("PSVIEWER::HiliteLink: entered" << endl);

	if (lnk) {
		DbgLow("PSVIEWER::HiliteLink: hiliting link" << endl);
		canvas->DrawBox(lnk->GetBBox(), hlType);
	}

	return;
}

float
PSVIEWER::InitDefaultMagValue()
{
	char   *str;
	float	val;

	DbgFunc("PSVIEWER::InitDefaultMagValue: entered" << endl);

	if (viewerType == HELPVIEWER) {
		str = defaults_get_string("helpviewer.defaultmag",
					  "HelpViewer.DefaultMag",
					  HV_DEFAULT_MAG);
	}
	else {
		str = defaults_get_string("docviewer.defaultmag",
					  "DocViewer.DefaultMag",
					  DV_DEFAULT_MAG);
	}

	DbgMed("PSVIEWER::InitDefaultMagValue: "
	       "defaults_get_string() returned\t= " << str << endl);

	if ((val = atof(str))  <  0.5) {
		if (viewerType == HELPVIEWER)
			val = atof(HV_DEFAULT_MAG);
		else
			val = atof(DV_DEFAULT_MAG);
	}

	DbgMed("PSVIEWER::InitDefaultMagValue: defaultMag\t= "
	       << val << endl);

	return (val);
}

void
PSVIEWER::Larger()
{
	DbgFunc("PSVIEWER::Larger: entered" << endl);

	EVENTLOG2("LARGER",
		  "Current Magnification = %7.4f, MAG_INCREMENT = %d",
		  magFactor, MAG_INCREMENT);
	Magnify(magFactor + (MAG_INCREMENT / 100.0));
	DbgFunc("PSVIEWER::Larger: finished" << endl);
}

//Prepare to view a new document "name".
STATUS
PSVIEWER::LoadDocument(STRING &docid, STRING &filename, STRING &pathlist)
{
	// local variables
	PSDOC		       *newdoc;
	char			buffer[ 20 ];

	DbgFunc("PSVIEWER::LoadDocument: entered" << endl);

	// Inform user
	if (inEventLoop)
		notify->Busy(gettext("Loading document ..."));

	EVENTLOG2("LOAD_DOCUMENT", "docid=%s filename=%s",
		  NULL_PTR_CHECK((char *) docid),
		  NULL_PTR_CHECK((char *) filename));

	// Create, open new document object
	newdoc = new PSDOC(filename, pathlist);

	if (newdoc->Open() == STATUS_FAILED) {
		delete(newdoc);
		EVENTLOG("LOAD_DOCUMENT_FAILED");
		if (inEventLoop) {
			notify->Done();
			notify->Warning(gettext("Error opening document %s"),
					NULL_PTR_CHECK((char *) filename));
		}
		return (STATUS_FAILED);
	}

	// Save the current state of the viewer and delete previous document
	if (document != NULL) {
		// Push the current document on the goback stack
		goback->Push(currDocId, GetDocName(), currPage);

		delete(document);
	}

	currPage = 0;
	document = newdoc;
	sentProlog = BOOL_FALSE;
	setWinDims = BOOL_FALSE;

	// Set the viewer vuBox for this document
	SetDocVuBox();

	// If there are no window system objects yet, create them
	if (!frame) {
		static STRING	cmdLineArg;

		CreateWinObjs();

		// Surround the initial document name by quotes and save it
		cmdLineArg = "'";
		cmdLineArg += (docid == NULL_STRING) ? filename : docid;
		cmdLineArg += "'";

		// When the user does "Save Workspace", use this
		(void) xv_set(GetFrameXViewHandle(),
			      WIN_CMD_LINE, (char *) cmdLineArg,
			      XV_NULL);
	}

	SetCurrObject(docid);

	if (inEventLoop) {
		notify->Done();
	}

	SetFrameLimits();

	canvas->ResetPSState();

	// Set the mode line
	sprintf(buffer, "%-d%%" , nint(GetMagFactor() * 100.0));
	notify->Mode(gettext("%s at %s") ,
		     NULL_PTR_CHECK((char *) MakeModeLine()),
		     NULL_PTR_CHECK(buffer));

	DbgFunc("PSVIEWER::LoadDocument: finished" << endl);
	return (STATUS_OK);
}

STATUS
PSVIEWER::Magnify(float magArg)
{
	int	canHght;
	int	canWdth;

	DbgFunc("PSVIEWER::Magnify: magVal:\t" << magArg << endl);

	magFactor = magArg;

	canWdth = nint(GetMagFactor()*DocWdth(vuBox));

	if (GetViewMode() == FULL_PAGE) {
		// In full page mode, viewHght always equals canHght
		canHght = nint(GetMagFactor()*DocHght(vuBox));
	}
	else {
		// In partial page mode, viewHght doesn't change
		canHght = GetCanvasPixelHeight();
	}

	// Set the size of the can
	SetViewSize(canWdth, canHght);

	DbgFunc("PSVIEWER::Magnify: finished" << endl);
	return(STATUS_OK);
}

STRING &
PSVIEWER::MakeModeLine()
{
	DOCUMENT       *bookObj = NULL;
	DOCUMENT       *docObj = NULL;
	STRING		bookid = NULL_STRING;
	STRING		docid = NULL_STRING;
	STRING		bookTitle = NULL_STRING;
	STRING		docTitle = NULL_STRING;

	assert(document);

	/*
	 * Try to generate the title of the current document. This will be
	 * used in the mode line of the frame.
	 */

	// Get the title of the LDA object via the docid
	if (currDocId != NULL_STRING && answerbook) {
		bookid = "<" + GetBookIdFromDocId(currDocId) + ">";

		if ((bookObj = answerbook->GetDocById(bookid)) != NULL) {
			bookTitle = bookObj->Title();
			delete(bookObj);
		}

		if ((docObj = answerbook->GetDocById(currDocId)) != NULL) {
			docTitle = docObj->Title();
			delete(docObj);
		}

		if (bookTitle != NULL_STRING) {
			modeLineStr = "\"" + bookTitle + "\"";
			return (modeLineStr);
		}
	}

	// Get the title from the PS doc because the LDA didn't have it
	if (!(docTitle = document->GetDocTitle())) {
		docTitle = "Unknown Document";
	}

	modeLineStr = "\"" + docTitle + "\"";

	return (modeLineStr);
}

STATUS
PSVIEWER::Repaint()
{
	// Local variables
	int		nbytes;
	char	       *start;
	STATUS		status = STATUS_OK;

	if (!InEventLoop())
		return(status);

	DbgFunc("PSVIEWER::Repaint: entered ... page:\t" << currPage << endl);

	assert(canvas != NULL);
	assert(document->IsValid());
	assert(currPage > 0  &&  currPage <= GetNumPages());

	EVENTLOG("BEGIN_REPAINT_WINDOW");

	// If the prolog for this document has not been sent, send it
	if (sentProlog == BOOL_FALSE) {

		if (document->GetProlog(&start, &nbytes)  !=  STATUS_OK) {
			DbgHigh("PSVIEWER::Repaint: no prolog" << endl);
		}
		else {
			DbgLow("PSVIEWER::Repaint: sending prolog" << endl);
			canvas->SendData(start, nbytes);
		}

		sentProlog = BOOL_TRUE;
	}

	if (document->GetPage(currPage, &start, &nbytes) == STATUS_OK) {
		DbgLow("PSVIEWER::Repaint: sending page:\t" << currPage
		       << endl);
		canvas->SendPage(start, nbytes);
	}
	else {
		DbgHigh("PSVIEWER::Repaint: \"" << currPage
			<< "\" no such page" << endl);
		status = STATUS_FAILED;
	}

	if (status == STATUS_OK) {
		if (showLinks)
			DrawLinks(document->GetLinkList(currPage));
		if (activeLink)
			HiliteLink(activeLink, FillBox);
	}

	EVENTLOG("END_REPAINT_WINDOW");
	return(status);
}

void
PSVIEWER::ResizeHandler(int viewWdth, int viewHght)
{
	// Local variables
	int		canHght		= viewHght - dvPanelHght;
	float		docAspectRatio;		// aspect ratio of doc
	const int	docHght		= DocHght(vuBox);
	const int	docWdth		= DocWdth(vuBox);
	float		docRatioToNewRatio;	// ratio of aspect ratios
	float		newAspectRatio;		// new aspect ratio of view

	DbgFunc("PSVIEWER::ResizeHandler: entered" << endl);

	DbgLow("PSVIEWER::ResizeHandler: view:	(" << viewWdth << ", "
	       << canHght << ")" << endl);

	notify->Busy(gettext("Resizing viewer ..."));

	EVENTLOG("BEGIN_RESIZE_WINDOW");

	DbgLow("PSVIEWER::ResizeHandler: doc dimensions:\t"
	       << "(" << docWdth << ", " << docHght << ")"<< endl);
		
	magFactor = viewWdth / (float) docWdth;

	if (GetViewMode() == FULL_PAGE) {

		newAspectRatio		= canHght / (float) viewWdth;
		docAspectRatio		= docHght / (float) docWdth;
		docRatioToNewRatio	= docAspectRatio / newAspectRatio;
		
		DbgLow("PSVIEWER::ResizeHandler: docRatioToNewRatio = "
		       << docRatioToNewRatio << endl);

		// Change the dimensions only if the docRatioToNewRatio
		// differs from one 1 by more than .001
		if (ABS(1.0 - docRatioToNewRatio) > .001) {
			DbgLow("PSVIEWER::ResizeHandler: "
			       << "resizing canvas & view to keep "
			       << "the aspect ratio" << endl);

			// If the view is too wide ...
			if (docRatioToNewRatio > 1.0) {
				// ... shrink the width
				viewWdth = nint(canHght / docAspectRatio);

				// Since viewWdth was changed, redo magFactor
				magFactor = viewWdth / (float) docWdth;
			}
			// If it is too high ...
			else if (docRatioToNewRatio < 1.0) {
				// ... shrink the height
				canHght = nint(viewWdth * docAspectRatio);
			}
		}
	}

	// Set the view-window dimensions and the canvas height
	SetViewSize(viewWdth, canHght);

 	DbgLow("PSVIEWER::ResizeHandler: new magFactor:\t\t"
	       << magFactor << endl);
	
	DbgLow("PSVIEWER::ResizeHandler: new view (width, height):\t("
	       << viewWdth << ", " << viewHght << ")" << endl);

	EVENTLOG("END_RESIZE_WINDOW");
	notify->Done();

	return;
}

void
PSVIEWER::SetDocVuBox()
{
	const BBox   *docVuBox = document->GetVuBox();

	DbgFunc("PSVIEWER::SetDocVuBox: entered" << endl);

	// If there is no valid vuBox, use the defaults ...
	if (!docVuBox) {
		DbgLow("PSVIEWER::SetDocVuBox: did not find vuBox "
		       << "using defaults" << endl);
		vuBox->ll_y = vuBox->ll_x = 0;
		vuBox->ur_x = nint(InchesToPts(defaultWdth));
		vuBox->ur_y = nint(InchesToPts(defaultHght));
	}
	else {
		// ... otherwise, copy the document vuBox
		DbgLow("PSVIEWER::SetDocVuBox: found vuBox" << endl);
#ifdef SVR4
		memcpy( (void *) vuBox,
			(const void *) docVuBox,
			(size_t) sizeof(BBox));
#else
		bcopy(docVuBox, vuBox, sizeof(BBox));
#endif
	}

	DbgLow("PSVIEWER::SetDocVuBox: vuBox\t= "
	       << vuBox->ll_x << " " << vuBox->ll_y << " "
	       << vuBox->ur_x << " " << vuBox->ur_y << endl);

	return;
}

void
PSVIEWER::SetFrameLimits()
{
	int		docHght		= DocHght(vuBox);
	int		docWdth		= DocWdth(vuBox);
	int		minHght;
	const int	minWdth		= panel->MinWidth();

	DbgFunc("PSVIEWER::SetFrameLimits: entered" << endl);

	if (GetViewMode() == FULL_PAGE) {
		minHght = nint(((float)minWdth*docHght/docWdth))+dvPanelHght;

		frame->SetAspectRatio(docWdth, docHght, docWdth, docHght);
	}
	else {
		minHght = dvPanelHght+50;
		frame->ClearAspectRatio();
	}

	// Set the new limits on the frame
	frame->SetMinSize(panel->MinWidth(), minHght);
}

STATUS
PSVIEWER::SetSelection(Event *ev)
{
	DbgFunc("PSVIEWER::SetSelection at:\t(" << event_x(ev) << ", "
		<< event_y(ev) << ")" << endl);

	// If there is an activeLink unhighlight it
	if (activeLink) {
		DbgLow("PSVIEWER::SetSelection: Found previous activelink"
		       << endl);

		// Remove the filled background behind the current activeLink
		HiliteLink(activeLink, FillBox);

		// Put the outline back, if necessary
		if (showLinks)
			HiliteLink(activeLink, OutLineBox);

		panel->EnableFollowLinkItem(BOOL_FALSE);
	}


	// If we found an activeLink is it a double click?
	if ((activeLink = GetSelectedPSLink(event_x(ev), event_y(ev)))) {
		DbgLow("PSVIEWER::SetSelection: Found an activelink!" << endl);
		if (activeLink->IsSingleClick()) {
			EVENTLOG("SNGL_CLICK_EXECUTION");
			ExecuteSelection();
		}
		else if (IsDblClick(&event_time(ev))) {
			EVENTLOG("DBL_CLICK_SELECTION");
			ExecuteSelection();
		}
		else {
			EVENTLOG("SNGL_CLICK_SELECTION");

			// Remove the dashes if necessary
			if (showLinks)
				HiliteLink(activeLink, OutLineBox);

			// Highlight activeLink
			HiliteLink(activeLink, FillBox);

			// Allow user to follow link from view menu
			panel->EnableFollowLinkItem(BOOL_TRUE);
		}
	}

	return(STATUS_OK);
}

void
PSVIEWER::SetViewMode(ViewMode modeArg)
{
	int	hght;
	int	wdth;

	DbgFunc("PSVIEWER::SetViewMode: old-mode = " << viewMode
		<< " new-mode = " << modeArg << endl);

	if (viewMode == modeArg)
		return;

	if (modeArg == FULL_PAGE) {
		wdth = GetCanvasPixelWidth();
//		hght = GetCanvasPixelHeight();
		hght = nint(GetMagFactor()*DocHght(vuBox));
		frame->SetSize(wdth, hght + dvPanelHght);
		panel->SetWidth(wdth);
		canvas->SetSize(wdth, hght);
	}

	canvas->SetViewMode(modeArg);

	viewMode = modeArg;

	SetFrameLimits();

	return;
}

void
PSVIEWER::SetViewSize(int viewWdth, int viewHght, int /* unused */)
{
	const int	maxHght = nint(GetMagFactor()*DocHght(vuBox));
	int		frameHght = 0;
	char		buffer[20];

	DbgFunc("PSVIEWER::SetViewSize: entered" << endl);

	assert(viewWdth);

	DbgMed("PSVIEWER::SetViewSize: desired"
	       << "\nviewWdth\t= " << viewWdth
	       << "\nviewHght\t= " << viewHght
	       << endl);

	if (GetViewMode() == PART_PAGE && viewHght > maxHght) {
		viewHght = maxHght;
	}

	// Check the lower-bound on the width
	if (viewWdth <= panel->MinWidth()) {
		viewWdth  = panel->MinWidth();
		magFactor = viewWdth / (float) DocWdth(vuBox);

		if (viewHght)
			viewHght  = nint(GetMagFactor()*DocHght(vuBox));
	}

	// If frameHght has not been set yet
	if (viewHght)
		frameHght = viewHght + dvPanelHght;

	// Set the size of the frame
	frame->SetSize(viewWdth, frameHght);

	// Set the size of the canvas view win and pscan
	canvas->SetSize(viewWdth, viewHght);

	// Set the control panel width
	panel->SetWidth(viewWdth);


	/*
	 * XXX --- This call to notify->Mode() is here, because the correct
	 * magnification must displayed after a resize
	 */

	sprintf(buffer, "%-d%%", nint(GetMagFactor() * 100.0));
	notify->Mode(gettext("%s at %s"),
		     NULL_PTR_CHECK((char *) modeLineStr),
		     NULL_PTR_CHECK(buffer));

	return;
}

// Show Links
void
PSVIEWER::ShowLinks()
{
	DbgFunc("PSVIEWER::ShowLinks: entered" << endl);
	showLinks = BOOL_TRUE;

	DrawLinks(document->GetLinkList(currPage));
}

void
PSVIEWER::ShowPageInfo()
{
	STRING		whereami;
	int		page_in_doc;


	DbgFunc("VIEWMGR::ShowPageInfo: entered\n");


	if (docinfo == NULL) {
		if (answerbook) {
			docinfo = new DOCINFO(GetFrameXViewHandle());
		}
		else {
			notify->Warning(gettext("Can't display page info"));
			return;
		}
	}

	if ((whereami = GetDocOnPage(currPage, &page_in_doc))  ==  NULL_STRING) {
		notify->Warning(gettext("Can't find page info"));
		return;
	}

	DbgMed("VIEWMGR::ShowPageInfo:"
			<< " currpage="	<< currPage
			<< " whereami="	<< whereami
			<< " page="	<< page_in_doc
			<< endl);

	if (docinfo->Show(whereami, page_in_doc)  !=  STATUS_OK)
		notify->Warning(gettext("Can't display page info"));
}

void
PSVIEWER::Smaller()
{
	DbgFunc("PSVIEWER::Smaller: entered" << endl);

	EVENTLOG2("SMALLER",
		  "Current Magnification = %7.4f, MAG_INCREMENT = %d",
		  magFactor, MAG_INCREMENT);

	Magnify(magFactor - (MAG_INCREMENT / 100.0));

	DbgFunc("PSVIEWER::Smaller: finished" << endl);
}

void
PSVIEWER::StdSize()
{
	DbgFunc("PSVIEWER::StdSize: entered" << endl);

	EVENTLOG("RESET_TO_STD_SIZE");
	Magnify(defaultMag);
}

PSVIEWER::~PSVIEWER()
{
	DbgFunc("PSVIEWER::~PSVIEWER: entered" << endl);

	// XXX - Order of deletion is significant
	if (vuBox)
		delete(vuBox);
	if (document)
		delete(document);
	if (canvas)
		delete(canvas);
	if (panel)
		delete(panel);
	if (docfinder)
		delete(docfinder);
	if (docinfo)
		delete(docinfo);

#ifdef	undef
	// XXX - must be the last object deleted
	if (frame)
		delete(frame);
#endif	/* undef */
}
