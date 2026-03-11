/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Mcir.cc	1.13	92/10/23 SMI"

#include <math.h>
#include "SwpCtx2dDef.h" 
#include "xgli/CheckBbox.h"
#include "xgli/Context2d.h"
#include "xgli/ConicData2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/SysState.h"
#include "xgli/Transform.h"
#include "xgli/utils.h"


/****
 *
 * Software pipeline's 2D LI1 multicircle.
 *
 ***/
int XglSwpCtx2dDef::li1MultiCircle(XglConicData2d*	circle_data,
                                   Xgl_boolean		do_retained)
{
    TRACE("XglSwpCtx2dDef::li1MultiCircle");

    XglConicList2d*		mc_list;
    Xgl_bbox*			circle_bbox;
    Xgl_geom_status		geom_status;
    Xgl_usgn32			num_circles;
    XglTransform*		mc_to_dc;
    Xgl_multicircle_type	circle_data_type;
    Xgli_pointer*		mc_center;
    Xgli_pointer*		mc_radius;

    mc_list = circle_data->getCurrentLevelData();

    // Perform bounding box test on all circles in list
    //
    circle_bbox = mc_list->getBbox();
    if (!circle_bbox) {
	geom_status = NULL;
	num_circles = mc_list->getNumConics();
    }
    else {
	if (circle_bbox->bbox_type == XGL_BBOX_STATUS) {
	    geom_status = ((Xgl_bbox_status*) circle_bbox)->box.status;
	}
	else {
	    geom_status = XgliUt2dCheckBbox (ctx, XGL_PRIM_MULTICIRCLE, 
					     circle_bbox);
	}

	if (geom_status & XGL_GEOM_STATUS_VIEW_REJECT) {
	    // All circles trivially rejected
	    return 1;
	}
    
	if (geom_status & XGL_GEOM_STATUS_VIEW_SMALL) {
	    // Whole collection of circles is smaller than threshold.
	    // Just render one as dot marker.
	    num_circles = 1;
	}
	else {
	    num_circles = mc_list->getNumConics();
	}
    }

    mc_to_dc = viewGrpItf->getMcToDc();

    circle_data_type = (Xgl_multicircle_type) mc_list->getConicDataType();
    mc_center = mc_list->getCenterPtr();
    mc_radius = mc_list->getRadiusPtr();

    mc_center->current_ptr = mc_center->base_ptr;
    mc_radius->current_ptr = mc_radius->base_ptr;

    // Either pick or render.  Cannot do both at the same time
    // in XGL 3.0 and subsequent releases.
    //
    if (ctx->getPickEnable()) {
	Xgl_sgn32	i;
	XglSysState*	sys_state;
	XglTransform*	dc_to_mc;
	Xgl_bounds_d2d	ap;
	Xgl_bounds_d2d	dc_vclip_bounds;
	Xgl_pt_list	pl;
	Xgl_pt_f2d	dc_aperture[4];
	Xgl_pt_f2d	mc_aperture[4];
	Xgl_pt_flag_f2d	center;
	float		radius;
	Xgl_boolean	picked;

	//
	// Do picking.
	//

	ap = ctx->getPickAperture();
	dc_vclip_bounds = viewGrpItf->getVclipBoundsDc();

	// Picks can occur only if the aperture is at least partly
	// inside the view clip bounds in DC.
	//
	if ((ap.xmin < dc_vclip_bounds.xmax) &&
	    (ap.xmax > dc_vclip_bounds.xmin) &&
	    (ap.ymin < dc_vclip_bounds.ymax) &&
	    (ap.ymax > dc_vclip_bounds.ymin)) {

	    // Completely or partially inside.  Clip DC pick
	    // aperture agains view clip bounds.
	    //
	    if (ap.xmin < dc_vclip_bounds.xmin) {
		ap.xmin = dc_vclip_bounds.xmin;
	    }
	    if (ap.ymin < dc_vclip_bounds.ymin) {
		ap.ymin = dc_vclip_bounds.ymin;
	    }
	    if (ap.xmax > dc_vclip_bounds.xmax) {
		ap.xmax = dc_vclip_bounds.xmax;
	    }
	    if (ap.ymax > dc_vclip_bounds.ymax) {
		ap.ymax = dc_vclip_bounds.ymax;
	    }
	
	    // TODO: dc_to_mc transform should be in 2D derived data
	    // to avoid creating, calculating, and destroying it on
	    // each call to li1MultiCircle.
	    //
	    sys_state = ctx->getSysState();
	    dc_to_mc = sys_state->createTransform();
	    dc_to_mc->setDimension(XGL_TRANS_2D);
    
	    dc_to_mc->invert(mc_to_dc);
    
	    // Transform pick aperture to MC and do picking there.
	    // The conic is always a circle in MC.  In DC, it could
	    // be a circle, an aligned ellipse, or a rotated ellipse
	    // so it would be more complicated to handle picking in
	    // DC.
	    //
	    pl.pt_type = XGL_PT_F2D;
	    pl.bbox = NULL;
	    pl.num_pts = 4;
	    pl.pts.f2d = dc_aperture;
    
	    dc_aperture[0].x = ap.xmax;
	    dc_aperture[0].y = ap.ymax;
	    dc_aperture[1].x = ap.xmin;
	    dc_aperture[1].y = ap.ymax;
	    dc_aperture[2].x = ap.xmin;
	    dc_aperture[2].y = ap.ymin;
	    dc_aperture[3].x = ap.xmax;
	    dc_aperture[3].y = ap.ymin;
    
	    dc_to_mc->pointList(&pl, (void*) mc_aperture);
    
	    // Loop over input circle list
	    //
	    i = num_circles;	// i is the counter for input circle list
	    picked = FALSE;		
	    while (!picked && i--) {
	
		// Read MC circle parameters according to data type
		//
		switch (circle_data_type) {
		    case XGL_MULTICIRCLE_I2D:
			{
			    Xgl_pt_flag_i2d*	ptr;
	
			    ptr = (Xgl_pt_flag_i2d*)(mc_center->current_ptr);
			    center.x = (float) ptr->x;
			    center.y = (float) ptr->y;
			    center.flag = ptr->flag;
			    radius = (float)(*(Xgl_usgn32*)
						    (mc_radius->current_ptr));
			}
			break;
		    case XGL_MULTICIRCLE_F2D:
			{
			    Xgl_pt_flag_f2d*	ptr;
	
			    ptr = (Xgl_pt_flag_f2d*)(mc_center->current_ptr);
			    center.x = (float) ptr->x;
			    center.y = (float) ptr->y;
			    center.flag = ptr->flag;
			    radius = (float)(*(float*)(mc_radius->current_ptr));
			}
			break;
		    case XGL_MULTICIRCLE_D2D:
			{
			    Xgl_pt_flag_d2d*	ptr;
	
			    ptr = (Xgl_pt_flag_d2d*)(mc_center->current_ptr);
			    center.x = (float) ptr->x;
			    center.y = (float) ptr->y;
			    center.flag = ptr->flag;
			    radius = (float)(*(double*)
						    (mc_radius->current_ptr));
			}
			break;
		    default:
			break;
		}
	
		picked = (Xgl_boolean) pickCircle(mc_aperture, center, radius);

		XGLI_INCR(mc_center->current_ptr, void*, mc_center->step_size);
		XGLI_INCR(mc_radius->current_ptr, void*, mc_radius->step_size);
	    }
    
	    sys_state->objectDestroy(dc_to_mc);
	}
    }
    else {
	Xgl_sgn32		i, j;
	Xgli_ellipse		norm_ell;
	Xgli_ell_data*		ell;
	Xgli_ell_data*		cur_ell;
	XglConicList2d*		dc_list;
	Xgli_pointer*		dc_center;
	Xgli_pointer*		dc_major;
	Xgli_pointer*		dc_minor;
	Xgli_pointer*		dc_rot_angle;
	Xgl_bounds_d2d		dc_vclip_bounds;
	Xgl_bounds_f2d		dc_ell_bounds;
	Xgl_pt			pt;
	Xgl_pt_f2d		center;
	Xgl_usgn32		flag;
	float			radius;

	//
	// Do rendering.
	//

	// Transform a unit circle from MC to DC and determine
	// the parameters of the resulting normalized ellipse.
	//
	transformUnitCircle (norm_ell, mc_to_dc);
    
	// Set up for next level of conic data; i.e. transformed to DC
	//
	circle_data->newLevel();
	dc_list = circle_data->getCurrentLevelData();
	ell = new Xgli_ell_data[num_circles];
	dc_center    = dc_list->getCenterPtr();
	dc_major     = dc_list->getMajorAxisPtr();
	dc_minor     = dc_list->getMinorAxisPtr();
	dc_rot_angle = dc_list->getRotAnglePtr();
    
	dc_center->base_ptr = dc_center->current_ptr = (void*) &(ell->center);
	dc_center->step_size = sizeof(Xgli_ell_data);
    
	dc_major->base_ptr = dc_major->current_ptr = (void*) &(ell->major);
	dc_major->step_size = sizeof(Xgli_ell_data);
    
	dc_minor->base_ptr = dc_minor->current_ptr = (void*) &(ell->minor);
	dc_minor->step_size = sizeof(Xgli_ell_data);
    
	dc_rot_angle->base_ptr = dc_rot_angle->current_ptr 
	    = (void*) &(ell->rot_angle);
	dc_rot_angle->step_size = sizeof(Xgli_ell_data);
    
	dc_vclip_bounds = viewGrpItf->getVclipBoundsDc();
    
	pt.pt_type = XGL_PT_F2D;
	pt.pt.f2d = &center;
    
	// Loop over input circle list
	//
	i = num_circles;	// i is the counter for input circle list
	j = 0;			// j is the counter for output ellipse list
	cur_ell = ell;
	while (i--) {
    
	    // Transform circle to DC according to data type
	    //
	    switch (circle_data_type) {
		case XGL_MULTICIRCLE_I2D:
		    {
			Xgl_pt_flag_i2d*	ptr;
    
			ptr = (Xgl_pt_flag_i2d*)(mc_center->current_ptr);
			center.x = (float) ptr->x;
			center.y = (float) ptr->y;
			mc_to_dc->point(&pt);
			flag = ptr->flag;
			radius = (float)(*(Xgl_usgn32*)
						(mc_radius->current_ptr));
		    }
		    break;
		case XGL_MULTICIRCLE_F2D:
		    {
			Xgl_pt_flag_f2d*	ptr;
    
			ptr = (Xgl_pt_flag_f2d*)(mc_center->current_ptr);
			center.x = (float) ptr->x;
			center.y = (float) ptr->y;
			mc_to_dc->point(&pt);
			flag = ptr->flag;
			radius = (float)(*(float*)(mc_radius->current_ptr));
		    }
		    break;
		case XGL_MULTICIRCLE_D2D:
		    {
			Xgl_pt_flag_d2d*	ptr;
    
			ptr = (Xgl_pt_flag_d2d*)(mc_center->current_ptr);
			center.x = (float) ptr->x;
			center.y = (float) ptr->y;
			mc_to_dc->point(&pt);
			flag = ptr->flag;
			radius = (float)(*(double*)(mc_radius->current_ptr));
		    }
		    break;
		default:
		    break;
	    }
    
	    // Compute bounding box of ellipse in DC
	    //
	    dc_ell_bounds.xmin = norm_ell.bounds.xmin * radius + center.x;
	    dc_ell_bounds.xmax = norm_ell.bounds.xmax * radius + center.x;
	    dc_ell_bounds.ymin = norm_ell.bounds.ymin * radius + center.y;
	    dc_ell_bounds.ymax = norm_ell.bounds.ymax * radius + center.y;
    
	    // Ignore trivially rejected circles based on bounding box.
	    //
	    if ((dc_ell_bounds.xmin < dc_vclip_bounds.xmax) &&
		(dc_ell_bounds.xmax > dc_vclip_bounds.xmin) &&
		(dc_ell_bounds.ymin < dc_vclip_bounds.ymax) &&
		(dc_ell_bounds.ymax > dc_vclip_bounds.ymin)) {
    
		// Completely or partially accepted.
    
		if ((dc_ell_bounds.xmin >= dc_vclip_bounds.xmin) &&
		    (dc_ell_bounds.xmax <= dc_vclip_bounds.xmax) &&
		    (dc_ell_bounds.ymin >= dc_vclip_bounds.ymin) &&
		    (dc_ell_bounds.ymax <= dc_vclip_bounds.ymax)) {
	
		    // Trivially accepted: prepare to render an ellipse.
		    // TODO: render small circles as markers.
		    //
		    cur_ell->center.x = center.x;
		    cur_ell->center.y = center.y;
		    cur_ell->center.flag = flag;
		    cur_ell->major = (Xgl_usgn32) (norm_ell.major * radius);
		    cur_ell->minor = (Xgl_usgn32) (norm_ell.minor * radius);
		    cur_ell->rot_angle = norm_ell.rot_angle;
		    cur_ell++;
		    j++;
		}
		else {
    
		    // Partially accepted: need to clip.
		    // Flush the trivially accepted ones first.
		    //
		    if (j > 0) {
			dc_list->setNumConics(j);
			itfMgr->li2MultiEllipse(circle_data, FALSE, 
						do_retained);
			cur_ell = ell;
			j = 0;
		    }
    
		    // A geometric clipper that decomposes a clipped ellipse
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
    
		    prim_pl.current_num_points = 0;
		    pl.num_pts = 0;
		    pl.pt_type = XGL_PT_FLAG_I2D;
		    pl.bbox = NULL;
    
		    // The perimeter of an ellipse has no closed-form solution.
		    // An upper bound is 2 * pi * sqrt((a*a + b*b)/2), where
		    // a is the major axis and b is the minor axis.  The
		    // approximation is exact for a circle, and the error 
		    // increases to 11% as b/a decreases to 0.  Pull out 
		    // the 2 from the square root and fold the constant to 
		    // 5.0 to allow for a safety margin of at least 20%.
		    //
		    max_num_pts = (Xgl_usgn32) (5.0 * radius *
				    sqrt (norm_ell.lambda0 + norm_ell.lambda1));
		    pl.pts.flag_i2d = (Xgl_pt_flag_i2d*)
			new Xgl_pt_flag_i2d [max_num_pts];
		    prim_pl.geom_ptr.step_size = sizeof(Xgl_pt_flag_i2d);
		    prim_pl.flag_ptr.step_size = sizeof(Xgl_pt_flag_i2d);
		    prim_pl.flag_ptr.base_ptr = prim_pl.flag_ptr.current_ptr 
					= &(pl.pts.flag_i2d[0].flag);
		    prim_pl.geom_ptr.base_ptr = prim_pl.geom_ptr.current_ptr
					= &(pl.pts.flag_i2d[0].x);
		    center_pt.x = center.x;
		    center_pt.y = center.y;
		    center_pt.flag = flag;
		    createEllipticalArc (&center_pt, 
					 (int)(norm_ell.major * radius), 
					 (int)(norm_ell.minor * radius),
					 norm_ell.rot_angle, 
					 0.0, 2.0 * M_PI, &prim_pl);
		    pl.num_pts = prim_pl.current_num_points;
		    primData.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, 
					&pl, NULL);
		    primData.setProcessFlags(XGLI_CLOSE_FLAG);
		    viewGrpItf->pushCurCoordSys();
		    viewGrpItf->setCurCoordSys(XGLI_LI1_2D_COORD_SYS_DC);
		    itfMgr->li1Polygon(&primData, FALSE, do_retained);
		    viewGrpItf->popCurCoordSys();
		    primData.unsetProcessFlags(XGLI_CLOSE_FLAG);
		    XGLI_DELETE(pl.pts.flag_i2d);
		}
	    }
	    XGLI_INCR(mc_center->current_ptr, void*, mc_center->step_size);
	    XGLI_INCR(mc_radius->current_ptr, void*, mc_radius->step_size);
	}
    
	if (j > 0) {
	    dc_list->setNumConics(j);
	    itfMgr->li2MultiEllipse(circle_data, FALSE, do_retained);
	    cur_ell = ell;
	    j = 0;
	}
    
	XGLI_DELETE(ell);
    }

    return 1;
}


