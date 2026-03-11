/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SORTITEMLIST_H
#define _XGLI_SORTITEMLIST_H

#ident	"@(#)SortItemList.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)SortItemList.h	1.1	92/05/12 SMI"
//


/************************************************************************
 *
 * File: SortItemList.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 16:47:17 1992 by Srikanth Subramaniam
 * Last Modified: Tue Nov 19 11:01:45 1992 by Srikanth Subramaniam
 *
 * XglItemList ---> SortItemList
 *
 * This is a general SORTED list. It is derived from the general
 * Itemlist. For this class, the user also supplies a routine to
 *compare two list items.
 *
 ************************************************************************/


#include "ItemList.h"


// Comparison routine for items. Note that this routine would have to cast
// these (void *) to whatever type they are, and then do the comparison

typedef int (*Xgl_item_list_compare)(void *, void *);


class XglSortItemList : public XglItemList {
   
 public:
   
   XglSortItemList () {};
   virtual ~XglSortItemList () {};
   
   void insert ( void *it, 			// Item
		Xgl_item_list_compare compare, 	// Comparison method
		Xgl_boolean no_duplicates = FALSE
		);
   
   void add_first ( void *it );
   void add_last ( void *it );

   // Operate on XglItemListItem directly
   void add_after (XglItemListItem *ref, void* it);    	// add after ref item
   void add_before (XglItemListItem *ref, void* it);    	// add before ref item

   // Reverse the list
   void reverse();
   
};




// 
// Sample derived class of a sorted item list 
// 

#define SORTITEMLIST_MEMBER_FUNCTIONS(XglSampleList,Sample)                      \
                                                                              \
   ITEMLIST_MEMBER_FUNCTIONS(XglSampleList,Sample)	      			      \
									      \
   void insert (Sample *it, 		                                      \
		Xgl_item_list_compare compare, 	                 	      \
		Xgl_boolean no_duplicates = FALSE				      \
		)							      \
       { XglSortItemList::insert ((void *)it, compare, no_duplicates); }	      \
   									      \
   void add_first (Sample *it) { XglSortItemList::add_first ((void *) it); }     \
   void add_last (Sample *it ) { XglSortItemList::add_last ((void *) it); }      \

   


#define SORTITEMLIST_MEMBERS(XglSampleList,Sample)				      \
   ITEMLIST_CONSTRUCTORS (XglSampleList, Sample)				      \
   SORTITEMLIST_MEMBER_FUNCTIONS (XglSampleList, Sample)                         \

   

#define SORTITEMLIST(XglSampleList,Sample,special_members)			      \
									      \
class XglSampleList : public XglSortItemList {				      \
									      \
 public:								      \
									      \
   SORTITEMLIST_MEMBERS(XglSampleList,Sample)                                    \
   special_members							      \
									      \
};


// Example usage:
// SORTITEMLIST(TestSampleList, int,);


#endif  /* _XGLI_SORTITEMLIST_H */
