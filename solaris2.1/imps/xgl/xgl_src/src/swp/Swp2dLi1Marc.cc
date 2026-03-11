/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Marc.cc	1.11	92/10/23 SMI"

#include <math.h>
#include "SwpCtx2dDef.h" 
#include "xgli/CheckBbox.h"
#include "xgli/Context2d.h"
#include "xgli/ConicData2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/Transform.h"
#include "xgli/utils.h"


static void xgli_compute_elliptical_arc_bounds (
		Xgl_bounds_f2d&		  dc_ella_bounds, 
		const Xgli_ellipse&	  norm_ell,
		const Xgl_pt_f2d	  pt_f2d_dc[],
		const Xgl_pt_f2d&	  center,
		const float		  radius,
		const float		  start_angle, 
		const float		  stop_angle, 
		const Xgl_arc_fill_style  arc_fill_style);

static inline float xgli_compute_angle_0_to_2pi (float x, float y)
{
    float  angle;

    angle = atan (y / x);
    if (x < 0.0) {
	angle += M_PI;
    }
    else if (angle < 0.0) {
	angle += 2.0 * M_PI;
    }

    return angle;
}


/****
 *
 * Software pipeline's 2D LI1 multiarc.
 *
 ***/
int XglSwpCtx2dDef::li1MultiArc(XglConicData2d*		arc_data,
                                Xgl_boolean		do_retained)
{
    TRACE("XglSwpCtx2dDef::li1MultiArc");

    XglConicList2d*		mc_list;
    Xgl_bbox*			arc_bbox;
    Xgl_geom_status		geom_status;
    Xgl_usgn32			num_arcs;
    XglTransform*		mc_to_dc;
    Xgli_ellipse		norm_ell;
    XglConicList2d*		dc_list;
    Xgli_ell_arc_data*		ell_arc;
    Xgl_sgn32			i, j;
    Xgl_multiarc_type		arc_data_type;
    Xgli_pointer*		mc_center;
    Xgli_pointer*		mc_radius;
    Xgli_pointer*		mc_start_angle;
    Xgli_pointer*		mc_stop_angle;
    Xgli_pointer*		dc_center;
    Xgli_pointer*		dc_major;
    Xgli_pointer*		dc_minor;
    Xgli_pointer*		dc_rot_angle;
    Xgli_pointer*		dc_start_angle;
    Xgli_pointer*		dc_stop_angle;
    Xgli_pointer*		dc_start_point;
    Xgli_pointer*		dc_stop_point;
    Xgl_bounds_d2d		dc_vclip_bounds;
    Xgli_ell_arc_data*		cur_ell_arc;
    Xgl_pt_list			pl;
    Xgl_pt_f2d			pt_f2d_mc[3];
    Xgl_pt_f2d			pt_f2d_dc[3];
    Xgl_pt_f2d			center;
    Xgl_usgn32			flag;
    float			radius;
    float			start_angle;
    float			stop_angle;
    Xgl_bounds_f2d		dc_ella_bounds;
    Xgl_arc_fill_style		arc_fill_style;
    Xgl_boolean			pick_enable;


    mc_list = arc_data->getCurrentLevelData();

    // Perform bounding box test on all arcs in list
    //
    arc_bbox = mc_list->getBbox();
    if (!arc_bbox) {
	geom_status = NULL;
	num_arcs = mc_list->getNumConics();
    }
    else {
	if (arc_bbox->bbox_type == XGL_BBOX_STATUS) {
	    geom_status = ((Xgl_bbox_status*) arc_bbox)->box.status;
	}
	else {
	    geom_status = XgliUt2dCheckBbox (ctx, XGL_PRIM_MULTICIRCLE, 
					     arc_bbox);
	}

	if (geom_status & XGL_GEOM_STATUS_VIEW_REJECT) {
	    // All arcs trivially rejected
	    return 1;
	}
    
	if (geom_status & XGL_GEOM_STATUS_VIEW_SMALL) {
	    // Whole collection of arcs is smaller than threshold.
	    // Just render one as dot marker.
	    num_arcs = 1;
	}
	else {
	    num_arcs = mc_list->getNumConics();
	}
    }

    mc_to_dc = viewGrpItf->getMcToDc();

    // Transform a unit circle from MC to DC and determine
    // the parameters of the resulting normalized ellipse.
    //
    transformUnitCircle (norm_ell, mc_to_dc);

    arc_data_type = (Xgl_multiarc_type) mc_list->getConicDataType();
    mc_center      = mc_list->getCenterPtr();
    mc_radius      = mc_list->getRadiusPtr();
    mc_start_angle = mc_list->getStartAnglePtr();
    mc_stop_angle  = mc_list->getStopAnglePtr();

    mc_center->current_ptr      = mc_center->base_ptr;
    mc_radius->current_ptr      = mc_radius->base_ptr;
    mc_start_angle->current_ptr = mc_start_angle->base_ptr;
    mc_stop_angle->current_ptr  = mc_stop_angle->base_ptr;

    // Set up for next level of conic data; i.e. transformed to DC
    //
    arc_data->newLevel();
    dc_list = arc_data->getCurrentLevelData();
    ell_arc = new Xgli_ell_arc_data[num_arcs];
    dc_center      = dc_list->getCenterPtr();
    dc_major       = dc_list->getMajorAxisPtr();
    dc_minor       = dc_list->getMinorAxisPtr();
    dc_rot_angle   = dc_list->getRotAnglePtr();
    dc_start_angle = dc_list->getStartAnglePtr();
    dc_stop_angle  = dc_list->getStopAnglePtr();
    dc_start_point = dc_list->getStartPointPtr();
    dc_stop_point  = dc_list->getStopPointPtr();

    dc_center->base_ptr = dc_center->current_ptr = (void*) &(ell_arc->center);
    dc_center->step_size = sizeof(Xgli_ell_arc_data);

    dc_major->base_ptr = dc_major->current_ptr = (void*) &(ell_arc->major);
    dc_major->step_size = sizeof(Xgli_ell_arc_data);

    dc_minor->base_ptr = dc_minor->current_ptr = (void*) &(ell_arc->minor);
    dc_minor->step_size = sizeof(Xgli_ell_arc_data);

    dc_rot_angle->base_ptr = dc_rot_angle->current_ptr 
	= (void*) &(ell_arc->rot_angle);
    dc_rot_angle->step_size = sizeof(Xgli_ell_arc_data);

    dc_start_angle->base_ptr = dc_start_angle->current_ptr 
	= (void*) &(ell_arc->start_angle);
    dc_start_angle->step_size = sizeof(Xgli_ell_arc_data);

    dc_stop_angle->base_ptr = dc_stop_angle->current_ptr 
	= (void*) &(ell_arc->stop_angle);
    dc_stop_angle->step_size = sizeof(Xgli_ell_arc_data);

    dc_start_point->base_ptr = dc_start_point->current_ptr 
	= (void*) &(ell_arc->start_point);
    dc_start_point->step_size = sizeof(Xgli_ell_arc_data);

    dc_stop_point->base_ptr = dc_stop_point->current_ptr 
	= (void*) &(ell_arc->stop_point);
    dc_stop_point->step_size = sizeof(Xgli_ell_arc_data);

    dc_vclip_bounds = viewGrpItf->getVclipBoundsDc();

    pl.pt_type = XGL_PT_F2D;
    pl.bbox = NULL;
    pl.num_pts = 3;
    pl.pts.f2d = pt_f2d_mc;

    arc_fill_style = ctx->getArcFillStyle();
    pick_enable = ctx->getPickEnable();

    // Loop over input arc list
    //
    i = num_arcs;	// i is the counter for input arc list
    j = 0;		// j is the counter for output elliptical arc list
    cur_ell_arc = ell_arc;
    while (i--) {

	// Transform arc to DC according to data type
	//
	switch (arc_data_type) {
	    case XGL_MULTICIRCLE_I2D:
		{
		    Xgl_pt_flag_i2d*	ptr;

		    ptr = (Xgl_pt_flag_i2d*)(mc_center->current_ptr);
		    pt_f2d_mc[0].x = (float) ptr->x;
		    pt_f2d_mc[0].y = (float) ptr->y;
		    flag = ptr->flag;
		    radius = (float)(*(Xgl_usgn32*)(mc_radius->current_ptr));
		    pt_f2d_mc[1].x = 
			radius * cos(*(float*)(mc_start_angle->current_ptr)) + 
			pt_f2d_mc[0].x;
		    pt_f2d_mc[1].y = 
			radius * sin(*((float*)mc_start_angle->current_ptr)) + 
			pt_f2d_mc[0].y;
		    pt_f2d_mc[2].x = 
			radius * cos(*((float*)mc_stop_angle->current_ptr)) + 
			pt_f2d_mc[0].x;
		    pt_f2d_mc[2].y = 
			radius * sin(*((float*)mc_stop_angle->current_ptr)) + 
			pt_f2d_mc[0].y;
		    mc_to_dc->pointList(&pl, (void*)pt_f2d_dc);
		}
		break;
	    case XGL_MULTICIRCLE_F2D:
		{
		    Xgl_pt_flag_f2d*	ptr;

		    ptr = (Xgl_pt_flag_f2d*)(mc_center->current_ptr);
		    pt_f2d_mc[0].x = (float) ptr->x;
		    pt_f2d_mc[0].y = (float) ptr->y;
		    flag = ptr->flag;
		    radius = (float)(*(float*)(mc_radius->current_ptr));
		    pt_f2d_mc[1].x = 
			radius * cos(*(float*)(mc_start_angle->current_ptr)) + 
			pt_f2d_mc[0].x;
		    pt_f2d_mc[1].y = 
			radius * sin(*((float*)mc_start_angle->current_ptr)) + 
			pt_f2d_mc[0].y;
		    pt_f2d_mc[2].x = 
			radius * cos(*((float*)mc_stop_angle->current_ptr)) + 
			pt_f2d_mc[0].x;
		    pt_f2d_mc[2].y = 
			radius * sin(*((float*)mc_stop_angle->current_ptr)) + 
			pt_f2d_mc[0].y;
		    mc_to_dc->pointList(&pl, (void*)pt_f2d_dc);
		}
		break;
	    case XGL_MULTICIRCLE_D2D:
		{
		    Xgl_pt_flag_d2d*	ptr;

		    ptr = (Xgl_pt_flag_d2d*)(mc_center->current_ptr);
		    pt_f2d_mc[0].x = (float) ptr->x;
		    pt_f2d_mc[0].y = (float) ptr->y;
		    flag = ptr->flag;
		    radius = (float)(*(double*)(mc_radius->current_ptr));
		    pt_f2d_mc[1].x = 
			radius * cos(*(double*)(mc_start_angle->current_ptr)) + 
			pt_f2d_mc[0].x;
		    pt_f2d_mc[1].y = 
			radius * sin(*((double*)mc_start_angle->current_ptr)) + 
			pt_f2d_mc[0].y;
		    pt_f2d_mc[2].x = 
			radius * cos(*((double*)mc_stop_angle->current_ptr)) + 
			pt_f2d_mc[0].x;
		    pt_f2d_mc[2].y = 
			radius * sin(*((double*)mc_stop_angle->current_ptr)) + 
			pt_f2d_mc[0].y;
		    mc_to_dc->pointList(&pl, (void*)pt_f2d_dc);
		}
		break;
	    default:
		break;
	}
	center.x = pt_f2d_dc[0].x;
	center.y = pt_f2d_dc[0].y;

	// Determine angles of start and stop points.  The numerical
	// values are in the range {0 <= angle < 2*pi}.  The angles
	// have a right-handed sense in DC.
	//
	start_angle = xgli_compute_angle_0_to_2pi (pt_f2d_dc[1].x - center.x,
						   pt_f2d_dc[1].y - center.y);
	stop_angle =  xgli_compute_angle_0_to_2pi (pt_f2d_dc[2].x - center.x,
						   pt_f2d_dc[2].y - center.y);

	// LI2 interprets angles in an inconsistent manner.  The 
	// orientation is: x-axis points right, y-axis points down.
	// Angles have a counter-clockwise sense, which is left-handed.  
	// So the angle computed above must be converted with the formula
	//	LI2_angle = 2 * pi - LI1_angle
	// With this conversion, the start and stop angles must
	// be reversed when VDC has the same orientation as DC
	// because the LI1 stop angle is encountered before the
	// LI1 start angle when moving in the positive LI2 angular
	// sense (CCW).  The reversal is unnecessary when the VDC
	// orientation is different than the DC orientation because
	// the LI1 geometric mapping "flips" the arc and LI2 has
	// the opposite angular sense to LI1 so the two effects
	// cancel each other.
	//
	if (norm_ell.odd_reflections) {
	    start_angle = 2.0 * M_PI - start_angle;
	    stop_angle = 2.0 * M_PI - stop_angle;
	}
	else {
	    float  temp;

	    temp = 2.0 * M_PI - start_angle;
	    start_angle = 2.0 * M_PI - stop_angle;
	    stop_angle = temp;
	}

	// At this point, the angles are counter-clockwise.
	// The arc includes the sector swept out by moving from
	// the start angle to the stop angle in the counter-
	// clockwise direction.

	// Compute bounding box of elliptical arc in DC
	//
	xgli_compute_elliptical_arc_bounds (dc_ella_bounds, norm_ell,
		pt_f2d_dc, center, radius, start_angle, stop_angle, 
		arc_fill_style);

	// Ignore trivially rejected arcs based on bounding box.
	//
	if ((dc_ella_bounds.xmin < dc_vclip_bounds.xmax) &&
	    (dc_ella_bounds.xmax > dc_vclip_bounds.xmin) &&
	    (dc_ella_bounds.ymin < dc_vclip_bounds.ymax) &&
	    (dc_ella_bounds.ymax > dc_vclip_bounds.ymin)) {

	    // Completely or partially within view clip bounds.

	    Xgl_boolean  completely_within;

	    completely_within = 
		(dc_ella_bounds.xmin >= dc_vclip_bounds.xmin) &&
		(dc_ella_bounds.xmax <= dc_vclip_bounds.xmax) &&
		(dc_ella_bounds.ymin >= dc_vclip_bounds.ymin) &&
		(dc_ella_bounds.ymax <= dc_vclip_bounds.ymax);

	    if (completely_within && !pick_enable) {
    
		// Trivially accepted: prepare to render an elliptical arc.
		// TODO: render small arcs as markers.
		//
		cur_ell_arc->center.x = center.x;
		cur_ell_arc->center.y = center.y;
		cur_ell_arc->center.flag = flag;
		cur_ell_arc->major = (Xgl_usgn32) (norm_ell.major * radius);
		cur_ell_arc->minor = (Xgl_usgn32) (norm_ell.minor * radius);
		cur_ell_arc->rot_angle = norm_ell.rot_angle;
		if (norm_ell.shape == XGLI_CONIC_SHAPE_ROTATED_ELLIPSE) {
		    cur_ell_arc->start_angle = start_angle + norm_ell.rot_angle;
		    cur_ell_arc->stop_angle = stop_angle + norm_ell.rot_angle;
		}
		else {
		    cur_ell_arc->start_angle = start_angle;
		    cur_ell_arc->stop_angle = stop_angle;
		}
		cur_ell_arc->start_point = pt_f2d_dc[1];
		cur_ell_arc->stop_point = pt_f2d_dc[2];
		cur_ell_arc++;
		j++;
	    }
	    else {

		// Either need to pick or partially accepted (i.e. need
		// to clip the arc.
		//
		// Flush the trivially accepted ones first.
		//
		if (j > 0) {
		    dc_list->setNumConics(j);
		    itfMgr->li2MultiEllipticalArc(arc_data, FALSE, do_retained);
		    cur_ell_arc = ell_arc;
		    j = 0;
		}

		// A geometric clipper that decomposes a clipped elliptical arc
		// into arcs and polygons is desirable.  But the X server
		// and Swp LI2 arcs have a bug: angles are incorrect for
		// elliptical shape.  So tessellate the ellipse into a
		// polygon and pass to LI1 polygon.
		//
		XglPrimData         primData;
		Xgli_point_list     prim_pl;
		Xgl_pt_list         pl;
		Xgl_usgn32          max_num_pts;
		Xgl_pt_flag_f2d     center_pt;
//		Xgl_bbox	    a_bbox;

		prim_pl.current_num_points = 0;
		pl.num_pts = 0;
		pl.pt_type = XGL_PT_FLAG_I2D;

		// TODO: arc bounding box.
		// A bounding box should be provided if clipping is
		// unnecessary.  Unfortunately, the bbox utility
		// doesn't use derived data properly.  It gets cached
		// transforms from directly from the view cache instead
		// of the view group interface so the bbox must be in
		// MC instead of DC as is the case here.  There isn't
		// time to fix the bbox utility.
		//
//		if (entirely_within) {
//		    a_bbox.bbox_type = XGL_BBOX_F2D;
//		    a_bbox.box = dc_ella_bounds;
//		    pl.bbox = &a_bbox;
//		}
//		else {
		    pl.bbox = NULL;
//		}

		// The perimeter of an ellipse has no closed-form solution.
		// An upper bound is 2 * pi * sqrt((a*a + b*b)/2), where
		// a is the major axis and b is the minor axis.  The
		// approximation is exact for a circle, and the error increases
		// to 11% as b/a decreases to 0.  Pull out the 2 from the 
		// square root and fold the constant to 5.0 to allow for 
		// a safety margin of at least 20%.
		//
		max_num_pts = (Xgl_usgn32) (5.0 * radius *
                                sqrt (norm_ell.lambda0 + norm_ell.lambda1));
		pl.pts.flag_i2d = (Xgl_pt_flag_i2d*)
		    new Xgl_pt_flag_i2d [max_num_pts];
		prim_pl.geom_ptr.step_size = sizeof(Xgl_pt_flag_i2d);
		prim_pl.flag_ptr.step_size = sizeof(Xgl_pt_flag_i2d);
		prim_pl.flag_ptr.base_ptr = prim_pl.flag_ptr.current_ptr =
						    &(pl.pts.flag_i2d[0].flag);
		prim_pl.geom_ptr.base_ptr = prim_pl.geom_ptr.current_ptr =
						    &(pl.pts.flag_i2d[0].x);
		center_pt.x = center.x;
		center_pt.y = center.y;
		center_pt.flag = flag;
		createEllipticalArc (&center_pt, 
				     (int)(norm_ell.major * radius), 
				     (int)(norm_ell.minor * radius),
				     norm_ell.rot_angle, 
				     start_angle + norm_ell.rot_angle, 
				     stop_angle + norm_ell.rot_angle, 
				     &prim_pl);
		if (arc_fill_style == XGL_ARC_SECTOR) {
		    // Append center point to point list.
		    pl.pts.flag_i2d[prim_pl.current_num_points].x
			= pt_f2d_dc[0].x;
		    pl.pts.flag_i2d[prim_pl.current_num_points].y
			= pt_f2d_dc[0].y;
		    pl.pts.flag_i2d[prim_pl.current_num_points].flag
			= flag;
		    pl.num_pts++;
		    prim_pl.current_num_points++;
		}
		pl.num_pts = prim_pl.current_num_points;
	        primData.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, &pl, NULL);

		if (arc_fill_style != XGL_ARC_OPEN) {
		    primData.setProcessFlags(XGLI_CLOSE_FLAG);
		    viewGrpItf->pushCurCoordSys();
		    viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_DC);
		    itfMgr->li1Polygon(&primData, FALSE, do_retained);
		    viewGrpItf->popCurCoordSys();
		    primData.unsetProcessFlags(XGLI_CLOSE_FLAG);
		}
		else {
		    viewGrpItf->pushCurCoordSys();
		    viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_DC);
		    itfMgr->li1MultiPolyline(&primData, FALSE, do_retained);
		    viewGrpItf->popCurCoordSys();
		}
		XGLI_DELETE(pl.pts.flag_i2d);
	    }
	}
	XGLI_INCR(mc_center->current_ptr, void*, mc_center->step_size);
	XGLI_INCR(mc_radius->current_ptr, void*, mc_radius->step_size);
	XGLI_INCR(mc_start_angle->current_ptr, void*, 
		  mc_start_angle->step_size);
	XGLI_INCR(mc_stop_angle->current_ptr, void*, 
		  mc_stop_angle->step_size);
    }

    if (j > 0) {
	dc_list->setNumConics(j);
	itfMgr->li2MultiEllipticalArc(arc_data, FALSE, do_retained);
	cur_ell_arc = ell_arc;
	j = 0;
    }

    XGLI_DELETE(ell_arc);
    return 1;
}


