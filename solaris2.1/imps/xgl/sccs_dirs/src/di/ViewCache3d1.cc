/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)ViewCache3d1.cc 1.22     92/10/23 SMI"

#include <math.h>
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/Light.h"
#include "xgli/Transform.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/ViewCache3d.h"
#include "xgli/ViewGrp3dConfig.h"
#include "xgli/ViewConcern3d.h"
#include "xgli/SysState.h"
#include "xgli/utils.h"


//
// Evaluation functions
//

XglTransform* XglViewCache3d::evalVdcToCc()
{
    TRACE("XglViewCache3d::evalVdcToCc");

    if (invalidFlagA & XGLI_VIEW_A_VDC_TO_CC) {

	double			scale_x, scale_y, scale_z;
	Xgl_matrix_d3d		matrix;
	Xgl_bounds_d3d		vclip_bounds_vdc;
	Xgl_bounds_d3d		vclip_bounds_cc;

	vdcToCc->read((void *)matrix);
	vclip_bounds_vdc = evalVclipBoundsVdc();
	vclip_bounds_cc = evalVclipBoundsCc();

	// Map the VDC view clip bounds to the CC view clip bounds.
	// Calculate the magnitude of the scale factors.
	//
	scale_x = (vclip_bounds_cc.xmax - vclip_bounds_cc.xmin) /
		  (vclip_bounds_vdc.xmax - vclip_bounds_vdc.xmin);
	scale_y = (vclip_bounds_cc.ymax - vclip_bounds_cc.ymin) /
		  (vclip_bounds_vdc.ymax - vclip_bounds_vdc.ymin);
	scale_z = (vclip_bounds_cc.zmax - vclip_bounds_cc.zmin) /
		  (vclip_bounds_vdc.zmax - vclip_bounds_vdc.zmin);

	matrix[0][0] = scale_x;

	// CC always has the orientation of y up and z toward by definition.
	// VDC can have either the y- and z-axes both pointing in the same
	// directions as CC or both pointing in opposite directions.
	// Reflection is necessary in the latter case.
	//
	if (evalApiVdcOrientation() == XGL_Y_UP_Z_TOWARD) {
	    matrix[1][1] = scale_y;
	    matrix[2][2] = scale_z;
	}
	else {
	    matrix[1][1] = -scale_y;
	    matrix[2][2] = -scale_z;
	}

	// The midpoints of the view clip bounds in the two coordinate
	// systems map one-to-one independent of the orientations.
	//
	matrix[3][0] = ((vclip_bounds_cc.xmax + vclip_bounds_cc.xmin) -
			(vclip_bounds_vdc.xmax + vclip_bounds_vdc.xmin) *
			scale_x) / 2.;
	matrix[3][1] = ((vclip_bounds_cc.ymax + vclip_bounds_cc.ymin) -
			(vclip_bounds_vdc.ymax + vclip_bounds_vdc.ymin) *
			matrix[1][1]) / 2.;
	matrix[3][2] = ((vclip_bounds_cc.zmax + vclip_bounds_cc.zmin) -
			(vclip_bounds_vdc.zmax + vclip_bounds_vdc.zmin) *
			matrix[2][2]) / 2.;

	Xgli_trans_flags	flag_save;

	vdcToCc->disableReadOnly(flag_save);
	vdcToCc->writeSpecific(matrix, XGL_TRANS_MEMBER_WINDOW);
	vdcToCc->restoreReadOnly(flag_save);

	invalidFlagA &= ~XGLI_VIEW_A_VDC_TO_CC;
    }
    return vdcToCc;
}

XglTransform* XglViewCache3d::evalVdcToDc()
{
    TRACE("XglViewCache3d::evalVdcToDc");

    if (invalidFlagA & XGLI_VIEW_A_VDC_TO_DC) {

	double			scale_x, scale_y, scale_z;
	double			delta_x, delta_y, delta_z;
	Xgl_matrix_d3d		matrix;
	Xgl_bounds_d3d		api_vdc_window;
	Xgl_vdc_orientation	api_vdc_orientation;
	Xgl_vdc_orientation	dev_dc_orientation;
	Xgl_pt_d2d		jitter_offset;
	Xgl_bounds_d3d		viewport_dc;
	Xgli_trans_flags	flag_save;


	vdcToDc->read((void *)matrix);
	api_vdc_window = evalApiVdcWindow();
	api_vdc_orientation = evalApiVdcOrientation();
	dev_dc_orientation = ((XglContext3d*) ctx)->
					getDevice()->getDcOrientation();
	jitter_offset = evalApiJitterOffset();

	switch (evalApiVdcMap()) {

	case XGL_VDC_MAP_OFF:
	case XGL_VDC_MAP_ALL:
	case XGL_VDC_MAP_ASPECT:
	    //
	    // For these cases, XGL maps the application's VDC window onto
	    // the internally computed DC viewport.
	    //

	    delta_x = api_vdc_window.xmax - api_vdc_window.xmin;
	    delta_y = api_vdc_window.ymax - api_vdc_window.ymin;
	    delta_z = api_vdc_window.zmax - api_vdc_window.zmin;

	    viewport_dc = evalViewportDc();

	    // In the x- and y-directions, the VDC window maps to the
	    // DC viewport.
	    //
	    scale_x = (viewport_dc.xmax - viewport_dc.xmin) / delta_x;
	    scale_y = (viewport_dc.ymax - viewport_dc.ymin) / delta_y;
	    scale_z = (viewport_dc.zmax - viewport_dc.zmin) / delta_z;

	    matrix[0][0] = scale_x;

	    // VDC can have either the y- and z-axes both pointing in the same
	    // directions as DC or both pointing in opposite directions.
	    // Reflection is necessary in the latter case.
	    //
	    if (dev_dc_orientation == api_vdc_orientation) {
		matrix[1][1] = scale_y;
		matrix[2][2] = scale_z;
	    }
	    else {
		matrix[1][1] = -scale_y;
		matrix[2][2] = -scale_z;
	    }

	    // The midpoints of the VDC window and DC viewport 
	    // map one-to-one independent of the orientations.
	    //
	    matrix[3][0] = ((viewport_dc.xmax + viewport_dc.xmin) -
			    (api_vdc_window.xmax + api_vdc_window.xmin) *
			    scale_x) / 2.;
	    matrix[3][1] = ((viewport_dc.ymax + viewport_dc.ymin) -
			    (api_vdc_window.ymax + api_vdc_window.ymin) *
			    matrix[1][1]) / 2.;
	    matrix[3][2] = ((viewport_dc.zmax + viewport_dc.zmin) -
			    (api_vdc_window.zmax + api_vdc_window.zmin) *
			    matrix[2][2]) / 2.;

	    // Make adjustment for jitter offset.
	    //
	    matrix[3][0] += jitter_offset.x;
	    matrix[3][1] += jitter_offset.y;

	    vdcToDc->disableReadOnly(flag_save);
	    vdcToDc->writeSpecific(matrix, XGL_TRANS_MEMBER_WINDOW);
	    vdcToDc->restoreReadOnly(flag_save);
	    break;

	case XGL_VDC_MAP_DEVICE:
	    //
	    // For this case, XGL ignores the application's VDC window 
	    // as well as the application's DC viewport and maps the VDC 
	    // space onto the DC space, on a pixel-by-pixel basis.  This 
	    // is suppose to be an Identity transformation if the application
	    // wants to access "directly" the bitmap.
	    //

	    if (dev_dc_orientation == api_vdc_orientation) {
		if ((jitter_offset.x == 0.0) && (jitter_offset.y == 0.0)) {
		    vdcToDc->disableReadOnly(flag_save);
		    vdcToDc->identity();
		    vdcToDc->restoreReadOnly(flag_save);
		}
		else {
		    matrix[0][0] = 1.0;
		    matrix[1][1] = 1.0;
		    matrix[2][2] = 1.0;
		    matrix[3][0] = jitter_offset.x;
		    matrix[3][1] = jitter_offset.y;
		    matrix[3][2] = 0.0;
    
		    vdcToDc->disableReadOnly(flag_save);
		    vdcToDc->writeSpecific(matrix, 
					   (XGL_TRANS_MEMBER_WINDOW |
					    XGL_TRANS_MEMBER_LENGTH_PRESERV));
		    vdcToDc->restoreReadOnly(flag_save);
		}
	    }
	    else {
		viewport_dc = evalViewportDc();

		matrix[0][0] =  1.0;
		matrix[1][1] = -1.0;
		matrix[2][2] = -1.0;
		matrix[3][0] = viewport_dc.xmin + jitter_offset.x;
		matrix[3][1] = viewport_dc.ymax + jitter_offset.y;
		matrix[3][2] = viewport_dc.zmax;

		vdcToDc->disableReadOnly(flag_save);
		vdcToDc->writeSpecific(matrix, 
				       (XGL_TRANS_MEMBER_WINDOW |
			   		XGL_TRANS_MEMBER_LENGTH_PRESERV));
		vdcToDc->restoreReadOnly(flag_save);
	    }
	    break;
	}

	invalidFlagA &= ~XGLI_VIEW_A_VDC_TO_DC;
    }
    return vdcToDc;
}

const Xgl_bounds_d3d& XglViewCache3d::evalApiVclipBounds()
{
    TRACE("XglViewCache3d::evalApiVclipBounds");

    invalidFlagA &= ~XGLI_VIEW_A_API_VCLIP_BOUNDS;
    return ((XglContext3d*) ctx)->getViewClipBounds();
}

const Xgl_bounds_d3d& XglViewCache3d::evalApiVdcWindow()
{
    TRACE("XglViewCache3d::evalApiVdcWindow");

    invalidFlagA &= ~XGLI_VIEW_A_API_VDC_WINDOW;
    return ((XglContext3d*) ctx)->getVdcWindow();
}

const Xgl_bounds_d3d& XglViewCache3d::evalApiDcViewport()
{
    TRACE("XglViewCache3d::evalApiDcViewport");

    invalidFlagA &= ~XGLI_VIEW_A_API_DC_VIEWPORT;
    return ((XglContext3d*) ctx)->getDcViewport();
}

Xgl_bounds_d3d& XglViewCache3d::evalVclipBoundsVdc()
{
    TRACE("XglViewCache3d::evalVclipBoundsVdc");

    if (invalidFlagA & XGLI_VIEW_A_VCLIP_BOUNDS_VDC) {

	Xgl_matrix_d3d		matrix;
	Xgl_bounds_d3d		vclip_bounds_dc;

	evalDcToVdc()->read((void *)matrix);
	vclip_bounds_dc = evalVclipBoundsDc();

	// Map the view clip bounds from DC to VDC.
	// The x-axis points to the right in both coordinates systems.
	//
	vclipBoundsVdc.xmin = vclip_bounds_dc.xmin * matrix[0][0] 
				+ matrix[3][0];
	vclipBoundsVdc.xmax = vclip_bounds_dc.xmax * matrix[0][0] 
				+ matrix[3][0];

	if (((XglContext3d*) ctx)->getDevice()->getDcOrientation()
		 != evalApiVdcOrientation()) {

	    // The y- and z-axes of VDC and DC point in opposite directions.
	    // Reverse min and max for y and z.
	    //
	    vclipBoundsVdc.ymin = vclip_bounds_dc.ymax * matrix[1][1] 
				      + matrix[3][1];
	    vclipBoundsVdc.ymax = vclip_bounds_dc.ymin * matrix[1][1] 
				      + matrix[3][1];
	    vclipBoundsVdc.zmin = vclip_bounds_dc.zmax * matrix[2][2] 
				      + matrix[3][2];
	    vclipBoundsVdc.zmax = vclip_bounds_dc.zmin * matrix[2][2] 
				      + matrix[3][2];
	}
	else {

	    // The y- and z-axes of VDC and DC point in the same directions.
	    // Maintain min and max for y and z.
	    //
	    vclipBoundsVdc.ymin = vclip_bounds_dc.ymin * matrix[1][1] 
				      + matrix[3][1];
	    vclipBoundsVdc.ymax = vclip_bounds_dc.ymax * matrix[1][1] 
				      + matrix[3][1];
	    vclipBoundsVdc.zmin = vclip_bounds_dc.zmin * matrix[2][2] 
				      + matrix[3][2];
	    vclipBoundsVdc.zmax = vclip_bounds_dc.zmax * matrix[2][2] 
				      + matrix[3][2];
	}

	invalidFlagA &= ~XGLI_VIEW_A_VCLIP_BOUNDS_VDC;
    }
    return vclipBoundsVdc;
}

Xgl_bounds_d3d& XglViewCache3d::evalVclipBoundsCc()
{
    TRACE("XglViewCache3d::evalVclipBoundsCc");

    // View clip bounds in CC is always [-1,1]x[-1,1]x[-1,1]; 
    // no calculation needed.
    //
    return vclipBoundsCc;
}

