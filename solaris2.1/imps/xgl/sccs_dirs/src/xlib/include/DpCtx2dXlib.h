
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTX2DXLIB_H
#define _DPCTX2DXLIB_H

#pragma ident	"@(#)DpCtx2dXlib.h	1.26	92/10/23 SMI"

#include <X11/Xlib.h>
#include "xgli/RasterWin.h"
#include "xgli/DpCtx2d.h"
#include "xgli/RefDpCtx2d.h"
#include "DpCtxXlib.h"

class XglPrimData;
class XglConicData2d;
class XglStrokeGroup2d;

#define	XGC_LOGFUNC_NUM		16	


class XglDpCtx2dXlib : public XglDpCtx2d, public XglDpCtxXlib {
    friend XglDpDevXlib;
private:
    XglRefDpCtx2d           refDpCtx;
    XglDpDevXlib*           dpDev;
    XglDrawable*            dr;

    int                     setUpLock();
    void                    setSrcBuf(Xgl_buffer_sel);
    void                    setRenderBuf(Xgl_render_mode);

    XglDpCtx2dXlib(XglDpDevXlib*,XglContext2d*);
    ~XglDpCtx2dXlib();

    // LI1 Functions
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*);

    virtual int li1Flush(Xgl_usgn32);

    // LI2 Functions
    virtual int li2MultiSimplePolygon(XglPrimData*);
    virtual int li2GeneralPolygon(XglPrimData*);
    virtual int li2MultiPolyline(XglPrimData*);
    virtual int li2MultiDot(XglPrimData*);
    virtual int li2MultiRect(XglRectData2d*);
    virtual int li2MultiEllipse(XglConicData2d*);
    virtual int li2MultiEllipticalArc(XglConicData2d*);

    // LI3 Functions
    virtual void li3MultiDot(const XglPrimData*, const Xgl_color*);
    virtual const Xgli_vector_control_2d& li3GetVectorControl() const;
    virtual void  li3SetVectorControl(const Xgli_vector_control_2d&);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_2d*, const Xgl_color*);
    virtual const Xgli_span_control_2d& li3GetSpanControl() const;
    virtual void  li3SetSpanControl(const Xgli_span_control_2d&);
    virtual void li3MultiSpan(const Xgli_span_list_2d*, const Xgl_color*);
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
    void         drawLineWithVColor(Xgl_pt_i2d*&, Xgli_point_list*&, long, Xgl_boolean, Drawable);
    void         drawLineWithVColorNFlag(Xgl_pt_i2d*&, Xgli_point_list*&, long, Xgl_boolean, Drawable);
    void         drawLineWithVFlag(Xgl_pt_i2d*&, Xgli_point_list*&, long, Xgl_boolean, Drawable);

    // Internal class to handle surface attributes

    class XlibSurfAttr {
        friend XglDpCtx2dXlib;
 
        XlibSurfAttr(const Xgli_surf_face_attr* face_attr);
 
        const Xgli_surf_face_attr*     faceAttr;
        Xgl_usgn32                     surfChangedBits;
        Pixmap                         stipple;
        Pixmap                         tile;
    };
 
    XlibSurfAttr   frontSurf;
};


#endif  /* _DPCTX2DXLIB_H */
