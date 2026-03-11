/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs2dLi1Pgon.cc	1.17	92/10/23 SMI"	/* SOURCE	*/

//
// Gs2dLi1Pgon.cc - 2D simple polygon routines
//
// li1Polygon                        - API level setup routine
// xgli_gs_gpsi_ctx_2d_pgon_solid    - Renders context and facet 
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
int XglDpCtx2dGs::li1Polygon(XglPrimData* pd)
{
    TRACE("XglDpCtx2dGs::li1Polygon()");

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
    // If polygon uses edges, set current stroke group to contain edge info.
    //
    if (ctx->getSurfEdgeFlag())
	ctx->assignCurStrokeAsEdge();

 
    Shmem_t              gp_cmd;       // Command to send to the renderer.
    Xgl_usgn32           num_pl        = point_data->num_pt_lists;
    Xgl_pt_list*         base_pl       = point_data->pt_lists;
    Xgli_api_facet_data* facet_data    = &(api_data->facet_data);
    Xgl_facet_list*      base_fct_list = facet_data->facet_list;
    Xgl_facet_list       fct_list;
    register int         i;
    register Xgl_usgn32  total_pts;
    Xgl_boolean          context_colored; // Or facet colored
    const Xgli_surf_face_attr* surf = ctx->getSurfFrontFaceAttr();

    gp_cmd = GP1_XF_PGON_FLT_2D | GP1_SHADE_CONSTANT;

    facet_data->facet_list = &fct_list;

    context_colored = (base_fct_list->facet_type == XGL_FACET_NONE) ||
                   (ctx->getSurfFrontColorSelector() == XGL_SURF_COLOR_CONTEXT);

    point_data->pt_lists = base_pl;
    if (context_colored)
        cache->color = NULL;
    else {                               // Must be facet colored.
	fct_list.facets.color_facets = base_fct_list->facets.color_facets;
	cache->color = (Xgl_usgn32*)&fct_list.facets.color_facets->color;
    }
 
    cache->pt_data = (Xgl_usgn32*)point_data;

    for(total_pts = 0, i = 0; i < num_pl; i++)
	total_pts += base_pl[i].num_pts;
    point_data->total_pts = total_pts;

    //
    // Test for GP size limit and buffer size limit.
    //
    if (total_pts > 300 || total_pts * 2 * sizeof(float) + 3 * sizeof(Shmem_t) >
	                   NUM_BLOCKS * BLOCK_SIZE  - 4 * sizeof (Shmem_t)) {

        return 0;                        // GS can't accelerate all these.

    }
    
    //
    // Check to see if DIVIDE_QUADS can and should be set.
    // Two possible cases:
    //   If the user told us XGL_FACET_FLAG_SHAPE_CONVEX or
    //   number the of points is ( < 25) and ( > 3) and computed to be convex.
    //
    // It is actually slower to use DIVIDE_QUADS if points > 25 or < 3.
    //
    Xgl_usgn32 num_pts = point_data->pt_lists->num_pts;
    if ((api_data->flags & XGL_FACET_FLAG_SHAPE_CONVEX) ||
        (num_pts < 25) && (num_pts > 3) &&
        (XgliUtClassifyPgon(point_data, NULL) & XGL_PGON_TRISTAR))
        gp_cmd |= GP2_DIVIDE_QUADS;
    else
        gp_cmd &= ~GP2_DIVIDE_QUADS;

    //
    // Call hardware renderer.
    //
    Xgli_gs_pgon_info pgon_info;
    pgon_info.ctx          = ctx;
    pgon_info.gpsiDevInfo  = gpsiDevInfo;
    pgon_info.cache        = cache;
    pgon_info.gp_cmd       = gp_cmd;

    pgon_info.num_pt_lists = point_data->num_pt_lists;
    pgon_info.pl           = point_data->pt_lists;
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
        cache->poly_flags = XGLI_CLOSE_FLAG;
        itfMgr->li1MultiPolyline(pd);
        cache->poly_flags = 0;
    }

    //
    // Only post buffer if we have to - edges could have posted too.
    //
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP) {
        TRACE("XglDpCtx2dGs::li1Polygon## GS accelerated polyGON posting");
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
    }

    return 1;
}

