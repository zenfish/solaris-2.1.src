/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NurbsData.cc	1.5	92/10/23 SMI"	/* SOURCE	*/


/*
 *  Internal Nurbs data class definitions
 */

#include "xgl/xgl.h"
#include "xgli/NurbsData.h"

XglNurbsCurveData::XglNurbsCurveData(Xgl_nurbs_curve* incurve, 
				     Xgl_bounds_f1d* inrange, 
                          	     Xgl_curve_color_spline* incolor)
{
	curve = incurve;
	range = inrange;
	cspline = incolor;
}

XglNurbsSurfData::XglNurbsSurfData(Xgl_nurbs_surf* insurf, 
				   Xgl_trim_loop_list* intrim, 
                         	   Xgl_nurbs_surf_simple_geom* inhint, 
				   Xgl_surf_color_spline* incolor,
                         	   Xgl_surf_data_spline_list* indata)
{
	surface = insurf;
	trimming = intrim;
	hints = inhint;
	cspline = incolor;
	dspline = indata;
}
