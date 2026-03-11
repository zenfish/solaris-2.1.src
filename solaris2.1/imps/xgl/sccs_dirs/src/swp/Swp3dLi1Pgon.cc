/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Pgon.cc	1.28	92/10/23 SMI"
 
#include <malloc.h>
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "SwpCtx3dDef.h" 
#include "SwpUtils.h" 

#define iflags		orig_num_points		// unused field in prim-data.

#define COLORS_ALLOCATED		0x01

#define XGLI_MALLOC(pl, type)	\
	(void*) malloc((int) (3*(pl)->current_num_points*sizeof(type)))

#define XGLI_DO_LIGHTING(f)	\
	((f)->illum_attrs->illumination == XGL_ILLUM_PER_FACET ||	\
	 (f)->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX)

//
//  Forward declarations
//
extern Xgl_sgn32 XgliUtModelClipPgon(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_api_data*,
    Xgli_api_data*);
/*
extern void xgli_swp_clip_polygon(
    XglContext3d*       ctx,
    XglViewGrp3dItf*    view_grp,
    Xgli_point_list*    ipl,
    Xgli_point_list*    opl,
    Xgl_boolean         clip_neg_w);
*/

static void xgli_swp_depth_cue_pgon(
    XglContext3d*       ctx,
    XglViewGrp3dItf*    view_grp,
    const Xgli_surf_attr_3d*   surf,
    Xgl_usgn32		nlists,
    Xgli_point_list*    ipl,
    Xgli_facet_list*    ifl,
    Xgli_point_list*    opl,
    Xgli_facet_list*    ofl);

//
//  Static buffer to hold special cases - small, single-bounded pgons.
//

#define XGLI_STATIC_LIMIT	10

/*
static Xgl_pt_f3d      out_pts[XGLI_STATIC_LIMIT*3];
static Xgl_color       out_cols[XGLI_STATIC_LIMIT];
static Xgl_color       out_cols2[XGLI_STATIC_LIMIT*3];
static Xgl_usgn32      out_flags[XGLI_STATIC_LIMIT*3];
*/
static Xgl_color       out_col2;	// holder for lit facet color


