
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)GtLi3.cc 1.11 92/10/23"

#ifndef _SOLARIS1
#	include <sys/types.h>
#endif

#include <math.h>
#include <malloc.h>
#include <xgli/Drawable.h>
#include <xgli/RasterWin.h>
#include <xgli/PrimData.h>
#include <xgli/Context.h>
#include <xgli/Context2d.h>
#include <xgli/Context3d.h>
#include <xgli/FixedPoint.h>
#include <xgli/Cmap.h>
#include <xgli/LinePattern.h>
#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx2dGt.h"
#include "DpCtx3dGt.h"
#include "DpCtxShareGt.h"
#include "GtUtils.h"
#include "GtCode.h"

static void
set2dLi3View (Hk_view *vp,
Xgl_usgn32 xmin, Xgl_usgn32 ymin,
Xgl_usgn32 xmax, Xgl_usgn32 ymax,
Xgl_vdc_orientation orient)
{
	gtIdentity (vp->vt);
    gtIdentity (vp->ivt);
	vp->vt[HKM_0_0] = 2.0 / (xmax - xmin);
	vp->vt[HKM_3_0] = 1.0 - xmax * vp->vt[HKM_0_0];
	if (orient == XGL_Y_UP_Z_TOWARD) {
		vp->vt[HKM_1_1] = 2.0 / (ymax - ymin);
		vp->vt[HKM_3_1] = 1.0 - ymax * vp->vt[HKM_1_1];
	}
	else {
		vp->vt[HKM_1_1] = -(2.0 / (ymax - ymin));
		vp->vt[HKM_3_1] = 1.0 - ymin * vp->vt[HKM_1_1];
	}
	vp->vt[HKM_2_2] = 0.0;
	vp->vt[HKM_3_2] = 0.0;

	// TODO: inverse
}

static void
set3dLi3View (Hk_view *vp,
Xgl_usgn32 xmin, Xgl_usgn32 ymin, Xgl_usgn32 zmin,
Xgl_usgn32 xmax, Xgl_usgn32 ymax, Xgl_usgn32 zmax,
Xgl_vdc_orientation orient)
{
	gtIdentity (vp->vt);
    gtIdentity (vp->ivt);
	vp->vt[HKM_0_0] = 2.0 / (xmax - xmin);
	vp->vt[HKM_3_0] = 1.0 - xmax * vp->vt[HKM_0_0];
	if (orient == XGL_Y_UP_Z_TOWARD) {
		vp->vt[HKM_1_1] = 2.0 / (ymax - ymin);
		vp->vt[HKM_3_1] = 1.0 - ymax * vp->vt[HKM_1_1];
		vp->vt[HKM_2_2] = 2.0 / (zmax - zmin);
		vp->vt[HKM_3_2] = 1.0 - zmax * vp->vt[HKM_2_2];
	}
	else {
		vp->vt[HKM_1_1] = -(2.0 / (ymax - ymin));
		vp->vt[HKM_3_1] = 1.0 - ymin * vp->vt[HKM_1_1];
		vp->vt[HKM_2_2] = -(2.0 / (zmax - zmin));
		vp->vt[HKM_3_2] = 1.0 - zmin * vp->vt[HKM_2_2];
	}

	// TODO: inverse
}

