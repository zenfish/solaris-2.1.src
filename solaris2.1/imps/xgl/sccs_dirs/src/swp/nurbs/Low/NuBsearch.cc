/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBsearch.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuBsearch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Sun May 10 16:34:41 1992 by Srikanth Subramaniam
 * Last Modified: Mon May 11 15:14:47 1992 by Srikanth Subramaniam
 *
 * 
 * Function to perform binary search for finding an interval. It
 * has the same interface as the C library function, but instead of returning
 * NULL if the key is not found, it returns a ptr to the nearest lower entry
 * in the table, or NULL if key is lower than lowest entry.
 *
 ************************************************************************/

#include "NuBsearch.h"

void *XgliNuBsearchRange (void *key,
			  void *base,
			  unsigned nel,
			  int size,
			  Xgl_nu_bsearch_compare compare)
{

   int low = 0;
   int high = nel - 1;

   while ( low <= high ) {

       int mid = ( low + high ) / 2;
       void *item = (char *)base + mid * size;

       int comparison = compare ( key, item );

       if ( comparison == -1 ) 
          high = mid - 1;
       
       else if ( comparison == 1 )   
          low = mid + 1;

       else 
          return (item);

   }


   if ( high < 0 ) 
      return NULL;
   else
      return ((char *)base + high * size);


} // XgliNuBsearchRange
