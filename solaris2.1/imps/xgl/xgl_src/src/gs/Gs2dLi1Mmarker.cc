/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs2dLi1Mmarker.cc	1.15	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PrimData.h" 
#include "xgli/Context2d.h"
#include "DpCtx2dGs.h"
#include "GsMac.h"

#define XGLI_GS_2D_MMARKER_PROTO_ARGS Gpsi_dev_info*, Gpsi_ctx_cache*, \
                                      Xgli_api_point_data*
void xgli_gs_gpsi_2d_marker_point(XGLI_GS_2D_MMARKER_PROTO_ARGS);
void xgli_gs_gpsi_2d_marker_ctx(XglContext2d*, XGLI_GS_2D_MMARKER_PROTO_ARGS);

//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx2d
//     No need to overwrite if not implementing the primitives
//
int XglDpCtx2dGs::li1MultiMarker(XglPrimData* pd)
{
    //
    // Update necessary changed attributes.
    // 
    updateChangedAttrs(&XglDpCtx2dGs::handleMmarkerChanges,
                       XGLI_GS_USE_VIEW_MC_TO_CC);

    //
    // Can we be accelerated? If not, goto s/w
    //
    if (cache->no_accel_marker)
        return 0;

    //
    // get handle for API info
    //
    Xgli_api_data*       api_data     = pd->getApiData();
    Xgli_api_point_data* api_pt_data  = &api_data->point_data;

    //
    // Software pipeline can render batching factors > 2 faster.
    //
    if ((cache->marker_type == GP1_MARKER_PHIGS_CIRCLE) &&
        (api_pt_data->pt_lists->num_pts > 2))
	return 0;

    //
    //  Check for homogeneous points - goto s/w
    //
    if (api_pt_data->pt_type & XGL__HOM)
        return 0;

    if (ctx->getMarkerColorSelector() == XGL_MARKER_COLOR_POINT) {
	//
	// Make sure point type contains color!
	// Fall back is get color from the context. (Documented, for lines)
	//
	if (api_pt_data->pt_type & XGL__CLR)
            xgli_gs_gpsi_2d_marker_point(gpsiDevInfo, cache, api_pt_data);
        else
            xgli_gs_gpsi_2d_marker_ctx(ctx, gpsiDevInfo, cache, api_pt_data);

    } else
        xgli_gs_gpsi_2d_marker_ctx(ctx, gpsiDevInfo, cache, api_pt_data);


    // Only post buffer if we have to
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);


    return 1;	// successful
}


//
// If anything changed in the marker group, handle
// the changes.
//
void XglDpCtx2dGs::handleMmarkerChanges(void)
{
    // Mask of changed bits
    Xgl_usgn32 upd_bits;

    //
    // Check if marker group has changed.
    //
    if ((upd_bits = udTable.getMarkerGroup()) & XGLI_GS_MARKER_CONCERN_ATTRS)
	updateMarkerAttrs(upd_bits, udTable);

    // 
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS)
	updateGeneralAttrs(upd_bits, udTable);
}


void xgli_gs_gpsi_2d_marker_ctx(
    XglContext2d*        ctx,
    Gpsi_dev_info*       gpsiDevInfo, 
    Gpsi_ctx_cache*      cache,
    Xgli_api_point_data* api_pt_data)
{
    register Shmem_t    *sp;
    register float      *gptr;                  // Geometry data pointer
    register int         n;
             int         pts_left, space_left;
    register Xgl_usgn32  ptr_inc = api_pt_data->pt_size;
    register Xgl_pt_type pt_type = api_pt_data->pt_type;

    //
    // Set the marker color, if not already done so previously.
    // Need to set correctly if changed in somewhere else (possibly in 
    // some other primative). Then, update the cache current color flag.
    //
    if (! (cache->current_color & XGLI_GS_GP_COLOR_MARKER)) {
        const Xgl_color& marker_color = ctx->getMarkerColor();
	XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, marker_color);

	//
	// Set cache to indicate marker color is loaded.
	//
        XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_MARKER);
    }

    //
    // Markers can have only one point list.
    //
    pts_left = (int)api_pt_data->pt_lists[0].num_pts;

    gptr = (float*)((char*) api_pt_data->pt_lists[0].pts.f2d + 
                            api_pt_data->geom_offset);

    //
    //  Work out how many markers we can write into the current buffer.
    //  The marker header is broken down thus:
    //         	GP1_XF_MARKER_FLT_3D:	2 bytes
    //         	scale:			2
    //          offset:                 4
    //         	GP1_MARKER_*		2
    //         	marker description	*
    //         	number of points	2
    //

    if (gpsiDevInfo->bytes_left < (7*sizeof(Shmem_t) + cache->marker_size
					    + pts_left*2*sizeof(float)))
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

    for(;;) {
	space_left = (gpsiDevInfo->bytes_left - 7*sizeof(Shmem_t) 
                                              - cache->marker_size)
						           / (2*sizeof(float));
	n = XGLI_GS_MIN(pts_left, space_left);
	pts_left -= n;
	sp = gpsiDevInfo->current_ptr;

	//
	//  Write out the header.
	//
	*sp++ = GP1_XF_POINT_FLT_2D;
	*sp++ = cache->marker_scale;
	*sp++ = 0;
	*sp++ = 0;
	*sp++ = cache->marker_type;

	//
	// If this is a user-defined marker, then load in the description.
	//
	/* 
	 * User defined markers skipped in XglDpCtx2dGs::li1MultiMarker
	 *
	if (cache->marker_type == GP1_MARKER_LINE) {

	    Shmem_t    *tmp;	// Temp shmem ptr - we can't do &sp

	    tmp = sp;
            // See Gs3dLi1Mmarker.cc for xgli_gs_gpsi_load_marker_ln()
	    xgli_gs_gpsi_load_marker_ln(ctx, &tmp);
	    sp = tmp;
	}
	 */
	*sp++ = n;

	while (n--) {
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, sp, gptr);
	    XGLI_INCR(gptr, float*, ptr_inc);
	}

	if (pts_left) {
	    gpsiDevInfo->current_ptr = sp;
	    xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
	} else
	    break;
    }

    gpsiDevInfo->bytes_left -= (sp - gpsiDevInfo->current_ptr)*sizeof(Shmem_t);
    gpsiDevInfo->current_ptr = sp;
}


