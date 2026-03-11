/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UTILS3D_H
#define _XGLI_UTILS3D_H

#pragma ident	"@(#)Utils3d.h	1.19	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Context3d.h"


class XglViewGrp3dItf;
class XglConicData3d;
class XglConicList3d;
class XglPrimData;


// Pgon Orientation
#define XGLI_PGON_ORIENT_CW	0
#define XGLI_PGON_ORIENT_CCW	1



// Normal Utilities

extern int XgliUtComputeFn(Xgl_operator,Xgl_geom_normal, Xgl_boolean,
                           Xgl_usgn32, Xgl_usgn32,Xgli_api_data*, Xgl_pt_f3d*);

extern int XgliUtComputeMspFn(Xgl_geom_normal, Xgl_boolean, Xgli_api_data*, 
                              Xgl_pt_f3d*);

extern int XgliUtComputePolygonFn(Xgl_geom_normal, Xgl_boolean, Xgli_api_data*, 
				  Xgl_pt_f3d*);

extern int XgliUtComputeTstripFn(Xgl_geom_normal, Xgl_boolean, Xgli_api_data*, 
				Xgl_pt_f3d*);
extern int XgliUtComputeTstripFnPl(Xgl_geom_normal, Xgl_boolean,
                                   Xgli_point_list*, Xgl_tlist_flags, Xgl_pt_f3d*);
extern int XgliUtComputeTstarFn(Xgl_geom_normal, Xgl_boolean, Xgli_api_data*, 
				Xgl_pt_f3d*);
extern int XgliUtComputeTstarFnPl(Xgl_geom_normal, Xgl_boolean,
                                  Xgli_point_list*, Xgl_tlist_flags, Xgl_pt_f3d*);
extern int XgliUtComputeIndepTriFn(Xgl_geom_normal, Xgl_boolean, Xgli_api_data*,                                   Xgl_pt_f3d*);
extern int XgliUtComputeIndepTriFnPl(Xgl_geom_normal, Xgl_boolean,
                                     Xgli_point_list*, Xgl_tlist_flags, Xgl_pt_f3d*);
 
extern int XgliUtComputeQuadMeshFn(Xgl_geom_normal,Xgl_boolean, Xgl_usgn32,
				   Xgl_usgn32, Xgli_api_data*,Xgl_pt_f3d*);
extern int XgliUtComputeVnReverse(Xgli_api_data*, Xgl_pt_f3d*);
extern int XgliUtComputeFnReverse(Xgli_api_data*, Xgl_usgn32,Xgl_pt_f3d*);


// Utility for calculating Z buffer offset 
extern void XgliUtComputeZTolerance(const Xgli_point_list*, float*);

// Calculation of 3d cwccw flag
extern int XgliUtCalc3dTriOrientation(Xgl_pt_f3d*, Xgl_pt_f3d*, Xgl_pt_f3d*,
				Xgl_pt_f3d*);

extern Xgli_surf_attr_3d*  XgliUtFaceDistinguish(XglContext3d*,
						 Xgl_pt_f3d*, Xgl_pt_f3d*);

extern void XgliUtGetZCompFunc(Xgl_z_comp_method	method,
			      Xgl_boolean  (**func)(Xgl_usgn32,Xgl_usgn32));

// Accumulation Utilities

extern void XgliUtAccumulate(const XglPixRectMem*,const Xgl_bounds_i2d*,float,
                      float, XglPixRectMem*, const Xgl_pt_i2d*);

extern void XgliUtPixRect48to32(XglPixRectMem*,const Xgl_bounds_i2d*, 
                                const XglPixRectMem*,const Xgl_pt_i2d*);





// Lighting Utilities

extern void  XgliUtCalcLightingRgb(
    XglContext3d*            ctx,		// Current context
    XglViewGrp3dItf*         view_grp,		// xforms/lights etc.
    Xgl_color*               color_in,		// Original diffuse color
    Xgl_pt_f3d*              normal,		// MC object (facet or vtx) nrm
    Xgl_pt_f3d*               pt,		// MC object position
    const Xgli_surf_attr_3d*  surf,		// Surf attrs to use
    Xgl_boolean		     front_flag,	// Front/back facing?
    Xgl_color*               color_out);	// New color

extern void  XgliUtCalcLightingIndex(
    XglContext3d*             ctx,		// Current context
    XglViewGrp3dItf*          view_grp,		// xforms/lights etc.
    Xgl_color*                color_in,		// Original diffuse color
    Xgl_pt_f3d*               normal,		// MC object (facet or vtx) nrm
    Xgl_pt_f3d*               pt,		// MC object position
    const Xgli_surf_attr_3d*  surf,		// Surf attrs to use
    Xgl_boolean		      front_flag,	// Front/back facing?
    Xgl_color*                color_out); 	// New color



// Depth Cueing utilities
extern void XgliUtCalcDcueRgb(
    XglContext3d*       ctx3d,		// Current context
    XglViewGrp3dItf*    view_itf,       // view itf for dcue planes in DC
    Xgl_color*          color_in, 	// input color
    float               z,              // z of the pt    
    Xgl_color*          color_out); 	// New color


extern void XgliUtCalcDcueIndex(
    XglContext3d*       ctx3d,		// Current context
    XglViewGrp3dItf*    view_itf,       // view itf for dcue planes in DC
    Xgl_color*          color_in,	// input color
    float               z,              // z of the pt    
    Xgl_color*          color_out); 	// New color

//
//  Model clippers
//

extern Xgl_sgn32 XgliUtModelClipMpline(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_api_data*,
    Xgli_api_data*);

extern Xgl_sgn32 XgliUtModelClipMarker(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_api_data*,
    Xgli_api_data*);

extern Xgl_sgn32 XgliUtModelClipPgon(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_api_data*,
    Xgli_api_data*);

extern Xgl_sgn32 XgliUtModelClipTstrip(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_api_data*,
    Xgli_api_data*);


//
// 3D circle/arc/ellipses utilities
//

extern Xgl_sgn32 XgliUtMellaToPline(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicData3d*,
    XglPrimData*);

extern void XgliUtCalcSingleCircle(
    float*,
    Xgl_sgn32);

extern void XgliUtCalcDoubleCircle(
    float*,
    Xgl_sgn32,
    float);

extern Xgl_sgn32 XgliUtVdcCircleApprox(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtWcCircleApprox(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtDcCircleApprox(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtAnnCircleApprox(
    XglContext3d*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtVdcEllArcApprox(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtWcEllArcApprox(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtDcEllArcApprox(
    XglContext3d*,
    XglViewGrp3dItf*,
    XglConicList3d*);

extern Xgl_sgn32 XgliUtAnnEllArcApprox(
    XglContext3d*,
    XglConicList3d*);

#endif /* _XGLI_UTILS3D_H */

