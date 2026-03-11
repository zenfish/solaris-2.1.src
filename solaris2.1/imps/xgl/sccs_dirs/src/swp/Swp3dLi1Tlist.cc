/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Tlist.cc	1.24	92/10/28 SMI"

//
// gleaned from
//
// 	"@(#)Swp3dLi1Tstrip.cc	1.26	92/09/06 SMI"
//

#include <malloc.h>
#include <string.h>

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

#define XGLI_BLOCK_SIZE		20

/////////////////////////////////////////////
// TODO: move to an appropriate .h file
//       (see also PrimData.cc)
//
#define XGLI_TLIST_FLAG_USE_GEOM_NORMAL 0x100
#define XGLI_TLIST_FLAG_CW              0x200
#define XGLI_TLIST_FLAG_CCW             0x400
#define XGLI_TLIST_FLAG_CW_MASK         0x700

#define XGLI_PER_VERTEX_TRIANGLE_MASK	0xc
#define XGLI_PER_VERTEX_CW_MASK		0x30
//
/////////////////////////////////////////////

//
//  Output buffers
//
static Xgli_swp_dist_info	di[XGLI_BLOCK_SIZE];

static Xgl_pt_f3d		out_pts[XGLI_BLOCK_SIZE*3];
static Xgl_color		out_cols[XGLI_BLOCK_SIZE];
static Xgl_color		out_cols2[XGLI_BLOCK_SIZE];
static Xgl_usgn32		clip_flags[3];
static Xgl_usgn32		out_flags[XGLI_BLOCK_SIZE*3];
static Xgl_color		dcue_cols[XGLI_BLOCK_SIZE];

//
//  Macros for incrementing the current/base ptrs by either a number (n)
//  of steps (in which case it is scaled by the step-size), or a number
//  of bytes (b), in case this can be precalculated.
// 
#define XGLI_INCR_BASE_B(p, b) \
			XGLI_INCR((p).base_ptr, void*, (b))

#define XGLI_COPY_ENTIRE_POINT(dest_pl, src_pl) {		\
    Xgl_usgn32 dim, size;						\
    Xgl_usgn32 pt_type = (src_pl)->pt_type;			\
								\
    dim = pt_type & 0x03;					\
    if (pt_type & XGL__HOM)					\
	dim++;							\
 								\
    if (pt_type & XGL_FLT)					\
	size = dim*sizeof(float);				\
    else if (pt_type & XGL_DBL)					\
	size = dim*sizeof(double);				\
    else							\
	size = dim*sizeof(int);					\
    memcpy ((void *) ((dest_pl)->geom_ptr.base_ptr), (const void *)((src_pl)->geom_ptr.base_ptr), (size_t) size);				\
								\
    if (pt_type & XGL__CLR)					\
	memcpy ((void *) ((dest_pl)->color_ptr.base_ptr), (const void *)((src_pl)->color_ptr.base_ptr), (size_t) sizeof(Xgl_color));		\
								\
    if (pt_type & XGL__NOR)					\
	memcpy ((void *) ((dest_pl)->normal_ptr.base_ptr), (const void *)((src_pl)->normal_ptr.base_ptr), (size_t) sizeof(Xgl_pt_f3d));		\
								\
    if (pt_type & XGL__FLG)					\
	memcpy ((void *) ((dest_pl)->flag_ptr.base_ptr), (const void *)((src_pl)->flag_ptr.base_ptr), (size_t) sizeof(Xgl_usgn32));		\
}



//
//  Forward declarations
//
static void xgli_swp_depth_cue_tlist(
    XglContext3d*	ctx,
    XglViewGrp3dItf*	view_grp,
    const Xgli_surf_attr_3d*	surf,
    Xgli_point_list*	ipl,
    Xgli_facet_list*	ifl,
    Xgli_point_list*	opl);

static void xgli_swp_cvt_tstar_edges(Xgli_point_list*, Xgli_point_list*);


