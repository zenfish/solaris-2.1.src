/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpCtx3dXlib.cc	1.46	92/10/23 SMI"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgl/xgl.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "xgli/Drawable.h"
#include "DpDevXlib.h"
#include "DpCtx3dXlib.h"
#include "XlibGroupChanges.h"


XglDpCtx3dXlib::XglDpCtx3dXlib(XglDpDevXlib* dD, XglContext3d* contx) :
    XglDpCtx3d(contx),
    XglDpCtxXlib(contx,(XglRasterWin* )dD->getDevice()),  // pass context to base constructor
    refDpCtx((XglRaster *)dD->getDevice(), contx),
    frontSurf(contx->getSurfFrontFaceAttr(), contx->getSurfFrontFaceAttr3d()), 
    backSurf(contx->getSurfBackFaceAttr(),  contx->getSurfBackFaceAttr3d()) 
{
    TRACE("XglDpCtx3dXlib::XglDpCtx3dXlib");

    dpDev = dD;
    dr = dpDev->getDevice()->getDrawable();

    refDpCtx.setImagePixRect(dpDev->getWinPixRect());
    refDpCtx.SetDoMaskAndRop(FALSE);

    refDpCtx.setZbufferPixRect(dpDev->getZbufferPixRect());
    refDpCtx.setAccumBufferPixRect(dpDev->getAccumBufferPixRect());
}

XglDpCtx3dXlib::~XglDpCtx3dXlib()
{
    TRACE("XglDpCtx3dXlib::~XglDpCtx3dXlib");

    // free up any pixmap
    if (frontSurf.stipple)
        XFreePixmap(display, frontSurf.stipple);

    if (backSurf.stipple)
        XFreePixmap(display, backSurf.stipple);

    if (frontSurf.tile)
        XFreePixmap(display, frontSurf.tile);

    if (backSurf.tile)
        XFreePixmap(display, backSurf.tile);
}

int XglDpCtx3dXlib::setUpLock()
{
    if ((((XglContext3d*)ctx)->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) &&
        (dpDev->getAllocatedZBuffer() == FALSE)) {
        dpDev->turnOnZBuffer();
    }

    refDpCtx.cmapChanged();             // update colorMapper() in refDpCtx

    refDpCtx.generalGroupChanged();         // update zCompare() in refDpCtx

    // setup rop and plane_mask in gc
    XglPixRectXlib* winPixRect = dpDev->getWinPixRect();
 
    winPixRect->setMaskAndRop(baseCtx->getRop(), baseCtx->getRealPlaneMask());

    if (dr->clipChanged()) {
        dpDev->reactToWindowChange();
    }
    return 1;
}
void XglDpCtx3dXlib::setSrcBuf(Xgl_buffer_sel buffer_sel)
{
    (dpDev->getWinPixRect())->setSrcBuf(buffer_sel);
 
}
 
 
void XglDpCtx3dXlib::setRenderBuf(Xgl_render_mode render_mode) 
{
    (dpDev->getWinPixRect())->setRenderBuf(render_mode);
}                 


//
// Implement void xgl_context_new_frame(ctx)
//

int XglDpCtx3dXlib::li1NewFrame()
{
    TRACE("XglDpCtx3dXlib::li1ContextNewFrame");

    Xgl_ctx_new_frame_action  action = ctx->getNewFrameAction();

    if (action == XGL_CTX_NEW_FRAME_NONE) return 1; // successful

    if(!setUpLock())
        return 0;

    Xgl_bounds_d3d  dcBounds;

    if (viewGrpItf->getApiVdcMap() == XGL_VDC_MAP_OFF) {
        dcBounds = viewGrpItf->getViewportDc();
    } else {
        dcBounds.xmin = dcBounds.ymin = dcBounds.zmin = 0.;
        dcBounds.xmax = device->getWidth() - 0.5;
        dcBounds.ymax = device->getHeight() - 0.5;
        dcBounds.zmax = 0.;
    }

    sharedLi1NewFrame((Xgl_bounds_d2d*)&dcBounds, action, 
                       *(XglUpdateTable* )&udTable);

    if ((action & XGL_CTX_NEW_FRAME_HLHSR_ACTION) &&
        (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER)) {
        refDpCtx.clearZBuffer(&dcBounds);
    }

    return 1;   // successful
}


