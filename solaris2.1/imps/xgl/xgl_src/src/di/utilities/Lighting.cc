/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Lighting.cc	1.11	92/10/23 SMI"	/* SOURCE	*/

#include <math.h>
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/Cmap.h"
#include "xgli/Light.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/ViewCache3d.h"

#define XGLI_DOT_PRODUCT(a, b) ((a).x*(b).x + (a).y*(b).y + (a).z*(b).z)

#define XGLI_NORMALIZE(v)	{	\
    float   d = 1.0 / sqrt(XGLI_DOT_PRODUCT(v, v));	\
    (v).x *= d;	\
    (v).y *= d;	\
    (v).z *= d;	\
}

#define XGLI_PWR(a, b)		(pow(a, b))



void  XgliUtCalcLightingRgb(
    XglContext3d*       ctx,		// Current context
    XglViewGrp3dItf*    view_itf,	// view grp for xforms/lights
    Xgl_color*          color_in,	// Original diffuse color
    Xgl_pt_f3d*         normal,		// MC object (facet or vtx) normal
    Xgl_pt_f3d*         pt,		// MC object position
    const Xgli_surf_attr_3d*  surf,	// Attrs to use
    Xgl_boolean		front_flag,	// object is front facing?
    Xgl_color*          color_out) 	// New color
{
    const  XglLight* const*  lights;
    const  Xgl_boolean*  sw;
    Xgl_pt_f3d           norm;
    Xgl_usgn32           num;
    Xgli_surf_face_attr_3d*     attrs = surf->illum_attrs;
    const  Xgl_pt_d3d&   eye = view_itf->getEyeMc();
    Xgl_boolean          persp = ! (view_itf->getParallelProj());
    Xgl_light_enable_component  light_component = attrs->light_component;
    Xgl_pt_f3d           ev;
    float                dot;
    float                r, g, b;
    float                r_diff, g_diff, b_diff;
    float                r_spec, g_spec, b_spec;
    int                  i;

    //
    //  Check the orientation of the facet - if backfacing, then
    //  reverse the supplied normal.
    //
    if (front_flag) {
	norm.x = normal->x;
	norm.y = normal->y;
	norm.z = normal->z;
    } else {
	norm.x = -normal->x;
	norm.y = -normal->y;
	norm.z = -normal->z;
    }

    //
    //  Calculate the eye position/direction.
    //
    if (persp) {
	ev.x = eye.x - pt->x;
	ev.y = eye.y - pt->y;
	ev.z = eye.z - pt->z;
	XGLI_NORMALIZE(ev);
    } else {
	ev.x = eye.x;
	ev.y = eye.y;
	ev.z = eye.z;
    }

    num = ctx->getLightNum();
    lights = view_itf->getLightsMc();
    sw = ctx->getLightSwitches();

    //
    //  Pre-calculate some values:
    //	    diffuse-coeff * surface-color
    //
    r_diff = attrs->diffuse * color_in->rgb.r;
    g_diff = attrs->diffuse * color_in->rgb.g;
    b_diff = attrs->diffuse * color_in->rgb.b;

    //
    //      specular-coeff * specular-color
    //
    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
	r_spec = attrs->specular * attrs->specular_color.rgb.r;
        g_spec = attrs->specular * attrs->specular_color.rgb.g;
        b_spec = attrs->specular * attrs->specular_color.rgb.b;
    }

    r = g = b = 0.0;

    for (i = 0; i < num; i++) {

	//
	//  If this light is off, then go on to the next one.
	//
	if (! sw[i])
	    continue;

	//
	//  Grab the light color - common to all types.
	//
        const  Xgl_color&    lc = lights[i]->getColor();

	switch(lights[i]->getType()) {
	  case XGL_LIGHT_AMBIENT:
	    if (light_component & XGL_LIGHT_ENABLE_COMP_AMBIENT) {
		r += attrs->ambient * lc.rgb.r * color_in->rgb.r;
		g += attrs->ambient * lc.rgb.g * color_in->rgb.g;
		b += attrs->ambient * lc.rgb.b * color_in->rgb.b;
	    }
	    break;
	  case XGL_LIGHT_DIRECTIONAL:
	    {
		const Xgl_pt_f3d&  ld = lights[i]->getNegDirection();
		Xgl_pt_f3d         refl;

		//
		//  Calculate the diffuse component
		//
		dot = XGLI_DOT_PRODUCT(ld, norm);
		if (dot > 0.0) {
	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE) {
			r += r_diff * lc.rgb.r * dot;
			g += g_diff * lc.rgb.g * dot;
			b += b_diff * lc.rgb.b * dot;
		    }

		    //
		    //	Specular component
		    //
		    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
			dot *= 2.0;
			refl.x = dot * norm.x - ld.x;
			refl.y = dot * norm.y - ld.y;
			refl.z = dot * norm.z - ld.z;
			dot = XGLI_DOT_PRODUCT(ev, refl);
			if (dot > 0.0) {
			    dot = XGLI_PWR(dot, attrs->specular_power);
			    r += r_spec * lc.rgb.r * dot;
			    g += g_spec * lc.rgb.g * dot;
			    b += b_spec * lc.rgb.b * dot;
			}
		    }
		}
	    }
	    break;
	  case XGL_LIGHT_POSITIONAL:
	    {
		const Xgl_pt_d3d&  pos = lights[i]->getPosition();
		Xgl_pt_f3d         ld, refl;
		float              dist;

		//
		//  Calculate the light direction.
		//
		ld.x = pos.x - pt->x;
		ld.y = pos.y - pt->y;
		ld.z = pos.z - pt->z;

		//
		//  Normalize the vector, keeping the distance.
		//
		dist = sqrt(XGLI_DOT_PRODUCT(ld, ld));
		ld.x /= dist;
		ld.y /= dist;
		ld.z /= dist;

		//
		//  Calculate the diffuse component
		//
		dot = XGLI_DOT_PRODUCT(ld, norm);
		if (dot > 0.0) {

		    float  atten1 = lights[i]->getAttenuation1();
		    float  atten2 = lights[i]->getAttenuation2();
		    float  atten;

		    //
		    //  Calculate the attenuation.
		    //
		    atten = 1.0 / (atten1 + atten2*dist);

	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE) {

			float a = dot * atten;

			r += r_diff * lc.rgb.r * a;
			g += g_diff * lc.rgb.g * a;
			b += b_diff * lc.rgb.b * a;
		    }

		    //
		    //  Calculate the specular component.
		    //
	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
			dot *= 2.0;
			refl.x = dot * norm.x - ld.x;
			refl.y = dot * norm.y - ld.y;
			refl.z = dot * norm.z - ld.z;
			dot = XGLI_DOT_PRODUCT(ev, refl);
			if (dot > 0.0) {
			    dot = atten * XGLI_PWR(dot, attrs->specular_power);
			    r += r_spec * lc.rgb.r * dot;
			    g += g_spec * lc.rgb.g * dot;
			    b += b_spec * lc.rgb.b * dot;
			}
		    }
		}
	    }
	    break;
	  case XGL_LIGHT_SPOT:
	    {
		const Xgl_pt_d3d&  pos = lights[i]->getPosition();
		const Xgl_pt_f3d&  ld = lights[i]->getDirection();
		float		   cos_angle2 = lights[i]->getCosAngle2();
		Xgl_pt_f3d         lvec, refl;
		float              dist;
		float		   neg_dot;

		//
		//  Calculate the distance from the light to the object.
		//
		lvec.x = pos.x - pt->x;
		lvec.y = pos.y - pt->y;
		lvec.z = pos.z - pt->z;

		//
		//  Normalize the vector, keeping the distance.
		//
		dist = sqrt(XGLI_DOT_PRODUCT(lvec, lvec));
		lvec.x /= dist;
		lvec.y /= dist;
		lvec.z /= dist;

		//
		//  Now we need two dot products, the first to see if the
		//  facet is facing the light, and the second to see if the
		//  point is within the spot-light's cone of influence.
		//
		dot = XGLI_DOT_PRODUCT(norm, lvec);
		neg_dot = -XGLI_DOT_PRODUCT(ld, lvec);
		if (dot > 0.0 && neg_dot > cos_angle2) {

		    float  atten1 = lights[i]->getAttenuation1();
		    float  atten2 = lights[i]->getAttenuation2();
		    float  spot_exp = lights[i]->getSpotExponent();
		    float  atten;

		    //
		    //  Calculate the attenuation.
		    //
		    atten = 1.0 / (atten1 + atten2*dist);

		    //
		    //  Combine in the fall-off as the edge of the cone is
		    //  neared.
		    //
		    atten *= XGLI_PWR(neg_dot, spot_exp);

	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE) {

			float a = dot * atten;

			r += r_diff * lc.rgb.r * a;
			g += g_diff * lc.rgb.g * a;
			b += b_diff * lc.rgb.b * a;
		    }

		    //
		    //  Calculate the specular component.
		    //
	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
			dot *= 2.0;
			refl.x = dot * norm.x - ld.x;
			refl.y = dot * norm.y - ld.y;
			refl.z = dot * norm.z - ld.z;
			dot = XGLI_DOT_PRODUCT(ev, refl);
			if (dot > 0.0) {
			    dot = atten * XGLI_PWR(dot, attrs->specular_power);
			    r += r_spec * lc.rgb.r * dot;
			    g += g_spec * lc.rgb.g * dot;
			    b += b_spec * lc.rgb.b * dot;
			}
		    }
		}
	    }
	    break;
	}
    }

    //
    //  Clamp rgb to 1,1,1
    //
    color_out->rgb.r = XGLI_MIN(r, 1.0);
    color_out->rgb.g = XGLI_MIN(g, 1.0);
    color_out->rgb.b = XGLI_MIN(b, 1.0);
}