void XglDpCtx2dGs::handlePgonChanges(void)
{
    TRACE("XglDpCtx2dGs::handlePgonChanges");
    Xgl_usgn32 upd_bits;     // Mask of change bits

    //
    // Check if surface front group has changed.
    //
    if ((upd_bits = udTable.getSurfFrontGroup()) & 
                                               XGLI_GS_SURF_FACE_CONCERN_ATTRS)
        updateSurfFaceAttrs(upd_bits, udTable, ctx->getSurfFrontFaceAttr());
 
    // 
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getSurfGeneralGroup()) & 
                                                XGLI_GS_SURF_GEN_CONCERN_ATTRS)
        updateSurfGeneralAttrs(upd_bits, udTable);

    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS)
	updateGeneralAttrs(upd_bits, udTable);
}


//
// xgli_gs_gpsi_ctx_2d_pgon - Renders context and facet colored polygons.
//

void xgli_gs_gpsi_ctx_2d_pgon_solid(Xgli_gs_pgon_info* pgon_info)
{
    TRACE("xgli_gs_gpsi_ctx_2d_pgon_solid()");

             Gpsi_dev_info*  gpsiDevInfo = pgon_info->gpsiDevInfo;
             Gpsi_ctx_cache* cache      = pgon_info->cache;
    register Shmem_t         gp_cmd     = pgon_info->gp_cmd;
    Xgli_api_point_data     *point_data = pgon_info->point_data;
             Xgl_pt_list    *pl         = pgon_info->pl;
    register Xgl_usgn32      pt_inc     = pgon_info->pt_size;
    register Xgl_pt_type     pt_type    = point_data->pt_type;
    register Xgl_usgn32      num_pt_lists = pgon_info->num_pt_lists;
    register Xgl_pt_f2d     *points;
    register Shmem_t        *ptr;
	     int             byte_usage;
    register int             i;
    register int             j;

    // Set facet color, if necessary
    if (cache->color) {
	const Xgl_color& facet_color = *(const Xgl_color*)cache->color;
        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, facet_color);
        cache->current_color =  XGLI_GS_GP_COLOR_UNDEFINED; 

    } else                                     // Must be context color.
        //
        // Set the surface color, if not already done so previously.
        // Need to set correctly if changed in somewhere else (possibly in 
        // some other primative). Then, update the cache current color flag.
        //
        if (! (cache->current_color & XGLI_GS_GP_COLOR_SURF)) {
	    const Xgl_color& surf_color = pgon_info->ctx->getSurfFrontColor();

            XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, surf_color);
            cache->current_color = XGLI_GS_GP_COLOR_SURF;
        }

    //
    // See if there is room in the current buffer
    //
    byte_usage = (int)(point_data->total_pts * 2 * sizeof(float) + 
		       (num_pt_lists + 2) * sizeof(Shmem_t));

    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, ((int)byte_usage));

    ptr = gpsiDevInfo->current_ptr;

    //
    // Send down the info to the GP
    //
    *ptr++ = gp_cmd;

    //
    // Number of bounds.
    //
    *ptr++ = (Shmem_t)num_pt_lists;

    //
    // Number of points in each bound.
    //
    for(i = 0; i < num_pt_lists; i++)
        *ptr++ = (Shmem_t)pl[i].num_pts;

    //
    // Send down points for each bound
    //
    for (i = 0; i < num_pt_lists; i++) {
        points = (Xgl_pt_f2d*)pl[i].pts.f2d;
        for(j = 0; j < pl[i].num_pts; j++) {
            XGLI_GS_GPSI_PUT_2D_PT(pt_type, ptr, points);
	    XGLI_INCR(points, Xgl_pt_f2d*, pt_inc);
        }
    }

    gpsiDevInfo->current_ptr = ptr;
}
