/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_RECTDATA3D_H
#define _XGLI_RECTDATA3D_H

#pragma ident  "@(#)RectData3d.h 1.5 92/10/23 SMI"

/*
 *  Internal point definition for 3d rectangles.
 */

#include "xgli/DbgObject.h"
#include "xgli/PrimData.h"

#undef  XGLI_MAX_LEVELS
#define XGLI_MAX_LEVELS     5

class XglRectList3d {
  public:
    Xgl_usgn32          rectDataType;
    Xgl_bbox            *bbox;
    Xgli_pointer        cornerMinPtr;
    Xgli_pointer        cornerMaxPtr;
    Xgli_pointer        edgeFlagPtr;
    Xgli_pointer        dirVector1Ptr;
    Xgli_pointer        dirVector2Ptr;
    Xgli_pointer        normVectorPtr;
    Xgli_pointer        dirFlagPtr;
    Xgli_pointer        normFlagPtr;
    void                initXglRectList3d(Xgl_rect_list*);
    Xgl_sgn32           getNumRects() {return(numRects);}
    void                setNumRects(Xgl_sgn32 num) {numRects = num;}

    void                print();
  private:
    Xgl_sgn32           numRects;  // # of rectangles in the list
};

class XglRectData3d : public XglDbgObject {
  public:
    XglRectData3d(Xgl_rect_list*, XglPrimData* pd);
    ~XglRectData3d();
    void                newLevel();
    Xgl_usgn32          getCurrentLevel() {return(currentLevel);}
    XglRectList3d*      getLevelData(Xgl_usgn32 level) {
                            return(&levelData[level]);
                        }
    XglRectList3d*      getCurrentLevelData() {
                            return(&levelData[currentLevel]);
                        }
    XglPrimData*        primData;

    void                print();
  private:
    Xgl_usgn32      currentLevel;
    XglRectList3d   levelData[XGLI_MAX_LEVELS];
};

#endif  /* _XGLI_RECTDATA3D_H */
