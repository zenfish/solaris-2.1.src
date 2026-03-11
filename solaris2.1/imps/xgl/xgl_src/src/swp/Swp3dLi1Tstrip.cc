/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Tstrip.cc	1.44	92/10/23 SMI"	/* SOURCE	*/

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
#include "SwpTriUtils.h"

#define	XGLI_BLOCK_SIZE		20

static Xgli_swp_dist_info	di[XGLI_BLOCK_SIZE];

static Xgl_pt_f3d		out_pts[XGLI_BLOCK_SIZE];
static Xgl_color		out_cols[XGLI_BLOCK_SIZE];
static Xgl_color		out_cols2[9];
static Xgl_usgn32		clip_flags[3];
static Xgl_usgn32		out_flags[XGLI_BLOCK_SIZE];

static void xgli_swp_depth_cue_tstrip(
    XglContext3d*       ctx,
    XglViewGrp3dItf*    view_grp,
    const Xgli_surf_attr_3d*   surf,
    Xgli_point_list*    ipl,
    Xgli_facet_list*    ifl,
    Xgli_point_list*    opl,
    Xgli_facet_list*    ofl);

static void xgli_swp_cvt_tstrip_edges(Xgli_point_list*);


int XglSwpCtx3dDef::li1TriangleStrip(
    XglPrimData* pd,
    Xgl_boolean  do_retained)
{
    if (ctx->getModelClipPlaneNum()) {

	Xgl_pt_list*       pl;
	Xgl_facet_list*    fl;
	Xgli_api_data*     api_data;
	Xgli_api_data      new_api_data;
	int                nlists;

	api_data = pd->getApiData();
	nlists = XgliUtModelClipTstrip(ctx, viewGrpItf,
					    api_data, &new_api_data);
	pl = new_api_data.point_data.pt_lists;
	fl = new_api_data.facet_data.facet_list;

	if (nlists) {

	    Xgl_usgn32       i;

	    for (i = 0; i < nlists; i++) {
		api_data->point_data.pt_lists = &pl[i];
		api_data->facet_data.facet_list = &fl[i];
		(void) renderTriangleStrip(pd, do_retained);
		free((char*) pl[i].pts.f3d);
		if (fl[i].facets.color_facets)
		    free((char*) fl[i].facets.color_facets);
	    }
	}
	if (pl)
	    free((char*) pl);
	if (fl)
	    free((char*) fl);
    } else
	(void) renderTriangleStrip(pd, do_retained);
    return(1);
}


