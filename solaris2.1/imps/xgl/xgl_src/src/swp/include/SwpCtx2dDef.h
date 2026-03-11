/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _SWPCTX2DDEF_H
#define _SWPCTX2DDEF_H

#pragma ident	"@(#)SwpCtx2dDef.h	1.17	92/10/23 SMI"

#include "xgli/SwpCtx2d.h"
#include "xgli/Li3Structs2d.h"
#include "xgli/PrimData.h"
#include "xgli/ConicData2d.h"
#include "SwpUtils.h"
#include "SwpClipUtils.h"

class XglPrimData;
class XglNurbsCurveData;
class XglNurbsSurfData;
class XglRaster;
class XglMarker;


class XglSwpCtx2dDef : public XglSwpCtx2d {
    friend XglSwpLibDef;
private:
    inline XglSwpCtx2dDef(XglContext2d*);
  //
  // Software-pipeline Dependent LI Primitives
  //
    virtual int li1NewFrame(Xgl_boolean do_retained = FALSE);
    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*, 
                         Xgl_boolean do_retained = FALSE);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*,
				 Xgl_boolean do_retained = FALSE);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*,
				 Xgl_boolean do_retained = FALSE);
    virtual int li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*, 
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li1MultiArc(XglConicData2d*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1MultiCircle(XglConicData2d*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1MultiRectangle(XglRectData2d*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1MultiMarker(XglPrimData*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1NurbsCurve(XglNurbsCurveData*, void*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1Polygon(XglPrimData*,
                           Xgl_boolean do_retained = FALSE);

    virtual int li2MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li2MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li2GeneralPolygon(XglPrimData*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li2MultiDot(XglPrimData*, 
                            Xgl_boolean do_retained = FALSE);
    virtual int li2MultiRect(XglRectData2d*,
                             Xgl_boolean do_retained = FALSE);
    virtual int li2MultiEllipse(XglConicData2d*,
                                Xgl_boolean do_retained = FALSE);
    virtual int li2MultiEllipticalArc(XglConicData2d*,
                                      Xgl_boolean do_retained = FALSE);

	// ....

    //
    //  Internal utility functions
    //
    void	clipPolygon(Xgli_point_list*, Xgli_point_list*);
    void	clipPline(Xgli_point_list*, Xgli_point_list*);
    int		transformPgonF2d(Xgli_point_list*, Xgli_point_list*);
    int		transformPgonI2d(Xgli_point_list*, Xgli_point_list*);
    int		transformPlineF2d(Xgli_point_list*, Xgli_point_list*);
    int		transformPlineI2d(Xgli_point_list*, Xgli_point_list*);
    int		transformMarkerF2d(Xgli_point_list*, Xgli_point_list*);
    int		transformMarkerI2d(Xgli_point_list*, Xgli_point_list*);
    int		transformMarkerF2h(Xgli_point_list*, Xgli_point_list*);
    int		transformMarkerI2h(Xgli_point_list*, Xgli_point_list*);
    void	renderMarkerPline(XglMarker*, XglPrimData*, Xgl_boolean);

    int         pickMarker(Xgli_point_list*);
    int         pickPolyline(Xgli_point_list*, Xgl_boolean);
    int         pickPolygon(Xgl_usgn32, Xgli_point_list*);
    int		pickCircle(Xgl_pt_f2d aperture[4], Xgl_pt_flag_f2d& center, 
			   float radius);

    // Scan convert a general polygon
    void renderGeneralPolygon(
	Xgl_usgn32,			// number of boundaries
	const Xgli_point_list*,		// Point lists
	const Xgl_color*,		// Facet color
	Xgl_boolean);			// do_retained flag for itfMgr

    void createEllipticalArc(
	Xgl_pt_flag_f2d*,		// center point in DC
	int, int,			// major and minor axes
	float, float, float,		// rotation, start and end  angle in 
					// radian
	Xgli_point_list*);		// place to hold output points

    void transformUnitCircle(
	Xgli_ellipse&,		// ellipse parameters of transformed unit circle
	XglTransform*);		// transform applied to unit circle

    static Xgli_span_2d       span[SWP_MAX_SPAN];  // reuse for span list call
    static Xgli_span_list_2d  spanList;            // resue for span list call

    Xgli_2d_clip_ctx          clip_ctx;
};



XglSwpCtx2dDef::XglSwpCtx2dDef(XglContext2d* context) : XglSwpCtx2d(context)
{
    TRACE("XglSwpCtx2dDef::XglSwpCtx2dDef");

    spanList.spans = span;	// cheap enough to just do it for every object

    //
    //  Init the clip-context.
    //
    clip_ctx.pointers_bucket_0 = NULL;
    clip_ctx.pointers_bucket_1 = NULL;
    clip_ctx.pts_bucket = NULL;
    clip_ctx.pointers_bucket_0_max = 0;
    clip_ctx.pointers_bucket_1_max = 0;
    clip_ctx.pts_bucket_index = 0;
    clip_ctx.pts_bucket_max = 0;
}

#endif  /* _SWPCTX2DDEF_H */
