#ifndef	_TOCLIST_H
#define	_TOCLIST_H

#ident "@(#)toclist.h	1.4 91/02/19 Copyright 1990 Sun Microsystems, Inc."

#include "winlist.h"

/*
 * Forward class references.
 */
class	DOCUMENT;


class	TOCLIST : public WINLIST {

    private:

	/*
	 * Parent of documents displayed in this list.
	 */
	DOCUMENT	*parent;

	BOOL		is_inited;


    public:

	/*
	 * TOCLIST constructor/destructor and initialization routines.
	 * Note that 'Init()' must be called after a TOCLIST object
	 * is instantiated but before it is used.
	 */
	TOCLIST(); 
	~TOCLIST();
	STATUS		Init(Xv_opaque panel, int x, int y);
	BOOL		IsInited()		{ return(is_inited); }


	/*
	 * Display the contents of a particular TOC entry (document).
	 */
	STATUS		Display(DOCUMENT *doc, int indent);

	/*
	 * Clear contents of list.
	 */
	void		Clear();

	/*
	 * Get the document id of specified entry.
	 */
	STRING		&GetEntryId(int);
};

#endif	_TOCLIST_H
