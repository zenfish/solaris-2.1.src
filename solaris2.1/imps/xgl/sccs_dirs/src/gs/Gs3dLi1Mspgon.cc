//
// Copyright (c) 1992 by Sun Microsystems, Inc.
//

#pragma ident	"@(#)Gs3dLi1Mspgon.cc	1.34	92/10/23 SMI"	// SOURCE

#include "xgli/SysState.h"      //for XGLI_*ERROR()
#include "xgli/PrimData.h" 
#include "xgli/ItfMgr3d.h"
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/UpdateTable3d.h"
#include "DpCtx3dGs.h" 
#include "GsMac.h"

//
// xgli_gs_gpsi_ctx_3d_mspgon_solid  - renders vertex, facet, or context 
//				       colored multi_simple_polygons with 
//                                     or without vertex normals.
// xgli_gs_gpsi_ctx_3d_mspgon_hollow - renders hollow vertex, facet, or context 
//				       colored multi_simple_polygons with
//                                     or without vertex normals.
//


extern Xgl_usgn32 xgli_gs_determine_color(Xgl_surf_illumination, Xgl_pt_type, 
					  Xgl_facet_type);
extern Xgl_boolean surfGroupChanged(Gpsi_ctx_cache*, const Xgli_surf_attr_3d*, 
                                    XglUpdateTable3d&);
extern void xgli_gs_gpsi_cp_pnorm_to_vnorm(Gpsi_dev_info*, int);
extern void xgli_gs_gpsi_ctx_3d_pgon_solid(Xgli_gs_pgon_info*);
// extern void xgli_gs_gpsi_ctx_3d_pgon_hollow(Xgli_gs_pgon_info*);


