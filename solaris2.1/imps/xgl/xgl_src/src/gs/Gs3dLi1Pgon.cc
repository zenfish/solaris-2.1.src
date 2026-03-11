/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs3dLi1Pgon.cc	1.24	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"      //for XGLI_*ERROR()
#include "xgli/PrimData.h" 
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/ItfMgr3d.h"
#include "DpCtx3dGs.h" 
#include "GsMac.h"

//
// xgli_gs_gpsi_ctx_3d_pgon_solid  - renders vertex, facet, or context 
//				     colored polygons with or without 
//				     vertex normals.
// xgli_gs_gpsi_ctx_3d_pgon_hollow - renders hollow vertex, facet, or context 
//				     colored polygons with or without 
//				     vertex normals.
//


extern Xgl_usgn32 xgli_gs_determine_color(Xgl_surf_illumination, Xgl_pt_type, 
					  Xgl_facet_type);
extern Xgl_boolean surfGroupChanged(Gpsi_ctx_cache*, const Xgli_surf_attr_3d*, 
                                    XglUpdateTable3d&);
extern void xgli_gs_gpsi_cp_pnorm_to_vnorm(Gpsi_dev_info*, int);


void xgli_gs_gpsi_ctx_3d_pgon_solid(Xgli_gs_pgon_info*);
// void xgli_gs_gpsi_ctx_3d_pgon_hollow(Xgli_gs_pgon_info);

