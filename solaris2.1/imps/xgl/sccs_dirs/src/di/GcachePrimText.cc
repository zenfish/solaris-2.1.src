/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimText.cc	1.3	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/GcachePrimText.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/Device.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/SfontUtil.h"


					
Xgl_boolean
XglGcachePrimText::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_TEXT)
	return TRUE;
    else
	return XglGcachePrimPtList::isA(t);
}

void
XglGcachePrimText::cache(XglContext* ctx,
                         void* str,
		         Xgl_pt_f3d* spot,
		         Xgl_pt_f3d dir[])
{

    savedSfont0 =			ctx->getSfont0();
    savedSfont1 = 			ctx->getSfont1();
    savedSfont2 = 			ctx->getSfont2();
    savedSfont3 = 			ctx->getSfont3();
    savedStextCharEncoding = 		ctx->getStextCharEncoding();
    savedStextCharExpansionFactor = 	ctx->getStextCharExpansionFactor();
    savedStextCharHeight = 		ctx->getStextCharHeight();
    savedStextCharSlantAngle =		ctx->getStextCharSlantAngle();
    savedStextCharSpacing = 		ctx->getStextCharSpacing();
    savedStextCharUpVector = 		ctx->getStextCharUpVector();
    savedStextAlignHoriz = 		ctx->getStextAlignHoriz();
    savedStextAlignVert = 		ctx->getStextAlignVert();
    savedStextPath = 			ctx->getStextPath();
    savedStextPrecision = 		ctx->getStextPrecision();

    display_pll = plm.get_pll();
    orig_prim_type = XGL_PRIM_STROKE_TEXT;
    render_prim_type = XGL_PRIM_MULTIPOLYLINE;

    if (ctx->getObjType() == XGL_3D_CTX) {
	saved_ctx_is_3d = TRUE;
	plm.reset(XGL_PT_F3D);
	(void)xgli_stroketext_to_mpline3d((XglContext3d*)ctx, str, spot, dir, &plm);

	Xgl_usgn32 num_planes = saveModelClippingState((XglContext3d*)ctx);
	if (num_planes > 0)
	    modelClipMpline((XglContext3d*)ctx);
    }
    else {
	Xgl_pt_f2d	pt_2d;

	pt_2d.x = spot->x;
	pt_2d.y = spot->y;
	saved_ctx_is_3d = FALSE;
	plm.reset(XGL_PT_F2D);
	(void)xgli_stroketext_to_mpline2d((XglContext2d*)ctx, str, &pt_2d, NULL, &plm);
    }
    
}

void
XglGcachePrimText::display(XglContext* c)
{
    Xgl_boolean	do_retained;
    
    setupPrimData();
    do_retained = ((c->getDevice()->getObjType() == XGL_WIN_RAS) &&
		   (((XglRasterWin*)c->getDevice())->getDoRetained()));
    
    if ((c->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
	XglContext3d*	ctx = (XglContext3d*) c;

	ctx->assignCurStrokeAsText();
	ctx->initItfMgrUdTableFlag();
	ctx->getItfMgr()->li1MultiPolyline(&primData, FALSE, do_retained);
	ctx->getUpdateTable()->setViewGroupChanged(FALSE);
    }
    else if ((c->getObjType() == XGL_2D_CTX) && !saved_ctx_is_3d) {
	XglContext2d*	ctx = (XglContext2d*) c;

	ctx->assignCurStrokeAsText();
	ctx->initItfMgrUdTableFlag();
	ctx->getItfMgr()->li1MultiPolyline(&primData, FALSE, do_retained);
	ctx->getUpdateTable()->setViewGroupChanged(FALSE);	
    }
    else {
	//TODO error mismatch
    }
}

Xgl_boolean
XglGcachePrimText::validate(XglContext* ctx)
{
    if ((ctx->getObjType() == XGL_3D_CTX) && !saved_ctx_is_3d)
	return FALSE;
    
    if ((savedSfont0 !=				ctx->getSfont0()) ||
	(savedSfont1 != 			ctx->getSfont1()) ||
	(savedSfont2 != 			ctx->getSfont2()) ||
	(savedSfont3 != 			ctx->getSfont3()) ||
	(savedStextCharEncoding != 		ctx->getStextCharEncoding()) ||
	(savedStextCharExpansionFactor != 	ctx->getStextCharExpansionFactor()) ||
	(savedStextCharHeight != 		ctx->getStextCharHeight()) ||
	(savedStextCharSlantAngle !=		ctx->getStextCharSlantAngle()) ||
	(savedStextCharSpacing != 		ctx->getStextCharSpacing()) ||
	(savedStextCharUpVector.x != 		ctx->getStextCharUpVector().x) ||
	(savedStextCharUpVector.y != 		ctx->getStextCharUpVector().y) ||
	(savedStextAlignHoriz != 		ctx->getStextAlignHoriz()) ||
	(savedStextAlignVert != 		ctx->getStextAlignVert()) ||
	(savedStextPath != 			ctx->getStextPath()) ||
	(savedStextPrecision != 		ctx->getStextPrecision())) {
	return FALSE;
    }
    if (saved_ctx_is_3d &&
	(ctx->getObjType() == XGL_3D_CTX))
    	return (validateModelClippingState((XglContext3d*)ctx));
    else
	return (TRUE);
}

