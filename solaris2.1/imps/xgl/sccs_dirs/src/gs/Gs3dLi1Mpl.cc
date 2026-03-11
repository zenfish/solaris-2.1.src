/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs3dLi1Mpl.cc	1.20	92/10/23 SMI"	/* SOURCE	*/

//
// GPSI_3PLY_LIN.C - 3D polyline renders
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


#include <xgl/xgl.h>		// TODO - move to .h?
#include "xgli/utils.h"
#include "DpCtx3dGs.h" 
#include "xgli/PipeCtx3d.h"
#include "xgli/Context3d.h"
#include "xgli/PrimData.h"
#include "xgli/StrokeGroup3d.h"

extern     int         xgli_gs_gpsi_set_line_pattern(Gpsi_dev_info*, XglLinePattern*);
extern     void        xgli_gs_gpsi_post_buf(Gpsi_dev_info*, short);


// Initialize array of functions "renderer[]"
// Uncommenting as available. TODO
void ((XglDpCtx3dGs::* XglDpCtx3dGs::renderer[]) (XglPrimData*)) = {
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple,      // normals are ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color,       // normals are ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_flag,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_flag,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_flag,            // normals ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_flag,      // normals ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple,          // normals ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp,    // normals ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_flag,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp_flag,
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_flag,            // normals ignored
    XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp_flag // normals ignored
    };

//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//     return 0 defaults to software pipeline
//

