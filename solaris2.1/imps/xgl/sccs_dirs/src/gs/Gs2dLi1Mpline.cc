//
// Copyright (c) 1992 by Sun Microsystems, Inc.
//

#pragma ident	"@(#)Gs2dLi1Mpline.cc	1.14	92/10/23 SMI"	// SOURCE

//
// Gs2dLi1Mpline.cc - 2D polyline renders
//
// Contains the setup code and low level renderers for 2d multipolylines
//
// li1MultiPolyline                       - API level 2D polyline routine
// xgli_gs_gpsi_ctx_2d_pline_simple       - draws context colored polylines
// xgli_gs_gpsi_ctx_2d_pline_flag         - draws polylines with flag data
// xgli_gs_gpsi_ctx_2d_pline_color        - draws polylines with color data
//

#include "xgli/PrimData.h"
#include "xgli/StrokeGroup.h"
#include "xgli/Context2d.h"
#include "DpCtx2dGs.h" 
#include "GsMac.h"

extern int  xgli_gs_gpsi_set_line_pattern(Gpsi_dev_info*, 
					  Gpsi_ctx_cache*,
				          XglLinePattern*);

// Prototype arguments for 2d multi_simple_polyline renderers.
#define XGLI_GS_2D_MSPLINE_PROTO_ARGS Gpsi_dev_info*, Gpsi_ctx_cache*, \
				      Xgli_api_point_data*

void xgli_gs_gpsi_ctx_2d_pline_simple(XGLI_GS_2D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_2d_pline_color(XGLI_GS_2D_MSPLINE_PROTO_ARGS);
void xgli_gs_gpsi_ctx_2d_pline_flag(XGLI_GS_2D_MSPLINE_PROTO_ARGS);

//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx2d
//     No need to overwrite if not implementing the primitives
//     return 0 defaults to software pipeline
//

void xgli_gs_gpsi_ctx_2d_pline2(XglContext2d*        ctx,
                                Gpsi_dev_info*       gdi,
				Gpsi_ctx_cache*      cache,
				Xgli_api_point_data* api_pt_data)
{
    if ((ctx->getCurrentStroke()->getColorSelector() == 
	XGL_LINE_COLOR_CONTEXT) ||
        (api_pt_data->pt_type & (XGL_PT_F2D | XGL_PT_I2D))) {
        TRACE("XglDpCtx2dGs::xgli_gs_gpsi_ctx_2d_pline_simple();");
        xgli_gs_gpsi_ctx_2d_pline_simple(gdi, cache, api_pt_data);

    } else if (api_pt_data->pt_type & (XGL_PT_COLOR_F2D | XGL_PT_COLOR_I2D)) {
        TRACE("xgli_gs_gpsi_ctx_2d_pline_color();");
        xgli_gs_gpsi_ctx_2d_pline_color(gdi, cache, api_pt_data);

    } else if (api_pt_data->pt_type & (XGL_PT_FLAG_F2D| XGL_PT_FLAG_F2D)) {
	// If DATA is available, let software pipeline handle it.
	// Use the FLAG info.
        TRACE("xgli_gs_gpsi_ctx_2d_pline_flag();");
        xgli_gs_gpsi_ctx_2d_pline_flag(gdi, cache, api_pt_data);

    } else {
        TRACE("xgli_gs_gpsi_ctx_2d_pline2(): unable to determine renderer.");
    }
}

//
// li1MultiPolyline - API level 2D polyline routine
//
// Gets everything ready to call the needed low level renderer to draw
// polylines.
//
int XglDpCtx2dGs::li1MultiPolyline(XglPrimData* pd)
{
    TRACE("XglDpCtx2dGs::li1MultiPolyline");

    //
    // Update necessary changed attributes.
    // 
    updateChangedAttrs(&XglDpCtx2dGs::handleMplineChanges,
                       XGLI_GS_USE_VIEW_MC_TO_CC);

    //
    // Can we be accelerated? If not, goto s/w
    //
    if (cache->no_accel_stroke)
        return 0;


    //
    // get handle for API info
    //
    Xgli_api_data*       api_data     = pd->getApiData();
    Xgli_api_point_data* api_pt_data  = &api_data->point_data;

    //
    //  Check for homogeneous points - goto s/w
    //
    if (api_pt_data->pt_type & XGL__HOM)
        return 0;

    TRACE("XglDpCtx2dGs::li1MultiPolyline## GS accelerated multipolyline");

    //
    // General initialization
    //
    const XglStrokeGroup* cur_stroke = ctx->getCurrentStroke();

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
       TRACE("GS: Sending ALT-PATTERNED line to HW.");
       xgli_gs_gpsi_ctx_2d_pline2(ctx,
				  gpsiDevInfo,
				  cache,
                                  api_pt_data);
    }

    //
    // Set line pattern, if needed 
    //
    Xgl_lpat line_pattern = cur_stroke->getPattern();
    if ((cache->lpat != line_pattern) && style != XGL_LINE_SOLID) {
        TRACE("GS: Sending PATTERNED line to HW.");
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
    xgli_gs_gpsi_ctx_2d_pline2(ctx,
			       gpsiDevInfo,
			       cache,
			       api_pt_data);

    // check for color point type
    if (cache->color)
        // Set cache to indicate no primitive  color is loaded
        XGLI_GS_GPSI_SET_COLOR_FLAG (cache, XGLI_GS_GP_COLOR_UNDEFINED);


    TRACE("XglDpCtx2dGs::li1MultiPolyline## GS accelerated multipolyline posting");
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP && !XGLI_GS_DO_EDGES(cache))
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

    return 1;   // Was successful
}


