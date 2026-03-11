/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs3dLi1Tstrip.cc 1.9     92/10/23 SMI"

#include "xgli/Context3d.h"
#include "xgli/PrimData.h"
#include "xgli/Utils3d.h"
#include "xgli/utils.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"


#define XGLI_GS_BUMP_PTRS(n)	{	\
    if (n) {				\
	XGLI_INCR(ti.pts, Xgl_pt_f3d*, (n)*ti.pt_size);	\
	XGLI_INCR(ti.vcolors, Xgl_color*, (n)*ti.pt_size);	\
	XGLI_INCR(ti.vnormals, Xgl_pt_f3d*, (n)*ti.pt_size);	\
	XGLI_INCR(ti.fcolors, Xgl_color*, (n)*ti.facet_size);	\
	XGLI_INCR(ti.fnormals, Xgl_pt_f3d*, (n)*ti.fnormal_step); \
    }		\
}

struct Xgli_gs_tri_info {
    Xgl_usgn32		num;		// # of triangles in strip
    Xgl_pt_f3d*		pts;		// ptr to x,y,z
    Xgl_color*		vcolors;	// ptr to vertex colors
    Xgl_pt_f3d*		vnormals;	// ptr to vertex normals
    Xgl_color*		fcolors;	// ptr to facet colors
    Xgl_pt_f3d*		fnormals;	// ptr to facet normals
    Xgl_usgn32		pt_size;	// step-size for geometry
    Xgl_usgn32		facet_size;	// step-size for facet info
    Xgl_usgn32		fnormal_step;	// step-size for facet normals
};

struct Xgli_substrip {
    Xgl_usgn32			num;
    Xgl_usgn32			start;
    const Xgli_surf_attr_3d*	surf;
};

extern Xgl_usgn32 xgli_gs_determine_color(
	Xgl_surf_illumination, Xgl_pt_type, Xgl_facet_type);

extern Xgl_boolean surfGroupChanged(Gpsi_ctx_cache*, const Xgli_surf_attr_3d*,
                                    XglUpdateTable3d&);

static void xgli_gs_render_solid_tstrip(
    XglContext3d*	ctx,
    Gpsi_dev_info*	dp,
    Gpsi_ctx_cache*	cache,
    Xgl_usgn32		use_flags,
    Xgl_usgn32		gs_pt_size,
    Xgl_usgn32		gp_cmd,
    Xgli_gs_tri_info*	ti);

static Xgl_pt_f3d	fake_data = {0.0, 0.0, 0.0};


//
//  XGLI_GPSI_PUT_COLOR:
//	Send down a color, without the GP_SET_COLOR command.  This is suitable
//	for sending down vertex and facet colors for tristrips.
//

#define XGLI_GPSI_PUT_COLOR(dp, sp, c)	{	\
    if (dp->is24bit) {				\
	XGLI_GS_GPSI_PUT_3F(sp, c);		\
    } else {					\
\
	Xgl_usgn32	i;			\
\
	dp->cmap->getColorMapper()(dp->cmap, (Xgl_color*)c, &i, TRUE);	\
	i = i | (i << 8) | (i << 16);		\
	GP1_PUT_I(sp, i);			\
    }						\
}

#define XGLI_DO_LIGHTING(i)	\
    ((i) == XGL_ILLUM_PER_FACET || (i) == XGL_ILLUM_PER_VERTEX)

#define XGLI_GPSI_GET_POINT_SIZE(use_flags, gs_pt_size, gp_cmd) {	\
    gs_pt_size = sizeof(Xgl_pt_f3d);				\
    gp_cmd = GP2_XF_TRISTRIP_FLT_3D_RGB;			\
    if (use_flags & XGLI_GS_USE_VERTEX_NORMALS) {		\
	gs_pt_size += sizeof(Xgl_pt_f3d);			\
	gp_cmd |= GP2_VERTEX_NORMALS;				\
    }								\
    if (use_flags & (XGLI_GS_USE_VERTEX_COLORS|XGLI_GS_USE_FACET_COLOR)) { \
	if (gpsiDevInfo->is24bit) {				\
	    gs_pt_size += 3*sizeof(float);			\
	    gp_cmd |= GP2_RGB_COLOR_TRIPLE;			\
	} else {						\
	    gs_pt_size += sizeof(int);				\
	    gp_cmd |= GP2_RGB_COLOR_PACK;			\
	}							\
	if (use_flags & XGLI_GS_USE_FACET_COLOR)		\
	    gp_cmd |= GP3_FACET_COLORS;				\
    }								\
    if (use_flags & XGLI_GS_USE_FACET_NORMAL) {			\
	gs_pt_size += sizeof(Xgl_pt_f3d);			\
	gp_cmd |= GP2_FACET_NORMALS;				\
    }								\
}

