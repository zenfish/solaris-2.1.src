/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Nurbs.cc	1.15	92/10/12 SMI"	/* SOURCE	*/

#include "Nurbs.h"
#include "xgli/Raster.h"
#include "xgli/ApiObject.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "Arr.h"
#include "NuGlobal.h"
#include "NuTrimLoop.h"
#include "NuTrimCurve.h"
#include "NuCurveGcache.h"
#include "NuSurfGcache.h"
#include "NuStepTCurve.h"
#include "NuSurfPrim.h"
#include "NurbsGenTriStrip.h"
#include "NurbsQuadMesh.h"
#include "NurbsWireFrame.h"
#include "NurbsCtx.h"
#include "NurbsError.h"

Xgl_boolean XglSwpNurbs::initialized = FALSE;

XglSwpNurbs::XglSwpNurbs(XglContext* ctx, void* viewGrp, Xgl_boolean is_3d)
{

    if(!initialized){
        XglNuGlobal::open (new XglSwpNurbsCtx(ctx),
			   new XglSwpNurbsErr(),
			   new XglSwpNurbsTlist,  
                           new XglSwpNurbsQmesh, 
                           new XglSwpNurbsMpl);
	initialized = TRUE;
    }
    else {
	((XglSwpNurbsCtx*)CONTEXT)->ctx = ctx;
    }

    ((XglSwpNurbsCtx*)CONTEXT)->isMapped = FALSE;
    ((XglSwpNurbsCtx*)CONTEXT)->viewGrpItf = viewGrp;
    ((XglSwpNurbsCtx*)CONTEXT)->ctxIs3d = is_3d;
    ((XglSwpNurbsCtx*)CONTEXT)->gcmode = XGL_GCACHE_NURBS_DYNAMIC;
    XglSysState * sys_state =
      ((XglSwpNurbsErr*)(XglNuGlobal::error))->sysState = 
      ctx->getSysState();
    ((XglSwpNurbsErr*)(XglNuGlobal::error))->
      setErrorDetection(sys_state->getErrorDetection());
   {
    Xgl_usgn32 lightnum;
    if((lightnum = ((XglContext3d*)ctx)->getLightNum()) == 0)
        ((XglSwpNurbsCtx*)CONTEXT)->isLight = FALSE;
    else {
        Xgl_boolean *lightswitch = NULL;
        lightswitch = new Xgl_boolean[lightnum];
        ((XglContext3d*)ctx)->getLightSwitches(lightswitch);
        for(Xgl_usgn32 i = 0; i < lightnum; i++) {
            if(lightswitch[i] != FALSE) {
                XGLI_DELETE_ARRAY(lightswitch);
        	((XglSwpNurbsCtx*)CONTEXT)->isLight = TRUE;
		break;
            }
	}
	if(i == lightnum) {
            XGLI_DELETE_ARRAY(lightswitch);
            ((XglSwpNurbsCtx*)CONTEXT)->isLight = FALSE;
	}
    }
   }
}

