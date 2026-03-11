/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2Mdot.cc	1.11	92/10/23 SMI"
 
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h" 


/*****************************************************************\
*                                                                 *
* Swp3dLi2Mdot.cc:                                                *
*     . Only used by multimarker, not by copy_raster              *
*     . set dot control                                           *
*     . Select the marker color and pass primdata to Li3DotList3d *
*                                                                 *
\*****************************************************************/


int XglSwpCtx3dDef::li2MultiDot(XglPrimData* pd,
                                Xgl_boolean  do_retained)
{
    TRACE("XglSwpCtx3dDef::li2MultiDot");

    // can change to a macro to share for 2D
    Xgl_boolean        picked;		// TODO: what to do with this?
    const Xgl_color*   marker_color;

    // select color
    if ((ctx->getMarkerColorSelector() == XGL_MARKER_COLOR_POINT) &&
        (pd->getCurrentLevelData()->getPointLists()->pt_type & XGL__CLR))
        marker_color = NULL;
    else  
        marker_color = &(ctx->getMarkerColor()); 

    setDotControl();

    itfMgr->li3MultiDot(pd, marker_color, &picked, do_retained);

    return 1;
}