void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline2(Xgl_pt_type pt_type, XglPrimData* pd)
{
    XGLI_GS_TRACE("GS Mpl pt_type: %x\n", pt_type);
    switch (pt_type) {
        case XGL_PT_F3D:
        case XGL_PT_NORMAL_F3D:
            TRACE("XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple(pd);");
            XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple(pd);
	    break;

        case XGL_PT_COLOR_F3D:
        case XGL_PT_COLOR_NORMAL_F3D:
            TRACE("XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color(pd);");
            XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color(pd);
	    break;

        case XGL_PT_FLAG_F3D:
        case XGL_PT_NORMAL_FLAG_F3D:
        case XGL_PT_FLAG_DATA_F3D:
        case XGL_PT_DATA_F3D:
        case XGL_PT_NORMAL_DATA_F3D:
            TRACE("XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_flag(pd);");
            XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_flag(pd);
	    break;

        case XGL_PT_COLOR_FLAG_F3D:
        case XGL_PT_COLOR_NORMAL_FLAG_F3D:
        case XGL_PT_COLOR_DATA_F3D:
            TRACE("XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_flag(pd);");
            XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_flag(pd);
	    break;

        case XGL_PT_COLOR_NORMAL_DATA_F3D:
        case XGL_PT_COLOR_NORMAL_FLAG_DATA_F3D:
            TRACE("XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp_flag(pd);");
            XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp_flag(pd);
	    break;

        case XGL_PT_COLOR_FLAG_DATA_F3D:
        case XGL_PT_NORMAL_FLAG_DATA_F3D:
            TRACE("XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp(pd);");
            XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp(pd);
	    break;

        case XGL_PT_PARAM1_F3D:
	    TRACE("GS: calling XGL_PT_PARAM1_F3D");
	    break;
        case XGL_PT_PARAM2_F3D:
	    TRACE("GS: calling XGL_PT_PARAM2_F3D");
	    break;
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

    if (udTable.updateTableChanged())
        handleMplineChanges(ctx->getCurrentStroke());

    //
    // Can we be accelerated? If not, goto s/w
    //
    if (!(cache3d->acceled & GS_ACCEL_MPL))
        return 0;


    //
    // get handle for API info
    //
    Xgli_api_data*       api_data = pd->getApiData();
    Xgli_api_point_data* pt_data  = &api_data->point_data;

    //
    //  Check for homogeneous points - goto s/w
    //
    if (pt_data->pt_type & XGL__HOM) {
	cache3d->acceled &= ~GS_ACCEL_MPL;
        return 0;
    }

    TRACE("XglDpCtx3dGs::li1MultiPolyline## GS accelerated multipolyline");

    if (!gpsiDevInfo->is24bit) {
        // TODO - XGLI_GS_GPSI_8BIT_COLOR_SETUP(ctx_inst, gpsi_dev, gpsi_cache);

        // No accelerated depth cue with 8 bit lines
        if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
            return 0;
        }
    }

    const XglStrokeGroup3d* cur_stroke = ctx->getCurrentStroke();
    float           width      = cur_stroke->getWidthScaleFactor();
    Xgl_color       color      = cur_stroke->getColor();
    Xgl_line_style  style      = cur_stroke->getStyle();
    Xgl_color       alt_color  = cur_stroke->getAltColor();
    Xgl_lpat        pattern    = cur_stroke->getPattern();
    Xgl_usgn8       color_type = 
                          XGLI_GS_GP_COLOR_LINE; // For current_color cache test

    Xgl_boolean     edge       = FALSE;  // TODO get from PrimData flag
    int             interp, type = 0;

    // get the interpolation flag - needed to choose proper render
    // TODO - call getLineColorInterp twice?
    if (ctx->getLineColorInterp()) {
        interp = 8;
    } else
        interp = 0;

    // Set line width
    if (cache3d->vector_width != width) {
        XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, WORD_SIZE * 3);
        *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_WIDTH;
        *gpsiDevInfo->current_ptr++ = (short) width;
        *gpsiDevInfo->current_ptr++ = 0;

        cache3d->vector_width = (short) width;
    }

   //
   // If alt_patterned line, draw alt color as a solid first, then
   // continue normally
   // 
   // !! TODO: this optimization only works with ROP == COPY
   //          change to use inver pattern?
   //

    if (style == XGL_LINE_ALT_PATTERNED) {
        // 
	// Load alt pattern color and set line pattern to solid
	// 

       XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, alt_color)

       XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, WORD_SIZE * 4);
      
       *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_TEX;
       *gpsiDevInfo->current_ptr++ = 0;
       *gpsiDevInfo->current_ptr++ = 0;
       *gpsiDevInfo->current_ptr++ = 0;

       // Set cache to indicate alt (non standard)  color is loaded
       XGLI_GS_GPSI_SET_COLOR_FLAG (cache3d, XGLI_GS_GP_COLOR_UNDEFINED);

       // pattern no longer set
       cache3d->lpat = NULL;

       //
       // call proper renderer
       //
       // renderer_params(gpsi_dev, gpsi_cache, num_pt_lists, pl, edge); TODO
       TRACE("GS: Calling proper render for patterned");
    }

    //
    // Set line pattern, if needed 
    //
    if ((cache3d->lpat != pattern) && style != XGL_LINE_SOLID) {
        TRACE("Sending line pattern to GS.");
        xgli_gs_gpsi_set_line_pattern(gpsiDevInfo, (XglLinePattern*)pattern);
    } else
      if (style == XGL_LINE_SOLID && cache3d->lpat != NULL) {
	  cache3d->lpat = NULL;
	  XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, sizeof (Shmem_t) * 4);
	  *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_TEX;
	  *gpsiDevInfo->current_ptr++ = 0;
	  *gpsiDevInfo->current_ptr++ = 0;
	  *gpsiDevInfo->current_ptr++ = 0;
      }

    // Set color, if not already loaded
    if (!(cache3d->current_color & color_type)) {
        XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, color)

        // Set cache to indicate that line color is loaded
        XGLI_GS_GPSI_SET_COLOR_FLAG (cache3d, color_type);
    }

    // call proper renderer
    //xgli_gs_gpsi_ctx_3d_pline(type + interp, pd);
    xgli_gs_gpsi_ctx_3d_pline2(pt_data->pt_type, pd);
    // xgli_gs_gpsi_ctx_3d_pline_simple(pd);

    // check for color point type
    if (cache3d->color_ofs)
        // Set cache to indicate no primitive  color is loaded
        XGLI_GS_GPSI_SET_COLOR_FLAG (cache3d, XGLI_GS_GP_COLOR_UNDEFINED);


    TRACE("XglDpCtx3dGs::li1MultiPolyline## GS accelerated multipolyline posting");
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP && !edge)
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

    return 1;   // Was successful
}


