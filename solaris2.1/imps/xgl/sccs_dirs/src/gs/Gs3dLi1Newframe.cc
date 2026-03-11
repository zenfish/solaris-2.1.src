/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs3dLi1Newframe.cc	1.26	92/10/23 SMI"	/* SOURCE	*/

#include <unistd.h>				// required by ioctl()
#include <sys/ioctl.h>

#ifdef _SOLARIS1
#include <sys/file.h>
#include <sun/fbio.h>
#include <sun/gpio.h>
#include <pixrect/gp1cmds.h>
#else
#include <sys/fbio.h>
#include <sys/gpio.h>
#include <sys/gp1cmds.h>
#endif

#include "xgli/Device.h"
#include "xgli/Context3d.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"

#define XGLI_GS_GP_SRC		(0xc << 1)

extern int   xgli_gs_gpsi_sync(Shmem_t*, int);
extern void  xgli_gs_gpsi_set_draw_buffer(Gpsi_dev_info*, int);
extern short xgli_gs_gpsi_convert_rop(unsigned char);

// TODO - some parts can be commen between 2d & 3d
//        Combining these can reduce the possibly of errors.
//        Common routines can be placed in the XglDpCtxGs class.

//
// Routines to perform xgl_context_new_frame() for the GS.
//

int XglDpCtx3dGs::li1NewFrame()
{
    TRACE("XglDpCtx3dGs::li1NewFrame()");

    //
    // Update necessary changed attributes.
    //   If the last argument is cache->use_matrix, the current view matrix
    //   will not be updated since this primative currenly does not use
    //   the view matrix.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
			 cache->use_matrix);
 
    Xgl_ctx_new_frame_action  action = ctx->getNewFrameAction();

    if (action == XGL_CTX_NEW_FRAME_NONE) 
	return (1);	// Success

    if (action & XGL_CTX_NEW_FRAME_VRETRACE) {
	//
        // Post buffer
	//
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

	//
        // Wait for the GP to finish all pending commands
	//
        xgli_gs_gpsi_sync(gpsiDevInfo->shmem_base, gpsiDevInfo->ioctl_fd);

	//
        // Wait for vertical retarce
	//
        ioctl(gpsiDevInfo->ioctl_fd, FBIOVERTICAL, NULL);
    }


    register unsigned short  zdepth;
    register Shmem_t        *ptr;

    if ((action & XGL_CTX_NEW_FRAME_SWITCH_BUFFER) &&
        (ras->getBuffersAllocated() == 2)) {
            TRACE("\t\t- NEW_FRAME_SWITCH_BUFFER");

	    //
	    // Toggle the display and draw buffers
	    //
	    ras->setBufDisplay((ras->getBufDisplay() == 0) ? 1 : 0);
	    ras->setBufDraw((ras->getBufDraw() == 0) ? 1 : 0);

            // Switch software draw_buffer
	    // This was as DGA util to switch GS buffer.
            // ras_inst->utils.draw_buffer(ras_inst); TODO - old DGA

	    //
            // Switch hardware draw_buffer
	    //
	    xgli_gs_gpsi_set_draw_buffer(gpsiDevInfo, (int)ras->getBufDraw());

            xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

            // Switch display buffer
	    // This was as DGA util to switch GS buffer.
            // ras_inst->utils.display_buffer(ras_inst); TODO - old DGA
    }


    Xgl_pt_i2d win_position = ras->getPosition();
    short      win_height   = (short)ras->getHeight();
    short      win_width    = (short)ras->getWidth();
    Xgl_usgn32  save_plane_mask;
    Xgl_boolean plane_mask_changed = FALSE;


    if (action & XGL_CTX_NEW_FRAME_CLEAR) {

        TRACE("\t\t- XGL_CTX_NEW_FRAME_CLEAR");

        Xgl_usgn32 new_frame_plane_mask = ctx->getPlaneMask();
        // TODO Xgl_usgn32 new_frame_plane_mask = ctx->getRealPlaneMask();

        //
        // To accomodate for the pixelMapping offset, the planemask during
        // NewFrame is different from the render plane mask(real plane mask). 
        // The NewFrame plane mask prepares the surface based on pixelMapping 
        // offset.
        //
        // TODO: Combine the next 2 if's into a macro which can be used by the
        // 2D & 3D context NewFrame's.
        //
        if (!gpsiDevInfo->is24bit) {
            const Xgl_usgn32* pixel_mapping = ras->getPixelMapping();
            
            //
            // Add the pixel_mapping array offset to the new frame planemask
            // to prepare the surface.
            //
            new_frame_plane_mask |= *pixel_mapping;
        }


        if (cache->plane_mask != new_frame_plane_mask) {
            plane_mask_changed = TRUE;

            //
            // Keep only bottom 24 bits since not sure
            // what GS does with the bits above this.
            //
            save_plane_mask = cache->plane_mask;
            cache->plane_mask = new_frame_plane_mask;
            new_frame_plane_mask &= 0x00ffffff;

            XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 
                                   sizeof(Shmem_t) + sizeof(Xgl_usgn32));
            *(gpsiDevInfo->current_ptr)++ = GP3_SET_FB_PLANES_RGB;
            GP1_PUT_I((gpsiDevInfo->current_ptr), new_frame_plane_mask);
        }

	{
	    Xgl_color background_color = ctx->getBackgroundColor();
            XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, background_color);
	    XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);
	}

        XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 18*sizeof(Shmem_t));

        ptr = gpsiDevInfo->current_ptr;

        *ptr++ = GP1_SET_ROP;
        *ptr++ = XGLI_GS_GP_SRC;

        if (ctx->getVdcMap() == XGL_VDC_MAP_OFF) {
            TRACE("\t\t- XGL_VDC_MAP_OFF");
            Xgl_bounds_d3d dc_viewport = ctx->getDcViewport();

	    //
	    // Only clear device coordinate viewport
	    //

	    //
	    // Clear area - this is undocumented GPSI
	    //
	    if (action & XGL_CTX_NEW_FRAME_HLHSR_ACTION)
	        if (ctx->getHlhsrMode() == XGL_HLHSR_NONE)
	          *ptr++ = GP1_SET_ZBUF | GP2_SET_I;  // clear just the screen
	        else {
                    Xgl_hlhsr_data hlhsr_data = ctx->getHlhsrData();

		    //
		    // Clear zbuf and screen
		    //
		    *ptr++ = GP1_SET_ZBUF | GP2_SET_ZI;
		    zdepth = (short)hlhsr_data.z_buffer.z_value;
	        }
	    else
	        *ptr++ = GP1_SET_ZBUF | GP2_SET_I; // Clear just the screen

	    *ptr++ = zdepth;
	    *ptr++ = (short)(dc_viewport.xmin + win_position.x);
	    *ptr++ = (short)(dc_viewport.ymin + win_position.y);
            *ptr++ = (short)(dc_viewport.xmax - dc_viewport.xmin + 1);
            *ptr++ = (short)(dc_viewport.ymax - dc_viewport.ymin + 1);

        } else {
            TRACE("\t\t- not XGL_VDC_MAP_OFF");
	    //
	    // Clear entire window
	    //

	    //
	    // Clear area - this is undocumented GPSI
	    //
	    if (action & XGL_CTX_NEW_FRAME_HLHSR_ACTION)
	        if (ctx->getHlhsrMode() == XGL_HLHSR_NONE)
	            *ptr++ = GP1_SET_ZBUF | GP2_SET_I;  // Clear just the screen
	        else {
                    Xgl_hlhsr_data hlhsr_data = ctx->getHlhsrData();

		    *ptr++ = GP1_SET_ZBUF | GP2_SET_ZI; // Clear zbuf and screen
		    zdepth = (short)hlhsr_data.z_buffer.z_value;
	        }
	    else
	        *ptr++ = GP1_SET_ZBUF | GP2_SET_I;  // Clear just the screen

	    *ptr++ = zdepth;
	    *ptr++ = (short)win_position.x;
	    *ptr++ = (short)win_position.y;
	    *ptr++ = win_width;
	    *ptr++ = win_height;
        } // XGL_VDC_MAP_OFF

	//
        // Put the rop back
	//
        *ptr++ = GP1_SET_ROP;
        *ptr++ = (Shmem_t)xgli_gs_gpsi_convert_rop((unsigned char)ctx->getRop());

	//
        // Put original plane mask back.
	//
        // TODO make a macro.
        if (plane_mask_changed) {
            //
            // Keep only bottom 24 bits since not sure
            // what GS does with the bits above this.
            //
            cache->plane_mask = save_plane_mask;
            save_plane_mask &= 0x00ffffff;

            XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo,
                                   sizeof(Shmem_t) + sizeof(Xgl_usgn32));
            *(gpsiDevInfo->current_ptr)++ = GP3_SET_FB_PLANES_RGB;
            GP1_PUT_I((gpsiDevInfo->current_ptr), save_plane_mask);
        }

	//
        // Set cache to indicate that no front color is loaded
	//
        cache->current_color = (XGLI_GS_GP_COLOR_UNDEFINED |
	                    (cache->current_color & XGLI_GS_GP_COLOR_B_SURF));
        gpsiDevInfo->current_ptr = ptr;

	//
	// Only post buffer if we have to
	//
        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
	    xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

        return 1;	// successful
    } // if XGL_CTX_NEW_FRAME_CLEAR


    if (action & XGL_CTX_NEW_FRAME_HLHSR_ACTION) {
        Xgl_hlhsr_data hlhsr_data = ctx->getHlhsrData();

        XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 6 * WORD_SIZE);

        ptr = gpsiDevInfo->current_ptr;
        if (ctx->getVdcMap() == XGL_VDC_MAP_OFF) {
	    //
	    // Only clear device coordinate viewport
	    //

	    //
	    // Clear area - this is undocumented GPSI
	    //
	    if (ctx->getHlhsrMode() == XGL_HLHSR_NONE)
	        return(1);

	    *ptr++ = GP1_SET_ZBUF | GP2_SET_Z;  // Clear zbuf
	    *ptr++ = (short) hlhsr_data.z_buffer.z_value;
	    *ptr++ = (short)win_position.x;
	    *ptr++ = (short)win_position.y;
	    *ptr++ = win_width;
	    *ptr++ = win_height;

        } else {

	    //
	    // Clear entire window
	    //

	    //
	    // Clear area - this is undocumented GPSI
	    //
	    if (ctx->getHlhsrMode() == XGL_HLHSR_NONE)
	        return(1);

	    *ptr++ = GP1_SET_ZBUF | GP2_SET_Z;  // Clear zbuf
	    *ptr++ = (short) hlhsr_data.z_buffer.z_value;
	    *ptr++ = (short)win_position.x;
	    *ptr++ = (short)win_position.y;
	    *ptr++ = win_width;
	    *ptr++ = win_height;
        } // XGL_VDC_MAP_OFF

	//
        // Set cache to indicate that no front color is loaded
	//
        cache->current_color = (XGLI_GS_GP_COLOR_UNDEFINED |
	                    (cache->current_color & XGLI_GS_GP_COLOR_B_SURF));

        gpsiDevInfo->current_ptr = ptr;

	//
	// Only post buffer if we have to
	//
        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
	    xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

    } // XGL_CTX_NEW_FRAME_HLHSR_ACTION

    return 1;	// successful
}
