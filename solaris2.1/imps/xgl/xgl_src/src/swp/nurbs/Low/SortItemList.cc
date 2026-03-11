/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SortItemList.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: SortItemList.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 16:47:53 1992 by Srikanth Subramaniam
 * Last Modified: Thu Aug 13 15:23:54 1992 by Leon Shirman
 *
 * Implementation of XglSortItemList class
 *
 ************************************************************************/

#include "SortItemList.h"

XglSortItemList::~XglSortItemList ()
{
}


// 
// Insert an item, based on a supplied comparison routine.
// Uses simple linear search. If duplicates, insert after.
// 

void
XglSortItemList::insert ( void *it,
		      Xgl_item_list_compare compare,
		      Xgl_boolean no_duplicates /* = FALSE */
		      )
{

   XglItemListItem *curr = first;


   // Find the element which the item is less than

   while ( curr != NULL ) {

       int test = (*compare) (it, curr->inq_item());
       
       if (no_duplicates)
	   if (test == 0) return;
       
       if (test == -1) break;
      
       curr = curr->inq_next();
   }


   // Insert the new item before that item, or if the new item is greater
   // than all items in list, insert it at the end

   if ( curr != NULL )
      add_before ( curr, it );
   else 
      add_after ( last, it );


} // insert




// 
// Add to an ordered list
// 

void
XglSortItemList::add_first ( void *it )
{
   add_before ( first, it );
}

void
XglSortItemList::add_last ( void *it )
{
   add_after ( last, it );
}



// 
// Add before a given ItemlistItem
// 

void
XglSortItemList::add_before(XglItemListItem *ref, void* it)
{
    XglItemListItem *new_item = new XglItemListItem(it);
    XglItemListItem *prev_one;

    if (ref == first) {
	first = new_item;
	new_item->set_prev(NULL);
	new_item->set_next(ref);
	if (ref != NULL)
	    ref->set_prev(new_item);
	else
	    last = new_item;
    } else {
	prev_one = ref->inq_prev();
        prev_one->set_next(new_item);
	new_item->set_prev(prev_one);
	new_item->set_next(ref);
	ref->set_prev(new_item);
    }

    size++;
}



//  
//  Add after an ItemListItem
//  

void
XglSortItemList::add_after(XglItemListItem *ref, void* it)
{
    XglItemListItem *new_item = new XglItemListItem(it);
    XglItemListItem *next_one;

    if (ref == last) {
	last = new_item;
	new_item->set_prev(ref);
	new_item->set_next(NULL);
	if (ref != NULL)
	    ref->set_next(new_item);
	else
	    first = new_item;
    } else {
	next_one = ref->inq_next();
        next_one->set_prev(new_item);
	new_item->set_next(next_one);
	new_item->set_prev(ref);
	ref->set_next(new_item);
    }

    size++;
}



//  
// Reverse a SortItemList
// Algorithm here is to reverse in place, switching the 1st and nth
// elements, 2nd and n-1th, etc, all the way down...
//  

void
XglSortItemList::reverse()
{
    void    	    	     *temp;
    int	     	     	      num_left	= size;
    register XglItemListItem    *front  	= first;
    register XglItemListItem    *back   	= last;

    // If there's one remaining, it will be left in the center...
    while (num_left > 1) {
	temp = front->inq_item();
	front->set_item(back->inq_item());
	back->set_item(temp);
	front = front->inq_next();
	back = back->inq_prev();
	num_left -= 2;
    }

}


