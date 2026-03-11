/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSCTX_H
#define _XGLI_NURBSCTX_H

#pragma ident	"@(#)NurbsCtx.h	1.17	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "xgli/Context3d.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/ViewGrp2dItf.h"
#include "Arr.h"
#include "NuGlobal.h"
#include "NuContext.h"
#include "NuStepSurf.h"
#include "Isqrt.h"
#include "NuStepAnal.h"
#include "NuStepCurve.h"
#include "NuBasis.h"

class XglTransform;
class XglNuPcPatch;
class XglNuPcSpan;

/*
 * Xgl Nurbs context class
 */


class XglSwpNurbsCtx : public XglNuContext {

 public:

   XglSwpNurbsCtx(XglContext* xctx);
   virtual ~XglSwpNurbsCtx();

   // Return the appropriate XGL context values

   // Is this a 3d context?
   virtual Xgl_boolean is_3d();

   // Is lighting going on?
   virtual Xgl_boolean do_lighting();

   // return cull mode: NONE, FRONT, or BACK
   virtual Xgl_surf_cull_mode inq_face_cull ();

   // True, if lighting is on and cullmode != NONE
   virtual Xgl_boolean do_face_cull();

   // Is face disting on?
   virtual Xgl_boolean do_face_disting();

   // Should edges be drawn?
   virtual Xgl_boolean do_edges();

   // TODO: add this function after data/texture mapping is defined in xgl.h
   virtual Xgl_boolean do_mapping();

   // TODO: add this function after hilight shading is defined in xgl.h
   virtual Xgl_boolean do_hilights();

   // Is silhouette edge on?
   virtual Xgl_boolean do_silh_edge();
   
   // This function is called for each piecepatch at each
   // view change
   virtual void init_tessellation (XglNuPcPatch *piecepatch);
   
   // This function is called for each piecepatch at each
   // view change
   virtual void init_tessellation ();
   
   // View stuff
   // These functions should access XGL view attributes and return 
   // appropriate values

   // Is model clipping going on?
   virtual Xgl_boolean inq_model_clipping();

   // Is view clipping going on?
   virtual Xgl_boolean inq_view_clipping();

   // Is view transform perspective?
   virtual Xgl_boolean is_perspective();

   // Is view canonical (view factorizable, model transform affine?)
   virtual Xgl_boolean is_canonical();

   // Is model transform isotropic?
   virtual Xgl_boolean is_isotropic();

   // Transform 3D point or vector from MC to LC and back

   virtual void trans_point_mc_to_lc (Xgl_pt_f3d& in_pt,
                                      Xgl_pt_f3d& out_pt);

   virtual void trans_vector_mc_to_lc (Xgl_pt_f3d& in_vec,
                                       Xgl_pt_f3d& out_vec);

   virtual void trans_point_lc_to_mc (Xgl_pt_f3d& in_pt,
                                      Xgl_pt_f3d& out_pt);

   virtual void trans_vector_lc_to_mc (Xgl_pt_f3d& in_vec,
                                       Xgl_pt_f3d& out_vec);

   // Matrices that are needed by the NURBS code
   virtual XglTransform *inq_EM();

   virtual XglTransform *inq_VM();

   virtual XglTransform *inq_CVM(); 

   virtual XglTransform *inq_CGQ_inv();

   virtual XglTransform *inq_DCinv();
   
   virtual XglTransform *inq_DVM();

   virtual XglTransform *inq_CVM_inv(); 

   // Transform a ctrl point by a transform

   virtual void trans_ctrl_pt_mc_to_lc (XglNuPoint& in_pt, XglNuPoint& out_pt);
 
   // Transform N ctrl points of an array, starting from the current
   // element (which are set for both arrays in the calling routine)
   virtual void trans_ctrl_pt_arr (XglTransform *transform,
                                   int num,
                                   XglNuBasis& in_arr,
                                   XglNuBasis& out_arr);

   // Special transform from MC to LC
   virtual void trans_ctrl_pt_arr_mc_to_lc (int num,
                                            XglNuBasis& in_arr,
                                            XglNuBasis& out_arr);

   // Components of GQE factorization
   virtual void inq_Gsc (float& sx, float& sy, float& sz);
   virtual void inq_Gtr (float& tx, float& ty);
   virtual void inq_Qelems (float& q0, float& q1);

   // Some other required view stuff
   virtual void inq_vdc_window (float& xmin, float& xmax, float& ymin,
				float& ymax, float& zmin, float& zmax);
   virtual void inq_vdc_window (float& xmin, float& xmax, float& ymin,
				float& ymax);
   virtual int inq_clip_flags();
	
   virtual void inq_model_planes (int &, Xgl_plane*&);

   virtual void inq_lc_eyepoint (Xgl_pt_f3d& lc_eyepoint);
   virtual void inq_mc_eyepoint (Xgl_pt_f3d& mc_eyepoint);

   virtual Xgl_boolean incr_silh_tess();

   virtual float inq_M_norm_inv();

   virtual float inq_V_norm_inv();

   virtual float cubic_root(float a, float b, float c);

   // Inquire and reset (to FALSE) view_changed flag
   virtual Xgl_boolean is_view_changed();
   virtual void reset_view_changed();

   // cached pointers from SwpCtx class

   XglContext* ctx;
   void* viewGrpItf;
   Xgl_boolean ctxIs3d;
   Xgl_boolean isMapped;
   Xgl_gcache_nurbs_mode gcmode;
   Xgl_boolean showtess;
   Xgl_boolean isLight;

};

#endif  /* _XGLI_NURBSCTX_H */
