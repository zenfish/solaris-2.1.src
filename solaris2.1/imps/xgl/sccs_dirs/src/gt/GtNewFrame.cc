
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)GtNewFrame.cc 1.11 92/10/23"

#include <xgli/Context.h>
#include <xgli/Drawable.h>
#include <xgli/Cmap.h>
#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtxShareGt.h"
#include "GtUtils.h"
#include "GtCode.h"

#define SetBounds \
	dpDev->reactToChanges(); \
    int p = (int)(hardware->gtInfo.winBounds); \
    hardware->post (XGLI_DLX_OP_SET_ATTR (HK_WINDOW_BOUNDARY), 1, &p, FALSE)

#define SetBackground \
	const Xgl_color bg = XglDpCtxShareGt::ctx->getBackgroundColor(); \
	Hk_rgb bgGt; \
	void (*mapper)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean); \
	Xgl_usgn32 pixIndex; \
	Xgl_color c; \
	switch (colorMode) { \
		case Index_8: \
			bgGt.r = bgGt.g = bgGt.b = idx2Float[bg.index]; \
			break; \
		case Rgb_8: \
			c = bg; \
			mapper = dpDev->cMap->getColorMapper(); \
			mapper ((Xgl_cmap)dpDev->cMap, &c, &pixIndex, TRUE); \
			bgGt.r = bgGt.g = bgGt.b = idx2Float[pixIndex]; \
			break; \
		case Rgb_24: \
			bgGt.r = bg.rgb.r; bgGt.g = bg.rgb.g; bgGt.b = bg.rgb.b; \
			break; \
		default: return 0; \
	} \
	UpdateAttr (window_bg_color, HK_WINDOW_BG_COLOR, bgGt)

// TODO: heavy optimization

XglDpCtxShareGt::newFrame(void)
{
    INTRACE("XglDpCtxShareGt::newFrame");
 
    SetBounds;   
    SetBackground;
 
    hardware->post (XGLI_DLX_OP_WCLR, 0, NULL, TRUE);
 
    OUTRACE("XglDpCtxShareGt::newFrame Done");
    return 1;
}
