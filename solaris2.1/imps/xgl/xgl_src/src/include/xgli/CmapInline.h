/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CMAPINLINE_H
#define _XGLI_CMAPINLINE_H

#pragma ident	"@(#)CmapInline.h	1.10	92/10/23 SMI"	/* SOURCE	*/

//
// External Functions: Map to API
//

inline Xgl_usgn32 XglCmap::getColorCubeBsize () const 
{ 
    return colorCubeBsize;
}

inline Xgl_usgn32 XglCmap::getColorCubeGsize () const 
{ 
    return colorCubeGsize;
}

inline Xgl_usgn32 XglCmap::getColorCubeRsize () const 
{ 
    return colorCubeRsize;
}

inline void (* XglCmap::getColorMapper() const)
        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean)
{ 
    return colorMapper;
}

inline void (* XglCmap::getInverseColorMapper())
        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean)
{ 
    return inverseColorMapper;
}

inline Xgl_usgn32 XglCmap::getColorTableSize () const
{
    return colorTableSize;
}

inline Xgl_usgn32 XglCmap::getMaxColorTableSize () const 
{ 
    return maxColorTableSize;
}

inline Xgl_usgn32 XglCmap::getDitherMaskN() const 
{ 
    return ditherMaskN;
}


inline Xgl_usgn32
XglCmap::lookUpDitherValue(Xgl_usgn32	x,
			   Xgl_usgn32	y)
{
    Xgl_usgn32	ix, iy;

     ix = x & (ditherMaskN - 1);
     iy = y & (ditherMaskN - 1);

    return ditherMask[ix][iy];
}

inline Xgl_segment* XglCmap::getRampList () const 
{ 
    return rampList;
}

inline Xgl_usgn32 XglCmap::getRampNum () const 
{ 
    return rampNum;
}


//
// Internal Functions
//

#ifdef XGL_CORE

inline Xgl_usgn32 XglCmap::getNumBitsRed() const
{
    return numBitsRed;
}

inline Xgl_usgn32 XglCmap::getNumBitsGreen() const
{
    return numBitsGreen;
}

inline Xgl_usgn32 XglCmap::getNumBitsBlue() const
{
    return numBitsBlue;
}

inline float XglCmap::getScaleRed() const
{
    return scaleRed;
}

inline float XglCmap::getScaleGreen() const
{
    return scaleGreen;
}

inline float XglCmap::getScaleBlue() const
{
    return scaleBlue;
}

inline Xgl_usgn32 XglCmap::getShiftRed() const
{
    return shiftRed;
}

inline Xgl_usgn32 XglCmap::getShiftGreen() const
{
    return shiftGreen;
}

inline Xgl_usgn32 XglCmap::getShiftBlue() const
{
    return shiftBlue;
}

inline Xgli_cmap_type XglCmap::getType() const
{
    return type;
}



inline XglCmap::Xgli_rgb_ushort* XglCmap::getRgb() const
{
    return rgb;
}

#endif /* XGL_CORE */

#ifdef XGL_INTERNAL

inline Xgl_color* XglCmap::getColorTable() const
{
    return colorTable;
}

inline XglCmapDrawable* XglCmap::getCmapDrawable() const
{
    return cmapDrawable;
}

#endif /* XGL_INTERNAL */

#endif  /* _XGLI_CMAPINLINE_H */