void
XglDpCtx3dGt::li3MultiDot(const XglPrimData *pd,
                 const Xgl_color *col,
                 Xgl_boolean*)
{
	int format;
    INTRACE("XglDpCtx3dGt::li3MultiDot");
    if (!(updateStatus & PixelMapping)) {

        // set pixel mapping
		gtIdentity (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->gtInfo.shadCtx.s.lmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.lmt);
        hardware->concludePrim (FALSE);

		gtIdentity (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->gtInfo.shadCtx.s.gmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.gmt);
        hardware->concludePrim (FALSE);

		const Xgl_bounds_d3d bnds =
        ((XglContext3d*)(XglDpCtxShareGt::ctx))->getDcViewport();

        set3dLi3View (&(hardware->gtInfo.shadCtx.s.view),
		bnds.xmin, bnds.ymin, bnds.zmin,
		bnds.xmax, bnds.ymax, bnds.zmax,
        XglDpCtxShareGt::ctx->getVdcOrientation());

        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
		sizeof (Hk_view) >> 2,
        (const int *)&(hardware->gtInfo.shadCtx.s.view), FALSE);
        updateStatus |= PixelMapping;
    }
	// get point list
	XglLevel *level = ((XglPrimData *)pd)->getCurrentLevel();
	Xgli_point_list *pl = level->getPointLists();
	int npl = (int) level->getNumPointLists();

	// set dot marker type
	int null = 0;
	hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_TYPE), 1, &null, FALSE);

	// set color
	if (col) {
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_COLOR),
		sizeof(Xgl_color) >> 2, (const int*)&(col->rgb), FALSE);
	}
	else {
		format = HK_LINE_XYZ_RGB;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_GEOM_FORMAT),
		1, &format, FALSE);
	}
	// post dot markers
	for (int i = 0; i < npl; i++, pl++) {
		Xgl_usgn32 np = pl->current_num_points;
		Xgl_usgn32 pType = pl->pt_type; // TODO
		// TODO: need to interleave data for other point types
		hardware->post ((int)(XGLI_DLX_OP_POLYMARKER|XGLI_DLX_AM_IMMEDIATE|np),
		(int)((sizeof(Xgl_pt_f3d) * np) >> 2), (int*)(pl->geom_ptr.base_ptr),
		TRUE);
	}

    OUTRACE("XglDpCtx3dGt::li3MultiDot Done");
}

Xgl_usgn32
XglDpCtx3dGt::li3Vector(const Xgli_vector_3d *v,
                 const Xgl_color* col,
                 Xgl_boolean*)
{
	int format, shadMeth;
    INTRACE("XglDpCtx3dGt::li3Vector");

    if (!(updateStatus & PixelMapping)) {

        // set pixel mapping
		gtIdentity (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->gtInfo.shadCtx.s.lmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.lmt);
        hardware->concludePrim (FALSE);

		gtIdentity (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->gtInfo.shadCtx.s.gmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.gmt);
        hardware->concludePrim (FALSE);

		const Xgl_bounds_d3d bnds =
        ((XglContext3d*)(XglDpCtxShareGt::ctx))->getDcViewport();

        set3dLi3View (&(hardware->gtInfo.shadCtx.s.view),
		bnds.xmin, bnds.ymin, bnds.zmin,
		bnds.xmax, bnds.ymax, bnds.zmax,
        XglDpCtxShareGt::ctx->getVdcOrientation());

        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
		sizeof (Hk_view) >> 2,
        (const int *)&(hardware->gtInfo.shadCtx.s.view), FALSE);
        updateStatus |= PixelMapping;
    }
	if (!v->draw_last_pixel) {
		// save last pixel value
	}
	// TODO: set rop and plane masks
	Hk_rgb rgb;
	if (col) {
		(this->*colCvt)(col, &rgb);
        // post color
		UpdateState (hki_line_color, HK_LINE_COLOR, rgb);

    	// draw vector
		Xgl_pt_f3d vec[2];
		vec[0] = *(v->p1);
		vec[1] = *(v->p2);
		hardware->post (XGLI_DLX_OP_POLYLINE|XGLI_DLX_AM_IMMEDIATE|2, 6,
		(int*)vec, TRUE);
	}
	else {
		format = HK_LINE_XYZ_RGB;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_LINE_GEOM_FORMAT),
		1, &format, FALSE);
		shadMeth = HK_LINE_SHADING_INTERPOLATE;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_LINE_SHADING_METHOD),
		1, &shadMeth, FALSE);

    	// draw vector
		Xgl_pt_color_f3d vec[2];
		vec[0].x = v->p1->x; vec[0].y = v->p1->y; vec[0].z = v->p1->z;
		(this->*colCvt) (v->p1_color, (Hk_rgb*)&vec[0].color);

		vec[1].x = v->p2->x; vec[1].y = v->p2->y; vec[1].z = v->p2->z;
		(this->*colCvt) (v->p2_color, (Hk_rgb*)&vec[1].color);

		hardware->post (XGLI_DLX_OP_POLYLINE|XGLI_DLX_AM_IMMEDIATE|2, 12,
		(int*)vec, FALSE);
		format = HK_LINE_XYZ;
		shadMeth = HK_LINE_SHADING_NONE;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_LINE_SHADING_METHOD),
		1, &shadMeth, FALSE);
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_LINE_GEOM_FORMAT),
		1, &format, TRUE);
	}
    if (!v->draw_last_pixel) {
        // restore last pixel value
    }
    float w = fabs(v->p1->x - v->p2->x); 
    float h = fabs(v->p1->y - v->p2->y); 
    Xgl_usgn32 nPxls = w > h ? w : h;
    OUTRACE("XglDpCtx3dGt::li3Vector Done");
    return nPxls;
}