Xgl_bounds_d3d& XglViewCache3d::evalVclipBoundsDc()
{
    TRACE("XglViewCache3d::evalVclipBoundsDc");

    if (invalidFlagA & XGLI_VIEW_A_VCLIP_BOUNDS_DC) {

	double			bound_x, bound_y, bound_z;
	Xgl_matrix_d3d		matrix;
	Xgl_clip_planes		api_vclip_activity;
	Xgl_bounds_d3d		api_vclip_bounds;

	evalVdcToDc()->read((void *)matrix);
	api_vclip_activity = evalApiVclipActivity();
	api_vclip_bounds = evalApiVclipBounds();

	// The view clip bounds in DC can be as large as the DC viewport.
	// Start from this assumption and restrict each plane as required.
	//
	vclipBoundsDc = evalViewportDc();

	// For each of the application's specified clipping boundaries, 
	// if the plane is enabled for clipping, transform the corresponding 
	// coordinate by the vdcToDc matrix, and to check if the resulting 
	// clip boundary is more restrictive (it is kept) or not (it is 
	// rejected) than the default clip boundary.
	//
	if (api_vclip_activity & XGL_CLIP_XMIN) {
	    bound_x = api_vclip_bounds.xmin * matrix[0][0] + matrix[3][0];
	    if (bound_x > vclipBoundsDc.xmin)
		vclipBoundsDc.xmin = bound_x;
	}
	
	if (api_vclip_activity & XGL_CLIP_XMAX) {
	    bound_x = api_vclip_bounds.xmax * matrix[0][0] + matrix[3][0];
	    if (bound_x < vclipBoundsDc.xmax)
		vclipBoundsDc.xmax = bound_x;
	}
	
	// If the y- and z-orientations of the VDC and DC don't match, swap 
	// the min and max clipping boundaries for y and z (otherwise 
	// min > max and everything will be clipped).  This is a little 
	// tricky, since you've got to handle the case when only the min 
	// or the max of the coordinates in question set (so you don't the 
	// other clipping range to swap with).
	//
	// The result: If the orientations don't match, we calculate the 
	// boundary, and put it in the opposite bound.  Then we have to 
	// switch the clip flags so the clippers will clip against the 
	// opposite bound too.  This is done by evalVclipActivity().
	//

	if (((XglContext3d*) ctx)->getDevice()->getDcOrientation()
		 != evalApiVdcOrientation()) {

	    // The y- and z-axes of VDC and DC point in opposite directions.

	    // Reverse y-min and y-max computations.
	    //
	    if (api_vclip_activity & XGL_CLIP_YMIN) {
		bound_y = api_vclip_bounds.ymin * matrix[1][1] + matrix[3][1];
		if (bound_y < vclipBoundsDc.ymax)
		    vclipBoundsDc.ymax = bound_y;
	    }
	    if (api_vclip_activity & XGL_CLIP_YMAX) {
		bound_y = api_vclip_bounds.ymax * matrix[1][1] + matrix[3][1];
		if (bound_y > vclipBoundsDc.ymin)
		    vclipBoundsDc.ymin = bound_y;
	    }

	    // Reverse z-min and z-max computations.
	    //
	    if (api_vclip_activity & XGL_CLIP_ZMIN) {
		bound_z = api_vclip_bounds.zmin * matrix[2][2] + matrix[3][2];
		if (bound_z < vclipBoundsDc.zmax)
		    vclipBoundsDc.zmax = bound_z;
	    }
	    if (api_vclip_activity & XGL_CLIP_ZMAX) {
		bound_z = api_vclip_bounds.zmax * matrix[2][2] + matrix[3][2];
		if (bound_z > vclipBoundsDc.zmin)
		    vclipBoundsDc.zmin = bound_z;
	    }
	}
	else {

	    // The y- and z-axes of VDC and DC point the same directions.

	    if (api_vclip_activity & XGL_CLIP_YMIN) {
		bound_y = api_vclip_bounds.ymin * matrix[1][1] + matrix[3][1];
		if (bound_y > vclipBoundsDc.ymin)
		    vclipBoundsDc.ymin = bound_y;
	    }
	    if (api_vclip_activity & XGL_CLIP_YMAX) {
		bound_y = api_vclip_bounds.ymax * matrix[1][1] + matrix[3][1];
		if (bound_y < vclipBoundsDc.ymax)
		    vclipBoundsDc.ymax = bound_y;
	    }
	    if (api_vclip_activity & XGL_CLIP_ZMIN) {
		bound_z = api_vclip_bounds.zmin * matrix[2][2] + matrix[3][2];
		if (bound_z > vclipBoundsDc.zmin)
		    vclipBoundsDc.zmin = bound_z;
	    }
	    if (api_vclip_activity & XGL_CLIP_ZMAX) {
		bound_z = api_vclip_bounds.zmax * matrix[2][2] + matrix[3][2];
		if (bound_z < vclipBoundsDc.zmax)
		    vclipBoundsDc.zmax = bound_z;
	    }
	}
	
	// This is a floating-point adjustment for clipping operations.
	// The parametric equation of the line segment is used for clipping
	// lines and polygons.  Therefore, x, y, and z are calculated from the
	// intersection parameter and this can produce some truncation errors 
	// when converting coordinates from float to int.  Instead of doing 
	// the rounding by adding/subtracting 0.5 to/from the float-point
	// representation of the vertex and then truncating to int (this 
	// represents at least 3 x num_points additions, we modify the 
	// clipping boundaries.
	//
	// TODO: Re-evaluate this policy when subpixel accurate renderers
	// are available.
	//
	// vclipBoundsDc.xmin = (Xgl_usgn32) vclipBoundsDc.xmin - 0.5;
	// vclipBoundsDc.xmax = (Xgl_usgn32) vclipBoundsDc.xmax + 0.5;
	// vclipBoundsDc.ymin = (Xgl_usgn32) vclipBoundsDc.ymin - 0.5;
	// vclipBoundsDc.ymax = (Xgl_usgn32) vclipBoundsDc.ymax + 0.5;
	// vclipBoundsDc.zmin = (Xgl_usgn32) vclipBoundsDc.zmin - 0.5;
	// vclipBoundsDc.zmax = (Xgl_usgn32) vclipBoundsDc.zmax + 0.5;
    
	invalidFlagA &= ~XGLI_VIEW_A_VCLIP_BOUNDS_DC;
    }
    return vclipBoundsDc;
}

Xgl_clip_planes XglViewCache3d::evalVclipActivity()
{
    TRACE("XglViewCache3d::evalVclipActivity");

    if (invalidFlagA & XGLI_VIEW_A_VCLIP_ACTIVITY) {

	Xgl_clip_planes api_vclip_activity;

	// Start with the application's view clip plane activity.
	// 
	api_vclip_activity = evalApiVclipActivity();

	if (((XglContext3d*) ctx)->getDevice()->getDcOrientation() 
	    != evalApiVdcOrientation()) {

	    // The y- and z-axes of VDC point in directions opposite
	    // to those of DC.  Swap the y- and z-clip flags and leave
	    // those for x unchanged.
	    //
	    vclipActivity = ((api_vclip_activity & XGL_CLIP_YMIN)
				? XGL_CLIP_YMAX
				: NULL) |
			    ((api_vclip_activity & XGL_CLIP_YMAX)
				? XGL_CLIP_YMIN
				: NULL) |
			    ((api_vclip_activity & XGL_CLIP_ZMIN)
				? XGL_CLIP_ZMAX
				: NULL) |
			    ((api_vclip_activity & XGL_CLIP_ZMAX)
				? XGL_CLIP_ZMIN
				: NULL) |
			    (api_vclip_activity & 
				(XGL_CLIP_XMIN | XGL_CLIP_XMAX));
	}
	else {

	    // The y- and z-axes of VDC point in the same directions
	    // as those of DC.  Transfer the flags directly.
	    //
	    vclipActivity = api_vclip_activity;
	}

	// Geometric clipping at the xmin, xmax, ymin, and ymax boundaries is
	// always required to avoid sending geometry to a device outside of its
	// maximum coordinates; it is optional at the zmin and zmax boundaries.
	//
	vclipActivity |= XGL_CLIP_XMIN | XGL_CLIP_XMAX |
			 XGL_CLIP_YMIN | XGL_CLIP_YMAX;

	invalidFlagA &= ~XGLI_VIEW_A_VCLIP_ACTIVITY;
    }
    return vclipActivity;
}

Xgl_bounds_d3d& XglViewCache3d::evalViewportDc()
{
    TRACE("XglViewCache3d::evalViewportDc");

    if (invalidFlagA & XGLI_VIEW_A_VIEWPORT_DC) {

	Xgl_bounds_d3d		api_vdc_window;
	Xgl_pt_d3d		dev_max_coord;

	api_vdc_window = evalApiVdcWindow();
	dev_max_coord = ((XglContext3d*) ctx)->
				getDevice()->getMaximumCoordinates();

	// TODO: Adjust the DC viewport for jitter when subpixel
	// accurate renderers are available.
	// 
	switch (evalApiVdcMap()) {

	case XGL_VDC_MAP_OFF:
	    //
	    // Use the application's DC viewport.  If it extends outside of
	    // the maximum coordinates of the device, then use the maximum
	    // coordinates.  This is probably not what the application wanted,
	    // but it is the application's responsibility to ensure that the
	    // DC viewport is entirely inside the maximum coordinates of the
	    // the device.  The application should reduce the DC viewport so
	    // that remains inside the limits and reduce the VDC window by a 
	    // corresponding amount.
	    //

	    viewportDc = evalApiDcViewport();

	    if (viewportDc.xmin < 0.0 ||
		viewportDc.ymin < 0.0 ||
		viewportDc.zmin < 0.0 ||
		viewportDc.xmax > dev_max_coord.x ||
		viewportDc.ymax > dev_max_coord.y ||
		viewportDc.zmax > dev_max_coord.z) {
		//
		// This may happen after a resize event.
		//
		viewportDc.xmin = 0.0;
		viewportDc.ymin = 0.0;
		viewportDc.zmin = 0.0;
		viewportDc.xmax = dev_max_coord.x;
		viewportDc.ymax = dev_max_coord.y;
		viewportDc.zmax = dev_max_coord.z;
	    }
	    break;

	case XGL_VDC_MAP_ALL:
	case XGL_VDC_MAP_DEVICE:
	    //
	    // For these cases, use the maximum boundaries of the device.
	    //
	    viewportDc.xmin = 0.0;
	    viewportDc.ymin = 0.0;
	    viewportDc.zmin = 0.0;
	    viewportDc.xmax = dev_max_coord.x;
	    viewportDc.ymax = dev_max_coord.y;
	    viewportDc.zmax = dev_max_coord.z;
	    break;

	case XGL_VDC_MAP_ASPECT:
	    //
	    // For this case, use the maximum boundaries of the device
	    // to the limit allowed by the constraint of retaining the
	    // aspect ratio of the VDC window.
	    //

	    double	scale_x, scale_y;
	    double	delta_x, delta_y;

	    viewportDc.xmin = 0.0;
	    viewportDc.ymin = 0.0;
	    viewportDc.zmin = 0.0;
	    viewportDc.zmax = dev_max_coord.z;
	
	    delta_x = api_vdc_window.xmax - api_vdc_window.xmin;
	    delta_y = api_vdc_window.ymax - api_vdc_window.ymin;
	    scale_x = dev_max_coord.x / delta_x;
	    scale_y = dev_max_coord.y / delta_y;
	    if (scale_x < scale_y) {
		viewportDc.xmax = dev_max_coord.x;
		viewportDc.ymax = scale_x * delta_y;
	    }
	    else {
		viewportDc.xmax = scale_y * delta_x;
		viewportDc.ymax = dev_max_coord.y;
	    }
	    break;
	}

	// TODO: unlike XGL 2.0, XGL 3.0 does not set the DC viewport
	// in the context to the internally computed value.  If this
	// changes later so that 3.0 matches 2.0, do not call the API 
	// function to set the DC viewport in the context because that 
	// action would invalidate the VDC to DC data when it should not.

	invalidFlagA &= ~XGLI_VIEW_A_VIEWPORT_DC;
    }
    return viewportDc;
}

Xgl_boolean XglViewCache3d::evalApiVclipPlusW()
{
    TRACE("XglViewCache3d::evalApiVclipPlusW");

    invalidFlagB &= ~XGLI_VIEW_B_API_VCLIP_PLUS_W;
    return ((XglContext3d*) ctx)->getViewClipPlusWOnly();
}

Xgl_depth_cue_mode XglViewCache3d::evalApiDepthCueMode()
{
    TRACE("XglViewCache3d::evalApiDepthCueMode");

    invalidFlagB &= ~XGLI_VIEW_B_API_DEPTH_CUE_MODE;
    return ((XglContext3d*) ctx)->getDepthCueMode();
}

Xgl_hlhsr_mode XglViewCache3d::evalApiHlhsrMode()
{
    TRACE("XglViewCache3d::evalApiHlhsrMode");

    invalidFlagB &= ~XGLI_VIEW_B_API_HLHSR_MODE;
    return ((XglContext3d*) ctx)->getHlhsrMode();
}

const Xgl_pt_d2d& XglViewCache3d::evalApiJitterOffset()
{
    TRACE("XglViewCache3d::evalApiJitterOffset");

    invalidFlagB &= ~XGLI_VIEW_B_API_JITTER_OFFSET;
    return ((XglContext3d*) ctx)->getJitterOffset();
}