int XglSwpCtx3dDef::renderTriangleStrip(
    XglPrimData*	pd,
    Xgl_boolean		do_retained)
{
    const Xgli_surf_attr_3d     *front;
    const Xgli_surf_attr_3d     *use_attrs;
    XglLevel*		level0;
    XglLevel*		level1;
    Xgli_point_list*	ipl;
    Xgli_facet_list*	ifl;
    Xgli_point_list*	opl;
    Xgli_facet_list*	ofl;
    Xgli_swp_tri_info*	ti;
    Xgli_swp_tri_info	orig_ti;
    Xgl_pt_f3d*		fnormals = NULL;
    Xgl_usgn32		i, j, npts;
    Xgl_usgn32		num_substrips, num_proc;
    Xgl_boolean		culling, dist, lighting, depth_cueing;
    Xgl_boolean		picking;
    Xgli_api_data*      api_data = pd->getApiData();

    pd->saveLevel();

    //
    //  Get pointers to input point and facet list
    //
    level0 = pd->getCurrentLevelData();
    ipl = level0->getPointLists();
    ifl = level0->getFacetList();

    npts = ipl->current_num_points;

    culling = ctx->getSurfFaceCull() != XGL_CULL_OFF;
    dist = ctx->getSurfFaceDistinguish();
    front = ctx->getSurfFrontAttr3d();
    lighting = XGLI_DO_LIGHTING(front);
    depth_cueing = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;
    picking = ctx->getPickEnable();

    //
    //  See if normals are needed, and if so whether they've been provided.
    //
    if ((culling || dist || lighting) && !(ifl->facet_type & XGL_F__NOR)) {

	Xgl_usgn32	f = (Xgl_usgn32) ifl->facet_type;

	fnormals = new Xgl_pt_f3d[npts - 2];
	if (! fnormals) {
	    //  TODO: error - new failed
	    return(0);
	}
	if (! XgliUtComputeTstripFnPl(ctx->getSurfGeomNormal(), TRUE,
                                      ipl, api_data->tlist_flags, fnormals)) {
	    //  TODO: error - compute normals failed
	    XGLI_DELETE_ARRAY(fnormals);
	    return(0);
	}

	//
	//  Hook up the new normals into the input facet list.
	//
	ifl->facet_type = (Xgl_facet_type) (f | XGL_F__NOR);
	ifl->normal_ptr.base_ptr = (void*) fnormals;
	ifl->normal_ptr.step_size = sizeof(Xgl_pt_f3d);
    }

    orig_ti.pl = *ipl;
    orig_ti.fl = *ifl;
    orig_ti.surf = front;

    //
    //  Culling:
    //      The plan for culling is to call a routine that sets up a list
    //      of Xgli_swp_tri_info structures, one for each non-culled sub-
    //      strip.  If culling is disabled, then we'll just set up one
    //      structure containing a description of the entire strip.
    //
    if (culling) {

	Xgl_usgn32	required = (npts - 1) / 2;

	if (required > allocated_ti) {
	    if (allocated_ti)
		XGLI_DELETE_ARRAY(cached_ti);
	    cached_ti = new Xgli_swp_tri_info[required];
	    if (! cached_ti) {
		//  TODO: error - new failed
		return(0);
	    }
	    allocated_ti = required;
	}
	ti = cached_ti;

	num_substrips = faceCullTstrip(&orig_ti, ti);

	//
	//  If the whole strip was culled, then skip to the end.
	//
	if (num_substrips == 0)
	    goto done;
    } else {
	ti = &orig_ti;
	num_substrips = 1;
    }

    //
    //  Allocate a new level, copying the input pointers across.
    //
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevel();
    opl = level1->getPointLists();
    ofl = level1->getFacetList();
    level1->setRenderFlags(XGLI_RENDER_FLAG_TRI_STRIP);

    //
    //  The transformed points will go into their own array.
    //
    opl->geom_ptr.step_size = sizeof(Xgl_pt_f3d);

    //
    //  Loop on the sub-strips that may have been introduced by culling
    //
    for (i = 0; i < num_substrips; i++, ti++) {

	Xgl_usgn32	pts_left, npts;
	int		status;

	pts_left = ti->pl.current_num_points;
	for (;;) {

	    npts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);

	    ti->pl.current_num_points = npts;
	    opl->geom_ptr.base_ptr = out_pts;
	    opl->color_ptr = ti->pl.color_ptr;
	    opl->flag_ptr = ti->pl.flag_ptr;
	    opl->pt_type = ipl->pt_type;
	    opl->current_num_points = 0;
	    opl->iflags = 0;

	    status = transformTstrip3d(&ti->pl, opl);
	    num_proc = npts - ti->pl.current_num_points - 2;

	    if (status != XGLI_OUTSIDE) {
		if (opl->current_num_points) {

		    Xgl_usgn32	ns;

		    if ((dist || lighting) && ! culling)
		        ns = faceDistTstrip(num_proc, di, &ti->pl, &ti->fl);
		    else {
		        di[0].start = 0;
		        di[0].num = num_proc;
		        di[0].surf = ti->surf;
		        ns = 1;
		    }
		    if (dist || lighting) {

			Xgli_point_list		    tmp_pl;
			Xgli_facet_list		    tmp_fl;
			Xgl_boolean		    do_lighting = lighting;
			Xgl_usgn32		    np, step = 0;

			tmp_pl = ti->pl;
			tmp_fl = ti->fl;
			use_attrs = front;
			for (j = 0; j < ns; j++) {
			    np = di[j].num + 2;

			    if (dist) {
				use_attrs = di[j].surf;
				do_lighting = XGLI_DO_LIGHTING(use_attrs);
			    }
			    if (j > 0) {
			        XGLI_BUMP_PTRS(tmp_pl, tmp_fl, step);
				XGLI_BUMP_PTRS(*opl, *ofl, step);
			    }
			    step = di[j].num;

			    if (do_lighting) {
			        tmp_pl.current_num_points = np;
				lightTstrip(use_attrs, di[j].surf->front,
					&tmp_pl, &tmp_fl, opl, ofl);
			    }

			    opl->current_num_points = np;

			    if (picking) {
				if (pickTristrip(use_attrs, opl))
				    goto done;
			    } else {
			        if (depth_cueing)
				    xgli_swp_depth_cue_tstrip(ctx, viewGrpItf,
				        use_attrs, opl, ofl, opl, ofl);
			        level1->setFaceAttrs((void*) use_attrs);
		                itfMgr->li2TriangleStrip(pd,FALSE,do_retained);
			    }
			}
		    } else {
			if (picking) {
			    if (pickTristrip(front, opl))
			        goto done;
			} else {
			    if (depth_cueing)
			        xgli_swp_depth_cue_tstrip(ctx, viewGrpItf,
				        use_attrs, opl, ofl, opl, ofl);
			    level1->setFaceAttrs((void*) front);
		            itfMgr->li2TriangleStrip(pd, FALSE, do_retained);
		        }
		    }
		}

		if (status == XGLI_CLIPPED) {

		    const Xgli_surf_attr_3d     *surf_attrs;
		    Xgli_point_list	cpl;
		    Xgli_facet_list	cfl;

		    if (npts == ti->pl.current_num_points) {
			cpl = ti->pl;
			cfl = ti->fl;
			npts = 3;
		    } else {
			XGLI_OFFSET_COPY_PTRS(cpl, cfl,
					      ti->pl, ti->fl, num_proc);
		        npts -= ti->pl.current_num_points - 1;
			cpl.pt_type = ipl->pt_type;
		    }
		    cpl.current_num_points = 3;

		    //
		    //	If flags are given, xlate from tristrip to pgon fmt.
		    //
		    if (ipl->pt_type & XGL__FLG)
			xgli_swp_cvt_tstrip_edges(&cpl);

		    opl->geom_ptr.base_ptr = out_pts;
		    opl->current_num_points = 0;
		    opl->pt_type = ipl->pt_type;

		    if ((dist || lighting) && ! culling)
			surf_attrs = XgliUtFaceDistinguish(ctx,
			    (Xgl_pt_f3d*) cfl.normal_ptr.base_ptr,
			    (Xgl_pt_f3d*) cpl.geom_ptr.base_ptr);
		    else
			surf_attrs = ti->surf;

		    if (dist)
			use_attrs = surf_attrs;
		    else
			use_attrs = front;

		    if (XGLI_DO_LIGHTING(use_attrs)) {
			lightTstrip(use_attrs, surf_attrs->front,
					&cpl, &cfl, opl, ofl);
			if (opl->pt_type & XGL__CLR) {
			    cpl.color_ptr = opl->color_ptr;
			    cpl.pt_type |= XGL__CLR;
			}
		    }

		    if (cpl.pt_type & XGL__CLR) {
			opl->color_ptr.base_ptr = out_cols2;
			opl->color_ptr.step_size = sizeof(Xgl_color);
			opl->iflags = COLORS_ALLOCATED;
		    }

		    opl->flag_ptr.base_ptr = out_flags;
		    opl->flag_ptr.step_size = sizeof(Xgl_usgn32);
		    opl->pt_type |= XGL__FLG;

		    clipPolygon(&cpl, opl, TRUE, FALSE);

		    if (opl->current_num_points) {
			if (picking) {
			    if (pickPolygon(use_attrs, 1, opl))
				goto done;
			} else {
		            if (depth_cueing)
			        xgli_swp_depth_cue_tstrip(ctx, viewGrpItf,
			            use_attrs, opl, ofl, opl, ofl);

		            level1->setFaceAttrs((void*) use_attrs);
		            itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
			}
		    }

		    if (! ctx->getViewClipPlusWOnly()) {
			clipPolygon(&cpl, opl, TRUE, TRUE);
			if (opl->current_num_points) {
			    if (picking) {
			        if (pickPolygon(use_attrs, 1, opl))
				    goto done;
			    } else {
			        if (depth_cueing)
			            xgli_swp_depth_cue_tstrip(ctx, viewGrpItf,
			                use_attrs, opl, ofl, opl, ofl);

		                level1->setFaceAttrs((void*) use_attrs);
		                itfMgr->li2GeneralPolygon(pd,FALSE,do_retained);
			    }
			}
		    }
		}
	    }

	    pts_left -= npts;
	    if (pts_left) {
		npts -= 2;
		XGLI_BUMP_PTRS(ti->pl, ti->fl, npts);
		pts_left += 2;
	    } else
		break;
	}
    }

