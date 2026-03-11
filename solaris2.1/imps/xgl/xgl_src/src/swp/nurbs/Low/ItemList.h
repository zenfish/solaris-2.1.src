/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ITEMLIST_H
#define _XGLI_ITEMLIST_H

#pragma ident	"@(#)ItemList.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: ItemList.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 16:44:33 1992 by Srikanth Subramaniam
 * Last Modified: Tue Nov 19 11:01:49 1992 by Srikanth Subramaniam
 *
 * A general list of items. This class maintains a list of ItemListItems.
 * Each XglItemListItem maintains a (void *) pointer to an item.
 * A derived XglItemList will have these pointers pointing to more specialized
 * structures or classes. Because we are not using templates (parametrized
 * types), we have to have a separate class for every type of list. A macro
 * is provided to define the common operators and member functions for the
 * derived classes.
 *
 * The XglItemList class performs all the usual functions expected of a list:
 *    (1) add an item
 *    (2) remove an item
 *    (3) cycle thru the items of the list
 *
 *
 * There are standard macros to simulate templates. They allow you to
 * create derived XglItemList classes easily, as well as cycle thru the list
 *
 ************************************************************************/

#include "NuUtil.h"
#include "ItemListItem.h"
#include "NuSmallXgl.h"


class XglItemList {

   public:

     // constructors
     XglItemList ();

     XglItemList (const XglItemList&);            // Copy the list (without 
     XglItemList& operator= (const XglItemList&); // copying the contents)

     void copy (XglItemList& other);

     
     virtual ~XglItemList();      // The dtr will also destroy contents
                                  // So if you want contents to be preserved,
                                  // call empty (FALSE) before destroying list
     

     // Cyle thru elements     
     void goto_first()   { curr = first; }
     void goto_last()    { curr = last; }
     void *operator()()  { return (curr) ? curr->inq_item() : NULL; }
     void goto_next ()   { if (curr) curr = curr->inq_next(); }
     void goto_prev ()   { if (curr) curr = curr->inq_prev(); }

     
     // Return particular elements
     void *first_item()  { return (first) ? first->inq_item() : NULL; }
     void *last_item()   { return (last) ? last-> inq_item() : NULL; }
     void* current()     { return (*this)(); }
     void* next();                        
     void* prev();


     // Add, remove elements
     void add (void* it);
     void add_first (void* it);		// Add to the beg of the list
     
     Xgl_boolean remove (void* it,
			 const Xgl_boolean content = FALSE); // Del items also
     virtual void empty (const Xgl_boolean content = FALSE );

     virtual void delete_item (void *item);


     // Directly operate on ItemListItem
     XglItemListItem*  get_curr_item() { return curr; };
     XglItemListItem *find(void* it);
     virtual void remove_item(XglItemListItem *ref,
			      const Xgl_boolean content = FALSE);

     // Inquire
     int inq_size() { return size; };
     Xgl_boolean is_empty() { return inq_size() == 0; };
     Xgl_boolean is_in(void *it) { return (find(it) != NULL); }

     
   protected:

     XglItemListItem *first;
     XglItemListItem *last;
     XglItemListItem *curr;
     int          size;
     
};




// 
// Sample derived class of list. Note that the delete operator has to know
// the class type. Hence the virtual function delete_item is provided
// The base class functions 'remove' and 'empty' also make use of 
// the delete_item virtual function.
// empty (TRUE) has to be called by the derived class destructor
// because the destructor for a base class cannot call a virtual function
// (or rather, virtual functions called from base class destructors are
// resolved statically)
// ~XglItemList can only call XglItemList::delete_item() and not
// XglSampleList::delete_item(). Subtle point, eh ?
// The overloaded functions such as () and add() are not critical, but 
// convenient, because you can avoid casting
//


// Template of member functions for a Sample List. Use this macro to create
// an ItemList sub-class, define standard member functions,
// and define new ones.

#define ITEMLIST_CONSTRUCTORS(XglSampleList,Sample)                           \
      XglSampleList() {};                                                     \
      virtual ~XglSampleList();         			              \
      virtual void delete_item (void *item);				      \

      
      
#define ITEMLIST_MEMBER_FUNCTIONS(XglSampleList,Sample)                       \
                                                                              \
      Sample *operator () () { return (Sample *)			      \
  		                      (*(XglItemList *)this)(); };    	      \
									      \
      Sample *first_item () { return (Sample *) XglItemList::first_item(); }; \
      Sample *last_item () { return (Sample *) XglItemList::last_item (); }   \
      Sample *next () { return (Sample *) XglItemList::next (); }             \
      Sample *prev () { return (Sample *) XglItemList::prev (); }             \
      Sample *current () { return (Sample *) XglItemList::current(); }        \
      void add (Sample *sample)					              \
	    { XglItemList::add ( (void *) sample ); };			      \
									      \
      void remove (Sample *sample, const Xgl_boolean content = FALSE)         \
         { XglItemList::remove ((void *)sample, content); };                  \



#define ITEMLIST_MEMBERS(XglSampleList,Sample)				      \
      ITEMLIST_CONSTRUCTORS(XglSampleList,Sample)			      \
      ITEMLIST_MEMBER_FUNCTIONS(XglSampleList,Sample)			      \

      
									      
// If no new member functions, can directly use this macro instead to
// create the class itself
// Eg: ItemList (IntList, int, );
									      
#define ITEMLIST(XglSampleList,Sample,special_members)			      \
									      \
class XglSampleList : public XglItemList {				      \
									      \
   public:								      \
      ITEMLIST_MEMBERS(XglSampleList,Sample)                                  \
      special_members                                                         \
};


// Should use this macro (or write something similar in the .cc file)

#define ITEMLIST_VIRTUAL_FUNCTIONS(XglSampleList,Sample)		      \
									      \
      XglSampleList::~XglSampleList() { empty (FALSE); }                      \
      void XglSampleList::delete_item (void *item)		              \
	    { if (item) delete ((Sample *) item); item = NULL; }              \





// 
// Cycle thru each element in an ItemList
// Eg:
//      FOR_ITEMLIST (sample_list)
//          perform_action_on_item (sample_list());
//      END_FOR_ITEMLIST

#define FOR_ITEMLIST(list) {						      \
			      for (list.goto_first(); ;list.goto_next()) {    \
			        if (list() == NULL) break;
				 
#define END_FOR_ITEMLIST   }}


// ITEMLIST (IntList, int, );

#endif  /* _XGLI_ITEMLIST_H */
