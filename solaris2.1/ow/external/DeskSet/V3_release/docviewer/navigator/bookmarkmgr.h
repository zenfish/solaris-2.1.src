#ifndef	_BOOKMARKMGR_H
#define	_BOOKMARKMGR_H

#ident "@(#)bookmarkmgr.h	1.13 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "modemgr.h"
#include "bookmarkedit.h"
#include "xview.h"

// Forward class references.
//
class	BOOKMARKLIST;
class	INPUTWIN;


/*
 *
 */
class	BOOKMARKMGR : public MODEMGR {

    private:

	BOOKMARKLIST	*bmlist;

	/*
	 * Bookmark window.
	 * UI component for creating bookmarks,
	 * and viewing and editing bookmark annotations.
	 */
	INPUTWIN	*bmwin;

	/*
	 * Bookmark file.
	 */
	STRING		bmfile;

	BOOKMARKEDIT	*bmedit;
	BOOKMARKEDIT	*bmnew;

	/*
	 * Keep track of whether user is currently creating or editing
	 * a bookmark.
	 */
	BOOKMARK	*new_bookmark;		// bookmark being created
	BOOL		create_in_progress;
	BOOKMARK	*edit_bookmark;		// bookmark being edited
	BOOL		edit_in_progress;

	/*
	 * Bookmark buttons: edit and delete.
	 */
	Panel_item	edit_button;
	Panel_item	delete_button;
	Panel_item	winlabel;

	/*
	 * Modify UI as necessary to reflect whether bookmark list
	 * is empty or non-empty.
	 */
	void		NoBookmarks();
	void		SomeBookmarks();


	BOOL		is_inited;	// has Init() been called successfully?

#ifdef	MC
	// bookmark dir setup
	STATUS	SetUpBookmarkDir ();
#endif	MC

	// Event handlers for Bookmark Editing window, Bookmark List events.
	// These methods are declared "static" because they are used
	// as callbacks in an environment where their class is not known.  
	//
	static void	BookmarkEditEvent(BMEDIT_EVENT event_type,
					  BOOKMARKEDIT *bmedit,
					  caddr_t client_data);
	static void	BookmarkListEvent(WINLIST_EVENT event_type,
					  WINLIST *winlist,
					  caddr_t client_data);
	
    public:
	
	BOOKMARKMGR();
	~BOOKMARKMGR();

#ifdef	MC
	STATUS	Init(STRING bookmark_file);
#else	MC
	STATUS	Init();
#endif	MC
	
	BOOL	IsInited()			{ return(is_inited); }

	/*
	 * Make the toc panel and widgets (in)visible.
	 */
	void	Show(BOOL=BOOL_TRUE);

	/*
	 * Get the document id of the current selection.
	 * Returns docid, or NULL if no current selection.
	 */
	STRING	&GetSelection();

	/*
	 * Bookmark event handlers.
	 */
	void	NewEvent();	// initiate bookmark creation
	void	EditEvent();	// edit currently selected bookmark
	void	SaveEvent(BOOKMARK *);		// save edited bookmark
	void	CancelEvent(BOOKMARK *);	// cancel editing session
	void	DeleteEvent();	// delete currently selected bookmark
	void	SelectEvent();	// display comment for current selection
	void	ResizeEvent();	// adjust panel widget sizes/positions
};

#endif	_BOOKMARKMGR_H