int XglSwpCtx3dDef::li1Polygon(XglPrimData* pd,
                               Xgl_boolean  do_retained)
{
    const Xgli_surf_attr_3d*  front_attrs;
    const Xgli_surf_attr_3d*  back_attrs;
    const Xgli_surf_attr_3d*  surf_attrs = NULL;
    const Xgli_surf_attr_3d*  use_attrs;
    Xgl_surf_illumination     illum;
    Xgl_surf_cull_mode cull_mode;
    Xgli_api_data*     api_data;
    Xgli_api_data      new_api_data;
    Xgli_point_list*   ipl;
    Xgli_point_list*   ipl_base;
    Xgli_facet_list*   ifl;
    Xgli_point_list*   opl;
    Xgli_point_list*   opl_base;
    Xgli_facet_list*   ofl;
    Xgl_pt_f3d         calc_normal;
    Xgl_pt_f3d*        fnorm = NULL;
    Xgl_pt_f3d*        geom_ptr;
    XglLevel*          level0;
    XglLevel*          level1;
    Xgl_usgn32         nlists, i, j, pt_type;
    Xgl_boolean        face_dist, front_lighting;
    Xgl_boolean        picking, fnorm_calculated = FALSE, depth_cueing;
    int                status;

    TRACE("XglSwpCtx3dDef::li1Polygon");

    //
    //  Set up some flags
    //
    front_attrs = ctx->getSurfFrontAttr3d();
    back_attrs  = ctx->getSurfBackAttr3d();
    cull_mode = ctx->getSurfFaceCull();
    face_dist = ctx->getSurfFaceDistinguish();
    front_lighting = XGLI_DO_LIGHTING(front_attrs);
    depth_cueing = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;

    api_data = pd->getApiData();
    geom_ptr = api_data->point_data.pt_lists->pts.f3d;

    //
    //  See if a normal is needed
    //
    if (cull_mode != XGL_CULL_OFF || face_dist || front_lighting) {

	//
	//  Has a normal been provided?
	//
	if (api_data->facet_data.facet_type & XGL_F__NOR) {
	    fnorm = (Xgl_pt_f3d*) XGLI_OFFSET(
		api_data->facet_data.facet_list->facets.color_facets,
		api_data->facet_data.normal_offset);

	    //
	    //	Optionally flip the normal.
	    //
	    if (ctx->getSurfNormalFlip()) {
		calc_normal.x = -fnorm->x;
		calc_normal.y = -fnorm->y;
		calc_normal.z = -fnorm->z;
		fnorm = &calc_normal;
	    }
	} else {

	    //
	    //  No normal, so have to calculate one.
	    //
	    if (XgliUtComputePolygonFn(
		   ctx->getSurfGeomNormal(), TRUE, api_data, &calc_normal))
		fnorm = &calc_normal;
	    else {
		//  TODO: proper error message here.
		return(0);
	    }
	    fnorm_calculated = TRUE;
	}
    }

    //
    //  If culling is enabled, see if we can throw the whole thing away.
    //
    if (cull_mode != XGL_CULL_OFF) {
	surf_attrs = XgliUtFaceDistinguish(ctx, fnorm, geom_ptr);
	if ((surf_attrs->front && cull_mode == XGL_CULL_FRONT) ||
	        (! surf_attrs->front && cull_mode == XGL_CULL_BACK)) {
	    return(1);
	}
    }

    if (ctx->getModelClipPlaneNum()) {
        if (XgliUtModelClipPgon(ctx, viewGrpItf, api_data, &new_api_data)) {
            api_data->point_data = new_api_data.point_data;
        } else {
            if (new_api_data.point_data.pt_lists)
                (void) free((char*) new_api_data.point_data.pt_lists);
            return(1);
        }
    }

    //
    //  Set up input and output levels
    //
    pd->saveLevel();
    level0 = pd->getCurrentLevelData();
    ipl = ipl_base = level0->getPointLists();
    ifl = level0->getFacetList();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    opl = opl_base = level1->getPointLists();
    ofl = level1->getFacetList();

    //
    //  Cover the case where the code above calculated a missing facet
    //  normal.
    //
    if (fnorm_calculated) {

	int	f = (int) ifl->facet_type;

	ifl->facet_type = (Xgl_facet_type)(f | XGL_F__NOR);
	ifl->normal_ptr.base_ptr = (void*) fnorm;
    }

    //
    //  Do face distinguishing, if explicitly on, or if lighting.
    //
    //	  (NB only care about front-lighting: if not distinguishing, then
    //	   there is no back-lighting).
    //
    use_attrs = front_attrs;
    if (face_dist || front_lighting) {
	if (! surf_attrs)
	    surf_attrs = XgliUtFaceDistinguish(ctx, fnorm, geom_ptr);
	if (face_dist)
	    use_attrs = surf_attrs;
    }
    picking = ctx->getPickEnable();
    illum = picking ? XGL_ILLUM_NONE : use_attrs->illum_attrs->illumination;

    pt_type = ipl->pt_type;

    //
    //  If no lighting, then take out the vertex colors from the pt-type
    //
    if (illum == XGL_ILLUM_NONE)
	pt_type &= ~XGL__CLR;

    //
    //  Loop over all the bounds.
    //
    nlists = level0->getNumPointLists();

    for (i = 0; i < nlists; i++) {

	Xgl_usgn32	npts;
	Xgl_usgn32*	flagp;

	opl->pt_type = ipl->pt_type = pt_type;
	opl->iflags = ipl->iflags = 0;

	//
	//  malloc space for the next boundary (3x in case clipped)
	//
	npts = 3*opl->current_num_points;
	opl->geom_ptr.base_ptr = (void*) new Xgl_pt_f3d[npts];
	opl->geom_ptr.step_size = sizeof(Xgl_pt_f3d);

	opl->flag_ptr.base_ptr = (void*) new Xgl_usgn32[npts];
	opl->flag_ptr.step_size = sizeof(Xgl_usgn32);

	//
	//  fill in the flag list.
	//
	flagp = (Xgl_usgn32*) opl->flag_ptr.base_ptr;
	if (ipl->pt_type & XGL__FLG) {

	    Xgl_usgn32*	i_flagp;
	    Xgl_usgn32	step = ipl->flag_ptr.step_size;

	    i_flagp = (Xgl_usgn32*) ipl->flag_ptr.base_ptr;
	    for (j = 0; j < ipl->current_num_points; j++) {
		*flagp++ = *i_flagp;
		XGLI_INCR(i_flagp, Xgl_usgn32*, step);
	    }
	} else {
	    opl->pt_type |= XGL__FLG;
	    for (j = 0; j < ipl->current_num_points; j++)
		*flagp++ = 1;
	}

	//
	//  Transform the bound and check the clip status.
	//
	status = transformPgon3d(ipl, opl);

	if (status != XGLI_OUTSIDE) {

	    //
	    //	If the point list is either inside, or clipped, then
	    //  optionally do lighting.
	    //
	    if (illum == XGL_ILLUM_PER_VERTEX) {

		//
		//  Now we need space for a new color list.
		//
		opl->color_ptr.base_ptr = (void*) new Xgl_color [npts];
		opl->color_ptr.step_size = sizeof(Xgl_color);
		opl->pt_type |= XGL__CLR;
		opl->iflags |= COLORS_ALLOCATED;
	        lightPgon(use_attrs, surf_attrs->front, ipl, ifl, opl, ofl);

		//
		//  Install this list as the new input list in case it
		//  needs clipping or depth cueing.
		//
		ipl->color_ptr = opl->color_ptr;
		ipl->pt_type |= XGL__CLR;
		ipl->iflags |= COLORS_ALLOCATED;
	    }

	    if (status == XGLI_CLIPPED) {

		//
		//  If there are colors in the input, allocate space for
		//  the clipped ones.
		//
		if (ipl->pt_type & XGL__CLR) {
		    opl->color_ptr.base_ptr = (void*) new Xgl_color [npts];
		    opl->color_ptr.step_size = sizeof(Xgl_color);
		    opl->iflags |= COLORS_ALLOCATED;
		}

		clipPolygon(ipl, opl);

		//
		//  If the polygon was lit, then dispose of the input list
		//
		if (ipl->iflags & COLORS_ALLOCATED)
		    XGLI_DELETE_ARRAY(ipl->color_ptr.base_ptr);

		//
		//  If the boundary was rejected by the clipper, then free
		//  all the space that was alloc'ed for it.
		//
		if (opl->current_num_points == 0) {
		    XGLI_DELETE_ARRAY(opl->geom_ptr.base_ptr);
		    XGLI_DELETE_ARRAY(opl->flag_ptr.base_ptr);
		    if (opl->iflags & COLORS_ALLOCATED)
			XGLI_DELETE_ARRAY(opl->color_ptr.base_ptr);
		} else
		    opl++;
	    } else
		opl++;
	}
	ipl++;
    }
    nlists = (Xgl_usgn32) (opl - opl_base);


    //
    //  Draw the polygon.
    //
    if (nlists) {
        level1->setNumPointLists(nlists);
        level1->setFaceAttrs((void*)use_attrs);

        //
        //  If lighting per facet, then do it once.
        //
	if (illum == XGL_ILLUM_PER_FACET)
	    lightPgon(use_attrs, surf_attrs->front,
					ipl_base, ifl, opl_base, ofl);
	if (depth_cueing)
	    xgli_swp_depth_cue_pgon(ctx, viewGrpItf, use_attrs,
				nlists, opl_base, ofl, opl_base, ofl);

	if (picking)
	    (void) pickPolygon(use_attrs, nlists, opl_base);
	else
            itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
    }

    //
    //  Free any malloc'ed data
    //
    opl = opl_base;
    for (i = 0; i < nlists; i++) {
	XGLI_DELETE_ARRAY(opl->geom_ptr.base_ptr);
	XGLI_DELETE_ARRAY(opl->flag_ptr.base_ptr);
	if (opl->iflags & COLORS_ALLOCATED)
	        XGLI_DELETE_ARRAY(opl->color_ptr.base_ptr);
	opl++;
    }

    //
    //  Free model clip data
    //
    if (ctx->getModelClipPlaneNum()) {
 
        Xgl_pt_list*  pt_list = new_api_data.point_data.pt_lists;
 
        for (i = 0; i < nlists; i++, pt_list++)
            (void) free((char*) pt_list->pts.f3d);
        (void) free((char*) new_api_data.point_data.pt_lists);
    }

    pd->restoreLevel();
    return(1);
}



