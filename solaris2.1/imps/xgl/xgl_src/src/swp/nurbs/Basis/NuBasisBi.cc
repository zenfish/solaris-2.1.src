/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisBi.cc	1.1	92/05/12 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisBi.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 10 18:21:08 1992 by Srikanth Subramaniam
 * Last Modified: Thu Aug 13 15:52:26 1992 by Leon Shirman
 *
 * Implementation of bivariate general polynomial basis
 *
 ************************************************************************/


#include "NuBasisBi.h"
#include "NuContext.h"


XglNuBasisBi::~XglNuBasisBi ()
{
}


// 
// Transform control points. Omit bottom row and/or left column if needed
// These points will be copied from another (already transformed) basis
// 

void
XglNuBasisBi::transform (XglTransform *matrix,   // transform
			 XglNuBasisBi& result,   // resultant basis
			 Xgl_boolean copy_pttype,// should pt type be copied?
			 XglNuBasisBi *left,
			 XglNuBasisBi *bottom)
{

   // The result may have a different type. Eg: 3D MC to 4D CC

   if (copy_pttype)
      result.set_order (THIS);

   int start_u, start_v;
   
   // Copy from left and/or bottom neighbors

   if (left != NULL) {

      // Copy the first column
      result.goto_first();
      left->goto_elem (left->u_order()-1, 0);
      result.copy (*left, v_order());
      start_u = 1;
   }
   else
      start_u = 0;

   if (bottom != NULL) {

      // Copy the first row
      for (register int k=0; k < u_order(); k++) {
	 result.goto_elem (k,0);
	 bottom->goto_elem (k, v_order()-1);
	 result.copy (*bottom, 1);
      }
      
      start_v = 1;
   }
   else
      start_v = 0;


   
   // Transform the rest of the points
       
   if (! start_v) {

      THIS.goto_elem (start_u, 0);
      result.goto_elem (start_u, 0);
      int trans_num = (start_u) ? inq_dim() - v_order() : inq_dim();

      CONTEXT->trans_ctrl_pt_arr (matrix, trans_num, THIS, result);
   }

   
   else {

      int trans_v_num = v_order() - 1;
      
      for (int i = start_u; i < u_order(); i++) {

	 THIS.goto_elem (i, start_v);
	 result.goto_elem (i, start_v);
	 
	 CONTEXT->trans_ctrl_pt_arr (matrix, trans_v_num, THIS, result);
      }
      
   }

   
} // transform







//
// Function: To transform a bivariate basis from one form to another
//           using a look up table of matrices
//	     Takes advantage of triangular structure of the matrices
//
//          [P'] = [Mu] * [P] * [Mv]T
//               where Mu and Mv are the conversion matrices
//

void
XglNuBasisBi::conv_basis (const Xgl_nu_basis_conv_tp fromto,
			                                // Type of conversion
			  XglNuBasisBi& basis1, 	// Initial basis
			  XglNuBasisBi& basis2)		// Transformed basis