static void xgli_compute_elliptical_arc_bounds (
		Xgl_bounds_f2d&		  dc_ella_bounds, 
		const Xgli_ellipse&	  norm_ell,
		const Xgl_pt_f2d	  pt_f2d_dc[],
		const Xgl_pt_f2d&	  center,
		const float		  radius,
		const float		  start_angle, 
		const float		  stop_angle, 
		const Xgl_arc_fill_style  arc_fill_style)
{
    TRACE("xgli_compute_elliptical_arc_bounds");

    float	angle0 = start_angle;
    float	angle1 = stop_angle;
    float	angle2;			// Angle at boundary
    float	optimal;

    // For the numerical value of the angles, 0 <= start_angle < 2*pi,
    // and 0 <= stop_angle < 2*pi.  Make sure that start angle is less 
    // than stop angle.
    //
    if (angle0 > angle1) {
	angle0 -= 2.0 * M_PI;
    }

    // At this point, -2*pi < angle0 < 2*pi, 0 <= angle1 < 2*pi,
    // and angle0 < angle1.

    // Assume that the bounding box of the arc is the bounding
    // box of the transform circle.
    //
    dc_ella_bounds.xmin = norm_ell.bounds.xmin * radius + center.x;
    dc_ella_bounds.xmax = norm_ell.bounds.xmax * radius + center.x;
    dc_ella_bounds.ymin = norm_ell.bounds.ymin * radius + center.y;
    dc_ella_bounds.ymax = norm_ell.bounds.ymax * radius + center.y;

    // Now find the optimal bounding box by examining the starting
    // and stopping points of the arc, as well as the center for
    // sector filled arcs.
    //
    if (norm_ell.shape != XGLI_CONIC_SHAPE_ROTATED_ELLIPSE) {
	angle2 = 0.0;
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if (angle0 > angle2) {
	    optimal = pt_f2d_dc[1].x;
	    if (pt_f2d_dc[2].x > optimal) {
		optimal = pt_f2d_dc[2].x;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].x > optimal)) {
		optimal = pt_f2d_dc[0].x;
	    }
	    dc_ella_bounds.xmax = optimal;
	}

	angle2 += M_PI;
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if ((angle0 > angle2) || (angle1 < angle2)) {
	    optimal = pt_f2d_dc[1].x;
	    if (pt_f2d_dc[2].x < optimal) {
		optimal = pt_f2d_dc[2].x;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].x < optimal)) {
		optimal = pt_f2d_dc[0].x;
	    }
	    dc_ella_bounds.xmin = optimal;
	}

	angle2 = M_PI;
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if ((angle0 > angle2) || (angle1 < angle2)) {
	    optimal = pt_f2d_dc[1].y;
	    if (pt_f2d_dc[2].y < optimal) {
		optimal = pt_f2d_dc[2].y;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].y < optimal)) {
		optimal = pt_f2d_dc[0].y;
	    }
	    dc_ella_bounds.ymin = optimal;
	}

	angle2 += M_PI;
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if ((angle0 > angle2) || (angle1 < angle2)) {
	    optimal = pt_f2d_dc[1].y;
	    if (pt_f2d_dc[2].y > optimal) {
		optimal = pt_f2d_dc[2].y;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].y > optimal)) {
		optimal = pt_f2d_dc[0].y;
	    }
	    dc_ella_bounds.ymax = optimal;
	}
    }
    else {
	angle2 = - atan(norm_ell.xmax_slope);
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if (angle0 > angle2) {
	    optimal = pt_f2d_dc[1].x;
	    if (pt_f2d_dc[2].x > optimal) {
		optimal = pt_f2d_dc[2].x;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].x > optimal)) {
		optimal = pt_f2d_dc[0].x;
	    }
	    dc_ella_bounds.xmax = optimal;
	}

	angle2 += M_PI;
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if ((angle0 > angle2) || (angle1 < angle2)) {
	    optimal = pt_f2d_dc[1].x;
	    if (pt_f2d_dc[2].x < optimal) {
		optimal = pt_f2d_dc[2].x;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].x < optimal)) {
		optimal = pt_f2d_dc[0].x;
	    }
	    dc_ella_bounds.xmin = optimal;
	}

	angle2 = - atan(1.0 / norm_ell.ymax_slope_inv);
	if (angle2 < 0.0) {
	    angle2 += M_PI;
	}
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if ((angle0 > angle2) || (angle1 < angle2)) {
	    optimal = pt_f2d_dc[1].y;
	    if (pt_f2d_dc[2].y < optimal) {
		optimal = pt_f2d_dc[2].y;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].y < optimal)) {
		optimal = pt_f2d_dc[0].y;
	    }
	    dc_ella_bounds.ymin = optimal;
	}

	angle2 += M_PI;
	if (angle2 > angle1) {
	    angle2 -= 2.0 * M_PI;
	}
	if ((angle0 > angle2) || (angle1 < angle2)) {
	    optimal = pt_f2d_dc[1].y;
	    if (pt_f2d_dc[2].y > optimal) {
		optimal = pt_f2d_dc[2].y;
	    }
	    if ((arc_fill_style == XGL_ARC_SECTOR) && 
		(pt_f2d_dc[0].y > optimal)) {
		optimal = pt_f2d_dc[0].y;
	    }
	    dc_ella_bounds.ymax = optimal;
	}
    }
}
