/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dGs.cc	1.25	92/10/23 SMI"	/* SOURCE	*/

//
// These primatives have not been implemented at this time. They all 
// return success to avoid core dumping. There is no rendering from 
// any of these primatives.
//
// These will eventually be written in the li1 level, or if the li2
// primative is required, the primative will be written in it's own
// file.
//

#include "xgli/Context2d.h"
#include "DpDevGs.h"   // for LI3 reference port
#include "DpCtx2dGs.h"
#include "GsMac.h"


class XglRasterWin;


XglDpCtx2dGs::XglDpCtx2dGs(XglContext2d*   ctx,
			   XglRasterWin*   raster_info,
			   Cg12_info*      fb_info,
			   Gpsi_dev_info*  gpsi_dev_info,
			   Gpsi_ctx_cache* cache_info,
			   XglDpDevGs*     dp_dev) :

                                 XglDpCtx2d(ctx),
                                 XglDpCtxGs(ctx, 
					    raster_info,
					    fb_info,
					    gpsi_dev_info,
					    cache_info),

                                 // raster_info same as dpDev->getDevice()
                                 refDpCtx(raster_info, ctx),
				 dr(raster_info->getDrawable()),
				 dpDev(dp_dev)
{
    TRACE("XglDpCtx2dGs::XglDpCtx2dGs - constructor");

    //
    // LI3 reference port initialization.
    //
    refDpCtx.setImagePixRect(dpDev->getWinPixRect());
    refDpCtx.SetDoMaskAndRop(FALSE);

    //
    //
    // Initialize GS GPSI 2D viewport.
    //
    gpsi_dev_info->flags = INIT_VIEWPORT;   // Default is 2d context


    //
    // Set up the bit masks for derived data for the line concerns we have.
    //
    viewConcernBits = XGLI_VIEW_A_MC_TO_CC | 
		      XGLI_VIEW_A_DC_TO_CC | 
		      XGLI_VIEW_A_CC_TO_DC;
    //
    // Create a view concern object all primatives.  viewConcern is also
    // member data of XglDpCtx2dGs of type XglViewConcern2d*.
    //
    viewConcern = viewGrpItf->createViewConcern(viewConcernBits);
}


//
// Defining this dummy destructor eliminates the warning:
//     warning: virtual function XglDpCtx2dGs::~XglDpCtx2dGs() cannot
//     be inlined
//
XglDpCtx2dGs::~XglDpCtx2dGs(){}


//////////////////////////////////////////////////////////////
//
// These primatives are currently implemented through LI3.
// They can be implemented at LI1 if performance requires.
//

int 
XglDpCtx2dGs::li1SetPixel(
    Xgl_pt_i2d* pt, 
    Xgl_color*  color)
{
    TRACE("XglDpCtx2dGs::li1SetPixel()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    refDpCtx.li1SetPixel(pt, color);

    return 1;
}


int 
XglDpCtx2dGs::li1GetPixel(
    Xgl_pt_i2d*  pt,
    Xgl_color*   color,
    Xgl_boolean* obscured)
{
    TRACE("XglDpCtx2dGs::li1GetPixel()");

    //
    // Update necessary changed attributes.
    //   If the last argument is cache->use_matrix, the current view matrix 
    //   will not be updated since this primative currenly does not use 
    //   the view matrix.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       cache->use_matrix);

    WIN_LOCK(dr);

    //
    // Window covered or closed; don't do anything
    //
    if (dr->windowIsObscured()) {
        WIN_UNLOCK(dr);
        return 0;
    }

    if (dr->clipChanged())
        dpDev->reactToWindowChange();

    *obscured = refDpCtx.li1GetPixel(pt, color);

    WIN_UNLOCK(dr);

    return 1;
}


int 
XglDpCtx2dGs::li1Image(
    Xgl_pt_f2d*      pt, 
    Xgl_bounds_i2d*  bound, 
    XglRaster*       ras)
{
    XGLI_GS_TRACE("\n%s NOT IMPLEMENTED at LI3.\n\n", 
		  "XglDpCtx2dGs::li1Image()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    TRACE("GS: refDpCtx.li1Image(pt, bound, ras);");
    
    return 1;			     
}


int
XglDpCtx2dGs::li1CopyBuffer(
    Xgl_bounds_i2d* src_rect,
    Xgl_pt_i2d*     dest_pos,
    XglRaster*      src_ras)
{
    TRACE("XglDpCtx2dGs::li1CopyBuffer()");

    //
    // Update necessary changed attributes.
    //
    // TODO handle more attr changes. 
    updateChangedAttrs(&XglDpCtx2dGs::handleCopyBufferChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    //
    // FB to Mem copy.
    //
    if (!sharedLi1CopyBuffer(src_rect, dest_pos)) {

        //
        // Mem to FB copy.
        //
        TRACE("\t\tGs: Mem to FB");
        refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, src_rect, dest_pos,
                                      src_ras);
    }

    return 1;
}


int
XglDpCtx2dGs::li1SetMultiPixel(
    Xgl_usgn32	count,
    Xgl_pt_i2d* pt,
    Xgl_color*	color)
{
    TRACE("XglDpCtx2dGs::li1SetMultiPixel()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    refDpCtx.li1SetMultiPixel(count, pt, color);
    
    return 1;			     
}


int 
XglDpCtx2dGs::li1SetPixelRow(
    Xgl_usgn32 stcol, 
    Xgl_usgn32 row,
    Xgl_usgn32 count, 
    Xgl_color* colors)
{
    TRACE("XglDpCtx2dGs::li1SetPixelRow()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    refDpCtx.li1SetPixelRow(stcol, row, count,colors);
    
    return 1;			     
}

/////////////////////////////////////////////////////////////
