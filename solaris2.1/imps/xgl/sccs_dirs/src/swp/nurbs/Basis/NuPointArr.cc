/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuPointArr.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuPointArr.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 12:59:11 1992 by Srikanth Subramaniam
 * Last Modified: Wed Sep 23 12:43:21 1992 by Srikanth Subramaniam
 *
 * Implementation of PointArray
 *
 ************************************************************************/


// includes
#include "NuPointArr.h"
#include "NuPoint.h"




// 
// Constructors
// 

XglNuPointArr::XglNuPointArr ()
   : XglArr (sizeof (float))
{
}

XglNuPointArr::XglNuPointArr (const int pt_dim1, const Xgl_nu_rat rat1,
	                XglNuPoint *points, int dim_i, int dim_j)
    : pt_dim (pt_dim1), rat (rat1),
      XglArr ( (char *) points, pt_dim * sizeof(float), dim_i, dim_j)
{
}


XglNuPointArr::XglNuPointArr (const int pt_dim1, const Xgl_nu_rat rat1,
	                float *coords, int dim_i, int dim_j)
    : pt_dim (pt_dim1), rat (rat1),
      XglArr ( (char *) coords, pt_dim * sizeof(float), dim_i, dim_j)
{
}


XglNuPointArr::XglNuPointArr (const XglNuPointArr& other)
{
    set_dim (other.pt_dim, other.rat, other.i_dim, other.j_dim);
    memcpy (store, other.store, nchars);
}


XglNuPointArr::~XglNuPointArr ()
{
}

XglNuPointArr&
XglNuPointArr::operator= (const XglNuPointArr& other)
{
    set_dim (other.pt_dim, other.rat, other.i_dim, other.j_dim);
    memcpy (store, other.store, nchars);

    return *this;
}



void
XglNuPointArr::set_dim (int pt_dim1, Xgl_nu_rat rat1,
			int dim_i, int dim_j /*=1*/,
			Xgl_boolean do_copy /*=FALSE*/)
{
    pt_dim = pt_dim1;
    rat = rat1;
    XglArr::set_dim (pt_dim * sizeof (float), dim_i, dim_j, do_copy);
}



//
// Check the sign of the weights of rational points
//

void
XglNuPointArr::check_sign_weights (Xgl_nu_error_enum err)
{
   if (! rat) return;

   set_pt_dim_rat();
   
   FOR_ARRAY (THIS)

       if (XGL_IS_LESSER_EQUAL (THIS().inq_weight(), 0.)) {
	   ERROR->error (err, "XglNuPointArr::check_signc_weights");
	   ERROR->recover (XGL_NE_WARN_WEIGHTS);
	}

   END_FOR_ARRAY

}	   


#ifdef XGL_DBG_NURBS

//
// Output a PointArray
//

ostream&
operator<< ( ostream& os, XglNuPointArr& array )
{

   os << "\n(\n"
      << "Dimensions: " << array.i_dim << ", " << array.j_dim << "\n"
      << "XglNuPoint dim: " << array.pt_dim
      << "  Rationality: " << ((array.rat == XGL_NU_RATIONAL) ? "RAT" : "NON-RAT")
      << endl;
   

   if (array.j_dim == 1) {

      for (int i=0; i < array.i_dim; i++)
	 os << "[" << i << "] " << array(i);
	 
   } // 1D

   else {
	  
      for ( int i=0; i < array.i_dim; i++ ) {

	 os << "\n( ";

	 for ( int j=0; j < array.j_dim; j++ ) 
	     os << "[" << i << "," << j << "]" << array(i,j);
	 
	 os << ")" << endl;
      }
      
   } // 2D

   
   os << ")" << endl;
      
   return os;

}



// Print out whole array


void
PointArray_p (XglNuPointArr& arr)
{
   arr.set_pt_dim_rat();
   cout << arr;
}


// Print out a specific element. 

void
PointArray_pi (XglNuPointArr& arr, int i, int j=0)
{
   arr.set_pt_dim_rat();
   cout << arr(i,j);
}

// Print out current element

void
PointArray_pcurr (XglNuPointArr& arr)
{
   arr.set_pt_dim_rat();
   cout << arr();
}


void
XglNuPointArr::sof_write (ofstream& outf)
{
   set_pt_dim_rat();

   // Order in sof files:  [v][u]
   
   for (int j = 0; j < j_dim; j++) {
      if (j_dim != 1)
	  outf << "    {" << endl;
      for (int i = 0; i < inq_dim_i(); i++)
	  THIS(i,j).sof_write (outf);
      if (j_dim != 1)
	  outf << "    }" << endl;
   }
}

#endif /* XGL_DBG_NURBS */





#ifdef POINTARRAY_TEST

main ()
{
   XglNuPointArr a;
   a.set_dim (4, XGL_NU_RATIONAL, 2);

   a(0) = XglNuPoint (1., 2., 3., 1., XGL_NU_RATIONAL);
   a(1) = XglNuPoint (10., 20., 30., 1., XGL_NU_RATIONAL);

   a.goto_elem (1);
   PointArray_p (a);
   PointArray_pi (a, 1);
   PointArray_pcurr (a);
}

#endif /*POINTARRAY*/
