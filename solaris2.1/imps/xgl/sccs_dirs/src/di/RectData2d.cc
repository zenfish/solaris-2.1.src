/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)RectData2d.cc 1.6     92/03/19 SMI"

#include <stdio.h>
#include <stdlib.h>
#include "xgl/xgl.h"
#include "xgli/RectData2d.h"

#ifdef XGL_DBG
extern FILE* xgli_err;
#endif


XglRectData2d::XglRectData2d(Xgl_rect_list*  rl)
{
    currentLevel = 0;
    rectList = rl;
    levelData[0].initRectList(rl);
}


XglRectData2d::~XglRectData2d()
{
}


void XglRectData2d::newLevel()
{
        XglRectList2d  *r1, *r2;

        r1 = &levelData[currentLevel];
        r2 = &levelData[++currentLevel];

    r2->setNumRects(r1->getNumRects());
}


void XglRectData2d::print()
{
#ifdef XGL_DBG
    fprintf(xgli_err, "Level %d\n", currentLevel);
    fprintf(xgli_err, "-------------\n");
    levelData[currentLevel].print();
#endif
}


void XglRectList2d::initRectList(Xgl_rect_list*  rl)
{
    numRects = rl->num_rects;
    switch(rl->rect_type) {
      case XGL_MULTIRECT_I2D:
	cornerPoints.base_ptr = cornerPoints.current_ptr = 
				(void*) rl->rects.i2d,
	cornerPoints.step_size = sizeof(Xgl_rect_i2d);
	break;
      case XGL_MULTIRECT_F2D:
        cornerPoints.base_ptr = cornerPoints.current_ptr = 
                                (void*) rl->rects.f2d,
        cornerPoints.step_size = sizeof(Xgl_rect_f2d);
	break;
    }
}


void XglRectList2d::print()
{
}