done:

    //
    //  Free up space allocated for facet normals.
    //
    if (fnormals) {
        XGLI_DELETE_ARRAY(fnormals);
        ifl->facet_type = (Xgl_facet_type) (ifl->facet_type & ~XGL_F__NOR);
        ifl->normal_ptr.base_ptr = (void*) NULL;
    }
    if (cached_ti) {
	allocated_ti = 0;
	XGLI_DELETE_ARRAY(cached_ti);
    }

    pd->restoreLevel();
    return(1);
}


int XglSwpCtx3dDef::transformTstrip3d(
    Xgli_point_list*    ipl,
    Xgli_point_list*    opl)
{
    Xgl_matrix_f3d*     m;
    Xgl_pt_f3d*         sp = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    Xgl_pt_f3d*         dp = (Xgl_pt_f3d*) opl->geom_ptr.base_ptr;
    Xgl_usgn32          step = ipl->geom_ptr.step_size;
    Xgl_usgn32          npts = ipl->current_num_points;
    double              x1, y1, z1, w1;         // temp points
    float               m00, m01, m02, m03;
    float               m10, m11, m12, m13;     // mc-to-cc
    float               m20, m21, m22, m23;
    float               m30, m31, m32, m33;
    float               xs, ys, zs;             // cc-to-dc
    float               xf, yf, zf;
    int                 i, cc1, acc, flag;
    Xgl_clip_planes     cplanes = viewGrpItf->getVclipActivity();
    Xgl_boolean		clip_neg_w = ! ctx->getViewClipPlusWOnly();
    Xgl_boolean         use_w = ipl->pt_type & XGL__HOM;
 
    TRACE("xgli_swp_transform_tstrip");
 
    //
    //  Load the transforms into fp registers
    //
    m = (Xgl_matrix_f3d*) viewGrpItf->getMcToCc()->getMatrix();
    XGLI_LOAD_MC_TO_CC(m);
    m = (Xgl_matrix_f3d*) viewGrpItf->getCcToDc()->getMatrix();
    XGLI_LOAD_CC_TO_DC(m);

    //
    //  Transform the first point and see if it's in, or out.
    //
    if (use_w) {
        XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
    } else {
        XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
    }
    if (clip_neg_w) {
	XGLI_CALCULATE_7BIT_CLIP_CODE(cc1, x1, y1, z1, w1);
    } else {
        XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
    }
    XGLI_INCR(sp, Xgl_pt_f3d*, step);

    if (cc1) {
	flag = XGLI_OUTSIDE;
	acc = cc1;
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
	    } else {
		XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
	    }
	    if (clip_neg_w) {
		XGLI_CALCULATE_7BIT_CLIP_CODE(cc1, x1, y1, z1, w1);
	    } else {
		XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
	    }

	    if ((acc &= cc1) == 0) {
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}
    } else {
	flag = XGLI_INSIDE;
	XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
	    } else {
		XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
	    }
	    if (clip_neg_w) {
		XGLI_CALCULATE_7BIT_CLIP_CODE(cc1, x1, y1, z1, w1);
		if (cc1 && (cc1 ^ XGLI_CLIP_WNEG)) {
		    flag = XGLI_CLIPPED;
		    break;
	        }
	    } else {
		XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
		if (cc1) {
		    flag = XGLI_CLIPPED;
		    break;
	        }
	    }
	    XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}

	//
	//  Record the number of points that were written out
	//
	if (flag == XGLI_CLIPPED) {
	    if (i > 2)
		opl->current_num_points = i;
	} else
	    opl->current_num_points = npts;
    }

    //
    //  Record the number of points that were processed.
    //
    if (i > 2)
	ipl->current_num_points = npts - i;

    return(flag);
}