int XglDpCtx3dGs::li1Polygon(XglPrimData* pd)
{
    TRACE("XglDpCtx3dGs::li1Polygon()");

    //
    // Update necessary changed attributes.
    // 
    updateChangedAttrs3d(&XglDpCtx3dGs::handlePgonChanges,
                         XGLI_GS_USE_VIEW_MC_TO_CC);

    //
    // Were we accelerated before? If not accelerated, goto s/w
    //
    if (cache->no_accel_surf)
        return 0;

    Xgli_api_data*       api_data   = pd->getApiData();
    Xgli_api_point_data* point_data = &api_data->point_data;
    Xgl_pt_type          pt_type    = point_data->pt_type;

    //
    //  Check for homogeneous points - goto s/w
    //
    if (point_data->pt_type & XGL__HOM)
        return 0;

    TRACE("XglDpCtx3dGs::li1Polygon## GS accelerated polygon");


    //
    // Count number of points in polygon
    //
    register Xgl_usgn32   i, tot_pts = 0; 
    register Xgl_pt_list* pt_lists = point_data->pt_lists;

    for(i = 0; i < point_data->num_pt_lists; i++)
        tot_pts += pt_lists[i].num_pts;

    point_data->total_pts = tot_pts;  // Save for later.

    //
    // Determine if we need to do it in software
    //
    if (tot_pts > 300)
      return 0;

    //
    // If polygons use edges, set current stroke group to contain edge info.
    //
    if (ctx->getSurfEdgeFlag())
        ctx->assignCurStrokeAsEdge();

    //
    // Get intial surface attributes.
    //
    Xgl_boolean face_dist = ctx->getSurfFaceDistinguish();
    Xgl_boolean culling   = (ctx->getSurfFaceCull() != XGL_CULL_OFF);

    const Xgli_surf_attr_3d* front_attrs = ctx->getSurfFrontAttr3d();
    const Xgli_surf_attr_3d* back_attrs  = ctx->getSurfBackAttr3d();

    Xgl_surf_illumination front_illum = front_attrs->illum_attrs->illumination;
    Xgl_boolean           front_lighting = XGLI_GS_DO_LIGHTING(front_attrs);

    Xgl_surf_illumination back_illum = back_attrs->illum_attrs->illumination;
    Xgl_boolean           back_lighting = XGLI_GS_DO_LIGHTING(back_attrs);
    // TODO back_lighting not used, -remove?

    Xgl_facet_type facet_type = api_data->facet_data.facet_type;
    Xgl_pt_f3d*    facet_norm = NULL;

    //
    // See if a normal is needed.
    //
    if (culling || face_dist || front_lighting) {
	//
	//  Has a normal been provided?
	//
	if (facet_type & XGL_F__NOR) {
	    facet_norm = (Xgl_pt_f3d*) XGLI_OFFSET(
		           api_data->facet_data.facet_list->facets.color_facets,
		           api_data->facet_data.normal_offset);
	} else {

	    //
	    //  No normal, so have to calculate one.
	    //  facet_norm is returned.
	    //
	    if (!XgliUtComputePolygonFn(ctx->getSurfGeomNormal(), TRUE, 
                                        api_data, facet_norm)) {
		XGLI_DI_ERROR(sysSt, "di-1", XGL_3D_CTX, 
			      "XgliUtComputePolygonFn", NULL);
		return 0;
            }
	}
    }

    const Xgli_surf_attr_3d* curr_surf = front_attrs;
    register Xgl_pt_f3d* geom_ptr;

    //
    // If culling is enabled, see if we can disregard this polygon.
    //
    Xgl_surf_cull_mode cull_mode = ctx->getSurfFaceCull();
    if (culling) {
        geom_ptr = (Xgl_pt_f3d*)XGLI_OFFSET(point_data->pt_lists->pts.f3d,
                                            point_data->geom_offset);

	curr_surf = XgliUtFaceDistinguish(ctx, facet_norm, geom_ptr);
	if (( curr_surf->front && cull_mode == XGL_CULL_FRONT) ||
	    (!curr_surf->front && cull_mode == XGL_CULL_BACK)) {
	    return 1;
	}
    }
    cache->surf = curr_surf;
	
    Xgl_usgn32 front_use_flags;
    Xgl_usgn32 back_use_flags; 
    Xgl_usgn32 use_flags;

    //
    // Determine which colors to use from where (vertex, facet, or context).
    //
    front_use_flags = xgli_gs_determine_color(front_illum, pt_type, facet_type);


    //
    // Update (if necessary) the attributes for the current surface.
    //   GS thinks it is rendering only front attributes (but we really
    //   send down the desired attributes as front attributes, they may
    //   be XGL's front or back).
    //
    if (face_dist) {
        //
        // Determine which colors to use from where (vertex, facet, or context).
        //
        back_use_flags = xgli_gs_determine_color(back_illum, pt_type, facet_type);

        geom_ptr = (Xgl_pt_f3d*)XGLI_OFFSET(point_data->pt_lists->pts.f3d,
                                            point_data->geom_offset);
	curr_surf = XgliUtFaceDistinguish(ctx, facet_norm, geom_ptr);

	if (surfGroupChanged(cache, curr_surf, udTable))
            updateSurfFaceAttrs3d(curr_surf);
    } else {
	if ((! cache->surf->front) || surfGroupChanged(cache, front_attrs, 
						       udTable))
            updateSurfFaceAttrs3d(front_attrs);
    }

    //
    //  If model clipping is enabled, then model clip the polygons.
    //  Use the api_data from the new struct returned from the model
    //  clip uitlity. Free the new_api_data after using.
    //
    Xgli_api_data new_api_data;
    if (ctx->getModelClipPlaneNum()) {
        if (XgliUtModelClipPgon(ctx, viewGrpItf, api_data, &new_api_data)) {
            api_data->point_data.pt_lists = new_api_data.point_data.pt_lists;
            api_data->point_data.num_pt_lists =
                                        new_api_data.point_data.num_pt_lists;
        }
    }    

    //
    //  use_flags are front_use_flags or back_use_flags whichever is
    //  apropriate
    //
    use_flags = (curr_surf->front) ? front_use_flags : back_use_flags;

    //
    // GS copy point normals to vertex normals, if necessary.
    //
    if (use_flags & XGLI_GS_USE_COPY_PNORM)
        xgli_gs_gpsi_cp_pnorm_to_vnorm(gpsiDevInfo, 
                                       XGLI_GS_COPY_PNORM_TO_VNORM_ON);

    if (point_data->num_pt_lists != 1) {
	TRACE("XglDpCtx3dGs::li1Polygon() point_data->num_pt_lists != 1");
    }

    Xgli_gs_pgon_info pgon_info;
    pgon_info.ctx          = ctx;
    pgon_info.gpsiDevInfo  = gpsiDevInfo;
    pgon_info.cache        = cache;
    pgon_info.use_flags    = use_flags;

    pgon_info.num_pt_lists = point_data->num_pt_lists;
    pgon_info.pl           = pt_lists;
    pgon_info.pt_size      = point_data->pt_size;
    cache->color = (Xgl_usgn32*)&api_data->facet_data.facet_list->facets.color_facets->color;
    pgon_info.facet_size   = api_data->facet_data.facet_size;
    pgon_info.facet_norm   = facet_norm;
    pgon_info.point_data   = point_data;

    if (curr_surf->surf_attrs->fill_style == XGL_SURF_FILL_SOLID)
	xgli_gs_gpsi_ctx_3d_pgon_solid(&pgon_info);
    else {
        TRACE("GS: fill style renderer not implemented yet.");
        return 1;
    }


    //
    //  Turn off copy_pnorm_to_vnorm if used.
    //
    if (use_flags & XGLI_GS_USE_COPY_PNORM)
        xgli_gs_gpsi_cp_pnorm_to_vnorm(gpsiDevInfo, 
                                       XGLI_GS_COPY_PNORM_TO_VNORM_OFF);
    //
    //  Free any data malloc'ed during model clipping
    //
    if (ctx->getModelClipPlaneNum()) {
        Xgl_pt_list* pt_list   = new_api_data.point_data.pt_lists;
        Xgl_usgn32   i, nlists = new_api_data.point_data.num_pt_lists;

        for(i = 0; i < nlists; i++, pt_list++)
            XGLI_GS_FREE(Xgl_pt_f3d, pt_list->pts.f3d);

        XGLI_GS_FREE(Xgl_pt_list, new_api_data.point_data.pt_lists);
    }

    //
    // Handle edges if edges are on.
    //
    if (ctx->getSurfEdgeFlag()) {
        cache->poly_flags = XGLI_CLOSE_FLAG;
        itfMgr->li1MultiPolyline(pd);
        cache->poly_flags = 0;
    }

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP) {
        TRACE("XglDpCtx3dGs::li1Polygon## GS accelerated polyGON posting");
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
    }


    return 1; // Was successfull
}

