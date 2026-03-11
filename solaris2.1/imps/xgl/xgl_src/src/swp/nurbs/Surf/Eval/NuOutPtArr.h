/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUOUTPTARR_H
#define _XGLI_NUOUTPTARR_H

#pragma ident	"@(#)NuOutPtArr.h	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuOutPtArr.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Dec 14 13:43:13 1992 by Srikanth Subramaniam
 * Last Modified: Thu Mar 12 11:12:19 1992 by Srikanth Subramaniam
 *
 * XglNuOutPtArr is an array of output points (see NuOutNuPoint.h)
 *
 * XglNuOutPtRowCol is one row or column while tessellating a patch.
 * In tessellation, evaluation (w. normal computation) is done separately
 * from sending points for triangulation. It is advantageous to evaluate
 * a whole row or column, bcos the equation of the curve is same for a given
 * U or V iso-value.
 *
 * XglArr ---> XglNuOutPtArr ---> XglNuOutPtRowCol ---> XglNuOutPtRow
 *
 *                                                 ---> XglNuOutPtCol
 *
 * OutPointEval.cc:   Evaluation routines for OutPointArray
 * OutPointParam.cc:  Traversing the parameter space of OutPointArray
 * (in Geom/Surf/Param)
 *
 * All operations are Phase II operations.
 *
 ************************************************************************/


// includes
#include "NuOutPoint.h"
#include "Arr.h"
class XglNuPatch;
class XglNuBasisBiBez;
class XglNuBasisBiPSym;
class XglNuBasisUni;
class XglNuBasisUniBez;
class XglNuBasisUniSym;
class XglNuStickyLines;
class XglNuSurfPrim;


// Pre-allocation
static const int XGL_NU_MAX_OP_ARRAY_DIM = 100; 


// Generic Array
ARRAY (XglNuOutPtArr, XglNuOutPoint,);

       

// Row or column of OutPoints. This is used for tessellating a patch

class XglNuOutPtRowCol : public XglNuOutPtArr {

 public:

      // Constructors
   
      XglNuOutPtRowCol();
      virtual ~XglNuOutPtRowCol();
      
      void set_dim (int dim_i)
	 { XglArr::set_dim (sizeof (XglNuOutPoint), dim_i);
	   start = 0; end = dim_i-1; };

      // Generic array functions
      ARRAY_MEMBER_FUNCTIONS (OutPointRowCol, XglNuOutPoint)
	  
      
      // Some of these are pure virtual (provided by derived classes)
      
      // Set the parameter space points of a row (in preparation for eval)
      virtual void set_param (int nsteps,             // # steps from 0 to 1
			      float iso_val = 0.,     // iso value of array
			      int start = -1, int end = -1) // start and end
							    // indices
	  = 0;

      // Evaluate and compute normals, given the bivariate
      // Bezier or power bases of the surface and its derivatives
      
      virtual void eval_pow (XglNuBasisBiPSym& pow_basis) = 0;
      
      virtual void compute_normals_pow (XglNuBasisBiPSym& deriv_u_pow,
					XglNuBasisBiPSym& deriv_v_pow) = 0;

      virtual void eval_bez (XglNuBasisBiBez& bez_basis) = 0;
      virtual void compute_normals_bez (XglNuBasisBiBez& deriv_u_bez,
					XglNuBasisBiBez& deriv_v_bez) = 0;


      // For special primitives (flat, cylinder, etc), simply set the
      // normal (after it has already been computed in a special way)
      virtual void set_normals (XglNuSurfPrim *surf_prim);

      
      // Given an array of upto 5 points, use midpoint subdivision to
      // evaluate a Bezier basis
      virtual void quick_decast (XglNuBasisUniBez& iso_basis, int numsteps);

      
      // Parameter space operations
      // Triangulate an adjacency strip. Assume THIS is the outer array
      
      virtual void adjacency_strip (XglNuOutPtRowCol *inner,   // inner array
				    Xgl_nu_uv_dir uv_dir,      // U or V dir
				    Xgl_boolean a_b_new_cw_flag, // which face?
				    Xgl_nu_edge_flag start_edge, // side edges
				    Xgl_nu_edge_flag end_edge,   //  of strip
				    Xgl_nu_edge_flag outer_edge, // row edges
				    Xgl_nu_edge_flag inner_edge);//  of strip