XglTransform* XglViewCache3d::evalLcToVdc()
{
    TRACE("XglViewCache3d::evalLcToVdc");

    if (invalidFlagB & XGLI_VIEW_B_LC_TO_VDC) {
	factorView();
    }
    return lcToVdc;
}

XglTransform* XglViewCache3d::evalVdcToLc()
{
    TRACE("XglViewCache3d::evalVdcToLc");

    if (invalidFlagB & XGLI_VIEW_B_VDC_TO_LC) {
	factorView();
    }
    return vdcToLc;
}

XglTransform* XglViewCache3d::evalCcToLc()
{
    TRACE("XglViewCache3d::evalCcToLc");

    if (invalidFlagB & XGLI_VIEW_B_CC_TO_LC) {
	Xgli_trans_flags	flag_save;

	ccToLc->disableReadOnly(flag_save);
	ccToLc->multiply(evalCcToVdc(), evalVdcToLc());
	ccToLc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_CC_TO_LC;
    }
    return ccToLc;
}

XglTransform* XglViewCache3d::evalLcToDc()
{
    TRACE("XglViewCache3d::evalLcToDc");

    if (invalidFlagB & XGLI_VIEW_B_LC_TO_DC) {
	Xgli_trans_flags	flag_save;

	lcToDc->disableReadOnly(flag_save);
	lcToDc->multiply(evalLcToVdc(), evalVdcToDc());
	lcToDc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_LC_TO_DC;
    }
    return lcToDc;
}

XglTransform* XglViewCache3d::evalMcToLc()
{
    TRACE("XglViewCache3d::evalMcToLc");

    if (invalidFlagB & XGLI_VIEW_B_MC_TO_LC) {
	Xgli_trans_flags	flag_save;

	mcToLc->disableReadOnly(flag_save);
	mcToLc->multiply(evalMcToWc(), evalWcToLc());
	mcToLc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_MC_TO_LC;
    }
    return mcToLc;
}

XglTransform* XglViewCache3d::evalLcToMc()
{
    TRACE("XglViewCache3d::evalLcToMc");

    if (invalidFlagB & XGLI_VIEW_B_LC_TO_MC) {
	Xgli_trans_flags	flag_save;

	lcToMc->disableReadOnly(flag_save);
	lcToMc->multiply(evalLcToWc(), evalWcToMc());
	lcToMc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_LC_TO_MC;
    }
    return lcToMc;
}

XglTransform* XglViewCache3d::evalLcToCc()
{
    TRACE("XglViewCache3d::evalLcToCc");

    if (invalidFlagB & XGLI_VIEW_B_LC_TO_CC) {
	Xgli_trans_flags	flag_save;

	lcToCc->disableReadOnly(flag_save);
	lcToCc->multiply(evalLcToVdc(), evalVdcToCc());
	lcToCc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_LC_TO_CC;
    }
    return lcToCc;
}

XglTransform* XglViewCache3d::evalWcToMc()
{
    TRACE("XglViewCache3d::evalWcToMc");

    if (invalidFlagB & XGLI_VIEW_B_WC_TO_MC) {
	Xgli_trans_flags	flag_save;

	wcToMc->disableReadOnly(flag_save);
	wcToMc->invert(evalMcToWc());
	wcToMc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_WC_TO_MC;
    }
    return wcToMc;
}

XglTransform* XglViewCache3d::evalWcToLc()
{
    TRACE("XglViewCache3d::evalWcToLc");

    if (invalidFlagB & XGLI_VIEW_B_WC_TO_LC) {
	factorView();
    }
    return wcToLc;
}

XglTransform* XglViewCache3d::evalLcToIc()
{
    TRACE("XglViewCache3d::evalLcToIc");

    if (invalidFlagB & XGLI_VIEW_B_LC_TO_IC) {
	factorView();
    }
    return lcToIc;
}

XglTransform* XglViewCache3d::evalIcToVdc()
{
    TRACE("XglViewCache3d::evalIcToVdc");

    if (invalidFlagB & XGLI_VIEW_B_IC_TO_VDC) {
	factorView();
    }
    return icToVdc;
}

XglTransform* XglViewCache3d::evalVdcToWc()
{
    TRACE("XglViewCache3d::evalVdcToWc");

    if (invalidFlagB & XGLI_VIEW_B_VDC_TO_WC) {
	Xgli_trans_flags	flag_save;

	vdcToWc->disableReadOnly(flag_save);
	vdcToWc->multiply(evalVdcToLc(), evalLcToWc());
	vdcToWc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_VDC_TO_WC;
    }
    return vdcToWc;
}

XglTransform* XglViewCache3d::evalCcToWc()
{
    TRACE("XglViewCache3d::evalCcToWc");

    if (invalidFlagB & XGLI_VIEW_B_CC_TO_WC) {
	Xgli_trans_flags	flag_save;

	ccToWc->disableReadOnly(flag_save);
	ccToWc->multiply(evalCcToVdc(), evalVdcToWc());
	ccToWc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_CC_TO_WC;
    }
    return ccToWc;
}

XglTransform* XglViewCache3d::evalDcToLc()
{
    TRACE("XglViewCache3d::evalDcToLc");

    if (invalidFlagB & XGLI_VIEW_B_DC_TO_LC) {
	Xgli_trans_flags	flag_save;

	dcToLc->disableReadOnly(flag_save);
	dcToLc->multiply(evalDcToVdc(), evalVdcToLc());
	dcToLc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_DC_TO_LC;
    }
    return dcToLc;
}

XglTransform* XglViewCache3d::evalDcToWc()
{
    TRACE("XglViewCache3d::evalDcToWc");

    if (invalidFlagB & XGLI_VIEW_B_DC_TO_WC) {
	Xgli_trans_flags	flag_save;

	dcToWc->disableReadOnly(flag_save);
	dcToWc->multiply(evalDcToLc(), evalLcToWc());
	dcToWc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_DC_TO_WC;
    }
    return dcToWc;
}

XglTransform* XglViewCache3d::evalDcToMc()
{
    TRACE("XglViewCache3d::evalDcToMc");

    if (invalidFlagB & XGLI_VIEW_B_DC_TO_MC) {
	Xgli_trans_flags	flag_save;

	dcToMc->disableReadOnly(flag_save);
	dcToMc->multiply(evalDcToWc(), evalWcToMc());
	dcToMc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_DC_TO_MC;
    }
    return dcToMc;
}

XglTransform* XglViewCache3d::evalLcToWc()
{
    TRACE("XglViewCache3d::evalLcToWc");

    if (invalidFlagB & XGLI_VIEW_B_LC_TO_WC) {
	Xgli_trans_flags	flag_save;

	lcToWc->disableReadOnly(flag_save);
	lcToWc->invert(evalWcToLc());
	lcToWc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_LC_TO_WC;
    }
    return lcToWc;
}

XglTransform* XglViewCache3d::evalCcToMc()
{
    TRACE("XglViewCache3d::evalCcToMc");

    if (invalidFlagB & XGLI_VIEW_B_CC_TO_MC) {
	Xgli_trans_flags	flag_save;

	ccToMc->disableReadOnly(flag_save);
	ccToMc->multiply(evalCcToWc(), evalWcToMc());
	ccToMc->restoreReadOnly(flag_save);
	invalidFlagB &= ~XGLI_VIEW_B_CC_TO_MC;
    }
    return ccToMc;
}

const XglLight* const * XglViewCache3d::evalApiLights()
{
    TRACE("XglViewCache3d::evalApiLights");

    invalidFlagC &= ~XGLI_VIEW_C_API_LIGHTS;

    // Need to cast returned value to avoid misleading C++ compiler warning.
    //
    return (const XglLight* const *) ((XglContext3d*) ctx)->getLights();
}

const Xgl_plane* XglViewCache3d::evalApiMclipPlanes()
{
    TRACE("XglViewCache3d::evalApiMclipPlanes");

    invalidFlagC &= ~XGLI_VIEW_C_API_MCLIP_PLANES;
    return ((XglContext3d*) ctx)->getModelClipPlanes();
}

Xgl_surf_cull_mode XglViewCache3d::evalApiFaceCull()
{
    TRACE("XglViewCache3d::evalApiFaceCull");

    invalidFlagC &= ~XGLI_VIEW_C_API_FACE_CULL;
    return ((XglContext3d*) ctx)->getSurfFaceCull();
}

Xgl_boolean XglViewCache3d::evalApiFaceDistinguish()
{
    TRACE("XglViewCache3d::evalApiFaceDistinguish");

    invalidFlagC &= ~XGLI_VIEW_C_API_FACE_DISTINGUISH;
    return ((XglContext3d*) ctx)->getSurfFaceDistinguish();
}

Xgl_surf_illumination XglViewCache3d::evalApiFrontIllum()
{
    TRACE("XglViewCache3d::evalApiFrontIllum");

    invalidFlagC &= ~XGLI_VIEW_C_API_FRONT_ILLUM;
    return ((XglContext3d*) ctx)->getSurfFrontIllumination();
}

Xgl_surf_illumination XglViewCache3d::evalApiBackIllum()
{
    TRACE("XglViewCache3d::evalApiBackIllum");

    invalidFlagC &= ~XGLI_VIEW_C_API_BACK_ILLUM;
    return ((XglContext3d*) ctx)->getSurfBackIllumination();
}

Xgl_boolean XglViewCache3d::evalApiSilhouetteEdge()
{
    TRACE("XglViewCache3d::evalApiSilhouetteEdge");

    invalidFlagC &= ~XGLI_VIEW_C_API_SILHOUETTE_EDGE;
    return ((XglContext3d*) ctx)->getSurfSilhouetteEdgeFlag();
}

void XglViewCache3d::evalApiDcuePlanes(double plane[])
{
    TRACE("XglViewCache3d::evalApiDcuePlanes");

    invalidFlagC &= ~XGLI_VIEW_C_API_DCUE_PLANES;
    ((XglContext3d*) ctx)->getDepthCueRefPlanes(plane);
}

Xgl_boolean XglViewCache3d::evalTrue()
{
    TRACE("XglViewCache3d::evalTrue");

    return TRUE;
}

//
// changeLights increases or decreases the number of lights to
// match the number set by the application.
//
Xgl_sgn32 XglViewCache3d::changeLights (XglLight**&	lights,
					Xgl_usgn32&	old_num, 
					Xgl_usgn32	new_num)
{
    TRACE("XglViewCache3d::changeLights");

    XglLight**  new_lights = NULL;
    Xgl_usgn32	i = 0;

    if (new_num != 0) {

	// Allocate the new array of light pointers
	new_lights = new XglLight*[new_num];

	if (new_lights == NULL) {
	    // TODO: error processing
	    // was xgli_sys_error_report ((-1), 0);
	    return -1;
	}

	// Copy the relevant light pointers
	Xgl_usgn32 light_num = XGLI_MIN(new_num, old_num);
	for (i = 0; i < light_num; i++) {
	    new_lights[i] = lights[i];
	}

	XglSysState* sys_state;
	sys_state = ((XglContext3d*) ctx)->getSysState();

	if (new_num < old_num) {
	    // Destroy unused lights
	    //
	    for (i = new_num; i < old_num; i++) {
		sys_state->objectDestroy(lights[i]);
	    }
	}
	else {
	    // Create new lights
	    //
	    for (i = old_num; i < new_num; i++) {
		new_lights[i] = sys_state->createLight();
	    }
	}
    }

    if (old_num != 0) {
	// Get rid of the old array of light pointers
	XGLI_DELETE_ARRAY(lights);
    }

    lights = new_lights;
    old_num = new_num;
    return 0;
}

