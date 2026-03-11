#ifndef	_BOOKMARKLIST_H
#define	_BOOKMARKLIST_H

#ident "@(#)bookmarklist.h	1.17 91/02/19 Copyright 1990 Sun Microsystems, Inc."

/*
 * This module defines the interface for the Bookmark List class BOOKMARKLIST.
 */

#include "common.h"
#include "winlist.h"

/*
 * Forward class declarations.
 */
class	BOOKMARK;


class	BOOKMARKLIST : public WINLIST {

    private:

	STRING		bookmark_file;

	BOOL		is_inited;	// has Init() been called successfully?


    public:

	/*
	 * BOOKMARKLIST constructor/destructor and initialization routines.
	 * Note that 'Init()' must be called after a BOOKMARKLIST object
	 * is instantiated but before it is used.
	 */
	BOOKMARKLIST();
	~BOOKMARKLIST();
	STATUS		Init(Xv_opaque panel, int x, int y);
	BOOL		IsInited()		{ return(is_inited); }

	STATUS		Load(STRING &bmfile);
//XXX	STATUS		Save(STRING &bmfile=NULLSTRING);
	STATUS		Save(STRING &bmfile);

	void		Add(BOOKMARK *);
	void		Clear();


	STRING		&GetEntryId(int);
	void		UpdateEntry(int);
	void		DeleteEntry(int);
};

#endif	_BOOKMARKLIST_H