//
//  dot product of two vectors (Xgl_pt_f3d*)'s
//
#define XGLI_DOT_PRODUCT(a, b) ((a)->x*(b)->x + (a)->y*(b)->y + (a)->z*(b)->z)

//
//  Is this normal front or back facing?
//
#define XGLI_FACE_PROCESS(norm, pt, flag) {     \
    if (persp) {                        \
        ev.x = pt->x - eye.x;           \
        ev.y = pt->y - eye.y;           \
        ev.z = pt->z - eye.z;           \
    }                                   \
    flag = (XGLI_DOT_PRODUCT(norm, &ev) < 0.0); \
}


static Xgl_usgn32 xgli_gs_cull_tstrip(
    XglContext3d*		ctx,
    XglViewGrp3dItf*		viewGrpItf,
    Xgli_gs_tri_info*		ti,
    Xgli_substrip*		di)
{
    const Xgl_pt_d3d&           eye = viewGrpItf->getEyeMc();
    const Xgli_surf_attr_3d     *front, *back;
    const Xgli_surf_attr_3d     *facing, *current, *keep;
    Xgl_boolean                 persp = ! viewGrpItf->getParallelProj();
    Xgl_boolean                 flag;
    Xgl_pt_f3d                  ev;
    Xgl_pt_f3d                  *geom, *fnorms;
    Xgl_usgn32                  geom_step, fnorm_step;
    Xgl_usgn32                  nfacets, nstrips;
    Xgl_usgn32                  i;

    front = ctx->getSurfFrontAttr3d();
    back = ctx->getSurfBackAttr3d();
    nfacets = ti->num - 2;

    //
    //  See what face we're supposed to keep.
    //
    keep = ctx->getSurfFaceCull() == XGL_CULL_BACK ? front : back;

    if (persp) {
        geom = (Xgl_pt_f3d*) ti->pts;
        geom_step = ti->pt_size;
    } else {
        ev.x = eye.x;
        ev.y = eye.y;
        ev.z = eye.z;
    }

    fnorms = ti->fnormals;
    fnorm_step = ti->fnormal_step;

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
        di->start = 0;
        di->surf = keep;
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
                di->num = i - di->start + 2;
                di++;
            } else {
                di->start = i;
                di->surf = keep;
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
        di->num = nfacets - di->start + 2;
 
    return(nstrips);
}


static Xgl_usgn32 xgli_gs_dist_tstrip(
    XglContext3d*		ctx,
    XglViewGrp3dItf*		viewGrpItf,
    Xgli_gs_tri_info*		ti,
    Xgli_substrip*		di)
{
    const Xgl_pt_d3d&           eye = viewGrpItf->getEyeMc();
    const Xgli_surf_attr_3d     *front, *back;
    const Xgli_surf_attr_3d     *facing;
    Xgl_boolean                 persp = ! viewGrpItf->getParallelProj();
    Xgl_boolean                 flag;
    Xgl_pt_f3d                  ev;
    Xgl_pt_f3d                  *geom, *fnorms;
    Xgl_usgn32                  geom_step, fnorm_step;
    Xgl_usgn32                  nfacets, nstrips;
    Xgl_usgn32                  i;

    front = ctx->getSurfFrontAttr3d();
    back = ctx->getSurfBackAttr3d();
    nfacets = ti->num - 2;

    if (persp) {
        geom = (Xgl_pt_f3d*) ti->pts;
        geom_step = ti->pt_size;
    } else {
        ev.x = eye.x;
        ev.y = eye.y;
        ev.z = eye.z;
    }

    fnorms = ti->fnormals;
    fnorm_step = ti->fnormal_step;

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

    //
    //  Loop over the remaining facets.
    //
    for (i = 1; i < nfacets; i++) {
        XGLI_FACE_PROCESS(fnorms, geom, flag);
        facing = flag ? front : back;
        if (facing != di->surf) {
	    di->num = i - di->start + 2;
	    di++;
	    di->start = i;
	    di->surf = facing; 
	    nstrips++;
	}
        XGLI_INCR(fnorms, Xgl_pt_f3d*, fnorm_step);
        XGLI_INCR(geom, Xgl_pt_f3d*, geom_step);
    }
       
    //
    //  Close off the last sub-strip.
    //
    di->num = nfacets - di->start + 2;
 
    return(nstrips);
}