//
// evalLights transforms the lights from WC to another coordinate system.
//
void XglViewCache3d::evalLights (XglLight* const *lights, 
				 XglTransform*	point_trans,
				 XglTransform*	normal_trans)
{
    TRACE("XglViewCache3d::evalLights");

    Xgl_usgn32			ctx_light_num;
    const XglLight* const *	ctx_lights;
    Xgl_usgn32			i;
    Xgl_light_type		type;
    Xgl_pt			pt;
    Xgl_pt_d3d			pt_d3d;
    Xgl_pt_f3d			pt_f3d_src;
    Xgl_pt_f3d			pt_f3d_dest;

    ctx_light_num = ((XglContext3d*) ctx)->getLightNum();
    ctx_lights = evalApiLights();
    pt.pt_type = XGL_PT_D3D;
    pt.pt.d3d = &pt_d3d;

    // Transform each light to the new coordinate system.  Pipelines
    // are responsible for ensuring that the transform preserves angles.
    // A non-angle-preserving transform will not give correct lighting
    // results in the new coordinate system.
    //
    for (i = 0; i < ctx_light_num; i++) {

	// Set light type and color
	//
	type = ctx_lights[i]->getType();
	lights[i]->setType (type);
	lights[i]->setColor (ctx_lights[i]->getColor());

	// Set parameters by light type
	//
	switch (type) {

	case XGL_LIGHT_AMBIENT:
	    break;

	case XGL_LIGHT_DIRECTIONAL:
	    // Calculate direction in new coordinate system.
	    //
	    pt_f3d_src = ctx_lights[i]->getDirection();
	    normal_trans->transUnitNormal(&pt_f3d_src, &pt_f3d_dest);
	    lights[i]->setDirection(pt_f3d_dest);
	    break;

	case XGL_LIGHT_POSITIONAL:
	    // Calculate position in new coordinate system.
	    //
	    pt_d3d = ctx_lights[i]->getPosition();
	    point_trans->point(&pt);
	    lights[i]->setPosition(pt_d3d);

	    // Set attenuation factors.
	    //
	    lights[i]->setAttenuation1(ctx_lights[i]->getAttenuation1());
	    lights[i]->setAttenuation2(ctx_lights[i]->getAttenuation2() /
					point_trans->getIsotropicScale());
	    break;

	case XGL_LIGHT_SPOT:
	    // Calculate direction in new coordinate system.
	    //
	    pt_f3d_src = ctx_lights[i]->getDirection();
	    normal_trans->transUnitNormal(&pt_f3d_src, &pt_f3d_dest);
	    lights[i]->setDirection(pt_f3d_dest);

	    // Calculate position in new coordinate system.
	    //
	    pt_d3d = ctx_lights[i]->getPosition();
	    point_trans->point(&pt);
	    lights[i]->setPosition(pt_d3d);

	    // Set attenuation factors.
	    //
	    lights[i]->setAttenuation1(ctx_lights[i]->getAttenuation1());
	    lights[i]->setAttenuation2(ctx_lights[i]->getAttenuation2() /
					point_trans->getIsotropicScale());

	    // Set spot light parameters.
	    //
	    lights[i]->setSpotAngle(ctx_lights[i]->getSpotAngle());
	    lights[i]->setSpotExponent(ctx_lights[i]->getSpotExponent());
	    break;

	default:
	    // TODO report error
	    break;
	}
    }
}

XglLight** XglViewCache3d::evalLightsMc()
{
    TRACE("XglViewCache3d::evalLightsMc");

    if (invalidFlagC & XGLI_VIEW_C_LIGHTS_MC) {
	Xgl_usgn32	ctx_light_num;

	ctx_light_num = ((XglContext3d*) ctx)->getLightNum();

	if (ctx_light_num != lightNumMc) {
	    if (changeLights (lightsMc, lightNumMc, ctx_light_num) != 0) {
		// Oops!  Couldn't allocate enough lights.  Just return
		// without clearing invalidFlagC, and hope that next time
		// there will be enough memory.
		//
		return lightsMc;
	    }
	}

	// Transform lights to MC.
	//
	evalLights (lightsMc, evalWcToMc(), evalMcToWc());

	invalidFlagC &= ~XGLI_VIEW_C_LIGHTS_MC;
    }
    return lightsMc;
}

XglLight** XglViewCache3d::evalLightsLc()
{
    TRACE("XglViewCache3d::evalLightsLc");

    if (invalidFlagC & XGLI_VIEW_C_LIGHTS_LC) {
	Xgl_usgn32	ctx_light_num;

	ctx_light_num = ((XglContext3d*) ctx)->getLightNum();

	if (ctx_light_num != lightNumLc) {
	    if (changeLights (lightsLc, lightNumLc, ctx_light_num) != 0) {
		// Oops!  Couldn't allocate enough lights.  Just return
		// without clearing invalidFlagC, and hope that next time
		// there will be enough memory.
		//
		return lightsLc;
	    }
	}

	// Transform lights to LC.
	//
	evalLights (lightsLc, evalWcToLc(), evalLcToWc());

	invalidFlagC &= ~XGLI_VIEW_C_LIGHTS_LC;
    }
    return lightsLc;
}

Xgl_pt_d3d& XglViewCache3d::evalEyeMc()
{
    TRACE("XglViewCache3d::evalEyeMc");

    if (invalidFlagC & XGLI_VIEW_C_EYE_MC) {

	const Xgl_matrix_d3d*	matrix;
	double x, y, z, w;

	matrix = (const Xgl_matrix_d3d*) (evalDcToMc()->getMatrixDouble());
	x = (*matrix)[2][0];
	y = (*matrix)[2][1];
	z = (*matrix)[2][2];
	w = (*matrix)[2][3];

	if (evalParallelProj()) {

	    // Parallel projection yields an eye vector pointing from
	    // eye to object.
	    //
	    double  length = sqrt(x*x + y*y + z*z);

	    eyeMc.x = x / length;
	    eyeMc.y = y / length;
	    eyeMc.z = z / length;
	}
	else {

	    // Perspective projection yields an eye point
	    //
	    eyeMc.x = x / w;
	    eyeMc.y = y / w;
	    eyeMc.z = z / w;
	}

	invalidFlagC &= ~XGLI_VIEW_C_EYE_MC;
    }
    return eyeMc;
}

Xgl_pt_d3d& XglViewCache3d::evalEyeLc()
{
    TRACE("XglViewCache3d::evalEyeLc");

    if (invalidFlagC & XGLI_VIEW_C_EYE_LC) {

	const Xgl_matrix_d3d*	matrix;
	double x, y, z, w;

	matrix = (const Xgl_matrix_d3d*) (evalDcToLc()->getMatrixDouble());
	x = (*matrix)[2][0];
	y = (*matrix)[2][1];
	z = (*matrix)[2][2];
	w = (*matrix)[2][3];

	if (evalParallelProj()) {

	    // Parallel projection yields an eye vector pointing from
	    // eye to object.
	    //
	    double  length = sqrt(x*x + y*y + z*z);

	    eyeLc.x = x / length;
	    eyeLc.y = y / length;
	    eyeLc.z = z / length;
	}
	else {

	    // Perspective projection yields an eye point
	    //
	    eyeLc.x = x / w;
	    eyeLc.y = y / w;
	    eyeLc.z = z / w;
	}

	invalidFlagC &= ~XGLI_VIEW_C_EYE_LC;
    }
    return eyeLc;
}

Xgl_pt_d3d& XglViewCache3d::evalEyeVdc()
{
    TRACE("XglViewCache3d::evalEyeVdc");

    if (invalidFlagC & XGLI_VIEW_C_EYE_VDC) {

	const Xgl_matrix_d3d*	matrix;
	double x, y, z, w;

	matrix = (const Xgl_matrix_d3d*) (evalDcToVdc()->getMatrixDouble());
	x = (*matrix)[2][0];
	y = (*matrix)[2][1];
	z = (*matrix)[2][2];
	w = (*matrix)[2][3];

	// Parallel projection yields an eye vector pointing from
	// eye to object.
	//
	double  length = sqrt(x*x + y*y + z*z);

	eyeVdc.x = x / length;
	eyeVdc.y = y / length;
	eyeVdc.z = z / length;

	invalidFlagC &= ~XGLI_VIEW_C_EYE_VDC;
    }
    return eyeVdc;
}

Xgl_pt_d3d& XglViewCache3d::evalEyeCc()
{
    TRACE("XglViewCache3d::evalEyeCc");

    if (invalidFlagC & XGLI_VIEW_C_EYE_CC) {

	const Xgl_matrix_d3d*	matrix;
	double x, y, z, w;

	matrix = (const Xgl_matrix_d3d*) (evalDcToCc()->getMatrixDouble());
	x = (*matrix)[2][0];
	y = (*matrix)[2][1];
	z = (*matrix)[2][2];
	w = (*matrix)[2][3];

	// Parallel projection yields an eye vector pointing from
	// eye to object.
	//
	double  length = sqrt(x*x + y*y + z*z);

	eyeCc.x = x / length;
	eyeCc.y = y / length;
	eyeCc.z = z / length;

	invalidFlagC &= ~XGLI_VIEW_C_EYE_CC;
    }
    return eyeCc;
}

Xgl_boolean XglViewCache3d::evalParallelProj()
{
    TRACE("XglViewCache3d::evalParallelProj");

    if (invalidFlagC & XGLI_VIEW_C_PARALLEL_PROJ ) {
	factorView();
    }
    return parallelProj;
}

//
// changeMclipPlanes increases or decreases the number of model clip 
// planes to match the number set by the application.
//
Xgl_sgn32 XglViewCache3d::changeMclipPlanes (Xgli_plane*&	planes,
					     Xgl_usgn32&	old_num,
					     Xgl_usgn32		new_num)
{
    TRACE("XglViewCache3d::changeMclipPlanes");

    Xgli_plane*  new_planes = NULL;

    if (new_num != 0) {

	// Allocate the new array of planes
	new_planes = new Xgli_plane[new_num];

	if (new_planes == NULL) {
	    // TODO: error processing
	    // was xgli_sys_error_report ((-1), 0);
	    return -1;
	}
    }

    if (old_num != 0) {
	// Get rid of the old array of planes
	XGLI_DELETE_ARRAY(planes);
    }

    planes = new_planes;
    old_num = new_num;
    return 0;
}

//
// evalMclipPlanesParallel transforms the model clip planes from WC to another
// coordinate system for parallel projection transforms.
//
void XglViewCache3d::evalMclipPlanesParallel (Xgli_plane*	planes, 
					      XglTransform*	point_trans,
					      XglTransform*	normal_trans)
{
    TRACE("XglViewCache3d::evalMclipPlanesParallel");

    Xgl_usgn32			ctx_plane_num;
    const Xgl_plane*		ctx_planes;
    Xgl_usgn32			i;
    Xgl_pt			pt;

    ctx_plane_num = ((XglContext3d*) ctx)->getModelClipPlaneNum();
    ctx_planes = evalApiMclipPlanes();
    pt.pt_type = XGL_PT_D3D;

    // Transform each model clip plane to the new coordinate system.
    //
    for (i = 0; i < ctx_plane_num; i++) {

	// Calculate normal in new coordinate system.
	//
	normal_trans->transUnitNormalDouble (&(ctx_planes[i].normal), 
					     &(planes[i].normal));

	// Calculate position in new coordinate system.
	//
	planes[i].pt = ctx_planes[i].pt;
	pt.pt.d3d = &(planes[i].pt);
	point_trans->point(&pt);

	// Calculate dot product
	planes[i].p_dot_n = planes[i].pt.x * planes[i].normal.x +
			    planes[i].pt.y * planes[i].normal.y +
			    planes[i].pt.z * planes[i].normal.z;
    }
}