XglNuSurfGcache* XglSwpNurbs::setUsrData(XglNurbsSurfData* data, 
					 Xgl_gcache_nurbs_mode gm,
					 Xgl_boolean	from_gcache)
{
        // create control points
        XglNuPointArr* patch_deboor = new XglNuPointArr;
	Xgl_nurbs_surf* surf = data->surface;
	Xgl_trim_loop_list* trim = data->trimming;
	Xgl_nurbs_surf_simple_geom* hints = data->hints;
 
        // create knot svectors
        XglFloatArr      *u_floats =
                new XglFloatArr( surf->knot_vector_u, (int)surf->num_knots_u);
        XglFloatArr      *v_floats =
                new XglFloatArr ( surf->knot_vector_v, (int)surf->num_knots_v);
	XglNuSurfPrim *surf_prim = NULL;
 
        ((XglSwpNurbsCtx*)CONTEXT)->gcmode = gm;

	// set lighting flag in NurbsTlist and NurbsQmesh class
        XglSwpNurbsTlist::light_on = CONTEXT->do_lighting();
	XglSwpNurbsTlist::color_spline = data->cspline;
	XglSwpNurbsTlist::data_spline = data->dspline;
        XglSwpNurbsQmesh::light_on = CONTEXT->do_lighting();
        XglSwpNurbsQmesh::color_spline = data->cspline;
        XglSwpNurbsQmesh::data_spline = data->dspline;
	if(data->cspline || data->dspline)
	    ((XglSwpNurbsCtx*)XglNuGlobal::context)->isMapped = TRUE;

	if(hints){
		switch(hints->surf_type) {
		case XGL_SURF_PLANAR:
			Xgl_pt_f3d normal;
			normal.x = hints->geom_desc.planar.normal.x;
			normal.y = hints->geom_desc.planar.normal.y;
			normal.z = hints->geom_desc.planar.normal.z;
	                surf_prim = new XglNuSurfFlat (normal);
			break;
		case XGL_SURF_CYLINDRICAL:
			surf_prim = new XglNuSurfCyl (
					hints->geom_desc.cylindrical.axial_pt, 
					hints->geom_desc.cylindrical.axis_dir, 
					hints->geom_desc.cylindrical.radius, 
					hints->geom_desc.cylindrical.norm_flag);
			break;
		case XGL_SURF_CONICAL:
			surf_prim = new XglNuSurfCone (
                                        hints->geom_desc.conical.apex, 
                                        hints->geom_desc.conical.axis_dir,
                                        hints->geom_desc.conical.cone_angle,
                                        hints->geom_desc.conical.norm_flag);
			break;
		case XGL_SURF_SPHERICAL:
			surf_prim = new XglNuSurfSphere (
                                        hints->geom_desc.spherical.center, 
                                        hints->geom_desc.spherical.radius,
                                        hints->geom_desc.spherical.norm_flag);
			break;
		default:
			break;
		}
	}

        int udim = (int)(surf->num_knots_u - surf->order_u);
        int vdim = (int)(surf->num_knots_v - surf->order_v);

        if (surf->ctrl_pts.pt_type == XGL_PT_F3D ){

           patch_deboor->set_dim (3, XGL_NU_NONRATIONAL, udim, vdim);
           patch_deboor->set_pt_dim_rat();
        
           // Get the points themselves
           // Put ctrl points in column-major (V changing faster)
           Xgl_pt_f3d *curr_pt = surf->ctrl_pts.pts.f3d;
           for (int j = 0; j < vdim; j++) {
               for (int i = 0; i < udim; i++, curr_pt++) {
                    (*patch_deboor)(i,j) = XglNuPoint ( curr_pt->x, 
                                                        curr_pt->y, 
						        curr_pt->z );
                }
            }
        }

        else {

           patch_deboor->set_dim (4, XGL_NU_RATIONAL, udim, vdim);
           patch_deboor->set_pt_dim_rat();
        
           // Get the points themselves
           // Put ctrl points in column-major (V changing faster)
           Xgl_pt_f3h *curr_pt = surf->ctrl_pts.pts.f3h;
           for (int j = 0; j < vdim; j++) {
               for (int i = 0; i < udim; i++, curr_pt++) {
                    (*patch_deboor)(i,j) = XglNuPoint ( curr_pt->x, 
                                                        curr_pt->y, 
						        curr_pt->z,
                                                        curr_pt->w );
                }
            }
        }


        if(trim){
           Xgl_trim_loop  *trimcl;
           Xgl_trim_curve *trimc = NULL;
           XglNuTrimLoop       *tl = NULL;
           XglNuTrimCurve      *tc;
           float           ts, te, invlen;
           XglNuTrimLoopList   *trimlist = new XglNuTrimLoopList;

           float     urecip = 1 / ( surf->knot_vector_u[surf->num_knots_u-2] -
                        surf->knot_vector_u[1] );
           float     vrecip = 1 / ( surf->knot_vector_v[surf->num_knots_v-2] -
                        surf->knot_vector_v[1] );

           for( int i = 0; i < trim->num_loops; i++) {
              trimcl = (trim->trim_loops)+i;
              tl = new XglNuTrimLoop;

              for( int j = 0; j < trimcl->num_curves; j++ ) {
                  trimc = (trimcl->curves+j);
                  XglNuPointArr *cpts = new XglNuPointArr;
                  XglFloatArr *cknots=new XglFloatArr( trimc->knot_vector,
                                                     (int)trimc->num_knots);
                  if (trimc->ctrl_pts.pt_type == XGL_PT_F2D) {
                        cpts->set_dim (2, XGL_NU_NONRATIONAL,
                                                (int)trimc->ctrl_pts.num_pts);
                        cpts->set_pt_dim_rat();
                        for (int k = 0; k < trimc->ctrl_pts.num_pts;
                                k++) {
                            float x = (trimc->ctrl_pts.pts.f2d+k)->x;
                            float y = (trimc->ctrl_pts.pts.f2d+k)->y;
                            (*cpts)(k) = XglNuPoint ( 
				(x - surf->knot_vector_u[1]) * urecip, 
				(y - surf->knot_vector_v[1]) * vrecip,
                                                 XGL_NU_NONRATIONAL );
                        }
                  }
                  else {
                        cpts->set_dim (3, XGL_NU_RATIONAL,
                                                (int)trimc->ctrl_pts.num_pts);
                        cpts->set_pt_dim_rat();
                        for (int k = 0; k < trimc->ctrl_pts.num_pts;
                                k++) {
                            float x = (trimc->ctrl_pts.pts.f2h+k)->x;
                            float y = (trimc->ctrl_pts.pts.f2h+k)->y;
                            float z = (trimc->ctrl_pts.pts.f2h+k)->w;
                            (*cpts)(k) = XglNuPoint ( 
				(x - z * surf->knot_vector_u[1]) * urecip, 
				(y - z * surf->knot_vector_v[1]) * vrecip, z );
                        }
                  }
                  // Map parameter range
                  invlen = 1 / ( trimc->knot_vector[trimc->num_knots - 2] -
                        trimc->knot_vector[1] );

                  ts = invlen * ( trimc->range.bmin - trimc->knot_vector[1] );
                  te = invlen * ( trimc->range.bmax - trimc->knot_vector[1] );
		  XglNuStepTCurve step_anal( trimc->trim_curve_approx, 
					     trimc->trim_curve_approx_value);
                  tc = new XglNuTrimCurve( (int)trimc->order,
                        cpts, cknots, ts, te,
                        trimc->trim_curve_vis ? TRUE : FALSE,
			& step_anal );

                  tl->add( tc );
              }

              trimlist->add( tl );
           }

           piecepatch = new XglNuSurfGcache(gm, 
			(int)surf->order_u, 
			(int)surf->order_v,
                        patch_deboor,
                        u_floats, v_floats,
                        (trimlist->inq_size() == 0)? NULL : trimlist,
			 surf_prim, from_gcache);
	   XGLI_DELETE(trimlist);

        }   

	else 
            piecepatch = new XglNuSurfGcache(gm,
			(int)surf->order_u, 
			(int)surf->order_v,
                        patch_deboor,
                        u_floats, v_floats, NULL, surf_prim, from_gcache);
	XGLI_DELETE(patch_deboor);
	XGLI_DELETE(u_floats);
	XGLI_DELETE(v_floats);
	if(surf_prim)
	   XGLI_DELETE(surf_prim);

	return piecepatch;
}

