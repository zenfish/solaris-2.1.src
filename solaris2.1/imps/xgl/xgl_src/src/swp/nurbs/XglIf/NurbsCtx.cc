/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsCtx.cc	1.24	92/10/27 SMI"	/* SOURCE	*/


#include "NurbsCtx.h"
#include "xgli/utils.h"
#include "xgli/Raster.h"
#include "xgli/ApiObject.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/Transform.h"
#include "NuIsoParam.h"
#include "NuPcPatch.h"
#include <math.h>

static inline float
max (float a, float b)
{
   return (a > b) ? a : b;
}

static inline Xgl_boolean is_zero (float val, float eps)
{
   return ( XGLI_FABS (val) < eps );
};
#define PI23 2.094395                               // 2 PI / 3

XglSwpNurbsCtx::XglSwpNurbsCtx(XglContext* xctx)
{
    ctx = xctx;
}

XglSwpNurbsCtx::~XglSwpNurbsCtx() {}

Xgl_boolean XglSwpNurbsCtx::is_3d() 
{ return ctxIs3d; }

Xgl_surf_cull_mode XglSwpNurbsCtx::inq_face_cull ()
{ return ((XglContext3d*)ctx)->getSurfFaceCull(); }

Xgl_boolean XglSwpNurbsCtx::do_face_disting()
{ return ((XglContext3d*)ctx)->getSurfFaceDistinguish(); }

Xgl_boolean XglSwpNurbsCtx::do_edges()
{ return ((XglContext*)ctx)->getSurfEdgeFlag(); }

Xgl_boolean XglSwpNurbsCtx::do_mapping() 
{ return isMapped; }

Xgl_boolean XglSwpNurbsCtx::do_hilights() 
{ return FALSE; }

Xgl_boolean XglSwpNurbsCtx::do_silh_edge()
{ return ((XglContext3d*)ctx)->getSurfSilhouetteEdgeFlag();}

XglTransform* XglSwpNurbsCtx::inq_VM()
{ return (XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getMcToVdc());}

XglTransform* XglSwpNurbsCtx::inq_CGQ_inv()
{ return (XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getCcToLc());}

XglTransform* XglSwpNurbsCtx::inq_DCinv() 
{ return (XglTransform*)(((XglViewGrp2dItf*)viewGrpItf)->getCcToDc());}

XglTransform* XglSwpNurbsCtx::inq_DVM() 
{ return (XglTransform*)(((XglViewGrp2dItf*)viewGrpItf)->getMcToDc());}

void XglSwpNurbsCtx::inq_lc_eyepoint (Xgl_pt_f3d& lc_eyepoint)
{ 
    Xgl_pt_d3d double_eyepoint = ((XglViewGrp3dItf*)viewGrpItf)->getEyeLc(); 
    lc_eyepoint.x = double_eyepoint.x;
    lc_eyepoint.y = double_eyepoint.y;
    lc_eyepoint.z = double_eyepoint.z;
}

void XglSwpNurbsCtx::inq_mc_eyepoint (Xgl_pt_f3d& mc_eyepoint)
{ 
    Xgl_pt_d3d double_eyepoint = ((XglViewGrp3dItf*)viewGrpItf)->getEyeMc(); 
    mc_eyepoint.x = double_eyepoint.x;
    mc_eyepoint.y = double_eyepoint.y;
    mc_eyepoint.z = double_eyepoint.z;
}

Xgl_boolean XglSwpNurbsCtx::incr_silh_tess() 
{ 
    return (((XglContext*) ctx)->getNurbsSurfParamStyle() & 
		XGL_SURF_INCR_SILHOUETTE_TESS); 
}

float XglSwpNurbsCtx::inq_M_norm_inv() 
{ 
    if(ctxIs3d)
        return (float)(((XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getMcToWc()))->getNormInverse());
    else
        return (float)(((XglTransform*)(((XglViewGrp2dItf*)viewGrpItf)->getMcToWc()))->getNormInverse());
}