//
// evalMclipPlanesPerspective transforms the model clip planes from 
// WC to another coordinate system for perspective projection transforms.
// Adapted from LeoSparc.
//
void XglViewCache3d::evalMclipPlanesPerspective (Xgli_plane*	planes, 
						 XglTransform*	point_trans)
{
    TRACE("XglViewCache3d::evalMclipPlanesPerspective");

    Xgl_usgn32			ctx_plane_num;
    const Xgl_plane*		ctx_planes;
    Xgl_usgn32			i, j, k;
    const Xgl_matrix_d3d*	matrix;

    double x_wc;		// x, y, z components of a point in WC
    double y_wc;
    double z_wc;
    double w_inv;		// w_inv = 1.0 / w;
    double new_normx;		// Normal to plane in transformed space
    double new_normy;
    double new_normz;
    double dx01, dy01, dz01;	// Temps for cross product
    double dx02, dy02, dz02;
    double nx_wc;		// x, y, z components of a normal
    double ny_wc;
    double nz_wc;
    double nx_wc_abs;		// Absolute values of normal
    double ny_wc_abs;
    double nz_wc_abs;
    double curr_plane_pts[3][3]; // 3 points in the new plane
    double curr_plane_eqn[4];	// Equation of plane in WC
    double length;		// Length of the normal
    double delta;		// A displacement for other points in the plane

    ctx_plane_num = ((XglContext3d*) ctx)->getModelClipPlaneNum();
    ctx_planes = evalApiMclipPlanes();
    matrix = (const Xgl_matrix_d3d*) point_trans->getMatrixDouble();

    // Transform each model clip plane to the new coordinate system.
    //
    for (k = 0; k < ctx_plane_num; k++) {

	// Transform plane point from WC to target coordinate system
	//
	x_wc = ctx_planes[k].pt.x;
	y_wc = ctx_planes[k].pt.y;
	z_wc = ctx_planes[k].pt.z;

	w_inv = 1.0 / (x_wc * (*matrix)[0][3] +  y_wc * (*matrix)[1][3] +
		       z_wc * (*matrix)[2][3] +         (*matrix)[3][3]);

	planes[k].pt.x = curr_plane_pts[0][0] = 
		(x_wc * (*matrix)[0][0] + y_wc * (*matrix)[1][0] + 
		 z_wc * (*matrix)[2][0] +        (*matrix)[3][0]) * w_inv;

	planes[k].pt.y = curr_plane_pts[0][1] = 
		(x_wc * (*matrix)[0][1] + y_wc * (*matrix)[1][1] + 
		 z_wc * (*matrix)[2][1] +        (*matrix)[3][1]) * w_inv;

	planes[k].pt.z = curr_plane_pts[0][2] = 
		(x_wc * (*matrix)[0][2] + y_wc * (*matrix)[1][2] + 
		 z_wc * (*matrix)[2][2] +        (*matrix)[3][2]) * w_inv;

	//
	// Find two more points on the plane to transform by perspective
	// projection.   This is done by adding a displacement to either 
	// x, y or z of the given point while letting another of x, y or z 
	// remain as specified then solving for the remaining element of 
	// the point.
	//

	nx_wc = ctx_planes[k].normal.x;
	ny_wc = ctx_planes[k].normal.y;
	nz_wc = ctx_planes[k].normal.z;

	// Store plane eqn in WC
	//
	curr_plane_eqn[0] = nx_wc;
	curr_plane_eqn[1] = ny_wc;
	curr_plane_eqn[2] = nz_wc;

	// -d value in plane equation
	//
	curr_plane_eqn[3] = nx_wc * x_wc + ny_wc * y_wc + nz_wc * z_wc;

	nx_wc_abs = XGLI_FABS(nx_wc);
	ny_wc_abs = XGLI_FABS(ny_wc);
	nz_wc_abs = XGLI_FABS(nz_wc);

	// Calculate displacement.  Use a variable fraction of the 
	// length of the position vector.
	//
	delta = 0.20 * (XGLI_FABS(x_wc) + XGLI_FABS(y_wc) + XGLI_FABS(z_wc));

	if ((nx_wc_abs >= ny_wc_abs) && (nx_wc_abs >= nz_wc_abs)) {

	    // Determine indices of points so that cross product points
	    // in the direction of the normal vector.
	    //
	    if (nx_wc > 0.0) {	// nx_wc is never zero, assume valid normal.
		i = 2;
		j = 1;
	    }
	    else {
		i = 1;
		j = 2;
	    }

	    curr_plane_pts[i][0] = 
		(curr_plane_eqn[3] - curr_plane_eqn[1] * (y_wc + delta)
		    - curr_plane_eqn[2] * z_wc) / curr_plane_eqn[0];
	    curr_plane_pts[i][1] = y_wc + delta;
	    curr_plane_pts[i][2] = z_wc;
    
	    curr_plane_pts[j][0] = 
		(curr_plane_eqn[3] - curr_plane_eqn[1] * y_wc
		    - curr_plane_eqn[2] * (z_wc + delta)) / curr_plane_eqn[0];
	    curr_plane_pts[j][1] = y_wc;
	    curr_plane_pts[j][2] = z_wc + delta;
	}
	else if((ny_wc_abs >= nx_wc_abs) && (ny_wc_abs >= nz_wc_abs)) {

	    // Determine indices of points so that cross product points
	    // in the direction of the normal vector.
	    //
	    if (ny_wc > 0.0) {	// ny_wc is never zero, assume valid normal.
		i = 1;
		j = 2;
	    }
	    else {
		i = 2;
		j = 1;
	    }

	    curr_plane_pts[i][1] = 
		(curr_plane_eqn[3] - curr_plane_eqn[0] * (x_wc + delta)
		    - curr_plane_eqn[2] * z_wc) / curr_plane_eqn[1];
	    curr_plane_pts[i][0] = x_wc + delta;
	    curr_plane_pts[i][2] = z_wc;
    
	    curr_plane_pts[j][1] = 
		(curr_plane_eqn[3] - curr_plane_eqn[0] * x_wc
		    - curr_plane_eqn[2] * (z_wc + delta)) / curr_plane_eqn[1];
	    curr_plane_pts[j][0] = x_wc;
	    curr_plane_pts[j][2] = z_wc + delta;
	}
	else {

	    // Determine indices of points so that cross product points
	    // in the direction of the normal vector.
	    //
	    if (nz_wc > 0.0) {	// nz_wc is never zero, assume valid normal.
		i = 2;
		j = 1;
	    }
	    else {
		i = 1;
		j = 2;
	    }

	    curr_plane_pts[i][2] = 
		(curr_plane_eqn[3] - curr_plane_eqn[0] * (x_wc + delta)
		    - curr_plane_eqn[1] * y_wc) / curr_plane_eqn[2];
	    curr_plane_pts[i][0] = x_wc + delta;
	    curr_plane_pts[i][1] = y_wc;
    
	    curr_plane_pts[j][2] = 
		(curr_plane_eqn[3] - curr_plane_eqn[0] * x_wc
		    - curr_plane_eqn[1] * (y_wc + delta)) / curr_plane_eqn[2];
	    curr_plane_pts[j][0] = x_wc;
	    curr_plane_pts[j][1] = y_wc + delta;
	}

	// Transform plane points from WC to target coordinate system
	//
	for(i = 1; i < 3; i++) {
	    x_wc = curr_plane_pts[i][0];
	    y_wc = curr_plane_pts[i][1];
	    z_wc = curr_plane_pts[i][2];
    
	    w_inv = 1.0 / (x_wc * (*matrix)[0][3] +  y_wc * (*matrix)[1][3] +
			   z_wc * (*matrix)[2][3] +         (*matrix)[3][3]);

	    curr_plane_pts[i][0] = 
		(x_wc * (*matrix)[0][0] + y_wc * (*matrix)[1][0] + 
		 z_wc * (*matrix)[2][0] +        (*matrix)[3][0]) * w_inv;

	    curr_plane_pts[i][1] = 
		(x_wc * (*matrix)[0][1] + y_wc * (*matrix)[1][1] + 
		 z_wc * (*matrix)[2][1] +        (*matrix)[3][1]) * w_inv;

	    curr_plane_pts[i][2] = 
		(x_wc * (*matrix)[0][2] + y_wc * (*matrix)[1][2] + 
		 z_wc * (*matrix)[2][2] +        (*matrix)[3][2]) * w_inv;
	}

	// Now cross these two target space vectors to get a new normal 
	// to the plane.
	//
	dx01 = curr_plane_pts[1][0] - curr_plane_pts[0][0];
	dy01 = curr_plane_pts[1][1] - curr_plane_pts[0][1];
	dz01 = curr_plane_pts[1][2] - curr_plane_pts[0][2];

	dx02 = curr_plane_pts[2][0] - curr_plane_pts[0][0];
	dy02 = curr_plane_pts[2][1] - curr_plane_pts[0][1];
	dz02 = curr_plane_pts[2][2] - curr_plane_pts[0][2];

	new_normx = (dz01 * dy02 - dy01 * dz02);
	new_normy = (dx01 * dz02 - dz01 * dx02);
	new_normz = (dy01 * dx02 - dx01 * dy02);

	// Ensure that normal has unit length and save.
	//
	length = sqrt ( new_normx * new_normx + 
			new_normy * new_normy + 
			new_normz * new_normz );
	planes[k].normal.x = new_normx / length;
	planes[k].normal.y = new_normy / length;
	planes[k].normal.z = new_normz / length;

	// Calculate dot product
	//
	planes[k].p_dot_n = planes[k].pt.x * planes[k].normal.x +
			    planes[k].pt.y * planes[k].normal.y +
			    planes[k].pt.z * planes[k].normal.z;
    }
}

Xgli_plane* XglViewCache3d::evalMclipPlanesMc()
{
    TRACE("XglViewCache3d::evalMclipPlanesMc");

    if (invalidFlagC & XGLI_VIEW_C_MCLIP_PLANES_MC) {
	Xgl_usgn32	ctx_mclip_plane_num;

	ctx_mclip_plane_num = ((XglContext3d*) ctx)->getModelClipPlaneNum();

	if (ctx_mclip_plane_num != mclipPlaneNumMc) {
	    if (changeMclipPlanes (mclipPlanesMc, mclipPlaneNumMc, 
				   ctx_mclip_plane_num) != 0) {
		// Oops!  Couldn't allocate enough planes.  Just return
		// without clearing invalidFlagC, and hope that next time
		// there will be enough memory.
		//
		return mclipPlanesMc;
	    }
	}

	// Transform model clip planes to MC.
	//
	{
	    XglTransform*  pt_trans = evalWcToMc();

	    if (pt_trans->getMemberRecord() & XGL_TRANS_GROUP_AFFINE) {
		evalMclipPlanesParallel (mclipPlanesMc, pt_trans, evalMcToWc());
	    }
	    else {
		evalMclipPlanesPerspective (mclipPlanesMc, pt_trans);
	    }
	}

	invalidFlagC &= ~XGLI_VIEW_C_MCLIP_PLANES_MC;
    }
    return mclipPlanesMc;
}

Xgli_plane* XglViewCache3d::evalMclipPlanesLc()
{
    TRACE("XglViewCache3d::evalMclipPlanesLc");

    if (invalidFlagC & XGLI_VIEW_C_MCLIP_PLANES_LC) {
	Xgl_usgn32	ctx_mclip_plane_num;

	ctx_mclip_plane_num = ((XglContext3d*) ctx)->getModelClipPlaneNum();

	if (ctx_mclip_plane_num != mclipPlaneNumLc) {
	    if (changeMclipPlanes (mclipPlanesLc, mclipPlaneNumLc, 
				   ctx_mclip_plane_num) != 0) {
		// Oops!  Couldn't allocate enough planes.  Just return
		// without clearing invalidFlagC, and hope that next time
		// there will be enough memory.
		//
		return mclipPlanesLc;
	    }
	}

	// Transform model clip planes to LC.  WC to LC never has perspective.
	//
	evalMclipPlanesParallel (mclipPlanesLc, evalWcToLc(), evalLcToWc());

	invalidFlagC &= ~XGLI_VIEW_C_MCLIP_PLANES_LC;
    }
    return mclipPlanesLc;
}

Xgli_plane* XglViewCache3d::evalMclipPlanesCc()
{
    TRACE("XglViewCache3d::evalMclipPlanesCc");

    if (invalidFlagC & XGLI_VIEW_C_MCLIP_PLANES_CC) {
	Xgl_usgn32	ctx_mclip_plane_num;

	ctx_mclip_plane_num = ((XglContext3d*) ctx)->getModelClipPlaneNum();

	if (ctx_mclip_plane_num != mclipPlaneNumCc) {
	    if (changeMclipPlanes (mclipPlanesCc, mclipPlaneNumCc, 
				   ctx_mclip_plane_num) != 0) {
		// Oops!  Couldn't allocate enough planes.  Just return
		// without clearing invalidFlagC, and hope that next time
		// there will be enough memory.
		//
		return mclipPlanesCc;
	    }
	}

	// Transform model clip planes to CC.
	//
	if (evalParallelProj()) {
	    evalMclipPlanesParallel (mclipPlanesCc, evalWcToCc(), evalCcToWc());
	}
	else {
	    evalMclipPlanesPerspective (mclipPlanesCc, evalWcToCc());
	}

	invalidFlagC &= ~XGLI_VIEW_C_MCLIP_PLANES_CC;
    }
    return mclipPlanesCc;
}

Xgli_plane* XglViewCache3d::evalMclipPlanesDc()
{
    TRACE("XglViewCache3d::evalMclipPlanesDc");

    if (invalidFlagC & XGLI_VIEW_C_MCLIP_PLANES_DC) {
	Xgl_usgn32	ctx_mclip_plane_num;

	ctx_mclip_plane_num = ((XglContext3d*) ctx)->getModelClipPlaneNum();

	if (ctx_mclip_plane_num != mclipPlaneNumDc) {
	    if (changeMclipPlanes (mclipPlanesDc, mclipPlaneNumDc, 
				   ctx_mclip_plane_num) != 0) {
		// Oops!  Couldn't allocate enough planes.  Just return
		// without clearing invalidFlagC, and hope that next time
		// there will be enough memory.
		//
		return mclipPlanesDc;
	    }
	}

	// Transform model clip planes to DC.
	//
	if (evalParallelProj()) {
	    evalMclipPlanesParallel (mclipPlanesDc, evalWcToDc(), evalDcToWc());
	}
	else {
	    evalMclipPlanesPerspective (mclipPlanesDc, evalWcToDc());
	}

	invalidFlagC &= ~XGLI_VIEW_C_MCLIP_PLANES_DC;
    }
    return mclipPlanesDc;
}

void XglViewCache3d::evalDcuePlanesCc(double plane[])
{
    TRACE("XglViewCache3d::evalDcuePlanesCc");

    if (invalidFlagC & XGLI_VIEW_C_DCUE_PLANES_CC) {
	const Xgl_matrix_d3d*	matrix;
	      double		vdc_planes[2];

	matrix = (const Xgl_matrix_d3d*) (evalVdcToCc()->getMatrixDouble());
	evalApiDcuePlanes(vdc_planes);
	dcuePlanesCc[0] = vdc_planes[0] * (*matrix)[2][2] + (*matrix)[3][2];
	dcuePlanesCc[1] = vdc_planes[1] * (*matrix)[2][2] + (*matrix)[3][2];

	invalidFlagC &= ~XGLI_VIEW_C_DCUE_PLANES_CC;
    }
    plane[0] = dcuePlanesCc[0];
    plane[1] = dcuePlanesCc[1];
}

