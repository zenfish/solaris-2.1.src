/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx3dGs.cc	1.32	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "DpDevGs.h"         // for LI3 reference port
#include "DpCtx3dGs.h"
#include "GsMac.h"

extern void xgli_gs_gpsi_set_depth_cue(XglContext3d*, Gpsi_dev_info*,
                                       float, float, float, float);
extern void xgli_gs_gpsi_set_depth_cue_flag(Gpsi_dev_info*, int);
extern void xgli_gs_gpsi_set_draw_buffer(Gpsi_dev_info*, int);
extern void xgli_gs_gpsi_set_display_buffer(Gpsi_dev_info*, int);
extern void xgli_gs_gpsi_dbuf_on(Gpsi_dev_info*);
extern void xgli_gs_gpsi_dbuf_off(Gpsi_dev_info*);


class XglRasterWin;

////////////////////////////////////////////////////////////////////
//
// These primatives have not been implemented at this time. They all 
// return success to avoid core dumping. There is no rendering from 
// any of these primatives.
//
// These will eventually be written in the li1 level, or if the li2
// primative is required, the primative will be written in it's own
// file.
//

#define XGLI_GS_NOT_IMPLEMENTED(fn)			\
fn							\
{							\
    XGLI_GS_TRACE("\n%s NOT IMPLEMENTED.\n\n", #fn);	\
    return 0;						\
}


//
// ********** LI1 ********** //
//
//    Rendering Primitives
//
XGLI_GS_NOT_IMPLEMENTED(int XglDpCtx3dGs::li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*))

// New for XGL3.0
XGLI_GS_NOT_IMPLEMENTED(int XglDpCtx3dGs::li1TriangleList(XglPrimData*))

////////////////////////////////////////////////////////////////////


XglDpCtx3dGs::XglDpCtx3dGs(XglContext3d*   ctx,
			   XglRasterWin*   raster_info,
			   Cg12_info*      fb_info,
			   Gpsi_dev_info*  gpsi_dev_info,
			   Gpsi_ctx_cache* cache_info,
			   XglDpDevGs*     dp_dev) :

                                 XglDpCtx3d(ctx),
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
    TRACE("XglDpCtx3dGs::XglDpCtx3dGs - constructor");

    //
    // LI3 reference port initialization.
    //
    refDpCtx.setImagePixRect(dpDev->getWinPixRect());
    refDpCtx.SetDoMaskAndRop(FALSE);

    refDpCtx.setZbufferPixRect(dpDev->getZbufferPixRect());


    //
    // Initialize GS GPSI 3D viewport.
    //
    gpsi_dev_info->flags = INIT_VIEWPORT | THREE_D_CTX;


    //
    // Set up the bit masks for derived data for the primatives concerns.
    //
    viewConcernBits.a = XGLI_VIEW_A_MC_TO_CC | 
                        XGLI_VIEW_A_DC_TO_CC |
			XGLI_VIEW_A_CC_TO_DC;
    viewConcernBits.b = NULL;
    viewConcernBits.c = NULL;

    //
    // Create a view concern object for all primatives.  viewConcern is also
    // member data of XglDpCtx3dGs of type XglViewConcern3d*.
    //
    viewConcern = viewGrpItf->createViewConcern(viewConcernBits);
}


//
// Defining this dummy destructor eliminates the warning:
//     warning: virtual function XglDpCtx3dGs::~XglDpCtx3dGs() cannot
//     be inlined
//
XglDpCtx3dGs::~XglDpCtx3dGs(){}


//////////////////////////////////////////////////////////////
//
// These primatives are currently implemented through LI3.
// They can be implemented at LI1 if performance requires.
//

int 
XglDpCtx3dGs::li1SetPixel(
    Xgl_pt_i2d* pt, 
    Xgl_color*  color)
{
    TRACE("XglDpCtx3dGs::li1SetPixel()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    refDpCtx.li1SetPixel(pt, color);

    return 1;
}


int 
XglDpCtx3dGs::li1GetPixel(
    Xgl_pt_i2d*  pt,
    Xgl_color*   color,
    Xgl_boolean* obscured)
{
    TRACE("XglDpCtx3dGs::li1GetPixel()");

    //
    // Update necessary changed attributes.
    //   If the last argument is cache->use_matrix, the current view matrix
    //   will not be updated since this primative currenly does not use
    //   the view matrix.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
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
XglDpCtx3dGs::li1Image(
    Xgl_pt_f3d*      pt, 
    Xgl_bounds_i2d*  bound, 
    XglRaster*       ras)
{
    XGLI_GS_TRACE("\n%s NOT IMPLEMENTED at LI3.\n\n", 
                  "XglDpCtx3dGs::li1Image()");
    
    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);
 
    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    TRACE("GS: refDpCtx.li1Image(pt, bound, ras);");
   
    return 1;
}


int 
XglDpCtx3dGs::li1CopyBuffer(
    Xgl_bounds_i2d* src_rect,
    Xgl_pt_i2d*     dest_pos,
    XglRaster*      src_ras)
{
    TRACE("XglDpCtx3dGs::li1CopyBuffer()");

    //
    // Update necessary changed attributes.
    //
    // TODO handle more attr changes.
    updateChangedAttrs3d(&XglDpCtx3dGs::handleCopyBufferChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    //
    // FB to Mem copy.
    //
    if (!sharedLi1CopyBuffer(src_rect, dest_pos)) {
     
        TRACE("\t\tGs: Check for FB to FB");
 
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
XglDpCtx3dGs::li1SetMultiPixel(
    Xgl_usgn32	count,
    Xgl_pt_i2d* pt,
    Xgl_color*	color)
{
    TRACE("XglDpCtx3dGs::li1SetMultiPixel()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);
 
    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    refDpCtx.li1SetMultiPixel(count, pt, color);
    
    return 1;			     
}


int 
XglDpCtx3dGs::li1SetPixelRow(
    Xgl_usgn32 stcol, 
    Xgl_usgn32 row,
    Xgl_usgn32 count, 
    Xgl_color* colors)
{
    TRACE("XglDpCtx3dGs::li1SetPixelRow()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);
 
    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    refDpCtx.li1SetPixelRow(stcol, row, count,colors);
    
    return 1;			     
}


//////////////////////////////////////////////////////////////