int XglSwpCtx3dDef::transformPgon3d(
    Xgli_point_list*  ipl,
    Xgli_point_list*  opl)
{
    Xgl_matrix_f3d*  m;
    Xgl_pt_f3d*      sp = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    Xgl_pt_f3d*      dp;
    Xgl_usgn32       step = ipl->geom_ptr.step_size;
    Xgl_usgn32       npts = ipl->current_num_points;
    float            m00, m01, m02, m03;
    float            m10, m11, m12, m13;	// mc to cc
    float            m20, m21, m22, m23;
    float            m30, m31, m32, m33;
    float            xs, ys, zs;		// cc to dc
    float            xf, yf, zf;
    float            x, y, z, w;		// temp point
    int              i, cc, acc;
    Xgl_clip_planes  cplanes = viewGrpItf->getVclipActivity();
    Xgl_boolean      use_w = ipl->pt_type & XGL__HOM;

    //
    //  Initialize the 4*4 mc_to_cc transform
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getMcToCc()->getMatrix();
    XGLI_LOAD_MC_TO_CC(m);

    //
    //  Likewise for the cc_to_dc
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getCcToDc()->getMatrix();
    XGLI_LOAD_CC_TO_DC(m);

    //
    //  Check the first point and see if it's in or out.
    //
    if (use_w) {
        XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x, y, z, w);
    } else {
        XGLI_TRANSFORM_MC3_TO_CC(sp, x, y, z, w);
    }
    XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
    XGLI_INCR(sp, Xgl_pt_f3d*, step);

    //
    //  Now do the rest of the list, using the result of the 1st point as
    //  a clue as to its nature.
    //
    if (cc) {

	//
	//  The 1st point was outside
	//
	acc = cc;
	for (i = 1; i < npts; i++) {
	    if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x, y, z, w);
            } else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x, y, z, w);
            }
	    XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
	    if ((acc &= cc) == 0)
		return(XGLI_CLIPPED);
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}
	return(XGLI_OUTSIDE);
    } else {

	//
	//  The 1st point was inside - save it.
	//
	dp = (Xgl_pt_f3d*) opl->geom_ptr.base_ptr;
	XGLI_TRANSFORM_CC_TO_DC(dp, x, y, z, w);
	for (i = 1; i < npts; i++) {
	    if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x, y, z, w);
            } else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x, y, z, w);
            }
	    XGLI_CALCULATE_CLIP_CODE(cc, x, y, z, w);
	    if (cc)
		return(XGLI_CLIPPED);
	    XGLI_TRANSFORM_CC_TO_DC(dp, x, y, z, w);
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}

	//
	//  Store the number of points written out.
	//
	opl->current_num_points = npts;
	return(XGLI_INSIDE);
    }
}



