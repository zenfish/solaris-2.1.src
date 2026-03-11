/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dPick.cc	1.11	92/10/27 SMI"	/* SOURCE	*/

#include "xgli/Context3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewGrp3dItf.h"
#include "SwpCtx3dDef.h"
#include "SwpUtils.h"


#define XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z) {	\
    cc =  (int)(x < xmin);	\
    cc |= (int)(x > xmax) << 1;	\
    cc |= (int)(y < ymin) << 2;	\
    cc |= (int)(y > ymax) << 3;	\
    cc |= (int)(z < zmin) << 4;	\
    cc |= (int)(z > zmax) << 5;	\
}

#define XGLI_PICK_CLIP_X(xx, yy, zz, b)	{	\
    x = b;		\
    t = (x - xx) / dx;	\
    y = yy + t*dy;	\
    z = zz + t*dz;	\
}

#define XGLI_PICK_CLIP_Y(xx, yy, zz, b)	{	\
    y = b;		\
    t = (y - yy) / dy;	\
    x = xx + t*dx;	\
    z = zz + t*dz;	\
}

#define XGLI_PICK_CLIP_Z(xx, yy, zz, b)	{	\
    z = b;		\
    t = (z - zz) / dz;	\
    x = xx + t*dx;	\
    y = yy + t*dy;	\
}

#define XGLI_PICK_CLIP_POINT(cc, xx, yy, zz) {   \
\
    if (cc & XGLI_CLIP_LEFT) {                  \
        XGLI_PICK_CLIP_X(xx, yy, zz, xmin);	\
        XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);       \
    } else if (cc & XGLI_CLIP_RIGHT) {		\
        XGLI_PICK_CLIP_X(xx, yy, zz, xmax);	\
        XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);       \
    }						\
    if (cc & XGLI_CLIP_TOP) {                  \
        XGLI_PICK_CLIP_Y(xx, yy, zz, ymin);	\
        XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);       \
    } else if (cc & XGLI_CLIP_BOTTOM) {		\
        XGLI_PICK_CLIP_Y(xx, yy, zz, ymax);	\
        XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);       \
    }						\
    if (cc & XGLI_CLIP_HITHER) {                  \
        XGLI_PICK_CLIP_Z(xx, yy, zz, zmin);	\
        XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);       \
    } else if (cc & XGLI_CLIP_YON) {		\
        XGLI_PICK_CLIP_Z(xx, yy, zz, zmax);	\
        XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);       \
    }						\
}


int XglSwpCtx3dDef::pickMarker(
    Xgli_point_list*	pl)
{
    const Xgl_bounds_d3d&  aperture = ctx->getPickAperture();
    const Xgl_bounds_d3d&  bounds = viewGrpItf->getVclipBoundsDc();
    Xgl_pt_f3d*		pts;
    float		xmin, xmax;
    float		ymin, ymax;
    float		zmin, zmax;
    float		x, y, z;
    Xgl_usgn32		cc, i, num_pts, step_size;

    //
    //  read the pick aperture into fp regs.
    //
    xmin = aperture.xmin;
    xmax = aperture.xmax;
    ymin = aperture.ymin;
    ymax = aperture.ymax;
    zmin = aperture.zmin;
    zmax = aperture.zmax;

    //
    //  Loop through all the points in the list until a pick hit
    //  is found, or the list is emptied.
    //
    num_pts = pl->current_num_points;
    pts = (Xgl_pt_f3d*) pl->geom_ptr.base_ptr;
    step_size = pl->geom_ptr.step_size;

    for (i = 0; i < num_pts; i++) {
	x = pts->x;
	y = pts->y;
	z = pts->z;
	XGLI_CALC_PICK_OUTCODE_3D(cc, x, y, z);

	//
	//  If a point is inside the aperture, then record it and exit.
	//
	if (cc == 0) {
	    ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
	    return(1);
	}
	XGLI_INCR(pts, Xgl_pt_f3d*, step_size);
    }

    return(0);
}