void
XglDpCtx3dGt::li3MultiSpan(const Xgli_span_list_3d *spans,
                  const Xgl_color *col,
                  Xgl_boolean*)
{
    INTRACE("XglDpCtx3dGt::li3MultiSpan");
	int format, bufSz = 0;
	float *buf = NULL;

	if (!(updateStatus & PixelMapping)) {

        // set pixel mapping
		gtIdentity (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->gtInfo.shadCtx.s.lmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.lmt);
        hardware->concludePrim (FALSE);

		gtIdentity (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->gtInfo.shadCtx.s.gmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.gmt);
        hardware->concludePrim (FALSE);

		const Xgl_bounds_d3d bnds =
        ((XglContext3d*)(XglDpCtxShareGt::ctx))->getDcViewport();

        set3dLi3View (&(hardware->gtInfo.shadCtx.s.view),
		bnds.xmin, bnds.ymin, bnds.zmin,
		bnds.xmax, bnds.ymax, bnds.zmax,
        XglDpCtxShareGt::ctx->getVdcOrientation());

		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
		sizeof (Hk_view) >> 2,
		(const int *)&(hardware->gtInfo.shadCtx.s.view), FALSE);
		updateStatus |= PixelMapping;
	}
	// set color
	if (col) {
		Hk_rgb clr;
        switch (colorMode) {
            case Index_8:
            // map pixel value to hawk float
            clr.r = clr.g = clr.b = idx2Float[col->index];
            // post color
            UpdateState (hki_line_color, HK_LINE_COLOR, clr);
            break;
            case Index_24:
            break;
            case Rgb_8:
            break;
            case Rgb_24:
            UpdateState (hki_line_color, HK_LINE_COLOR, col->rgb);
            break;
            default: break; // TODO: error
        }
	}
	else {
		// set dot marker type
		int null = 0;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_TYPE), 1, &null, FALSE);

		// set geom format
		format = HK_LINE_XYZ_RGB;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_GEOM_FORMAT),
		1, &format, FALSE);
	}
	// foreach span
	Xgli_span_3d *span = spans->spans;
	for (int i = 0; i < spans->num_spans; i++, span++) {
		// do span
		if (col) {
			float vec[6];
			vec[0] = span->x_start;
			vec[1] = vec[4] = span->y_start;
			vec[2] = XGLI_FIX_TO_FLOAT_Z (span->z_start);
			if (span->x_delta == 1)
				vec[3] = span->x_start + span->num_x;
			else
				vec[3] = span->x_start - span->num_x;
			vec[5] = vec[2] + XGLI_FIX_TO_FLOAT_Z(span->z_delta) * span->num_x;

			hardware->post (XGLI_DLX_OP_POLYLINE|XGLI_DLX_AM_IMMEDIATE|2, 6,
			(int*)vec, FALSE);
		}
		else {
			// set up buffer
			bufSz = (int)(span->num_x * 6 * sizeof (float));
			if (!buf)
				buf = (float *)malloc (bufSz);
			else
				buf = (float *)realloc ((char *)buf, bufSz);
			if (!buf) return; // TODO: error msg
			
			// fill buffer
			register float *rove = buf;
			float curx = span->x_start;
			float cury = span->y_start;
			float curz = XGLI_FIX_TO_FLOAT_Z(span->z_start);
			float r = span->color_start.rgb.r;
			float g = span->color_start.rgb.r;
			float b = span->color_start.rgb.r;
			Xgl_sgn32 xDelta = span->x_delta;
			int zDelta = (int)(XGLI_FIX_TO_FLOAT_Z(span->z_delta));
			float rDelta = span->color_delta.rgb.r;
			float gDelta = span->color_delta.rgb.g;
			float bDelta = span->color_delta.rgb.b;
			for (int i = 0; i < span->num_x; i++) {
				*rove++ = curx; *rove++ = cury; *rove++ = curz;
				*rove++ = r; *rove++ = g; *rove++ = b;
				curx += xDelta; curz += zDelta;
				r += rDelta; g += gDelta; b += bDelta;
			}
			// call polymarker
			hardware->post ((int)(XGLI_DLX_OP_POLYMARKER|XGLI_DLX_AM_IMMEDIATE
			|span->num_x), bufSz >> 2, (int *) buf, TRUE);
		}
	}
	if (col)
   		hardware->post (XGLI_DLX_OP_NOPD, 0, NULL, TRUE);
	else {
		if (buf) free ((char *)buf);
		// restore geom format
		format = HK_LINE_XYZ;
		hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_GEOM_FORMAT),
		1, &format, TRUE);
	}
    OUTRACE("XglDpCtx3dGt::li3MultiSpan Done");
}