void XglSwpCtx3dDef::lightPgon(
    const Xgli_surf_attr_3d*   surf,
    Xgl_boolean          front_flag,
    Xgli_point_list*     ipl,
    Xgli_facet_list*     ifl,
    Xgli_point_list*     opl,
    Xgli_facet_list*     ofl)
{
    Xgl_pt_f3d*          normal_ptr;
    Xgl_pt_f3d*          geom_ptr;
    Xgl_color*           color_in_ptr;
    Xgl_pt_f3d*          normal_in_ptr;
    Xgl_color*           color_out_ptr;
    Xgl_usgn32           normal_in_step, geom_step;
    Xgl_usgn32           color_in_step, i;
    void                (*fcn)(XglContext3d*, XglViewGrp3dItf*,
			       Xgl_color*, Xgl_pt_f3d*,
                               Xgl_pt_f3d*, const Xgli_surf_attr_3d*,
			       Xgl_boolean, Xgl_color*);

    TRACE("xgli_swp_light_polygon");

    //
    //  Root out the pointers we'll need from the lists.
    //
    normal_ptr = (Xgl_pt_f3d*) ifl->normal_ptr.base_ptr;
    geom_ptr = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;

    //
    //  RGB, or indexed lighting?
    //
    if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB)
	fcn = XgliUtCalcLightingRgb;
    else
	fcn = XgliUtCalcLightingIndex;

    switch(surf->illum_attrs->illumination) {
      case XGL_ILLUM_PER_FACET:

	//
        //  Are there any facet colors? If not, then use the context color.
        //
        if (ifl->facet_type & XGL_FACET_COLOR)
            color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
        else
            color_in_ptr = &surf->surf_attrs->color;

	//
	//  Set up the output.
	//
        // TODO: This might be an ORing of different facet components
	//
	ofl->facet_type = XGL_FACET_COLOR;
        ofl->color_ptr.base_ptr = (void*) &out_col2;
        ofl->color_ptr.step_size = sizeof(Xgl_color);
        color_out_ptr = &out_col2;

	(*fcn)(ctx, viewGrpItf, color_in_ptr, normal_ptr, geom_ptr, surf,
						front_flag, color_out_ptr);

	break;
      case XGL_ILLUM_PER_VERTEX:

	//
	//  Work out where input color is coming from.
	//
        if (ipl->pt_type & XGL__CLR) {
            color_in_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
	    color_in_step = ipl->color_ptr.step_size;
        } else if (ifl->facet_type & XGL_F__CLR) {
            color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
	    color_in_step = 0;
        } else {
            color_in_ptr = &surf->surf_attrs->color;
	    color_in_step = 0;
	}

        if (ipl->pt_type & XGL__NOR) {
            normal_in_ptr = (Xgl_pt_f3d*) ipl->normal_ptr.base_ptr;
	    normal_in_step = ipl->normal_ptr.step_size;
        } else if (ifl->facet_type & XGL_F__NOR) {
            normal_in_ptr = (Xgl_pt_f3d*) ifl->normal_ptr.base_ptr;
	    normal_in_step = 0;
	}

	color_out_ptr = (Xgl_color*) opl->color_ptr.base_ptr;
	opl->pt_type |= XGL__CLR;

	for (i = 0; i < ipl->current_num_points; i++) {
	    (*fcn)(ctx, viewGrpItf, color_in_ptr, normal_in_ptr,
				    geom_ptr, surf, front_flag, color_out_ptr);
	    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
	    if (color_in_step)
		XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
	    if (normal_in_step)
		XGLI_INCR(normal_in_ptr, Xgl_pt_f3d*, normal_in_step);
	    color_out_ptr++;
	}

	break;
    }
}


