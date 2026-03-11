#ifndef	_TOCMGR_H
#define	_TOCMGR_H

#ident "@(#)tocmgr.h	1.11 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include "modemgr.h"
#include "tochier.h"

/*
 * Forward class declarations.
 */
class	TOCHIER;
class	TOCLIST;
class	DOCUMENT;


/*
 * TOCMGR manages all aspects of table of contents navigation.
 */
class	TOCMGR : public MODEMGR {

    private:

	TOCHIER		*hlist;		// hierarchy list
	TOCLIST		*clist;		// contents list

	DOCUMENT	*root;

	STATUS		Expand(DOCUMENT *);
	STATUS		Collapse(DOCUMENT *);

	int		LastLevel()	{ return(hlist->NumLevels() - 1); }

	BOOL		is_inited;	// has Init() been called successfully?

	// Event handlers for single- and double-clicks in Ancestor and
	// Contents lists.
	// These methods are declared "static" because they are used
	// as callbacks in an environment where their class is not known.  
	//
	static void	ContentsListEvent(WINLIST_EVENT event_type,
					  WINLIST *contents,
					  caddr_t client_data);
	static void	AncestorListEvent(TOCHIER_EVENT event_type,
					  TOCHIER *ancestor,
					  caddr_t client_data);

    public:

	TOCMGR();
	~TOCMGR();

	/*
	 * Set up toc manager.
	 * Create UI widgets.
	 * Initialize table of contents.
	 */
	STATUS	Init(STRING &);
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
	 * Select event handler: view children of current Ancestor List
	 * selection in Contents list.
	 */
	void	SelectEvent();

	/*
	 * View event handler: view children of current Contents List
	 * selection in contents window, replacing whatever is already there.
	 */
	void	ViewEvent();
};

#endif	_TOCMGR_H
