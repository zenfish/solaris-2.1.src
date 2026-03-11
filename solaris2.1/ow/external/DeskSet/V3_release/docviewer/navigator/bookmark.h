#ifndef	_BOOKMARK_H
#define	_BOOKMARK_H

#ident "@(#)bookmark.h	1.10 91/04/25 Copyright 1990 Sun Microsystems, Inc."

/*
 * This module defines the interface for the Bookmark class BOOKMARK.
 */

#include "common.h"

#define	BM_MAXLINE	512		// longest allowed bookmark line
#define	BM_MAXCOMMENT	(8*1024)	// longest allowed bookmark comment


class	BOOKMARK {

private:

	STRING	cookie;		// link cookie for viewing document
	STRING	doctitle;	// document's title
	STRING	title;		// bookmark title (can differ from doc title)
	STRING	annotation;	// bookmark annotation
	int	book_version;	//XXX


public:

	BOOKMARK(STRING &cook)			{ cookie = cook; }
	~BOOKMARK()				{ }

	/*
	 * Get/Set values of various bookmark fields.
	 */
	STRING		&Cookie()		{ return(cookie); }
	STRING		&DocTitle()		{ return(doctitle); }
	STRING		&Title()		{ return(title); }
	STRING		&Annotation()		{ return(annotation); }

	void		SetAnnotation(STRING &);
	void		SetTitle(STRING &);
	void		SetDocTitle(STRING &);

	/*
	 * Load bookmark from istream.
	 */
	friend BOOKMARK	*LoadBookMark(istream &ins, STRING &delim);

	/*
	 * Print contents of bookmark to ostream.
	 */
	friend ostream	&operator << (ostream &, BOOKMARK *);
};

#endif	_BOOKMARK_H
