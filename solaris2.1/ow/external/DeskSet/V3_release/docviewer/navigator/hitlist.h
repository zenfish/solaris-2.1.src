#ifndef	_HITLIST_H
#define	_HITLIST_H

#ident "@(#)hitlist.h	1.41 91/02/19 Copyright 1990 Sun Microsystems, Inc."

// This module defines the interface for the user interface search result 
// presentation class called HITLIST. The HITLIST class is derived form the
// generic navigator window list class (WINLIST) . The only member functions 
// defined are for HITLIST specific UI behavior.

#include "common.h"
#include "winlist.h"
#include "query.h"

class	HITLIST : public WINLIST {

    private:

	BOOL		is_inited;


    public:

	/*
	 * HITLIST constructor/destructor and initialization routines.
	 * Note that 'Init()' must be called after a HITLIST object
	 * is instantiated but before it is used.
	 */
	HITLIST(); 
	~HITLIST();
	STATUS		Init(Xv_opaque panel, int x, int y);
	BOOL		IsInited()		{ return(is_inited); }

	/*
	 * Display the search results
	 * attached to a particular query.
	 */
	STATUS		Display(QUERY *);

	/*
	 * Get the document id of the specified entry.
	 */
	STRING		&GetEntryId(int);
};

#endif	_HITLIST_H
