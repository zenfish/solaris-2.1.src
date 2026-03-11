/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalGeneral.cc	1.19	92/10/23 SMI"	/* SOURCE	*/

//
//
// Filename:	GsEvalGeneral.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to the General, DepthCue,
//              and Raster (CopyBuffer) attribute groups.
//

#include "xgli/Context2d.h"
#include "DpDevGs.h"
#include "DpCtx2dGs.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"


//
// xgli_gs_gpsi_convert_rop - Convert ROP from XGL to GP format
//
short xgli_gs_gpsi_convert_rop(unsigned char rop)
{

// Values obtained from pixrect
#define GP_SRC       (0xC << 1)
#define GP_DST       (0xA << 1)
#define GP_NOT(op)   ((op) ^ 0x1E)
#define GP_CLR       (0x0 << 1)
#define GP_SET       (0xF << 1)

    static short rop_table[] = {
        GP_CLR,                                        // XGLI_ROP_CLEAR
        GP_NOT (GP_SRC | GP_DST),                      // ..._NOR
        GP_NOT (GP_SRC) & GP_DST,                      // AND_INVERTED
        GP_NOT (GP_SRC),                               // COPY_INVERTED
        GP_SRC & GP_NOT (GP_DST),                      // AND_REVERSE
        GP_NOT (GP_DST),                               // INVERT
        GP_SRC ^ GP_DST,                               // XOR
        GP_NOT (GP_SRC & GP_DST),                      // NAND
        GP_SRC & GP_DST,                               // AND
        GP_NOT (GP_SRC ^ GP_DST),                      // EQUIV
        GP_DST,                                        // DST, NOOP
        GP_NOT (GP_SRC) | GP_DST,                      // OR_INVERTED
        GP_SRC,                                        // SRC, COPY
        GP_SRC | GP_NOT (GP_DST),                      // OR_REVERSE
        GP_SRC | GP_DST,                               // OR
        GP_SET                                         // SET
    };
      
    return (rop_table[rop]);
}


void xgli_gs_gpsi_set_depth_cue(
    XglContext3d*    ctx, 
    Gpsi_dev_info*   dp,
    double fscale, double fplane,    // Front plane, scale
    double bscale, double bplane)    // Back plane, scale
{
    register  short  *sp;

    // No hardware depth cueing for 8bit mode
    if (!dp->is24bit)
        return;

    const Xgl_bounds_d3d& vdc_window =  ctx->getVdcWindow();
    double dz = vdc_window.zmax - vdc_window.zmin;

    if (ctx->getVdcOrientation() == XGL_Y_DOWN_Z_AWAY) {
	fplane = (fplane - vdc_window.zmin) / dz;
	bplane = (bplane - vdc_window.zmin) / dz;
    } else {
        fplane = 1.0 - (fplane - vdc_window.zmin) / dz;
	bplane = 1.0 - (bplane - vdc_window.zmin) / dz;
    }

    XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof(Shmem_t)+7*sizeof(float));
    sp = dp->current_ptr;
    *sp++ = GP2_SET_DEPTH_CUE_PARAMETERS;

    float f;  // Stack passed floats turn into garbage.
    f = (float)fscale; GP1_PUT_F(sp, f);
    f = (float)fplane; GP1_PUT_F(sp, f);
    f = (float)bscale; GP1_PUT_F(sp, f);
    f = (float)bplane; GP1_PUT_F(sp, f);

    const Xgl_color& depth_cue_color = ctx->getDepthCueColor();
    XGLI_GS_GPSI_PUT_3F(sp, (&depth_cue_color.rgb));
    dp->current_ptr = sp;
}

void xgli_gs_gpsi_set_depth_cue_flag(Gpsi_dev_info *dp,
				     int            flag)
{
    register  short  *sp;

    // No hardware depth cueing for 8bit mode
    if (!dp->is24bit)
        flag = 0;

    XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof(Shmem_t));
    sp = dp->current_ptr;
    *sp++ = GP1_SET_DEPTH_CUE | (flag ? GP1_DEPTH_CUE_ON
				      : GP1_DEPTH_CUE_OFF);
    dp->current_ptr = sp;
}