int XglSwpCtx3dDef::pickPolyline(
    Xgli_point_list*	pl,
    Xgl_boolean		close_flag)
{
    const Xgl_bounds_d3d&  aperture = ctx->getPickAperture();
    const Xgl_bounds_d3d&  bounds = viewGrpItf->getVclipBoundsDc();
    Xgl_pt_f3d*		pts;
    Xgl_pt_f3d*		p1;
    float		xmin, xmax;
    float		ymin, ymax;
    float		zmin, zmax;
    float		x1, y1, z1;
    Xgl_usgn32		cc, acc, i, num_pts, step_size;

    //
    //  read the pick aperture into fp regs.
    //
    xmin = aperture.xmin;
    xmax = aperture.xmax;
    ymin = aperture.ymin;
    ymax = aperture.ymax;
    zmin = aperture.zmin;
    zmax = aperture.zmax;

    acc = ~0;
    num_pts = pl->current_num_points;
    p1 = pts = (Xgl_pt_f3d*) pl->geom_ptr.base_ptr;
    step_size = pl->geom_ptr.step_size;

    for (i = 0; i < num_pts; i++) {
	x1 = pts->x;
	y1 = pts->y;
	z1 = pts->z;
	XGLI_CALC_PICK_OUTCODE_3D(cc, x1, y1, z1);
	if (cc == 0x0) {
	    ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
	    return(1);
	}

	if ((acc &= cc) == 0x0) {

	    float	dx, dy, dz;
	    float	x, y, z;
	    double	t;

	    acc = cc;
	    dx = x1 - (pts-1)->x;
	    dy = y1 - (pts-1)->y;
	    dz = z1 - (pts-1)->z;
	    XGLI_PICK_CLIP_POINT(cc, x1, y1, z1);
	    if (cc == 0x0) {
		ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
		return(1);
	    }
	}

	XGLI_INCR(pts, Xgl_pt_f3d*, step_size);
    }

    //
    //  Optionally close the polyline
    //
    if (close_flag) {
	x1 = p1->x;
	y1 = p1->y;
	z1 = p1->z;
	XGLI_CALC_PICK_OUTCODE_3D(cc, x1, y1, z1);
	if (cc == 0x0) {
	    ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
	    return(1);
	}
	if ((acc &= cc) == 0x0) {

	    float	dx, dy, dz;
	    float	x, y, z;
	    double	t;

	    dx = x1 - (pts-1)->x;
	    dy = y1 - (pts-1)->y;
	    dz = z1 - (pts-1)->z;
	    XGLI_PICK_CLIP_POINT(cc, x1, y1, z1);
	    if (cc == 0x0) {
		ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
		return(1);
	    }
	}
    }

    return(0);
}


static float aperture[6];


static void xgli_swp_pick_clip_pgon(
    Xgli_point_list*		pl_in,
    Xgli_point_list*		pl_out)
{
    Xgl_pt_f3d*		pre_stage;
    Xgl_pt_f3d*		cur_stage;
    Xgl_pt_f3d*		P;
    Xgl_pt_f3d*		Q;
    Xgl_pt_f3d*		pt;
    Xgl_sgn32		n_pre_s, n_cur_s;
    Xgl_sgn32		i, j, c;
    Xgl_usgn8		P_code, Q_code;
    float		P_plan, Q_plan;
    double		t;

    n_pre_s = pl_in->current_num_points;

    //
    //  Initialize the first stage with the input point list.
    //  NB: Check if we really need to copy here.
    //
    pre_stage = new Xgl_pt_f3d[n_pre_s + 1];
    memcpy((void*) pre_stage, pl_in->geom_ptr.base_ptr,
					n_pre_s*sizeof(Xgl_pt_f3d));

    //
    //  Cycle through the 6 clip planes formed by the pick aperture.
    //
    for (i = 0; (i < 6) && (n_pre_s > 2); i++) {
	c = i >> 1;

	//
	//  Allocate memory for this stage.
	//
	cur_stage = new Xgl_pt_f3d[2 * n_pre_s];

	P = &pre_stage[n_pre_s - 1];
	P_plan = ((float*)P)[c] - aperture[i];
	if (i & 0x01)
	    P_code = (P_plan > 0.0);
	else
	    P_code = (P_plan < 0.0);

	Q = pre_stage;

	//
	//  Scan through all the vertex points stored for the previous stages.
	//  For any intersections with the i'th clipping plane, compute the
	//  clipped point.
	//
	for (j = 0, n_cur_s = 0; j < n_pre_s; j++) {
	    Q_plan = ((float*)Q)[c] - aperture[i];
	    if (i & 0x01)
		Q_code = (Q_plan > 0.0);
	    else
		Q_code = (Q_plan < 0.0);

	    //
	    //  If one point is inside, and the other outside, then there must
	    //  be an intersection, so calculate the clipped point.
	    //
	    if (P_code ^ Q_code) {
		pt = cur_stage + n_cur_s;
		t = P_plan / (P_plan - Q_plan);
		pt->x = P->x + t * (Q->x - P->x);
		pt->y = P->y + t * (Q->y - P->y);
		pt->z = P->z + t * (Q->z - P->z);
		n_cur_s++;
	    }

	    if (! Q_code) {
		*(cur_stage + n_cur_s) = *Q;
		n_cur_s++;
	    }
	    
	    //
	    //  Move on to the next point.
	    //
	    P = Q;
	    Q++;
	    P_code = Q_code;
	    P_plan = Q_plan;
	}

	//
	//  Now that all the vertices have been clipped to this plane, free
	//  the previous-stage memory, and advance to the next plane.
	//
	XGLI_DELETE_ARRAY(pre_stage);
	pre_stage = cur_stage;
	n_pre_s = n_cur_s;
    }

    //
    //  Do post-processing:
    //
    if (! (n_pre_s & 0x01)) {

	Xgl_pt_f3d*	p1;
	Xgl_pt_f3d*	p2;

	p1 = pre_stage;
	for (i = 0; i != n_pre_s - 1; i++, p1++) {
	    p2 = &pre_stage[n_pre_s - (i + 1)];
	    if (p1->x != p2->x || p1->y != p2->y || p1->z != p2->z)
		break;
	}
	if (i == n_pre_s / 2)
	    n_pre_s = 0;
    }

    //
    //  Copy to output.
    //
    if (n_pre_s > 2) {
	memcpy(pl_out->geom_ptr.base_ptr, (void*)pre_stage,
						n_pre_s*sizeof(Xgl_pt_f3d));
	pl_out->current_num_points = n_pre_s;
    } else
	pl_out->current_num_points = 0;

    XGLI_DELETE_ARRAY(pre_stage);
}