//
// Entry point for Triangle List
//
//   Return status:
//        0 = normal return
//        1 = error
//
int XglSwpCtx3dDef::li1TriangleList(
    XglPrimData* pd,
    Xgl_boolean  do_retained)
{
    int			status;
    Xgli_api_data*	api_data = pd->getApiData();
    Xgl_tlist_flags	tlist_flags = api_data->tlist_flags;

    TRACE("Swp::li1TriangleList");

    //
    //  List type determined by per-vertex flags 
    //
    if ((tlist_flags & XGL_TLIST_FLAG_TRI_MASK) ==
		XGL_TLIST_FLAG_USE_VTX_FLAGS) {
	status = renderPerVertexTriangles(pd, do_retained);
	return (status);

    //
    //  Triangle strip
    //
    } else if ((tlist_flags & XGL_TLIST_FLAG_TRI_MASK) ==
		XGL_TLIST_FLAG_TRI_STRIP) {

	//
	// TODO: make sure XGL_TLIST_FLAG_EDGES_ON flag is handled
	//       below (probably in li2).
	//
	api_data->tlist_flags = 
	    (api_data->tlist_flags & ~XGLI_TLIST_FLAG_CW_MASK) |
	    XGLI_TLIST_FLAG_USE_GEOM_NORMAL; 
	li1TriangleStrip (pd, do_retained);
	return(0);

    //
    //  Triangle Star
    //
    } else if ((tlist_flags & XGL_TLIST_FLAG_TRI_MASK) ==
		XGL_TLIST_FLAG_TRI_STAR) {
	api_data->tlist_flags = 
	    (api_data->tlist_flags & ~XGLI_TLIST_FLAG_CW_MASK) |
	    XGLI_TLIST_FLAG_USE_GEOM_NORMAL; 
	status = renderTriangleStar(pd, NULL, do_retained);
	return (status);

    //
    //  Independent Triangles
    //
    } else {
	api_data->tlist_flags = 
	    (api_data->tlist_flags & ~XGLI_TLIST_FLAG_CW_MASK) |
	    XGLI_TLIST_FLAG_USE_GEOM_NORMAL; 
	status = renderIndepTriangles(pd, do_retained);
	return (status);
    }
}