float XglSwpNurbsCtx::inq_V_norm_inv()
{ 
    if(ctxIs3d)
        return (float)(((XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getWcToVdc()))->getNormInverse());
    else
        return (float)(((XglTransform*)(((XglViewGrp2dItf*)viewGrpItf)->getWcToVdc()))->getNormInverse());
}

void XglSwpNurbsCtx::init_tessellation(XglNuPcPatch *piecepatch)
{
    Xgl_obj_type type;
    Xgl_nu_iso_param isoparam_data;

    XglDevice* dev = ((XglContext*)ctx)->getDevice();
    if ((type = dev->getObjType()) == XGL_WIN_RAS || type == XGL_MEM_RAS){
        Xgl_usgn32 w = ((XglRaster*)dev) -> getWidth();
        Xgl_usgn32 h = ((XglRaster*)dev) -> getHeight();
	Xgl_bounds_d3d vdcWin = ((XglContext3d*)ctx)->getVdcWindow();
	float vdc_min = (float)XGLI_MIN((vdcWin.xmax - vdcWin.xmin), 
					(vdcWin.ymax - vdcWin.ymin));
	vdc_min = (float)XGLI_MIN((double)vdc_min, 
						(vdcWin.zmax - vdcWin.zmin));
	float dc_max = XGLI_MAX((int)w, (int)h);
 
        step_anal_surf->init(
		(int)(((XglContext*)ctx)->getMinTessellation()), 
		(int)(((XglContext*)ctx)->getMaxTessellation()), 
		vdc_min, dc_max, (Xgl_curve_approx)
		   (((XglContext*)ctx)->getNurbsSurfApprox()), 
                ((XglContext*)ctx)->getNurbsSurfApproxValueU(), 
		((XglContext*)ctx)->getNurbsSurfApproxValueV());
	int iso_u, iso_v;
	iso_u = (int)(((XglContext*) ctx)->getNurbsSurfIsoCurveUNum());
	iso_v = (int)(((XglContext*) ctx)->getNurbsSurfIsoCurveVNum());
	if(!(((XglContext*)ctx)->getNurbsSurfParamStyle() & XGL_SURF_ISO_CURVES)
	   || (iso_u == 0) && (iso_v == 0)) {
            piecepatch->set_iso_param(NULL);
	}
	else{
            isoparam_data.type = ((XglContext*)
		ctx)->getNurbsSurfIsoCurvePlacement();
            isoparam_data.u_num = iso_u;
            isoparam_data.v_num = iso_v;
            piecepatch->set_iso_param(&isoparam_data);
	}
	showtess = (((XglContext*)ctx)->getNurbsSurfParamStyle() & XGL_SURF_SHOW_TESSELLATION);
 
    }
    else{
	// TODO: error, wrong device type
    }
}


void XglSwpNurbsCtx::init_tessellation()
{
    float vdc_min, dc_max;
    Xgl_obj_type type;
    Xgl_bounds_d2d vdcWin2d;
    Xgl_bounds_d3d vdcWin3d;

    XglDevice* dev = ctx->getDevice();
    if ((type = dev->getObjType()) == XGL_WIN_RAS || type == XGL_MEM_RAS){
        Xgl_usgn32 w = ((XglRaster*)dev) -> getWidth();
        Xgl_usgn32 h = ((XglRaster*)dev) -> getHeight();
        type = ((XglObject*)ctx)->getObjType();
        switch(type) {
            case XGL_2D_CTX:
                vdcWin2d = ((XglContext2d*)ctx)->getVdcWindow();
                vdc_min = (float)XGLI_MIN((vdcWin2d.xmax - vdcWin2d.xmin),
                                          (vdcWin2d.ymax - vdcWin2d.ymin));
                break;
            case XGL_3D_CTX:
                vdcWin3d = ((XglContext3d*)ctx)->getVdcWindow();
                vdc_min = (float)XGLI_MIN((vdcWin3d.xmax - vdcWin3d.xmin),
                                          (vdcWin3d.ymax - vdcWin3d.ymin));
                vdc_min = (float)XGLI_MIN((double)vdc_min,
                                        (vdcWin3d.zmax - vdcWin3d.zmin));
                break;
        }
        dc_max = XGLI_MAX((int)w, (int)h);
         
        step_anal_curve->init(
                (int)(ctx->getMinTessellation()),
                (int)(ctx->getMaxTessellation()),
                vdc_min, dc_max,
                ctx->getNurbsCurveApprox(),
                ctx->getNurbsCurveApproxValue());
    }
    else{
        // TODO: error, wrong device type
    }
}

