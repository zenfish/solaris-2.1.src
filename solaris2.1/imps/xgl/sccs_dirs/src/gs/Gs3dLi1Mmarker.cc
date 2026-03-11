/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs3dLi1Mmarker.cc	1.31	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Context3d.h"
#include "xgli/PrimData.h" 
#include "xgli/Utils3d.h"
#include "xgli/Marker.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"


#define XGLI_GS_3D_MMARKER_PROTO_ARGS Gpsi_dev_info*, Gpsi_ctx_cache*, \
                                      Xgli_api_point_data*
void xgli_gs_gpsi_3d_marker_point(XGLI_GS_3D_MMARKER_PROTO_ARGS);
void xgli_gs_gpsi_3d_marker_ctx(XglContext*, XGLI_GS_3D_MMARKER_PROTO_ARGS);


int XglDpCtx3dGs::li1MultiMarker(XglPrimData* pd)
{
    //
    // Update necessary changed attributes.
    // 
    updateChangedAttrs3d(&XglDpCtx3dGs::handleMmarkerChanges,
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

    //
    //  If model clipping is enabled, then model clip the Mmarker. 
    //  Use the api_data from the new struct returned from the model
    //  clip uitlity. Free the new_api_data after using.
    //
    Xgli_api_data new_api_data;
    if (ctx->getModelClipPlaneNum()) {
        if (XgliUtModelClipMarker(ctx, viewGrpItf, api_data, &new_api_data)) {
            api_data->point_data.pt_lists = new_api_data.point_data.pt_lists;
            api_data->point_data.num_pt_lists =
                                        new_api_data.point_data.num_pt_lists;
        }
    }    

    if (ctx->getMarkerColorSelector() == XGL_MARKER_COLOR_POINT) {
	//
	// Make sure point type contains color!
	// Fall back is get color from the context. (Documented, for lines)
	//
	if (api_pt_data->pt_type & XGL__CLR)
            xgli_gs_gpsi_3d_marker_point(gpsiDevInfo, cache, api_pt_data);
        else
            xgli_gs_gpsi_3d_marker_ctx(ctx, gpsiDevInfo, cache, api_pt_data);

    } else
        xgli_gs_gpsi_3d_marker_ctx(ctx, gpsiDevInfo, cache, api_pt_data);

    //
    //  Free any data malloc'ed during model clipping
    //
    if (ctx->getModelClipPlaneNum()) {
        Xgl_pt_list* pt_list;

        pt_list = new_api_data.point_data.pt_lists;
        XGLI_GS_FREE(Xgl_pt_f3d, pt_list->pts.f3d);
    }

    // Only post buffer if we have to
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);


    return 1;	// successful
}


//
// If anything changed in the marker group, handle
// the changes.
//
void XglDpCtx3dGs::handleMmarkerChanges(void)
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
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS_3D)
	updateGeneralAttrs3d(upd_bits);

    if ((upd_bits = udTable.getDepthCueGroup()) & XGLI_GS_DEPTH_CUE_CONCERN_ATTRS_3D)
	updateDepthCueAttrs3d(upd_bits);
}


void xgli_gs_gpsi_3d_marker_ctx(
    XglContext*          ctx,
    Gpsi_dev_info*       gpsiDevInfo, 
    Gpsi_ctx_cache*      cache,
    Xgli_api_point_data* pt_data)
{
    register Shmem_t    *sp;
    register float      *gptr;                  // Geometry data pointer
    register int         n;
             int         pts_left, space_left;
    register Xgl_usgn32  ptr_inc = pt_data->pt_size;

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
    pts_left = (int)pt_data->pt_lists[0].num_pts;

    gptr = (float*)((char*) pt_data->pt_lists[0].pts.f3d + 
                            pt_data->geom_offset);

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
					    + pts_left*3*sizeof(float)))
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

    for(;;) {
	space_left = (gpsiDevInfo->bytes_left - 7*sizeof(Shmem_t) 
                                              - cache->marker_size)
						           / (3*sizeof(float));
	n = XGLI_GS_MIN(pts_left, space_left);
	pts_left -= n;
	sp = gpsiDevInfo->current_ptr;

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
	 * User defined markers skipped in XglDpCtx3dGs::li1MultiMarker
	 *
	if (cache->marker_type == GP1_MARKER_LINE) {

	    Shmem_t    *tmp;	// Temp shmem ptr - we can't do &sp

	    tmp = sp;
	    xgli_gs_gpsi_load_marker_ln(ctx, &tmp);
	    sp = tmp;
	}
	 */
	*sp++ = n;

	while (n--) {
	    XGLI_GS_GPSI_PUT_3F(sp, gptr);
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


void xgli_gs_gpsi_3d_marker_point(Gpsi_dev_info*       gpsiDevInfo, 
                                  Gpsi_ctx_cache*      cache,
                                  Xgli_api_point_data* pt_data)
{
    register Shmem_t    *sp;
    register float      *gptr;                  // Geometry data pointer
    register Xgl_color  *cptr;                  // Color data pointer
    register int         n;
             int         pts_left, space_left, pt_size;
    register Xgl_usgn32  ptr_inc = pt_data->pt_size;


    pt_size = cache->marker_size + 7*sizeof(Shmem_t) + 6*sizeof(float);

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
    pts_left = (int)pt_data->pt_lists[0].num_pts;

    gptr = (float*)((char*) pt_data->pt_lists[0].pts.f3d + 
                            pt_data->geom_offset);
    cptr = (Xgl_color*) ((char*) pt_data->pt_lists[0].pts.f3d + 
                                 pt_data->color_offset);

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
	     * User defined markers skipped in XglDpCtx3dGs::li1MultiMarker
	     *
	    if (cache->marker_type == GP1_MARKER_LINE) {

	        Shmem_t    *tmp;	// Temp shmem ptr - we can't do &sp

	        tmp = sp;
	        xgli_gs_gpsi_load_marker_ln(ctx, &tmp);
	        sp = tmp;
	    }
	     */
	    *sp++ = 1;                  // One color marker comming up!

	    XGLI_GS_GPSI_PUT_3F(sp, gptr);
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

//
//  Copy a user-defined marker description into shared memory.
// 	NB: Later this can be optimized to copy into host memory only when
// 	    the marker, or the description changes.
//
//  This routine untested since user defined markers 
//  skipped in XglDpCtx3dGs::li1MultiMarker
//  This routine untested.
//
void xgli_gs_gpsi_load_marker_ln(XglContext* ctx, Shmem_t **sp_in)
{
    register Shmem_t         **sp;
    register Xgl_pt_f2d       *gptr;             // Geometry data pointer
    register float             scale;
    register int               n;
             Shmem_t          *p1;
             int               i;
             Xgl_pt_list_list *desc = NULL;

    sp = sp_in;
    scale = ctx->getMarkerScaleFactor();

    XglMarker* marker = ctx->getMarker();
    marker->getDescription(desc);

    *(*sp)++ = (short)desc->num_pt_lists;
    for (i = 0; i < desc->num_pt_lists; i++) {
	n  = (int)desc->pt_lists[i].num_pts;
	gptr = desc->pt_lists[i].pts.f2d;
	p1 = *sp;
	while (n--) {
	    *(*sp)++ = 0;

	    //
	    // Scale the user points by the marker scale factor.
	    //
	    *(*sp)++ = (int)(scale * gptr->x);	// x
	    *(*sp)++ = (int)(scale * gptr->y);	// y
	}

	//
	// Now go back and change the first flag to a "move".
	//
	*p1 = 1;
    }
}
