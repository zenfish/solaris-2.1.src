/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ITEMLISTITEM_H
#define _XGLI_ITEMLISTITEM_H

#ident	"@(#)ItemListItem.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)ItemListItem.h	1.1	92/05/12 SMI"
//


/************************************************************************
 *
 * File: ItemListItem.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 16:43:24 1992 by Srikanth Subramaniam
 * Last Modified: Thu Jun  6 16:48:17 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/

class XglItemListItem {

   public:
     XglItemListItem(void* it) { item = it; };
     void  set_item(void *it) { item = it; };
     void* inq_item() { return item; };
     XglItemListItem* inq_next() { return next; };
     XglItemListItem* inq_prev() { return prev; };
     void set_next(XglItemListItem* it) { next = it; };
     void set_prev(XglItemListItem* it) { prev = it; };

   protected:
     void *item;
     XglItemListItem *next;
     XglItemListItem *prev;
};


#endif  /* _XGLI_ITEMLISTITEM_H */