void XglSwpCtx3dDef::lightTstrip(
   const Xgli_surf_attr_3d*  surf,
   Xgl_boolean         front_flag,
   Xgli_point_list*    ipl,
   Xgli_facet_list*    ifl,
   Xgli_point_list*    opl,
   Xgli_facet_list*    ofl)
{
    Xgl_pt_f3d*          normal_in_ptr;
    Xgl_pt_f3d*          geom_ptr;
    Xgl_color*           color_in_ptr;
    Xgl_color*           color_out_ptr;
    Xgl_usgn32           normal_in_step, geom_step;
    Xgl_usgn32           color_in_step;
    Xgl_usgn32           n, i;
    int			 f = (Xgl_facet_type) ofl->facet_type;
    void                (*fcn)(XglContext3d*, XglViewGrp3dItf*,
				Xgl_color*, Xgl_pt_f3d*,
				Xgl_pt_f3d*, const Xgli_surf_attr_3d*,
				Xgl_boolean, Xgl_color*);

    if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB)
	fcn = XgliUtCalcLightingRgb;
    else
	fcn = XgliUtCalcLightingIndex;

    TRACE("xgli_swp_light_tstrip");

    geom_ptr = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    geom_step = ipl->geom_ptr.step_size;

    switch(surf->illum_attrs->illumination) {
      case XGL_ILLUM_PER_FACET:

	n = ipl->current_num_points - 2;

	//
	//  Are there any facet colors? If not, then use the context color.
	//
	if (ifl->facet_type & XGL_FACET_COLOR) {
	    color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
	    color_in_step = ifl->color_ptr.step_size;
	} else {
	    color_in_ptr = &surf->surf_attrs->color;
	    color_in_step = 0;
	}

	normal_in_ptr = (Xgl_pt_f3d*) ifl->normal_ptr.base_ptr;
	normal_in_step = ifl->normal_ptr.step_size;

	//
	//
	//  Set up the output.
	//
        // TODO: This might be an ORing of differnt facet components
	ofl->facet_type = XGL_FACET_COLOR;
	ofl->color_ptr.base_ptr = (void*) out_cols;
	ofl->color_ptr.step_size = sizeof(Xgl_color);
	color_out_ptr = out_cols;

	//
	//  Color at the vertices no longer used.
	//
	opl->pt_type &= ~XGL__CLR;

	//
	//  Loop on all the facets.
	//
	for (i = 0; i < n; i++) {
	    (*fcn)(ctx, viewGrpItf, color_in_ptr, normal_in_ptr,
			   geom_ptr, surf, front_flag, color_out_ptr);
	    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
	    XGLI_INCR(normal_in_ptr, Xgl_pt_f3d*, normal_in_step);
	    if (color_in_step)
	        XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
	    color_out_ptr++;
	}
	break;
      case XGL_ILLUM_PER_VERTEX:
	n = ipl->current_num_points;

	if (ipl->pt_type & XGL__CLR) {
	    color_in_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
	    color_in_step = ipl->color_ptr.step_size;
	} else if (ifl->facet_type & XGL_F__CLR) {
	    color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
	    color_in_step = ifl->color_ptr.step_size;
	} else {
	    color_in_ptr = &surf->surf_attrs->color;
	    color_in_step = 0;
	}

	if (ipl->pt_type & XGL__NOR) {
	    normal_in_ptr = (Xgl_pt_f3d*) ipl->normal_ptr.base_ptr;
	    normal_in_step = ipl->normal_ptr.step_size;
	} else {
	    normal_in_ptr = (Xgl_pt_f3d*) ifl->normal_ptr.base_ptr;
	    normal_in_step = ifl->normal_ptr.step_size;
	}

	opl->pt_type |= XGL__CLR;
	opl->color_ptr.base_ptr = (void*) out_cols;
	opl->color_ptr.step_size = sizeof(Xgl_color);
	opl->iflags = COLORS_ALLOCATED;

	color_out_ptr = out_cols;

	//
	//  Color in the facet no longer used.
	//
	ofl->facet_type = (Xgl_facet_type)(f & ~XGL_F__CLR);

	for (i = 0; i < n; i++) {
	    (*fcn)(ctx, viewGrpItf, color_in_ptr, normal_in_ptr,
			   geom_ptr, surf, front_flag, color_out_ptr);
	    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
	    XGLI_INCR(normal_in_ptr, Xgl_pt_f3d*, normal_in_step);
	    if (color_in_step)
	        XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
	    color_out_ptr++;
	}
	break;
    }
}


