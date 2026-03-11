/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalLights.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:	GsEvalLights.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to the Light attribute group.
//

#include "xgli/Light.h"
#include "xgli/Context3d.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"

//
//  xgli_gs_gpsi_put_light:
//    Send the indicated light to the GS context.
//    Ambient light sets color and returns 0, not turned on.
//
int 
xgli_gs_gpsi_put_light(
    Gpsi_dev_info*   gpsiDevInfo,
    const XglLight*  light, 
    Xgl_usgn32       light_num,
    Xgl_color_rgb*   ambient,
    Xgl_boolean*     ambient_used)
{
    const Xgl_color&         light_color = light->getColor();
    Xgl_light_enable_type    light_type  = light->getType();
    Xgl_pt_f3d               light_vec;

    switch(light_type) {
      case XGL_LIGHT_AMBIENT:
        //
        // Accumulate value of all ambient lights. This is a strange 
        // one, becasue the GS only supports one ambient light whereas 
        // XGL supports several.
        //
        *ambient_used |= TRUE;

	ambient->r += light_color.rgb.r;
	ambient->g += light_color.rgb.g;
	ambient->b += light_color.rgb.b;

	//
	// Do not turn on the ambient light here.
	//
	return 0;  // break;
    

      case XGL_LIGHT_DIRECTIONAL:
	XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 6*sizeof(float)+5*sizeof(Shmem_t));
	*(gpsiDevInfo->current_ptr)++ = GP2_SET_LIGHT | GP2_LIGHT_DIRECTIONAL;
	*(gpsiDevInfo->current_ptr)++ = (short)light_num;
	XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_color.rgb));

	light_vec = light->getNegDirection();
	XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_vec));
	break;


      case XGL_LIGHT_POSITIONAL:
	XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 8*sizeof(float)+5*sizeof(Shmem_t));
	*(gpsiDevInfo->current_ptr)++ = GP2_SET_LIGHT | GP2_LIGHT_POSITIONAL;
	*(gpsiDevInfo->current_ptr)++ = (short)light_num;
	XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_color.rgb));

	//
	// Send position and attenuations.
	//
	{
	    const Xgl_pt_d3d& light_position_double = light->getPosition();
	    Xgl_pt_f3d light_pos;

	    //
 	    // Convert to float
	    //
	    light_pos.x = light_position_double.x;
	    light_pos.y = light_position_double.y;
	    light_pos.z = light_position_double.z;
	    XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_pos));

	    float atten1 = light->getAttenuation1();
	    float atten2 = light->getAttenuation2();
	    GP1_PUT_F(gpsiDevInfo->current_ptr, atten1);
	    GP1_PUT_F(gpsiDevInfo->current_ptr, atten2);
	}
	break;

      case XGL_LIGHT_SPOT:
	XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 13*sizeof(float)+5*sizeof(Shmem_t));
	*(gpsiDevInfo->current_ptr)++ = GP2_SET_LIGHT | GP2_LIGHT_SPOT;
	*(gpsiDevInfo->current_ptr)++ = (short)light_num;
	XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_color.rgb));

	//
	// Send position and spot attributes.
	//
	{
	    const Xgl_pt_d3d& light_position_double = light->getPosition();
	    Xgl_pt_f3d light_pos;

	    //
 	    // Convert to float
	    //
	    light_pos.x = light_position_double.x;
	    light_pos.y = light_position_double.y;
	    light_pos.z = light_position_double.z;
	    XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_pos));

	    // TODO Which one for GS?
	    // light_vec = light->getDirection();
	    light_vec = light->getNegDirection();
	    XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&light_vec));

	    float atten1     = light->getAttenuation1();
	    float atten2     = light->getAttenuation2();
	    float spot_exp   = light->getSpotExponent();
	    float cos_angle2 = light->getCosAngle2();

	    GP1_PUT_F(gpsiDevInfo->current_ptr, spot_exp);
	    GP1_PUT_F(gpsiDevInfo->current_ptr, atten1);
	    GP1_PUT_F(gpsiDevInfo->current_ptr, atten2);
	    GP1_PUT_F(gpsiDevInfo->current_ptr, cos_angle2);
	}
	break;
    }

    //
    // Turn on the current light.
    //
    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 3*sizeof(Shmem_t));
    *(gpsiDevInfo->current_ptr)++ = GP2_SET_LIGHT_OPTIONS;
    *(gpsiDevInfo->current_ptr)++ = GP2_LIGHT_ON;
    *(gpsiDevInfo->current_ptr)++ = (short)light_num;

    return 1;   // Non-ambient light used.
}



void
XglDpCtx3dGs::updateLightAttrs3d(void)
{
    TRACE("\t\t- Lights changed.");

    Xgl_usgn32 num_lights;

    //
    // No acceleration of 8bit or Index color surfaces.
    //
    if ((gpsiDevInfo->is24bit) && 
	(gpsiDevInfo->ras_colormap_type == XGL_COLOR_RGB)) {

	cache->no_accel_surf &= ~GS_ACCEL_SURF_LIGHT_VISUAL;
    } else {
	cache->no_accel_surf |= GS_ACCEL_SURF_LIGHT_VISUAL;
	return;
    }


    if ((num_lights = ctx->getLightNum()) > XGLI_GS_MAX_LIGHTS) {
	TRACE("\t\t\t-too many lights for GS hardware, \
	       handling in software.");
	cache->no_accel_surf |= GS_ACCEL_SURF_LIGHT_MAX;
    } else {

	cache->no_accel_surf &= ~GS_ACCEL_SURF_LIGHT_MAX;

        //
        // Turn off any ambient light.
        //
        Xgl_boolean   ambient_used = FALSE;
        Xgl_color_rgb ambient = {0.0, 0.0, 0.0};

        XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 3*sizeof(float)+sizeof(Shmem_t));
        *gpsiDevInfo->current_ptr++ = GP2_SET_LIGHT | GP2_LIGHT_AMBIENT;
        XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&ambient));


        //
        // Send down the description of all current active lights.
        //
	const XglLight* const* lights = viewGrpItf->getLightsMc();
        const Xgl_boolean*     light_switches = ctx->getLightSwitches();
	int   i, gs_lights = 0;


        for (i = 0; i < num_lights; i++) {
	    if ((light_switches[i]) && 
		(xgli_gs_gpsi_put_light(gpsiDevInfo, lights[i], gs_lights, 
                                        &ambient, &ambient_used)))
		  gs_lights++;
        }

	//
	// Turn off unused lights, if they might have been on.
	//
	if (gs_lights < XGLI_GS_MAX_LIGHTS) {
	    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo,
			    (XGLI_GS_MAX_LIGHTS-gs_lights)*3*sizeof(Shmem_t));

	    for (i = gs_lights; i < XGLI_GS_MAX_LIGHTS; i++) {
	        *(gpsiDevInfo->current_ptr)++ = GP2_SET_LIGHT_OPTIONS;
	        *(gpsiDevInfo->current_ptr)++ = GP2_LIGHT_OFF;
	        *(gpsiDevInfo->current_ptr)++ = (short)i;
            }
	}

	//
	// Turn on ambient light, if necessary.
	//
	if (ambient_used) {
            XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo,3*sizeof(float)+sizeof(Shmem_t));
            *(gpsiDevInfo->current_ptr)++ = GP2_SET_LIGHT | GP2_LIGHT_AMBIENT;
            XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&ambient));
        }
    }
}
