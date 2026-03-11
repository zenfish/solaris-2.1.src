//
// Copyright (c) 1992 by Sun Microsystems, Inc.
//

#pragma ident	"@(#)Gs3dLi1Mpline.cc	1.31	92/10/23 SMI"	// SOURCE

//
// Contains the setup code and low level renderers for 3d multipolylines
//
// li1MultiPolyline                       - API level 3D polyline routine
// xgli_gs_gpsi_ctx_3d_pline_simple       - draws context colored polylines
// xgli_gs_gpsi_ctx_3d_pline_flag         - draws polylines with flag data
// xgli_gs_gpsi_ctx_3d_pline_color        - draws polylines with color data
// xgli_gs_gpsi_ctx_3d_pline_color_flag   - draws polylines with color and 
//                                          flag data
// xgli_gs_gpsi_ctx_3d_pline_color_interp - draws polylines with interpolated 
//                                          color data
// xgli_gs_gpsi_ctx_3d_pline_color_interp_flag - draws polylines with 
//                                          interpolated color and flag data
//

#include "xgli/PrimData.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/Utils3d.h"
#include "DpCtx3dGs.h" 
#include "GsMac.h"


extern int  xgli_gs_gpsi_set_line_pattern(Gpsi_dev_info*, 
					  Gpsi_ctx_cache*,
				          XglLinePattern*);

// Prototype arguments for 3d multi_simple_polyline renderers.
#define XGLI_GS_3D_MSPLINE_PROTO_ARGS Gpsi_dev_info*, Gpsi_ctx_cache*, \
                                      Xgli_api_point_data*
