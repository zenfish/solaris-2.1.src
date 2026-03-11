/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUOUTPOINT_H
#define _XGLI_NUOUTPOINT_H

#pragma ident	"@(#)NuOutPoint.h	1.13	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuOutPoint.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Dec 14 13:40:19 1992 by Srikanth Subramaniam
 * Last Modified: Mon Mar 23 17:25:49 1992 by Srikanth Subramaniam
 *
 * This class represents an Output point. This consists of
 *    (1) a 2D parameter space point
 *    (2) a 3D object-space point
 *    (3) a 3D object-space normal (if lighting)
 *
 * During tessellation, evaluation and rendering are done in two different
 * steps, because the same evaluated point may be sent more than once during
 * triangulation.
 *
 * The evaluation of an XglNuOutPoint is usually done for a whole row
 * The XglNuOutPoint is also capable of computing itself directly using exact
 * evaluation or using linear or bilinear interpolation.
 *
 ************************************************************************/

// includes

#include "NuGeomUtil.h"
class XglNuBasisBiBez;
class XglNuBasisBiPSym;
class XglNuPatch;



class XglNuOutPoint {

   public:

      // constructors
      XglNuOutPoint ();
      XglNuOutPoint (Xgl_pt_f2d& param_pt, Xgl_pt_f3d& tess_pt,
		     Xgl_pt_f3d& normal,
		     Xgl_boolean normal_is_invalid = FALSE,
		     float norm_dot_viewdir = -10.0);
      

      // Evaluation methods

      // Given a single (U,V) point, and the equations of surface and
      // derivatives (in power or Bezier basis), evaluate and compute
      // normals

      void eval (XglNuBasisBiBez& basis);              
      void compute_normal (XglNuBasisBiBez& deriv_u,
			   XglNuBasisBiBez& deriv_v);

      void eval (XglNuBasisBiPSym& basis);
      void compute_normal (XglNuBasisBiPSym& deriv_u_pow,
			   XglNuBasisBiPSym& deriv_v_pow);

      // Given the 3D evaluations of the derivative surfaces,
      // compute normal
      void compute_normal (Xgl_pt_f3d& du_pt, Xgl_pt_f3d& dv_pt);
      void set_normal (Xgl_pt_f3d& normal);
      void set_invalid_normal (Xgl_pt_f3d& normal,
			       Xgl_boolean normal_is_invalid);

      // Compute the dot product of the normal and view direction
      float compute_norm_dot_viewdir (Xgl_pt_f3d& viewdir);

      // Linear and Bilinear interpolation
      
      void linear_interp_u ( Xgl_pt_f2d& param_pt1,
			     XglNuOutPoint& out0, XglNuOutPoint& out0 );

      void linear_interp_v ( Xgl_pt_f2d& param_pt1,
			     XglNuOutPoint& out0, XglNuOutPoint& out1 );

      void bilinear_interp ( Xgl_pt_f2d& param_pt1,
			     XglNuOutPoint& out00, XglNuOutPoint& out01,
			     XglNuOutPoint& out10, XglNuOutPoint& out11 );

      
      // Send down to triangulation
     
      void send (Xgl_nu_gts_op gts_op,		     // sendA or sendB
		 Xgl_nu_edge_flag edge_flag = XGL_NU_EDGE_INTERNAL,
		                                     // Edge flags bet. this &
		 Xgl_nu_edge_flag other_edge_flag =  // 1. one it's replacing
		    XGL_NU_EDGE_INTERNAL);           // 2. one it's not 
      
      void send_quadmesh();			     // Send point to QuadMesh


      // Inquire and Set
      
      Xgl_pt_f2d& inq_param_pt()        { return param_pt; };
      Xgl_pt_f3d& inq_tess_pt()         { return tess_pt; };
      Xgl_pt_f3d& inq_normal()          { return normal; };
      float inq_norm_dot_viewdir()      { return norm_dot_viewdir; }
      Xgl_boolean inq_normal_invalid()  { return normal_is_invalid; };
      
      float& inq_u()        { return param_pt.x; };
      float& inq_v()        { return param_pt.y; };

      // Inquire the current patch
      static XglNuPatch *inq_patch () { return patch; };

      void set_param(float u, float v) { param_pt.x = u; param_pt.y = v; };
      void set_param(Xgl_pt_f2d& param_pt1)  { param_pt = param_pt1; };
      void set_tess(Xgl_pt_f3d& tess_pt1)  { tess_pt = tess_pt1; };
      

      // Say (or unsay) that there is a patch degeneracy. In that case,
      // computed normal may be invalid (so have to set it to facet normal)
      static void set_degen (Xgl_boolean flag)  { degen_flag = flag; }
      static Xgl_boolean inq_degen ()           { return degen_flag; }

      // Set the current patch being processed
      static void set_patch (XglNuPatch *patch1) { patch = patch1; }

      
   protected:

      void linear_interp (float t, XglNuOutPoint& out0, XglNuOutPoint& out1);
      
      Xgl_pt_f2d 	param_pt;		  // Param space point
      Xgl_pt_f3d 	tess_pt;		  // Object space point
      Xgl_pt_f3d	normal;			  // Object space normal

      float             norm_dot_viewdir;         // Scalar product of normal
                                                  // and view direction
      
      Xgl_boolean   normal_is_invalid;            // Could not compute normal

      Xgl_boolean   is_sticky;			  // In a row of OutPoints
						  // this one may be part of
						  // of a sticky column

      static Xgl_boolean degen_flag;              // If set, computed
                                                  // normal may not be valid

      static XglNuPatch *patch;                   // current patch
      
      
      
      friend class XglNuOutPtRowCol;		  // Very sociable class :-)
      friend class XglNuOutPtCol;
      friend class XglNuOutPtRow;
      friend class XglNuTVRow;

#ifdef XGL_DBG_NURBS      
      friend ostream& operator<< (ostream&, XglNuOutPoint&);
#endif XGL_DBG_NURBS
      
};


#endif  /* _XGLI_NUOUTPOINT_H */
