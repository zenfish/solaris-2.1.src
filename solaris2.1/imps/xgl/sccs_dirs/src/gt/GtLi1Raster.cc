
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)GtLi1Raster.cc 1.7 92/10/23"

#include <sys/mman.h>
#include <xgl/xgl.h>
#include <xgli/Cmap.h>
#include <xgli/RasterWin.h>
#include <xgli/Raster.h>
#include <xgli/ItfMgr2d.h>
#include <xgli/ItfMgr3d.h>
#include <xgli/Drawable.h>
#include "hk_public.h"
#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "GtUtils.h"
#include "GtCode.h"
#include "DpCtx2dGt.h"
#include "DpCtx3dGt.h"
#include "DpCtxShareGt.h"

int
XglDpCtx3dGt::li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*)
{return 1;}

int
XglDpCtx2dGt::li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*)
{return 1;}

int
XglDpCtx3dGt::li1PickBufferFlush(void)
{return 1;}

int
XglDpCtx2dGt::li1PickBufferFlush(void)
{return 1;}

int
XglDpCtx2dGt::li1GetPixel(Xgl_pt_i2d *pt, Xgl_color *col, Xgl_boolean *obscured)
{
    return getPixel (pt, col, obscured);
}

int
XglDpCtx3dGt::li1GetPixel(Xgl_pt_i2d *pt, Xgl_color *col, Xgl_boolean *obscured)
{
    return getPixel (pt, col, obscured);
}

int XglDpCtx2dGt::li1NewFrame (void)
{
	XglDrawable* drw = itfMgr->getDevice()->getDrawable(); 
    WIN_LOCK (drw);
	int sts = newFrame();
	WIN_UNLOCK (drw);
	return sts;
}

int XglDpCtx3dGt::li1NewFrame (void)
{
	XglDrawable* drw = itfMgr->getDevice()->getDrawable(); 
    WIN_LOCK (drw);
	int sts = newFrame();
	WIN_UNLOCK (drw);
	return sts;
}

int
XglDpCtx2dGt::li1SetPixel(Xgl_pt_i2d *pt, Xgl_color *col)
{
	return setPixel(pt, col);
}

int
XglDpCtx3dGt::li1SetPixel(Xgl_pt_i2d *pt, Xgl_color *col)
{
	return setPixel(pt, col);
}

int
XglDpCtx2dGt::li1SetMultiPixel(Xgl_usgn32 nPxl, Xgl_pt_i2d *pts, Xgl_color *col)
{
	return setMultiPixel(nPxl, pts, col);
}

int
XglDpCtx3dGt::li1SetMultiPixel(Xgl_usgn32 nPxl, Xgl_pt_i2d *pts, Xgl_color *col)
{
	return setMultiPixel(nPxl, pts, col);
}

int
XglDpCtx2dGt::li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
	Xgl_usgn32 count, Xgl_color* colors)
{
	return setPixelRow(stcol, row, count, colors);
}
int
XglDpCtx3dGt::li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
	Xgl_usgn32 count, Xgl_color* colors)
{
	return setPixelRow(stcol, row, count, colors);
}

#define Max(a,b) ((a) > (b) ? (a) : (b))
#define Min(a,b) ((a) < (b) ? (a) : (b))

static int
xsectRects (
const Xgl_usgn32 r1x1, const Xgl_usgn32 r1y1,
const Xgl_usgn32 r1x2, const Xgl_usgn32 r1y2,
const Xgl_usgn32 r2x1, const Xgl_usgn32 r2y1,
const Xgl_usgn32 r2x2, const Xgl_usgn32 r2y2,
Xgl_bounds_i2d *xsect)
{
	Xgl_usgn32 xmn = Max (r1x1, r2x1);
	Xgl_usgn32 ymn = Max (r1y1, r2y1);
	Xgl_usgn32 xmx = Min (r1x2, r2x2);
	Xgl_usgn32 ymx = Min (r1y2, r2y2);
	if (xmn >= xmx || ymn >= ymx)
		return 0;
	xsect->xmin = xmn;
	xsect->ymin = ymn;
	xsect->xmax = xmx;
	xsect->ymax = ymx;
	return 1;
}

// TODO: complete...
int
XglDpCtx2dGt::li1Image(Xgl_pt_f2d *, Xgl_bounds_i2d *rect, XglRaster *src)
{
	// TODO: handle buffer selector correctly

	// handle attr changes

	// get src depth width height
	const Xgl_usgn32 sDepth = src->getDepth();
	const Xgl_usgn32 sWidth = src->getWidth();
	const Xgl_usgn32 sHeight = src->getHeight();

	// get dst depth 
	const Xgl_usgn32 dDepth = dpDev->ras->getDepth();

	// set up bounds
	Xgl_bounds_i2d bounds;
	if (rect)
		if (!xsectRects (0, 0, sWidth, sHeight, rect->xmin, rect->ymin,
		rect->xmax, rect->ymax, &bounds))
			return 1; // disjoint rects

	// do the needful
	if (((XglObject*) src)->getObjType() == XGL_WIN_RAS) {
		// allocate buffer
		// read into buffer
		// set src ptr
	}
	else {
		// set src ptr
	}
	// write to window
	if (sDepth == 8) {
		if (dDepth == 8) {
			// map each pxl idx
			// post DRAW_IMAGE_8
		}
		else { // dDepth == 24
			// convert each pxl to rgb
			// post DRAW_IMAGE_32
		}
	}
	else { // sDepth == 24
		if (dDepth == 8) {
			// use color cube for each pixel rgb->index
			// map each index
			// use dither mask
			// post DRAW_IMAGE_8
		}
		else { // dDepth == 24
			// post DRAW_IMAGE_32
		}
	}
	return 1;
}

int
XglDpCtx3dGt::li1Image(Xgl_pt_f3d *, Xgl_bounds_i2d *, XglRaster *)
{
	return 1;
}