void XglDpCtx2dGs::handleGeneralAttrChanges(void)
{
    TRACE("XglDpCtx2dGs::handleGeneralAttrChanges()");

    Xgl_usgn32 upd_bits;     // Mask of change bits

    //
    // Check if general group has changed.
    //
    // Update non-3D general attributes.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS){
	if (upd_bits & XGLI_DEVICE_MASK) {
	    //
	    // Notify LI3 of device (cmap) change.
	    // TODO, this should be handled in updateGeneralAttrs()! 
	    // TODO remove this duplicate code as in 
	    //      XglDpCtx3dGs::handleGeneralAttrChanges().
	    //
	    refDpCtx.cmapChanged();

	    //
	    // Re-evaluate the color that is in the hardware.
	    // TODO, this should be handled in updateGeneralAttrs()! 
	    // TODO remove this duplicate code as in 
	    //      XglDpCtx3dGs::handleGeneralAttrChanges().
	    //
	    XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, gpsiDevInfo->current_hw_color);

	    TRACE("\t\t- Device");
	}
        updateGeneralAttrs(upd_bits, udTable);

	//
	// Notify LI3 of general group change.
	//
	refDpCtx.generalGroupChanged();
    }
}


void XglDpCtx3dGs::handleGeneralAttrChanges(void)
{
    TRACE("XglDpCtx3dGs::handleGeneralAttrChanges()");

    Xgl_usgn32 upd_bits;     // Mask of change bits

    //
    // Check if general group has changed.
    //
    // Update 3D general attributes.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS_3D) {
	if (upd_bits & XGLI_DEVICE_MASK) {
	    //
	    // Notify LI3 of device (cmap) change.
	    // TODO, this should be handled in updateGeneralAttrs()! 
	    // TODO remove this duplicate code as in 
	    //      XglDpCtx2dGs::handleGeneralAttrChanges().
	    //
	    refDpCtx.cmapChanged();

	    //
	    // Re-evaluate the color that is in the hardware.
	    // TODO, this should be handled in updateGeneralAttrs()! 
	    // TODO remove this duplicate code as in 
	    //      XglDpCtx2dGs::handleGeneralAttrChanges().
	    //
	    XGLI_GS_GPSI_PUT_COLOR(gpsiDevInfo, gpsiDevInfo->current_hw_color);

	    TRACE("\t\t- Device");
	}
        updateGeneralAttrs3d(upd_bits);

	//
	// Notify LI3 of general group change.
	//
	refDpCtx.generalGroupChanged();
    }
}


//
//
// XglDpCtxGs::updateGeneralAttrs
//
//	This function is called whenever the update table indicates that
//	an attribute in the "general" attribute group has changed.
//
//
void
XglDpCtxGs::updateGeneralAttrs(
    Xgl_usgn32		chg_bits,	// Attributes which have changed
    XglUpdateTable&     udTable)        // Passed to handle both 2D and 3D case
{
    TRACE("XglDpCtxGs::updateGeneralAttrs()");

    if (chg_bits & XGLI_PLANE_MASK_MASK) {
	//
	// Get plane mask.
	//
	// Xgl_usgn32 plane_mask = gs_ctx->getRealPlaneMask();
	// TODO temp fix, use RealPlaneMask().
	Xgl_usgn32 plane_mask = gs_ctx->getPlaneMask();

	//
	// Keep only bottom 24 bits since not sure 
	// what GS does with the bits above this.
	//
	cache->plane_mask = plane_mask;
	plane_mask &= 0x00ffffff;

        XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, sizeof(Shmem_t)+sizeof(Xgl_usgn32));
        *(gpsiDevInfo->current_ptr)++ = GP3_SET_FB_PLANES_RGB;
        GP1_PUT_I((gpsiDevInfo->current_ptr), plane_mask);

	TRACE("\t\t- Plane mask");
    }

    if (chg_bits & XGLI_ROP_MASK) {
        short rop = xgli_gs_gpsi_convert_rop((unsigned char)gs_ctx->getRop());

        XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 2 * sizeof(Shmem_t));
        *gpsiDevInfo->current_ptr++ = GP1_SET_ROP;
        *gpsiDevInfo->current_ptr++ = rop;

	TRACE("\t\t- Rop");
    }

    udTable.clearGeneralGroup(XGLI_GS_GENERAL_CONCERN_ATTRS);

} // End of XglDpCtxGs::updateGeneralAttrs