void xgli_gs_gpsi_2d_marker_point(Gpsi_dev_info*       gpsiDevInfo, 
                                  Gpsi_ctx_cache*      cache,
				  Xgli_api_point_data* api_pt_data)
{
    register Shmem_t    *sp;
    register float      *gptr;                  // Geometry data pointer
    register Xgl_color  *cptr;                  // Color data pointer
    register int         n;
             int         pts_left, space_left, pt_size;
    register Xgl_usgn32  ptr_inc = api_pt_data->pt_size;
    register Xgl_pt_type pt_type = api_pt_data->pt_type;

    pt_size = cache->marker_size + 7*sizeof(Shmem_t) + 5*sizeof(float);

    //
    // Clear the color.
    //   Would it be faster to test if color is XGLI_GS_GP_COLOR_UNDEFINED.
    //   If so, ignore any color flag update?
    //
    // Set cache to indicate that marker color is not defined.
    XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);

    //
    // Markers can have only one point list.
    //
    pts_left = (int)api_pt_data->pt_lists[0].num_pts;

    gptr = (float*)((char*) api_pt_data->pt_lists[0].pts.f2d + 
                            api_pt_data->geom_offset);
    cptr = (Xgl_color*) ((char*) api_pt_data->pt_lists[0].pts.f2d + 
                                 api_pt_data->color_offset);

    for(;;) {

        //
        //  Work out how many markers we can write into the current buffer.
        //  The marker header is broken down thus:
        //         	GP1_XF_MARKER_FLT_3D:	2 bytes
        //         	scale:			2
	//              offset:                 4
        //         	GP1_MARKER_*		2
        //         	marker description	*
        //         	number of points	2
        //

        space_left = gpsiDevInfo->bytes_left / pt_size;

	n = XGLI_GS_MIN(pts_left, space_left);
	pts_left -= n;
	sp = gpsiDevInfo->current_ptr;

	while (n--) {

	    //
	    // Write out the color.
	    //
	    *sp++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_TRIPLE;
            XGLI_GS_GPSI_PUT_3F(sp, cptr);
            XGLI_INCR(cptr, Xgl_color*, ptr_inc);

	    //
	    //  Write out the header.
	    //
	    *sp++ = GP1_XF_POINT_FLT_3D;
	    *sp++ = cache->marker_scale;
	    *sp++ = 0;
	    *sp++ = 0;
	    *sp++ = cache->marker_type;

	    //
	    // If this is a user-defined marker, then load in the description.
	    //
	    /* 
	     * User defined markers skipped in XglDpCtx2dGs::li1MultiMarker
	     *
	    if (cache->marker_type == GP1_MARKER_LINE) {

	        Shmem_t    *tmp;	// Temp shmem ptr - we can't do &sp

	        tmp = sp;
                // See Gs3dLi1Mmarker.cc for xgli_gs_gpsi_load_marker_ln()
	        xgli_gs_gpsi_load_marker_ln(ctx, &tmp);
	        sp = tmp;
	    }
	     */
	    *sp++ = 1;                  // One color marker comming up!

	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, sp, gptr);
	    XGLI_INCR(gptr, float*, ptr_inc);
	}
    
	if (pts_left) {
	    gpsiDevInfo->current_ptr = sp;
	    xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
	} else
	    break;
    
    }
    gpsiDevInfo->bytes_left -= (sp - gpsiDevInfo->current_ptr)*sizeof(Shmem_t);
    gpsiDevInfo->current_ptr = sp;
}
