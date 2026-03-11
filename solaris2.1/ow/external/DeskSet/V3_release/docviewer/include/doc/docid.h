#ifndef	_DOCID_H
#define	_DOCID_H

#ident "@(#)docid.h	1.8 90/12/03 Copyright 1990 Sun Microsystems, Inc."


#include <doc/common.h>


/*
 * Routines for manipulating document id's.
 *
 * A Document id is just a STRING that, by convention, has two parts:
 *	- a book id
 *	- and a unique key (unique to the particular book)
 */


/*
 * Get the book id (key) part of the doc id.
 *
 * Returns reference to static string, which is overwritten
 * on subsequent calls.
 * Returns null string if there's no book id (key) part.
 */
STRING		&GetBookIdFromDocId(STRING &docid);
STRING		&GetKeyFromDocId(STRING &docid);


/*
 * Make doc id from book id + key.
 *
 * Returns reference to static string, which is overwritten
 * on subsequent calls.
 */
STRING		&MakeDocId(STRING &bookid, STRING &key);

/*
 * Is this a valid doc id?
 */
BOOL		IsValidDocId(STRING &docid);


/*
 * Is this a root doc id?
 */
BOOL		IsRootDocId(STRING &docid);

#endif	_DOCID_H