void
XglDpCtx2dGt::li3MultiDot(const XglPrimData *pd, const Xgl_color *col)
{
    INTRACE("XglDpCtx2dGt::li3MultiDot");
	int format;
    if (!(updateStatus & PixelMapping)) {

        // set pixel mapping
		gtIdentity (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->gtInfo.shadCtx.s.lmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.lmt);
        hardware->concludePrim (FALSE);

		gtIdentity (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->gtInfo.shadCtx.s.gmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.gmt);
        hardware->concludePrim (FALSE);

        const Xgl_bounds_d2d bnds =
        ((XglContext2d*)(XglDpCtxShareGt::ctx))->getDcViewport();

        set2dLi3View (&(hardware->gtInfo.shadCtx.s.view),
        bnds.xmin, bnds.ymin,
        bnds.xmax, bnds.ymax,
        XglDpCtxShareGt::ctx->getVdcOrientation());

        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
        sizeof (Hk_view) >> 2,
        (const int *)&(hardware->gtInfo.shadCtx.s.view), FALSE);
        updateStatus |= PixelMapping;
    }
    // get point list
    XglLevel *level = ((XglPrimData *)pd)->getCurrentLevel();
    Xgli_point_list *pl = level->getPointLists();
    int npl = (int) level->getNumPointLists();

    // set dot marker type
    int null = 0;
    hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_TYPE), 1, &null, FALSE);

    // set color
    if (col) {
        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_COLOR),
        sizeof(Xgl_color) >> 2, (const int*)&(col->rgb), FALSE);
    }
    else {
        format = HK_LINE_XYZ_RGB;
        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_GEOM_FORMAT),
        1, &format, FALSE);
    }
    // post dot markers
    for (int i = 0; i < npl; i++, pl++) {
        Xgl_usgn32 np = pl->current_num_points;
        Xgl_usgn32 pType = pl->pt_type; // TODO
        // TODO: need to interleave data for other point types
		hardware->assureContigSpace (1 + ((sizeof(Xgl_pt_f3d) * np) >> 2));
		hardware->postOpCode (XGLI_DLX_OP_POLYMARKER|XGLI_DLX_AM_IMMEDIATE|np,
			DontCare);
		Xgl_pt_f2d *rove = (Xgl_pt_f2d*)(pl->geom_ptr.base_ptr);
		Hk_vertex v;
		v.z = 0.0;
		for (int j = 0; j < np; j++, rove++) {
			v.x = rove->x; v.y = rove->y;
			hardware->postPoint (&v);
		}
		hardware->concludePrim (TRUE);
    }
    OUTRACE("XglDpCtx2dGt::li3MultiDot Done");
}

