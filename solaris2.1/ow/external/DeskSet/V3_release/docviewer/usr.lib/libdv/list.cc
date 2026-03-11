#ident "@(#)list.cc	1.17 90/08/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/list.h>


/*
 * This module contains the methods for class LIST,
 * a circular, doubly-linked list.
 */

/*
 * class LIST implements a circular, doubly-linked list.
 */


/*
 * Insert new node after me in list.
 */
void
LIST::InsertAfter(LIST *newnode)
{
	newnode->next = this->next;
	newnode->prev = this;
	if (newnode->next)
		newnode->next->prev = newnode;
	this->next = newnode;
}

/*
 * Insert new node before me in list.
 */
void
LIST::InsertBefore(LIST *newnode)
{
	newnode->prev = this->prev;
	newnode->next = this;
	if (newnode->prev)
		newnode->prev->next = newnode;
	this->prev = newnode;
}

/*
 * Insert new node at end of list.
 */
void
LIST::InsertAtEnd(LIST *newnode)
{
	LIST	*node;

	/*
	 * Find end of list.
	 */
	for (node = this; node->next; node = node->next)
		;

	node->InsertAfter(newnode);
}

/*
 * Insert new node at front of list.
 */
void
LIST::InsertInFront(LIST *newnode)
{
	LIST	*node;

	/*
	 * Find front of list.
	 */
	for (node = this; node->prev; node = node->prev)
		;

	node->InsertBefore(newnode);
}

/*
 * Remove me from list.
 */
void
LIST::Remove()
{
	if (this->prev && this->next) {
		this->prev->next = this->next;
		this->next->prev = this->prev;
		this->next = this->prev = NULL;
	}
	else if (this->prev) {
		this->prev->next = (LIST *) 0;
		this->prev = (LIST *) 0;
	}
	else if (this->next) {
		this->next->prev = (LIST *) 0;
		this->next = (LIST *) 0;
	}
}