void XglViewCache3d::evalDcuePlanesDc(double plane[])
{
    TRACE("XglViewCache3d::evalDcuePlanesDc");

    if (invalidFlagC & XGLI_VIEW_C_DCUE_PLANES_DC) {
	const Xgl_matrix_d3d*	matrix;
	      double		vdc_planes[2];

	matrix = (const Xgl_matrix_d3d*) (evalVdcToDc()->getMatrixDouble());
	evalApiDcuePlanes(vdc_planes);
	dcuePlanesDc[0] = vdc_planes[0] * (*matrix)[2][2] + (*matrix)[3][2];
	dcuePlanesDc[1] = vdc_planes[1] * (*matrix)[2][2] + (*matrix)[3][2];

	invalidFlagC &= ~XGLI_VIEW_C_DCUE_PLANES_DC;
    }
    plane[0] = dcuePlanesDc[0];
    plane[1] = dcuePlanesDc[1];
}

Xgl_boolean XglViewCache3d::evalViewCanonical()
{
    TRACE("XglViewCache3d::evalViewCanonical");

    if (invalidFlagC & XGLI_VIEW_C_VIEW_CANONICAL) {
	factorView();
    }
    return viewCanonical;
}


//
// Function to invalidate cached data
//
void XglViewCache3d::invalidateData(const Xgli_view_flag_3d& invalidation_flag)
{
    TRACE("XglViewCache3d::invalidateData");

    invalidFlagA |= invalidation_flag.a;
    invalidFlagB |= invalidation_flag.b;
    invalidFlagC |= invalidation_flag.c;
    changeFlagA |= invalidation_flag.a;
    changeFlagB |= invalidation_flag.b;
    changeFlagC |= invalidation_flag.c;
}


//
// Function to set view model data type
//
void XglViewCache3d::setViewModelDataType(const Xgl_data_type /* data_type */ )
{
    TRACE("XglViewCache3d::setViewModelDataType");

    // Do nothing because for writing/reading matrices, the
    // view cache code assumes that all derived transforms
    // have double data type.
}


//
// Functions to manipulate the current coordinate system.
//

Xgli_li1_3d_coord_sys XglViewCache3d::getCurCoordSys() const
{
    TRACE("XglViewCache3d::getCurCoordSys");

    return curCoordSys;
}

void XglViewCache3d::setCurCoordSys(Xgli_li1_3d_coord_sys coord_sys)
{
    TRACE("XglViewCache3d::setCurCoordSys");

    curCoordSys = coord_sys;

    ((XglContext3d*) ctx)->getUpdateTable()->setViewGroupChanged(TRUE);
}

void XglViewCache3d::pushCurCoordSys()
{
    TRACE("XglViewCache3d::pushCurCoordSys");

    if (coordSysStackTop < XGLI_COORD_SYS_STACK_MAX_SIZE) {
	coordSysStack[coordSysStackTop++] = curCoordSys;
    }
    else {
	// TODO: report error -- stack overflow
    }
}

Xgli_li1_3d_coord_sys XglViewCache3d::popCurCoordSys()
{
    TRACE("XglViewCache3d::popCurCoordSys");

    if (coordSysStackTop > 0 ) {
	curCoordSys = coordSysStack[--coordSysStackTop];
	((XglContext3d*) ctx)->getUpdateTable()->setViewGroupChanged(TRUE);
    }
    else {
	// TODO: report error -- stack underflow
    }
    return curCoordSys;
}


// setConcern takes a flag with the bits -- corresponding to the derived
// data items of concern to a pipeline -- set to 1.  For each coordinate
// system from which geometry can enter LI1, it adjusts the flag for that
// particular coordinate system.
//
void	XglViewCache3d::setConcern 
		(XglViewConcern3d* 		concern, 
		 const Xgli_view_flag_3d&	view_flag_3d) const
{
    TRACE("XglViewCache3d::setConcern");

    setConcernFlag (concern->concernFlag[XGLI_LI1_3D_COORD_SYS_MC], 
		    view_flag_3d, config[XGLI_LI1_3D_COORD_SYS_MC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_3D_COORD_SYS_LC], 
		    view_flag_3d, config[XGLI_LI1_3D_COORD_SYS_LC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_3D_COORD_SYS_VDC], 
		    view_flag_3d, config[XGLI_LI1_3D_COORD_SYS_VDC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_3D_COORD_SYS_CC], 
		    view_flag_3d, config[XGLI_LI1_3D_COORD_SYS_CC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_3D_COORD_SYS_DC], 
		    view_flag_3d, config[XGLI_LI1_3D_COORD_SYS_DC].flagTable);
}


//
// Internal functions
//

// convertFlagToIndex converts a flag mask to an index into a flag table.
// Since a flag mask consists of more than one word, the index requires
// adjustment depending on which word contains the bit that is set.
// Let n be the word that contains the flag bit.  Then the index is
// given by the position of the flag bit in a word offset by n times
// the number of bits in a a word.
//
Xgl_usgn32 XglViewCache3d::convertFlagToIndex (const Xgli_view_flag_3d& flag)
{
//  TRACE("XglViewCache3d::convertFlagToIndex");

    Xgl_usgn32 index;

    if (flag.a) {
	index = leastSigOnBitPosition (flag.a)
			+ XGLI_VIEW_IDX_3D_A * XGLI_VIEW_FLAG_MAX_MASK_BITS;
    }
    else if (flag.b) {
	index = leastSigOnBitPosition (flag.b) 
			+ XGLI_VIEW_IDX_3D_B * XGLI_VIEW_FLAG_MAX_MASK_BITS;
    }
    else if (flag.c) {
	index = leastSigOnBitPosition (flag.c) 
			+ XGLI_VIEW_IDX_3D_C * XGLI_VIEW_FLAG_MAX_MASK_BITS;
    }
    else {
	// TODO: report error
	index = 0;
    }

    return index;
}

// setFlagTable sets one entry of a flag table in a configuration.
// domain is a flag mask unadjusted for coordinate system.
// range is a flag mask adjusted for coordinate system.
//
void XglViewCache3d::setFlagTable (      Xgli_view_flag_3d	flag_table[], 
				   const Xgli_view_flag_3d&	domain,
				   const Xgli_view_flag_3d&	range)
{
//  TRACE("XglViewCache3d::setFlagTable");

    flag_table [XglViewCache3d::convertFlagToIndex (domain)] = range;
}

// setConcernFlag takes a flag with the bits -- corresponding to the derived
// data items of concern to a pipeline -- set to 1.  Using a flag table of
// a configuration for a particular coordinate system, this function 
// adjusts the flag of concerns for the coordinate system.
//
void XglViewCache3d::setConcernFlag 
		(Xgli_view_flag_3d&		concern_flag,
		 const Xgli_view_flag_3d&	view_flag_3d,
		 const Xgli_view_flag_3d	flag_table[]) const
{
    TRACE("XglViewCache3d::setConcernFlag");

	  Xgl_sgn32		j;
	  Xgl_usgn32		mc_flag;
    const Xgli_view_flag_3d*	flag_ptr;

    concern_flag = XGLI_VIEW_3D_NULL;
    flag_ptr = flag_table;

    if (view_flag_3d.a) {
	j = XGLI_VIEW_FLAG_MAX_MASK_BITS;
	mc_flag = view_flag_3d.a;
	while (j--) {
	    if (mc_flag & 0x1) {
		concern_flag.a |= flag_ptr->a;
		concern_flag.b |= flag_ptr->b;
		concern_flag.c |= flag_ptr->c;
	    }
	    mc_flag >>= 1;
	    flag_ptr++;
	}
    }

    if (view_flag_3d.b) {
	j = XGLI_VIEW_FLAG_MAX_MASK_BITS;
	mc_flag = view_flag_3d.b;
	while (j--) {
	    if (mc_flag & 0x1) {
		concern_flag.a |= flag_ptr->a;
		concern_flag.b |= flag_ptr->b;
		concern_flag.c |= flag_ptr->c;
	    }
	    mc_flag >>= 1;
	    flag_ptr++;
	}
    }

    if (view_flag_3d.c) {
	j = XGLI_VIEW_FLAG_MAX_MASK_BITS;
	mc_flag = view_flag_3d.c;
	while (j--) {
	    if (mc_flag & 0x1) {
		concern_flag.a |= flag_ptr->a;
		concern_flag.b |= flag_ptr->b;
		concern_flag.c |= flag_ptr->c;
	    }
	    mc_flag >>= 1;
	    flag_ptr++;
	}
    }
}

// setCoordSysChangeFlag sets two entries matrix of coordinate system 
// change flags given a pair of coordinate systems.  Each entry describes
// the derived data items that map to different derived data items.  These
// are the ones that may need to be reloaded when a change in coordinate
// systems occurs.
// 
void XglViewCache3d::setCoordSysChangeFlag
		(const Xgli_li1_3d_coord_sys	coord_sys_0,
		 const Xgli_view_flag_3d	flag_table_0[],
		 const Xgli_li1_3d_coord_sys	coord_sys_1,
		 const Xgli_view_flag_3d	flag_table_1[])
{
    TRACE("XglViewCache3d::setCoordSysChangeFlag");

    const Xgli_view_flag_3d*	flag_ptr_0;
    const Xgli_view_flag_3d*	flag_ptr_1;
	  Xgl_sgn32		j;

    coordSysChangeFlag[coord_sys_0][coord_sys_1] =
    coordSysChangeFlag[coord_sys_1][coord_sys_0] = XGLI_VIEW_3D_NULL;

    flag_ptr_0 = flag_table_0;
    flag_ptr_1 = flag_table_1;

    j = XGLI_VIEW_FLAG_TABLE_3D_SIZE;
    while (j--) {
	if ((flag_ptr_0->a != flag_ptr_1->a) ||
	    (flag_ptr_0->b != flag_ptr_1->b) ||
	    (flag_ptr_0->c != flag_ptr_1->c)) {
	    coordSysChangeFlag[coord_sys_0][coord_sys_1].a 
		|= flag_ptr_1->a;
	    coordSysChangeFlag[coord_sys_0][coord_sys_1].b 
		|= flag_ptr_1->b;
	    coordSysChangeFlag[coord_sys_0][coord_sys_1].c 
		|= flag_ptr_1->c;
	    coordSysChangeFlag[coord_sys_1][coord_sys_0].a 
		|= flag_ptr_0->a;
	    coordSysChangeFlag[coord_sys_1][coord_sys_0].b 
		|= flag_ptr_0->b;
	    coordSysChangeFlag[coord_sys_1][coord_sys_0].c 
		|= flag_ptr_0->c;
	}
	flag_ptr_0++;
	flag_ptr_1++;
    }
}


//
// View factorization for determining Lighting Coordinates
//

static const double XGLI_EPSILON_FACTOR = 1.0e-5;

static inline void
XGLI_CROSS_PRODUCT (Xgl_pt_d3d& v1, Xgl_pt_d3d& v2, Xgl_pt_d3d& result)
{
    result.x = v1.y * v2.z - v1.z * v2.y;
    result.y = v1.z * v2.x - v1.x * v2.z;
    result.z = v1.x * v2.y - v1.y * v2.x;
}

// Use macro because C++ compiler cannot inline when called more
// than once in an expression.
//
//static inline double
//XGLI_SCALAR_PRODUCT (Xgl_pt_d3d& v1, Xgl_pt_d3d& v2)
//{
//    return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
//}
#define XGLI_SCALAR_PRODUCT(V1,V2) \
    ((V1).x * (V2).x + (V1).y * (V2).y + (V1).z * (V2).z)

static void XgliEvalViewMatrix(
    Xgl_pt_d3d*            vrp,           /* view reference point */
    Xgl_pt_d3d*            vpn,           /* view plane normal    */
    Xgl_pt_d3d*            vup,           /* view up vector       */
    Xgl_matrix_d3d 	   elems 	  /* output matrix        */ )
{

    /*  Translate to VRP then change the basis.
     *  The old basis is: e1 = < 1, 0, 0>,  e2 = < 0, 1, 0>, e3 = < 0, 0, 1>.
     * The new basis is: ("x" means cross product)
                e3' = VPN / |VPN|
                e1' = VUP x VPN / |VUP x VPN|
                e2' = e3' x e1'
     * Therefore the transform from old to new is x' = xTA, where:

         A = | e1' e2' e3' 0 |          | 1       0       0     0   |
             | 0   0   0   1 |      T = | 0       1       0     0   |
                    		  	| 0       0       1     0   |
                     			| -vrp.x -vrp.y -vrp.z  1   |
     */

    Xgl_pt_d3d   e1;
    Xgl_pt_d3d   e2;
    Xgl_pt_d3d   e3;
 
 
    /* e3 = VPN / |VPN| */
    double inv_mag = 1.0 / ((double) sqrt (vpn->x*vpn->x + vpn->y*vpn->y + 
					   vpn->z*vpn->z));
    e3.x = elems[0][2] = inv_mag * vpn->x;
    e3.y = elems[1][2] = inv_mag * vpn->y;
    e3.z = elems[2][2] = inv_mag * vpn->z;
 
    /* e1' = VUP x VPN / |VUP x VPN|, but do the division later. */
    XGLI_CROSS_PRODUCT (*vup, *vpn, e1);
 
    /* Normalize e1 */
    inv_mag = 1.0 / ((double) sqrt (e1.x*e1.x + e1.y*e1.y + e1.z*e1.z));
    e1.x *= inv_mag;
    e1.y *= inv_mag;
    e1.z *= inv_mag;
    elems[0][0] = e1.x;
    elems[1][0] = e1.y;
    elems[2][0] = e1.z;
 
    /* e2 = e3 x e1 */
    XGLI_CROSS_PRODUCT (e3, e1, e2);
    elems[0][1] = e2.x;
    elems[1][1] = e2.y;
    elems[2][1] = e2.z;
 
    /* Add the translation */
    elems[3][0] = -(e1.x * vrp->x + e1.y * vrp->y + e1.z * vrp->z);
    elems[3][1] = -(e2.x * vrp->x + e2.y * vrp->y + e2.z * vrp->z);
    elems[3][2] = -(e3.x * vrp->x + e3.y * vrp->y + e3.z * vrp->z);
 
}