Xgl_boolean XglSwpNurbsCtx::do_lighting()
{
    return isLight;
}

Xgl_boolean XglSwpNurbsCtx::do_face_cull()
{
    if(((XglContext3d*)ctx)->getSurfFaceCull() != XGL_CULL_OFF)
	return TRUE;
    else
        return FALSE;
}

void XglSwpNurbsCtx::inq_vdc_window (float& xmin, float& xmax, float& ymin,
                                float& ymax, float& zmin, float& zmax)
{ 
    Xgl_bounds_d3d vdcwin;

    vdcwin = ((XglContext3d*)ctx)->getVdcWindow();
    xmin = (float)vdcwin.xmin;
    ymin = (float)vdcwin.ymin;
    zmin = (float)vdcwin.zmin;
    xmax = (float)vdcwin.xmax;
    ymax = (float)vdcwin.ymax;
    zmax = (float)vdcwin.zmax;
}

void XglSwpNurbsCtx::inq_vdc_window (float& xmin, float& xmax, float& ymin,
                                float& ymax)
{ 
    Xgl_bounds_d2d vdcwin;

    vdcwin = ((XglContext2d*)ctx)->getVdcWindow();
    xmin = (float)vdcwin.xmin;
    ymin = (float)vdcwin.ymin;
    xmax = (float)vdcwin.xmax;
    ymax = (float)vdcwin.ymax;
}

void XglSwpNurbsCtx::inq_Gsc(float& sx, float& sy, float& sz)
{
   XglTransform* trans = ((XglViewGrp3dItf*)viewGrpItf)->getIcToVdc();
   const Xgli_matrix_f4x4* m = (Xgli_matrix_f4x4*)trans->getMatrix();
   sx = (*m)[0][0];
   sy = (*m)[1][1];
   sz = (*m)[2][2];
}

void XglSwpNurbsCtx::inq_Gtr(float& tx, float& ty)
{
   XglTransform* trans = ((XglViewGrp3dItf*)viewGrpItf)->getIcToVdc();
   const Xgli_matrix_f4x4* m = (Xgli_matrix_f4x4*)trans->getMatrix();
   tx = (*m)[3][0]; 
   ty = (*m)[3][1]; 
}

void XglSwpNurbsCtx::inq_Qelems(float& q0, float& q1)
{
   XglTransform* trans = ((XglViewGrp3dItf*)viewGrpItf)->getLcToIc();
   const Xgli_matrix_f4x4* m = (Xgli_matrix_f4x4*)trans->getMatrix();
   if(((XglViewGrp3dItf*)viewGrpItf)->getParallelProj()) {
       q0 = (*m)[2][0]; 
       q1 = (*m)[2][1]; 
   }
   else
       q0 = (*m)[2][3];
}

Xgl_boolean XglSwpNurbsCtx::is_isotropic()
{
   XglTransform* trans = ((XglViewGrp3dItf*)viewGrpItf)->getMcToWc();
   return(trans->getMemberRecord() & XGL_TRANS_MEMBER_ANGLE_PRESERV);
}