Xgl_usgn32
XglDpCtx2dGt::li3Vector(const Xgli_vector_2d* v, const Xgl_color* col)
{
    INTRACE("XglDpCtx2dGt::li3Vector");

    if (!(updateStatus & PixelMapping)) {

		const Xgl_bounds_d2d bnds =
  		((XglContext2d*)(XglDpCtxShareGt::ctx))->getDcViewport();

        // set pixel mapping
		gtIdentity (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->gtInfo.shadCtx.s.lmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.lmt);
        hardware->concludePrim (FALSE);

		gtIdentity (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->gtInfo.shadCtx.s.gmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.gmt);
        hardware->concludePrim (FALSE);

		set2dLi3View (&(hardware->gtInfo.shadCtx.s.view),
		bnds.xmin, bnds.ymin,
		bnds.xmax, bnds.ymax,
		XglDpCtxShareGt::ctx->getVdcOrientation());

        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
		sizeof (Hk_view) >> 2,
        (const int *)&(hardware->gtInfo.shadCtx.s.view), FALSE);
        updateStatus |= PixelMapping;
    }
	// vector control stuff
    Hk_line_style gtLStyle = HK_LINESTYLE_SOLID;
    if (vecCtrl.line_style_info.line_style != XGL_LINE_SOLID) {
        const XglLinePattern *lPat = vecCtrl.line_style_info.pattern;
        const Xgl_lpat_style lpatStyle = lPat->getStyle();
        if (vecCtrl.line_style_info.line_style == XGL_LINE_PATTERNED)
            if (lpatStyle == XGL_LPAT_BALANCED_SEGMENT)
                gtLStyle = HK_LINESTYLE_BALANCE;
            else
                gtLStyle = HK_LINESTYLE_UNBALANCE;
        else if (vecCtrl.line_style_info.line_style == XGL_LINE_ALT_PATTERNED)
            if (lpatStyle == XGL_LPAT_BALANCED_SEGMENT)
                gtLStyle = HK_LINESTYLE_BALANCE_OFFCOLOR;
            else
                gtLStyle = HK_LINESTYLE_UNBALANCE_OFFCOLOR;
    }    
    UpdateState (hki_line_style, HK_LINE_STYLE, gtLStyle);
	// set line pattern

	// set alt color
	Hk_rgb rgb;
	(this->*colCvt) (vecCtrl.line_style_info.alt_color, &rgb);
    UpdateState (line_off_color, HK_LINE_OFF_COLOR, rgb);

    if (!v->draw_last_pixel) {
        // save last pixel value
    }
    if (col) {
		Hk_rgb clr;
        switch (colorMode) {
            case Index_8:
            // map pixel value to hawk float
			clr.r = clr.g = clr.b = idx2Float[col->index];
            // post color
			UpdateState (hki_line_color, HK_LINE_COLOR, clr);
            break;
            case Index_24:
            break;
            case Rgb_8:
            break;
            case Rgb_24:
			UpdateState (hki_line_color, HK_LINE_COLOR, col->rgb);
            break;
            default: break; // TODO: error
        }
    }

    // draw vector
    Xgl_pt_f3d vec[2];
    vec[0].x = v->p1->x; vec[0].y = v->p1->y; vec[0].z = 0;
    vec[1].x = v->p2->x; vec[1].y = v->p2->y; vec[1].z = 0;
    hardware->post (XGLI_DLX_OP_POLYLINE|XGLI_DLX_AM_IMMEDIATE|2, 6,
	(int*)vec, TRUE);

    Xgl_usgn32 w = abs((int)(v->p1->x) - (int)(v->p2->x)); 
    Xgl_usgn32 h = abs((int)(v->p1->y) - (int)(v->p2->y)); 
	Xgl_usgn32 n = w > h ? w : h;

    if (!v->draw_last_pixel) {
        // restore last pixel value
		n--;
    }

    OUTRACE("XglDpCtx2dGt::li3Vector Done");
    return n;
}