void xgli_gs_gpsi_ctx_3d_pline_simple(XGLI_GS_3D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_3d_pline_flag(XGLI_GS_3D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_3d_pline_color(XGLI_GS_3D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_3d_pline_color_flag(XGLI_GS_3D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_3d_pline_color_interp(XGLI_GS_3D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_3d_pline_color_interp_flag(XGLI_GS_3D_MSPLINE_PROTO_ARGS);


//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//     return 0 defaults to software pipeline
//

void xgli_gs_gpsi_ctx_3d_pline2(XglContext3d*         ctx,
				Gpsi_dev_info*        gdi, 
				Gpsi_ctx_cache*       cache, 
				Xgli_api_point_data*  api_pt_data)
{
    if (ctx->getCurrentStroke()->getColorSelector() == XGL_LINE_COLOR_CONTEXT) {
            TRACE("xgli_gs_gpsi_ctx_3d_pline_simple();");
	    xgli_gs_gpsi_ctx_3d_pline_simple(gdi, cache, api_pt_data);

    } else {
        Xgl_boolean interpolate = ctx->getLineColorInterp();

        switch (api_pt_data->pt_type) {
            case XGL_PT_F3D:
            case XGL_PT_NORMAL_F3D:
                TRACE("xgli_gs_gpsi_ctx_3d_pline_simple();");
                xgli_gs_gpsi_ctx_3d_pline_simple(gdi, cache, api_pt_data);
	        break;

            case XGL_PT_COLOR_F3D:
            case XGL_PT_COLOR_NORMAL_F3D:
	        if (interpolate) {            // Colors between verticies.
                    TRACE("xgli_gs_gpsi_ctx_3d_pline_color_interp();");
                    xgli_gs_gpsi_ctx_3d_pline_color_interp(gdi, cache,
		                                           api_pt_data);
	        } else {
                    TRACE("xgli_gs_gpsi_ctx_3d_pline_color();");
                    xgli_gs_gpsi_ctx_3d_pline_color(gdi, cache, api_pt_data);
	        }
	        break;

            case XGL_PT_FLAG_F3D:
            case XGL_PT_DATA_F3D:
            case XGL_PT_FLAG_DATA_F3D:
            case XGL_PT_NORMAL_FLAG_F3D:
            case XGL_PT_NORMAL_DATA_F3D:
            case XGL_PT_NORMAL_FLAG_DATA_F3D:
	        // If DATA is available, let software pipeline handle it.
	        // Use the FLAG info.
                TRACE("xgli_gs_gpsi_ctx_3d_pline_flag();");
                xgli_gs_gpsi_ctx_3d_pline_flag(gdi, cache, api_pt_data);
	        break;

            case XGL_PT_COLOR_FLAG_F3D:
            case XGL_PT_COLOR_DATA_F3D:
            case XGL_PT_COLOR_FLAG_DATA_F3D:
            case XGL_PT_COLOR_NORMAL_FLAG_F3D:
            case XGL_PT_COLOR_NORMAL_DATA_F3D:
            case XGL_PT_COLOR_NORMAL_FLAG_DATA_F3D:
	        // If DATA is available, let software pipeline handle it.
	        // Use the FLAG info.
	        if (interpolate) {            // Colors between verticies.
                    TRACE("xgli_gs_gpsi_ctx_3d_pline_color_interp_flag();");
                    xgli_gs_gpsi_ctx_3d_pline_color_interp_flag(gdi, cache,
		                                                api_pt_data);
	        } else {
                    TRACE("xgli_gs_gpsi_ctx_3d_pline_color_flag();");
                    xgli_gs_gpsi_ctx_3d_pline_color_flag(gdi, cache, api_pt_data);
	        }
	        break;
        } // switch(pt_type)
    }
}

//
// li1MultiPolyline - API level 3D polyline routine
//
// Gets everything ready to call the needed low level renderer to draw
// polylines.
//
int XglDpCtx3dGs::li1MultiPolyline(XglPrimData* pd)
{
    TRACE("XglDpCtx3dGs::li1MultiPolyline");

    //
    // Update necessary changed attributes.
    // 
    updateChangedAttrs3d(&XglDpCtx3dGs::handleMplineChanges,
                         XGLI_GS_USE_VIEW_MC_TO_CC);

    //
    // Can we be accelerated? If not, goto s/w
    //
    if (cache->no_accel_stroke)
        return 0;


    //
    // get handle for API info
    //
    Xgli_api_data*       api_data    = pd->getApiData();
    Xgli_api_point_data* api_pt_data = &api_data->point_data;

    //
    //  Check for homogeneous points - goto s/w
    //
    if (api_pt_data->pt_type & XGL__HOM)
        return 0;

    //
    //  If model clipping is enabled, then model clip the mpline. 
    //  Use the api_data from the new struct returned from the model
    //  clip uitlity. Free the new_api_data after using.
    //
    Xgli_api_data new_api_data;
    if (ctx->getModelClipPlaneNum()) {
        if (XgliUtModelClipMpline(ctx, viewGrpItf, api_data, &new_api_data)) {
            api_data->point_data.pt_lists = new_api_data.point_data.pt_lists;
            api_data->point_data.num_pt_lists =
                                        new_api_data.point_data.num_pt_lists;
        }
    }    

    TRACE("XglDpCtx3dGs::li1MultiPolyline## GS accelerated multipolyline");

    //
    // General initialization
    //
    const XglStrokeGroup3d* cur_stroke = ctx->getCurrentStroke();

    //
    // For current_color cache test
    //
    Xgl_usgn8 color_type = XGLI_GS_GP_COLOR_STROKE;

    //
    // If alt_patterned line, draw alt color as a solid first, then
    // continue normally
    // 
    // !! TODO: this optimization only works with ROP == COPY
    //          change to use inver pattern?
    //

    Xgl_line_style style = cur_stroke->getStyle();
    if (style == XGL_LINE_ALT_PATTERNED) {
        // 
	// Load alt pattern color and set line pattern to solid
	// 

       const Xgl_color& alt_color = cur_stroke->getAltColor();
       XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, alt_color)

       XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, WORD_SIZE * 4);
      
       *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_TEX;
       *gpsiDevInfo->current_ptr++ = 0;
       *gpsiDevInfo->current_ptr++ = 0;
       *gpsiDevInfo->current_ptr++ = 0;

       // Set cache to indicate alt (non standard)  color is loaded
       XGLI_GS_GPSI_SET_COLOR_FLAG (cache, XGLI_GS_GP_COLOR_UNDEFINED);

       // pattern no longer set
       cache->lpat = NULL;

       //
       // Call proper renderer
       //
       xgli_gs_gpsi_ctx_3d_pline2(ctx,
				  gpsiDevInfo,
				  cache,
				  api_pt_data);
    }

    //
    // Set line pattern, if needed 
    //
    Xgl_lpat line_pattern = cur_stroke->getPattern();
    if ((cache->lpat != line_pattern) && style != XGL_LINE_SOLID) {
        xgli_gs_gpsi_set_line_pattern(gpsiDevInfo, 
				      cache,
				      ctx->getLinePattern());
    } else
      if (style == XGL_LINE_SOLID && cache->lpat != NULL) {
	  cache->lpat = NULL;
	  XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, sizeof (Shmem_t) * 4);
	  *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_TEX;
	  *gpsiDevInfo->current_ptr++ = 0;
	  *gpsiDevInfo->current_ptr++ = 0;
	  *gpsiDevInfo->current_ptr++ = 0;
      }

    // Set color, if not already loaded
    if (!(cache->current_color & color_type) || 
	 (cache->pt_type != api_pt_data->pt_type)) {
        const Xgl_color& line_color = cur_stroke->getColor();
        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, line_color)

        // Set cache to indicate that line color is loaded
        XGLI_GS_GPSI_SET_COLOR_FLAG (cache, color_type);

        // Set cache to indicate which point type was last used for color.
	cache->pt_type = api_pt_data->pt_type;
    }

    // Call proper renderer
    xgli_gs_gpsi_ctx_3d_pline2(ctx,
			       gpsiDevInfo,
			       cache,
			       api_pt_data);

    //
    //  Free any data malloc'ed during model clipping
    //
    if (ctx->getModelClipPlaneNum()) {
        Xgl_usgn32   i, nlists;
        Xgl_pt_list* pt_list;

        pt_list = new_api_data.point_data.pt_lists;
        nlists  = new_api_data.point_data.num_pt_lists;
        for (i = 0; i < nlists; i++, pt_list++)
            XGLI_GS_FREE(Xgl_pt_f3d, pt_list->pts.f3d);
        XGLI_GS_FREE(Xgl_pt_list, new_api_data.point_data.pt_lists);
    }

    // Check for color point type
    if (cache->color)
        // Set cache to indicate no primitive  color is loaded
        XGLI_GS_GPSI_SET_COLOR_FLAG (cache, XGLI_GS_GP_COLOR_UNDEFINED);


    TRACE("XglDpCtx3dGs::li1MultiPolyline## GS accelerated multipolyline posting");
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP && !XGLI_GS_DO_EDGES(cache))
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

    return 1;   // Was successful
}


