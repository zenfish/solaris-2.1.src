/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUCTRLCOMPILE_H
#define _XGLI_NUCTRLCOMPILE_H

#pragma ident	"@(#)NuCtrlCompile.h	1.9	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuCtrlCompile.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 17:35:20 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb  5 13:40:33 1992 by Leon Shirman
 *
 * This performs compilation of control points of a Bezier patch. It is
 * a component class of CtrlPatch.
 *
 * Files:
 * CtrlPatchCompile.cc: implementation
 * FlatPatch.cc:        flatness detection 
 * DegenPatch.cc:       Degeneracy detection
 *
 ************************************************************************/

#include "NuGeomUtil.h"
class XglNuPoint;
class XglNuSurfPrim;
class XglNuBasisBiBez;
class XglNuCtrlDegen;


class XglNuCtrlCompile {

 public:

   // constructors
   XglNuCtrlCompile();
   virtual ~XglNuCtrlCompile();

   // Compile stage: Set and get
   void set_order (int dim, Xgl_nu_rat rat, int u_order, int v_order);
   void set_point (const int u_index, const int v_index,
		   const XglNuPoint& point);

   // Compile the information (compute deriv bounds, check flatness, etc)
   void compile (XglNuSurfPrim *& surf_prim,  // special surface normal comp.
		 XglNuCtrlDegen *& degen);  // degeneracy (these 2 may be NULL)

   
   // Inquire
   XglNuBasisBiBez *inq_mc_ctrl() { return mc_ctrl; };
   void inq_deriv_bounds (float &du, float& dv)
       { du = deriv_u_bound; dv = deriv_v_bound; }
   void inq_deriv_bounds (float& du, float& dv,
			  float& duu, float& dvv, float& duv)
       { du = deriv_u_bound; dv = deriv_v_bound;
	 duu = deriv_uu_bound; dvv = deriv_vv_bound;
	 duv = deriv_uv_bound; }
   void set_deriv_bounds (XglNuCtrlCompile *other);

   Xgl_nu_normal_cone *inq_normal_cone() { return normal_cone; };

   // Set and inquire disjoint status
   void set_disjoint_u () { is_disjoint_u = TRUE; };  
   void set_disjoint_v () { is_disjoint_v = TRUE; };  
   Xgl_boolean inq_disjoint_u () { return is_disjoint_u; };
   Xgl_boolean inq_disjoint_v () { return is_disjoint_v; };

   // Compute and inquire patch extent in MC (for zero comparisons)
   void compute_extent ();
   float inq_extent () { return extent; };
   
 protected:

   // Check whether patch is flat, and has straight boundaries
   void check_flatness (XglNuSurfPrim *& surf_prim);
   void check_straight_bnd ();

  // Compute the derivative bounds
   void compute_deriv_bounds();

   // Compute the normal cone
   void compute_normal_cone (XglNuSurfPrim *surf_prim);
   
   XglNuBasisBiBez *mc_ctrl;            // MC control points

   float deriv_u_bound;                 // derivative bounds
   float deriv_v_bound; 
   float deriv_uu_bound; 
   float deriv_vv_bound; 
   float deriv_uv_bound; 

   Xgl_boolean is_disjoint_u;            // Is the patch dijoint
                                         // from the next
   Xgl_boolean is_disjoint_v;            // (increasing u and v)

   float extent;                         // Maximum dimension in X, Y, or Z

   Xgl_nu_normal_cone *normal_cone;      // For patch face determination

   // Temp variables
   static XglNuBasisBiBez *normal_deriv_u, *normal_deriv_v;

};

#endif  /* _XGLI_NUCTRLCOMPILE_H */