int XglDpCtx3dXlib::li1CopyBuffer(Xgl_bounds_i2d* rect, Xgl_pt_i2d* point, XglRaster* src_ras)
{
    Xgl_render_mode destBuf;
    Xgl_buffer_sel  srcBufId;
    Xgl_usgn32      srcDepth;
    Xgl_usgn32      destDepth;
    Xgl_boolean     z_buffer_copy;
    XglPixRectXlib* winPixRect;


    if ((destBuf = ctx->getRenderBuffer()) == XGL_RENDER_NONE)
        return 1;

    srcBufId = src_ras->getSourceBuffer();
    srcDepth = src_ras->getDepth();
    destDepth = device->getDepth();

    // Do in softawre if
    //      z_buffer copy or
    //      source and dest (xlib) raster depths are different or
    //      raster fill style is not XGL_RAS_FILL_COPY
    z_buffer_copy =(srcBufId == XGL_BUFFER_SEL_Z);
    if (!z_buffer_copy &&
        (((XglContext3d *)baseCtx)->getHlhsrMode() == XGL_HLHSR_NONE) &&
        (baseCtx->getRasterFillStyle() == XGL_RAS_FILL_COPY) &&
        ((srcDepth == 1) || (srcDepth == destDepth)))
        return (sharedLi1CopyBuffer(rect, point, src_ras, *(XglUpdateTable* )&udTable));
    else {
        int l;
         
        l = setUpLock();
 
        if (l) {
            if(z_buffer_copy) { 
                refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, rect, point, src_ras);
                return 1; 
            } 

            if (src_ras->getObjType() == XGL_WIN_RAS) {   // win_to_win copy
                winPixRect = ((XglDpDevXlib*)src_ras->getDpDev())->getWinPixRect(); 
                winPixRect->setSrcBuf(srcBufId); 
                winPixRect->getSrcXImage(); 
            }

            if (*pDrawBuf == *pDisplayBuf)    // single buffer destination
                destBuf = XGL_RENDER_DRAW_BUFFER;
 
            if (destBuf & XGL_RENDER_DRAW_BUFFER) {
                setRenderBuf(XGL_RENDER_DRAW_BUFFER);
                refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, rect, point, src_ras);
            }
 
            if (destBuf & XGL_RENDER_DISPLAY_BUFFER) {
                setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
                refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, rect, point, src_ras);
            }

            if (src_ras->getObjType() == XGL_WIN_RAS)
                winPixRect->destroySrcXImage(); 
 
            if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
                XFlush(display);
        }
        return 1;
    }

}


int XglDpCtx3dXlib::li1SetMultiPixel(Xgl_usgn32 count, Xgl_pt_i2d* pos, Xgl_color* val)
{
    for (long i = 0; i < count; i++)
        sharedLi1SetPixel(&pos[i], &val[i], *(XglUpdateTable* )&udTable);

    return 1;
}


int XglDpCtx3dXlib::li1SetPixel(Xgl_pt_i2d* pos, Xgl_color* val)
{
    TRACE("XglDpCtx3dXlib::li1SetPixel");

    return(sharedLi1SetPixel(pos, val, *(XglUpdateTable*)&udTable));
}


int XglDpCtx3dXlib::li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
    Xgl_usgn32 count, Xgl_color* val)
{
    Xgl_pt_i2d  pos;

    pos.x = stcol;
    pos.y = row;

    for (long i = 0; i < count; i++) {
        sharedLi1SetPixel(&pos, &val[i], *(XglUpdateTable*)&udTable);
        (pos.x)++;
    }

    return 1;
}


int XglDpCtx3dXlib::li1GetPixel(Xgl_pt_i2d* pos, Xgl_color* val,
    Xgl_boolean* obscured)
{
    TRACE("XglDpCtx3dXlib::li1GetPixel");

    return (sharedLi1GetPixel(pos, val, obscured));
}


int XglDpCtx3dXlib::li1Image(Xgl_pt_f3d* pt_ref, Xgl_bounds_i2d* rect, XglRaster* src_ras)
{
    Xgli_matrix_f4x4*    m;
    float               x, y, z, w;

    //
    // Map the reference point to DC
    //
    m = (Xgli_matrix_f4x4*)viewGrpItf->getMcToDc()->getMatrix();
    x = pt_ref->x * (*m)[0][0] + pt_ref->y * (*m)[1][0] +
        pt_ref->z * (*m)[2][0] + (*m)[3][0];
    y = pt_ref->x * (*m)[0][1] + pt_ref->y * (*m)[1][1] +
        pt_ref->z * (*m)[2][1] + (*m)[3][1];
    z = pt_ref->x * (*m)[0][2] + pt_ref->y * (*m)[1][2] +
        pt_ref->z * (*m)[2][2] + (*m)[3][2];
    w = pt_ref->x * (*m)[0][3] + pt_ref->y * (*m)[1][3] +
        pt_ref->z * (*m)[2][3] + (*m)[3][3];
    x /= w;
    y /= w;
    z /= w;

    //
    //  Don't copy if starting point is larger than the clip plane
    //
    if (ctx->getRenderBuffer() != XGL_BUFFER_SEL_NONE) {
        const Xgl_bounds_d3d&   bounds = viewGrpItf->getVclipBoundsDc();
        Xgl_pt_i2d              point;
        Xgl_bounds_i2d          src_rect;
        Xgl_sgn32               deltax, deltay;

        if ((z < bounds.zmin) || (z > bounds.zmax))
            return 1;

        if (x > bounds.xmax)
            return 1;
        if (x < bounds.xmin) {
            deltax = (Xgl_sgn32)(bounds.xmin - x);
            point.x = (Xgl_sgn32)bounds.xmin;
        } else {
            deltax = 0;
            point.x = (Xgl_sgn32)x;
        }

        if (y > bounds.ymax)
            return 1;
        if (y < bounds.ymin) {
            deltay = (Xgl_sgn32)(bounds.ymin - y);
            point.y = (Xgl_sgn32)bounds.ymin;
        } else {
            deltay = 0;
            point.y = (Xgl_sgn32)y;
        }

        if (rect) {
            Xgl_sgn32   j;

            src_rect = *rect;
            if ((j = rect->xmin + deltax + (Xgl_sgn32)bounds.xmax - point.x) <
                src_rect.xmax)
                src_rect.xmax = j;
            if ((j = rect->ymin + deltay + (Xgl_sgn32)bounds.ymax - point.y) <
                src_rect.ymax)
                src_rect.ymax = j;
        } else {
            src_rect.xmin = deltax;
            src_rect.ymin = deltay;
            src_rect.xmax = bounds.xmax - point.x;
            src_rect.ymax = bounds.ymax - point.y;
        }      
 
        if ((src_rect.xmin > src_rect.xmax) ||
            (src_rect.ymin > src_rect.ymax))
            return 1;

        return (li1CopyBuffer(&src_rect, &point, src_ras));
    }

    return 1;
}