#define USE_VERTEX_COLOR	0x01
#define USE_FACET_COLOR		0x02
#define USE_CONTEXT_COLOR	0x04
#define DEPTH_CUE_PER_VERTEX	0x08


static void xgli_swp_depth_cue_pgon(
    XglContext3d*	ctx,
    XglViewGrp3dItf*	view_grp,
    const Xgli_surf_attr_3d*   surf,
    Xgl_usgn32		nlists,
    Xgli_point_list*	ipl,
    Xgli_facet_list*	ifl,
    Xgli_point_list*	opl,
    Xgli_facet_list*	ofl)
{
    Xgl_pt_f3d*          pts;
    Xgl_color*           color_in_ptr;
    Xgl_color*           color_out_ptr;
    Xgl_color		 tmp_color;
    Xgl_usgn32           geom_step, color_in_step, i, j, npts;
    Xgl_usgn32		 use_flags = 0;
    void                (*func)(XglContext3d*, XglViewGrp3dItf*,
                                Xgl_color*, float, Xgl_color*);

    //
    //  Choose an apropriate depth cueing routine.
    //
    if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB)
        func = XgliUtCalcDcueRgb;
    else
        func = XgliUtCalcDcueIndex;

    //
    //  Derive what color to depth-cue from the data that's given.
    //  If pt_colors are provided, then the interpolate flag is
    //	ignored, and depth cueing is done per-vertex.
    //
    if (ipl->pt_type & XGL__CLR)
	use_flags |= USE_VERTEX_COLOR | DEPTH_CUE_PER_VERTEX;
    else {
	if (ctx->getDepthCueInterp())
	    use_flags |= DEPTH_CUE_PER_VERTEX;
	if (ifl->facet_type & XGL_F__CLR)
	    use_flags |= USE_FACET_COLOR;
	else
	    use_flags |= USE_CONTEXT_COLOR;
    }

    pts = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;

    //
    //  If depth cueing per-vertex is required, then loop through
    //  all the point lists.
    //
    if (use_flags & DEPTH_CUE_PER_VERTEX) {
	for (i = 0; i < nlists; i++) {
	    npts = ipl->current_num_points;

	    //
	    //	See if space has already been allocated for the output
	    //  colors.  If so, we can do the depth cue in-place.
	    //
	    if (! (opl->iflags & COLORS_ALLOCATED)) {
		opl->color_ptr.base_ptr = (void*) new Xgl_color[npts];
		opl->color_ptr.step_size = sizeof(Xgl_color);
		opl->iflags |= COLORS_ALLOCATED;
		opl->pt_type |= XGL__CLR;
	    }

	    //
	    //  Set up the input colors.
	    //
	    if (use_flags & USE_VERTEX_COLOR) {
		color_in_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
		color_in_step = ipl->color_ptr.step_size;
	    } else if (use_flags & USE_FACET_COLOR)
		color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
	    else
		color_in_ptr = &surf->surf_attrs->color;

	    color_out_ptr = (Xgl_color*) opl->color_ptr.base_ptr;

	    for (j = 0; j < npts; j++) {
	        (*func)(ctx, view_grp, color_in_ptr, pts->z, &tmp_color);
	        *color_out_ptr++ = tmp_color;
	        XGLI_INCR(pts, Xgl_pt_f3d*, geom_step);
	        if (use_flags & USE_VERTEX_COLOR)
		    XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
	    }
	    ipl++;
	    opl++;
	}
    }
}
