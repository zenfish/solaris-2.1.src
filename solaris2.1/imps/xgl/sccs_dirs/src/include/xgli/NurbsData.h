/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSDATA_H
#define _XGLI_NURBSDATA_H

#pragma ident	"@(#)NurbsData.h	1.5	92/10/23 SMI"	/* SOURCE	*/

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */


#include "xgl/xgl.h"

class XglNurbsCurveData {
public:
	XglNurbsCurveData(Xgl_nurbs_curve*, Xgl_bounds_f1d*, 
			  Xgl_curve_color_spline*);

	Xgl_nurbs_curve* curve;
	Xgl_bounds_f1d* range;
	Xgl_curve_color_spline* cspline;
};

class XglNurbsSurfData {
public:
	XglNurbsSurfData(Xgl_nurbs_surf*, Xgl_trim_loop_list*, 
			 Xgl_nurbs_surf_simple_geom*, Xgl_surf_color_spline*, 
			 Xgl_surf_data_spline_list*);

	Xgl_nurbs_surf* surface;
	Xgl_trim_loop_list* trimming;
	Xgl_nurbs_surf_simple_geom* hints;
	Xgl_surf_color_spline* cspline;	
	Xgl_surf_data_spline_list* dspline;
};
#endif  /* _XGLI_NURBSDATA_H */