void
XglDpCtx2dGt::li3MultiSpan(const Xgli_span_list_2d *spans,
const Xgl_color *col)
{
    INTRACE("XglDpCtx2dGt::li3MultiSpan");
	int format, bufSz = 0; 
    float *buf = NULL;   

    if (!(updateStatus & PixelMapping)) {

        // set pixel mapping
		gtIdentity (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->gtInfo.shadCtx.s.lmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.lmt);
        hardware->concludePrim (FALSE);

		gtIdentity (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->gtInfo.shadCtx.s.gmt.scale =
			setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
		hardware->assureContigSpace((sizeof(Hk_model_transform) >> 2) + 1);
        hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT), OddWord);
        hardware->post (sizeof (Hk_model_transform) >> 3,
            (double*)&hardware->gtInfo.shadCtx.s.gmt);
        hardware->concludePrim (FALSE);

        const Xgl_bounds_d2d bnds =
        ((XglContext2d*)(XglDpCtxShareGt::ctx))->getDcViewport();

        set2dLi3View (&(hardware->gtInfo.shadCtx.s.view),
        bnds.xmin, bnds.ymin,
        bnds.xmax, bnds.ymax,
        XglDpCtxShareGt::ctx->getVdcOrientation());

        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
        sizeof (Hk_view) >> 2,
        (const int *)&(hardware->gtInfo.shadCtx.s.view), FALSE);
        updateStatus |= PixelMapping;
    }
    // set color 
    if (col) { 
		Xgl_usgn32 pixIndex;
		Hk_rgb clr;
		Xgl_color c = *col;
		void (*mapper)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
        switch (colorMode) {
            case Index_8:
            // map pixel value to hawk float
            clr.r = clr.g = clr.b = idx2Float[col->index];
            // post color
            UpdateState (hki_line_color, HK_LINE_COLOR, clr);
            break;
            case Index_24:
            break;
            case Rgb_8:
			mapper = dpDev->cMap->getColorMapper();	
			mapper ((Xgl_cmap)dpDev->cMap, &c, &pixIndex, TRUE);
            clr.r = clr.g = clr.b = idx2Float[pixIndex];
            UpdateState (hki_line_color, HK_LINE_COLOR, clr);
            break;
            case Rgb_24:
            UpdateState (hki_line_color, HK_LINE_COLOR, col->rgb);
            break;
            default: break; // TODO: error
        }
    }
    else {
        // set dot marker type
        int null = 0;
        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_TYPE), 1, &null, FALSE);

        // set geom format
        format = HK_LINE_XYZ_RGB;
        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_GEOM_FORMAT),
        1, &format, FALSE);
    }
    // foreach span
    Xgli_span_2d *span = spans->spans;
    for (int i = 0; i < spans->num_spans; i++, span++) {
        // do span
        if (col) {
            float vec[6];
            vec[0] = span->x_start;
            vec[1] = vec[4] = span->y_start;
            vec[2] = 0.0;
            vec[5] = 0.0;
            if (span->x_delta == 1)
                vec[3] = span->x_start + span->num_x;
            else
                vec[3] = span->x_start - span->num_x;
 
            hardware->post (XGLI_DLX_OP_POLYLINE|XGLI_DLX_AM_IMMEDIATE|2,
6,
            (int*)vec, FALSE);
        }
		else {
            // set up buffer
            bufSz = (int)(span->num_x * 6 * sizeof (float));
            if (!buf)
                buf = (float *)malloc (bufSz);
            else
                buf = (float *)realloc ((char *)buf, bufSz);
            if (!buf) return; // TODO: error msg
            
            // fill buffer
            register float tmp, *rove = buf;
            float curx = span->x_start;
            float cury = span->y_start;
			Xgl_color *curCol = span->color;
            Xgl_sgn32 xDelta = span->x_delta;
            for (int i = 0; i < span->num_x; i++, curCol++) {
                *rove++ = curx; *rove++ = cury; *rove++ = 0.0;
				switch (colorMode) {
				    case Index_8: 
						tmp = idx2Float[curCol->index];
        				*rove++ = tmp; *rove++ = tmp; *rove++ = tmp;
        				break; 
    				case Index_24: 
        				break; 
    				case Rgb_8: 
        				break; 
    				case Rgb_24: 
        				*rove++ = curCol->rgb.r; 
        				*rove++ = curCol->rgb.g; 
        				*rove++ = curCol->rgb.b; 
        				break; 
    				default: 
        				break; 
				}
                curx += xDelta;
            }
            // call polymarker
            hardware->post ((int)(XGLI_DLX_OP_POLYMARKER|XGLI_DLX_AM_IMMEDIATE
            |span->num_x), bufSz >> 2, (int *) buf, TRUE);
        }
    }
	if (col)
        hardware->post (XGLI_DLX_OP_NOPD, 0, NULL, TRUE);
    else {
        if (buf) free ((char *)buf);
        // restore geom format
        format = HK_LINE_XYZ;
        hardware->post (XGLI_DLX_OP_SET_ATTR(HK_MARKER_GEOM_FORMAT),
        1, &format, TRUE);
    }
    OUTRACE("XglDpCtx2dGt::li3MultiSpan Done");
}