void XglDpCtx3dGs::handleMplineChanges(void)
{
    TRACE("XglDpCtx3dGs::handleMplineChanges");

    // 
    // Mask of changed bits
    // 
    Xgl_usgn32 upd_bits;

    // 
    // Check if line group has changed.
    // 
    if ((upd_bits = udTable.getLineGroup()) & XGLI_GS_STROKE_CONCERN_ATTRS)
        updateStrokeAttrs(upd_bits, ctx->getCurrentStroke(), udTable);

    // 
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS_3D)
	updateGeneralAttrs3d(upd_bits);

    if ((upd_bits = udTable.getDepthCueGroup()) & XGLI_GS_DEPTH_CUE_CONCERN_ATTRS_3D)
	updateDepthCueAttrs3d(upd_bits);
}

//
// xgli_gs_gpsi_ctx_3d_pline_simple - draws context colored polylines
//
// Draws solid and patterned polylines of any width (with no cap/joins)
//
void xgli_gs_gpsi_ctx_3d_pline_simple(Gpsi_dev_info*       gpsiDevInfo,
                                      Gpsi_ctx_cache*      cache,
				      Xgli_api_point_data* api_pt_data)
{

           int                  val;
  register int                  i;
  register Shmem_t             *cur_ptr;
           int                  num_bytes;
  register Xgl_sgn32            cur_pt;
  register Xgl_sgn32            num_pt;
           Xgl_pt_f3d*          first_pt;
  register Xgl_pt_f3d          *gptr;                 // Geometry data pointer
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
  register Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->geom_offset);

        cur_pt = 0;
        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GS buffer
	    //
	    // Broken down we want the minumum (in bytes) of:
	    //   num_pts * 4 * 3 + num_pts * 2 + 2  (space for all points)
	    // and
            //   bytes_left                         (bytes remaining in buffer)
	    //
	    // Where:
	    //   num_pts * 4 * 3 = # bytes for x, y & z points (float = 4 bytes)
	    //   num_pts * 2     = # bytes for control field (short = 2 bytes)
	    //   + 2             = # bytes for GP1 command
	    //

	    val = (int)(pts_in_list * 14 + 2);
	    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	    num_pt = (num_bytes - 2) / 14;

	    //
	    // If there is not enough room in current buffer post - things
	    //  are quicker if they fit in one buffer
            //

	    if (num_pt < pts_in_list) {
	        // post buff, set bytes, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 14 + 2);
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

		    // step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 14;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;
	    cur_pt += num_pt;

	    // see if last command was XF_LINE, if so change previous
	    //  control word to continue polyline
	    if (cur_ptr == gpsiDevInfo->mem_posn) {
	        *(cur_ptr - 7) &= ~0x8000;
	        *cur_ptr++ = 1;
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = 0;
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	    }

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set control word to indicate end of polyline
	    *(cur_ptr - 7) |= 0x8000;
        } // inner while


        if (XGLI_GS_DO_EDGES(cache)) {
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            6 * sizeof (float));

	    // get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
	    cur_ptr = gpsiDevInfo->current_ptr;

	    // see if in same buffer
	    if (gpsiDevInfo->mem_posn)
	        *(cur_ptr - 7) &= ~0x8000;
	    else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_pt);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;
        }
    } // outer while
}