void XglDpCtx2dGs::handleMplineChanges(void)
{
    TRACE("XglDpCtx2dGs::handleMplineChanges");

    // 
    // Mask of changed bits
    // 
    Xgl_usgn32 upd_bits;

    // 
    // Check if line group has changed if not doing edges.
    // 
    if ((upd_bits = udTable.getLineGroup()) & XGLI_GS_STROKE_CONCERN_ATTRS)
        updateStrokeAttrs(upd_bits, ctx->getCurrentStroke(), udTable);

    // 
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS)
	updateGeneralAttrs(upd_bits, udTable);
}

//
// xgli_gs_gpsi_ctx_2d_pline_simple - draws context colored polylines
//
// Draws solid and patterned polylines of any width (with no cap/joins)
//
void xgli_gs_gpsi_ctx_2d_pline_simple(Gpsi_dev_info*       gpsiDevInfo,
                                      Gpsi_ctx_cache*      cache,
				      Xgli_api_point_data* api_pt_data)
{

           int                  val;
  register int                  i;
  register Shmem_t             *cur_ptr;
           int                  num_bytes;
  register Xgl_sgn32            cur_pt;
  register Xgl_sgn32            num_pt;
  register Xgl_pt_f2d          *gptr;                 // Geometry data pointer
           Xgl_pt_f2d          *first_pt;
  register Xgl_pt_type          pt_type     = api_pt_data->pt_type;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
  register Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list=0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = (Xgl_pt_f2d*) 
			  ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f2d + 
                                                     api_pt_data->geom_offset);

        cur_pt = 0;
        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GP buffer
	    //
	    // Broken down we want the minumum (in bytes) of:
	    //   num_pts * 4 * 2 + num_pts * 2 + 2  (space for all points)
	    // and
            //   bytes_left                         (bytes remaining in buffer)
	    //
	    // Where:
	    //   num_pts * 4 * 2 = # bytes for x & y points (float = 4 bytes)
	    //   num_pts * 2     = # bytes for control field (short = 2 bytes)
	    //   + 2             = # bytes for GP1 command
	    //

	    val = (int)(pts_in_list * 10 + 2);
	    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	    num_pt = (num_bytes - 2) / 10;

	    //
	    // If there is not enough room in current buffer post - things
	    //  are quicker if they fit in one buffer
            //

	    if (num_pt < pts_in_list) {
	        // post buff, set bytes, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 10 + 2);
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

		    // step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f2d*, ptr_inc);
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 10;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;
	    cur_pt += num_pt;

	    // See if last command was XF_LINE, if so change previous
	    //  control word to continue polyline
	    if (cur_ptr == gpsiDevInfo->mem_posn) {
	        *(cur_ptr - 5) &= ~0x8000;
	        *cur_ptr++ = 1;
	        XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP1_XF_LINE_FLT_2D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = 0;
	        XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);
	    }

	    // Store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set control word to indicate end of polyline
	    *(cur_ptr - 5) |= 0x8000;
        } // inner while


        if (XGLI_GS_DO_EDGES(cache)) {
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            4 * sizeof (float));

	    // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f2d*, ptr_inc);
	    cur_ptr = gpsiDevInfo->current_ptr;

	    // See if in same buffer
	    if (gpsiDevInfo->mem_posn)
	        *(cur_ptr - 5) &= ~0x8000;
	    else
	        *cur_ptr++ = GP1_XF_LINE_FLT_2D;

	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, first_pt);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;
        }
    } // outer while
}

