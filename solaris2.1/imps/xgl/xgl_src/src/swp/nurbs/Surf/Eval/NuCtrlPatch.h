/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUCTRLPATCH_H
#define _XGLI_NUCTRLPATCH_H

#pragma ident	"@(#)NuCtrlPatch.h	1.15	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuCtrlPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri May 31 13:39:14 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 24 16:38:21 1992 by Srikanth Subramaniam
 *
 * This class is a component of the XglNuPatch class. It operates on
 * control points of a Bezier patch.
 *
 * The compilation of control points is done by its component
 * class, CtrlPatchCompile
 * In Phase I, step size determination and subdivision is performed
 * In Phase II, the param space traversal classes send messages to this
 * class to evaluate the actual surface
 *
 * CtrlPatch.cc:     Contruction and Phase I
 * CtrlPatchTess.cc: Phase II
 *
 ************************************************************************/

// includes

#include "NuPatch.h"
class XglNuSurfPrim;
class XglNuBasisBiBez;
class XglNuBasisBiPSym;
class XglIntArr;
class XglNuCtrlCompile;
class XglNuStepSurf;
class XglNuPoint;
class XglNuOutPoint;
class XglNuOutPtRow;
class XglNuOutPtRowCol;
class XglNuCtrlDegen;


class XglNuCtrlPatch {

 public:

   // constructors
   XglNuCtrlPatch(XglNuPatch *parent);
   virtual ~XglNuCtrlPatch();

   
   // Compile: control points
   virtual void compile ();

   // Compile: evaluate a point and normal in MC
   virtual void mc_init_tessellation ();
   virtual void mc_eval (XglNuOutPoint& out_pt);

   
   // Phase I: Transform the control points and get the # steps
   
   virtual Xgl_boolean pipeline (XglNuCtrlPatch *left_patch,       // neighbors
				 XglNuCtrlPatch *bottom_patch,
				 int& u_nsteps, int& v_nsteps,     // # steps
				 float& u_steplen, float& v_steplen, // step
  				                            // (could be > 1)
				 Xgl_boolean& do_subdiv);   // Should it be
                                                            // subdivided?

   // Phase I: subdivide patch into four
   virtual void subdivide (XglNuCtrlPatch *botleft, XglNuCtrlPatch *topleft,
			   XglNuCtrlPatch *topright, XglNuCtrlPatch *botright);

   // Phase II: prepare for tessellation
   virtual void init_tessellation (Xgl_boolean is_1X1, Xgl_boolean is_small,
				   Xgl_boolean init_norm_also = TRUE);
   virtual void init_tessellation_norm (Xgl_boolean is_1X1,
					Xgl_boolean is_small);
   
   // Phase II: evaluate OutPoints

   void eval (XglNuOutPtRowCol *out_pts);           // a whole row
   void eval (XglNuOutPoint& out_pt);               // a stand-alone point
   void eval (XglNuOutPtRow *out_pt_row,            // point on a row
	      XglNuOutPoint& out_pt);               //  which knows its eqn
   void eval_pt_only (XglNuOutPoint& out_pt);       // evaluate point only

   void eval_from_mc (XglNuOutPoint& mc_out_pt,
		      XglNuOutPoint& lc_out_pt);    // MC -> LC
   void mc_eval_from_lc (XglNuOutPoint& lc_out_pt,
			 XglNuOutPoint& mc_out_pt); // LC -> MC

   
   // Phase II: compute midpoint of patch (for small patches with
   // adjacency)
   void eval_midpoint (int u_nsteps, int v_nsteps, XglNuOutPoint& midp);

   // Phase II: special case of 1X1 patches. return the corners
   void eval_1X1 (XglNuOutPoint *outpoints);

   // Phase II: special case of 1X1 or combined patches. Evaluate a corner
   void eval_corner (XglNuPoint& corner, XglNuPoint& pt1, XglNuPoint& pt2, 
		     XglNuOutPoint& outp);

   // Set the special surface info from the PiecePatch
   void set_surf_prim (XglNuSurfPrim *surf_prim1)
       { surf_prim = surf_prim1; };
    
   // Set CC and LC ctrl pointers
   void set_cc_lc_ctrl (XglNuBasisBiBez *cc_ctrl1, XglNuBasisBiBez *lc_ctrl1)
       { cc_ctrl = cc_ctrl1; lc_ctrl = lc_ctrl1; };

   // Compilation components
   XglNuCtrlCompile *ctrl_compile;

   // Set view flags
   void set_viewflags (unsigned int view_flags1)
       { view_flags = view_flags1; };

   
   // Inquire functions
   
   XglNuBasisBiBez *inq_lc_ctrl()     { return lc_ctrl; }
   XglNuBasisBiBez *inq_cc_ctrl()     { return cc_ctrl; }
   XglIntArr *inq_clipvec()           { return clip_bitvec; }
   unsigned int inq_viewflags()       { return view_flags; }
   Xgl_nu_patch_tp inq_type()         { return parent->inq_type(); }
   Xgl_boolean inq_lc_transformed()   { return is_lc_transformed; }
   Xgl_boolean inq_cc_transformed()   { return is_cc_transformed; }
   Xgl_boolean has_degeneracy ()      { return (degen != NULL); }
   Xgl_boolean do_normals ()          { return do_normals_flag; }
   XglNuCtrlDegen *inq_degen()        { return degen; }
   XglNuSurfPrim *inq_surf_prim()     { return surf_prim; }
   XglNuBasisBiBez *inq_comb_ctrl ();

   void inq_pow_bases (XglNuBasisBiPSym *& ctrl,
		       XglNuBasisBiPSym *& deriv_u,
		       XglNuBasisBiPSym *& deriv_v)
       { ctrl = ctrl_pow; deriv_u = deriv_u_pow; deriv_v = deriv_v_pow; }

   // Initialize clip vector
   static void init_clipvec (int dim);     
   
   
 protected:

   // Phase I: transform the control points to lighting coordinates
   void lc_transform ();

   // Phase I: Is the patch completely off-screen?
   // Xgl_boolean check_clipped ();

   XglNuPatch *parent;		             // ptr to parent Patch
   
   XglNuBasisBiBez *lc_ctrl;                 // LC control points
   XglNuBasisBiBez *cc_ctrl;                 // CC control points
   Xgl_boolean is_lc_transformed;            // Have points been transformed?
   Xgl_boolean is_cc_transformed;            // Have points been transformed?

   unsigned int view_flags;                  // View flag hints
   Xgl_boolean do_normals_flag;              // Should normals be done?
   
   XglNuSurfPrim *surf_prim;                 // Is this special surface?

   Xgl_boolean eval_bezier;		 // Evaluate in Bezier basis ?
					 // (small or high degree patch)
   Xgl_boolean deriv_bezier;		 // Compute derivs in Bezier basis ?
   Xgl_boolean is_1X1;

   XglNuCtrlDegen *degen;               // If patch has degeneracies, this
                                         // object is non-NULL and holds info
   
   // These are temporary variables
   
   static XglIntArr *clip_bitvec;         // ctrl points clipped out?
   
   static XglNuBasisBiPSym *ctrl_pow;      // LC power basis
   static XglNuBasisBiPSym *deriv_u_pow;   // derivatives in power basis
   static XglNuBasisBiPSym *deriv_v_pow;

   static XglNuBasisBiBez *deriv_u;       // derivatives in Bezier basis
   static XglNuBasisBiBez *deriv_v;

   friend class XglNuDevice;
};


#endif  /* _XGLI_NUCTRLPATCH_H */