//
// xgli_gs_gpsi_ctx_3d_pline_flag - draws polylines with flag data
//
// If bit 0 of the flag data of pt[i + 1] is 1 then draw
// a line from pt[i] to pt[i + 1].
//
void xgli_gs_gpsi_ctx_3d_pline_flag(Gpsi_dev_info*       gpsiDevInfo,
                                    Gpsi_ctx_cache*      cache,
				    Xgli_api_point_data* api_pt_data)
{
           int               val;
  register int               i;
  register Shmem_t          *cur_ptr;
           int               num_bytes;
           Xgl_sgn32         cur_pt;
           Xgl_sgn32            num_pt;
           Xgl_usgn32           first_flag;
  register int                 *dptr;                 // Data pointer
  register Xgl_pt_f3d          *gptr;                 // Geometry data pointer
           Xgl_pt_f3d          *first_pt;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->geom_offset);
	dptr = (int*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                               api_pt_data->data_offset);

        // Set data_list to point to base of flag info
        // XGLI_INCR(dptr, int*, ptr_inc); TODO are flags fwd or not?

        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;
        first_flag = (*(dptr) & 0x01);

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GS buffer
	    //
	    // Broken down we want the minumum (in bytes) of:
	    //   num_pts * 4 * 3 + num_pts * 2 + 2  (space for all points)
	    // and
            //   bytes_left                         (bytes remaining in buffer)
	    //
	    // Where:
	    //   num_pts * 4 * 3 = # bytes for x, y & z points (float = 4 bytes)
	    //   num_pts * 2     = # bytes for control field (short = 2 bytes)
	    //   + 2             = # bytes for GP1 command
	    //

	    val = (int)(pts_in_list * 14 + 2);
	    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	    num_pt = (num_bytes - 2) / 14;

	    //
	    // If there is not enough room in current buffer post - things
	    //  are quicker if they fit in one buffer
	    //
	    if (num_pt < pts_in_list) {
	        // post buff, set byts, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 14 + 2);
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

		    // step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
		    XGLI_DECR(dptr, int*, ptr_inc);
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 14;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;
	    cur_pt += num_pt;

	    // see if last command was XF_LINE, if so change previous
	    //  control word to continue polyline
	    if (cur_ptr == gpsiDevInfo->mem_posn) {
	        *(cur_ptr - 7) &= ~0x8000;
	        *cur_ptr++ = 1;
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, int*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = !((short) (*(dptr) & 0x00000001));
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);

	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, int*, ptr_inc);
	    }

	    // store GS memory position for possible vector chaining
            gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set last control field to mark end of polyline
	    *(cur_ptr - 7) |= 0x8000;
        } // inner while


        if (XGLI_GS_DO_EDGES(cache) && first_flag) {
            // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);

	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            6 * sizeof (float));

	    cur_ptr = gpsiDevInfo->current_ptr;

	    // See if in same buffer
	    if (gpsiDevInfo->mem_posn)
	        *(cur_ptr - 7) &= ~0x8000;
	    else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_pt);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;
	}
    } // outer while
}