int XglSwpCtx3dDef::renderPerVertexTriangles(
    XglPrimData* pd, 
    Xgl_boolean  do_retained)
{
    XglLevel*		level0;
    XglLevel*		level1;
    Xgli_point_list*	ipl;		// Input point list
    Xgli_facet_list*	ifl;		// Input facet list
    Xgl_usgn32		i, npts;
    Xgli_api_data*	api_data;
    Xgl_tlist_flags	orig_tlist_flags;

    Xgl_usgn32*		flag;
    Xgl_usgn32		flag_step;
    Xgl_usgn32		last_flag, current_flag;
    Xgl_usgn32		start;
    Xgl_usgn32		fcts_this_run, npts_this_run;
    int			status;
    Xgl_boolean		use_ccw = FALSE;

    Xgli_point_list	saved_pl;


    TRACE("Swp::renderPerVertexTriangles");
 
    if (ctx->getModelClipPlaneNum()) {
 
        //
        // TODO: Per-Vertex Triangle model clipping
        //
        TRACE("Model clipping not yet implemented for tri lists!");
        return(1);      // return error status
    }
 
    pd->saveLevel();
    api_data = pd->getApiData();
    orig_tlist_flags = api_data->tlist_flags;
 
    //
    //  Get the API data - point and facet stuff.  This call causes the 1st
    //  level to be initialized, fairly cheaply since there is only ever
    //  one point list.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    ipl = level1->getPointLists();
    ifl = level1->getFacetList();

    //
    // save the first point in case you need it for tri stars
    //
    XGLI_SAVE_PTRS(&saved_pl, ipl);
 
    npts = ipl->current_num_points;
 
    flag      = (Xgl_usgn32*)(ipl->flag_ptr.base_ptr);
    flag_step = ipl->flag_ptr.step_size;
    if (*flag & XGL_FACE_IS_CCW)
	use_ccw = TRUE;

    //
    // Get flag for first vertex of second triangle
    // (flags in first triangle are ignored)
    //
    XGLI_INCR(flag, Xgl_usgn32*, (3 * flag_step));
    current_flag = *flag;
    

    //
    // Set up loop beginning at 2nd triangle
    //
    i = 2;

    do {
	i++;
	fcts_this_run = 1;
	last_flag = current_flag;
	start = i;

	if ((last_flag & XGLI_PER_VERTEX_TRIANGLE_MASK)
		== XGL_TRIANGLE_RESTART) {
	    for (i = start; i < npts; i += 3) {
		if ((*flag & XGLI_PER_VERTEX_TRIANGLE_MASK) !=
			(last_flag & XGLI_PER_VERTEX_TRIANGLE_MASK)) {
		    current_flag = *flag;
		    break;
		}
		XGLI_INCR(flag, Xgl_usgn32*, (3 * flag_step));
		fcts_this_run++;
	    }
	} else {
	    for (i = start; i < npts; i++) {
		if ((*flag & XGLI_PER_VERTEX_TRIANGLE_MASK) !=
			(last_flag & XGLI_PER_VERTEX_TRIANGLE_MASK)) {
		    current_flag = *flag;
		    break;
		}
		XGLI_INCR(flag, Xgl_usgn32*, flag_step);
		fcts_this_run++;
	    }
	}

	//
	// set tlist_flags for CW/CCW
	//
	if (use_ccw)
	    api_data->tlist_flags =
		(api_data->tlist_flags & ~XGLI_TLIST_FLAG_CW_MASK) | 
		XGLI_TLIST_FLAG_CCW; 
	else
	    api_data->tlist_flags =
		(api_data->tlist_flags & ~XGLI_TLIST_FLAG_CW_MASK) | 
		XGLI_TLIST_FLAG_CW; 

	//
	// 1st call triangle renderer for run of triangles
	//
	switch (last_flag & XGLI_PER_VERTEX_TRIANGLE_MASK) {
	  case XGL_TRIANGLE_STRIP:
	    api_data->tlist_flags =
		(api_data->tlist_flags & ~XGL_TLIST_FLAG_TRI_MASK) |
		XGL_TLIST_FLAG_TRI_STRIP;
	    npts_this_run = fcts_this_run + 2;
	    ipl->current_num_points = npts_this_run;
	    status = renderTriangleStrip (pd, do_retained);
	    break;

	  case XGL_TRIANGLE_STAR:
	    api_data->tlist_flags =
		(api_data->tlist_flags & ~XGL_TLIST_FLAG_TRI_MASK) |
		XGL_TLIST_FLAG_TRI_STAR;
	    npts_this_run = fcts_this_run + 2;
	    ipl->current_num_points = npts_this_run;
	    status = renderTriangleStar(pd, &saved_pl, do_retained);
	    break;

	  default:	// XGL_TRIANGLE_RESTART
	    api_data->tlist_flags =
		(api_data->tlist_flags & ~XGL_TLIST_FLAG_TRI_MASK) |
		XGL_TLIST_FLAG_TRI_RESTART;
	    npts_this_run = fcts_this_run * 3;
	    ipl->current_num_points = npts_this_run;
	    status = renderIndepTriangles(pd, do_retained);
	    break;
	}
	//
	// then, move to remaining section of tri list
	//
	if (i < npts) {
	    switch (current_flag & XGLI_PER_VERTEX_TRIANGLE_MASK) {
		// note: the increment on i was moved to the top of the loop 
	      case XGL_TRIANGLE_STRIP:
		XGLI_BUMP_PL_PTRS(*ipl, (npts_this_run-2));
		XGLI_BUMP_FL_PTRS(*ifl, fcts_this_run);
		//
		// skip 1 pt to get next flag 
		//
		XGLI_INCR(flag, Xgl_usgn32*, flag_step);
		//
		// take care of reversal of ccw flag when going from
		// star or restart to strip
		//
		use_ccw = !use_ccw; 
		break;
	      case XGL_TRIANGLE_STAR:
		XGLI_BUMP_PL_PTRS(*ipl, (npts_this_run-3));
		//
		// save 0th point of star embedded within pt list
		//
		XGLI_SAVE_PTRS(&saved_pl, ipl);
		XGLI_BUMP_PL_PTRS(*ipl, 1);
		XGLI_BUMP_FL_PTRS(*ifl, fcts_this_run);
		//
		// skip 1 pt to get next flag
		//
		XGLI_INCR(flag, Xgl_usgn32*, flag_step);
		//
		// take care of reversal of ccw flag when going from
		// star or restart to strip
		//
		if ((last_flag & XGLI_PER_VERTEX_TRIANGLE_MASK)
			== XGL_TRIANGLE_STRIP) { 
		    if (!(fcts_this_run % 2)) {
			use_ccw = !use_ccw; 
		    }
		}
		break;
	      default:	// XGL_TRIANGLE_RESTART
		XGLI_BUMP_PL_PTRS(*ipl, npts_this_run);
		XGLI_BUMP_FL_PTRS(*ifl, fcts_this_run);
		i += 2;	// skip 3 pts to get next flag (for indep tris)
		if (current_flag & XGL_FACE_IS_CCW)
		    use_ccw = TRUE;
		else
		    use_ccw = FALSE;
		XGLI_INCR(flag, Xgl_usgn32*, (3 * flag_step));
		break;
	    }
	}
    } while (i < npts);

    api_data->tlist_flags = orig_tlist_flags;
    pd->restoreLevel();

    return(0);
}


