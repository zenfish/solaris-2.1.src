
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTX3DXLIB_H
#define _DPCTX3DXLIB_H

#pragma ident	"@(#)DpCtx3dXlib.h	1.36	92/10/23 SMI"

#include <X11/Xlib.h>
#include "xgli/RasterWin.h"
#include "xgli/DpCtx3d.h"
#include "xgli/RefDpCtx3d.h"
#include "DpCtxXlib.h"

struct Xgli_surf_face_attr;
struct Xgli_surf_face_attr_3d;
class  XglPrimData;
class  XglStrokeGroup3d;


class XglDpCtx3dXlib : public XglDpCtx3d, public XglDpCtxXlib {
    friend XglDpDevXlib;
private:
    XglRefDpCtx3d   refDpCtx;
    XglDpDevXlib*   dpDev;
    XglDrawable*    dr;

    int             setUpLock();
    void            setSrcBuf(Xgl_buffer_sel);
    void            setRenderBuf(Xgl_render_mode);

    XglDpCtx3dXlib(XglDpDevXlib*,XglContext3d*);
    virtual ~XglDpCtx3dXlib();

    // LI1 Functions
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*);

    virtual int li1Flush(Xgl_usgn32);

    // LI2 Functions
    virtual int li2GeneralPolygon(XglPrimData*);
    virtual int li2MultiDot(XglPrimData*);
    virtual int li2MultiPolyline(XglPrimData*);
    virtual int li2MultiSimplePolygon(XglPrimData*);
    virtual int li2TriangleList(XglPrimData*);
    virtual int li2TriangleStrip(XglPrimData*);

    // LI3 Functions
    virtual void li3MultiDot(const XglPrimData*, const Xgl_color*,
                             Xgl_boolean*);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_3d*, const Xgl_color*,
                                 Xgl_boolean*);
    virtual void li3MultiSpan(const Xgli_span_list_3d*, const Xgl_color*,
                              Xgl_boolean*);
    virtual const Xgli_dot_control_3d& li3GetDotControl() const;
    virtual const Xgli_vector_control_3d& li3GetVectorControl() const;
    virtual const Xgli_span_control_3d& li3GetSpanControl() const;
    virtual void li3SetDotControl(const Xgli_dot_control_3d&);
    virtual void li3SetVectorControl(const Xgli_vector_control_3d&);
    virtual void li3SetSpanControl(const Xgli_span_control_3d&);
    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d* src_rect,
        const Xgl_pt_i2d* dest_pos, Xgl_buffer_sel sel, const XglPixRectMem* buf);
    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d* src_rect,
        const Xgl_pt_i2d* dest_pos, Xgl_buffer_sel sel, XglPixRectMem* buf);

    // 
    // Internal Functions
    //

    // these three are variations of one macro for use in Multipolyline
    // if numpl>1, make sure not in Xor mode before calling
    // TODO: these calls are non-inlineable, move out of .h if used in
    //       more than one file
    // TODO: Convert for 2d also
    void         drawLineWithVColor(Xgl_pt_f3d*&, Xgli_point_list*&, long, Xgl_boolean, Drawable);
    void         drawLineWithVColorNFlag(Xgl_pt_f3d*&, Xgli_point_list*&, long, Xgl_boolean, Drawable);
    void         drawLineWithVFlag(Xgl_pt_f3d*&, Xgli_point_list*&, long, Xgl_boolean, Drawable);

    // Internal class to handle surface attributes

    class XlibSurfAttr {
        friend XglDpCtx3dXlib;

        XlibSurfAttr(const Xgli_surf_face_attr* face_attr,
                 const Xgli_surf_face_attr_3d* face_attr3d);

        // Select either facet or context color based on this object's
        // attributes and XglLevel data by setting useColor.  
        // Should fall back to swp if returns FALSE.
        Xgl_boolean  selectColor(XglContext3d*, XglLevel*);

        const Xgli_surf_face_attr*     faceAttr;
        const Xgli_surf_face_attr_3d*  faceAttr3d;
        Xgl_usgn32                     surfChangedBits;
        Xlib_color_selector            useColor;
        Pixmap                         stipple;
        Pixmap                         tile;
    };

    XlibSurfAttr   frontSurf;
    XlibSurfAttr   backSurf;
};


#endif  /* _DPCTX3DXLIB_H */