//
// xgli_gs_gpsi_ctx_3d_pline_color - draws polylines with color data
//
// color flag of pt[i + 1] is used for line segment pt[i] to pt[i + 1]
//
void xgli_gs_gpsi_ctx_3d_pline_color(
    Gpsi_dev_info*       gpsiDevInfo,
    Gpsi_ctx_cache*      cache,
    Xgli_api_point_data* api_pt_data)
{
           int                  val1, val2;
           Xgl_sgn32            buf_pts;
           Xgl_sgn32            num_pts;
  register Xgl_sgn32            cur_pt;
  register Xgl_color           *dptr;                   // Data pointer
  register Xgl_pt_f3d          *gptr;                   // Geometry data pointer
	   Xgl_pt_f3d          *first_pt;
	   Xgl_color           *first_color;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->geom_offset);
        dptr = first_color =
            (Xgl_color*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                  api_pt_data->color_offset);

        num_pts = 0;
        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;

        while (num_pts < (pts_in_list - 1)) {
	    // WORD_SIZE * 4 = number of one word GP attributes/commands
	    // 9 * sizeof (float) = all points downloaded to GP
	    val1 = (int)(pts_in_list - num_pts - 1);

	    // Note: The macro XGLI_GS_GPSI_PUT_COLOR reduces
	    //   gpsiDevInfo->bytes_left by WORD_SIZE + 3 * sizeof(float).
	    val2 = (int)(gpsiDevInfo->bytes_left / 
			 (WORD_SIZE * 5 + 12 * sizeof(float)) );


	    buf_pts = XGLI_GS_MIN(val1, val2);
	    for (cur_pt = 0; cur_pt < buf_pts; cur_pt++) {
	        // Send color
	        XGLI_INCR(dptr, Xgl_color*, ptr_inc);
	        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*dptr))

	        // And now the points
	        *(gpsiDevInfo->current_ptr)++ = GP1_XF_LINE_FLT_3D;
	        *(gpsiDevInfo->current_ptr)++ = 0;
	        XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	        // Mark this as end of polyline to change color for next segment
	        *(gpsiDevInfo->current_ptr)++ = 0x8000;
	        XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, gptr);
	        // No XGLI_INCR here -> need pts for next go around
	    }
	    // Update buffer info
            gpsiDevInfo->bytes_left -= (int)(cur_pt * 
		                          (WORD_SIZE * 4 + 9 * sizeof(float)) );

	    //
	    // Ensure enough space for at least one line segment
	    // for next go around
            //
	    if (gpsiDevInfo->bytes_left < WORD_SIZE * 5 + 12 * sizeof (float))
	      xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

            num_pts += buf_pts;
        } // Inner while


        if (XGLI_GS_DO_EDGES(cache)) {
            // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // Get to color data of first point
	    XGLI_INCR(first_color, Xgl_color*, ptr_inc);

	    XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*first_color));
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            6 * sizeof (float));

	    *(gpsiDevInfo->current_ptr)++ = GP1_XF_LINE_FLT_3D;
	    *(gpsiDevInfo->current_ptr)++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F((gpsiDevInfo->current_ptr), gptr);
	    *(gpsiDevInfo->current_ptr)++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F((gpsiDevInfo->current_ptr), first_pt);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // Store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr;
        }
    } // Outer while
}