int XglSwpCtx3dDef::renderIndepTriangles(
    XglPrimData* pd, 
    Xgl_boolean  do_retained)
{
    const Xgli_surf_attr_3d	*front;
    XglLevel*		level0;
    XglLevel*		level1;
    Xgli_point_list*	ipl;		// Input point list
    Xgli_facet_list*	ifl;		// Input facet list
    Xgli_point_list*	opl;		// Output point list
    Xgli_facet_list*	ofl;		// Output facet list
    Xgli_point_list	saved_pl;
    Xgli_facet_list	saved_fl;
    Xgl_pt_f3d*		fnormals = NULL;
    Xgl_usgn32		i, npts;
    Xgl_usgn32		facet;
    Xgl_boolean		culling, dist, lighting, depth_cueing;
 
    Xgli_api_data*	api_data;

    Xgl_tlist_flags	orig_tlist_flags;

    TRACE("Swp::renderIndepTriangles");
 
    if (ctx->getModelClipPlaneNum()) {
 
        //
        // TODO: Independent Triangle model clipping
        //
        TRACE("Model clipping not yet implemented for tri lists!");
        return(1);      // return error status
    }
 
    pd->saveLevel();
    api_data = pd->getApiData();
    orig_tlist_flags = api_data->tlist_flags;
 
    //
    //  Get the API data - point and facet stuff.  This call causes the 1st
    //  level to be initialized, fairly cheaply since there is only ever
    //  one point list.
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
 
    //   
    //  See if normals are needed, and if so whether they've been provided.
    //   
    if ((culling || dist || lighting) && !(ifl->facet_type & XGL_F__NOR)) {
 
	Xgl_usgn32		ftype = (Xgl_usgn32) ifl->facet_type;
	Xgl_pt_f3d*		geom;
	Xgl_pt_f3d*		orig_geom;
	Xgl_usgn32		geom_step;
	Xgl_pt_f3d*		cur_fnormals;
	Xgl_usgn32		nfcts = npts / 3;
 
	cur_fnormals = fnormals = new Xgl_pt_f3d[nfcts];
	if (! fnormals) {
	    //  TODO: error - new failed
	    return(1);
	}

	//
	// get pointer to points
	//
	orig_geom = geom = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
	geom_step = ipl->geom_ptr.step_size;

	//
	// only do one facet at a time; set npts to 3
	//
	ipl->current_num_points = 3;

	//
	// loop through list computing normal for 1 facet at a time
	//
	for (i = 0; i < nfcts; i++) { 

	    if (! XgliUtComputeIndepTriFnPl(ctx->getSurfGeomNormal(), TRUE,
				     ipl, orig_tlist_flags, cur_fnormals)) {
		//  TODO: error - compute normals failed
		XGLI_DELETE_ARRAY(fnormals);
		return(1);
	    }

	    //
	    // move to next facet
	    //
	    cur_fnormals++;
	    XGLI_INCR(geom, Xgl_pt_f3d*, (3 * geom_step));
	}
 
	//
	//  Hook up the new normals into the input facet list.
	//
	ifl->facet_type = (Xgl_facet_type) (ftype | XGL_F__NOR);
	ifl->normal_ptr.base_ptr = (void*) fnormals;
	ifl->normal_ptr.step_size = sizeof(Xgl_pt_f3d);

	//
	// restore point list
	//
	ipl->current_num_points = npts;
	ipl->geom_ptr.base_ptr = (void*) orig_geom;
    }

    //
    //  Allocate a new level, copying the input pointers across.
    //
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevel();
 
    //
    //  Set up an output buffer to hold the xformed points.
    //
    opl = level1->getPointLists();
    ofl = level1->getFacetList();

    XGLI_SAVE_PTRS(&saved_pl, ipl);
    saved_fl.color_ptr   = ifl->color_ptr;
    saved_fl.normal_ptr  = ifl->normal_ptr;

    opl->orig_num_points = 3;
    opl->current_num_points = 3;
    api_data->tlist_flags |= XGL_TLIST_FLAG_TRI_STRIP;
 
    for (i = 0, facet = 0; i < npts; i += 3, facet++) {

	XGLI_COPY_BASE(opl->geom_ptr, saved_pl.geom_ptr, i);
	XGLI_COPY_BASE(opl->color_ptr, saved_pl.color_ptr, i);
	XGLI_COPY_BASE(opl->normal_ptr, saved_pl.normal_ptr, i);
	XGLI_COPY_BASE(ofl->color_ptr, saved_fl.color_ptr, facet);
	XGLI_COPY_BASE(ofl->normal_ptr, saved_fl.normal_ptr, facet);

	renderTriangleStar(pd, NULL, do_retained);
    }

    //
    // Restore everything
    //
    api_data->tlist_flags = orig_tlist_flags;
    XGLI_SAVE_PTRS(ipl, &saved_pl);
    ifl->color_ptr  = saved_fl.color_ptr;
    ifl->normal_ptr = saved_fl.normal_ptr;

    //
    //  Free up space allocated for facet normals.
    //
    if (fnormals) {
	XGLI_DELETE_ARRAY(fnormals);
	ifl->facet_type = (Xgl_facet_type) (ifl->facet_type & ~XGL_F__NOR);
	ifl->normal_ptr.base_ptr = (void*) NULL;
    }

    pd->restoreLevel();
    return(0);
}
 

