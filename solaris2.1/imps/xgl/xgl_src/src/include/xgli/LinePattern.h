/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_LINE_PATTERN_H
#define _XGLI_LINE_PATTERN_H

#pragma ident	"@(#)LinePattern.h	1.14	92/10/23 SMI"

#include "xgli/Object.h"

class XglLinePattern : public XglObject {
    friend XglSysState;
public:
  
  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    Xgl_lpat_bal_dash   getBalancedDash() const;
    Xgl_lpat_coord_sys  getCoordSys() const;
    void                getData(void*) const;
    Xgl_usgn32 	 	getDataSize() const;
    Xgl_data_type 	getDataType() const;
    float 		getOffset() const;
    Xgl_lpat_style 	getStyle() const;

    /////////////////////
    // Set() functions //
    /////////////////////

    void                setBalancedDash(Xgl_lpat_bal_dash);
    void                setCoordSys(Xgl_lpat_coord_sys);
    void                setData(const void*);
    void                setDataSize(Xgl_usgn32);
    void                setDataType(Xgl_data_type);
    void                setOffset(float);
    void                setStyle(Xgl_lpat_style);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef XGL_INTERNAL
    // These cached data get functions are aimed to the dp writers
    // The cached data includes the odd length processing and
    // the translation of offset in startSeg/startSegRemain
    // Actual data is in float.
    // Note: double definition of getActualData().
    //       We might want to get rid of 1st later.
    void                getActualData(float*) const;
    const float*        getActualData() const;
    Xgl_usgn32 	 	getActualDataSize() const;
    float 		getActualOffset() const;
    float 		getLength() const;
    Xgl_usgn32          getStartSeg() const;
    float               getStartSegRemain() const;
#endif /* XGL_INTERNAL*/

private:

  //
  // Internal Functions
  //
    // The creation of a Line Pattern can be done only by the
    // friend XglSysState
    XglLinePattern(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglLinePattern();

    void calcStartDash();
    void setReadOnly(Xgl_boolean); // only SysState is allowed

  //
  // Attributes
  //
    Xgl_lpat_bal_dash            balancedDash;
    Xgl_lpat_coord_sys           coordSys;
    // We always keep the data as an array of floats
    float*                       data;
    Xgl_usgn32                   dataSize;
    Xgl_data_type                dataType;
    float                        offset;
    Xgl_lpat_style               style;

  //
  // Cached Data
  //
    float*                       actualData;
    Xgl_usgn32                   actualDataSize;
    float                        actualOffset;
    float                        length;
    Xgl_usgn32                   startSeg;
    float                        startSegRemain;
    Xgl_boolean                  readOnly;
};


//
// External Functions: Map to API
//

//
// Get functions
//

inline Xgl_lpat_bal_dash XglLinePattern::getBalancedDash() const
{
    return balancedDash;
}

inline Xgl_lpat_coord_sys XglLinePattern::getCoordSys() const
{
    return coordSys;
}

inline void XglLinePattern::getData(void* user_data) const
{
    // User is passing a pointer to either float or int data
    if (dataType == XGL_DATA_INT) {
        for (Xgl_usgn32 i=0; i<dataSize; i++) {
            ((Xgl_sgn32*)user_data)[i] = (Xgl_sgn32)data[i];
        }
    }
    else {
        for (Xgl_usgn32 i=0; i<dataSize; i++) {
            ((float*)user_data)[i] = data[i];
        }
    }
}

inline Xgl_usgn32 XglLinePattern::getDataSize() const
{
    return dataSize;
}

inline Xgl_data_type XglLinePattern::getDataType() const
{
    return dataType;
}

inline float XglLinePattern::getOffset() const
{
    return offset;
}

inline Xgl_lpat_style XglLinePattern::getStyle() const
{
    return style;
}


#ifdef XGL_INTERNAL

//
// Public Internal Functions
//

inline const float* XglLinePattern::getActualData() const
{
    return actualData;
}

inline void XglLinePattern::getActualData(float* user_data) const
{
    for (Xgl_usgn32 i=0; i<actualDataSize; i++) {
        user_data[i] = actualData[i];
    }
}

inline Xgl_usgn32 XglLinePattern::getActualDataSize() const
{
    return actualDataSize;
}

inline float XglLinePattern::getActualOffset() const
{
    return actualOffset;
}

inline float XglLinePattern::getLength() const
{
    return length;
}


inline Xgl_usgn32 XglLinePattern::getStartSeg() const
{
    return startSeg;
}


inline float XglLinePattern::getStartSegRemain() const
{
    return startSegRemain;
}

#endif /* XGL_INTERNAL*/


//
// Private Internal Functions
//

inline void XglLinePattern::setReadOnly(Xgl_boolean read_only)
{
    // Note: no test here; should we be confident in the SysState?
    readOnly = read_only;
}


#endif  /* _XGLI_LINE_PATTERN_H */