      virtual Xgl_nu_uv_dir uv_dir() = 0;
      
      
    protected:

      int start, end;              // Start and end indices
      int mid;                     // middle of entire row
      Xgl_boolean dim_is_odd;      // row has odd # points?
      
      float iso_val;               // Current U/V iso-value for points
      float step;                  // step size between adjacent points

      Xgl_boolean has_sticky;      // Has sticky lines crossing it?
      
      XglNuBasisUniSym *iso_pow_basis;    // These hold the equations of the 
      XglNuBasisUniSym *iso_pow_deriv_u;  // iso-curves using which points on
      XglNuBasisUniSym *iso_pow_deriv_v;  // the row/col are evaluated

#ifdef XGL_DBG_NURBS      
      friend ostream& operator<< (ostream&, XglNuOutPtRowCol&);
#endif /*XGL_DBG_NURBS*/
      
};




// 
// Horizontal row of OutPoints. Has some additional methods specific to rows
// 

class XglNuOutPtRow : public XglNuOutPtRowCol {
   
 public:
   
   XglNuOutPtRow() {};
   virtual ~XglNuOutPtRow();
   
   // Set the parameter space, given step size, start and end indices,
   // iso value of row, or sticky info
   
   virtual void set_param (int nsteps, float iso_val = 0.,
			   int start = -1, int end = -1);
   virtual void set_param (int nsteps, XglNuStickyLines& sticky,
			   float iso_val = 0.);
   virtual void set_v (float v1);
   
   virtual void set_limits (int start1, int end1);
   
   virtual void eval_pow (XglNuBasisBiPSym& pow_basis);
   
   virtual void compute_normals_pow (XglNuBasisBiPSym& deriv_u_pow,
				     XglNuBasisBiPSym& deriv_v_pow);
   
   void eval_bez (XglNuBasisBiBez& bez_basis);
   void compute_normals_bez (XglNuBasisBiBez& deriv_u_bez,
			     XglNuBasisBiBez& deriv_v_bez);
   
   // Using current iso-curves, evaluate points
   
   virtual void eval_row ();
   virtual void eval_point (XglNuOutPoint& out_pt);
   virtual void eval_range (int range_start, int range_end);
   
   virtual void compute_normals_row ();
   virtual void compute_normal_point (XglNuOutPoint& out_pt);
   virtual void compute_normals_range (int range_start, int range_end);
   
   
   
   // Param space triangulation routines
   
   virtual void send_quadmesh();
   virtual void send_tristrip (XglNuOutPtRow *bot_row);
   virtual void send_wireframe_row();
   virtual void send_wireframe_col_range (XglNuOutPtRow *other_row,
					  int wire_start, int wire_end);
   virtual void send_wireframe_col (XglNuOutPtRow *other_row);
   
   virtual Xgl_nu_uv_dir uv_dir();
   
 protected:
   
};




// 
// A Column of OutPoints
// 

class XglNuOutPtCol : public XglNuOutPtRowCol {

 public:
   
   XglNuOutPtCol() {};
   virtual ~XglNuOutPtCol();
   
   // Set the parameter space points of column
   
   virtual void set_param (int nsteps, float iso_val = 0.,
			   int start = -1, int end = -1);
   

   // Evaluate the column, given power or Bezier bases of surface
   // and derivatives
   
   virtual void eval_pow (XglNuBasisBiPSym& pow_basis);
   
   virtual void compute_normals_pow (XglNuBasisBiPSym& deriv_u_pow,
				     XglNuBasisBiPSym& deriv_v_pow);
   
   virtual void eval_bez (XglNuBasisBiBez& bez_basis);
   virtual void compute_normals_bez (XglNuBasisBiBez& deriv_u_bez,
				     XglNuBasisBiBez& deriv_v_bez);
   
   virtual Xgl_nu_uv_dir uv_dir();

   
 protected:
      
};


#endif  /* _XGLI_NUOUTPTARR_H */