void XglDpCtx3dGs::handleMplineChanges(const XglStrokeGroup3d* cur_stroke)
{
    TRACE("XglDpCtx3dGs::handleMplineChanges");

    // Mask of changed bits
    Xgl_usgn32 chg_bits = udTable.getLineGroup();

    //
    // Assume accelerated until somewhere in 
    // handleMplineChanges says no acceleration.
    //
    cache3d->acceled |= GS_ACCEL_MPL;

    //
    // If anything changed in the current line group then check
    // acceleration of primitive and those attributes.
    //
    if (chg_bits != 0) {

	// 
	// These are *not* checked since we can get them from the context 
	// just as fast as if we cached them here.
	//   - line selector color
	//   - line color interp
	//   - line style
	//   - line alternating color for patterned lines
	//   - line pattern
	//   - line miter is handled by CAP & JOIN tests.
	// 

        if (chg_bits & XGLI_LINE_ANTI_ALIASING_MASK) {
	    //
	    // We don't do any AntiAliasing.
	    //
	    if (ctx->getMarkerAntiAliasing() != XGL_QUALITY_OFF)
		cache3d->acceled &= ~GS_ACCEL_MPL;

	    TRACE("XglDpCtx3dGs::handleMplineChanges## Handled Anti Aliasing change.");
	}

        if ((chg_bits & XGLI_LINE_WIDTH_SCALE_FACTOR_MASK) ||
            (chg_bits & XGLI_LINE_JOIN_MASK) || 
            (chg_bits & XGLI_LINE_CAP_MASK)) {

	   //
	   // No accel if line>1 and ((cap not BUTT)or(cap not JOIN_DEVICE))
	   //
           if (((cache3d->vector_width = 
		 (short)cur_stroke->getWidthScaleFactor()) > 1.0) && 
               ((cur_stroke->getCap()  != XGL_CAP_BUTT) || 
	        (cur_stroke->getJoin() != XGL_JOIN_DEVICE))) {
	       cache3d->acceled &= ~GS_ACCEL_MPL;
	   }
	   TRACE("XglDpCtx3dGs::handleMplineChanges## Handled line (width | join | cap) change.");
	}

	if (chg_bits & XGLI_LINE_COLOR_MASK) {
            // TODO cache3d->current_color = (Xgl_usgn8)cur_stroke->getColor();
	    // TODO tell PrimData->flag current color is for lines.
	    TRACE("XglDpCtx3dGs::handleMplineChanges## Handled line color change.");
        }
    }

    //
    // Clear the lineGroup of the line width, join, cap, and color 
    // changes since I have already taken care of these above.
    //
    udTable.clearLineGroup(XGLI_LINE_ANTI_ALIASING_MASK |
                           XGLI_LINE_WIDTH_SCALE_FACTOR_MASK |
		           XGLI_LINE_JOIN_MASK |
		           XGLI_LINE_CAP_MASK |
		           XGLI_LINE_COLOR_MASK);
}