int XglSwpCtx3dDef::renderTriangleStar(
    XglPrimData*	pd,
    Xgli_point_list*	orig_pl,	// original first pt of pt list
    Xgl_boolean		do_retained)
{
    const Xgli_surf_attr_3d	*front;
    const Xgli_surf_attr_3d	*use_attrs;
    XglLevel*		level0;
    XglLevel*		level1;
    Xgli_point_list*	ipl;		// Input point list
    Xgli_facet_list*	ifl;		// Input facet list
    Xgli_point_list*	opl;		// Output point list
    Xgli_facet_list*	ofl;		// Output facet list
    Xgli_point_list*	first_pl;
    Xgli_point_list	saved_pl;
    Xgli_point_list	saved_opl;
    Xgli_swp_tri_info*	ti;
    Xgli_swp_tri_info	orig_ti;
    Xgl_pt_f3d*		fnormals = NULL;
    Xgl_usgn32		i, j, npts;
    Xgl_usgn32		num_substrips, num_proc;
    Xgl_boolean		culling, dist, lighting, depth_cueing;
 
    Xgli_api_data*	api_data;
    Xgl_usgn32		pt_size;
    Xgl_tlist_flags	orig_tlist_flags;


    TRACE("Swp::renderTriangleStar");

    if (ctx->getModelClipPlaneNum()) {

	//
	// TODO: Tstar model clipping
	//
	TRACE("Model clipping not yet implemented for tri lists!");
	return(1);	// return error status
    }

    api_data = pd->getApiData();	// needed to get pt_size below
    orig_tlist_flags = api_data->tlist_flags;
    pt_size = (api_data->point_data).pt_size;

    pd->saveLevel();

    //
    //  Get the API data - point and facet stuff.  This call causes the 1st
    //  level to be initialized, fairly cheaply since there is only ever
    //  one point list.
    //
    level0 = pd->getCurrentLevelData();
    ipl = level0->getPointLists();
    ifl = level0->getFacetList();

    //
    // save first point of this point list
    //
    XGLI_SAVE_PTRS(&saved_pl, ipl);

    //
    // if this point list is a sublist from a per-vertex triangle list
    // then use orig first point instead
    //
    if (orig_pl)
	first_pl = orig_pl;
    else
	first_pl = &saved_pl;

    npts = ipl->current_num_points;
 
    culling = ctx->getSurfFaceCull() != XGL_CULL_OFF;
    dist = ctx->getSurfFaceDistinguish();
    front = ctx->getSurfFrontAttr3d();
    lighting = XGLI_DO_LIGHTING(front);
    depth_cueing = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;
 
    //   
    //  See if normals are needed, and if so whether they've been provided.
    //   
    if ((culling || dist || lighting) && !(ifl->facet_type & XGL_F__NOR)) {
 
	Xgl_usgn32	f = (Xgl_usgn32) ifl->facet_type;
 
	fnormals = new Xgl_pt_f3d[npts - 2];
	if (! fnormals) {
	    //  TODO: error - new failed
	    return(1);
	}

	if (! XgliUtComputeTstarFnPl(ctx->getSurfGeomNormal(), TRUE,
				     ipl, orig_tlist_flags, fnormals)) {
	    //  TODO: error - compute normals failed
	    XGLI_DELETE_ARRAY(fnormals);
	    return(1);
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
		return(1);
	    }
	    allocated_ti = required;
	}
	ti = cached_ti;
 
	num_substrips = faceCullTstar(ctx, viewGrpItf, &orig_ti, ti);
 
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
    //  Start a second level.
    //
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevel();

    //
    //  Set up an output buffer to hold the xformed points.
    //
    opl = level1->getPointLists();
    ofl = level1->getFacetList();
    opl->geom_ptr.step_size = sizeof(Xgl_pt_f3d);

    //
    //  Loop on the sub-strips that may have been introduced by culling
    //
    for (i = 0; i < num_substrips; i++, ti++) {

	Xgl_usgn32	pts_left, npts;
	int		clip_status;

	pts_left = ti->pl.current_num_points;


	for (;;) {

	    npts = XGLI_MIN(pts_left, XGLI_BLOCK_SIZE);

	    ti->pl.current_num_points = npts;
	    opl->geom_ptr.base_ptr = out_pts;
	    opl->color_ptr = ti->pl.color_ptr;
	    opl->pt_type = ipl->pt_type;
	    opl->current_num_points = 0;
	    opl->iflags = 0;
	    XGLI_SAVE_PTRS (&saved_opl, opl);

	    clip_status = transformTstar3d(&ti->pl, first_pl, opl);

	    num_proc = npts - ti->pl.current_num_points - 2;

	    if (clip_status != XGLI_OUTSIDE) {
		if (opl->current_num_points) {

		    Xgl_usgn32	ns;

		    if ((dist || lighting) && ! culling)
		        ns = faceDistTstar(num_proc, ctx, viewGrpItf,
						di, &ti->pl, &ti->fl);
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
				Xgl_usgn32	n = di[j].start;

			        XGLI_BUMP_PTRS(tmp_pl, tmp_fl, step);
				XGLI_BUMP_PTRS(*opl, *ofl, step);

				//
				// Copy 1st point in tri star to first
				// position in output point list (must
				// copy the first point to keep the point
				// data contiguous in a sub-star)
                                //   
				XGLI_COPY_ENTIRE_POINT(opl, &saved_opl);
			    }
			    step = di[j].num;

			    if (do_lighting) {
			        tmp_pl.current_num_points = np;
				lightTstar(use_attrs, di[j].surf->front,
					&tmp_pl, first_pl, &tmp_fl, opl, ofl);
			    }

			    opl->current_num_points = np;

			    if (depth_cueing)
				xgli_swp_depth_cue_tlist(ctx, viewGrpItf,
					use_attrs, opl, ofl, opl);
			    level1->setFaceAttrs((void*) use_attrs);
			    level1->unsetRenderFlags(XGLI_RENDER_FLAG_TRI_MASK);
			    level1->setRenderFlags(XGLI_RENDER_FLAG_TRI_STAR);
		            itfMgr->li2TriangleList(pd, FALSE, do_retained);
			}
		    } else {	// (!dist && !lighting)
			if (depth_cueing)
			    xgli_swp_depth_cue_tlist(ctx, viewGrpItf,
					use_attrs, opl, ofl, opl);
			level1->setFaceAttrs((void*) front);
			level1->unsetRenderFlags(XGLI_RENDER_FLAG_TRI_MASK);
			level1->setRenderFlags(XGLI_RENDER_FLAG_TRI_STAR);
		        itfMgr->li2TriangleList(pd, FALSE, do_retained);
		    }
		}		// if (opl->current_num_points)...

		if (clip_status == XGLI_CLIPPED) {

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
		    //  If flags are given, xlate from tristar to pgon format
		    //
		    if (ipl->pt_type & XGL__FLG)
			xgli_swp_cvt_tstar_edges(&cpl, first_pl);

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
			lightTstar(use_attrs, surf_attrs->front,
					&cpl, first_pl, &cfl, opl, ofl);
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

		    clipTstar(&cpl, first_pl, opl);

		    if (depth_cueing)
			xgli_swp_depth_cue_tlist(ctx, viewGrpItf,
			    use_attrs, opl, ofl, opl);

		    level1->setFaceAttrs((void*) use_attrs);
		    itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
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
    return(0);
}



int XglSwpCtx3dDef::transformTstar3d(
    Xgli_point_list*    ipl,
    Xgli_point_list*    saved_pl,
    Xgli_point_list*    opl)
{
    Xgl_matrix_f3d*     m;
    Xgl_pt_f3d*         sp = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
    Xgl_pt_f3d*         first_sp = (Xgl_pt_f3d*) saved_pl->geom_ptr.base_ptr;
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
    Xgl_boolean         use_w = (Xgl_boolean)(ipl->pt_type & XGL__HOM);
 
    TRACE("Swp:transformTstar3d");
 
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
        XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)first_sp), x1, y1, z1, w1);
    } else {
        XGLI_TRANSFORM_MC3_TO_CC(first_sp, x1, y1, z1, w1);
    }
    XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
    XGLI_INCR(sp, Xgl_pt_f3d*, step);

    if (cc1) {	// first point is outside
	flag = XGLI_OUTSIDE;
	acc = cc1;
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
	    } else {
		XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
	    }
	    XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);

	    if ((acc &= cc1) == 0) {	// loop until you find an inside pt
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}
    } else {	// first point is inside
	flag = XGLI_INSIDE;
	XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
	for (i = 1; i < npts; i++) {
	    if (use_w) {
		XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
	    } else {
		XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
	    }
	    XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);

	    if (cc1) {	// loop until you find a point that is outside
		flag = XGLI_CLIPPED;
		break;
	    }
	    XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);	// opl
	    XGLI_INCR(sp, Xgl_pt_f3d*, step);
	}

	//
	//  Record the number of points that were written out
	//
	if (flag == XGLI_CLIPPED) {
	    if (i > 2)
		opl->current_num_points = i;	// num pts processed
	} else
	    opl->current_num_points = npts;
    }

    //
    //  Record the number of points that were processed.
    //
    if (i > 2)
	ipl->current_num_points = npts - i;	// num pts left

    return(flag);
}


