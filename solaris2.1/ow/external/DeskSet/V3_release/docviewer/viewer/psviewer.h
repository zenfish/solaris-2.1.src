#ifndef	_PSVIEWER_H_
#define	_PSVIEWER_H_

#ident "@(#)psviewer.h	1.52 18 Sep 1991 Copyright 1989, 1990 Sun Microsystems, Inc."

//XXX DO NOT INCLUDE ANY OF THE FILES IN doc BELOW ANY FILES IN xview
#include <doc/psdoc.h>

#ifndef SVR4
#include <doc/ps_link.h>
#endif

#include <math.h>

#ifndef SVR4
#include <signal.h>
#include <strings.h>
#include <xview/xview.h>
#include <X11/Xlib.h>
#endif

#include "viewmgr.h"
#include "gen_link.h"
#include "hist_stack.h"
#include "docinfo.h"
#include "docfinder.h"

#ifndef SVR4
#include "viewer.h"
#endif

#include "xvframe.h"
#include "xvcanvas.h"
#include "xvpanel.h"

#ifndef SVR4
#include "rpc_mgr.h"
#endif

// External variables
extern	ABCLIENT	*answerbook;

// Forward class declarations.
class	DOCFINDER;
class	DOCINFO;
class	GENERIC_LINK;
class	HIST_STACK;
class	PSDOC;
class	PSLINK_LIST;
class	RPC_MGR;
class	VIEWER;
class	VIEWMGR;
class	XVCANVAS;
class	XVFRAME;
class	XVPANEL;

class	PSVIEWER : public VIEWER {

    private:

	PSLINK	       *activeLink;	// currently active link
	XVCANVAS       *canvas;		// PScanvas handle
	int		currPage;	// current page
	STRING		currDocId;	// current object
	float		defaultHght;	// canvas height (in inches)
	float		defaultWdth;	// canvas width (in inches)
	float		defaultMag;	// default mag value
	DOCFINDER      *docfinder;	// translate page # to document object
	DOCINFO	       *docinfo;	// Page Info object
	PSDOC	       *document;	// PS document handle
	int		dvPanelHght;	// Height of control panel
	XVFRAME	       *frame;		// The frame
	HIST_STACK     *goback;		// LIFO stack for goback info
	BOOL		inEventLoop;	// Has the event loop started yet?
	float		magFactor;	// Magnification factor (percentage)
	STRING		modeLineStr;
	XVPANEL	       *panel;		// Control panel
	BOOL		sentProlog;	// has prolog been sent?
	BOOL		setWinDims;	// has win's dims been set?
	BOOL		showLinks;	// show or hide links?
	ViewerType	viewerType;	// Is this a helpviewer?
	VIEWMGR	       *viewMgr;	// viewer's parent
	ViewMode	viewMode;	// Which mode is the viewer in
	BBox	       *vuBox;


	// Private Functions


	// Canvas related methods
	int	GetCanvasPixelHeight()
	{
		return((int) xv_get(canvas->GetXvHandle(), XV_HEIGHT));
	}
	int	GetCanvasPixelWidth()
	{
		return((int) xv_get(canvas->GetXvHandle(), XV_WIDTH));
	}
	void	SetViewSize(int, int, int = 0);

	void	SetFrameLimits();

	// Link related methods
	void		DrawLinks(PSLINK *);
	BBox	       *GetSelectedBBox(int, int);
	PSLINK	       *GetSelectedPSLink(int, int);
	void		HiliteLink(PSLINK *, HiliteType);


	// Frame related methods
	Frame	GetFrameXViewHandle()
	{
		return(frame->GetXvHandle());
	}


	// Window sizing related methods
	BOOL	DocWinDimsChgd();


	// Viewer related methods
	void	CreateWinObjs();


	// Set this document's magValue
	float	InitDefaultMagValue();

	// Set this document's vuBox
	void	SetDocVuBox();

	// Generate the mode line for this document
	STRING &MakeModeLine();

    public:
	
	PSVIEWER(ViewerType, VIEWMGR *);
       ~PSVIEWER();

	void	UnIconify()
	{
		frame->Open();
	}

	// Indicate how well this viewer can handle this document type
	GROK		GrokDocType(char *docname)
	{
		return((docname) ? 0xffffffff : 0);
	}

	// Load a new document.
	STATUS		LoadDocument(STRING &, STRING &, STRING &);

	// Return current document name
	STRING	       &GetDocName()	{ return(document->Name()); }

	// Document positioning.
	int		GetCurrPage()	{ return(currPage); }
	int		GetNumPages()	{ return(document->NumPages());	}

	STATUS		GotoPage(int);
	STATUS		GotoNextPage();
	STATUS		GotoPrevPage();
	STATUS		GotoNextDoc();
	STATUS		GotoPrevDoc();
	STATUS		GotoFirstPage()
	{
		EVENTLOG("FIRST_PAGE");
		return(GotoPage(1));
	}
	STATUS		GotoLastPage()
	{
		EVENTLOG("LAST_PAGE");
		return(GotoPage(document->NumPages()));
	}

	// Set current LDA object (document).
	void		SetCurrObject(STRING &docid)
	{
		currDocId = docid;

		if (docfinder)
			docfinder->SeedDoc(docid);
	}
	STRING		&GetDocOnPage(int page, int *page_in_doc)
	{
		if (docfinder)
			return(docfinder->GetDocOnPage(page, page_in_doc));
		else
			return(NULL_STRING);
	}

	// Return the VuBox of this doc
	BBox	       *GetVuBox()		{ return(vuBox); }

	// Describe document we are currently viewing
	void		ShowPageInfo();

	// Page size methods
	float		GetMagFactor()		{ return(magFactor); }
	void		Larger();
	STATUS		Magnify(float);
	void		Smaller();
	void		StdSize();

	// Handle repaint requests
	STATUS		Repaint();

	// GoBack stack related methods
	STATUS		GoBack();

	// Handle selection events.
	STATUS		ClearSelection()
	{
		DbgFunc("PSVIEWER::ClearSelection: entered" << endl);
		activeLink = (PSLINK *) 0;
		return(STATUS_OK);
	}

	STATUS		ExecuteSelection();
	STATUS		ExtendSelection(int, int) { return(STATUS_FAILED); }
	STATUS		SetSelection(Event *ev);

	// Showing and hiding links
	void		HideLinks();
	void		ShowLinks();


	// Panel related methods
	void		SetPanelWidth(int w)	{ panel->SetWidth(w); }

	// Resize Handler
	void		ResizeHandler(int wdth, int hght);

	// Viewing Mode related methods
	ViewMode	GetViewMode()		{ return(viewMode); }
	void		SetViewMode(ViewMode);

	// Enter and exit window system event loop
	void	EnterEventLoop();
	void	Exit(BOOL destroyFrame = BOOL_TRUE);
	BOOL	InEventLoop()		{ return(inEventLoop); }

	// clear stack method
	STATUS	ClearStack();
	
};

#endif	/* _PSVIEWER_H_ */