void XglSwpNurbsCtx::trans_point_mc_to_lc (Xgl_pt_f3d& in_pt, 
							Xgl_pt_f3d& out_pt)
{
    XglTransform* mctolc;
    Xgli_pt in; 
    Xgli_pt out;

    if(gc_mode != XGL_NU_GCACHE_DYNAMIC && gc_mode != XGL_NU_GCACHE_NONE) {
	out_pt = in_pt;
    }
    else {
        mctolc = ((XglViewGrp3dItf*)viewGrpItf)->getMcToLc();
        in.pt_type = XGL_PT_F3D;
        in.pt.f3d = &in_pt;
        out.pt_type = XGL_PT_F3D;
        out.pt.f3d = &out_pt;

        mctolc->transPt(&in, &out);
    }
    
};


void XglSwpNurbsCtx::trans_point_lc_to_mc (Xgl_pt_f3d& in_pt, 
							Xgl_pt_f3d& out_pt)
{
    XglTransform* lctomc;
    Xgli_pt in; 
    Xgli_pt out; 
 
    if(gc_mode != XGL_NU_GCACHE_DYNAMIC && gc_mode != XGL_NU_GCACHE_NONE) {
        out_pt = in_pt;
    }
    else {
        lctomc = ((XglViewGrp3dItf*)viewGrpItf)->getLcToMc();
        in.pt_type = XGL_PT_F3D; 
        in.pt.f3d = &in_pt;
        out.pt_type = XGL_PT_F3D;
        out.pt.f3d = &out_pt;
 
        lctomc->transPt(&in, &out);
    } 
}; 


void XglSwpNurbsCtx::trans_vector_mc_to_lc (Xgl_pt_f3d& in_vec, 
							Xgl_pt_f3d& out_vec)
{
    XglTransform* mctolc;
 
    if(gc_mode != XGL_NU_GCACHE_DYNAMIC && gc_mode != XGL_NU_GCACHE_NONE) {
	out_vec = in_vec;
    }
    else {
        mctolc = ((XglViewGrp3dItf*)viewGrpItf)->getMcToLc();
        mctolc->transNormal(&in_vec, &out_vec);
    }
    
}; 

void XglSwpNurbsCtx::trans_vector_lc_to_mc (Xgl_pt_f3d& in_vec, 
							Xgl_pt_f3d& out_vec) 
{ 
    XglTransform* lctomc; 
  
    if(gc_mode != XGL_NU_GCACHE_DYNAMIC && gc_mode != XGL_NU_GCACHE_NONE) {
	out_vec = in_vec;
    }
    else {
        lctomc = ((XglViewGrp3dItf*)viewGrpItf)->getLcToMc();
        lctomc->transNormal(&in_vec, &out_vec); 
    }
};  

void XglSwpNurbsCtx::trans_ctrl_pt_mc_to_lc (XglNuPoint& in_pt, XglNuPoint& out_pt)
{
    Xgli_pt in; 
    Xgli_pt out;
    XglTransform* transform = ((XglViewGrp3dItf*)viewGrpItf)->getMcToLc();
    Xgl_nu_rat rat = XglNuPoint::inq_rat();
    float* outcoord = out_pt.inq_coords();
    float* incoord = in_pt.inq_coords();

    if(gc_mode != XGL_NU_GCACHE_DYNAMIC && gc_mode != XGL_NU_GCACHE_NONE) {
	int i;
        if(rat) {
	    for(i = 0; i < 4; i++)
		*outcoord++ = *incoord++;
	}
	else {
	    for(i = 0; i < 3; i++)
		*outcoord++ = *incoord++;
	}
    }
    else {
        if(rat) {
	    in.pt_type = XGL_PT_F3H;
	    in.pt.f3h = (Xgl_pt_f3h*)incoord;
	    out.pt_type = XGL_PT_F3H;
	    out.pt.f3h = (Xgl_pt_f3h*)outcoord;
            transform->transPt(&in, &out);
        }
        else {
            in.pt_type = XGL_PT_F3D; 
            in.pt.f3d = (Xgl_pt_f3d*)incoord;
            out.pt_type = XGL_PT_F3D; 
            out.pt.f3d = (Xgl_pt_f3d*)outcoord;
            transform->transPt(&in, &out);
 	}
    }   
}

