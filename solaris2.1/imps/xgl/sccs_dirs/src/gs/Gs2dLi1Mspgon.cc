/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs2dLi1Mspgon.cc	1.13	92/10/23 SMI"	/* SOURCE	*/

//
// Gs2dLi1Mspgon.cc - 2D multi simple polygon routines
//
// li1MultiSimplePolygon             - API level setup routine
// xgli_gs_gpsi_ctx_2d_mspgon        - Renders context and facet 
//			       	       colored multi_simple_polygons.
// xgli_gs_gpsi_ctx_2d_hollow        - API level setup for hollow polygons
// XGLI_GS_GPSI_CTX_2D_2PASS         - API level setup for 2 pass rendering
//

#include "xgli/Context2d.h"
#include "xgli/PgonClass.h"
#include "xgli/PrimData.h" 
#include "xgli/ItfMgr2d.h"
#include "DpCtx2dGs.h" 
#include "GsMac.h"


void xgli_gs_gpsi_ctx_2d_pgon_solid(Xgli_gs_pgon_info*);
// void xgli_gs_gpsi_ctx_2d_pgon_hollow(Xgli_gs_pgon_info*);


//
// li1Polygon          - API level setup routine
//
int XglDpCtx2dGs::li1MultiSimplePolygon(XglPrimData* pd)
{
    TRACE("XglDpCtx2dGs::li1MultiSimplePolygon()");

    //
    // Update necessary changed attributes.
    // 
    updateChangedAttrs(&XglDpCtx2dGs::handlePgonChanges,
                       XGLI_GS_USE_VIEW_MC_TO_CC);

    //
    // Were we accelerated before? If not accelerated, goto s/w
    //
    if (cache->no_accel_surf)
        return 0;

    //
    // Get handle for API info
    //
    Xgli_api_data*       api_data = pd->getApiData();
    Xgli_api_point_data* point_data  = &api_data->point_data;

    //
    // Check for homogeneous points - goto s/w
    // Homogenious points must be done in software
    //
    if (point_data->pt_type & XGL__HOM)
        return 0;

    //
    // If polygons use edges, set current stroke group to contain edge info.
    //
    if (ctx->getSurfEdgeFlag())
        ctx->assignCurStrokeAsEdge();

    Shmem_t              gp_cmd;       // Command to send to the renderer.
    Xgli_api_facet_data* facet_data    = &(api_data->facet_data);
    Xgl_facet_list*      base_fct_list = facet_data->facet_list;
    Xgl_facet_list       fct_list;
    Xgl_boolean          context_colored; // Or facet colored
    const Xgli_surf_face_attr* surf = ctx->getSurfFrontFaceAttr();
    Xgl_usgn32           i;


    gp_cmd = GP1_XF_PGON_FLT_2D | GP1_SHADE_CONSTANT;

    facet_data->facet_list = &fct_list;

    context_colored = (base_fct_list->facet_type == XGL_FACET_NONE) ||
                   (ctx->getSurfFrontColorSelector() == XGL_SURF_COLOR_CONTEXT);

    if (context_colored) {
        cache->color = NULL;

        //
        // Set the surface color, if not already done so previously.
        // Need to set correctly if changed in somewhere else (possibly in 
        // some other primative). Then, update the cache current color flag.
        //
        if (! (cache->current_color & XGLI_GS_GP_COLOR_SURF)) {
	    const Xgl_color& surf_color = ctx->getSurfFrontColor();

            XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, surf_color);
            cache->current_color = XGLI_GS_GP_COLOR_SURF;
        }
    }

    //
    // Loop through all point lists.
    //
    Xgli_gs_pgon_info pgon_info;
    Xgl_pt_list*      save_pt_lists;
    Xgl_usgn32        save_num_pt_lists;
    for(i = 0; i < point_data->num_pt_lists; i++) {
 
	if (!context_colored) {               // Must be facet colored.
	   fct_list.facets.color_facets = base_fct_list->facets.color_facets +i;
	   cache->color = (Xgl_usgn32*)&fct_list.facets.color_facets->color;
        }
 
	cache->pt_data = (Xgl_usgn32*)point_data;

        // Test for GP size limit and buffer size limit.
        if (point_data->pt_lists->num_pts > 300 || 
	    point_data->pt_lists->num_pts * 
	    2 * sizeof (float) + 3 * sizeof (Shmem_t) >
	    NUM_BLOCKS * BLOCK_SIZE  - 4 * sizeof (Shmem_t)) {

            return 0;                        // GS can't accelerate all these.

        } 
	
        //
        // Check to see if DIVIDE_QUADS should be set.
        // Two possible cases:
        //   If the user told us XGL_FACET_FLAG_SHAPE_CONVEX or number
        //   the of points is ( > 3) and ( < 25) and computed to be convex.
        //
        // It is actually slower to use DIVIDE_QUADS if points > 25 or < 3.
        //
        Xgl_usgn32 num_pts = point_data->pt_lists->num_pts;
        if ((api_data->flags & XGL_FACET_FLAG_SHAPE_CONVEX) ||
            (num_pts > 3) && (num_pts < 25) &&
            (XgliUtClassifyPgon(point_data, NULL) & XGL_PGON_TRISTAR))
            gp_cmd |= GP2_DIVIDE_QUADS;
        else
            gp_cmd &= ~GP2_DIVIDE_QUADS;

	//
        // Call hardware
	//
        pgon_info.ctx          = ctx;
        pgon_info.gpsiDevInfo  = gpsiDevInfo;
        pgon_info.cache        = cache;
	pgon_info.gp_cmd       = gp_cmd;

        pgon_info.num_pt_lists = 1;
        pgon_info.pl           = &point_data->pt_lists[i];
        pgon_info.pt_size      = point_data->pt_size;
        pgon_info.point_data   = point_data;

	if (surf->fill_style == XGL_SURF_FILL_SOLID)
            xgli_gs_gpsi_ctx_2d_pgon_solid(&pgon_info);

	else
	    TRACE("GS - file style not implemented yet.");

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

    } // while

    // Only post buffer if we have to - edges could have posted too.
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP) {
        TRACE("XglDpCtx2dGs::li1Polygon## GS accelerated polyGON posting");
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
    }

    return 1;
}