//
// xgli_gs_gpsi_ctx_2d_pline_flag - draws polylines with flag data
//
// If bit 0 of the flag data of pt[i + 1] is 1 then draw
// a line from pt[i] to pt[i + 1].
//
void xgli_gs_gpsi_ctx_2d_pline_flag(Gpsi_dev_info*       gpsiDevInfo,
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
  register Xgl_pt_f2d          *gptr;                 // Geometry data pointer
           Xgl_pt_f2d          *first_pt;
  register Xgl_pt_type          pt_type     = api_pt_data->pt_type;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // Save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f2d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f2d + 
                                   api_pt_data->geom_offset);
	dptr = (int*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f2d + 
                               api_pt_data->data_offset);

        // Set data_list to point to base of flag info
        // XGLI_INCR(dptr, int*, ptr_inc); TODO are flags fwd or not?

        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;
        first_flag = *dptr;

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GP buffer
	    //
	    // Broken down we want the minumum (in bytes) of:
	    //   num_pts * 4 * 2 + num_pts * 2 + 2  (space for all points)
	    // and
            //   bytes_left                         (bytes remaining in buffer)
	    //
	    // Where:
	    //   num_pts * 4 * 2 = # bytes for x & y points (float = 4 bytes)
	    //   num_pts * 2     = # bytes for control field (short = 2 bytes)
	    //   + 2             = # bytes for GP1 command
	    //

	    val = (int)(pts_in_list * 10 + 2);
	    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	    num_pt = (num_bytes - 2) / 10;

	    //
	    // If there is not enough room in current buffer post - things
	    //  are quicker if they fit in one buffer
	    //
	    if (num_pt < pts_in_list) {
	        // Post buff, set bytes, pts to max that can fit in buffer
	        xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

	        if (cur_pt > 1) {
		    val = (int)((pts_in_list - cur_pt + 1) * 10 + 2);
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

		    // Step back one, need to move to previous point to continue
		    XGLI_DECR(gptr, Xgl_pt_f2d*, ptr_inc);
		    XGLI_DECR(dptr, int*, ptr_inc);
		    cur_pt--;
		} else
		    num_bytes = XGLI_GS_MIN (val, gpsiDevInfo->bytes_left);

	        num_pt = (num_bytes - 2) / 10;
	    }

	    gpsiDevInfo->bytes_left -= num_bytes;

	    cur_ptr = gpsiDevInfo->current_ptr;
	    cur_pt += num_pt;

	    // TODO - do vector chaining.
	    *cur_ptr++ = GP1_XF_LINE_FLT_2D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = !((short) (*(dptr) & 0x00000001));
	        XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);
	        XGLI_INCR(dptr, int*, ptr_inc);
	    }

	    gpsiDevInfo->current_ptr = cur_ptr;

	    // Store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set control word to indicate end of polyline
	    *(cur_ptr - 5) |= 0x8000;
        } // inner while


        if (XGLI_GS_DO_EDGES(cache) && (first_flag & 0x01)) {
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            4 * sizeof (float));

	    // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f2d*, ptr_inc);
	    cur_ptr = gpsiDevInfo->current_ptr;

	    *cur_ptr++ = GP1_XF_LINE_FLT_2D;
	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, cur_ptr, first_pt);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);

	    gpsiDevInfo->current_ptr = cur_ptr;

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;
        }
    } // outer while
}