{
   set_pt_dim_rat ();

   // Static variables
   static Xgl_nu_basis_conv biconv = {	// Conversion matrices
#include "NuBasisConv.h"	      	
   };
   

   int u_order = basis1.u_order();
   int v_order = basis1.v_order();
   int u_deg = u_order - 1;
   int v_deg = v_order - 1;
   float *curr_conv;
   
   register int i, j, k;

   
   // Compute [Temp] = [Mu] * [P]

   STATIC_ARRAY (XglNuBasisBi, temp);
   
   temp.set_order (THIS);
   temp.goto_first();
   
   if (fromto == XGL_NU_BEZPOW) {

      // LOWER tringular matrix

      for (i=0; i < u_order; i++) {
	 for (j=0; j < v_order; j++, temp.goto_next()) {

	    // temp(i,j) = biconv[u_deg][(int)fromto][i][0] * 
	    //		      basis1(0,j);
	    curr_conv = &biconv[u_deg][XGL_NU_BEZPOW][i][0];
	    basis1(0,j).mul (*curr_conv, temp());
	    curr_conv++;

	    for (k = 1; k <= i; k++, curr_conv++)
		// temp(i,j) += biconv[u_deg][(int)fromto][i][k] * 
                //		  basis1(k,j);
		temp().addmul (basis1(k,j), *curr_conv);
	    
	 }
      }

   } // LOWER triangular matrix
   
   else if (fromto == XGL_NU_POWFD) {
      
      // UPPER triangular matrix

      for (i=0; i < u_order; i++) {
	 for (j=0; j < v_order; j++, temp.goto_next()) {

	    if (i == 0) {
	       temp() = basis1(0,j);
	       continue;
	    }
	    
	    // temp(i,j) = biconv[u_deg][(int)fromto][i][i] * 
	    //		 basis1(i,j);
	    curr_conv = &biconv[u_deg][XGL_NU_POWFD][i][i];
	    basis1(i,j).mul (*curr_conv, temp());
	    curr_conv++;
	    
	    for ( k = i + 1; k < u_order; k++, curr_conv++ ) 
		// temp(i,j) += biconv[u_deg][(int)fromto][i][k] * 
		//			  basis1(k,j);
		temp().addmul (basis1(k,j), *curr_conv);
         
	 } // for j
   
      } // for i

   } // if UPPER tringular matrix

   else {

      // FULL matrix: in U direction convert to Symmetric Power Basis

      for (i=0; i < u_order; i++) {
	 for (j=0; j < v_order; j++, temp.goto_next()) {

	    // temp(i,j) = biconv[u_deg][(int)fromto][i][0] * 
	    //		      basis1(0,j);
	    curr_conv = &biconv[u_deg][XGL_NU_BEZSYMPOW][i][0];
	    basis1(0,j).mul (*curr_conv, temp());

	    curr_conv++;
	    for ( k = 1; k < u_order; k++, curr_conv++ ) {
		// temp(i,j) += biconv[u_deg][(int)fromto][i][k] * 
                //		  basis1(k,j);
		temp().addmul (basis1(k,j), *curr_conv);
	     }
	    
	 }
	 
      }
   
   } // else


   // Compute [P'] = [Temp] * [Mv]T


   basis2.set_order (inq_pt_dim(), inq_rat(), u_order, v_order);
   basis2.goto_first();

   if ((fromto == XGL_NU_BEZPOW) || (fromto == XGL_NU_BEZSYMPOW)) {

      // LOWER triangular matrix: in V direction always convert to Power Basis

      for (i=0; i < u_order; i++) {
	 for (j=0; j < v_order; j++, basis2.goto_next()) {

	     // basis2(i,j) = temp(i,0) *
             // 	       biconv[v_deg][(int)fromto][j][0];
	     curr_conv = &biconv[v_deg][XGL_NU_BEZPOW][j][0];

	     temp.goto_elem(i,0);
	     temp().mul (*curr_conv, basis2());

	     curr_conv++;
	     temp.goto_next();

	     for (k = 1; k <= j; k++, curr_conv++, temp.goto_next()) {
		// basis2(i,j) += temp(i,k) * 
                // 	    biconv[v_deg][(int)fromto][j][k];
		basis2().addmul (temp(), *curr_conv);
	     }
	     
	  }
      }

   } // LOWER triangular matrix


   else { // UPPER tringular matrix
	      
      for ( i=0; i < u_order; i++ ) {
	 for ( j=0; j < v_order; j++, basis2.goto_next() ) {
	     
	     if (j == 0) {
		 // basis2(i,j) = temp(i,0);
		 basis2() = temp(i,0);
		 continue;
	      }
	     
	     // basis2(i,j) = temp(i,j) *
	     //	       biconv[v_deg][(int)fromto][j][j];
	     curr_conv = &biconv[v_deg][XGL_NU_POWFD][j][j];
	     temp.goto_elem(i,j);
	     temp().mul (*curr_conv, basis2());
	     curr_conv++;
	     temp.goto_next();
	     
	     for (k = j + 1; k < v_order;
		  k++, curr_conv++, temp.goto_next()) 
		 // basis2(i,j) += temp(i,k) * 
		 // 	    biconv[v_deg][(int)fromto][j][k];
		 basis2().addmul (temp(i,k), *curr_conv);
	    
	  } // for j
   
      } // for i


   } // if UPPER tringular matrix

   
} // conv_basis






   



