/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_STROKEGROUP3D_H
#define _XGLI_STROKEGROUP3D_H

#pragma ident	"@(#)StrokeGroup3d.h	1.25	92/10/23 SMI"

#include "xgli/Context3d.h"
#include "xgli/StrokeGroup.h"
#include "xgli/UpdateTableMasks3d.h"

enum Xgli_dc_offset {
    XGLI_DC_OFFSET_NONE,
    XGLI_DC_OFFSET_FRONT,
    XGLI_DC_OFFSET_BACK
};


class XglContext3d;

class XglStrokeGroup3d : public XglStrokeGroup {
#ifdef XGL_CORE
    friend       class XglContext3d;
#endif
public:
#ifdef XGL_INTERNAL
    Xgl_boolean    getColorInterp() const;
    Xgli_dc_offset getDcOffset() const;
#endif
private:
    Xgl_boolean        colorInterp;
    Xgli_dc_offset     dcOffset;
#ifdef XGL_CORE
    void        setColorInterpMask(Xgl_boolean);
    void        setDcOffsetMask(Xgl_boolean);
#endif
    XglStrokeGroup3d(XglContext3d*, Xgli_stroke_ids);
    
};

#ifdef XGL_INTERNAL
inline Xgl_boolean XglStrokeGroup3d::getColorInterp() const
{
    return colorInterp;
}

inline Xgli_dc_offset XglStrokeGroup3d::getDcOffset() const
{
    return dcOffset;
}
#endif

#ifdef XGL_CORE

//
//   Inline Functions definitions
//
inline void XglStrokeGroup3d::setColorInterpMask(Xgl_boolean var)
{
    if (var != colorInterp) {
        strokeMaskBits |= XGLI_3D_LINE_COLOR_INTERP_MASK;
        colorInterp = var;
        verNum++;    
    }
}

inline void XglStrokeGroup3d::setDcOffsetMask(Xgl_boolean var)
{
    if (var) {
        if (dcOffset != XGLI_DC_OFFSET_BACK) {
            strokeMaskBits |= XGLI_3D_LINE_DC_OFFSET_MASK;
            dcOffset = XGLI_DC_OFFSET_BACK;
            verNum++;    
        }
    }
    else {
        if (dcOffset != XGLI_DC_OFFSET_NONE) {
            strokeMaskBits |= XGLI_3D_LINE_DC_OFFSET_MASK;
            dcOffset = XGLI_DC_OFFSET_NONE;
            verNum++;    
        }
    }
}

#endif



#endif  /* _XGLI_STROKEGROUP3D_H */