Xgl_usgn32  XglSwpCtx3dDef::faceCullTstrip(
    Xgli_swp_tri_info*	ti_in,
    Xgli_swp_tri_info*	ti_out)
{
    const Xgl_pt_d3d&		eye = viewGrpItf->getEyeMc();
    const Xgli_surf_attr_3d	*front, *back;
    const Xgli_surf_attr_3d	*facing, *current, *keep;
    Xgl_boolean			persp = ! viewGrpItf->getParallelProj();
    Xgl_boolean			flag;
    Xgl_pt_f3d			ev;
    Xgl_pt_f3d			*geom, *fnorms;
    Xgl_usgn32			geom_step, fnorm_step;
    Xgl_usgn32			nfacets, nstrips;
    Xgl_usgn32			i, start;

    front = ctx->getSurfFrontAttr3d();
    back = ctx->getSurfBackAttr3d();
    nfacets = ti_in->pl.current_num_points - 2;

    //
    //  See what face we're supposed to keep.
    //
    keep = ctx->getSurfFaceCull() == XGL_CULL_BACK ? front : back;

    if (persp) {
	geom = (Xgl_pt_f3d*) ti_in->pl.geom_ptr.base_ptr;
	geom_step = ti_in->pl.geom_ptr.step_size;
    } else {
	ev.x = eye.x;
	ev.y = eye.y;
	ev.z = eye.z;
    }

    fnorms = (Xgl_pt_f3d*) ti_in->fl.normal_ptr.base_ptr;
    fnorm_step = ti_in->fl.normal_ptr.step_size;

    //
    //  Check out the first facet.
    //
    XGLI_FACE_PROCESS(fnorms, geom, flag);
    facing = flag ? front : back;
    XGLI_INCR(fnorms, Xgl_pt_f3d*, fnorm_step);
    XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);

    //
    //  See if we're supposed to keep this first facet.  If so then start
    //  a substrip.
    //
    if (facing == keep) {
	nstrips = 1;
	start = 0;
	ti_out->pl = ti_in->pl;
	ti_out->fl = ti_in->fl;
	ti_out->surf = keep;
    } else
	nstrips = 0;

    current = facing;

    //
    //  Loop over the remaining facets.
    //
    for (i = 1; i < nfacets; i++) {
	XGLI_FACE_PROCESS(fnorms, geom, flag);
	facing = flag ? front : back;
	if (current != facing) {

	    //
	    //  This face is different from the last one, so it ends the
	    //  current sub-strip.  If this strip is not culled, then store
	    //  the number of facets that were found.  If it was culled, then
	    //  we can start a new sub-strip for next time.
	    //
	    if (current == keep) {
		ti_out->pl.current_num_points = i - start + 2;
		ti_out++;
	    } else {
		start = i;

		//
		//  Copy pointers to the beginning of this substrip into the
		//  output struct.  The facet normal pointer is already up-to-
		//  date (since we're using it to do the dot products), so it
		//  can be copied w/o using any offsets.
		//
		XGLI_COPY_INCR_PTRS(ti_out, ti_in, start);
		ti_out->fl.normal_ptr.base_ptr = (void*) fnorms;
		ti_out->pl.pt_type = ti_in->pl.pt_type;
		ti_out->fl.facet_type = ti_in->fl.facet_type;
		ti_out->surf = keep;
		nstrips++;
	    }
	    current = facing;
	}
	XGLI_INCR(fnorms, Xgl_pt_f3d*, fnorm_step);
	XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    }

    //
    //  Close off the last sub-strip, if it isn't being culled.
    //
    if (current == keep)
	ti_out->pl.current_num_points = nfacets - start + 2;

    return(nstrips);
}


