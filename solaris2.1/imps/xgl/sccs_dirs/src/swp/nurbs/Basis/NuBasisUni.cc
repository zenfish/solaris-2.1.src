/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisUni.cc	1.1	92/05/12 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisUni.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 16 14:26:57 1992 by Srikanth Subramaniam
 * Last Modified: Thu Aug 13 15:52:20 1992 by Leon Shirman
 *
 * Implementation of the XglNuBasisUni class
 *
 ************************************************************************/


#include "NuBasisUni.h"
#include "NuContext.h"


XglNuBasisUni::~XglNuBasisUni ()
{
}


//
// Function: To transform a univariate basis from one form to another
//           using a look up table of matrices
//	     Takes advantage of the triangular structure of matrices
//


void
XglNuBasisUni::conv_basis (const Xgl_nu_basis_conv_tp fromto, 	// Type of conversion
		      XglNuBasisUni& basis1, 	// Initial basis
		      XglNuBasisUni& basis2		// Transformed basis
		      )

{
   set_pt_dim_rat();

   // Look up table to convert between bases
   static Xgl_nu_basis_conv uniconv = {	// Conversion matrices
#include "NuBasisConv.h"			
   };

   int order = basis1.order();
   int deg = order - 1;
   float *curr_conv;
   
   basis2.set_order (THIS);
   basis2.goto_first();

   if (fromto == XGL_NU_BEZPOW) {

      // LOWER triangular matrix
      
      for ( register int i=0; i < order; i++, basis2.goto_next() ) {

	  // basis2(i) = uniconv[deg][(int)fromto][i][0] * basis1(0);
	  curr_conv = &uniconv[deg][(int)fromto][i][0];
	  basis1.goto_first();
	  basis1().mul (*curr_conv, basis2());

	  curr_conv++;
	  basis1.goto_next ();

	  for (register int k=1; k <= i;
	       k++, curr_conv++, basis1.goto_next() )
	      // basis2(i) += uniconv[deg][(int)fromto][i][k] * basis1(k);
	      basis2().addmul (basis1(), *curr_conv);
      }

   } // LOWER triangular matrix

   
   else if (fromto == XGL_NU_POWFD) {

      // UPPER triangular matrix

      basis2() = basis1(0);
      basis2.goto_next();
      
      for (register int i=1; i < order; i++, basis2.goto_next()) {

	 // basis2(i) = uniconv[deg][(int)fromto][i][i] * basis1(i);
	 curr_conv = &uniconv[deg][(int)fromto][i][i];
	 basis1.goto_elem(i);
	 basis1().mul (*curr_conv, basis2());
	 curr_conv++;
	 basis1.goto_next();

	 for (register int k = i+1; k < order;
	      k++, curr_conv++, basis1.goto_next() )
	     // basis2(i) += uniconv[deg][(int)fromto][i][k] * basis1(k);
	     basis2().addmul (basis1(), *curr_conv);

      } // for i

   } // UPPER triangular metrix


   else {

      // FULL matrix

      for (register int i = 0; i < order; i++, basis2.goto_next()) {

	 // basis2(i) = uniconv[deg][(int)fromto][i][0] * basis1(0);
	 curr_conv = &uniconv[deg][(int)fromto][i][0];
	 basis1.goto_first();
	 basis1().mul (*curr_conv, basis2());
	 curr_conv++;
	 basis1.goto_next();

	  for (register int k=1; k < order;
	       k++, curr_conv++, basis1.goto_next())
	      // basis2(i) += uniconv[deg][(int)fromto][i][k] * basis1(k);
	      basis2().addmul (basis1(), *curr_conv);

      } // for i
      
   } // FULL matrix


} // conv_basis





// 
// Transform all points by a matrix. If there is a left neighbor, do not
// transform the first point (that point may be copied from an
// already transformed basis
// 
void
XglNuBasisUni::transform (XglTransform *matrix, XglNuBasisUni& result,
			  Xgl_boolean copy_pttype,
			  XglNuBasisUni *left)
{
    if (copy_pttype)
       result.set_order ( inq_pt_dim(), inq_rat(), order() );

    
    THIS.goto_first();
    result.goto_first();

    int trans_num = inq_dim();

    
    // Copy first point form left basis (if any)
    
    if (left != NULL) {

       left->goto_last();
       result.copy (*left, 1);

       trans_num--;
       THIS.goto_next();
       result.goto_next();
    }

    
    // Transform the rest of the points

    CONTEXT->trans_ctrl_pt_arr (matrix, trans_num, THIS, result);

}


void
XglNuBasisUni::eval (float, Xgl_pt_f3d&)
{
}

void
XglNuBasisUni::eval (float, Xgl_pt_f2d&)
{
}

void
XglNuBasisUni::eval_array (int, XglNuPtF3dArr&)
{
}

void
XglNuBasisUni::eval_array (int, XglNuPtF2dArr&)
{
}