int XglDpCtx3dXlib::li1Flush(Xgl_usgn32 flush_action)
{
    TRACE("XglDpCtx3dXlib::li1Flush");

    return (sharedLi1Flush(flush_action));
}

//
// Internal Functions
//


#ifdef XGL_CC21
typedef XglDpCtx3dXlib::XlibSurfAttr XglSurfAttrInCtx3dXlib;
 
XglSurfAttrInCtx3dXlib::XlibSurfAttr
#else
XglDpCtx3dXlib::XlibSurfAttr::XlibSurfAttr
#endif
    (const Xgli_surf_face_attr* face_attr,
     const Xgli_surf_face_attr_3d* face_attr3d) :
                 faceAttr(face_attr), faceAttr3d(face_attr3d),
                 surfChangedBits(0), stipple(NULL), tile(NULL) {}


// Functions for Rendering Surface

// Decide whether to use context surface color or facet color based on 
// the surface attributes in this XlibSurfAttr.  this->useColor will
// be set to TRUE (use face color) or FALSE (use context surface color)
// if succeed.  If Xlib can't handle the color selection (per vertex),
// selectColor() will return 0 and we should fall back to software pipeline.

#ifdef XGL_CC21
Xgl_boolean XglSurfAttrInCtx3dXlib::selectColor
#else
Xgl_boolean XglDpCtx3dXlib::XlibSurfAttr::selectColor
#endif
                            (XglContext3d* contx, XglLevel* level)
{
    TRACE("XglDpCtx3dXlib::XlibSurfAttr::selectColor");

    switch (faceAttr3d->illumination) {
    case XGL_ILLUM_NONE_INTERP_COLOR:
        // all vertices must be of the same point type -
        // if one has no vertex color, all the rest will not have
        // vertex color either
        if (faceAttr->color_selector == XGL_SURF_COLOR_VERTEX_ILLUM_DEP ||
            faceAttr->color_selector == XGL_SURF_COLOR_VERTEX_ILLUM_INDEP) {
            if (level->getPointLists()->pt_type & XGL__CLR) {
                return 0;   // cannot handle interpolation.
            }
        }
        // no break

    case XGL_ILLUM_NONE:
    case XGL_ILLUM_PER_FACET:   // LI1 computed "single facet color"

        if (contx->getDepthCueMode() == XGL_DEPTH_CUE_OFF) {
            if (faceAttr3d->illumination == XGL_ILLUM_PER_FACET) {
                // LI1 computed "single facet color"
                // LI1 will always provide facet color
                useColor = XLIB_FACET;
            }
            else {
                switch (faceAttr->color_selector) {
                case XGL_SURF_COLOR_CONTEXT:
                    useColor = XLIB_CTX;
                    break;
                case XGL_SURF_COLOR_FACET:
                case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
                    // if no facet color, use Context color
                    if (level->getFacetList()->facet_type & XGL_F__CLR)
                        useColor = XLIB_FACET;
                    else
                        useColor = XLIB_CTX;
                    break;
                case XGL_SURF_COLOR_VERTEX_ILLUM_INDEP:
                    // use first vertex color if exist
                    if (level->getPointLists()->pt_type & XGL__CLR)
                        useColor = XLIB_1ST_VERTEX;
                    else if (level->getFacetList()->facet_type & XGL_F__CLR)
                        useColor = XLIB_FACET;
                    else
                        useColor = XLIB_CTX;
                    break;
                }
            }
        }
        else {  // Depth-cueing supercedes color selector
            if (contx->getDepthCueInterp())
                return 0;	// can't handle interpolation
            else        // use 1st vertex color
                useColor = XLIB_1ST_VERTEX;
        }

        break;

    case XGL_ILLUM_PER_VERTEX:
        return 0;   // Fall back to swp: can't handle illum per vertex
    }

    return 1;       // can handle in Xlib
}
          
    
