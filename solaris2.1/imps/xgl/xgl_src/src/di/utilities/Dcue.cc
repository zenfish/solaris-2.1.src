/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Dcue.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

#include <math.h>
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/Cmap.h"


//
// Depth Cueing is done in DC
// LINEAR:
//  if (dc_orient == XGL_Y_DOWN_Z_AWAY) 
//      zfront = view_port.zmin
//      zback = view_port.zmax
//  else
//      zfront = view_port.zmax
//      zback = view_port.zmin
// if (z < zfront)
//     color_out  = color_in
// else if ( z > zback)
//     color_out = dcue_color
// else
//      r = (z - zback)/(zfront - zback)
//      color_out = r * color_in + (1-r)* dcue_color
//
// SCALED:
//    dcue_planes  - are planes in DC
//     dcue_scale - used specified scales for front and back
//  if (dc_orient == XGL_Y_DOWN_Z_AWAY) 
//      zfront = dcue_planes[0]
//      zback = dcue_planes[1]
//  else
//      zfront = dcue_planes[1]
//      zback = dcue_planes[0]
//
// if (z < zfront)
//     color_out  = color_in * dcue_scale[0] + (1-dcue_scale[0])*dcue_color
// else if ( z > zback)
//     color_out = color_in * dcue_scale[1] + (1-dcue_scale[1])*dcue_color
// else
//       r = dcue_scale[1]+ ((z - zback) * 
//                           (dcue_scale[0] - dcue_scale[1]))/(zfront - zback);
//      color_out = r * color_in + (1-r)* dcue_color
//
//  For Index the depth cue color is ignored. So the equation for r * color_in
//  r * (color_in - ramp_start) + ramp_start
//


void XgliUtCalcDcueRgb(
    XglContext3d*       ctx3d,		// Current context
    XglViewGrp3dItf*    view_itf,       // view itf for dcue planes in DC
    Xgl_color*          color_in, 	// input color
    float               z,              // z of the pt    
    Xgl_color*          color_out) 	// New color
{
    Xgl_color          dcue_color;
    float              r;
    float              zfront, zback; 
    Xgl_vdc_orientation orient;

    dcue_color = ctx3d->getDepthCueColor();
    orient = ctx3d->getDevice()->getDcOrientation();
    switch (ctx3d->getDepthCueMode()) {
        case XGL_DEPTH_CUE_OFF:
            *color_out = *color_in;
            break;
        case XGL_DEPTH_CUE_LINEAR:
        {
            const Xgl_bounds_d3d view_port = view_itf->getViewportDc();

            if (orient == XGL_Y_DOWN_Z_AWAY) {
                zfront = view_port.zmin;
                zback = view_port.zmax;
            }
            else {
                zfront = view_port.zmax;
                zback = view_port.zmin;
            }

            // If Z is in front of the depth cue plane
            if (z < zfront) {
                *color_out = *color_in;
            }
            // or at the back of the depth cue plane
            else if (z > zback) {
                *color_out = dcue_color;
            }
            else {
                if (zfront == zback) {
                    *color_out = *color_in;
                }
                else {
                    r = (z - zback)/(zfront - zback);
                    color_out->rgb.r = 
                             r * color_in->rgb.r +  (1 - r) * dcue_color.rgb.r;
                    color_out->rgb.g = 
                             r * color_in->rgb.g +  (1 - r) * dcue_color.rgb.g;
                    color_out->rgb.b =
                             r * color_in->rgb.b +  (1 - r) * dcue_color.rgb.b;
                }
            }
            break;
        }

        case XGL_DEPTH_CUE_SCALED: 
        {
            float      dcue_scale[2];
            double     dcue_planes[2];

            view_itf->getDcuePlanesDc(dcue_planes);
            ctx3d->getDepthCueScaleFactors(dcue_scale);
            // if Z is front of the depth cue plane
            if (orient == XGL_Y_DOWN_Z_AWAY) {
                zfront = dcue_planes[0];
                zback = dcue_planes[1];
            }
            else {
                zfront = dcue_planes[1];
                zback = dcue_planes[0];
            }
            if (z < zfront) {
                color_out->rgb.r = 
               dcue_scale[0]*color_in->rgb.r+(1-dcue_scale[0])*dcue_color.rgb.r;
                color_out->rgb.g = 
               dcue_scale[0]*color_in->rgb.g+(1-dcue_scale[0])*dcue_color.rgb.g;
                color_out->rgb.b = 
               dcue_scale[0]*color_in->rgb.b+(1-dcue_scale[0])*dcue_color.rgb.b;
            }                
            // or at the back of the depth cue plane
            else if (z > zback) {
                color_out->rgb.r = 
dcue_scale[1]*color_in->rgb.r+(1-dcue_scale[1])*dcue_color.rgb.r;
                color_out->rgb.g = 
dcue_scale[1]*color_in->rgb.g+(1-dcue_scale[1])*dcue_color.rgb.g;
                color_out->rgb.b = 
dcue_scale[1]*color_in->rgb.b+(1-dcue_scale[1])*dcue_color.rgb.b;
            }   
            else {
                if (zfront == zback) {
                    *color_out = *color_in;
                }
                else {
                    r = dcue_scale[1]+ ((z - zback) *(dcue_scale[0] - dcue_scale[1]))/(zfront - zback);
                    color_out->rgb.r = r * color_in->rgb.r +  (1 - r) * dcue_color.rgb.r;
                    color_out->rgb.g = r * color_in->rgb.g +  (1 - r) * dcue_color.rgb.g;
                    color_out->rgb.b = r * color_in->rgb.b +  (1 - r) * dcue_color.rgb.b;
                }        
            }             
            break;
        }

    }
}


