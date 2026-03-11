/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_RECTDATA2D_H
#define _XGLI_RECTDATA2D_H

#pragma ident  "@(#)RectData2d.h 1.10     92/10/23 SMI"

/*
 *  Internal point definition for 2d rectangles.
 */

#include "xgli/DbgObject.h"
#include "PrimData.h"

#undef  XGLI_MAX_LEVELS
#define XGLI_MAX_LEVELS     5


class XglRectList2d {
  public:
    Xgli_pointer    cornerPoints;
    void            initRectList(Xgl_rect_list*);
    Xgl_usgn32      getNumRects() {return(numRects);}
    void            setNumRects(Xgl_usgn32 num) {numRects = num;}
    void            print();
  private:
    Xgl_usgn32      numRects;
};

class XglRectData2d : public XglDbgObject {
  public:
    XglRectData2d(Xgl_rect_list*);
    ~XglRectData2d();
    void                newLevel();
    Xgl_usgn32          getCurrentLevel() {return(currentLevel);}
    XglRectList2d*      getLevelData(Xgl_usgn32 level) {
                            return(&levelData[level]);
                        }
    XglRectList2d*      getCurrentLevelData() {
                            return(&levelData[currentLevel]);
                        }
    Xgl_rect_list*      getRectList() { return rectList;}
    void        print();
  private:
    Xgl_rect_list*  rectList;
    Xgl_usgn32      currentLevel;
    XglRectList2d   levelData[XGLI_MAX_LEVELS];
};

#endif  /* _XGLI_RECTDATA2D_H */
