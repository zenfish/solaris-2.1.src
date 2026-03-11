#ifndef	_VIEWER_H_
#define	_VIEWER_H_

#ident "@(#)viewer.h	1.22 10 May 1991 Copyright 1989 Sun Microsystems, Inc."

#include <xview/xview.h>


class	VIEWER {

    public:
	
	virtual void	EnterEventLoop()	{ }
	virtual void	Exit(BOOL)		{ }

	virtual	int	GetCurrPage()		{ return(-1); }
	virtual	STRING &GetDocName()		{ return(NULL_STRING); }
	virtual float	GetMagFactor()		{ return(0.0); }
	virtual	int	GetNumPages()		{ return(-1); }

	// Return the DisplayBox for this doc
	virtual BBox   *GetVuBox()		{ return(NULL); }

	virtual	ViewMode GetViewMode()		{ return((ViewMode) -1); }
	virtual	void	SetViewMode(ViewMode)	{ }
	virtual STATUS	GoBack()		{ return(STATUS_FAILED); }

	// Document positioning
	virtual STATUS	GotoFirstPage()		{ return(STATUS_FAILED); }
	virtual STATUS	GotoLastPage()		{ return(STATUS_FAILED); }
	virtual STATUS	GotoNextPage()		{ return(STATUS_FAILED); }
	virtual	STATUS	GotoPage(int)		{ return(STATUS_FAILED); }
	virtual STATUS	GotoPrevPage()		{ return(STATUS_FAILED); }
	virtual STATUS	GotoNextDoc()		{ return(STATUS_FAILED); }
	virtual STATUS	GotoPrevDoc()		{ return(STATUS_FAILED); }

	// Indicate whether we can handle this document type
	virtual	GROK	GrokDocType(char *)	{ return(0); }

	virtual void	HideLinks()		{ }

	virtual BOOL	InEventLoop()		{ return(BOOL_FALSE); }

	// Load a new document
	virtual	STATUS	LoadDocument(STRING &, STRING &, STRING &)
	{
		return(STATUS_FAILED);
	}

	// clear stack proc
	virtual STATUS	ClearStack()		{ return(STATUS_FAILED); }
	
	// Repaint proc
	virtual STATUS	Repaint()		{ return(STATUS_FAILED); }

	// Resize Handler
	virtual void	ResizeHandler(int, int)	{ }

	// Set current LDA object (document)
	virtual void	SetCurrObject(STRING &)	{ }
	virtual STRING	&GetDocOnPage(int,int*)	{ return(NULL_STRING); }

	virtual	STATUS	SetSelection(Event *)	{ return(STATUS_FAILED); }

	// Display links
	virtual void	ShowLinks()		{ }

	// Describe document we are currently viewing
	virtual void	ShowPageInfo()		{ }


	// GoBack stack related methods (needed by GENERIC_LINK)


	// Document printing
	virtual STATUS	PrintCurrPage(BOOL, char *)
	{
		return(STATUS_FAILED);
	}

	virtual STATUS	PrintDocument(BOOL, char *)
	{
		return(STATUS_FAILED);
	}

	virtual	STATUS	PrintPages(BOOL, char *, int, int)
	{
		return(STATUS_FAILED);
	}

	// UnIconify this viewer
	virtual void	UnIconify()		{ }
};

#endif	/* _VIEWER_H_ */