//
// xgli_gs_gpsi_ctx_2d_pline_color - draws polylines with color data
//
// color flag of pt[i + 1] is used for line segment pt[i] to pt[i + 1]
//
void xgli_gs_gpsi_ctx_2d_pline_color(
    Gpsi_dev_info*       gpsiDevInfo,
    Gpsi_ctx_cache*      cache,
    Xgli_api_point_data* api_pt_data)
{
           int                  val1, val2;
           Xgl_sgn32            buf_pts;
           Xgl_sgn32            num_pts;
  register Xgl_sgn32            cur_pt;
  register Xgl_color           *dptr;                   // Data pointer
  register Xgl_pt_f2d          *gptr;                   // Geometry data pointer
	   Xgl_pt_f2d          *first_pt;
	   Xgl_color           *first_color;
  register Xgl_pt_type          pt_type     = api_pt_data->pt_type;
  register Xgl_usgn32           ptr_inc     = api_pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < api_pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f2d*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f2d + 
                                   api_pt_data->geom_offset);
        dptr = first_color =
            (Xgl_color*) ((char*) api_pt_data->pt_lists[cur_pt_list].pts.f2d + 
                                  api_pt_data->color_offset);

        num_pts = 0;
        pts_in_list = api_pt_data->pt_lists[cur_pt_list].num_pts;

        while (num_pts < (pts_in_list - 1)) {
	    // WORD_SIZE * 4 = number of one word GP attributes/commands
	    // 7 * sizeof (float) = all points downloaded to GP
	    val1 = (int)(pts_in_list - num_pts - 1);

	    // Note: The macro XGLI_GS_GPSI_PUT_COLOR reduces
	    //   gpsiDevInfo->bytes_left by WORD_SIZE + 3 * sizeof(float).
	    val2 = (int)(gpsiDevInfo->bytes_left / 
			 (WORD_SIZE * 5 + 10 * sizeof(float)) );


	    buf_pts = XGLI_GS_MIN(val1, val2);
	    for (cur_pt = 0; cur_pt < buf_pts; cur_pt++) {
	        // Send color
	        XGLI_INCR(dptr, Xgl_color*, ptr_inc);
	        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*dptr))

	        // And now the points
	        *(gpsiDevInfo->current_ptr)++ = GP1_XF_LINE_FLT_2D;
	        *(gpsiDevInfo->current_ptr)++ = 0;
	        XGLI_GS_GPSI_PUT_2D_PT(pt_type, gpsiDevInfo->current_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);

	        // Mark this as end of polyline to change color for next segment
	        *(gpsiDevInfo->current_ptr)++ = 0x8000;
	        XGLI_GS_GPSI_PUT_2D_PT(pt_type, gpsiDevInfo->current_ptr, gptr);
	        // No XGLI_INCR here -> need pts for next go around
	    }
	    // Update buffer info
            gpsiDevInfo->bytes_left -= (int)(cur_pt * 
		                          (WORD_SIZE * 4 + 7 * sizeof(float)) );

	    //
	    // Ensure enough space for at least one line segment
	    // for next go around
            //
	    if (gpsiDevInfo->bytes_left < WORD_SIZE * 5 + 10 * sizeof (float))
	      xgli_gs_gpsi_post_buf (gpsiDevInfo, FREE_BLOCKS);

            num_pts += buf_pts;
        } // Inner while


        if (XGLI_GS_DO_EDGES(cache)) {
            // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f2d*, ptr_inc);

	    // Get to color data of first point
	    XGLI_INCR(first_color, Xgl_color*, ptr_inc);

	    XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*first_color));
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            4 * sizeof (float));

	    *(gpsiDevInfo->current_ptr)++ = GP1_XF_LINE_FLT_2D;
	    *(gpsiDevInfo->current_ptr)++ = 0x01;
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, (gpsiDevInfo->current_ptr), gptr);
	    *(gpsiDevInfo->current_ptr)++ = 0x8000;
	    XGLI_GS_GPSI_PUT_2D_PT(pt_type, (gpsiDevInfo->current_ptr), first_pt);

	    // Set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f2d*, ptr_inc);

	    // Store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr;
        }
    } // Outer while
}