void XglSwpNurbsCtx::trans_ctrl_pt_arr (XglTransform *transform, int num,
    			XglNuBasis& in_arr, XglNuBasis& out_arr)
{
    Xgli_pt_list in, out;
    float* in_pts = in_arr().inq_coords();
    float* out_pts = out_arr().inq_coords();
    Xgl_nu_rat in_rat = in_arr.inq_rat(), out_rat = out_arr.inq_rat();
    int in_dim = in_arr.inq_pt_dim(), out_dim = out_arr.inq_pt_dim();
    Xgl_nu_rat rat = XglNuPoint::inq_rat(); 

    in.num_pts = num;
    out.num_pts = num;

    if(in_rat == XGL_NU_RATIONAL) { 
	if(in_dim == 4) {
            in.pt_type = XGL_PT_F3H; 
            in.pt.f3h = (Xgl_pt_f3h*)in_pts;
	}
	else {
	    in.pt_type = XGL_PT_F2H;
            in.pt.f2h = (Xgl_pt_f2h*)in_pts;
	}
    }
    else { 
	if(in_dim == 3) {
            in.pt_type = XGL_PT_F3D; 
            in.pt.f3d = (Xgl_pt_f3d*)in_pts;   
	}
	else {
            in.pt_type = XGL_PT_F2D; 
            in.pt.f2d = (Xgl_pt_f2d*)in_pts;   
        } 
    }    
    if(out_rat == XGL_NU_RATIONAL) {
        if(out_dim == 4) { 
            out.pt_type = XGL_PT_F3H;
            out.pt.f3h = (Xgl_pt_f3h*)out_pts;
        }  
        else { 
            out.pt_type = XGL_PT_F2H; 
            out.pt.f2h = (Xgl_pt_f2h*)out_pts; 
        } 
    }   
    else { 
        if(out_dim == 3) { 
            out.pt_type = XGL_PT_F3D; 
            out.pt.f3d = (Xgl_pt_f3d*)out_pts;   
        } 
        else { 
            out.pt_type = XGL_PT_F2D;  
            out.pt.f2d = (Xgl_pt_f2d*)out_pts;    
        }  
    }
    transform->transPtList(&in, &out);
}

float XglSwpNurbsCtx::cubic_root(float a, float b, float c)
{
   float r1, r2, r3;                   // roots

   float epsRt = XGLI_FABS(a + b + c) * 1e-8;       // eps for zero testing

   float a3 = a / 3.0;
   float p = - a3 * a + b;

   if (is_zero (p, epsRt)) {
       // 3 equal roots = cubic root of -c
       return (XGLI_FABS((float) pow(-c, 0.333)));
   }        
 
   // p has to be negative, since 3 real roots must exist
   if (p > 0.0) {
      TRACE("Positive p in cubic_root");
      return (1.0);
   }
   float q = 2.0 * a3 * a3 * a3 - a3 * b + c;
    
   float p3 = p / 3.0;
   float p3r = sqrt (-p3);
   float q2 = 0.5 * q;
   float det = p3 * p3 * p3 + q2 * q2;
 
   if (is_zero (det, epsRt)) {
      // Two equal roots
      if (q > 0.0) {
         // 2 roots p3r and 1 root -2*p3r
         r1 = XGLI_FABS(p3r - a3);
         r2 = XGLI_FABS(-2.0 * p3r - a3);
      }
      else {
         // 2 roots -p3r and 1 root 2*p3r
         r1 = XGLI_FABS(-p3r - a3);
         r2 = XGLI_FABS(2.0 * p3r - a3);
      }
      return ((r1 > r2) ? r1 : r2);
   }
   else {
       if (det < 0.0) {
          float alpha3 = acos (0.5 * q / (p3 * p3r)) / 3.0;
          float coef = 2.0 * p3r;

          // Compute absolute values of the roots
          r1 = XGLI_FABS(coef * cos (alpha3) - a3);
          r2 = XGLI_FABS(coef * cos (alpha3 + PI23) - a3);
          r3 = XGLI_FABS(coef * cos (alpha3 - PI23) - a3);
          // Select the largest
          r1 = (r1 > r2) ? r1 : r2;
          r1 = (r1 > r3) ? r1 : r3;
          return (r1);
       }
       else {
          // det can't be positive, since 3 real roots must exist
          TRACE("Positive det in cubic_root");
          return (1.0);
      }
   }   
} // cubic_root