XglNuCurveGcache* XglSwpNurbs::setUsrData(XglNurbsCurveData* data,
					  Xgl_gcache_nurbs_mode gm,
					  Xgl_boolean	from_gcache)
{
        // create control points
        XglNuPointArr *patch_deboor = new XglNuPointArr;
	Xgl_nurbs_curve* curv = data->curve;
	Xgl_bounds_f1d*  range = data->range;
 
        // create knot svectors
        XglFloatArr      *floats =
                new XglFloatArr( curv->knot_vector, (int)curv->num_knots);
 
	XglSwpNurbsMpl::color_spline = data->cspline;

        ((XglSwpNurbsCtx*)CONTEXT)->gcmode = gm;

	if(data->cspline)
	    ((XglSwpNurbsCtx*)XglNuGlobal::context)->isMapped = TRUE;

        if (curv->ctrl_pts.pt_type == XGL_PT_F3D ){
            patch_deboor->set_dim (3, XGL_NU_NONRATIONAL, 
						(int)curv->ctrl_pts.num_pts);
            patch_deboor->set_pt_dim_rat();
            // Get the points themselves
            for (int i = 0; i < curv->ctrl_pts.num_pts; i++) {
                float x = ((curv->ctrl_pts.pts.f3d)+i)->x;
                float y = ((curv->ctrl_pts.pts.f3d)+i)->y;
                float z = ((curv->ctrl_pts.pts.f3d)+i)->z;
                (*patch_deboor)(i) = XglNuPoint ( x, y, z );
            }
        }
        else if(curv->ctrl_pts.pt_type == XGL_PT_F3H ){
            patch_deboor->set_dim (4, XGL_NU_RATIONAL, 
					(int)curv->ctrl_pts.num_pts);
            patch_deboor->set_pt_dim_rat();
            // Get the points themselves
            for (int i = 0; i < curv->ctrl_pts.num_pts; i++) {
                float x = ((curv->ctrl_pts.pts.f3h)+i)->x;
                float y = ((curv->ctrl_pts.pts.f3h)+i)->y;
                float z = ((curv->ctrl_pts.pts.f3h)+i)->z;
                float w = ((curv->ctrl_pts.pts.f3h)+i)->w;
                (*patch_deboor)(i) = XglNuPoint ( x, y, z, w );
            }
        }
	else if (curv->ctrl_pts.pt_type == XGL_PT_I2D ){
            patch_deboor->set_dim (2, XGL_NU_NONRATIONAL, 
						(int)curv->ctrl_pts.num_pts);
            patch_deboor->set_pt_dim_rat();
            // Get the points themselves
            for (int i = 0; i < curv->ctrl_pts.num_pts; i++) {
                float x = ((curv->ctrl_pts.pts.i2d)+i)->x;
                float y = ((curv->ctrl_pts.pts.i2d)+i)->y;
                (*patch_deboor)(i) = XglNuPoint ( x, y );
            }
	}
	else if (curv->ctrl_pts.pt_type == XGL_PT_I2H ){
            patch_deboor->set_dim (3, XGL_NU_RATIONAL, 
						(int)curv->ctrl_pts.num_pts);
            patch_deboor->set_pt_dim_rat();
            // Get the points themselves  
            for (int i = 0; i < curv->ctrl_pts.num_pts; i++) {
                float x = ((curv->ctrl_pts.pts.i2h)+i)->x;
                float y = ((curv->ctrl_pts.pts.i2h)+i)->y;
                float w = ((curv->ctrl_pts.pts.i2h)+i)->w;
                (*patch_deboor)(i) = XglNuPoint ( x, y, w );
            }
	}
	else if (curv->ctrl_pts.pt_type == XGL_PT_F2D ){
            patch_deboor->set_dim (2, XGL_NU_NONRATIONAL, 
						(int)curv->ctrl_pts.num_pts);
            patch_deboor->set_pt_dim_rat();
            // Get the points themselves
            for (int i = 0; i < curv->ctrl_pts.num_pts; i++) {
                float x = ((curv->ctrl_pts.pts.f2d)+i)->x;
                float y = ((curv->ctrl_pts.pts.f2d)+i)->y;
                (*patch_deboor)(i) = XglNuPoint ( x, y );
            }
	}
	else if (curv->ctrl_pts.pt_type == XGL_PT_F2H ){
            patch_deboor->set_dim (3, XGL_NU_RATIONAL, 
						(int)curv->ctrl_pts.num_pts);
            patch_deboor->set_pt_dim_rat();
            // Get the points themselves  
            for (int i = 0; i < curv->ctrl_pts.num_pts; i++) {
                float x = ((curv->ctrl_pts.pts.f2h)+i)->x;
                float y = ((curv->ctrl_pts.pts.f2h)+i)->y;
                float w = ((curv->ctrl_pts.pts.f2h)+i)->w;
                (*patch_deboor)(i) = XglNuPoint ( x, y, w );
            }
	}
 
        float invlen = 1 / ( curv->knot_vector[curv->num_knots - 2] -
                        curv->knot_vector[1] );

        float ts = invlen * ( range->bmin - curv->knot_vector[1] );
        float te = invlen * ( range->bmax - curv->knot_vector[1] );

        piecespan = new XglNuCurveGcache(gm, 
		(int)curv->order, patch_deboor, floats, ts, te, from_gcache );
	XGLI_DELETE(patch_deboor);
	XGLI_DELETE(floats);
	return piecespan;
}

void XglSwpNurbs::tesselateSurf()
{
	piecepatch->tessellate();
	XGLI_DELETE(piecepatch);
}

void XglSwpNurbs::tesselateCurv()
{
	piecespan->tessellate();
	XGLI_DELETE(piecespan);
}

void XglSwpNurbs::displayGcacheCurve(void* gcache)
{
	((XglNuCurveGcache*)gcache)->tessellate();
}

void XglSwpNurbs::displayGcacheSurf(void* gcache)
{
	((XglNuSurfGcache*)gcache)->tessellate();
}

void XglSwpNurbs::destroyGcacheCurve(void* gcache)
{
    XglNuCurveGcache* ptr = (XglNuCurveGcache*)gcache;
    XGLI_DELETE(ptr);
}

void XglSwpNurbs::destroyGcacheSurf(void* gcache)
{
    XglNuSurfGcache* ptr = (XglNuSurfGcache*)gcache; 
    XGLI_DELETE(ptr);
}