int XglDpCtx3dGs::li1MultiSimplePolygon(XglPrimData* pd)
{
    TRACE("XglDpCtx3dGs::li1MultiSimplePolygon(XglPrimData*)");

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

    //
    // If polygon uses edges, set current stroke group to contain edge info.
    //
    if (ctx->getSurfEdgeFlag())
        ctx->assignCurStrokeAsEdge();

    register Xgl_usgn32   i;
    register Xgl_pt_list* pt_lists = point_data->pt_lists;
    //
    // Determine if we need to handle in software
    //
    for(i = 0; i < point_data->num_pt_lists; i++) {
        if (pt_lists[i].num_pts > 300)
            return 0;
    }

    TRACE("XglDpCtx3dGs::li1MultiSimplePolygon## GS accelerated multi_simple_polygon");

    //
    // Get intial surface attributes.
    //
    Xgl_boolean          face_dist = ctx->getSurfFaceDistinguish();
    Xgl_surf_cull_mode   cull_mode = ctx->getSurfFaceCull();
    Xgl_boolean          culling   = (cull_mode != XGL_CULL_OFF);

    const Xgli_surf_attr_3d* front_attrs = ctx->getSurfFrontAttr3d();
    const Xgli_surf_attr_3d* back_attrs  = ctx->getSurfBackAttr3d();

    Xgl_surf_illumination front_illum = front_attrs->illum_attrs->illumination;
    Xgl_boolean           front_lighting = XGLI_GS_DO_LIGHTING(front_attrs);

    Xgl_surf_illumination back_illum = back_attrs->illum_attrs->illumination;
    Xgl_boolean           back_lighting = XGLI_GS_DO_LIGHTING(back_attrs);
    // TODO back_lighting not used, -remove?

    Xgl_facet_type facet_type = api_data->facet_data.facet_type;
    Xgl_pt_f3d*    facet_norms = NULL;
    Xgl_usgn32     facet_inc;

    //
    // See if a normal is needed.
    //
    if (culling || face_dist || front_lighting) {
	//
	//  Has a normal been provided?
	//
	if (facet_type & XGL_F__NOR) {
	    facet_norms = (Xgl_pt_f3d*) XGLI_OFFSET(
		           api_data->facet_data.facet_list->facets.color_facets,
		           api_data->facet_data.normal_offset);
            facet_inc = api_data->facet_data.facet_size;
	} else {

	    //
	    //  No normal, so have to calculate one.
	    //  facet_norm is returned.
	    //
            facet_norms = new Xgl_pt_f3d[point_data->num_pt_lists];
	    if (XgliUtComputeMspFn(ctx->getSurfGeomNormal(), TRUE, api_data, 
			            facet_norms))
                facet_inc = sizeof(Xgl_pt_f3d);
            else {
		XGLI_DI_ERROR(sysSt, "di-1", XGL_3D_CTX,
			      "XgliUtComputeMspFn", NULL);
		return 0;
	    }
	}
    }

    register Xgl_pt_f3d* geom_ptr;
    Xgl_usgn32 use_flags;
    Xgl_usgn32 back_use_flags;
    Xgl_usgn32 front_use_flags = xgli_gs_determine_color(front_illum, pt_type, 
                                                         facet_type);

    const Xgli_surf_attr_3d* curr_surf = cache->surf = front_attrs;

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
        back_use_flags = xgli_gs_determine_color(back_illum, pt_type, 
	                                         facet_type);

        geom_ptr = (Xgl_pt_f3d*)XGLI_OFFSET(point_data->pt_lists->pts.f3d, 
				            point_data->geom_offset);

	curr_surf = XgliUtFaceDistinguish(ctx, facet_norms, geom_ptr);

	if (surfGroupChanged(cache, curr_surf, udTable))
            updateSurfFaceAttrs3d(curr_surf);
    } else {
	if ((! cache->surf->front) || surfGroupChanged(cache, front_attrs, 
						       udTable))
            updateSurfFaceAttrs3d(front_attrs);
    }

    //
    //  use_flags are front_use_flags or back_use_flags whichever is
    //  apropriate
    //
    use_flags = (curr_surf->front) ? front_use_flags : back_use_flags;


    // 
    // Loop through all point lists. 
    // 
    Xgli_gs_pgon_info pgon_info;
    Xgl_pt_list*      save_pt_lists;
    Xgl_usgn32        save_num_pt_lists;
    for(i = 0; i < point_data->num_pt_lists; i++) {

        curr_surf = front_attrs;
    
 	//
 	// Get geometry data, if necessary
 	//
        if (face_dist || culling)
            geom_ptr = (Xgl_pt_f3d*)XGLI_OFFSET(point_data->pt_lists[i].pts.f3d,
                                                point_data->geom_offset);

        //
        // If culling is enabled, see if we can disregard this polygon.
        //
        if (culling) {
	    curr_surf = XgliUtFaceDistinguish(ctx, facet_norms, geom_ptr);
	    if (( curr_surf->front && cull_mode == XGL_CULL_FRONT) ||
	        (!curr_surf->front && cull_mode == XGL_CULL_BACK)) {
	        continue;    // This polygon is culled.
	    }
        }

        //
        // Update (if necessary) the attributes for the current surface.
        //   GS thinks it is rendering only front attributes (but we really
        //   send down the desired attributes as front attributes, they may
        //   be XGL's front or back).
        //
        if (face_dist) {

	    curr_surf = XgliUtFaceDistinguish(ctx, facet_norms, geom_ptr);

	    //
	    //  If this surface is different than the last one, then re-send
	    //  the surface attributes for this face.
	    //
	    if (curr_surf->front != cache->surf->front)
                updateSurfFaceAttrs3d(curr_surf);

            //
	    // Update use_flags
            //   use_flags are front_use_flags or back_use_flags whichever is
            //   apropriate
            //
            use_flags = (curr_surf->front) ? front_use_flags : back_use_flags;

            //
            // GS copy point normals to vertex normals, if necessary.
            //
            if (use_flags & XGLI_GS_USE_COPY_PNORM)
                xgli_gs_gpsi_cp_pnorm_to_vnorm(gpsiDevInfo, 
                                       XGLI_GS_COPY_PNORM_TO_VNORM_ON);
        }

        //
        //  If model clipping is enabled, then model clip the polygons.
        //  Use the api_data from the new struct returned from the model
        //  clip uitlity. Free the new_api_data after using.
        //
        Xgli_api_data new_api_data;
        if (ctx->getModelClipPlaneNum()) {
            if (XgliUtModelClipPgon(ctx, viewGrpItf, api_data, &new_api_data)) {
                api_data->point_data.pt_lists = 
                                          new_api_data.point_data.pt_lists;
                api_data->point_data.num_pt_lists =
                                          new_api_data.point_data.num_pt_lists;
            }
        }    

	//
	// Call hardware
	//
	pgon_info.ctx          = ctx;
        pgon_info.gpsiDevInfo  = gpsiDevInfo;
        pgon_info.cache        = cache;
        pgon_info.use_flags    = use_flags;
        pgon_info.pl           = &point_data->pt_lists[i];

        pgon_info.num_pt_lists = 1;
        pgon_info.pt_size      = point_data->pt_size;
	cache->color           = (Xgl_usgn32*)&api_data->facet_data.facet_list->facets.color_facets[i].color;
        pgon_info.facet_size   = api_data->facet_data.facet_size;
        pgon_info.facet_norm   = facet_norms;
        pgon_info.point_data   = point_data;

        if (curr_surf->surf_attrs->fill_style == XGL_SURF_FILL_SOLID)
            xgli_gs_gpsi_ctx_3d_pgon_solid(&pgon_info);
        else {
            TRACE("GS: fill style renderer not implemented yet.");
            return 0;
        }

        //
        // Handle edges if used.
        //
        if(ctx->getSurfEdgeFlag()) {
            save_pt_lists     = point_data->pt_lists;
	    save_num_pt_lists = point_data->num_pt_lists;

            point_data->pt_lists     = &point_data->pt_lists[i];
	    point_data->num_pt_lists = 1;

            cache->poly_flags = XGLI_CLOSE_FLAG;
            itfMgr->li1MultiPolyline(pd);
            cache->poly_flags = 0;

            point_data->pt_lists     = save_pt_lists;
	    point_data->num_pt_lists = save_num_pt_lists;
        }

        //
        //  Turn off copy_pnorm_to_vnorm if used.
	//  Next polygon may be the other side (front <=> back).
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
	// Next facet normal.
	//
        XGLI_INCR(facet_norms, Xgl_pt_f3d*, facet_inc);

    } // for

    if (facet_norms)
	XGLI_DELETE_ARRAY(facet_norms);

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP) {
        TRACE("XglDpCtx3dGs::li1MultiSimplePolygon## GS accelerated multi_simple_polygon posting");
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
    }


    return 1; // Was successfull
}