// Control functions

const Xgli_dot_control_3d&
XglDpCtx3dGt::li3GetDotControl() const
{
    INTRACE("XglDpCtx3dGt::li3GetDotControl");
    OUTRACE("XglDpCtx3dGt::li3GetDotControl Done");
    return dotCtrl;
}

const Xgli_vector_control_3d&
XglDpCtx3dGt::li3GetVectorControl() const
{
    INTRACE("XglDpCtx3dGt::li3GetVectorControl");
    OUTRACE("XglDpCtx3dGt::li3GetVectorControl Done");
    return vecCtrl;
}

const Xgli_span_control_3d&
XglDpCtx3dGt::li3GetSpanControl() const
{
    INTRACE("XglDpCtx3dGt::li3GetSpanControl");
    OUTRACE("XglDpCtx3dGt::li3GetSpanControl Done");
    return spanCtrl;
}

void
XglDpCtx3dGt::li3SetDotControl(const Xgli_dot_control_3d& dot)
{
    INTRACE("XglDpCtx3dGt::li3SetDotControl");
    dotCtrl = dot;
    OUTRACE("XglDpCtx3dGt::li3SetDotControl Done");
}

void
XglDpCtx3dGt::li3SetVectorControl(const Xgli_vector_control_3d& vec)
{
    INTRACE("XglDpCtx3dGt::li3SetVectorControl");
    vecCtrl = vec;
    OUTRACE("XglDpCtx3dGt::li3SetVectorControl Done");
}

void 
XglDpCtx3dGt::li3SetSpanControl(const Xgli_span_control_3d& span)
{
    INTRACE("XglDpCtx3dGt::li3SetSpanControl");
    spanCtrl = span;
    OUTRACE("XglDpCtx3dGt::li3SetSpanControl Done");
}

const Xgli_vector_control_2d&
XglDpCtx2dGt::li3GetVectorControl() const
{
    INTRACE("XglDpCtx2dGt::li3GetVectorControl");
    OUTRACE("XglDpCtx2dGt::li3GetVectorControl Done");
    return vecCtrl;
}

const Xgli_span_control_2d&
XglDpCtx2dGt::li3GetSpanControl() const
{
    INTRACE("XglDpCtx2dGt::li3GetSpanControl");
    OUTRACE("XglDpCtx2dGt::li3GetSpanControl Done");
    return spanCtrl;
}

void  
XglDpCtx2dGt::li3SetVectorControl(const Xgli_vector_control_2d& vec)
{
    INTRACE("XglDpCtx2dGt::li3SetVectorControl");
    vecCtrl = vec;
    OUTRACE("XglDpCtx2dGt::li3SetVectorControl Done");
}

void
XglDpCtx2dGt::li3SetSpanControl(const Xgli_span_control_2d& span)
{
    INTRACE("XglDpCtx2dGt::li3SetSpanControl");
    spanCtrl = span;
    OUTRACE("XglDpCtx2dGt::li3SetSpanControl Done");
}