//
//  faceCullTstar:
//	This function performs MC face culling on a star, or block of points
//	from a star.  The input is the initial level (level0) from which the
//	list of facet normals (and points if the projection is perspective)
//	is taken.  The output is a list of pointers to the start of non-culled
//	substar.  The return value is the number of such sub-strips.
//

Xgl_usgn32  XglSwpCtx3dDef::faceCullTstar(
    XglContext3d*       ctx,
    XglViewGrp3dItf*    viewGrpItf,
    Xgli_swp_tri_info*  ti_in,
    Xgli_swp_tri_info*  ti_out)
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

    TRACE("faceCullTstar");

    front = ctx->getSurfFrontAttr3d();
    back = ctx->getSurfBackAttr3d();
    nfacets = ti_in->pl.current_num_points - 2;

    //
    //  See what face we're supposed to keep.
    //
    keep = ctx->getSurfFaceCull() == XGL_CULL_BACK ? front : back;

    if (persp) {

	//
	//  If perspective projection, then set up pointer/offset to the
	//  geometry, since we'll need points to establish the eye vectors.
	//
	geom = (Xgl_pt_f3d*) ti_in->pl.geom_ptr.base_ptr;
	geom_step = ti_in->pl.geom_ptr.step_size;
	//
	//  Skip past 1st pt because this is a tstar
	//
	XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    } else {

	//
	//  If the projection is parallel, then just copy out the eye into
	//  fp registers, since it's already a vector.
	//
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
    if (persp)
	XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);

    //
    //  See if we're supposed to keep this first facet.  If so, then start
    //	the first sub-star.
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
	    //	This face is different from the last one, so it ends the
	    //	current star.  If this star is to be kept (ie. not culled)
	    //	then store the number of facets we found.  If it was culled
	    //	then start a new sub-star.
	    //	Note that the number stored is the number of points, rather
	    //	than the number of facets.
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
	if (persp)
	    XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    }

    //
    //  Close off the last sub-strip, if it isn't being culled.
    //
    if (current == keep)
	ti_out->pl.current_num_points = nfacets - start + 2;

    return(nstrips);
}