//
// xgli_gs_gpsi_ctx_3d_pline_simple - draws context colored polylines
//
// Draws solid and patterned polylines of any width (with no cap/joins)
//
void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_simple(XglPrimData*  pd)
{

           int                  val;
  register int                  i;
  register Shmem_t             *cur_ptr;
           int                  num_bytes;
  register Xgl_sgn32            cur_pt;
  register Xgl_sgn32            num_pt;
           Xgl_pt_f3d*          first_pt;
           Xgl_boolean   	close = FALSE;
  register Xgl_pt_f3d          *gptr;                 // Geometry data pointer
           Xgli_api_data*       api_data    = pd->getApiData();
  register Xgli_api_point_data* pt_data     = &api_data->point_data;
  register Xgl_usgn32           ptr_inc     = pt_data->pt_size;
  register Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->geom_offset);

        cur_pt = 0;
        pts_in_list = pt_data->pt_lists[cur_pt_list].num_pts;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GP buffer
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
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = 0;
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	    }

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set control word to indicate end of polyline
	    *(cur_ptr - 7) |= 0x8000;
        } // inner while

        //
        // If this is a polygon the close flag is TRUE - close the
        // polygon by drawing a line from the last point to the first
        //
        if (close) {      // TODO get close info from PrimData flag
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
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_pt);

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
void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_flag(XglPrimData*  pd)
{
           int               val;
  register int               i;
  register Shmem_t          *cur_ptr;
           int               num_bytes;
           Xgl_sgn32         cur_pt;
           Xgl_sgn32            num_pt;
           Xgl_boolean          close = FALSE;  // used for edges/hollow pgons
           Xgl_usgn32           first_flag;
  register int                 *dptr;                 // Data pointer
  register Xgl_pt_f3d          *gptr;                 // Geometry data pointer
           Xgl_pt_f3d          *first_pt;
           Xgli_api_data*       api_data    = pd->getApiData();
  register Xgli_api_point_data* pt_data     = &api_data->point_data;
  register Xgl_usgn32           ptr_inc     = pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->geom_offset);
	dptr = (int*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                               pt_data->data_offset);

        // Set data_list to point to base of flag info
        // XGLI_INCR(dptr, int*, ptr_inc); TODO are flags fwd or not?

        pts_in_list = pt_data->pt_lists[cur_pt_list].num_pts;
        first_flag = (*(dptr) & 0x01);

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GP buffer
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
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, int*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = !((short) (*(dptr) & 0x00000001));
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);

	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, int*, ptr_inc);
	    }

	    // store GS memory position for possible vector chaining
            gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set last control field to mark end of polyline
	    *(cur_ptr - 7) |= 0x8000;
        } // inner while

        //
        // If this is a polygon the close flag is TRUE - close the
        // polygon by drawing a line from the last point to the first
        //
        if (close && first_flag) {   // TODO get close info from PrimData flag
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
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_pt);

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
void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color(XglPrimData*  pd)
{
           int                  val1, val2;
           Xgl_sgn32            buf_pts;
           Xgl_sgn32            num_pts;
  register Xgl_sgn32            cur_pt;
  register Xgl_color           *dptr;                   // Data pointer
  register Xgl_pt_f3d          *gptr;                   // Geometry data pointer
	   Xgl_pt_f3d          *first_pt;
	   Xgl_color           *first_color;
           Xgl_boolean          close = FALSE;    // used for edges/hollow pgons
           Xgli_api_data*       api_data    = pd->getApiData();
  register Xgli_api_point_data* pt_data     = &api_data->point_data;
  register Xgl_usgn32           ptr_inc     = pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->geom_offset);
        dptr = first_color =
            (Xgl_color*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                  pt_data->color_offset);

        // Set data_list to point to base of color info
        XGLI_INCR(dptr, Xgl_color*, ptr_inc);

        num_pts = 0;
        pts_in_list = pt_data->pt_lists[cur_pt_list].num_pts;

        while (num_pts < pts_in_list) {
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
	        XGLI_GS_GPSI_PUT_3F (gpsiDevInfo->current_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	        // Mark this as end of polyline to change color for next segment
	        *(gpsiDevInfo->current_ptr)++ = 0x8000;
	        XGLI_GS_GPSI_PUT_3F (gpsiDevInfo->current_ptr, gptr);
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


        //
        // If this is a polygon the close flag is TRUE - close the
        // polygon by drawing a line from the last point to the first
        //
        if (close) {             // TODO get close info from PrimData flag
            // Get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // Get to color data of first point
	    XGLI_INCR(first_color, Xgl_color*, ptr_inc);

	    XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, (*first_color));
	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            6 * sizeof (float));

	    *(gpsiDevInfo->current_ptr)++ = GP1_XF_LINE_FLT_3D;
	    *(gpsiDevInfo->current_ptr)++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F ((gpsiDevInfo->current_ptr), gptr);
	    *(gpsiDevInfo->current_ptr)++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F ((gpsiDevInfo->current_ptr), first_pt);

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
void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_flag(XglPrimData* pd)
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
           Xgl_boolean          close = FALSE;  // used for edges/hollow pgons
           Xgli_api_data*       api_data    = pd->getApiData();
  register Xgli_api_point_data* pt_data     = &api_data->point_data;
  register Xgl_usgn32           ptr_inc     = pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->geom_offset);

        dptr = first_color =
            (Xgl_color*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                  pt_data->color_offset);

        pts_in_list = pt_data->pt_lists[cur_pt_list].num_pts;
	first_flag = (* ((char *) dptr) & 0x01);

        // Set data_list to point to base of color info
        // XGLI_INCR(dptr, Xgl_color*, ptr_inc);  TODO are flags fwd or not?

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GP buffer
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
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        *cur_ptr++ = 0x8000 |
		  (short) (!(* ((int *) (dptr + ptr_inc)) & 0x1));
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	    }

	    cur_pt += num_pt;
            gpsiDevInfo->current_ptr = cur_ptr;

	  // set last control field to mark end of polyline
	  *(cur_ptr - 7) |= 0x8000;

	} // Inner while


        //
        // If this is a polygon the close flag is TRUE - close the
        // polygon by drawing a line from the last point to the first
        //
        if (close && first_flag) {   // TODO get close info from PrimData flag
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
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_pt);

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
void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp(XglPrimData* pd)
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
           Xgl_boolean          close = FALSE;  // used for edges/hollow pgons
           Xgli_api_data*       api_data    = pd->getApiData();
  register Xgli_api_point_data* pt_data     = &api_data->point_data;
  register Xgl_usgn32           ptr_inc     = pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->geom_offset);

        dptr = first_color =
            (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->color_offset);

        // Set data_list to point to base of color info
        XGLI_INCR(dptr, Xgl_pt_f3d*, ptr_inc);

        pts_in_list = pt_data->pt_lists[cur_pt_list].num_pts;

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	  //
	  // Figure out number of points that will fit in current GP buffer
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
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
                XGLI_GS_GPSI_PUT_3F (cur_ptr, dptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, Xgl_pt_f3d*, ptr_inc);
	        num_pt--;
	    } else
	        *cur_ptr++ = GP2_XF_SHADE_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = 0;
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, dptr);
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        XGLI_INCR(dptr, Xgl_pt_f3d*, ptr_inc);
	    }

	    // store GS memory position for possible vector chaining
            gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // Set last control field to mark end of polyline
	    *(cur_ptr - 13) |= 0x8000;
        } // inner while

        //
        // If this is a polygon the close flag is TRUE - close the
        // polygon by drawing a line from the last point to the first
        //
        if (close) {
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
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, dptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_pt);
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_color);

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
void XglDpCtx3dGs::xgli_gs_gpsi_ctx_3d_pline_color_interp_flag(XglPrimData* pd)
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
           Xgl_boolean          close = FALSE;  // used for edges/hollow pgons
           Xgli_api_data*       api_data    = pd->getApiData();
  register Xgli_api_point_data* pt_data     = &api_data->point_data;
  register Xgl_usgn32           ptr_inc     = pt_data->pt_size;
           Xgl_usgn32           cur_pt_list;
           Xgl_usgn32           pts_in_list;


    for(cur_pt_list = 0; cur_pt_list < pt_data->num_pt_lists; cur_pt_list++) {

        // save first point and first flag in case they are needed for edges
	gptr = first_pt = 
            (Xgl_pt_f3d*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->geom_offset);

        dptr = first_color =
            (Xgl_color*) ((char*) pt_data->pt_lists[cur_pt_list].pts.f3d + 
                                   pt_data->color_offset);

        pts_in_list = pt_data->pt_lists[cur_pt_list].num_pts;
	first_flag = (* ((char *) dptr) & 0x01);

        cur_pt = 0;
        while (cur_pt < pts_in_list) {
	    //
	    // Figure out number of points that will fit in current GP buffer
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
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, (dptr + pt_data->color_offset));
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        num_pt--;
	        dptr += ptr_inc;
	    } else
	      *cur_ptr++ = GP2_XF_SHADE_LINE_FLT_3D;

            i = (int)num_pt;
            while (i--) {
	        *cur_ptr++ = !((short) 
			       (* ((int *) (dptr + ptr_inc)) & 0x1));
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	        XGLI_GS_GPSI_PUT_3F (cur_ptr, (dptr + pt_data->color_offset));
	        XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);
	        dptr += ptr_inc;
	    }

	    // store GS memory position for possible vector chaining
	    gpsiDevInfo->mem_posn = gpsiDevInfo->current_ptr = cur_ptr;

	    // set last control field to mark end of polyline
	    *(cur_ptr - 13) |= 0x8000;
        } // inner while

        //
        // If this is a polygon the close flag is TRUE - close the
        // polygon by drawing a line from the last point to the first
        //
        if (close & first_flag) {  // TODO get close info from PrimData flag
	    // get to last point
	    XGLI_DECR(gptr, Xgl_pt_f3d*, ptr_inc);
	    XGLI_DECR(dptr, Xgl_color*,  ptr_inc);

	    // Get to first point's color info
	    XGLI_INCR(first_color, Xgl_color*, pt_data->color_offset);

	    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 3 * sizeof (Shmem_t) +
			            12 * sizeof (float));

	    cur_ptr = gpsiDevInfo->current_ptr;

	    if (gpsiDevInfo->smem_posn)
	        *(cur_ptr - 13) &= ~0x8000;
	    else
	        *cur_ptr++ = GP1_XF_LINE_FLT_3D;

	    *cur_ptr++ = 0x01;
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, gptr);
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, dptr);
	    *cur_ptr++ = 0x8000;
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_pt);
	    XGLI_GS_GPSI_PUT_3F (cur_ptr, first_color);

	    // set list to point at next vertex
	    XGLI_INCR(gptr, Xgl_pt_f3d*, ptr_inc);

	    // Store GS memory position for possible vector chaining
	    gpsiDevInfo->smem_posn = gpsiDevInfo->current_ptr = cur_ptr;
	}
    } // Outer while
}