Xgl_usgn32  XglSwpCtx3dDef::faceDistTstrip(
    Xgl_usgn32		nfacets,
    Xgli_swp_dist_info*	di,
    Xgli_point_list*	ipl,
    Xgli_facet_list*	ifl)
{
    const Xgl_pt_d3d&		eye = viewGrpItf->getEyeMc();
    const Xgli_surf_attr_3d	*front, *back;
    const Xgli_surf_attr_3d	*facing;
    Xgl_boolean			persp = ! viewGrpItf->getParallelProj();
    Xgl_boolean			flag;
    Xgl_pt_f3d			ev;
    Xgl_pt_f3d			*geom, *fnorms;
    Xgl_usgn32			geom_step, fnorm_step;
    Xgl_usgn32			nstrips;
    Xgl_usgn32			i;

    front = ctx->getSurfFrontAttr3d();
    back = ctx->getSurfBackAttr3d();

    if (persp) {
	geom = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
	geom_step = ipl->geom_ptr.step_size;
    } else {
	ev.x = eye.x;
	ev.y = eye.y;
	ev.z = eye.z;
    }

    fnorms = (Xgl_pt_f3d*) ifl->normal_ptr.base_ptr;
    fnorm_step = ifl->normal_ptr.step_size;

    //
    //  Check out the first facet.
    //
    XGLI_FACE_PROCESS(fnorms, geom, flag);
    facing = flag ? front : back;
    XGLI_INCR(fnorms, Xgl_pt_f3d*, fnorm_step);
    XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);

    nstrips = 1;
    di->start = 0;
    di->surf = facing;

    for (i = 1; i < nfacets; i++) {
	XGLI_FACE_PROCESS(fnorms, geom, flag);
	facing = flag ? front : back;

	if (facing != di->surf) {
	    di->num = i - di->start;
	    di++;
	    di->start = i;
	    di->surf = facing;
	    nstrips++;
	}
	XGLI_INCR(fnorms, Xgl_pt_f3d*, fnorm_step);
	XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    }

    //
    //  Finish off the last sub-strip.
    //
    di->num = nfacets - di->start;

    return(nstrips);
}


