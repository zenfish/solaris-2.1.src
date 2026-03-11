/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi2Mdot.cc	1.6	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h" 

int XglSwpCtx2dDef::li2MultiDot(XglPrimData* pd,
                                Xgl_boolean  do_retained)
{
    Xgl_color  marker_color;
 
    // select color
    if (ctx->getMarkerColorSelector() == XGL_MARKER_COLOR_POINT) {
        // default case, check if data points has colors
        if (pd->getCurrentLevelData()->getPointLists()->pt_type & XGL__CLR) {
            // use dot data color
            itfMgr->li3MultiDot(pd, NULL, do_retained);
            return 1;
        }
    }

    // use marker color from context
    marker_color = ctx->getMarkerColor();
    itfMgr->li3MultiDot(pd, &marker_color, do_retained);
    return 1;
}

