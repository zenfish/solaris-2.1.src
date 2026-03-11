/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONICDATA3D_H
#define _XGLI_CONICDATA3D_H

#pragma ident  "@(#)ConicData3d.h 1.6 92/10/23 SMI"   /* SOURCE   */

#include "xgli/DbgObject.h"
#include "xgli/PrimData.h"

#undef XGLI_MAX_LEVELS
#define XGLI_MAX_LEVELS         5
#define XGLI_CONIC_CIRCLE       0
#define XGLI_CONIC_ARC          1
#define XGLI_CONIC_ELLIPTICAL_ARC 2

 
class XglConicList3d {
  public:
    Xgl_usgn32          conicType;           // arc, circle, or elliptical arc
    Xgl_usgn32          conicDataType;
    Xgl_bbox            *bbox;
    Xgli_pointer        centerPtr;
    Xgli_pointer        edgeFlagPtr;
    Xgli_pointer        radiusPtr;
    Xgli_pointer        rotAnglePtr;
    Xgli_pointer        startAnglePtr;
    Xgli_pointer        stopAnglePtr;
    Xgli_pointer        majorAxisPtr;
    Xgli_pointer        minorAxisPtr;
    Xgli_pointer        dirVector1Ptr;
    Xgli_pointer        dirVector2Ptr;
    Xgli_pointer        normVectorPtr;
    Xgli_pointer        dirFlagPtr;
    Xgli_pointer        normFlagPtr;
    void                initXglConicList3d(Xgl_usgn32, void*);
    Xgl_sgn32           getNumConics() {return(numConics);}
    void                setNumConics(Xgl_sgn32 num) {numConics = num;}

    void                print();
  private:
    Xgl_sgn32           numConics;      // # of conics in the list
};


class XglConicData3d : public XglDbgObject  {
  public:
    XglConicData3d(Xgl_usgn32 ctype, void* conics, XglPrimData* pd);

    void                newLevel();
    Xgl_usgn32          getCurrentLevel() {return(currentLevel);}
    XglConicList3d*     getLevelData(Xgl_usgn32  level) {
                            return(&levelData[level]);
                        }
    XglConicList3d*     getCurrentLevelData() {
                            return(&levelData[currentLevel]);
                        }
    XglPrimData*        primData;

    void                print();
  private:
    Xgl_usgn32          currentLevel;
    XglConicList3d      levelData[XGLI_MAX_LEVELS];
};

#endif  /* _XGLI_CONICDATA3D_H */