int XglSwpCtx3dDef::pickPolygon(
    const Xgli_surf_attr_3d*	surf,
          Xgl_usgn32		num_lists,
          Xgli_point_list*	pl)
{
    const Xgl_bounds_d3d&  ap = ctx->getPickAperture();
    const Xgl_bounds_d3d& vwp = ctx->getDcViewport();
    Xgl_surf_fill_style	fill_style;
    Xgli_point_list	static_opl;
    Xgli_point_list*	opl;
    Xgl_usgn32		i;
    Xgl_usgn32		pick_id1, pick_id2;
    int			rval = 0;

    //
    //  Copy out the pick aperture.
    //
    aperture[0] = ap.xmin;
    aperture[1] = ap.xmax;
    aperture[2] = ap.ymin;
    aperture[3] = ap.ymax;
    aperture[4] = ap.zmin;
    aperture[5] = ap.zmax;

   //
   // See if pick aperture is outside of DC viewport
   //
   if ((ap.xmin > (float) vwp.xmax) || (ap.xmax < (float) vwp.xmin) ||
       (ap.ymin > (float) vwp.ymax) || (ap.ymax < (float) vwp.ymin) ||
       (ap.zmin > (float) vwp.zmax) || (ap.zmax < (float) vwp.zmin))
      return 0;
 

    //
    //  1. Try to pick the polygon boundary(ies) by calling the polyine
    //		picking code.
    //
    for (i = 0; i < num_lists; i++) {
	if (pickPolyline(&pl[i], TRUE))
	    return(1);
    }

    //
    //  If the pick-style is not as-solid, and the interior style is hollow
    //	or empty, then we're done.
    //
    fill_style = surf->surf_attrs->fill_style;
    if (ctx->getPickSurfStyle() != XGL_PICK_SURF_AS_SOLID &&
	(fill_style == XGL_SURF_FILL_HOLLOW ||
	 fill_style == XGL_SURF_FILL_EMPTY))
        return(0);

    //
    //  2. If the pick style is solid, then we have to see if the pick
    //		occurred inside, or outside the polygon.  This involves
    //		clipping the polygon bounds to the pick aperture.
    //
    opl = &static_opl;

    pick_id1 = ctx->getPickId1();
    pick_id2 = ctx->getPickId2();

    opl->geom_ptr.base_ptr = (void*) new Xgl_pt_f3d[3*pl->current_num_points];
    xgli_swp_pick_clip_pgon(pl, opl);

    //
    //  Quick check - if there's one bound as a result of the clipping,
    //	then either the aperture is inside the polygon, or the polygon
    //  is inside the aperture.  Either way the pick succeeded.
    //
    if (! opl->current_num_points) {
	rval = 0;
    } else {
	ctx->addPickToBuffer(pick_id1, pick_id2);
	rval = 1;
    }

    XGLI_DELETE_ARRAY(opl->geom_ptr.base_ptr);
    return(rval);
}


int XglSwpCtx3dDef::pickTristrip(
    const Xgli_surf_attr_3d*	surf,
    	  Xgli_point_list*	pl)
{
    Xgli_point_list	tri_pl;
    Xgl_usgn32		i, step;

    //
    //  Set up triangle point list
    //
    tri_pl.current_num_points = 3;
    tri_pl.geom_ptr = pl->geom_ptr;
    step = pl->geom_ptr.step_size;

    //
    //  Loop through the triangle strip, sending each triangle to the pgon
    //  pick routine until a pick-hit is found, or the strip is exhausted.
    //
    for (i = 2; i < pl->current_num_points; i++) {
	if (pickPolygon(surf, 1, &tri_pl))
	    break;
	XGLI_INCR(tri_pl.geom_ptr.base_ptr, void*, step);
    }
    return(0);
}
