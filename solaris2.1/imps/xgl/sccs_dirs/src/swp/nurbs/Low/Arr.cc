/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Arr.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: Arr.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Sep 27 16:11:50 1992 by Greg Schechter
 * Last Modified: Mon Oct 12 21:54:59 1992 by Srikanth Subramaniam
 *
 * Implementation of the XglArr class.
 *
 ************************************************************************/

#include "Arr.h"
#include <stdlib.h>

Xgl_arr_static *XglArr::static_array_list = NULL;

static char error_msg[250];



// Constructors

XglArr::XglArr()
   : el_size (0), store (NULL), nchars(0),
     i_dim (0), j_dim (0), dim(0), curr (NULL), last (NULL)
{
}

XglArr::XglArr ( int element_size )
   : el_size (element_size), store (NULL),
     i_dim (0), j_dim (0), dim (0), nchars(0), curr(NULL), last (NULL)
{
}



XglArr::XglArr ( char *elements, int element_size, 
	       int dim_i, int dim_j )
   : store (NULL), nchars (0)
{
   set_dim (element_size, dim_i, dim_j);
   memcpy ( store, elements, nchars );
}



XglArr::XglArr (const XglArr& other )
   : store (NULL), nchars (0)
{
   set_dim (other.el_size, other.i_dim, other.j_dim);
   memcpy ( store, other.store, dim * el_size );
}





XglArr&
XglArr::operator= ( const XglArr& other )
{
   set_dim (other.el_size, other.i_dim, other.j_dim);
   memcpy ( store, other.store, dim * el_size );

   return *this;
}


void
XglArr::sort () 
{
}


//
// Set the dimension of an array. Check the existing storage. If more storages
// is required then reallocate. Else use the same storage. Maintain pointers
// to the first, last and "current" elements.
//

void
XglArr::set_dim(int element_size,
		int dim_i, int dim_j /*=1*/,
		Xgl_boolean do_copy /*=FALSE*/)
{
   
    el_size = element_size;

    i_dim = dim_i;
    j_dim = dim_j;
    dim = i_dim * j_dim;
    
    int new_nchars = el_size * dim;    

    // Reallocate only if new dimension is more than existing storage
    
    if (new_nchars > nchars) {

       // Allocate new array (and copy old arry if needed)

       char *new_store = new char [new_nchars];
       if (new_store == NULL) {
	  
	  sprintf (error_msg, "Elem size: %d\tDim: %d,%d",
		   el_size, i_dim, j_dim);
	  ERROR->panic (XGL_NE_PANIC_MEMORY, "XglArr::set_dim",
			"Out of memory", error_msg);
       }
       
       if (do_copy)
	   memcpy (new_store, store, nchars);

       
       // Set storage to new array

       nchars = new_nchars;
       DELETE_ARRAY (store);
       store = new_store;
       
	
    } // if (new_nchars > nchars)

    
    curr = NULL;
    last = store + new_nchars - el_size;
   
} // set_dim



// 
// Free up existing storage.
// 


void
XglArr::free ()
{
   set_dim (el_size, 0);
   DELETE (store);
}


XglArr::~XglArr()
{
   DELETE (store);
}


void
XglArr::clear ()
{
   memset ( store, '\0', nchars );
}


void
XglArr::copy (XglArr& other, int num_elem)
{
   memcpy (curr, other.curr, num_elem * el_size);
}
   


//
// XglArr accesses: Perform index checking
//

// But keep index checking on until FCS at least.

// TODO: ifdef XGL_DBG_NURBS

// access as one dimensional array
char *
XglArr::operator() (int i)
{
   if (i < 0 || i >= dim) {
      sprintf (error_msg, "Index out of range: %d\tDimensions: %d,%d\n",
	       i, i_dim, j_dim);
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglArr::(i)",
		    error_msg);
   }
   
   return store + i * el_size; 
}


// access as two dimensional array

char *
XglArr::operator() (int i, int j)
{
   if (i < 0 || i >= i_dim ||
       j < 0 || j >= j_dim) {
      sprintf (error_msg, "Index out of range: %d,%d\tDimensions: %d,%d\n",
	       i, j, i_dim, j_dim);
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglArr::(i,j)",
		    error_msg);
   }
   
   return store + (i * j_dim + j) * el_size; 
} 



// Get the next element in the array

char *
XglArr::operator() ()
{
   if (curr > last || curr < store) {
      sprintf (error_msg, "Index out of range: %d\tDimensions: %d,%d\n",
	       (curr - store) / el_size, i_dim, j_dim);
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglArr::()",
		    error_msg);
   }

   return curr;
}

// TODO: endif XGL_DBG_NURBS




// 
// Sort the elements of an array, given a comparison method
// 

void
XglArr::sort (Xgl_nu_arr_compare compare_method)
{
   qsort ((void *)store, dim, el_size, compare_method);
}



//
// Static list of arrays. Needs to be cleaned at end of program
//

XglArr *
XglArr::static_add (XglArr *arr)
{
   Xgl_arr_static *static_array = new Xgl_arr_static;
   static_array->array = arr;

   static_array->next = static_array_list;
   static_array_list = static_array;

   return arr;
}


//
// Clean static list of arrays
//

void
XglArr::static_delete ()
{
   Xgl_arr_static *stat, *next_stat;

   for (stat = static_array_list; stat != NULL;) {

      next_stat = stat->next;
      DELETE (stat->array);
      DELETE (stat);
      stat = next_stat;
   }
}




#ifdef ARRAY_TEST

main()
{
   XglNuGlobal::error = new XglNuError;
   
   XglArr a;
   a.set_dim (4, 2);

   cout << a(3);

}
#endif /* ARRAY_TEST */