Xgl_boolean XglSwpNurbsCtx::inq_model_clipping()
{ 
	if(ctxIs3d)
             return ((XglContext3d*)ctx)->getModelClipPlaneNum();
        else
             return FALSE; 
}

Xgl_boolean XglSwpNurbsCtx::inq_view_clipping()
{ 
	if(ctxIs3d)
              return ((XglContext3d*)ctx)->getClipPlanes();
        else
              return ((XglContext2d*)ctx)->getClipPlanes();
}

Xgl_boolean XglSwpNurbsCtx::is_perspective()
{ 
	if(ctxIs3d)
              return (!((XglViewGrp3dItf*)viewGrpItf)->getParallelProj());
        else
              return FALSE; 
}

Xgl_boolean XglSwpNurbsCtx::is_canonical()
{ 
     if(ctxIs3d)
	return ((XglViewGrp3dItf*)viewGrpItf)->getViewCanonical();
     else
        return TRUE;
}

XglTransform* XglSwpNurbsCtx::inq_EM()
{ 
    if(ctxIs3d)
        return (XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getMcToLc());
    else
        return (XglTransform*)(((XglViewGrp2dItf*)viewGrpItf)->getMcToWc());
}

XglTransform* XglSwpNurbsCtx::inq_CVM()
{ 
    if(ctxIs3d)
        return (XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getMcToCc());    
    else
        return (XglTransform*)(((XglViewGrp2dItf*)viewGrpItf)->getMcToCc());
}

XglTransform* XglSwpNurbsCtx:: inq_CVM_inv() 
{
    return (XglTransform*)(((XglViewGrp3dItf*)viewGrpItf)->getCcToMc());
}

int XglSwpNurbsCtx::inq_clip_flags()
{ 
    if(ctxIs3d)
        return (int)(((XglContext3d*)ctx)->getClipPlanes());
    else
        return (int)(((XglContext2d*)ctx)->getClipPlanes());
}

void XglSwpNurbsCtx::inq_model_planes (int& num_planes, Xgl_plane*& planes)
{
    num_planes = (int)((XglContext3d*)ctx)->getModelClipPlaneNum();
    planes = (Xgl_plane*)((XglContext3d*)ctx)->getModelClipPlanes();
}

void XglSwpNurbsCtx::trans_ctrl_pt_arr_mc_to_lc (int num, XglNuBasis& in_arr,
         XglNuBasis& out_arr)
{
    if(gc_mode != XGL_NU_GCACHE_DYNAMIC && gc_mode != XGL_NU_GCACHE_NONE) {
        float* in_pts = in_arr().inq_coords();
        float* out_pts = out_arr().inq_coords();
        int in_dim = in_arr.inq_pt_dim();
	for(int i = 0; i < num; i++)
	    for(int j = 0; j < in_dim; j++)
		*out_pts++ = *in_pts++;
    }
    else {
	trans_ctrl_pt_arr(inq_EM(), num, in_arr, out_arr);
    }
}

Xgl_boolean XglSwpNurbsCtx::is_view_changed ()
{
    if (ctxIs3d)
       return ((XglViewGrp3dItf*)viewGrpItf)->changedNurbsViewCache();
    else
       return TRUE;
}

void XglSwpNurbsCtx::reset_view_changed ()
{
    if (ctxIs3d)
       ((XglViewGrp3dItf*)viewGrpItf)->clearNurbsViewCache();
}