void XgliUtCalcDcueIndex(
    XglContext3d*       ctx3d,		// Current context
    XglViewGrp3dItf*    view_itf,       // view itf for dcue planes in DC
    Xgl_color*          color_in,	// input color
    float               z,              // z of the pt    
    Xgl_color*          color_out) 	// New color
{
    Xgl_usgn32          ramp_start;
    float               r;
    XglCmap*            cmap;
    Xgl_segment*        ramps;
    Xgl_usgn32          num_ramps;
    Xgl_usgn32          i;
    Xgl_segment*        rp;
    Xgl_usgn32          index;
    float               zfront, zback; 
    Xgl_vdc_orientation orient;

    cmap = ctx3d->getDevice()->getCmap();
    ramps = cmap->getRampList();
    num_ramps = cmap->getRampNum();
    index = color_in->index;
    orient = ctx3d->getDevice()->getDcOrientation();

    // If the color is not in any ramp assume default depth cue color(0)
    ramp_start = 0;
    for (i = 0, rp = ramps; i < num_ramps; i++, rp++) {
	if (index >= rp->offset && index < rp->offset + rp->length) {
            ramp_start = rp->offset;
            break;
	}
    }
    switch (ctx3d->getDepthCueMode()) {
        case XGL_DEPTH_CUE_OFF:
            color_out->index = index;
            break;
        case XGL_DEPTH_CUE_LINEAR:
        {
            const Xgl_bounds_d3d view_port = view_itf->getViewportDc();
            if (orient == XGL_Y_DOWN_Z_AWAY) {
                zfront = view_port.zmin;
                zback = view_port.zmax;
            }
            else {
                zfront = view_port.zmax;
                zback = view_port.zmin;
            }
            // If Z is in front of the depth cue plane
            if (z < zfront) {
                color_out->index = index;
            }
            // or at the back of the depth cue plane
            else if (z > zback) {
                color_out->index = ramp_start;
            }
            else {
                if (zfront == zback) {
                    color_out->index = index;
                }
                else {
                    r = (z - zback)/(zfront - zback);
                    color_out->index = r * (index - ramp_start) + ramp_start;
                }
            }
            break;
        }
        case XGL_DEPTH_CUE_SCALED: 
        {
            float      dcue_scale[2];
            double     dcue_planes[2];
            view_itf->getDcuePlanesDc(dcue_planes);
            ctx3d->getDepthCueScaleFactors(dcue_scale);
            if (orient == XGL_Y_DOWN_Z_AWAY) {
                zfront = dcue_planes[0];
                zback = dcue_planes[1];
            }
            else {
                zfront = dcue_planes[1];
                zback = dcue_planes[0];
            }
            // if Z is front of the depth cue plane
            if (z < zfront) {
                color_out->index = dcue_scale[0]*(index-ramp_start)+ramp_start;
            }                
            else if (z > zback) {
                color_out->index = dcue_scale[1]*(index-ramp_start)+ramp_start;
            }   
            else {
                if (zfront == zback) {
                    color_out->index= index;
                }
                else {
                    r = dcue_scale[1]+ ((z - zback) *(dcue_scale[0] - dcue_scale[1]))/(zfront - zback);
                    color_out->index = r * (index  - ramp_start) + ramp_start;
                }        
            }
            break;
        }         
    }
}


