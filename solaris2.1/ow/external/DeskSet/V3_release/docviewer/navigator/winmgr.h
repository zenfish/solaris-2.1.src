#ifndef	_WINMGR_H
#define	_WINMGR_H

#ident "@(#)winmgr.h	1.83 91/11/01 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "winctrl.h"
#include "propsheet.h"
#include "modemgr.h"
#include "xview.h"
#include <time.h>
#include <locale.h>

class	BOOKMARKMGR;
class	PRINTWIN;
class	SEARCHMGR;
class	TOCMGR;
class	WINFRAME;


/*
 *
 */
class	WINMGR {

    private:

	MODEMGR		*curr_mode_mgr;
	NAVMODE		curr_mode;

	/*
	 * Table of Contents manager.
	 * This object manages all aspects of toc's,
	 * including the toc UI and interfacing to the LDA.
	 */
	TOCMGR		*toc_mgr;

	/*
	 * Search manager.
	 * This object manages all aspects of searching,
	 * including the search UI and interfacing to the search engine.
	 */
	SEARCHMGR	*search_mgr;

	/*
	 * Bookmark manager.
	 * This object manages all aspects of bookmarking,
	 * including bookmark creation, editing, and following.
	 */
	BOOKMARKMGR	*bookmark_mgr;

	/*
	 * Printing popup window.
	 */
	PRINTWIN	*printwin;

	/*
	 * Property sheet.
	 */
	PROPSHEET	*properties;

#ifdef	MC
	/*
	 * name of this collection's bookmark file
	 */
	STRING 		bookmark_file;

	/*
	 * list of collections
	 */
	COLLECTIONS	*collections;
#endif	MC
	

	WINFRAME	*winframe;
	WINCTRL		*winctrl;

	BOOL		is_inited;	// has Init() been called successfully?

	// Access various Navigator components.
	// Because these components tend to be transient (they get
	// created and deleted on the fly), all access to them within
	// WINMGR should be through these routines.
	//
	PROPSHEET	*GetPropSheet();
	TOCMGR		*GetTocMgr();
	SEARCHMGR	*GetSearchMgr();
	BOOKMARKMGR	*GetBookmarkMgr();

	// Event handlers for Window Control events (button picks,
	// mode selects, etc.) and Property Sheet events.
	// These methods are declared "static" because they are used
	// as callbacks in an environment where their class is not known.  
	//
	static void	WinControlEvent(WC_EVENT event_type,
					WINCTRL *winctrl,
					caddr_t client_data);
	static void	PropSheetEvent(PROPS_EVENT event_type,
					PROPSHEET *props,
					caddr_t client_data);
	static void	ModeMgrEvent(MODEMGR_EVENT event_type,
					MODEMGR *modemgr,
					caddr_t client_data);

	void		PrintPageEvent();
	void		StartViewerEvent(STATUS);

	void		ViewDocument(STRING &docid);
	void		PrintDocument(STRING &docid);


    public:
	
	// WINMGR constuctor, destructor.
	//
	WINMGR();
	~WINMGR();

	// Initialize WINMGR: create windows, buttons, etc.,
	// load specified AnswerBook.
	// 
	STATUS		Init(STRING &answerbook_id, STRING &language);
	BOOL		IsInited()		{ return(is_inited); }

	// Enter the XView notifier loop.
	//
	void		MainLoop();

	// Load a new AnswerBook into the Navigator.
	//
	STATUS		LoadAnswerBook(STRING &answerbook_id, STRING &lang);
	
	// Set the current Navigation Mode (search, toc browse, bookmark).
	//
	STATUS		SetNavMode(NAVMODE mode);
	NAVMODE		GetNavMode()	{ return(curr_mode); }

	// Set Preferred Language for this session.
	// A Collection may provide translations of some or all of its
	// books into one or more languages.
	// If a collection contains a book, TOC, and/or search index
	// translated into the Preferred Language, this translation is used.
	// Otherwise, English is used.
	//
	// NOTE: This facility is separate and independent from
	//	the standard internationalization/localization facilities for
	//	specifying the language for error messages, widget labels, etc.
	//	Changing one does not affect the other.
	//
	STATUS		SetPreferredLanguage(STRING &language);

	// Event handlers for property sheet 'apply' and 'reset' events.
	//
	STATUS		PropsResetEvent();
	STATUS		PropsApplyEvent();

	// Return XView handles to Navigator window frame, main button panel.
	//
	Xv_opaque	FrameHandle();
	Xv_opaque	PanelHandle();
};

#endif	_WINMGR_H
