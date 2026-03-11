/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dClipPline.cc	1.10	92/09/08 SMI"

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "xgli/Device.h"
#include "SwpCtx3dDef.h"
#include "SwpUtils.h"

#define XGLI_LOAD_MC3_TO_DC(m)  XGLI_LOAD_MC_TO_CC(m)
 
#define XGLI_TRANSFORM_MC3_TO_DC(p, x, y, z, w) \
                                XGLI_TRANSFORM_MC3_TO_CC(p, x, y, z, w)
#define XGLI_TRANSFORM_MC4_TO_DC(p, x, y, z, w) \
                                XGLI_TRANSFORM_MC4_TO_CC(p, x, y, z, w)

struct Xgli_clip_pt {
    float       x;
    float       y;
    float       z;
    float       w;
    Xgl_color   color;
    Xgl_usgn32  flag;
};


void XglSwpCtx3dDef::clipPline(
    Xgli_point_list*  ipl,
    Xgli_point_list*  opl,
    Xgl_boolean       clip_neg_w)
{
    Xgl_matrix_f3d*	m;
    Xgli_clip_pt	p1, p2;
    Xgl_pt_f3d*		dp;
    Xgl_pt_f3d*		geom_ptr;
    Xgl_color*		cp;
    Xgl_color		c1, c2;
    Xgl_boolean		clip_segm, is_rgb;
    double		lambda, u, mu_0, mu_1;
    double		clip_planes[6];
    float		planes[6];
    float		m00, m01, m02, m03;
    float               m10, m11, m12, m13;      // mc-to-cc
    float               m20, m21, m22, m23;
    float               m30, m31, m32, m33;
    float		w;
    int			i, cc1, cc2;
    Xgl_usgn32          cmask = (Xgl_usgn32) viewGrpItf->getVclipActivity();
    const Xgl_bounds_d3d& bounds = viewGrpItf->getVclipBoundsDc();

    m = (Xgl_matrix_f3d*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC3_TO_DC(m);

    planes[0] = bounds.xmin;
    planes[1] = bounds.xmax;
    planes[2] = bounds.ymin;
    planes[3] = bounds.ymax;
    planes[4] = bounds.zmin;
    planes[5] = bounds.zmax;

    geom_ptr = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    dp = (Xgl_pt_f3d*) opl->geom_ptr.base_ptr;

    //
    //  See if we're supposed to clip the colors.
    //
    if (ipl->pt_type & XGL__CLR) {

	Xgl_color*	color_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;

	cp = (Xgl_color*) opl->color_ptr.base_ptr;
	c1 = *color_ptr;
	XGLI_INCR(color_ptr, Xgl_color*, ipl->color_ptr.step_size);
	c2 = *color_ptr;
	is_rgb = ctx->getDevice()->getColorType() == XGL_COLOR_RGB;
    }

    //
    //  Transform the endpoints
    //
    if (ipl->pt_type & XGL__HOM) {
        XGLI_TRANSFORM_MC4_TO_DC(((Xgl_pt_f3h*)geom_ptr),
						p1.x, p1.y, p1.z, p1.w);
        XGLI_INCR(geom_ptr, Xgl_pt_f3d*, ipl->geom_ptr.step_size);
        XGLI_TRANSFORM_MC4_TO_DC(((Xgl_pt_f3h*)geom_ptr),
						p2.x, p2.y, p2.z, p2.w);
    } else {
        XGLI_TRANSFORM_MC3_TO_DC(geom_ptr, p1.x, p1.y, p1.z, p1.w);
        XGLI_INCR(geom_ptr, Xgl_pt_f3d*, ipl->geom_ptr.step_size);
        XGLI_TRANSFORM_MC3_TO_DC(geom_ptr, p2.x, p2.y, p2.z, p2.w);
    }

    if (clip_neg_w) {
	p1.x = -p1.x;
	p1.y = -p1.y;
	p1.z = -p1.z;
	p1.w = -p1.w;

	p2.x = -p2.x;
	p2.y = -p2.y;
	p2.z = -p2.z;
	p2.w = -p2.w;
    }

    //
    //  Calculate the clip-code for the first point, and setup the clip
    //  bounds.
    //
    cc1 = 0;
    for (i = 0; i < 6; i++) {
	u = ((float*)&p1)[i >> 1] - planes[i]*p1.w;
	clip_planes[i] = u;
	if ((cmask >> i) & 0x01) {
	    if (i & 0x01)
		cc1 |= (int) (u > 0.0) << i;
	    else
		cc1 |= (int) (u < 0.0) << i;
	}
    }

    //
    //  If this point is inside, then save it.
    //
    if (! cc1) {
	dp->x = p1.x / p1.w;
	dp->y = p1.y / p1.w;
	dp->z = p1.z / p1.w;
	XGLI_INCR(dp, Xgl_pt_f3d*, opl->geom_ptr.step_size);
	if (ipl->pt_type & XGL__CLR) {
	    *cp = c1;
	    XGLI_INCR(cp, Xgl_color*, opl->color_ptr.step_size);
	}
    }

    //
    //  Now for the second point.
    //
    cc2 = 0;
    clip_segm = 1;
    mu_0 = 0.0;
    mu_1 = 1.0;
    for (i = 0; i < 6; i++) {
	u = ((float*)&p2)[i >> 1] - planes[i]*p2.w;
	if ((cmask >> i) & 0x01) {
	    if (i & 0x01)
		cc2 |= (int) (u > 0.0) << i;
	    else
		cc2 |= (int) (u < 0.0) << i;
	    if (clip_segm) {
		if (((int)(cc1 ^ cc2) >> i) & 0x01) {
		    lambda = clip_planes[i];
		    lambda = lambda / (lambda - u);
		    if (cc2 >> i) {
			if (mu_1 > lambda)
			    mu_1 = lambda;
		    } else {
			if (mu_0 < lambda)
			    mu_0 = lambda;
		    }
		} else
		    clip_segm = ! (cc2 >> i);
		clip_segm = (clip_segm && (mu_0 < mu_1));
	    }
	}
	clip_planes[i] = u;
    }

    //
    //  Save the clipped output, provided the line hasn't been clipped
    //  completely away.
    //
    if (clip_segm) {
	if (mu_0 > 0.0) {
	    w = p1.w + mu_0 * ((double) p2.w - p1.w);
	    dp->x = (p1.x + mu_0 * ((double) p2.x - p1.x)) / w;
	    dp->y = (p1.y + mu_0 * ((double) p2.y - p1.y)) / w;
	    dp->z = (p1.z + mu_0 * ((double) p2.z - p1.z)) / w;
	    XGLI_INCR(dp, Xgl_pt_f3d*, opl->geom_ptr.step_size);
	    if (ipl->pt_type & XGL__CLR) {
		if (is_rgb) {
		    cp->rgb.r = c1.rgb.r + mu_0*(c2.rgb.r - c1.rgb.r);
		    cp->rgb.g = c1.rgb.g + mu_0*(c2.rgb.g - c1.rgb.g);
		    cp->rgb.b = c1.rgb.b + mu_0*(c2.rgb.b - c1.rgb.b);
		} else
		    cp->index = c1.index +
			  (int)(mu_0 * ((int)c2.index - (int)c1.index));
		XGLI_INCR(cp, Xgl_color*, opl->color_ptr.step_size);
	    }
	}
	if (mu_1 < 1.0) {
	    w = p1.w + mu_1 * ((double) p2.w - p1.w);
	    dp->x = (p1.x + mu_1 * ((double) p2.x - p1.x)) / w;
	    dp->y = (p1.y + mu_1 * ((double) p2.y - p1.y)) / w;
	    dp->z = (p1.z + mu_1 * ((double) p2.z - p1.z)) / w;
	    if (ipl->pt_type & XGL__CLR) {
		if (is_rgb) {
		    cp->rgb.r = c1.rgb.r + mu_1*(c2.rgb.r - c1.rgb.r);
		    cp->rgb.g = c1.rgb.g + mu_1*(c2.rgb.g - c1.rgb.g);
		    cp->rgb.b = c1.rgb.b + mu_1*(c2.rgb.b - c1.rgb.b);
		} else
		    cp->index = c1.index +
			  (int)(mu_1 * ((int)c2.index - (int)c1.index));
	    }
	} else {
	    dp->x = p2.x / p2.w;
	    dp->y = p2.y / p2.w;
	    dp->z = p2.z / p2.w;
	    if (ipl->pt_type & XGL__CLR)
		*cp = c2;
	}
	opl->current_num_points = 2;
    } else
	opl->current_num_points = 0;
}