//
// xgli_gs_gpsi_ctx_3d_pline_color_flag - draws polylines with color and 
// flag data
//
void xgli_gs_gpsi_ctx_3d_pline_color_flag(
    Gpsi_dev_info*       gpsiDevInfo,
    Gpsi_ctx_cache*      cache,
    Xgli_api_point_data* api_pt_data)
{
           int                  val;
  register int                  i;
  register Shmem_t             *cur_ptr;
           int                  num_bytes;
           Xgl_sgn32            cur_pt;
           Xgl_sgn32            num_pt;
  register Xgl_color           *dptr;                   // Data pointer
  register Xgl_pt_f3d          *gptr;                   // Geometry data pointer
	   Xgl_usgn32           first_flag;
	   Xgl_pt_f3d          *first_pt;
	   Xgl_color           *first_color;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->geom_offset);

        dptr = first_color =
            (Xgl_color*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                  api_pt_data->color_offset);

        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;
	first_flag = (* ((char *) dptr) & 0x01);

        // Set data_list to point to base of color info
        // XGLI_INCR(dptr, Xgl_color*, ptr_inc);  TODO are flags fwd or not?

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GS buffer
	    //
	    // Broken down we want the minumum (in bytes) of:
	    //   num_pts * 4 * 3 + num_pts * 2 + 2  (space for all points)
	    // and
            //   bytes_left                         (bytes remaining in buffer)
	    //
	    // Where:
	    //   num_pts * 4 * 3 = # bytes for x, y & z points (float = 4 bytes)
	    //   num_pts * 2     = # bytes for control field (short = 2 bytes)
	    //   + 2             = # bytes for GP1 command
	    //
	    //

	    val = (int)(pts_in_list * 44 + 2);
	    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

 	    num_pt = (num_bytes - 2) / 44;

	    //
	    // If there is not enough room in current buffer post - things
	    //  are quicker if they fit in one buffer
	    //
	    if (num_pt < pts_in_list) {
	        // post buff, set byts, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 44 + 2);
		    num_bytes = XGLI_GS_MIN(val, gpsiDevInfo->bytes_left);

		    // step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
		    dptr -= ptr_inc;
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN(val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 44;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;

            i = (int)num_pt;
            while (i--) {
	        // Load color
	        XGLI_INCR(dptr, Xgl_color*, ptr_inc);
	        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*dptr))

	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;
	        *cur_ptr++ = 0;
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        *cur_ptr++ = 0x8000 |
		  (short) (!(* ((int *) (dptr + ptr_inc)) & 0x1));
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	    }

	    cur_pt += num_pt;
            gpsiDevInfo->current_ptr = cur_ptr;

	  // set last control field to mark end of polyline
	  *(cur_ptr - 7) |= 0x8000;

	} // Inner while


        if (XGLI_GS_DO_EDGES(cache) && first_flag) {
            // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // get to first point's color info
	    XGLI_INCR(first_color, Xgl_color*, ptr_inc);

	    XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*first_color));
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            6 * sizeof (float));

	    cur_ptr = gpsiDevInfo->current_ptr;

	    *cur_ptr++ = GP1_XF_LINE_FLT_3D;
	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_pt);

	    // set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;
	}
    } // outer while
}


//
// xgli_gs_gpsi_ctx_3d_pline_color_interp - draws polylines with interpolated
// color data
//
void xgli_gs_gpsi_ctx_3d_pline_color_interp(Gpsi_dev_info*       gpsiDevInfo,
                                            Gpsi_ctx_cache*      cache,
				            Xgli_api_point_data* api_pt_data)
{
           int                  val;
  register int                  i;
  register Shmem_t             *cur_ptr;
           int                  num_bytes;
           Xgl_sgn32            cur_pt;
           Xgl_sgn32            num_pt;
  register Xgl_pt_f3d          *dptr;                   // Data pointer
  register Xgl_pt_f3d          *gptr;                   // Geometry data pointer
	   Xgl_pt_f3d          *first_pt;
	   Xgl_pt_f3d          *first_color;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->geom_offset);

        dptr = first_color =
            (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->color_offset);

        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	  //
	  // Figure out number of points that will fit in current GS buffer
	  //
	  // Broken down we want the minumum (in bytes) of:
	  //   num_pts * 4 * 3 + num_pts * 4 * 3 + 
	  //                     num_pts * 2 + 2 (space for all points)
	  // and
          //   bytes_left                         (bytes remaining in buffer)
	  //
	  // Where:
	  //     num_pts * 4 * 3 = # bytes for x, y & z points (float = 4 bytes)
	  //     num_pts * 4 * 3 = # bytes for r, g & b colors
	  //     num_pts * 2     = # bytes for control field (short = 2 bytes)
	  //     + 2             = # bytes for GP1 command
	  //

	  val = (int)(pts_in_list * 26 + 2);
	  num_bytes = XGLI_GS_MIN(val, gpsiDevInfo->bytes_left);

	  num_pt = (num_bytes - 2) / 26;

	    //
	    // If there is not enough room in current buffer post - things
	    //  are quicker if they fit in one buffer
	    //
	    if (num_pt < pts_in_list) {
	        // post buff, set byts, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 26 + 2);
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

		    // step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
		    XGLI_DECR(dptr, Xgl_pt_f3d*, ptr_inc);
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 26;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;
	    cur_pt += num_pt;

	    // see if last command was XF_LINE, if so change previous
	    //  control word to continue polyline
	    if (cur_ptr == gpsiDevInfo->mem_posn) {
	        *(cur_ptr - 13) &= ~0x8000;
	        *cur_ptr++ = 1;
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
                XGLI_GS_GPSI_PUT_3F(cur_ptr, dptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, Xgl_pt_f3d*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP2_XF_SHADE_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = 0;
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, dptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, Xgl_pt_f3d*, ptr_inc);
	    }

	    // store GS memory position for possible vector chaining
            gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set last control field to mark end of polyline
	    *(cur_ptr - 13) |= 0x8000;
        } // inner while


        if (XGLI_GS_DO_EDGES(cache)) {
            // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
	    XGLI_DECR(dptr, Xgl_pt_f3d*, ptr_inc);

	    // Get to first point's color info
	    XGLI_INCR(first_color, Xgl_pt_f3d*, ptr_inc);

	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            12 * sizeof (float));

	    cur_ptr = gpsiDevInfo->current_ptr;

	    if (gpsiDevInfo->smem_posn)
	        *(cur_ptr - 13) &= ~0x8000;
	    else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, dptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_pt);
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_color);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    gpsiDevInfo->smem_posn = gpsiDevInfo->current_ptr = cur_ptr;
	}
    } // outer while
}