void
XglDpCtx3dGs::updateGeneralAttrs3d(
    Xgl_usgn32		chg_bits)	// Attributes which have changed
{
    if (chg_bits & XGLI_GS_GENERAL_CONCERN_ATTRS)
	updateGeneralAttrs(chg_bits, udTable);

    TRACE("XglDpCtx3dGs::updateGeneralAttrs3d()");

    if (chg_bits & XGLI_3D_HLHSR_MODE_MASK) {
	Xgl_boolean zBufferOn = (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER);

	XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 2*sizeof(Shmem_t));

	*gpsiDevInfo->current_ptr++ = GP1_SET_HIDDEN_SURF |
	                                         (zBufferOn ? GP1_ZBALL
					                    : GP1_NOHIDDENSURF);
	//
	// Turn LI3 Z buffer on, if necessary.
	//
        if (zBufferOn && (dpDev->getAllocatedZBuffer() == FALSE))
            dpDev->turnOnZBuffer();

	XGLI_GS_TRACE("\t\t- HLHSR mode: %s\n", (zBufferOn) ? 
	                                                 "XGL_HLHSR_NONE" 
	                                                    :
			                                 "XGL_HLHSR_Z_BUFFER");
    }

    udTable.clearGeneralGroup(XGLI_GS_GENERAL_CONCERN_ATTRS_3D);

} // End of XglDpCtx3dGs::updateGeneralAttrs3d


//
// updateDepthCueAttrs3d
//
//	This function is called whenever the update table indicates that
//	an attribute in the "depth cue" attribute group has changed.
//

void
XglDpCtx3dGs::updateDepthCueAttrs3d(
    Xgl_usgn32		chg_bits)	// Attributes which have changed
{
    TRACE("XglDpCtx3dGs::updateDepthCueAttrs3d()");

    if (chg_bits & XGLI_GS_DEPTH_CUE_CONCERN_ATTRS_3D) {

	Xgl_depth_cue_mode depth_cue_mode = ctx->getDepthCueMode();

        TRACE("\t\t- Depth cue mode|color|interp|ref planes|scale");

        //
        // No accelerated depth cueing with 8bit color.
        //
        if ((!gpsiDevInfo->is24bit) && (depth_cue_mode != XGL_DEPTH_CUE_OFF)) {
            cache->no_accel_stroke |= GS_ACCEL_DEPTH_CUE;
            cache->no_accel_marker |= GS_ACCEL_DEPTH_CUE;
            cache->no_accel_surf   |= GS_ACCEL_DEPTH_CUE;
        } else {
            cache->no_accel_stroke &= ~GS_ACCEL_DEPTH_CUE;
            cache->no_accel_marker &= ~GS_ACCEL_DEPTH_CUE;
            cache->no_accel_surf   &= ~GS_ACCEL_DEPTH_CUE;

	    if (depth_cue_mode == XGL_DEPTH_CUE_OFF) {
                TRACE("\t\t\t\tDepth cue off");

		xgli_gs_gpsi_set_depth_cue_flag(gpsiDevInfo, 0);

	    } else if (depth_cue_mode == XGL_DEPTH_CUE_LINEAR) {
                TRACE("\t\t\t\tDepth cue linear");

		//
		// Get VdcWindow, convert values used to float.
		//
                const Xgl_bounds_d3d& vdc_window = ctx->getVdcWindow();

                if (ctx->getVdcOrientation() == XGL_Y_DOWN_Z_AWAY)
                    xgli_gs_gpsi_set_depth_cue(ctx, gpsiDevInfo,
                                               1.0, vdc_window.zmin,
                                               0.0, vdc_window.zmax);
                else
                    xgli_gs_gpsi_set_depth_cue(ctx, gpsiDevInfo,
                                               1.0, vdc_window.zmax,
                                               0.0, vdc_window.zmin);
                xgli_gs_gpsi_set_depth_cue_flag(gpsiDevInfo, 1);

	    } else if (depth_cue_mode == XGL_DEPTH_CUE_SCALED) {
                TRACE("\t\t\tDepth cue scaled");

                double depth_cue_ref_planes[2];
		float  depth_cue_scale_factors[2];

                ctx->getDepthCueRefPlanes(depth_cue_ref_planes);
                ctx->getDepthCueScaleFactors(depth_cue_scale_factors);

                xgli_gs_gpsi_set_depth_cue(ctx, gpsiDevInfo,
				           depth_cue_scale_factors[0],
                                           depth_cue_ref_planes[0],
                                           depth_cue_scale_factors[1],
                                           depth_cue_ref_planes[1]);
                xgli_gs_gpsi_set_depth_cue_flag(gpsiDevInfo, 1);

	    } else {
                XGLI_GS_TRACE("\t\t\tError: Depth Que Mode ", "");
                XGLI_GS_TRACE("(%#x) not handled.\n", depth_cue_mode);
            }
	}
    }

    udTable.clearDepthCueGroup(XGLI_GS_DEPTH_CUE_CONCERN_ATTRS_3D);

} // End of updateDepthCueAttrs3d