int 
XglDpCtx3dGs::li1TriangleStrip(
    XglPrimData*	pd)
{
    Xgli_gs_tri_info    	ti;
    Xgli_api_data*		api_data;
    Xgli_api_point_data*	pt_data;
    Xgli_api_facet_data*	facet_data;
    Xgl_pt_list*		pl;
    Xgl_facet_list*		fl;
    Xgl_pt_f3d*			normal_ptr = NULL;
    Xgl_usgn32			use_flags, gs_pt_size;
    Xgl_usgn32			gp_cmd, npts, num_ts, i;
    Xgl_boolean			culling, dist, front_lighting;
    const Xgli_surf_attr_3d	*front_attrs, *back_attrs, *attrs;
    const Xgli_surf_face_attr_3d	*front_illum, *back_illum;
    Xgli_substrip		di[100];
    Xgl_usgn32			last, step;

    updateChangedAttrs3d(&XglDpCtx3dGs::handlePgonChanges,
                         XGLI_GS_USE_VIEW_MC_TO_CC);
    if (cache->no_accel_surf)
        return(0);

    api_data = pd->getApiData();
    pt_data  = &api_data->point_data;
    pl =       pt_data->pt_lists;
    facet_data  = &api_data->facet_data;
    fl =       facet_data->facet_list;

    if (pl->num_pts < 3)
	return(1);

    if (pl->pt_type & XGL__HOM)
	return(0);

    culling = ctx->getSurfFaceCull() != XGL_CULL_OFF;
    dist = ctx->getSurfFaceDistinguish();

    ti.num = npts = pl->num_pts;
    ti.pts = pl->pts.f3d;
    ti.pt_size = pt_data->pt_size;
    ti.facet_size = facet_data->facet_size;

    if (pl->pt_type & XGL__NOR)
	ti.vnormals = (Xgl_pt_f3d*)XGLI_OFFSET(
				pl->pts.f3d, pt_data->normal_offset);

    if (pl->pt_type & XGL__CLR)
	ti.vcolors = (Xgl_color*)XGLI_OFFSET(
				pl->pts.f3d, pt_data->color_offset);

    if (fl->facet_type & XGL_F__NOR) {
	ti.fnormals = (Xgl_pt_f3d*)XGLI_OFFSET(
			fl->facets.color_facets, facet_data->normal_offset);
	ti.fnormal_step = facet_data->facet_size;
    }

    if (fl->facet_type & XGL_F__CLR)
	ti.fcolors = (Xgl_color*)XGLI_OFFSET(
			fl->facets.color_facets, facet_data->color_offset);

    front_attrs = ctx->getSurfFrontAttr3d();
    front_illum = front_attrs->illum_attrs;
    front_lighting = XGLI_DO_LIGHTING(front_illum->illumination);

    back_attrs = ctx->getSurfFrontAttr3d();
    back_illum = front_attrs->illum_attrs;

    //
    //  See if facet normals are going to be needed.  If none are provided
    //  then we're going to have to calculate our own.
    //
    if ((culling || dist || front_lighting) &&
				 !(fl->facet_type & XGL_F__NOR)) {
	if ((normal_ptr = new Xgl_pt_f3d[npts-2]) == NULL) {
            //  TODO: error
            printf("GS::li1TriangleStrip: malloc failed\n");
            return(1);
        }
        if (! XgliUtComputeTstripFn(ctx->getSurfGeomNormal(), TRUE,
                                    api_data, normal_ptr)) {
            // TODO: error
            printf("Swp::li1TriangleStrip: compute normals failed\n");
            XGLI_DELETE_ARRAY(normal_ptr);
            return(1);
        }
	ti.fnormals = normal_ptr;
	ti.fnormal_step = sizeof(Xgl_pt_f3d);
    }

    if (culling) {

	num_ts = xgli_gs_cull_tstrip(ctx, viewGrpItf, &ti, di);
	if (num_ts == 0)
	    goto done;

	if (dist)
	    attrs = di[0].surf;
	else
	    attrs = front_attrs;

	use_flags = xgli_gs_determine_color(attrs->illum_attrs->illumination,
					 pl->pt_type, fl->facet_type);
	XGLI_GPSI_GET_POINT_SIZE(use_flags, gs_pt_size, gp_cmd);
	if (surfGroupChanged(cache, attrs, udTable))
	    updateSurfFaceAttrs3d(attrs);

	last = 0;
	for (i = 0; i < num_ts; i++) {
	    step = di[i].start - last;
	    XGLI_GS_BUMP_PTRS(step);
	    ti.num = di[i].num;
	    xgli_gs_render_solid_tstrip(ctx, gpsiDevInfo, cache,
				use_flags, gs_pt_size, gp_cmd, &ti);
	    last = di[i].start;
	}
    } else if (dist) {

	Xgl_usgn32	front_use_flags, front_gs_pt_size, front_gp_cmd;
	Xgl_usgn32	back_use_flags, back_gs_pt_size, back_gp_cmd;

	num_ts = xgli_gs_dist_tstrip(ctx, viewGrpItf, &ti, di);

	front_use_flags = xgli_gs_determine_color(front_illum->illumination,
		    				pl->pt_type, fl->facet_type);
	back_use_flags = xgli_gs_determine_color(back_illum->illumination,
		    				pl->pt_type, fl->facet_type);
	XGLI_GPSI_GET_POINT_SIZE(front_use_flags,
				 	     front_gs_pt_size, front_gp_cmd);
	XGLI_GPSI_GET_POINT_SIZE(back_use_flags, back_gs_pt_size, back_gp_cmd);

	step = 0;
	for (i = 0; i < num_ts; i++) {
	    XGLI_GS_BUMP_PTRS(step);
	    ti.num = di[i].num;
	    attrs = di[i].surf;
	    updateSurfFaceAttrs3d(attrs);
	    if (attrs->front)
	        xgli_gs_render_solid_tstrip(ctx, gpsiDevInfo, cache,
			front_use_flags, front_gs_pt_size, front_gp_cmd, &ti);
	    else
	        xgli_gs_render_solid_tstrip(ctx, gpsiDevInfo, cache,
			back_use_flags, back_gs_pt_size, back_gp_cmd, &ti);
	    step = di[i].num - 2;
	}
    } else {
        use_flags = xgli_gs_determine_color(front_illum->illumination,
					pl->pt_type, fl->facet_type);
	XGLI_GPSI_GET_POINT_SIZE(use_flags, gs_pt_size, gp_cmd);

	if (surfGroupChanged(cache, front_attrs, udTable))
	    updateSurfFaceAttrs3d(front_attrs);

	xgli_gs_render_solid_tstrip(ctx, gpsiDevInfo, cache,
				use_flags, gs_pt_size, gp_cmd, &ti);
    }

    //
    //  Post if mode is asap.
    //
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
	xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);
	
    //
    //  Free calculated normal data
    //
