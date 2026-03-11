#ifndef	_LIST_H
#define	_LIST_H

#ident "@(#)list.h	1.19 90/08/17 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>


/*
 * class LIST defines a doubly-linked list.
 */
class	LIST {

    protected:

	/*
	 * Pointer to preceding, next elements in list.
	 */
	LIST	*prev, *next;

    public:

	/*
	 * Default LIST constructor:
	 * create a standalone LIST item.
	 */
	LIST()		{ prev = next = NULL; }

	/*
	 * LIST destructor: remove this item from list.
	 */
	~LIST()		{ Remove(); }

	/*
	 * Access list elements: next, prev.
	 */
	LIST		*Next()		{ return(next); }
	LIST		*Prev()		{ return(prev); }

	/*
	 * Insert item into list before, after this.
	 */
	void InsertBefore(LIST *);
	void InsertAfter(LIST *);

	/*
	 * Insert item into front, end of list.
	 */
	void InsertAtEnd(LIST *);
	void InsertInFront(LIST *);

	/*
	 * Remove (unlink) this item from list.
	 */
	void Remove();
};

#endif	_LIST_H