Xgl_usgn32  XglSwpCtx3dDef::faceDistTstar(
    Xgl_usgn32		nfacets,
    XglContext3d*	ctx,
    XglViewGrp3dItf*	viewGrpItf,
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

    TRACE("faceDistTstar");

    front = ctx->getSurfFrontAttr3d();
    back = ctx->getSurfBackAttr3d();

    if (persp) {
	geom = (Xgl_pt_f3d*) ipl->geom_ptr.base_ptr;
	geom_step = ipl->geom_ptr.step_size;
	//
	//  Skip past 1st pt because this is a tstar
	//
	XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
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
    if (persp)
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
	if (persp)
	    XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    }

    //
    //  Finish off the last sub-strip.
    //
    di->num = nfacets - di->start;

    return(nstrips);
}


void XglSwpCtx3dDef::lightTstar(
   const Xgli_surf_attr_3d*  surf,
   Xgl_boolean         front_flag,
   Xgli_point_list*    ipl,
   Xgli_point_list*    saved_pl,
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

    TRACE("Swp::lightTstar");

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
	//  Skip past 0th pt because this is a tstar
	//  and it's shared by all facets.
	//
	XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);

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
	opl->iflags |= COLORS_ALLOCATED;

	color_out_ptr = out_cols;

	//
	//  Color in the facet no longer used.
	//
	ofl->facet_type = (Xgl_facet_type)(f & ~XGL_F__CLR);

	//
	// light first vertex
	//
	(*fcn)(ctx, viewGrpItf, color_in_ptr, normal_in_ptr,
	       (Xgl_pt_f3d*)(saved_pl->geom_ptr.base_ptr), surf,
	       front_flag, color_out_ptr);
	XGLI_INCR(geom_ptr, Xgl_pt_f3d*, geom_step);
	XGLI_INCR(normal_in_ptr, Xgl_pt_f3d*, normal_in_step);
	if (color_in_step)
	    XGLI_INCR(color_in_ptr, Xgl_color*, color_in_step);
	color_out_ptr++;

	//
	// then light the rest of them
	//
	for (i = 1; i < n; i++) {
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


#define USE_VERTEX_COLOR        0x01
#define USE_FACET_COLOR         0x02
#define USE_CONTEXT_COLOR       0x04
#define DEPTH_CUE_PER_VERTEX    0x08


static void xgli_swp_depth_cue_tlist(
    XglContext3d*       ctx,
    XglViewGrp3dItf*    view_grp,
    const Xgli_surf_attr_3d*   surf,
    Xgli_point_list*    ipl,
    Xgli_facet_list*    ifl,
    Xgli_point_list*    opl)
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
	    color_out_ptr = dcue_cols;
	    opl->color_ptr.base_ptr = (void*) dcue_cols;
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


//
// convert tstar vertex edge flags into polygon vertex edge flags
//
static void xgli_swp_cvt_tstar_edges(
    Xgli_point_list*    pl,
    Xgli_point_list*    saved_pl)
{
    Xgl_usgn32*  first_flag_ptr = (Xgl_usgn32*) saved_pl->flag_ptr.base_ptr;
    Xgl_usgn32*  flag_ptr       = (Xgl_usgn32*) pl->flag_ptr.base_ptr;

    //
    // skip past first point (because it may not be valid)...
    // real first point is in saved_pl
    //
    XGLI_INCR(flag_ptr, Xgl_usgn32*, pl->flag_ptr.step_size);

    //
    // get flags for pts 1 and 2
    //
    clip_flags[1] = *flag_ptr;
    XGLI_INCR(flag_ptr, Xgl_usgn32*, pl->flag_ptr.step_size);
    clip_flags[2] = *flag_ptr & ~XGL_DRAW_PREV_EDGE;

    //
    // calculate flag for pt 0 that corresponds to double flag at pt 2
    //
    clip_flags[0] =
        (*flag_ptr & (XGL_DRAW_PREV_EDGE | XGL_PREV_EDGE_IS_INTERNAL)) >> 1;

    //
    // store new flag
    //
    saved_pl->flag_ptr.base_ptr = &clip_flags;
    saved_pl->flag_ptr.step_size = sizeof(Xgl_usgn32);
}