//
// xgli_gs_gpsi_ctx_3d_pline_color_interp_flag - draws polylines with 
// interpolated color and flag data
//
void xgli_gs_gpsi_ctx_3d_pline_color_interp_flag(
    Gpsi_dev_info*       gpsiDevInfo,
    Gpsi_ctx_cache*      cache,
    Xgli_api_point_data* api_pt_data)
{
           int                  val;
  register int                  i;
  register Shmem_t             *cur_ptr;
           int                  num_bytes;
           Xgl_sgn32            cur_pt;
           Xgl_sgn32            num_pt;
  register Xgl_color           *dptr;                   // Data pointer
  register Xgl_pt_f3d          *gptr;                   // Geometry data pointer
	   Xgl_pt_f3d          *first_pt;
	   Xgl_usgn32           first_flag;
	   Xgl_color           *first_color;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->geom_offset);

        dptr = first_color =
            (Xgl_color*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   api_pt_data->color_offset);

        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;
	first_flag = (* ((char *) dptr) & 0x01);

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GS buffer
	    //
	    // Broken down we want the minumum (in bytes) of:
	    //   num_pts * 4 * 3 + num_pts * 2 + 2  (space for all points)
	    // and
            //   bytes_left                         (bytes remaining in buffer)
	    //
	    // Where:
	    //   num_pts * 4 * 3 = # bytes for x, y & z points (float = 4 bytes)
	    //   num_pts * 2     = # bytes for control field (short = 2 bytes)
	    //   + 2             = # bytes for GP1 command
	    //

	    val = (int)(pts_in_list * 26 + 2);
	    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	    num_pt = (num_bytes - 2) / 26;

            //
	    // after all that we still need to make sure there is
            // enough room for at least 2 points
            //
	    if (num_pt < 2) {
	        // post buff, set bytes, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 26 + 2);
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

		    // step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
		    dptr -= ptr_inc;
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 26;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;
	    cur_pt += num_pt;

	    // see if last command was XF_LINE, if so change previous
	    //  control word to continue polyline
	    if (cur_ptr == gpsiDevInfo->mem_posn) {
	        *(cur_ptr - 13) &= ~0x8000;
	        *cur_ptr++ = !((short) 
			       (* ((int *) (dptr + ptr_inc)) & 0x1));
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, (dptr + api_pt_data->color_offset));
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        num_pt--;
	        dptr += ptr_inc;
	    } else
	      *cur_ptr++ = GP2_XF_SHADE_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = !((short) 
			       (* ((int *) (dptr + ptr_inc)) & 0x1));
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	        XGLI_GS_GPSI_PUT_3F(cur_ptr, (dptr + api_pt_data->color_offset));
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        dptr += ptr_inc;
	    }

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // set last control field to mark end of polyline
	    *(cur_ptr - 13) |= 0x8000;
        } // inner while


        if (XGLI_GS_DO_EDGES(cache) & first_flag) {
	    // get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
	    XGLI_DECR(dptr, Xgl_color*,  ptr_inc);

	    // Get to first point's color info
	    XGLI_INCR(first_color, Xgl_color*, api_pt_data->color_offset);

	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            12 * sizeof (float));

	    cur_ptr = gpsiDevInfo->current_ptr;

	    if (gpsiDevInfo->smem_posn)
	        *(cur_ptr - 13) &= ~0x8000;
	    else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, gptr);
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, dptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_pt);
	    XGLI_GS_GPSI_PUT_3F(cur_ptr, first_color);

	    // set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // Store GS memory position for possible vector chaining
	    gpsiDevInfo->smem_posn = gpsiDevInfo->current_ptr = cur_ptr;
	}
    } // Outer while
}