#define USE_VERTEX_COLOR        0x01
#define USE_FACET_COLOR         0x02
#define USE_CONTEXT_COLOR       0x04
#define DEPTH_CUE_PER_VERTEX    0x08


static void xgli_swp_depth_cue_tstrip(
    XglContext3d*       ctx,
    XglViewGrp3dItf*    view_grp,
    const Xgli_surf_attr_3d*   surf,
    Xgli_point_list*    ipl,
    Xgli_facet_list*    ifl,
    Xgli_point_list*    opl,
    Xgli_facet_list*    ofl)
{
    Xgl_pt_f3d*          pts;
    Xgl_color*           color_in_ptr;
    Xgl_color*           color_out_ptr;
    Xgl_color            tmp_color;
    Xgl_usgn32           geom_step, color_in_step, i, npts;
    Xgl_usgn32           use_flags = 0;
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
    //  ignored, and depth cueing is done per-vertex.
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

    if (use_flags & DEPTH_CUE_PER_VERTEX) {
	npts = ipl->current_num_points;

	if (use_flags & USE_VERTEX_COLOR) {
	    color_in_ptr = (Xgl_color*) ipl->color_ptr.base_ptr;
	    color_in_step = ipl->color_ptr.step_size;
	} else if (use_flags & USE_FACET_COLOR)
	    color_in_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
	else
	    color_in_ptr = &surf->surf_attrs->color;

	if (opl->iflags & COLORS_ALLOCATED)
	    color_out_ptr = (Xgl_color*) opl->color_ptr.base_ptr;
	else {
	    color_out_ptr = out_cols;
	    opl->color_ptr.base_ptr = (void*) out_cols;
	    opl->color_ptr.step_size = sizeof(Xgl_color);
	    opl->pt_type |= XGL__CLR;
	}

	for (i = 0; i < npts; i++) {
	    (*func)(ctx, view_grp, color_in_ptr, pts->z, &tmp_color);
            *color_out_ptr++ = tmp_color;
            XGLI_INCR(pts, Xgl_pt_f3d*, geom_step);
            if (use_flags & USE_VERTEX_COLOR)
                XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
        }
    }
}


static void xgli_swp_cvt_tstrip_edges(
    Xgli_point_list*	pl)
{
    Xgl_usgn32*  fp = (Xgl_usgn32*) pl->flag_ptr.base_ptr;

    XGLI_INCR(fp, Xgl_usgn32*, pl->flag_ptr.step_size);
    clip_flags[1] = *fp;
    XGLI_INCR(fp, Xgl_usgn32*, pl->flag_ptr.step_size);
    clip_flags[2] = *fp & ~XGL_DRAW_PREV_EDGE;
    clip_flags[0] =
	(*fp & (XGL_DRAW_PREV_EDGE | XGL_PREV_EDGE_IS_INTERNAL)) >> 1;

    pl->flag_ptr.base_ptr = &clip_flags;
    pl->flag_ptr.step_size = sizeof(Xgl_usgn32);
}