void  XgliUtCalcLightingIndex(
    XglContext3d*       ctx,		// Current context
    XglViewGrp3dItf*    view_itf,	// view grp for xforms/lights
    Xgl_color*          color_in,	// Original diffuse color
    Xgl_pt_f3d*         normal,		// MC object (facet or vtx) normal
    Xgl_pt_f3d*         pt,		// MC object position
    const Xgli_surf_attr_3d*  surf,	// Attrs to use
    Xgl_boolean		front_flag,	// object is front facing?
    Xgl_color*          color_out) 	// New color
{
    const  XglLight* const*  lights;
    const  Xgl_boolean*  sw;
    Xgl_pt_f3d           norm;
    Xgl_usgn32           num;
    Xgli_surf_face_attr_3d*     attrs = surf->illum_attrs;
    const  Xgl_pt_d3d&   eye = view_itf->getEyeMc();
    Xgl_boolean          persp = ! (view_itf->getParallelProj());
    Xgl_light_enable_component  light_component = attrs->light_component;
    Xgl_pt_f3d           ev;
    XglCmap*             cmap;
    Xgl_segment*         ramps;
    Xgl_segment*         rp;
    Xgl_segment          seg;
    Xgl_usgn32           index, num_ramps;
    float                dot;
    float                g_diff, g_spec, gray;
    float                obj_color, spec_color;
    int                  i;

    //
    //  Check the orientation of the facet - if backfacing, then
    //  reverse the supplied normal.
    //
    if (front_flag) {
	norm.x = normal->x;
	norm.y = normal->y;
	norm.z = normal->z;
    } else {
	norm.x = -normal->x;
	norm.y = -normal->y;
	norm.z = -normal->z;
    }

    //
    //  Calculate the eye position/direction.
    //
    if (persp) {
	ev.x = eye.x - pt->x;
	ev.y = eye.y - pt->y;
	ev.z = eye.z - pt->z;
	XGLI_NORMALIZE(ev);
    } else {
	ev.x = -eye.x;
	ev.y = -eye.y;
	ev.z = -eye.z;
    }

    //
    //  Get the raster's colormap and ramps
    //
    cmap = ctx->getDevice()->getCmap();
    ramps = cmap->getRampList();
    num_ramps = cmap->getRampNum();

    //
    //  Find the ramp to which the object color belongs.
    //
    index = color_in->index;
    for (i = 0, rp = ramps; i < num_ramps; i++, rp++) {
	if (index >= rp->offset && index < rp->offset + rp->length) {

	    //
	    //	Found it.  Make a copy of this segment.
	    //
	    seg = *rp;
	    if (rp->length > 1)
	        obj_color = (index - rp->offset) / (rp->length - 1.0);
	    else
		obj_color = 1.0;
	    break;
	}
    }

    //
    //  If the color was not found, then use the entire color table.
    //
    if (i == num_ramps) {
	seg.offset = 0;
	seg.length = cmap->getColorTableSize();
	if (seg.length > 1)
	    obj_color = (index - seg.offset) / (seg.length - 1.0);
	else
	    obj_color = 1.0;
    }

    //
    //  See if the specular color belongs to this ramp (if enabled)
    //
    index = attrs->specular_color.index;
    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
	if (index >= seg.offset && index < (seg.offset + seg.length)) {
	    if (seg.length > 1)
		spec_color = (index - seg.offset) / (seg.length - 1.0);
	    else
		spec_color = 1.0;
	} else

	    //
	    //	If the specular color is not in the same ramp as the diffuse
	    //  color, then we can't calculate the specular contribution.
	    //
	    light_component &= ~XGL_LIGHT_ENABLE_COMP_SPECULAR;
    }

    num = ctx->getLightNum();
    lights = view_itf->getLightsMc();
    sw = ctx->getLightSwitches();

    //
    //  Pre-calculate some values:
    //	    diffuse-coeff * surface-color
    //
    g_diff = attrs->diffuse * obj_color;

    //
    //      specular-coeff * specular-color
    //
    g_spec = attrs->specular * spec_color;

    gray = 0.0;

    for (i = 0; i < num; i++) {

	//
	//  If this light is off, then go on to the next one.
	//
	if (! sw[i])
	    continue;

	//
	//  Grab the light color - common to all types.
	//
        const  Xgl_color&    lc = lights[i]->getColor();

	switch(lights[i]->getType()) {
	  case XGL_LIGHT_AMBIENT:
	    if (light_component & XGL_LIGHT_ENABLE_COMP_AMBIENT)
		gray += attrs->ambient * lc.gray * obj_color;
	    break;
	  case XGL_LIGHT_DIRECTIONAL:
	    {
		const Xgl_pt_f3d&  ld = lights[i]->getNegDirection();
		Xgl_pt_f3d         refl;

		//
		//  Calculate the diffuse component
		//
		dot = XGLI_DOT_PRODUCT(ld, norm);
		if (dot > 0.0) {
	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE)
			gray += g_diff * lc.gray * dot;

		    //
		    //	Specular component
		    //
		    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
			dot *= 2.0;
			refl.x = dot * norm.x - ld.x;
			refl.y = dot * norm.y - ld.y;
			refl.z = dot * norm.z - ld.z;
			dot = XGLI_DOT_PRODUCT(ev, refl);
			if (dot > 0.0) {
			    dot = XGLI_PWR(dot, attrs->specular_power);
			    gray += g_spec * lc.gray * dot;
			}
		    }
		}
	    }
	    break;
	  case XGL_LIGHT_POSITIONAL:
	    {
		const Xgl_pt_d3d&  pos = lights[i]->getPosition();
		Xgl_pt_f3d         ld, refl;
		float              dist;

		//
		//  Calculate the light direction.
		//
		ld.x = pos.x - pt->x;
		ld.y = pos.y - pt->y;
		ld.z = pos.z - pt->z;

		//
		//  Normalize the vector, keeping the distance.
		//
		dist = sqrt(XGLI_DOT_PRODUCT(ld, ld));
		ld.x /= dist;
		ld.y /= dist;
		ld.z /= dist;

		//
		//  Calculate the diffuse component
		//
		dot = XGLI_DOT_PRODUCT(ld, norm);
		if (dot > 0.0) {

		    float  atten1 = lights[i]->getAttenuation1();
		    float  atten2 = lights[i]->getAttenuation2();
		    float  atten;

		    //
		    //  Calculate the attenuation.
		    //
		    atten = 1.0 / (atten1 + atten2*dist);

	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE) {

			float a = dot * atten;

			gray += g_diff * lc.gray * a;
		    }

		    //
		    //  Calculate the specular component.
		    //
	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
			dot *= 2.0;
			refl.x = dot * norm.x - ld.x;
			refl.y = dot * norm.y - ld.y;
			refl.z = dot * norm.z - ld.z;
			dot = XGLI_DOT_PRODUCT(ev, refl);
			if (dot > 0.0) {
			    dot = atten * XGLI_PWR(dot, attrs->specular_power);
			    gray += g_spec * lc.gray * dot;
			}
		    }
		}
	    }
	    break;
	  case XGL_LIGHT_SPOT:
	    {
		const Xgl_pt_d3d&  pos = lights[i]->getPosition();
		const Xgl_pt_f3d&  ld = lights[i]->getDirection();
		float		   cos_angle2 = lights[i]->getCosAngle2();
		Xgl_pt_f3d         lvec, refl;
		float              dist;
		float		   neg_dot;

		//
		//  Calculate the distance from the light to the object.
		//
		lvec.x = pos.x - pt->x;
		lvec.y = pos.y - pt->y;
		lvec.z = pos.z - pt->z;

		//
		//  Normalize the vector, keeping the distance.
		//
		dist = sqrt(XGLI_DOT_PRODUCT(lvec, lvec));
		lvec.x /= dist;
		lvec.y /= dist;
		lvec.z /= dist;

		//
		//  Now we need two dot products, the first to see if the
		//  facet is facing the light, and the second to see if the
		//  point is within the spot-light's cone of influence.
		//
		dot = XGLI_DOT_PRODUCT(norm, lvec);
		neg_dot = -XGLI_DOT_PRODUCT(ld, lvec);
		if (dot > 0.0 && neg_dot > cos_angle2) {

		    float  atten1 = lights[i]->getAttenuation1();
		    float  atten2 = lights[i]->getAttenuation2();
		    float  spot_exp = lights[i]->getSpotExponent();
		    float  atten;

		    //
		    //  Calculate the attenuation.
		    //
		    atten = 1.0 / (atten1 + atten2*dist);

		    //
		    //  Combine in the fall-off as the edge of the cone is
		    //  neared.
		    //
		    atten *= XGLI_PWR(neg_dot, spot_exp);

	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_DIFFUSE) {

			float a = dot * atten;

			gray += g_diff * lc.gray * a;
		    }

		    //
		    //  Calculate the specular component.
		    //
	    	    if (light_component & XGL_LIGHT_ENABLE_COMP_SPECULAR) {
			dot *= 2.0;
			refl.x = dot * norm.x - ld.x;
			refl.y = dot * norm.y - ld.y;
			refl.z = dot * norm.z - ld.z;
			dot = XGLI_DOT_PRODUCT(ev, refl);
			if (dot > 0.0) {
			    dot = atten * XGLI_PWR(dot, attrs->specular_power);
			    gray += g_spec * lc.gray * dot;
			}
		    }
		}
	    }
	    break;
	}
    }

    //
    //  Clamp gray to 1.0
    //
    if (gray > 1.0)
	gray = 1.0;

    //
    //  Convert back to an index.
    //
    if (seg.length > 1)
	color_out->index = (seg.length - 1) * gray + seg.offset;
    else
	color_out->index = color_in->index;
}