done:
    if (normal_ptr)
	XGLI_DELETE_ARRAY(normal_ptr);

    return(1);
}


static void xgli_gs_render_solid_tstrip(
    XglContext3d*	ctx,
    Gpsi_dev_info*	dp,
    Gpsi_ctx_cache*	cache,
    Xgl_usgn32		use_flags,
    Xgl_usgn32		gs_pt_size,
    Xgl_usgn32		gp_cmd,
    Xgli_gs_tri_info*	ti)
{
    Xgl_pt_f3d*		pts;
    Xgl_pt_f3d*		fnormals;
    Xgl_pt_f3d*		vnormals;
    Xgl_color*		fcolors;
    Xgl_color*		vcolors;
    Shmem_t*		sp;
    Xgl_usgn32		n, npts;
    Xgl_usgn32		pts_left, space_left;

    //
    //  Is there room in the current buffer for this tristrip?
    //  Even if the strip is too big for an entire buffer, this is okay
    //  since we'll have to post sooner or later.
    //
    n = ti->num * gs_pt_size + 2*sizeof(Shmem_t);
    if (dp->bytes_left < n)
	xgli_gs_gpsi_post_buf(dp, FREE_BLOCKS);

    pts_left = ti->num;

    pts = ti->pts;
    fnormals = ti->fnormals;
    fcolors = ti->fcolors;
    vnormals = ti->vnormals;
    vcolors = ti->vcolors;

    n = 0;
    for (;;) {
	space_left = (dp->bytes_left - 2*sizeof(Shmem_t)) / gs_pt_size;
	sp = dp->current_ptr;

	//
	//  See how many triangles we can send down.
	//
	npts = XGLI_MIN(space_left, pts_left);
	pts_left -= npts;
	*sp++ = (Shmem_t) gp_cmd;
	*sp++ = (Shmem_t) npts;

	while (npts--) {
	    XGLI_GS_GPSI_PUT_3F(sp, pts);
	    XGLI_INCR(pts, Xgl_pt_f3d*, ti->pt_size);

	    if (use_flags & XGLI_GS_USE_VERTEX_COLORS) {
		XGLI_GPSI_PUT_COLOR(dp, sp, vcolors);
		XGLI_INCR(vcolors, Xgl_color*, ti->pt_size);
	    } else if (use_flags & XGLI_GS_USE_FACET_COLOR) {

		//
		//  There are (n-2) facet colors for n pts, so send down
		//  a fake value for the last 2 points.
		//
		if (npts > 1) {
		    XGLI_GPSI_PUT_COLOR(dp, sp, fcolors);
		    XGLI_INCR(fcolors, Xgl_color*, ti->facet_size);
		} else {
		    if (dp->is24bit) {
		        XGLI_GS_GPSI_PUT_3F(sp, &fake_data);
		    } else {
			GP1_PUT_I(sp, n);
		    }
		}
	    }

	    if (use_flags & XGLI_GS_USE_VERTEX_NORMALS) {
		XGLI_GS_GPSI_PUT_3F(sp, vnormals);
		XGLI_INCR(vnormals, Xgl_pt_f3d*, ti->pt_size);
	    }

	    if (use_flags & XGLI_GS_USE_FACET_NORMAL) {

		//
		//  As above, with vertex colors, facet normals only are
		//  valid for the first n-2 points.
		//
		if (npts > 1) {
		    XGLI_GS_GPSI_PUT_3F(sp, fnormals);
		    XGLI_INCR(fnormals, Xgl_pt_f3d*, ti->fnormal_step);
		} else {
		    XGLI_GS_GPSI_PUT_3F(sp, &fake_data);
		}
	    }
	}

	//
	//  If there are any points left over, then post the buffer and
	//  get a new one to continue with.  The geometry pointers have
	//  to be decremented by 2 to start at the beginning of the last
	//  triangle.
	//
	if (pts_left) {
	    dp->current_ptr = sp;
	    xgli_gs_gpsi_post_buf(dp, FREE_BLOCKS);
	    XGLI_DECR(pts, Xgl_pt_f3d*, ti->pt_size*2);
	    XGLI_DECR(vnormals, Xgl_pt_f3d*, ti->pt_size*2);
	    XGLI_DECR(vcolors, Xgl_color*, ti->pt_size*2);
	    pts_left += 2;
	} else
	    break;
    }

    //
    //  Update the bytes-left counter, and reset the buffer pointer.
    //
    dp->bytes_left -= (sp - dp->current_ptr)*sizeof(Shmem_t);
    dp->current_ptr = sp;
}
