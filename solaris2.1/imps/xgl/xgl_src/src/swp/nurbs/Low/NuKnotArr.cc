/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuKnotArr.cc	1.8	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
*
 * File: NuKnotArr.cc
*
* Copyright (c) 1992 by Sun Microsystems, Inc.
*
* Created:       Tue Oct 16 10:21:42 1992 by Srikanth Subramaniam
* Last Modified: Tue Aug 18 17:02:50 1992 by Srikanth Subramaniam
*
* Implementation of XglNuKnotArr class
*
************************************************************************/


// Includes
#include "NuKnotArr.h"
#include "NuBsearch.h"


static int knot_compare_vals ( char *, char * );




//
// Create a knot array from a flat sequence
//
// When a XglNuKnotArr is constructed from a flat sequence, we assume that the
// end knots of the flat sequence have multiplicity (order). But for our
// purposes, the XglNuKnotArr has end multiplicities (order-1).
//

XglNuKnotArr::XglNuKnotArr (XglFloatArr *flat_p)

{
    XglFloatArr& flat = *flat_p;
    
    int fsize = flat.inq_dim();
    set_dim (fsize);            // Allocate an arbitrary array (for starts)
    
    int fi = 1;			// flat sequence index
				// starts with 1 to ignore the 1st knot
    int ki = 0;			// collapsed knot array index

    while (1) {

	THIS(ki).val = flat(fi);
	
	int mult = 1;
	while (fi < fsize-2) {
	   fi++;
	   if (XGL_IS_EQUAL (flat(fi-1), flat(fi)))
	      mult++;
	   else
	      break;
	}
	THIS(ki++).mult = mult;
	
	if (fi == fsize - 2) {
	    if (! XGL_IS_EQUAL (flat(fi-1), flat(fi))) {
		// last knot has mult = 1
		THIS(ki).val = flat(fi);
		THIS(ki++).mult = 1;
	    }
	    break;
	}
    }

    int ksize = ki;
    float recip = 1.0 / (flat(fsize-2) - flat(1));

    // Set the correct dimension of KnotArray
    set_dim (ksize);

    FOR_ARRAY (THIS)
	THIS().val = (THIS().val - flat(1)) * recip;
    END_FOR_ARRAY
	
}


XglNuKnotArr::~XglNuKnotArr()
{
}



//
// Check whether a flat knot sequence is non-decreasing
//

void
XglNuKnotArr::check_non_dec (XglFloatArr& flat, Xgl_nu_error_enum err)
{

   for (int i=0; i < flat.inq_dim() - 1; i++) {
      
      if (XGL_IS_GREATER (flat(i), flat(i+1)))
	  ERROR->error (err, "XglNuKnotArr::check_non_dec");
   }
}
      



//
// Function: Write out the knot vector as a flat sequence of floats
//           (expanding breakpoints with multiplicities)
//

void
XglNuKnotArr::flat_sequence (XglFloatArr& fknots)
{

   fknots.set_dim ( sum_multiplicities() );

   int k = 0;
   FOR_ARRAY (THIS)
      for ( int j=0; j < THIS().mult; j++ )
	  fknots(k++) = THIS().val;
   END_FOR_ARRAY

}



//
// Function: Find the sum of multiplicities
//

int
XglNuKnotArr::sum_multiplicities ()
{
   int sum = 0;
   FOR_ARRAY (THIS)
       sum += THIS().mult;
   END_FOR_ARRAY

   return sum;
}


//
// Function: To find out which knot interval a value lies in
//           Return TRUE if the value coincides with a knot
//

Xgl_boolean
XglNuKnotArr::find_interval ( float val, int& interval )
{

   // Since the knot values are in increasing order, use Bsearch to
   // search the array of knots

   Xgl_nu_knot key;
   key.val = val;
   Xgl_nu_knot *base = (Xgl_nu_knot *) store;
   unsigned nel = inq_dim() - 1;

   Xgl_nu_knot *ptr = (Xgl_nu_knot *)
      XgliNuBsearchRange ( (void *) &key, (void *) base,
                      nel, sizeof (Xgl_nu_knot),
                      XglNuKnotArr::compare_val );

   if ( ptr == NULL )
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuKnotArr::find_interval",
		     "val out of range");
   
   interval = int (ptr - base);

   return ( XGL_IS_EQUAL ( val, ptr->val ) );


} // find_interval 



//
// Function: Compare two knot values for use by Bsearch
//

int
XglNuKnotArr::compare_val ( void *knot1, void *knot2 )
{

   float val1 = ((Xgl_nu_knot *) knot1)->val;
   float val2 = ((Xgl_nu_knot *) knot2)->val;

   if ( XGL_IS_GREATER (val1, val2) ) 
      return 1;
   else if ( XGL_IS_LESSER (val1, val2) )
      return -1;
   else
      return 0;


} // compare_val



#ifdef XGL_DBG_NURBS

//
// Write out knots in sof format
//

void
XglNuKnotArr::sof_write (ofstream& outf)
{
    // Write out first knot one more time for sof compatibility
    outf << "          " << THIS(0).val << " ";

    int count = 1;
    for (int i = 0; i < inq_dim(); i++) {
        for (int j = 0; j < THIS(i).mult; j++) {
	    outf << THIS(i).val << " ";
	    if (++count == 6) {
		outf << endl;
		outf << "          ";
		count = 0;
	    }
	}
    }

    // Write out last knot one more time
    outf << THIS(inq_dim() - 1).val << endl;
}

#endif /* XGL_DBG_NURBS */



