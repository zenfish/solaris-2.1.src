/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_STROKEGROUP_H
#define _XGLI_STROKEGROUP_H

#pragma ident	"@(#)StrokeGroup.h	1.21	92/05/20 SMI"

#ifdef XGL_DBG
#include <stdio.h>
#include "xgli/LinePattern.h"
#endif
#include <xgl/xgl.h>
#include "xgli/DbgObject.h"
#include "xgli/UpdateTableMasks.h"

#ifndef XGL_DBG
class XglLinePattern;
#endif

class XglContext;

class XglStrokeGroup : public XglDbgObject {
#ifdef XGL_CORE
    friend       class XglContext;
    friend       class XglContext2d;
    friend       class XglContext3d;
    friend       class XglItfMgr3d;
    friend       class XglItfMgr2d;
#endif
public:
#ifdef XGL_INTERNAL
//
// Internal Functions
//
    Xgl_blend_eq        getAaBlendEq() const;
    Xgl_usgn32          getAaFilterWidth() const;
    Xgl_filter_shape    getAaFilterShape() const;
    const Xgl_color&    getAltColor() const;
    Xgl_line_cap        getCap() const;
    const Xgl_color&    getColor() const ;
    Xgl_line_color_sel  getColorSelector() const;
    Xgl_usgn32          getExpectedFlagValue() const;
    Xgl_usgn32          getFlagMask() const;
    Xgl_line_join       getJoin() const;
    float               getMiterLimit() const;
    XglLinePattern*     getPattern() const;
    Xgl_line_style      getStyle() const;
    float               getWidthScaleFactor() const;
#endif

protected:
    enum Xgli_stroke_ids {
        XGLI_LINE,   
        XGLI_EDGE,
        XGLI_HOLLOW_SURF_BACK,
        XGLI_HOLLOW_SURF_FRONT,
        XGLI_MARKER,  
        XGLI_TEXT
    };
    XglStrokeGroup(XglContext*, Xgli_stroke_ids);

    Xgl_usgn32          strokeMaskBits;
    Xgli_stroke_ids     strokeId;
    XglContext*         ctx;
    Xgl_usgn32          verNum;
    Xgl_blend_eq        aaBlendEq;
    Xgl_usgn32          aaFilterWidth;
    Xgl_filter_shape    aaFilterShape;
    Xgl_color           altColor;
    Xgl_line_cap        cap;
    Xgl_color           color;
    Xgl_line_color_sel  colorSelector;
    Xgl_usgn32          expectedFlagValue;
    Xgl_usgn32          flagMask;
    Xgl_line_join       join;
    float               miterLimit;
    XglLinePattern*     pattern;
    Xgl_line_style      style;
    float               widthScaleFactor;
private:
#ifdef XGL_CORE
    const Xgli_stroke_ids&  getId() const {return strokeId;}
    Xgl_usgn32              getVersionNumber() const {return verNum;}
    void                    markGroup (Xgl_usgn32 flag) { strokeMaskBits |= flag;}
    void                    clearGroup (Xgl_usgn32 flag) {strokeMaskBits &= ~flag;}
    Xgl_usgn32      getGroup() const {return strokeMaskBits;}
    void            setAaBlendEqMask(Xgl_blend_eq);
    void            setAaFilterWidthMask(Xgl_usgn32);
    void            setAltColorMask(Xgl_color&);
    void            setCapMask(Xgl_line_cap);
    void            setColorMask(Xgl_color&);
    void            setColorSelectorMask(Xgl_line_color_sel);
    void            setJoinMask(Xgl_line_join);
    void            setMiterLimitMask(float);
    void            setPatternMask(XglLinePattern*);
    void            setStyleMask(Xgl_line_style);
    void            setWidthScaleFactorMask(float); 
#endif
};




#ifdef XGL_INTERNAL

inline const Xgl_color& XglStrokeGroup::getAltColor() const
{
    return altColor;
}