void XglDpCtx3dGs::handlePgonChanges(void)
{
    TRACE("XglDpCtx3dGs::handlePgonChanges()");
    Xgl_usgn32 upd_bits;     // Mask of change bits

    //
    // Check if surface front group has changed.
    //
    // Update General attributes.
    //
    if ((upd_bits = udTable.getSurfGeneralGroup()) & 
                                            XGLI_GS_SURF_GEN_CONCERN_ATTRS_3D)
        updateSurfGeneralAttrs3d(upd_bits);

    // 
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & 
                                             XGLI_GS_GENERAL_CONCERN_ATTRS_3D)
	updateGeneralAttrs3d(upd_bits);

    if ((upd_bits = udTable.getDepthCueGroup()) & 
                                           XGLI_GS_DEPTH_CUE_CONCERN_ATTRS_3D)
        updateDepthCueAttrs3d(upd_bits);
}

void xgli_gs_gpsi_ctx_3d_pgon_solid(Xgli_gs_pgon_info* pgon_info)
{
             Gpsi_dev_info*  gpsiDevInfo = pgon_info->gpsiDevInfo;
             Gpsi_ctx_cache* cache     = pgon_info->cache;
	     Xgl_usgn32      use_flags = pgon_info->use_flags;
             Xgl_pt_list *pl           = pgon_info->pl;
    register Xgl_usgn32   pt_inc       = pgon_info->pt_size;
    register Xgl_pt_f3d  *points;
    register Xgl_usgn32   num_pt_lists = pgon_info->num_pt_lists;
    register Xgl_usgn32   i;
    register Xgl_usgn32   j;
    register Shmem_t*     ptr;
	     Xgl_usgn32   pt_size;
             Xgl_usgn32   byte_usage;
             Xgl_color*   vertex_color;
             Xgl_pt_f3d*  vertex_normal;
             Shmem_t      gp_cmd = GP2_XF_PGON_FLT_3D_RGB;

    //
    // If context colors are required, context color has already been sent by
    //   updateSurfFaceAttrs3d()/xgli_gs_gpsi_set_reflectance().
    //
    // Send facet color.
    //
    if (use_flags & XGLI_GS_USE_FACET_COLOR) {
        Xgl_color facet_color = *(Xgl_color*)cache->color;
        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, facet_color);
        XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);
    }

    // TODO: Figure out total bytes used with points.
    // Handle byte_usage outside of here more efficiently!
    register Xgl_usgn32 tot_pts = 0;
    for(i = 0; i < num_pt_lists; i++)
        tot_pts += pl[i].num_pts;

    //
    // Build a GPSI command determined by the color.
    //
    // TODO each type below uses 3 floats per point.
    byte_usage = (2 + num_pt_lists)*sizeof(Shmem_t);
    pt_size = 3*sizeof(float);

    if (use_flags & XGLI_GS_USE_VERTEX_COLORS) {
        gp_cmd |= GP2_RGB_COLOR_TRIPLE;
        pt_size += 3 * sizeof(float);
    }

    if (use_flags & XGLI_GS_USE_FACET_NORMAL) {
        gp_cmd |= GP2_POLYGON_NORMAL;
        byte_usage += 3*sizeof(float);
    }

    if (use_flags & XGLI_GS_USE_VERTEX_NORMALS) {
        gp_cmd |= GP2_VERTEX_NORMALS;
        pt_size += 3 * sizeof(float);
	// How about pnorm_to_vnorm here? On or Off control?
    }

    byte_usage += tot_pts*pt_size;

    //
    // See if there is room in the current buffer
    //
    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, ((int)byte_usage));

    ptr = gpsiDevInfo->current_ptr;

    //
    // Send down the polygon
    //
    *ptr++ = gp_cmd;

    if (use_flags & XGLI_GS_USE_FACET_NORMAL) {
	Xgl_pt_f3d *facet_norm = NULL;
	if (((XglContext3d*)pgon_info->ctx)->getSurfNormalFlip()) {
	    facet_norm->x = -pgon_info->facet_norm->x;
	    facet_norm->y = -pgon_info->facet_norm->y;
	    facet_norm->z = -pgon_info->facet_norm->z;
	} else
	    facet_norm = pgon_info->facet_norm;

        XGLI_GS_GPSI_PUT_3F(ptr, facet_norm);
    }

    //
    // Number of bounds
    //
    *ptr++ = (Shmem_t)num_pt_lists;

    //
    // Number of points in each bound.
    //
    for(i = 0; i < num_pt_lists; i++)
        *ptr++ = (Shmem_t)pl[i].num_pts;

    //
    // Send down points for each bound.
    //
    for(i = 0; i < num_pt_lists; i++) {
        points = (Xgl_pt_f3d*)pl[i].pts.f3d;
        if (use_flags & XGLI_GS_USE_VERTEX_COLORS) { 
                vertex_color = (Xgl_color*)XGLI_OFFSET(points, 
                                         pgon_info->point_data->color_offset); 
        } 
  
        if (use_flags & XGLI_GS_USE_VERTEX_NORMALS) {
                vertex_normal = (Xgl_pt_f3d*)XGLI_OFFSET(points,
                                         pgon_info->point_data->normal_offset);
        }

        for(j = 0; j < pl[i].num_pts; j++) {
            XGLI_GS_GPSI_PUT_3F(ptr, points);
            if (use_flags & XGLI_GS_USE_VERTEX_COLORS) { 
                XGLI_GS_GPSI_PUT_3F(ptr, vertex_color);
                XGLI_INCR(vertex_color, Xgl_color*, pt_inc); 
            } 
  
            if (use_flags & XGLI_GS_USE_VERTEX_NORMALS) {
                XGLI_GS_GPSI_PUT_3F(ptr, vertex_normal);
                XGLI_INCR(vertex_normal, Xgl_pt_f3d*, pt_inc);
            }

            XGLI_INCR(points, Xgl_pt_f3d*, pt_inc);
        }
    }
    gpsiDevInfo->current_ptr = ptr;
}