void XglDpCtx2dGs::handleCopyBufferChanges(void)
{
    TRACE("XglDpCtxGs::handleCopyBufferChanges()");

    Xgl_usgn32 upd_bits;     // Mask of change bits

    //
    // Check if general group has changed.
    //
    // Update non-3D general attributes.
    //
    if ((upd_bits = udTable.getRasterGroup()) & XGLI_GS_RASTER_CONCERN_ATTRS)
        updateRasterAttrs(upd_bits, udTable);

    //
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS)
        updateGeneralAttrs(upd_bits, udTable);

    if ((upd_bits = udTable.getSurfFrontGroup()) & XGLI_GS_SURF_FACE_CONCERN_ATTRS)
        updateSurfFaceAttrs(upd_bits, udTable, ctx->getSurfFrontFaceAttr());
}


void XglDpCtx3dGs::handleCopyBufferChanges(void)
{
    TRACE("XglDpCtxGs::handleCopyBufferChanges()");

    Xgl_usgn32 upd_bits;     // Mask of change bits

    //
    // Check if general group has changed.
    //
    // Update 3D general attributes.
    //
    if ((upd_bits = udTable.getRasterGroup()) & XGLI_GS_RASTER_CONCERN_ATTRS)
        updateRasterAttrs(upd_bits, udTable);

    //
    // Similarly check the other groups and get the
    // new attribute value(s) if it has changed.
    //
    if ((upd_bits = udTable.getGeneralGroup()) & XGLI_GS_GENERAL_CONCERN_ATTRS_3D)
        updateGeneralAttrs3d(upd_bits);

    if ((upd_bits = udTable.getSurfFrontGroup()) & XGLI_GS_SURF_FACE_CONCERN_ATTRS_3D)
        updateSurfFaceAttrs3d(ctx->getSurfFrontAttr3d());
}


void
XglDpCtxGs::updateRasterAttrs(
    Xgl_usgn32,		// chg_bits,	// Attributes which have changed
    XglUpdateTable&     udTable)        // Passed to handle both 2D and 3D case
{
    TRACE("XglDpCtxGs::updateRasterAttrs()");

    udTable.clearRasterGroup(XGLI_GS_RASTER_CONCERN_ATTRS);

} // End of XglDpCtxGs::updateRasterAttrs

