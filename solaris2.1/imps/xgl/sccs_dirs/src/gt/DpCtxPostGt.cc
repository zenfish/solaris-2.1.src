
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtxPostGt.cc 1.2 92/10/23 SMI"

#include <malloc.h>
#include <sys/mman.h>

#include <xgl/xgl.h>
#include <xgli/PrimData.h>
#include <xgli/StrokeGroup.h>
#include <xgli/RasterWin.h>
#include <xgli/LinePattern.h>
#include <xgli/Context.h>
#include <xgli/Cmap.h>
#include <xgli/Marker.h>
#include <xgli/Drawable.h>

#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "GtUtils.h"
#include "GtCode.h"
#include "DpCtxShareGt.h"

void
XglDpCtxShareGt::ccIdx8 (const Xgl_color *src, Hk_rgb *dst)
{
    dst->r = dst->g = dst->b = idx2Float[src->index]; 
}

void
XglDpCtxShareGt::ccIdx24 (const Xgl_color *src, Hk_rgb *dst)
{
	// TODO:
	// just index color map
}

void
XglDpCtxShareGt::ccRgb8 (const Xgl_color *src, Hk_rgb *dst)
{
	// TODO:
}

void
XglDpCtxShareGt::ccRgb24 (const Xgl_color *src, Hk_rgb *dst)
{
	dst->r = src->rgb.r; 
	dst->g = src->rgb.g; 
	dst->b = src->rgb.b; 
}

#define SetPtFunc(func) postPts = XglDpCtxShareGt::func; break

void
XglDpCtxShareGt::setPostPtFunc (const Xgl_pt_type pType)
{
	if (lastPointType == pType)
		return;
	switch (pType) {
		case XGL_PT_I2D:        SetPtFunc (posti2d);
       	case XGL_PT_FLAG_I2D:   SetPtFunc (postFi2d);
       	case XGL_PT_COLOR_I2D:  SetPtFunc (postCi2d);
       	case XGL_PT_I2H:        SetPtFunc (posti2h);
       	case XGL_PT_F2D:        SetPtFunc (postf2d);
       	case XGL_PT_FLAG_F2D:   SetPtFunc (postFf2d);
       	case XGL_PT_COLOR_F2D:  SetPtFunc (postCf2d);
       	case XGL_PT_F2H:        SetPtFunc (postf2h);
       	case XGL_PT_D2D:        SetPtFunc (postd2d);
       	case XGL_PT_FLAG_D2D:   SetPtFunc (postFd2d);
       	case XGL_PT_COLOR_D2D:  SetPtFunc (postCd2d);
       	case XGL_PT_D2H:		SetPtFunc (postd2h);
	}
	lastPointType = pType;
}

#ifdef JNK

#define SetHPtFunc(func) postHPts = XglDpCtxShareGt::func; break

void
XglDpCtxShareGt::postHPoints (const Xgl_pt_list *p)
{
	if (lastPointType != p->pt_type) {
		lastPointType = p->pt_type;
		switch (lastPointType) {
			case XGL_PT_I2D:        SetHPtFunc (posti2d);
        	case XGL_PT_FLAG_I2D:   SetHPtFunc (postFi2d);
        	case XGL_PT_COLOR_I2D:  SetHPtFunc (postCi2d);
        	case XGL_PT_I2H:        SetHPtFunc (posti2h);
        	case XGL_PT_F2D:        SetHPtFunc (postf2d);
        	case XGL_PT_FLAG_F2D:   SetHPtFunc (postFf2d);
        	case XGL_PT_COLOR_F2D:  SetHPtFunc (postCf2d);
        	case XGL_PT_F2H:        SetHPtFunc (postf2h);
        	case XGL_PT_D2D:        SetHPtFunc (postd2d);
        	case XGL_PT_FLAG_D2D:   SetHPtFunc (postFd2d);
        	case XGL_PT_COLOR_D2D:  SetHPtFunc (postCd2d);
        	case XGL_PT_D2H:		SetHPtFunc (postd2h);
		}
	}
	(this->*postHPts)(p);
}

#endif // JNK

void
XglDpCtxShareGt::posti2d (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_i2d *q = p->pts.i2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postFi2d (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_flag_i2d *q = p->pts.flag_i2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postCi2d (const Xgl_pt_list *p)
{
	Hk_rgb_vertex v;
	v.z = 0.0;
	Xgl_pt_color_i2d *q = p->pts.color_i2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		(this->*colCvt)(&q->color, (Hk_rgb*)&v.r);
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::posti2h (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_i2h *q = p->pts.i2h;
	for (int i = 0; i < p->num_pts; i++, q++) {
	    v.x = (float)((float)q->x / (float)q->w);
    	v.y = (float)((float)q->y / (float)q->w);
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postf2d (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_f2d *q = p->pts.f2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postFf2d (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_flag_f2d *q = p->pts.flag_f2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postCf2d (const Xgl_pt_list *p)
{
	Hk_rgb_vertex v;
	v.z = 0.0;
	Xgl_pt_color_f2d *q = p->pts.color_f2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		(this->*colCvt)(&q->color, (Hk_rgb*)&v.r);
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postf2h (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_f2h *q = p->pts.f2h;
	for (int i = 0; i < p->num_pts; i++, q++) {
	    v.x = q->x / q->w;
    	v.y = q->y / q->w;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postd2d (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_d2d *q = p->pts.d2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
	    v.x = q->x;
    	v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postFd2d (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_flag_d2d *q = p->pts.flag_d2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
	    v.x = q->x;
    	v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postCd2d (const Xgl_pt_list *p)
{
	Hk_rgb_vertex v;
	v.z = 0.0;
	Xgl_pt_color_d2d *q = p->pts.color_d2d;
	for (int i = 0; i < p->num_pts; i++, q++) {
		(this->*colCvt)(&q->color, (Hk_rgb*)&v.r);
		v.x = q->x;
		v.y = q->y;
		hardware->postPoint (&v);
	}
}

void
XglDpCtxShareGt::postd2h (const Xgl_pt_list *p)
{
	Hk_vertex v;
	v.z = 0.0;
	Xgl_pt_d2h *q = p->pts.d2h;
	for (int i = 0; i < p->num_pts; i++, q++) {
	    v.x = q->x / q->w;
    	v.y = q->y / q->w;
		hardware->postPoint (&v);
	}
}

