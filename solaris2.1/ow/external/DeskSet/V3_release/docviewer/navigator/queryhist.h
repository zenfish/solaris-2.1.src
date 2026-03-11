#ifndef	_QUERYHIST_H
#define	_QUERYHIST_H

#ident "@(#)queryhist.h	1.15 91/09/10 Copyright 1990 Sun Microsystems, Inc."

/*
 * This module defines the interface for the Query History class QUERYHIST.
 */

#include "common.h"
#include "xview.h"

/*
 * Definitions for forward class references.
 */
class	INPUTWIN;


class	QUERYHIST {

    private:

	INPUTWIN	*histwin;
	Frame		frame;		// command frame for history popup

	int		nqueries;	// number of queries in history list

	BOOL		is_inited;	// has Init() been called successfully?


    public:

	QUERYHIST();
	~QUERYHIST();

	/*
	 * Set up query history popup.
	 * Create UI widgets.
	 */
	STATUS	Init(Xv_opaque parent);
	BOOL	IsInited()			{ return(is_inited); }

	/*
	 * Display query history popup.
	 */
	void	Show();

	/*
	 * Add text of a query to the query history window.
	 */
	void	AddQuery(STRING &query);
};

#endif	_QUERYHIST_H

