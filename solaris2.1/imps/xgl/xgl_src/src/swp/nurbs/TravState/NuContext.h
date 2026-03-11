/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUCONTEXT_H
#define _XGLI_NUCONTEXT_H

#pragma ident	"@(#)NuContext.h	1.2	92/06/11 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuContext.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  2 14:21:56 1992 by Srikanth Subramaniam
 * Last Modified: Mon Mar 23 17:35:32 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/


//
// This class holds all the NURBS display state variables. These include the
// view and the various attributes
//

#include "NuGlobal.h"
#include "NuView.h"
class XglNuStepCurve;
class XglNuStepSurf;
class XglNuPcPatch;
class XglTransform;


class XglNuContext {

 public:

   XglNuContext();
   virtual ~XglNuContext();

   virtual void init_tessellation (XglNuPcPatch *piecepatch) = 0;
   virtual void init_tessellation () = 0;

   
   // Inquire attribute settings
   
   virtual Xgl_boolean do_lighting() = 0;
   virtual Xgl_boolean do_face_cull() = 0;
   virtual Xgl_surf_cull_mode inq_face_cull() = 0;
   virtual Xgl_boolean do_face_disting() = 0;
   virtual Xgl_boolean do_silh_edge() = 0;   // Draw silhoutte edges?
   virtual Xgl_boolean incr_silh_tess() = 0; // Increase silhouette tess?
   virtual Xgl_boolean do_hilights() = 0;
   virtual Xgl_boolean do_edges() = 0;    // edge ON, or int. style HOLLOW ?
   virtual Xgl_boolean do_mapping() = 0;  // data or texture mapping ?


   // Inquire view characteristics
   
   virtual Xgl_boolean inq_model_clipping() = 0;
   virtual Xgl_boolean inq_view_clipping() = 0;
   virtual Xgl_boolean is_perspective() = 0;
   virtual Xgl_boolean is_canonical() = 0;
   virtual Xgl_boolean is_isotropic() = 0;

   
   // Transform 3D point, or vector from MC to LC and back
   
   virtual void trans_point_mc_to_lc (Xgl_pt_f3d& in_pt,
				      Xgl_pt_f3d& out_pt) = 0;
   virtual void trans_vector_mc_to_lc (Xgl_pt_f3d& in_vec,
				       Xgl_pt_f3d& out_vec) = 0;
   virtual void trans_point_lc_to_mc (Xgl_pt_f3d& in_pt,
				      Xgl_pt_f3d& out_pt) = 0;
   virtual void trans_vector_lc_to_mc (Xgl_pt_f3d& in_vec,
				       Xgl_pt_f3d& out_vec) = 0;

   // Transform ctrl pt from MC to LC.
   // The global XglNuPoint::dim & rat apply to both in and out.
   
   virtual void trans_ctrl_pt_mc_to_lc (XglNuPoint& in_pt,
					XglNuPoint& out_pt) = 0;
   
   
   // Inquire view component matrices
   virtual XglTransform *inq_EM() = 0;
   virtual XglTransform *inq_VM() = 0;
   virtual XglTransform *inq_CVM() = 0;
   virtual XglTransform *inq_CGQ_inv() = 0;
   virtual XglTransform *inq_CVM_inv() = 0;

   // For 2d curves only
   virtual XglTransform *inq_DCinv() = 0;
   virtual XglTransform *inq_DVM() = 0;


   // Transform N ctrl points of an array, starting from the current
   // element (which are set for both arrays in the calling routine)
   virtual void trans_ctrl_pt_arr (XglTransform *transform,
				   int num,
				   XglNuBasis& in_arr,
				   XglNuBasis& out_arr) = 0;
   
   // Special transform from MC to LC
   virtual void trans_ctrl_pt_arr_mc_to_lc (int num,
				            XglNuBasis& in_arr,
				            XglNuBasis& out_arr) = 0;
   
   // Inquire some view parameters
   
   virtual float inq_M_norm_inv () = 0;
   virtual float inq_V_norm_inv () = 0;   // used for 2D norms only
   
   virtual void inq_Gsc (float& sx, float& sy, float& sz) = 0;
   virtual void inq_Gtr (float& tx, float& ty) = 0;
   virtual void inq_Qelems (float& q0, float& q1) = 0;
   virtual void inq_vdc_window (float& xmin, float& xmax, float& ymin,
				float& ymax, float& zmin, float& zmax) = 0;
   virtual int inq_clip_flags() = 0;
   virtual void inq_model_planes (int& plane_num, Xgl_plane *& planes) = 0;

   // Inquire and reset (to FALSE) view_changed flag
   virtual Xgl_boolean is_view_changed () = 0;
   virtual void reset_view_changed () = 0;

   // Get the LC and MC eyepoints or directions
   virtual void inq_lc_eyepoint (Xgl_pt_f3d& lc_pt_or_dir) = 0;
   virtual void inq_mc_eyepoint (Xgl_pt_f3d& mc_pt_or_dir) = 0;
				 
   // Is this a 2d or 3d context?
   virtual Xgl_boolean is_3d() = 0;
				 
   // Compute largest cubic root (for norm computations)
   virtual float cubic_root (float a, float b, float c) = 0;

   // Do we need to compute the normals
   Xgl_boolean do_normals ();

   // Do silhouettes?
   Xgl_boolean do_silh ();

   // Inquire/set gcache mode
   void set_gc_mode (Xgl_nu_gcache_mode gc_mode1) { gc_mode = gc_mode1; }
   Xgl_nu_gcache_mode inq_gc_mode()               { return gc_mode;     }
   
       
   // Components
   
   XglNuView *nurbsview;              // View
   
   XglNuStepCurve *step_anal_curve;   // step size criteria for curves
   XglNuStepSurf *step_anal_surf;     // step size criteria for surfaces

   
 protected:

   Xgl_nu_gcache_mode gc_mode;

};



// More readable code
#define CONTEXT (XglNuGlobal::context)

#endif  /* _XGLI_NUCONTEXT_H */