inline Xgl_blend_eq XglStrokeGroup::getAaBlendEq() const
{
    return aaBlendEq;
}

inline Xgl_usgn32 XglStrokeGroup::getAaFilterWidth() const
{
    return aaFilterWidth;
}

inline Xgl_filter_shape XglStrokeGroup::getAaFilterShape() const
{
    return aaFilterShape;
}



inline Xgl_line_cap XglStrokeGroup::getCap() const
{
    return cap;
}

inline const Xgl_color& XglStrokeGroup::getColor() const
{
    return color;
}

inline Xgl_line_color_sel XglStrokeGroup::getColorSelector() const
{
    return colorSelector;
}

inline Xgl_usgn32 XglStrokeGroup::getExpectedFlagValue() const
{
   return expectedFlagValue;
}


inline Xgl_usgn32 XglStrokeGroup::getFlagMask() const
{
   return flagMask;
}

inline Xgl_line_join XglStrokeGroup::getJoin() const
{
    return join;
}

inline float XglStrokeGroup::getMiterLimit() const
{
    return miterLimit;
}

inline XglLinePattern* XglStrokeGroup::getPattern() const
{
    return pattern;
}

inline Xgl_line_style XglStrokeGroup::getStyle() const
{
    return style;
}

inline float XglStrokeGroup::getWidthScaleFactor() const 
{
    return widthScaleFactor;
}

#endif



#ifdef XGL_CORE
//
// Internal Functions
//
inline void XglStrokeGroup::setAltColorMask(Xgl_color& var)
{
    strokeMaskBits |= XGLI_LINE_ALT_COLOR_MASK;
    altColor = var;
    verNum++;    
}

inline void XglStrokeGroup::setAaBlendEqMask(Xgl_blend_eq var)
{
    strokeMaskBits |= XGLI_LINE_AA_BLEND_EQ_MASK;
    aaBlendEq = var;
    verNum++;    
}

inline void XglStrokeGroup::setAaFilterWidthMask(Xgl_usgn32 var)
{
    strokeMaskBits |= XGLI_LINE_AA_FILTER_WIDTH_MASK;
    aaFilterWidth = var;
    verNum++;    
}

inline void XglStrokeGroup::setCapMask(Xgl_line_cap var)
{
    strokeMaskBits |= XGLI_LINE_CAP_MASK;
    cap = var;   
    verNum++;    
}

inline void XglStrokeGroup::setColorMask(Xgl_color& var)
{
    strokeMaskBits |= XGLI_LINE_COLOR_MASK;
    color = var;
    verNum++;    
}

inline void XglStrokeGroup::setColorSelectorMask(Xgl_line_color_sel var)
{
    if (var != colorSelector) {
        strokeMaskBits |= XGLI_LINE_COLOR_SELECTOR_MASK;
        colorSelector = var;
        verNum++;
    }    
}

inline void XglStrokeGroup::setJoinMask(Xgl_line_join var)
{
    strokeMaskBits |= XGLI_LINE_JOIN_MASK;
    join = var;
    verNum++;    
}

inline void XglStrokeGroup::setMiterLimitMask(float var)
{
    strokeMaskBits |= XGLI_LINE_MITER_LIMIT_MASK;
    miterLimit = var;
    verNum++;    
}

inline void XglStrokeGroup::setPatternMask(XglLinePattern* var)
{
    strokeMaskBits |= XGLI_LINE_PATTERN_MASK;
    pattern = var;
    verNum++;    
}

inline void XglStrokeGroup::setStyleMask(Xgl_line_style var)
{
    strokeMaskBits |= XGLI_LINE_STYLE_MASK;
    style = var;
    verNum++;    
}

inline void XglStrokeGroup::setWidthScaleFactorMask(float var)
{
    strokeMaskBits |= XGLI_LINE_WIDTH_SCALE_FACTOR_MASK;
    widthScaleFactor = var;    
    verNum++;    
}
#endif
#endif  /* _XGLI_STROKEGROUP_H */
