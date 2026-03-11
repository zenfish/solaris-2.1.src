/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)RectData3d.cc 1.5 92/10/23 SMI"   /* SOURCE   */

/*
 *  Internal 3D rectangle-list class definitions
 */

#include <stdio.h>
#include <stdlib.h>
#include "xgl/xgl.h"
#include "xgli/RectData3d.h"


void XglRectList3d::print()
{
#ifdef XGL_DBG
/*
    cornerMinPtr.print("      Corner Min");
    if (edgeFlagPtr.getStepSize())
        edgeFlagPtr.print("      Edge Flag");
    if (cornerMaxPtr.getStepSize())
        cornerMaxPtr.print("      Corner Max");
    if (dirVector1Ptr.getStepSize())
        dirVector1Ptr.print("      Dir Vector1");
    if (dirVector2Ptr.getStepSize())
        dirVector2Ptr.print("      Dir Vector2");
    if (dirFlagPtr.getStepSize())
        dirFlagPtr.print("      Dir Flag");
    if (normFlagPtr.getStepSize()) 
        normFlagPtr.print("      Norm Flag");
    fprintf(xgli_err, "\n");
*/
#endif
}


void XglRectList3d::initXglRectList3d(Xgl_rect_list* rects)
{
    numRects = rects->num_rects;
    rectDataType = rects->rect_type;
    bbox = rects->bbox;

    if (rectDataType == XGL_MULTIRECT_F3D) {
        cornerMinPtr.base_ptr = cornerMinPtr.current_ptr =
            (void *)&(rects->rects.f3d->corner_min);
        cornerMinPtr.step_size = sizeof(Xgl_rect_f3d);

        edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
            (void *)&(rects->rects.f3d->corner_min.flag);
        edgeFlagPtr.step_size = sizeof(Xgl_rect_f3d);
 
        cornerMaxPtr.base_ptr = cornerMaxPtr.current_ptr =
            (void *)&(rects->rects.f3d->corner_max);
        cornerMaxPtr.step_size = sizeof(Xgl_rect_f3d);
 
        dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
            (void *)&(rects->rects.f3d->dir[0]);
        dirVector1Ptr.step_size = sizeof(Xgl_rect_f3d);
 
        dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
            (void *)&(rects->rects.f3d->dir[1]);
        dirVector2Ptr.step_size = sizeof(Xgl_rect_f3d);
 
        normVectorPtr.base_ptr = normVectorPtr.current_ptr =
            (void *)&(rects->rects.f3d->dir[2]);
        normVectorPtr.step_size = sizeof(Xgl_rect_f3d);
 
        dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
            (void *)&(rects->rects.f3d->dir_normalized);
        dirFlagPtr.step_size = sizeof(Xgl_rect_f3d);
 
        normFlagPtr.base_ptr = normFlagPtr.current_ptr =
            (void *)&(rects->rects.f3d->dir_normal);
        normFlagPtr.step_size = sizeof(Xgl_rect_f3d);
    }
    else if (rectDataType == XGL_MULTIRECT_AF3D) {
        cornerMinPtr.base_ptr = cornerMinPtr.current_ptr =
            (void *)&(rects->rects.af3d->corner_min);
        cornerMinPtr.step_size = sizeof(Xgl_rect_af3d);

        edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
            (void *)&(rects->rects.af3d->corner_min.flag);
        edgeFlagPtr.step_size = sizeof(Xgl_rect_af3d);

        cornerMaxPtr.base_ptr = cornerMaxPtr.current_ptr =
            (void *)&(rects->rects.af3d->corner_max);
        cornerMaxPtr.step_size = sizeof(Xgl_rect_af3d);
    }
    else if (rectDataType == XGL_MULTIRECT_D3D) {
        cornerMinPtr.base_ptr = cornerMinPtr.current_ptr =
            (void *)&(rects->rects.d3d->corner_min);
        cornerMinPtr.step_size = sizeof(Xgl_rect_d3d);

        edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
            (void *)&(rects->rects.d3d->corner_min.flag);
        edgeFlagPtr.step_size = sizeof(Xgl_rect_d3d);

        cornerMaxPtr.base_ptr = cornerMaxPtr.current_ptr =
            (void *)&(rects->rects.d3d->corner_max);
        cornerMaxPtr.step_size = sizeof(Xgl_rect_d3d);

        dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
            (void *)&(rects->rects.d3d->dir[0]);
        dirVector1Ptr.step_size = sizeof(Xgl_rect_d3d);

        dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
            (void *)&(rects->rects.d3d->dir[1]);
        dirVector2Ptr.step_size = sizeof(Xgl_rect_d3d);

        normVectorPtr.base_ptr = normVectorPtr.current_ptr =
            (void *)&(rects->rects.d3d->dir[2]);
        normVectorPtr.step_size = sizeof(Xgl_rect_d3d);

        dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
            (void *)&(rects->rects.d3d->dir_normalized);
        dirFlagPtr.step_size = sizeof(Xgl_rect_d3d);
 
        normFlagPtr.base_ptr = normFlagPtr.current_ptr =
            (void *)&(rects->rects.d3d->dir_normal);
        normFlagPtr.step_size = sizeof(Xgl_rect_d3d);
    }
    else {  // Data type is XGL_MULTIRECT_AD3D
        cornerMinPtr.base_ptr = cornerMinPtr.current_ptr =
            (void *)&(rects->rects.ad3d->corner_min);
        cornerMinPtr.step_size = sizeof(Xgl_rect_ad3d);

        edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
            (void *)&(rects->rects.ad3d->corner_min.flag);
        edgeFlagPtr.step_size = sizeof(Xgl_rect_ad3d);

        cornerMaxPtr.base_ptr = cornerMaxPtr.current_ptr =
            (void *)&(rects->rects.ad3d->corner_max);
        cornerMaxPtr.step_size = sizeof(Xgl_rect_ad3d);
    }
}

XglRectData3d::XglRectData3d(Xgl_rect_list* rl, XglPrimData* pd)
{
	currentLevel = 0;
	levelData[0].initXglRectList3d(rl);
        primData = pd;
}

XglRectData3d::~XglRectData3d()
{
}

void XglRectData3d::print()
{
#ifdef XGL_DBG
    fprintf(xgli_err, "   Level %d\n", currentLevel);
    fprintf(xgli_err, "   -------\n");
    levelData[currentLevel].print();
#endif
}

void XglRectData3d::newLevel()
{
    XglRectList3d	*r1, *r2;

    r1 = &levelData[currentLevel];
    r2 = &levelData[++currentLevel];

    r2->setNumRects(r1->getNumRects());
}
