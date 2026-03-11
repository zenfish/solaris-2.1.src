/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CMAP_H
#define _XGLI_CMAP_H

#pragma ident	"@(#)Cmap.h	1.26	92/10/23 SMI"

//
//       @@@@  @   @   @@@   @@@@  
//      @      @@ @@  @   @  @   @ 
//      @      @ @ @  @@@@@  @@@@  
//      @      @   @  @   @  @     
//       @@@@  @   @  @   @  @     
//

//
// The class XglCmap holds the device independent elements -attributes
// and operators - of an XGL Color Map object. This includes the
// XGL object elements found in the parent class XglObject.
//


#include "xgli/Object.h"

// Note: those would transfer in xgl.h if we were to expose them
enum Xgli_cmap_type {
    XGL_CMAP_TYPE_INDEX_TO_INDEX,
    XGL_CMAP_TYPE_RGB_TO_RGB,
    XGL_CMAP_TYPE_RGB_TO_INDEX,
    XGL_CMAP_TYPE_INDEX_TO_RGB
};


class XglSysState;
class XglCmapDrawable;


class XglCmap : public XglObject {

    // XglSysState is a friend because it should be the only
    // creator of Cmap.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    Xgl_usgn32      getColorCubeBsize() const;
    Xgl_usgn32      getColorCubeGsize() const;
    Xgl_usgn32      getColorCubeRsize() const;
    void            getColorCubeSize(Xgl_usgn32 var[]) const;
    void (*         getColorMapper() const)
                        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
    void (*         getInverseColorMapper())
                        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
    // Note: doesn't follow the standard because the application
    // passes on information within the structure Xgl_color_list
    void            getColorTable(Xgl_color_list&) const;
    Xgl_usgn32      getColorTableSize() const;
    Xgl_usgn32      getMaxColorTableSize() const;
    void            getDitherMask(Xgl_usgn32*[]) const;
    Xgl_usgn32      getDitherMaskN() const;
    Xgl_usgn32      getName() const;
    //
    // Note: double definition of get...(). 1st is for API
    //       2nd for dp. We might want to get rid of 1st later.
    //
    void            getRampList(Xgl_segment[]) const;
    Xgl_segment*    getRampList() const;
    Xgl_usgn32      getRampNum() const;

    /////////////////////
    // Set() functions //
    /////////////////////

    void            setColorCubeBsize(Xgl_usgn32);
    void            setColorCubeGsize(Xgl_usgn32);
    void            setColorCubeRsize(Xgl_usgn32);
    void            setColorCubeSize(const Xgl_usgn32[]);
    void            setColorMapper(void (*)
                        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean));
    void            setInverseColorMapper(void (*)
                        (Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean));
    void            setColorTable(const Xgl_color_list&);
    void            setColorTableSize(Xgl_usgn32);
    void            setDitherMask(const Xgl_usgn32* const*);
    void            setName(Xgl_usgn32);
    void            setRampList(const Xgl_segment[]);
    void            setRampNum(Xgl_usgn32);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_CORE
    class Xgli_rgb_ushort {
        friend XglCmap;
        friend XglCmapDrawable;
        unsigned short red;
        unsigned short green;
        unsigned short blue;
    };

  //
  // Internal Functions
  //
    Xgl_usgn32       getNumBitsRed() const;
    Xgl_usgn32       getNumBitsGreen() const;
    Xgl_usgn32       getNumBitsBlue() const;
    float            getScaleRed() const;
    float            getScaleGreen() const;
    float            getScaleBlue() const;
    Xgl_usgn32       getShiftRed() const;
    Xgl_usgn32       getShiftGreen() const;
    Xgl_usgn32       getShiftBlue() const;
    Xgli_cmap_type   getType() const;
    Xgl_usgn32       getPlaneMaskMask() const;
    Xgli_rgb_ushort* getRgb() const;
    void             setColorMapping(XglCmapDrawable*,
                                     Xgl_color_type   color_type,
                                     Xgl_color_type   real_color_type);

#else
    class Xgli_rgb_ushort;
#endif

#ifdef XGL_INTERNAL
    Xgl_color*       getColorTable() const;
    XglCmapDrawable* getCmapDrawable() const;
    Xgl_usgn32	     lookUpDitherValue(Xgl_usgn32, Xgl_usgn32);
#endif

private:
    // The creation of a Cmap can be done only by the
    // friend XglSysState
    XglCmap(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglCmap();

  //
  // Private functions
  //
    void            setMaxColorTableSize(Xgl_usgn32);
    void            setupColorCubeColorTable();

  //
  // Cmap Attributes
  //
    Xgl_usgn32       colorCubeBsize;
    Xgl_usgn32       colorCubeGsize;
    Xgl_usgn32       colorCubeRsize;
    void             (*colorMapper)(Xgl_cmap,
                                    Xgl_color*, Xgl_usgn32*, Xgl_boolean);
    void             (*inverseColorMapper)(Xgl_cmap,
                                    Xgl_color*, Xgl_usgn32*, Xgl_boolean);
    Xgl_color*       colorTable;
    Xgl_usgn32       colorTableSize;
    Xgl_usgn32       maxColorTableSize;    // gettable-only
    Xgl_usgn32       ditherMask[8][8];
    Xgl_usgn32       ditherMaskN;          // gettable-only
    Xgl_usgn32       name;
    Xgl_segment*     rampList;
    Xgl_usgn32       rampNum;

  //
  // Cmap Cached Data 
  //

    XglCmapDrawable* cmapDrawable;
    Xgl_usgn32       planeMaskMask;
    // Note: the format of this cached data is intended for XStoreColors()
    Xgli_rgb_ushort* rgb;

    // We might want to expose those to support different multichannel
    // pixels
    Xgli_cmap_type   type;
    Xgl_usgn32       numBitsRed;
    Xgl_usgn32       numBitsGreen;
    Xgl_usgn32       numBitsBlue;
    Xgl_usgn32       shiftRed;
    Xgl_usgn32       shiftGreen;
    Xgl_usgn32       shiftBlue;

    // Used for mapping evenly a range [0,1] in the set {0,1,2,...,N-1}
    // We map [0,1] to [0,N-epsilon] by multiplying with this factor
    // Then we truncate to the inferior or equal integer.
    float            scaleRed;
    float            scaleGreen;
    float            scaleBlue;

    Xgl_boolean      mapperHasBeenSet;
    Xgl_boolean      inverseMapperHasBeenSet;
};


#include "xgli/CmapInline.h"

#endif  /* _XGLI_CMAP_H */

