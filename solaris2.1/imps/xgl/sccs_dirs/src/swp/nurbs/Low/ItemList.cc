/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ItemList.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: ItemList.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 16:45:48 1992 by Srikanth Subramaniam
 * Last Modified: Thu Aug 13 15:23:56 1992 by Leon Shirman
 *
 * Implementation of XglItemList class
 *
 ************************************************************************/

#include "ItemList.h"




// 
// Constructors
// 

XglItemList::XglItemList ()
   : first (NULL), curr (NULL), last (NULL),
     size (0)
{
}



//  
// Copy from another list (only pointers, of course) 
//  

void
XglItemList::copy (XglItemList& other)
{
   this->empty (TRUE);

   FOR_ITEMLIST (other)
      this->add (other());
   END_FOR_ITEMLIST
}




// 
// Destructor
// 

XglItemList::~XglItemList()
{
   empty (TRUE);
}


//
// Delete item
//
void
XglItemList::delete_item (void *item)
{
   DELETE (item);
}



//
// Inquire members of the list
// 


void*
XglItemList::next()
{
   if (curr != NULL)
       if (curr->inq_next() != NULL)
          return curr->inq_next()->inq_item();
   
   return NULL;
}


void*
XglItemList::prev()
{
   if (curr != NULL)
       if (curr->inq_prev() != NULL)
          return curr->inq_prev()->inq_item();
   
   return NULL;
}




//
// Add / remove single elements from the list
//


//
// Add to the head of a list
//

void XglItemList::add_first(void* it)
{
     XglItemListItem *new_list_item = new XglItemListItem(it);
     if (first != NULL)
	first->set_prev(new_list_item);
     new_list_item->set_prev(NULL);
     new_list_item->set_next(first);
     first = new_list_item;
     if (last == NULL)
	last = new_list_item;

     size++;

}


//
// Add an item to a list
//

void XglItemList::add (void* it)
{
    XglItemListItem *new_list_item = new XglItemListItem(it);
    if (last != NULL)
	last->set_next(new_list_item);
    new_list_item->set_next(NULL);
    new_list_item->set_prev(last);
    last = new_list_item;
    if (first == NULL)
	first = new_list_item;
    size++;

}



//  
// Remove an item from the list 
//  

Xgl_boolean XglItemList::remove(void* it, const Xgl_boolean content)
{
     XglItemListItem *list_item;

     if ((list_item = find(it)) == NULL)
	return FALSE;
     XglItemListItem *next_it = list_item->inq_next();
     XglItemListItem *prev_it = list_item->inq_prev();
     if (next_it == NULL && prev_it == NULL) {
	  first = last = NULL;
     }
     else {
	  if (next_it != NULL)
	     next_it->set_prev(prev_it);
	  else
	     last = prev_it;
	  if (prev_it != NULL)
	     prev_it->set_next(next_it);
	  else
	     first = next_it;
     }

     if (curr == list_item)
	 curr = next_it;
     
     if (content == TRUE)
        if ( list_item->inq_item() )
           delete_item (list_item->inq_item());
     
     DELETE (list_item);

     size--;
     return TRUE;
}





//  
// Remove an XglItemListItem 
//  

void
XglItemList::remove_item(XglItemListItem *ref, const Xgl_boolean content)
{
    XglItemListItem    *p, *n;
    
    if (ref != NULL) {
	p = ref->inq_prev();
	n = ref->inq_next();

	if (p) 
	    p->set_next(n);
    	else
	    first = n;

	if (n)
	    n->set_prev(p);
	else
	    last = p;

	if (curr == ref)
	    curr = n;
	
	if (content == TRUE)
	    delete_item (ref->inq_item());

	DELETE (ref);
	size--;

    }
}




//  
// Delete a list. IF the input flag is set, call delete_item for each
// of the Items also.
//  


void
XglItemList::empty ( const Xgl_boolean content )
{
    goto_first();
    while ( curr != NULL ) {
       
       XglItemListItem *next_one = curr->inq_next();

        if ( content == TRUE )
           if ( curr->inq_item() != NULL )
              delete_item (curr->inq_item());

       DELETE (curr);
       curr = next_one;
    }

    first = last = curr = NULL;
    size = 0;
}





// 
// Find an item. Cycle thru each XglItemListItem searchign for the
// pointer. Start from the "current" item, to optimize the search.
// 

XglItemListItem*
XglItemList::find(void* it)

{
    XglItemListItem *search, *start;

    // Start from element just before current one.
    // That won't always have a value, if it doesn't, use first...

    start = (curr) ? curr->inq_prev() : NULL;
    
    if (start == NULL) {
       if (first == NULL)
	   return NULL;
       else
	   start = first;
    }

    search = start;
    
    while (1) {
	
	if (search->inq_item() == it)
	    return search;
	if (search == last) 
	    search = first; 
	else 
	    search = search->inq_next();
	
	if (search == start) break;
    }
    
    return NULL;
}