/****
 *
 * Transforms a unit circle and calculates the parameters of the
 * resulting ellipse.
 *
 ***/
void XglSwpCtx2dDef::transformUnitCircle (Xgli_ellipse& norm, 
					  XglTransform* trans)
{
    TRACE("XglSwpCtx2dDef::transformUnitCircle");

    const Xgli_matrix_f3x3*	matrix;

    matrix = (const Xgli_matrix_f3x3*) trans->getMatrix();

    // The translation factors are not used.
    //
    norm.unitary[2][0] = norm.unitary[2][1] = 0.0;

    // If the determinant is negative, then the number of reflections
    // (negative scale factors) is odd.
    //
    norm.odd_reflections = (((*matrix)[0][0] * (*matrix)[1][1]) <
			    ((*matrix)[0][1] * (*matrix)[1][0]))
				? TRUE
				: FALSE;

    // Check matrix to see if transformed circle is a circle or ellipse.
    //
    if (trans->getMemberRecord() & XGL_TRANS_GROUP_ANGLE_PRESERV) {

	// Matrix preserves angles: Transformed circle is a circle
	//
	norm.shape = XGLI_CONIC_SHAPE_CIRCLE;
	norm.major = norm.minor = trans->getIsotropicScale();
	norm.lambda0 = norm.lambda1 = norm.major * norm.major;
	norm.rot_angle = 0.0;
	norm.unitary[0][0] = norm.unitary[1][1] = 1.0;
	norm.unitary[0][1] = norm.unitary[1][0] = 0.0;
	norm.bounds.xmin = norm.bounds.ymin = -norm.major;
	norm.bounds.xmax = norm.bounds.ymax =  norm.major;
	norm.xmax_slope = 0.0;
	norm.ymax_slope_inv = 0.0;
    }
    else {
	// Detailed analysis required to determine shape of transformed circle.
	//
	Xgl_matrix_f2d	sym;		// Symmetric matrix
	float		temp0, temp1;

	sym[0][0] = (*matrix)[0][0] * (*matrix)[0][0] +
		    (*matrix)[1][0] * (*matrix)[1][0];
	sym[1][1] = (*matrix)[0][1] * (*matrix)[0][1] +
		    (*matrix)[1][1] * (*matrix)[1][1];
	sym[0][1] =
	sym[1][0] = (*matrix)[0][0] * (*matrix)[0][1] +
		    (*matrix)[1][0] * (*matrix)[1][1];

	temp0 = (sym[0][0] + sym[1][1]) / 2.0;
	temp1 = sqrt (temp0 * temp0 - (sym[0][0] * sym[1][1] -
				       sym[0][1] * sym[1][0]));

	norm.lambda0 = temp0 + temp1;
	norm.lambda1 = temp0 - temp1;

	norm.major = sqrt (norm.lambda0);
	norm.minor = sqrt (norm.lambda1);

	if (norm.lambda0 == 0.0) {

	    // Major axis == 0.0 (and by implication, minor axis == 0.0):
	    // Transformed circle is a point; just render one as a dot marker.
	    //
	    norm.shape = XGLI_CONIC_SHAPE_CIRCLE;
	    norm.rot_angle = 0.0;
	    norm.unitary[0][0] = norm.unitary[1][1] = 1.0;
	    norm.unitary[0][1] = norm.unitary[1][0] = 0.0;
	    norm.bounds.xmin = norm.bounds.ymin = 0.0;
	    norm.bounds.xmax = norm.bounds.ymax = 0.0;
	    norm.xmax_slope = 0.0;
	    norm.ymax_slope_inv = 0.0;
	}
	else {
	    temp0 = (norm.lambda0 - norm.lambda1) / norm.lambda0;
	    if (XGLI_EQUAL_ZERO(temp0, XGLI_FLOAT_PRECISION)) {

	        // Major axis == minor axis: Transformed circle is a circle.
		//
		norm.shape = XGLI_CONIC_SHAPE_CIRCLE;
		norm.rot_angle = 0.0;
		norm.unitary[0][0] = norm.unitary[1][1] = 1.0;
		norm.unitary[0][1] = norm.unitary[1][0] = 0.0;
		norm.bounds.xmin = norm.bounds.ymin = -norm.major;
		norm.bounds.xmax = norm.bounds.ymax =  norm.major;
		norm.xmax_slope = 0.0;
		norm.ymax_slope_inv = 0.0;
	    }
	    else {
		// Transformed circle is an ellipse.
		//
		temp0 = (norm.lambda0 - sym[0][0]) / norm.lambda0;
		if (XGLI_EQUAL_ZERO(temp0, XGLI_FLOAT_PRECISION)) {

		    // Ellipse has major axis aligned with x axis.
		    //
		    norm.shape = XGLI_CONIC_SHAPE_ALIGNED_ELLIPSE;
		    norm.rot_angle = 0.0;
		    norm.unitary[0][0] = norm.unitary[1][1] = 1.0;
		    norm.unitary[0][1] = norm.unitary[1][0] = 0.0;
		    norm.bounds.xmin = -norm.major;
		    norm.bounds.xmax =  norm.major;
		    norm.bounds.ymin = -norm.minor;
		    norm.bounds.ymax =  norm.minor;
		    norm.xmax_slope = 0.0;
		    norm.ymax_slope_inv = 0.0;
		}
		else {
		    temp0 = (norm.lambda0 - sym[1][1]) / norm.lambda0;
		    if (XGLI_EQUAL_ZERO(temp0, XGLI_FLOAT_PRECISION)) {

			// Ellipse has major axis aligned with y axis.
			//
			norm.shape = XGLI_CONIC_SHAPE_ALIGNED_ELLIPSE;
			norm.rot_angle = M_PI / 2.0;
			norm.unitary[0][0] =  0.0;
			norm.unitary[0][1] =  1.0;
			norm.unitary[1][0] = -1.0;
			norm.unitary[1][1] =  0.0;
			norm.unitary[0][0] = norm.unitary[1][1] = 1.0;
			norm.unitary[0][1] = norm.unitary[1][0] = 0.0;
			norm.bounds.xmin = -norm.minor;
			norm.bounds.xmax =  norm.minor;
			norm.bounds.ymin = -norm.major;
			norm.bounds.ymax =  norm.major;
			norm.xmax_slope = 0.0;
			norm.ymax_slope_inv = 0.0;
		    }
		    else {
			// Ellipse is rotated.
			//
			float		temp2, temp3;

			norm.shape = XGLI_CONIC_SHAPE_ROTATED_ELLIPSE;
			norm.rot_angle = atan ((norm.lambda0 - sym[0][0])
						 / sym[0][1]);

			norm.unitary[0][0] = cos(norm.rot_angle);
			norm.unitary[0][1] = sin(norm.rot_angle);
			norm.unitary[1][0] = -norm.unitary[0][1];
			norm.unitary[1][1] =  norm.unitary[0][0];

			temp0 = - ( norm.unitary[0][0] * norm.unitary[0][1] 
					/ norm.lambda0 +
				    norm.unitary[1][0] * norm.unitary[1][1] 
					/ norm.lambda1 );

			temp1 = temp0 / ( norm.unitary[0][0] * 
					  norm.unitary[0][0] / norm.lambda0 +
					  norm.unitary[1][0] * 
					  norm.unitary[1][0] / norm.lambda1 );

			norm.ymax_slope_inv = temp1;

			temp2 = norm.unitary[0][0] * temp1 + norm.unitary[0][1];
			temp3 = norm.unitary[1][0] * temp1 + norm.unitary[1][1];

			norm.bounds.ymax =
			    1.0 / sqrt ( temp2 * temp2 / norm.lambda0 +
					 temp3 * temp3 / norm.lambda1 );

			norm.bounds.ymin = - norm.bounds.ymax;

			temp1 = temp0 / ( norm.unitary[0][1] * 
					  norm.unitary[0][1] / norm.lambda0 +
					  norm.unitary[1][1] * 
					  norm.unitary[1][1] / norm.lambda1 );

			norm.xmax_slope = temp1;

			temp2 = norm.unitary[0][0] + temp1 * norm.unitary[0][1];
			temp3 = norm.unitary[1][0] + temp1 * norm.unitary[1][1];

			norm.bounds.xmax =
			    1.0 / sqrt ( temp2 * temp2 / norm.lambda0 +
					 temp3 * temp3 / norm.lambda1 );

			norm.bounds.xmin = - norm.bounds.xmax;
		    }
		}
	    }
	}
    }
}