/****
 *
 * This function computes EQG factorization from a general 4x4 matrix.  
 * Please refer to Salim S. Abi-Ezzi and Michjael J. Wozny, "Factoring 
 * a Homogeneous Transformation for a more Efficient Graphics Pipeline", 
 * Computer Graphics Forum, North-Holland, Vol. 9, 1990, p.249-252.
 *
 * This function evaluates wcToLc, lcToIc, icToVdc, lcToVdc, vdcToLc,
 * parallelProj, and viewCanonical.
 *
 ***/
Xgl_boolean XglViewCache3d::factorView()
{
   TRACE("XglViewCache3d::factorView");

   Xgl_sgn32		i, j;
   double		c1, c2;
   Xgl_pt_d3d		vpn;
   Xgl_matrix_d3d 	V;
   Xgl_matrix_d3d	Vinv;
   XglTransform*	temp_trans;
   extern XglTransform*	Xgli_trans_temp_d3d;
   Xgli_trans_flags	flag_save;

   if (evalApiWcToVdc()->getDimension() == XGL_TRANS_2D) {
      // TODO: report error -- transform has wrong dimension
      return FALSE;
   }

   temp_trans = Xgli_trans_temp_d3d;
   temp_trans->copy(evalApiWcToVdc());
   invalidFlagA &= ~(XGLI_VIEW_A_WC_TO_VDC | XGLI_VIEW_A_API_WC_TO_VDC);
   temp_trans->read(V);

   // Find the average of the upper 3x3 part for zero comparisons
   double ave = 0.0;
   for (i = 0; i < 3; i++)
       for (j = 0; j < 3; j++)
	  ave += XGLI_FABS (V[i][j]);
   ave = 0.11 * ave;            // ave / 9
   double eps = ave * XGLI_EPSILON_FACTOR;
   
   // determine the type of the view
   if (XGLI_EQUAL_ZERO (V[0][3], eps) && 
       XGLI_EQUAL_ZERO (V[1][3], eps) && 
       XGLI_EQUAL_ZERO (V[2][3], eps)) {
	parallelProj = TRUE;
   }
   else {
	parallelProj = FALSE;
   }
   invalidFlagC &= ~XGLI_VIEW_C_PARALLEL_PROJ;

   if (parallelProj) {
      
      if (XGLI_EQUAL_ZERO (V[3][3], eps)) { 
	 // V is singular
	 TRACE("XglViewCache3d::factorView: View is singular");
         goto noncanonical;
      }
      else if (! XGLI_EQUAL_ZERO (V[3][3] - 1.0, eps)) {
	 // Divide every element of V by V[3][3]
	 double inv33 = 1.0 / V[3][3];
	 for (i = 0; i < 4; i++)
	     for(j = 0; j < 3; j++)
	         V[i][j] = V[i][j] * inv33;
	 V[3][3] = 1.0;
      }

      Xgl_usgn32 mgrp = temp_trans->getMemberRecord();
      temp_trans->writeSpecific(V, mgrp);

      // Invert the matrix V
      if (temp_trans->invert (temp_trans) == NULL) {
	 // V is singular
	 TRACE("XglViewCache3d::factorView: View is singular");
         goto noncanonical;
      }
      temp_trans->read(Vinv);

      // These points are view volume corners in WC
      Xgl_pt_d3d A, B, C, O;
      Xgl_pt_d3d OA, OB;
      
      O.x = Vinv[3][0]; O.y = Vinv[3][1]; O.z = Vinv[3][2];
      OA.x = Vinv[0][0]; OA.y = Vinv[0][1]; OA.z = Vinv[0][2];
      OB.x = Vinv[1][0]; OB.y = Vinv[1][1]; OB.z = Vinv[1][2];
      
      A.x = OA.x + O.x;
      A.y = OA.y + O.y;
      A.z = OA.z + O.z;
      
      B.x = OB.x + O.x;
      B.y = OB.y + O.y;
      B.z = OB.z + O.z;
      
      C.x = Vinv[2][0] + O.x;
      C.y = Vinv[2][1] + O.y;
      C.z = Vinv[2][2] + O.z;
      
      // Compute approx lengths of OA and OB for
      // zero scalar product test
      c1 = 1.0 / (XGLI_FABS (OA.x) + XGLI_FABS (OA.y) + XGLI_FABS (OA.z));
      c2 = 1.0 / (XGLI_FABS (OB.x) + XGLI_FABS (OB.y) + XGLI_FABS (OB.z));
      
      // Check if OA is orthogonal to OB
      if (! XGLI_EQUAL_ZERO (c1 * c2 * XGLI_SCALAR_PRODUCT (OA, OB),
			     XGLI_EPSILON_FACTOR )) {
	 // not a canonical view
	 TRACE("XglViewCache3d::factorView: View is not canonical");
         goto noncanonical;
      }
      
      // This is view plane normal
      XGLI_CROSS_PRODUCT (OA, OB, vpn);
      
      Xgl_matrix_d3d e;

      e[0][0] = 1.0;  e[0][1] = 0.0;  e[0][2] = 0.0;  e[0][3] = 0.0;
      e[1][0] = 0.0;  e[1][1] = 1.0;  e[1][2] = 0.0;  e[1][3] = 0.0;
      e[2][0] = 0.0;  e[2][1] = 0.0;  e[2][2] = 1.0;  e[2][3] = 0.0;
      e[3][0] = 0.0;  e[3][1] = 0.0;  e[3][2] = 0.0;  e[3][3] = 1.0;

      // We need to translate to lower left corner, so 
      // O is view ref point; OB is view up vector
      XgliEvalViewMatrix(&O, &vpn, &OB, e);
      wcToLc->disableReadOnly(flag_save);
      wcToLc->writeSpecific(e, XGL_TRANS_MEMBER_LENGTH_PRESERV);
      wcToLc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_WC_TO_LC;

      // Transform the point C to LC
      Xgl_pt_d3d C_lc;

      C_lc.x = e[0][0] * C.x;             
      C_lc.x += e[1][0] * C.y;
      C_lc.x += e[2][0] * C.z;
      C_lc.x += e[3][0];
 
      C_lc.y = e[0][1] * C.x;
      C_lc.y += e[1][1] * C.y;
      C_lc.y += e[2][1] * C.z;
      C_lc.y += e[3][1];
 
      C_lc.z = e[0][2] * C.x;
      C_lc.z += e[1][2] * C.y;
      C_lc.z += e[2][2] * C.z;
      C_lc.z += e[3][2];
      
      // Find the shear
      // 1   0   0   0
      // 0   1   0   0
      // hx  hy  1   0
      // 0   0   0   1

      Xgl_matrix_d3d q;

      q[0][0] = 1.0;  q[0][1] = 0.0;  q[0][2] = 0.0;  q[0][3] = 0.0;
      q[1][0] = 0.0;  q[1][1] = 1.0;  q[1][2] = 0.0;  q[1][3] = 0.0;
      q[2][0] = 0.0;  q[2][1] = 0.0;  q[2][2] = 1.0;  q[2][3] = 0.0;
      q[3][0] = 0.0;  q[3][1] = 0.0;  q[3][2] = 0.0;  q[3][3] = 1.0;

      double hx = q[2][0] = - C_lc.x / C_lc.z;
      double hy = q[2][1] = - C_lc.y / C_lc.z;
      lcToIc->disableReadOnly(flag_save);
      lcToIc->writeSpecific(q, XGL_TRANS_MEMBER_SHEAR_SCALE);
      lcToIc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_LC_TO_IC;
      
      // Calculate G icToVdc

      // Sx   0   0   0
      // 0    Sy  0   0
      // 0    0   Sz  0
      // 0    0   0   1

      Xgl_matrix_d3d g;

      g[0][0] = 1.0;  g[0][1] = 0.0;  g[0][2] = 0.0;  g[0][3] = 0.0;
      g[1][0] = 0.0;  g[1][1] = 1.0;  g[1][2] = 0.0;  g[1][3] = 0.0;
      g[2][0] = 0.0;  g[2][1] = 0.0;  g[2][2] = 1.0;  g[2][3] = 0.0;
      g[3][0] = 0.0;  g[3][1] = 0.0;  g[3][2] = 0.0;  g[3][3] = 1.0;

      // Finally, find the scale factors by looking at X and Y
      // coordinates of A and B, respectively (in LC)
      double Sx = g[0][0] = 1.0 / (e[0][0] * A.x + e[1][0] * A.y + 
				   e[2][0] * A.z + e[3][0]);
      double Sy = g[1][1] = 1.0 / (e[0][1] * B.x + e[1][1] * B.y + 
				   e[2][1] * B.z + e[3][1]);
      double Sz = g[2][2] = 1.0 / C_lc.z;
      icToVdc->disableReadOnly(flag_save);
      icToVdc->writeSpecific(g, XGL_TRANS_MEMBER_SCALE);
      icToVdc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_IC_TO_VDC;

      // Calculate QG lcToVdc
      // [ Sx       0      0    0]
      // [ 0        Sy     0    0]
      // [ Sx*hx  Sy*hy    Sz   0]
      // [ 0        0      0    1]

      Xgl_matrix_d3d qg;

      qg[0][0] = 1.0;  qg[0][1] = 0.0;  qg[0][2] = 0.0;  qg[0][3] = 0.0;
      qg[1][0] = 0.0;  qg[1][1] = 1.0;  qg[1][2] = 0.0;  qg[1][3] = 0.0;
      qg[2][0] = 0.0;  qg[2][1] = 0.0;  qg[2][2] = 1.0;  qg[2][3] = 0.0;
      qg[3][0] = 0.0;  qg[3][1] = 0.0;  qg[3][2] = 0.0;  qg[3][3] = 1.0;

      qg[0][0] = Sx;
      qg[1][1] = Sy;
      qg[2][2] = Sz;
      qg[2][0] = Sx * hx;
      qg[2][1] = Sy * hy;
      lcToVdc->disableReadOnly(flag_save);
      lcToVdc->writeSpecific(qg, XGL_TRANS_MEMBER_SHEAR_SCALE);
      lcToVdc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_LC_TO_VDC;

      // Calculate (QG)^-1 vdcToLc
      // [ Sx^-1        0             0      0]
      // [ 0          Sy^-1           0      0]
      // [ -hx*Sz^-1  -hy*Sz^-1      Sz^-1   0]
      // [ 0            0             0      1]

      Xgl_matrix_d3d qg_inv;

      qg_inv[0][0] = 1.0;  qg_inv[0][1] = 0.0;
      qg_inv[0][2] = 0.0;  qg_inv[0][3] = 0.0;
      qg_inv[1][0] = 0.0;  qg_inv[1][1] = 1.0;
      qg_inv[1][2] = 0.0;  qg_inv[1][3] = 0.0;
      qg_inv[2][0] = 0.0;  qg_inv[2][1] = 0.0;
      qg_inv[2][2] = 1.0;  qg_inv[2][3] = 0.0;
      qg_inv[3][0] = 0.0;  qg_inv[3][1] = 0.0;
      qg_inv[3][2] = 0.0;  qg_inv[3][3] = 1.0;

      double invx = 1.0/Sx;
      double invy = 1.0/Sy;
      double invz = 1.0/Sz;
      qg_inv[0][0] = invx;
      qg_inv[1][1] = invy;
      qg_inv[2][2] = invz;
      qg_inv[2][0] = -invz * hx;
      qg_inv[2][1] = -invz * hy;
      vdcToLc->disableReadOnly(flag_save);
      vdcToLc->writeSpecific(qg_inv, XGL_TRANS_MEMBER_SHEAR_SCALE);
      vdcToLc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_VDC_TO_LC;
   }
   else { 				// Perspective view

      // Invert the matrix V
      if (temp_trans->invert (temp_trans) == NULL) {
         // V is singular
         TRACE("XglViewCache3d::factorView: View is singular");
         goto noncanonical;
      }

      temp_trans->read(Vinv);
      
      // Check if the view is canonical
      if (XGLI_EQUAL_ZERO (Vinv[2][3], XGLI_EPSILON_FACTOR) || 
	  XGLI_EQUAL_ZERO (Vinv[3][3], XGLI_EPSILON_FACTOR) ||
	  ! XGLI_EQUAL_ZERO (Vinv[0][3], XGLI_EPSILON_FACTOR) ||
	  ! XGLI_EQUAL_ZERO (Vinv[1][3], XGLI_EPSILON_FACTOR) ||
	  XGLI_EQUAL_ZERO (Vinv[0][3] + Vinv[1][3] + Vinv[2][3] + Vinv[3][3], 
			   XGLI_EPSILON_FACTOR))
      {
	 // not a canonical view
	 TRACE("XglViewCache3d::factorView: View is not canonical");
         goto noncanonical;
      }
      
      // A and B are directions parallel to the sides of the view volume
      Xgl_pt_d3d A, B;
      A.x = Vinv[0][0]; A.y = Vinv[0][1]; A.z = Vinv[0][2];
      B.x = Vinv[1][0]; B.y = Vinv[1][1]; B.z = Vinv[1][2];
      
      // Compute approx lengths of A and B 
      // for zero scalar product test
      c1 = 1.0 / (XGLI_FABS (A.x) + XGLI_FABS (A.y) + XGLI_FABS (A.z));
      c2 = 1.0 / (XGLI_FABS (B.x) + XGLI_FABS (B.y) + XGLI_FABS (B.z));
      
      if (! XGLI_EQUAL_ZERO (c1 * c2 * XGLI_SCALAR_PRODUCT (A, B), 
			     XGLI_EPSILON_FACTOR )) {
	 // not a canonical view
	 TRACE("XglViewCache3d::factorView: View is not canonical");
         goto noncanonical;
      }
      
      // All these are 4D non-ideal corners of the view volume
      Xgl_pt_d3h OO, P, D, Oa, Ob;
      
      P.x = Vinv[2][0]; 
      P.y = Vinv[2][1]; 
      P.z = Vinv[2][2];
      P.w = Vinv[2][3];
      
      OO.x = Vinv[3][0]; 
      OO.y = Vinv[3][1]; 
      OO.z = Vinv[3][2];
      OO.w = Vinv[3][3];
      
      D.x = A.x + B.x + P.x + OO.x;
      D.y = A.y + B.y + P.y + OO.y;
      D.z = A.z + B.z + P.z + OO.z;
      // A.w = B.w = 0, because A and B are directions
      D.w = P.w + OO.w;
      // Oa and Ob are the upper ends of the view window
      // on the back plane in X and Y respectively
      Oa.x = A.x + OO.x; Oa.y = A.y + OO.y; Oa.z = A.z + OO.z;
      Ob.x = B.x + OO.x; Ob.y = B.y + OO.y; Ob.z = B.z + OO.z;
      Oa.w = Ob.w = OO.w;
      
      // Convert all the points to 3D by dividing by w
      c1 = 1.0 / P.w;
      P.x = c1 * P.x; P.y = c1 * P.y; P.z = c1 * P.z;
      
      c1 = 1.0 / OO.w;
      OO.x = c1 * OO.x; OO.y = c1 * OO.y; OO.z = c1 * OO.z;
      Oa.x = c1 * Oa.x; Oa.y = c1 * Oa.y; Oa.z = c1 * Oa.z;
      Ob.x = c1 * Ob.x; Ob.y = c1 * Ob.y; Ob.z = c1 * Ob.z;
      
      c1 = 1.0 / D.w;
      D.x = c1 * D.x; D.y = c1 * D.y; D.z = c1 * D.z;
      
      Xgl_pt_d3d OP;
      OP.x = P.x - OO.x; OP.y = P.y - OO.y; OP.z = P.z - OO.z;
      c1 = XGLI_SCALAR_PRODUCT (OP, A) / XGLI_SCALAR_PRODUCT (A, A);
      c2 = XGLI_SCALAR_PRODUCT (OP, B) / XGLI_SCALAR_PRODUCT (B, B);
      
      Xgl_pt_d3d vrp;
      // The intersection of the far plane with the perpendicular
      // from P is the view reference point
      vrp.x = OO.x + c1 * A.x + c2 * B.x;
      vrp.y = OO.y + c1 * A.y + c2 * B.y;
      vrp.z = OO.z + c1 * A.z + c2 * B.z;
      
      // This is the view plane normal
      XGLI_CROSS_PRODUCT (A, B, vpn);
      
      // The view up vector is B
      Xgl_matrix_d3d e;

      e[0][0] = 1.0;  e[0][1] = 0.0;  e[0][2] = 0.0;  e[0][3] = 0.0;
      e[1][0] = 0.0;  e[1][1] = 1.0;  e[1][2] = 0.0;  e[1][3] = 0.0;
      e[2][0] = 0.0;  e[2][1] = 0.0;  e[2][2] = 1.0;  e[2][3] = 0.0;
      e[3][0] = 0.0;  e[3][1] = 0.0;  e[3][2] = 0.0;  e[3][3] = 1.0;

      XgliEvalViewMatrix(&vrp, &vpn, &B, e);
      
      // The front and back plane positions are determined by Z
      // coordinates of P and D
      double dist_back;
      dist_back = e[0][2] * P.x + e[1][2] * P.y + e[2][2] * P.z + e[3][2];
      
      double dist_front = dist_back - 
	  (e[0][2] * D.x + e[1][2] * D.y + e[2][2] * D.z + e[3][2]);
      
      if (XGLI_EQUAL_ZERO (dist_back, XGLI_EPSILON_FACTOR) ||
	  XGLI_EQUAL_ZERO ((dist_front - dist_back), (dist_back * XGLI_EPSILON_FACTOR))) {
	 // not a canonical view: Z scale is 0
	 TRACE("XglViewCache3d::factorView: Degenerate view planes");
         goto noncanonical;
      }
      
      // Store E, wc to lc
      wcToLc->disableReadOnly(flag_save);
      wcToLc->writeSpecific(e, XGL_TRANS_MEMBER_LENGTH_PRESERV);
      wcToLc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_WC_TO_LC;

      // Calculate Q
      // 1   0   0   0
      // 0   1   0   0
      // 0   0   1   Q
      // 0   0   0   1

      Xgl_matrix_d3d q;

      q[0][0] = 1.0;  q[0][1] = 0.0;  q[0][2] = 0.0;  q[0][3] = 0.0;
      q[1][0] = 0.0;  q[1][1] = 1.0;  q[1][2] = 0.0;  q[1][3] = 0.0;
      q[2][0] = 0.0;  q[2][1] = 0.0;  q[2][2] = 1.0;  q[2][3] = 0.0;
      q[3][0] = 0.0;  q[3][1] = 0.0;  q[3][2] = 0.0;  q[3][3] = 1.0;

      double Q = q[2][3] = - 1.0 / dist_back;
      lcToIc->disableReadOnly(flag_save);
      lcToIc->writeSpecific(q, XGL_TRANS_MEMBER_LIM_PERSPECTIVE);
      lcToIc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_LC_TO_IC;

      // Find the extent of the view window on the back plane
      // (needed for NURBS)
      double xmin =
	  e[0][0] * OO.x + e[1][0] * OO.y + e[2][0] * OO.z + e[3][0];
      double xmax =
	  e[0][0] * Oa.x + e[1][0] * Oa.y + e[2][0] * Oa.z + e[3][0];
      double ymin =
	  e[0][1] * OO.x + e[1][1] * OO.y + e[2][1] * OO.z + e[3][1];
      double ymax =
	  e[0][1] * Ob.x + e[1][1] * Ob.y + e[2][1] * Ob.z + e[3][1];

      
      // Finally, find the scale and translate factors of G
      double Sx = 1.0 / (xmax - xmin);
      double Sy = 1.0 / (ymax - ymin);
      double Sz = dist_front / ((dist_back - dist_front) * dist_back);
      double Tx = - xmin * Sx;
      double Ty = - ymin * Sy;
      
      // Calculate G icToVdc

      // Sx   0   0   0
      // 0    Sy  0   0
      // 0    0   Sz  0
      // Tx   Ty  0   1

      Xgl_matrix_d3d g;

      g[0][0] = 1.0;  g[0][1] = 0.0;  g[0][2] = 0.0;  g[0][3] = 0.0;
      g[1][0] = 0.0;  g[1][1] = 1.0;  g[1][2] = 0.0;  g[1][3] = 0.0;
      g[2][0] = 0.0;  g[2][1] = 0.0;  g[2][2] = 1.0;  g[2][3] = 0.0;
      g[3][0] = 0.0;  g[3][1] = 0.0;  g[3][2] = 0.0;  g[3][3] = 1.0;

      g[0][0] = Sx;
      g[1][1] = Sy;
      g[2][2] = Sz;
      g[3][0] = Tx;
      g[3][1] = Ty;
      icToVdc->disableReadOnly(flag_save);
      icToVdc->writeSpecific(g, XGL_TRANS_MEMBER_WINDOW);
      icToVdc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_IC_TO_VDC;

      // Calculate for QG lcToVdc

      //    Sx      0      0       0
      //    0       Sy     0       0
      //    Tx*Q    Ty*Q   Sz      Q 
      //    Tx      Ty     0       1

      Xgl_matrix_d3d qg;

      qg[0][0] = 1.0;  qg[0][1] = 0.0;  qg[0][2] = 0.0;  qg[0][3] = 0.0;
      qg[1][0] = 0.0;  qg[1][1] = 1.0;  qg[1][2] = 0.0;  qg[1][3] = 0.0;
      qg[2][0] = 0.0;  qg[2][1] = 0.0;  qg[2][2] = 1.0;  qg[2][3] = 0.0;
      qg[3][0] = 0.0;  qg[3][1] = 0.0;  qg[3][2] = 0.0;  qg[3][3] = 1.0;

      qg[0][0] = Sx;  
      qg[2][0] = Tx * Q;
      qg[3][0] = Tx;

      qg[1][1] = Sy; 
      qg[2][1] = Ty * Q;
      qg[3][1] = Ty;

      qg[2][2] = Sz; 
      qg[2][3] = Q;

      lcToVdc->disableReadOnly(flag_save);
      lcToVdc->writeSpecific(qg, XGL_TRANS_MEMBER_LIM_PERSPECTIVE);
      lcToVdc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_LC_TO_VDC;

      // Calculate for (QG)^-1 vdcToLc

      //    Sx^-1   0      0       0
      //    0     Sy^-1    0       0
      //    0       0    Sz^-1  -Q * Sz^-1
      //  -Tx/Sx  -Ty/Sy   0       1

      Xgl_matrix_d3d qg_inv;

      qg_inv[0][0] = 1.0;  qg_inv[0][1] = 0.0;
      qg_inv[0][2] = 0.0;  qg_inv[0][3] = 0.0;
      qg_inv[1][0] = 0.0;  qg_inv[1][1] = 1.0;
      qg_inv[1][2] = 0.0;  qg_inv[1][3] = 0.0;
      qg_inv[2][0] = 0.0;  qg_inv[2][1] = 0.0;
      qg_inv[2][2] = 1.0;  qg_inv[2][3] = 0.0;
      qg_inv[3][0] = 0.0;  qg_inv[3][1] = 0.0;
      qg_inv[3][2] = 0.0;  qg_inv[3][3] = 1.0;

      double invx = 1.0 / Sx;
      double invy = 1.0 / Sy;
      double invz = 1.0 / Sz;
      
      qg_inv[0][0] = invx;
      qg_inv[1][1] = invy;
      qg_inv[2][2] = invz;
      qg_inv[2][3] = -Q * invz;
      qg_inv[3][0] = -Tx * invx;
      qg_inv[3][1] = -Ty * invy;
      vdcToLc->disableReadOnly(flag_save);
      vdcToLc->writeSpecific(qg_inv, XGL_TRANS_MEMBER_LIM_PERSPECTIVE);
      vdcToLc->restoreReadOnly(flag_save);
      invalidFlagB &= ~XGLI_VIEW_B_VDC_TO_LC;
   }

   viewCanonical = TRUE;
   invalidFlagC &= ~XGLI_VIEW_C_VIEW_CANONICAL;

   return TRUE;

noncanonical:

   // Set E to identity
   wcToLc->disableReadOnly(flag_save);
   wcToLc->identity();
   wcToLc->restoreReadOnly(flag_save);

   // Set QG to V
   lcToVdc->disableReadOnly(flag_save);
   lcToVdc->copy(evalApiWcToVdc());
   lcToVdc->restoreReadOnly(flag_save);

   // Set Q to V
   lcToIc->disableReadOnly(flag_save);
   lcToIc->copy(lcToVdc);
   lcToIc->restoreReadOnly(flag_save);

   // Set G to identity
   icToVdc->disableReadOnly(flag_save);
   icToVdc->identity();
   icToVdc->restoreReadOnly(flag_save);

   // Set (QG)^-1 to V-^1
   vdcToLc->disableReadOnly(flag_save);
   vdcToLc->invert(lcToVdc);
   vdcToLc->restoreReadOnly(flag_save);

   viewCanonical = FALSE;

   invalidFlagA &= ~(XGLI_VIEW_A_WC_TO_VDC | XGLI_VIEW_A_API_WC_TO_VDC);
   invalidFlagB &= ~(XGLI_VIEW_B_WC_TO_LC |
		     XGLI_VIEW_B_LC_TO_VDC |
		     XGLI_VIEW_B_LC_TO_IC |
		     XGLI_VIEW_B_IC_TO_VDC |
		     XGLI_VIEW_B_VDC_TO_LC);
   invalidFlagC &= ~XGLI_VIEW_C_VIEW_CANONICAL;

   return FALSE;
   
}

