#ifndef	_SEARCHMGR_H
#define	_SEARCHMGR_H

#ident "@(#)searchmgr.h	1.10 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "modemgr.h"
#include "hitlist.h"
#include "searchctrl.h"
#include "queryprops.h"


// Forward class declarations.
//
class	QUERY;
class	QUERYHIST;
class	INPUTWIN;
class	SEARCHER;


// SEARCHMGR manages all aspects of searching, including
// UI and the search engine interface.
//
class	SEARCHMGR : public MODEMGR {

    private:

	/*
	 * List of collections we want to search.
	 */
	STRING		collection_list;

	/*
	 * The query window and property sheet are managed by
	 * the following two user interface components.
	 * Alternate applications can be built by replacing
	 * these two classes.
	 */
	INPUTWIN	*querywin;
	QUERYPROPS	*queryprops;
	QUERYHIST	*queryhist;

	/*
	 * Search result (hit list) manager.
	 */
	HITLIST		*hitlist;

	/*
	 * Search button panel.
	 */
	SEARCHCTRL	*buttons;

	/*
	 * The following two components provide a semantic interface
	 * to the search and retrieval engine.
	 * Searcher manages the engine interface and the
	 * current active set of search operations.
	 * Query manages the translation of user inputs
	 * and search parameters and maintains the storage
	 * for search results.
	 * The actual display and manipulation of the search results
	 * is handled by the the hitlist window, described above.
	 */
	SEARCHER	*searcher;	// search engine object
	QUERY		*curr_query;

	BOOL		is_inited;	// has Init() been called successfully?

	// Event handlers for hit list events (single, double clicks),
	// Search Control Panel events (Full Search button,
	// Props button, etc.),
	// and Query Property Sheet events (Apply).
	// These methods are declared "static" because they are used
	// as callbacks in an environment where their class is not known.  
	//
	static void	HitListEvent(WINLIST_EVENT event_type,
					WINLIST *winlist,
					caddr_t client_data);

	static void	SearchCtrlEvent(SEARCH_EVENT event,
					SEARCHCTRL *searchctrl,
					caddr_t client_data);
	static void	QueryPropsEvent(QUERYPROPS_EVENT event,
					QUERYPROPS *queryprops,
					caddr_t client_data);

    public:

	SEARCHMGR();
	~SEARCHMGR();

	/*
	 * Set up search manager.
	 * Create UI widgets.
	 * Initialize search engine.
	 * 'book_id' is the LDA book whose collection(s) we're searching.
	 */
	STATUS	Init(STRING &clist);
	BOOL	IsInited()			{ return(is_inited); }

	/*
	 * Make the toc panel and widgets (in)visible.
	 */
	void	Show(BOOL=BOOL_TRUE);

	/*
	 * Handle a resize event.
	 * Adjust widget size/layout if necessary.
	 */
	void	ResizeEvent();

	/*
	 * Get the document id of the current selection.
	 * Returns docid, or NULL if no current selection.
	 */
	STRING	&GetSelection();

	/*
	 * Search event handlers.
	 */
	void	SearchEvent();
	void	ReturnEvent();
	void	ApplyPropsEvent();
};

#endif	_SEARCHMGR_H
