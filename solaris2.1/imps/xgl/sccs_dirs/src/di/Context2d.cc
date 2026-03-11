/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Context2d.cc 1.58     92/10/23 SMI"

//
// This file holds the XglContext2d member functions.
// It includes all the get() and set() functions
// corresponding to dimension dependent context
// attributes (eg: setDcViewport()). It includes the
// primitive operators available on 2D contexts (eg:
// multiPolyline()).
// It also holds the constructor and destructor of
// the XglContext2d class as well as some internal
// operators such as getItfMgr() for instance.
//

#include "xgli/Context2d.h"
#include "xgli/Cmap.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/UpdateTable.h"
#include "xgli/StrokeGroup.h"
#include "xgli/ViewCache2d.h"
#include "xgli/ViewGrp2dConfig.h"
#include "xgli/RectData2d.h"
#include "xgli/ConicData2d.h"
#include "xgli/GlobalState.h"
#include "xgli/SysState.h"
#include "xgli/SwpCtx2d.h"
#include "xgli/RasterWin.h"
#include "xgli/CheckBbox.h"
#include "xgli/Transform.h"
#include "xgli/Gcache.h"
#include "xgli/GcachePrim.h"

class XglConicData2d;
class XglRectData2d;
 
//
// XglContext2d class Constructor
//

//
// The main goal of the XglContext2d class constructor is to
// initialize all attributes to the XGL API default values
// as well as any relevant cached data.
//
// It requires the founding system state.
//
 
XglContext2d::XglContext2d(XglSysState* sys_state) : XglContext(sys_state)
{
    //
    // Initialize objType
    //
    objType = XGL_2D_CTX;

    //
    // Initialize Context attributes which are dimension dependent
    //
    dcViewport.xmin = -1.0;
    dcViewport.xmax =  1.0;
    dcViewport.ymin = -1.0;
    dcViewport.ymax =  1.0;
    pickAperture = dcViewport;
    vdcWindow = dcViewport;
    viewClipBounds = vdcWindow;

    //
    // Initialize Context Derived state
    //
    currentStroke     = NULL;
    updateTable       = new XglUpdateTable;
    lineStrokeGroup   = new XglStrokeGroup(this, XglStrokeGroup::XGLI_LINE);
    textStrokeGroup   = new XglStrokeGroup(this, XglStrokeGroup::XGLI_TEXT);
    edgeStrokeGroup   = new XglStrokeGroup(this, XglStrokeGroup::XGLI_EDGE);
    markerStrokeGroup = new XglStrokeGroup(this, XglStrokeGroup::XGLI_MARKER);
    surfFrontStrokeGroup = new XglStrokeGroup(this, XglStrokeGroup::XGLI_HOLLOW_SURF_FRONT);
    surfFrontStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
    viewCache         = new XglViewCache2d(this);
    viewGrp           = new XglViewGrp2dItf(this);

    //
    // Set dimension of Transforms to 2D
    //
    globalModelTrans->setDimension(XGL_TRANS_2D);
    localModelTrans->setDimension(XGL_TRANS_2D);
    viewTrans->setDimension(XGL_TRANS_2D);

    // TODO: error processing if creation fails ???
    swp = sysState->getGlobalState()->createSwpCtx(this);
}

//
// XglContext2d class Destructor
//   
 
//
// The main goals of the XglContext2d class destructor are to
// remove the dying context from the users list of all the
// Device Independent objects it is still using and to trigger
// the destruction of all Device Dependent objects which would
// depend on its existence (ie: swp and update tables).
//
 
XglContext2d::~XglContext2d()
{
    // Pop until we have freed all memory
    while (stackPointer) pop();

    XGLI_DELETE(swp);
    XGLI_DELETE(updateTable);
    XGLI_DELETE(lineStrokeGroup);
    XGLI_DELETE(textStrokeGroup);
    XGLI_DELETE(edgeStrokeGroup);
    XGLI_DELETE(markerStrokeGroup);
    XGLI_DELETE(surfFrontStrokeGroup);
    XGLI_DELETE(viewCache);
    XGLI_DELETE(viewGrp);
}


//
// External Functions: Map to API
//
 
 
  //
  // Get functions
  //

// Note: Most of the Get functions are inline in Context2dInline.h

const Xgl_bounds_d2d& XglContext2d::getDcViewport()
{
    if (vdcMap != XGL_VDC_MAP_OFF) {
        // XGL calculates the DC viewport when mapping is not off. 
        dcViewport = ((XglViewCache2d*) viewCache)->getViewportDc();
    }
    return dcViewport;
}

  //
  // Set functions
  //

void XglContext2d::setDeferralMode(Xgl_deferral_mode deferral_mode)
{
    if (deferralMode == deferral_mode) {
        return;
    }

    if (sysState->getErrorDetection()) {
        if (deferral_mode != XGL_DEFER_ASTI &&
	    deferral_mode != XGL_DEFER_ASAP) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_2D_CTX,
                        "XGL_CTX_DEFERRAL_MODE", NULL);
	    return;
	}
    }   

    deferralMode = deferral_mode;
    updateTable->markDeferralModeMask();
 
    if (deferralMode == XGL_DEFER_ASAP) { 
        flush(XGL_FLUSH_BUFFERS); 
    }
}

void XglContext2d::setDevice (XglDevice* new_device)
{
    Xgl_boolean result;
    result = exchange(new_device, (XglObject**)&device);

    // If a new device was set and it was non null then ..
    if (result && device) {
        // TODO: verify all groups are marked

        // Invalidate all Bits in the updateTable
        updateTable->markLineGroup(Xgl_usgn32 (-1));
        updateTable->markStextGroup(Xgl_usgn32 (-1));
        updateTable->markCurvesGroup(Xgl_usgn32 (-1));
        updateTable->markNurbsCurveGroup(Xgl_usgn32 (-1));
        updateTable->markNurbsSurfGroup(Xgl_usgn32 (-1));
        updateTable->markMarkerGroup(Xgl_usgn32 (-1));
        updateTable->markAnnotTextGroup(Xgl_usgn32 (-1));
        updateTable->markEdgeGroup(Xgl_usgn32 (-1));
        updateTable->markPickGroup(Xgl_usgn32 (-1));
        updateTable->markRasterGroup(Xgl_usgn32 (-1));
        updateTable->markSurfFrontGroup(Xgl_usgn32 (-1));
        updateTable->markSurfGeneralGroup(Xgl_usgn32 (-1));
        updateTable->markArcGroup(Xgl_usgn32 (-1));
        updateTable->markGeneralGroup(Xgl_usgn32 (-1));

        // Assume that the global update table flag is always set to TRUE
        // when setDevice occurs
        updateTable->setViewGroupChanged(TRUE);

        // Invalidate all Bits in the strokegroup
        lineStrokeGroup->markGroup(Xgl_usgn32(-1));
        edgeStrokeGroup->markGroup(Xgl_usgn32(-1));
        markerStrokeGroup->markGroup(Xgl_usgn32(-1));
        textStrokeGroup->markGroup(Xgl_usgn32(-1));


        // Invalidate the i2h Bit in the context. Steve feels that
        // the opt to check if i2h now is the same as i2h the previous time
        // it was associated is not worth it.
/*
        // TODO: Should be done only for index color type
        if (device->getObjType() == XGL_WIN_RAS) {
            updateTable->markWinRasPixelMappingMask();
        }
*/
        itfMgr = (XglItfMgr2d*)device->retriItfMgr(this);

        // switch the itfMgr that swp is pointing to
        swp->setItfMgr(itfMgr);

        // TODO: The Ctx should get the Interface manager's cached max dev
        // coords and  should check it against the dev coord of the device
        // if they are different, should call
        //          updateTable->markDevMaxCoordMask()

        //
        // Tell the viewCache dcViewport has changed
        //
	((XglViewCache2d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_DC_VIEWPORT);


        colorType = device->getColorType();
     
        // Re-evaluate the buffer to be rendered into
        realRenderBuffer &= ~(XGL_RENDER_DRAW_BUFFER|XGL_RENDER_DISPLAY_BUFFER);
        if (device->getObjType() == XGL_WIN_RAS) {
            if (((XglRasterWin*)device)->getBuffersAllocated() > 1) {
                realRenderBuffer |=
              renderBuffer & (XGL_RENDER_DRAW_BUFFER|XGL_RENDER_DISPLAY_BUFFER);
            }
            else {
                realRenderBuffer |= (renderBuffer & XGL_RENDER_DRAW_BUFFER);
                realRenderBuffer &= ~XGL_RENDER_DISPLAY_BUFFER;
            }
        }
        else {
            realRenderBuffer |= (renderBuffer & XGL_RENDER_DRAW_BUFFER);
            realRenderBuffer &= ~XGL_RENDER_DISPLAY_BUFFER;
        }

        // Re-evaluate the real plane mask
        realPlaneMask = planeMask &  device->getCmap()->getPlaneMaskMask();
        updateTable->markPlaneMaskMask();

    }
    // If a NULL device then set itfMgr as NULL and
    // cached colorType as RGB
    else if (!device) {
        colorType = XGL_COLOR_RGB;
        itfMgr = NULL;
        realRenderBuffer &= ~(XGL_RENDER_DRAW_BUFFER|XGL_RENDER_DISPLAY_BUFFER);
        realPlaneMask = planeMask;
        updateTable->markPlaneMaskMask();
    }
}

void XglContext2d::setPickBufferSize(Xgl_usgn32 var)
{
    if (pickEnable != FALSE) {
        XGLI_DI_ERROR(sysState, "di-169", getObjType(),
                      "XGL_CTX_PICK_BUFFER_SIZE", NULL);
        return;
    }

    // Flush any remaining HW picks, even if size has not changed
    itfMgr->li1PickBufferFlush();

    if (pickBufferSize != var) {
        pickBufferSize = var;

        XGLI_DELETE_ARRAY(pickBuffer.buffer);
        pickBuffer.buffer = new Xgl_pick_info[pickBufferSize];
        updateTable->markPickBufferSizeMask();
        if (pickBuffer.buffer == NULL) {
            // TODO: error processing was
            // xgli_sys_error_report (XGL_ERR_NUM(-1), (char*)NULL);
            return;
        }
    }    

    // "Clear" the pick buffer, even if size has not changed
    pickBuffer.num_events = 0;
    pickBuffer.cur_event = 0;
}

void XglContext2d::setVdcMap(Xgl_vdc_map vdc_map)
{
    if (sysState->getErrorDetection()) {
        if (vdc_map != XGL_VDC_MAP_OFF &&
	    vdc_map != XGL_VDC_MAP_ALL &&
	    vdc_map != XGL_VDC_MAP_ASPECT &&
	    vdc_map != XGL_VDC_MAP_DEVICE) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_2D_CTX, "XGL_CTX_VDC_MAP",
                          NULL);
	    return;
	}
    }

    if (vdcMap != vdc_map) {
        vdcMap = vdc_map;
        // Reprocess the dcViewport and realVdcWindow
        updateTable->setViewGroupChanged(TRUE);
        ((XglViewCache2d*) viewCache)->invalidateData
                                (XGLI_VIEW_3D_INVALIDATE_VDC_MAP);
    }
}

void XglContext2d::setVdcOrientation(Xgl_vdc_orientation vdc_orientation)
{
    if (sysState->getErrorDetection()) {
        if (vdc_orientation != XGL_Y_DOWN_Z_AWAY &&
	    vdc_orientation != XGL_Y_UP_Z_TOWARD) {  
            XGLI_DI_ERROR(sysState, "di-102", XGL_2D_CTX,
                          "XGL_CTX_VDC_ORIENTATION", NULL);
	    return;
	}
    }
 
    if (vdcOrientation != vdc_orientation) {
        vdcOrientation = vdc_orientation;
        updateTable->setViewGroupChanged(TRUE);
        ((XglViewCache2d*) viewCache)->invalidateData
                                (XGLI_VIEW_3D_INVALIDATE_VDC_ORIENTATION);
    }
}

void XglContext2d::setPickAperture (const Xgl_bounds_d2d& var)
{
    if (var.xmin != pickAperture.xmin ||
        var.xmax != pickAperture.xmax ||
        var.ymin != pickAperture.ymin ||
        var.ymax != pickAperture.ymax ){
        pickAperture = var;
        ((XglUpdateTable*)updateTable)->markPickApertureMask();
    }
}

void XglContext2d::setDcViewport (const Xgl_bounds_d2d& dc_viewport)
{
    if (sysState->getErrorDetection()) {
        if ( dc_viewport.xmax <= dc_viewport.xmin ||
	    dc_viewport.ymax <= dc_viewport.ymin) {    
	    XGLI_DI_ERROR(sysState, "di-102", XGL_2D_CTX,
                          "XGL_CTX_DC_VIEWPORT", NULL);
	    return;
	}
	if (vdcMap != XGL_VDC_MAP_OFF) {
	    XGLI_DI_ERROR(sysState, "di-105", XGL_2D_CTX,
                          "XGL_CTX_DC_VIEWPORT", NULL);
            return ;
        }   
    }    
 
    if (vdcMap == XGL_VDC_MAP_OFF) {
         if (dc_viewport.xmin != dcViewport.xmin ||
             dc_viewport.xmax != dcViewport.xmax ||
             dc_viewport.ymin != dcViewport.ymin ||
             dc_viewport.ymax != dcViewport.ymax) {
             dcViewport = dc_viewport;
             updateTable->setViewGroupChanged(TRUE);
             ((XglViewCache2d*) viewCache)->invalidateData
                                (XGLI_VIEW_3D_INVALIDATE_DC_VIEWPORT);
         }
    }

}

void XglContext2d::setVdcWindow (const Xgl_bounds_d2d& var)
{
    if (var.xmin != vdcWindow.xmin ||
        var.xmax != vdcWindow.xmax ||
        var.ymin != vdcWindow.ymin ||
        var.ymax != vdcWindow.ymax ){
        vdcWindow = var;
        updateTable->setViewGroupChanged(TRUE);
        ((XglViewCache2d*) viewCache)->invalidateData
                                (XGLI_VIEW_3D_INVALIDATE_VDC_WINDOW);
    }
}

void XglContext2d::setViewClipBounds (const Xgl_bounds_d2d& var)
{
    if (var.xmin != viewClipBounds.xmin ||
        var.xmax != viewClipBounds.xmax ||
        var.ymin != viewClipBounds.ymin ||
        var.ymax != viewClipBounds.ymax ){
        viewClipBounds = var;
        updateTable->setViewGroupChanged(TRUE);
        ((XglViewCache2d*) viewCache)->invalidateData
                                (XGLI_VIEW_3D_INVALIDATE_VCLIP_BOUNDS);
    }
}


// Attributes applicable to front stroke group

void XglContext2d::setSurfAaBlendEq(Xgl_blend_eq var) 
{
    if (surfAaBlendEq == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_SURF_AA_BLEND_EQ", NULL);
	    return;
	}
    }
    surfAaBlendEq = var;
    updateTable->markSurfAaBlendEqMask();
    surfFrontStrokeGroup->setAaBlendEqMask(var);
}
    
void XglContext2d::setSurfAaFilterWidth(Xgl_usgn32 var) 
{
    if (surfAaFilterWidth == var) 
        return;
    
    surfAaFilterWidth = var;
    updateTable->markSurfAaFilterWidthMask();
    surfFrontStrokeGroup->setAaFilterWidthMask(var);
}

//
// 2D context Primitive Operators
//

//
// Those functions are the C++ interface corresponding to the
// XGL C API primitive operators. They are called from the
// C to C++ wrappers.
//

void XglContext2d::flush(Xgl_usgn32 flush_action)
{
    if (device == (XglDevice *) 0) {
        return;
    }
 
    // TODO: error processing: reject incorrect flush_action ???
 
    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        // sw_override = FALSE, do_retained = TRUE
        itfMgr->li1Flush(flush_action, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1Flush(flush_action);
    }

    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"
 }
 
void XglContext2d::newFrame()
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // No generic error checking relevant for this primitive
 
    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1NewFrame(FALSE, TRUE);
    }
    else { 
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1NewFrame();
    }

    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::pickClear(void)
{    
    // TODO: isn't there something to do even when no device attached?
    if (device == (XglDevice *) 0) {
        return;
    }
     
    // No generic error checking relevant for this primitive
     
    // Backing store is irrelevant to picking

    // Initialize the update flag as not changed
    itfMgr->initGlobalUdTableFlag();

    // Flush any latent Device pipeline pick
    itfMgr->li1PickBufferFlush();
     
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);

    pickBuffer.num_events = 0;
    pickBuffer.cur_event = 0;
}

void XglContext2d::pickGetIdentifier(
    Xgl_usgn32*     count,
    Xgl_pick_info   user_list[])
{
    Xgl_usgn32		i, j, k;

    if (device == (XglDevice *) 0) {
        return;
    }
     
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (count == NULL || user_list == NULL) {
	    // TODO: pickGetIdentifier: create a new di-number for this
            XGLI_DI_ERROR(sysState, "di-170", XGL_2D_CTX, NULL, NULL);
	    return;
        }
    }
     
    // Initialize the update flag as not changed
    itfMgr->initGlobalUdTableFlag();
     
    // Flush any latent Device pipeline pick
    itfMgr->li1PickBufferFlush(); 
 
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);

    if ((*count = pickBuffer.cur_event) == 0)
        return;
 
    if (pickStyle == XGL_PICK_FIRST_N) {
        for (i = 0; i < pickBuffer.num_events; i++)
            user_list[i] = pickBuffer.buffer[i];
    } else {
        i = 0;
        j = pickBuffer.cur_event - 1;
        k = pickBuffer.num_events;
 
        while (k--) {
            user_list[i++] = pickBuffer.buffer[j--];
            if (j == -1)
                j = pickBufferSize - 1;
        }
    }
    // clear the pickBuffer counts
    pickBuffer.num_events = pickBuffer.cur_event = 0;
}

void XglContext2d::checkBbox(Xgl_primitive_type prim_type,
                             Xgl_bbox*          bbox,
                             Xgl_geom_status*   bbox_status)
{
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (bbox == NULL || bbox_status == NULL) {
            // TODO: checkBbox: create a new di-number for this
            XGLI_DI_ERROR(sysState, "di-170", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }
 
    *bbox_status = XgliUt2dCheckBbox(this, prim_type, bbox);
}

Xgl_cache_display
XglContext2d::displayGcache(Xgl_gcache	gcache_obj,
			    Xgl_boolean	test,
			    Xgl_boolean	display)
{
    XglGcache*		gcache;
    XglGcachePrim*	prim;
    Xgl_cache_display	ret_val;
    Xgl_boolean		do_display;
    gcache = (XglGcache*) gcache_obj;

    prim = gcache->getGcachePrim();
    if (prim == NULL) {
	return (XGL_CACHE_NOT_CHECKED);
    }
    
    if ((prim->getDisplayPrimType() != XGL_PRIM_NONE) &&
	prim->getSavedCtxIs3d() ) {
	// TODO error dimension mis-match
	return(XGL_CACHE_NOT_CHECKED); /* ctx dims don't match; best fit */
    }

    if (test) {
	if ((prim->getDisplayPrimType() != XGL_PRIM_NONE) &&
	    (prim->validate(this))) {
	    do_display = display;
	    ret_val = XGL_CACHE_DISPLAY_OK;
	}
	else {
	    do_display = FALSE;
	    ret_val = XGL_CACHE_ATTR_STATE_DIFFERENT;
	}
    }
    else {
	do_display = display;
	ret_val = XGL_CACHE_NOT_CHECKED;
    }
    if ((prim->getDisplayPrimType() != XGL_PRIM_NONE) &&  do_display) {
	prim->display(this);
    }
    
    return ret_val;
}

     
//   
// Raster Operations
//   
 
void XglContext2d::copyBuffer(Xgl_bounds_i2d* rect,
                              Xgl_pt_i2d*     pos,
                              XglRaster*      ras)
{
    Xgl_obj_type     src_type, dest_type;

    if (device == (XglDevice*)0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (ras == NULL) {
            // TODO: copyBuffer: create a new di-number for this
            XGLI_DI_ERROR(sysState, "di-170", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }

    src_type  = ras->getObjType();
    dest_type = device->getObjType();

    Xgl_bounds_i2d   new_rect;

    if (!rect) {
        Xgl_pt_d3d max_dev;

        new_rect.xmin = new_rect.ymin = 0;

        max_dev = ras->getMaximumCoordinates();
        new_rect.xmax = max_dev.x;
        new_rect.ymax = max_dev.y;
        rect = &new_rect;
    }

    Xgl_pt_i2d  new_pos;

    if (!pos) {
        new_pos.x = new_pos.y = 0;
        pos = &new_pos;
    }

    if (src_type != XGL_MEM_RAS && dest_type == XGL_MEM_RAS) {
        // We can't get to the usual LI- predicate, so we go to
        // the Device.
        ras->copyBuffer(this, rect, pos);
        return;
    }

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1CopyBuffer(rect, pos, ras, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1CopyBuffer(rect, pos, ras);
    }
 
    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"
}

Xgl_boolean XglContext2d::getPixel(Xgl_pt_i2d* position, Xgl_color* color)
{
    Xgl_boolean obscured = TRUE;
 
    if (device == (XglDevice *) 0) {
        return obscured;
    }
 
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (position == NULL) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return obscured;
        }
        if (color == NULL) {
            XGLI_DI_ERROR(sysState, "di-180", XGL_2D_CTX, NULL, NULL);
            return obscured;
        }
    }
     
    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1GetPixel(position, color, &obscured, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1GetPixel(position, color, &obscured);
    }
     
    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"

    return obscured;
}    

void XglContext2d::image(Xgl_pt_f2d*     pos,
                         Xgl_bounds_i2d* rect,
                         XglRaster*      src_ras)
{            
    if (device == (XglDevice *) 0) {
        return;
    }        
 
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (pos == NULL || src_ras == NULL) {
	    XGLI_DI_ERROR(sysState, "di-170", XGL_2D_CTX, NULL, NULL);    
            return;
        }    
    }

    Xgl_bounds_i2d  new_rect;

    if (!rect) {
        Xgl_pt_d3d max_dev;
 
        new_rect.xmin = new_rect.ymin = 0;
 
        max_dev = src_ras->getMaximumCoordinates(); 
        new_rect.xmax = max_dev.x;
        new_rect.ymax = max_dev.y;
        rect = &new_rect;
    }   

    if (device->getDoRetained() && !pickEnable) { 
        initItfMgrUdTableFlag(); 
        itfMgr->li1Image(pos, rect, src_ras, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag(); 
        itfMgr->li1Image(pos, rect, src_ras);
    }
             
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::setMultiPixel(Xgl_usgn32   count,
                                 Xgl_pt_i2d* pos,
                                 Xgl_color*  colors)
{            
    if (device == (XglDevice *) 0) {
        return;
    }
             
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (pos == NULL) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (colors == NULL) {
            XGLI_DI_ERROR(sysState, "di-180", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag(); 
        itfMgr->li1SetMultiPixel(count, pos, colors, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag(); 
        itfMgr->li1SetMultiPixel(count, pos, colors);
    }
 
    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"
}            

void XglContext2d::setPixel(Xgl_pt_i2d* pos, Xgl_color* color)
{
    if (device == (XglDevice *) 0) {
        return;
    }        
         
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (pos == NULL) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (color == NULL) {
            XGLI_DI_ERROR(sysState, "di-180", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }
             
    if (device->getDoRetained() && !pickEnable) { 
        initItfMgrUdTableFlag(); 
        itfMgr->li1SetPixel(pos, color, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag(); 
        itfMgr->li1SetPixel(pos, color);
    }
             
    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"
}

void XglContext2d::setPixelRow(Xgl_usgn32  stcol,
                               Xgl_usgn32  row,
                               Xgl_usgn32  count,
                               Xgl_color*  colors)
{
    if (device == (XglDevice *) 0) {
        return;
    }    

    if (!count)
        return;
 
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: should we test against max coordinates?
        if (colors == NULL) {
            XGLI_DI_ERROR(sysState, "di-180", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }

    if (device->getDoRetained()) {
        initItfMgrUdTableFlag(); 
        itfMgr->li1SetPixelRow(stcol, row, count, colors, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag(); 
        itfMgr->li1SetPixelRow(stcol, row, count, colors);
    }
 
    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"
}

void XglContext2d::annotationText(void* str, Xgl_pt_f2d* ref_pos, 
				  Xgl_pt_f2d* ann_pos)
{
    if (device == (XglDevice *) 0) {
        return;
    }
   // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (str == NULL) {
            XGLI_DI_ERROR(sysState, "di-138", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (ref_pos == NULL || ann_pos == NULL) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }    
     
    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();  
        itfMgr->li1AnnotationText(str, ref_pos, ann_pos, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();  
        itfMgr->li1AnnotationText(str, ref_pos, ann_pos);
    }
     
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::multiArc(Xgl_arc_list* arc_list)
{    
    if (device == (XglDevice *) 0) {
        return;
    }
     
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if ((arc_list == NULL) || (arc_list->arcs.i2d == NULL)) {
            XGLI_DI_ERROR(sysState, "di-137", XGL_2D_CTX, NULL, NULL);
            return;
        }
	if ((arc_list->type != XGL_MULTIARC_I2D) &&
	    (arc_list->type != XGL_MULTIARC_F2D) &&
	    (arc_list->type != XGL_MULTIARC_D2D)) {
	    XGLI_DI_ERROR(sysState, "di-218", XGL_2D_CTX, NULL, NULL);
	}
    }    
     
    XglConicData2d data(XGLI_CONIC_ARC, (void*) arc_list);

    if (device->getDoRetained() && !pickEnable) { 
        initItfMgrUdTableFlag();
        itfMgr->li1MultiArc(&data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiArc(&data);
    }
     
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}    

void XglContext2d::multiCircle(Xgl_circle_list* circle_list)
{    
    if (device == (XglDevice *) 0) {
        return;
    }
     

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if ((circle_list == NULL) || (circle_list->circles.i2d == NULL)) {
            XGLI_DI_ERROR(sysState, "di-137", XGL_2D_CTX, NULL, NULL);
            return;
        }
	if ((circle_list->type != XGL_MULTICIRCLE_I2D) &&
	    (circle_list->type != XGL_MULTICIRCLE_F2D) &&
	    (circle_list->type != XGL_MULTICIRCLE_D2D)) {
	    XGLI_DI_ERROR(sysState, "di-218", XGL_2D_CTX, NULL, NULL);
	}
    }

    XglConicData2d data(XGLI_CONIC_CIRCLE, (void*) circle_list);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1MultiCircle(&data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiCircle(&data);
    }
 
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::multiMarker(Xgl_pt_list* pl)
{
    shortcutProhibited = 0;	//if we dont find out otherwise, shortcut OK
				//next time
    if (device == (XglDevice *) 0) {
        shortcutProhibited = 1;
	return;
    }


    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
	shortcutProhibited = 1;

        // TODO: more checking of contents of pl ???
        if (pl == NULL) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }    


    //bypass full primdata setting if possible
    if(primData.getPointType() == pl->pt_type){
	//facet and tlist flags are ignored
	primData.setBbox((Xgl_bbox*)NULL);
	primData.setNumPl(1);
	primData.setPtLists(pl);
	primData.initL0();
    } else
	primData.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, pl,
				(Xgl_facet_list*)NULL);

    if (device->getDoRetained()){
	shortcutProhibited = 1;
	if(!pickEnable) {
	    initItfMgrUdTableFlag();
	    itfMgr->li1MultiMarker(&primData, FALSE, TRUE);
	} else {
	    itfMgr->initGlobalUdTableFlag();
	    itfMgr->li1MultiMarker(&primData);
	}
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiMarker(&primData);
    }

    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::multiPolyline(Xgl_bbox*    bounding_box,
                                 Xgl_usgn32   num_pt_lists,
                                 Xgl_pt_list* pl)
{
    shortcutProhibited = 0;	//if we dont find out otherwise, shortcut OK
				//next time
    if (device == (XglDevice *) 0) {
	shortcutProhibited = 1;
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
	shortcutProhibited = 1;

        // TODO: more checking of contents of pl ???
        if (pl == NULL && num_pt_lists > 0) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }   
    }    

    // Make the currentStroke point to line stroke group
    currentStroke = lineStrokeGroup;
 
    //bypass full primdata setting if possible
    if(primData.getPointType() == pl->pt_type){
	//facet and tlist flags are ignored
	primData.setBbox(bounding_box);
	primData.setNumPl(num_pt_lists);
	primData.setPtLists(pl);
	primData.initL0();
    } else
	primData.setApiData(num_pt_lists, NULL, NULL, bounding_box, pl,
				(Xgl_facet_list*)NULL);
 
    if (device->getDoRetained()) {
	shortcutProhibited = 1;
	if(!pickEnable) {
	    initItfMgrUdTableFlag();
	    itfMgr->li1MultiPolyline(&primData, FALSE, TRUE);
	} else {
	    itfMgr->initGlobalUdTableFlag();
	    itfMgr->li1MultiPolyline(&primData);
	}
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiPolyline(&primData);
    }
 
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::multiRectangle(Xgl_rect_list* rect_list)
{
    XglRectData2d* data;
 
    if (device == (XglDevice *) 0) {
        return;
    }
 
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: more checking of contents of rect_list ???
        if (rect_list == NULL) {
            // TODO: change di-number a new one is needed here
            XGLI_DI_ERROR(sysState, "di-143", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }    

    // Conversion from the API parameter list "rect_list"
    // to an internal parameter list "XglRectData2d* data"
    data = new XglRectData2d(rect_list);
    if (data == NULL) {
        // TODO: error processing "out of memory"
        return;
    }
 
    if (device->getDoRetained() && !pickEnable) { 
        initItfMgrUdTableFlag();
        itfMgr->li1MultiRectangle(data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiRectangle(data);
    }
 
    XGLI_DELETE(data);

    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

//
//  Define a null facet list to use if the facet pointer is NULL
//
static  Xgl_facet_list null_facet = { XGL_FACET_NONE };

void XglContext2d::multiSimplePolygon(Xgl_facet_flags flags,
                                      Xgl_facet_list* fl,
                                      Xgl_bbox*       bounding_box,
                                      Xgl_usgn32      num_pt_lists,
                                      Xgl_pt_list*    pl)
{
   shortcutProhibited = 0;	//if we dont find out otherwise, shortcut OK
				//next time
    if (device == (XglDevice *) 0) {
        shortcutProhibited = 1;
	return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
 	shortcutProhibited = 1;

       // TODO: multiSimplePolygon remaining generic error checking
        if (pl == NULL && num_pt_lists > 0) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }

    if(!fl) fl = &null_facet;

    //bypass full primdata setting if possible
    if(primData.getPointType() == pl->pt_type &&
    primData.getFacetType() == fl->facet_type){
	//facet and tlist flags are ignored
	primData.setBbox(bounding_box);
	primData.setFlags(flags);
	primData.setNumPl(num_pt_lists);
	primData.setPtLists(pl);
	primData.setFacetList(fl);
	primData.initL0();
    } else
	primData.setApiData(num_pt_lists, flags, NULL, bounding_box, pl, fl);
     
    if (device->getDoRetained()){
	shortcutProhibited = 1;
	if(!pickEnable) {
	    initItfMgrUdTableFlag();
	    itfMgr->li1MultiSimplePolygon(&primData, FALSE, TRUE);
	} else {
	    itfMgr->initGlobalUdTableFlag();
	    itfMgr->li1MultiSimplePolygon(&primData);
	}
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiSimplePolygon(&primData);
    }
     
    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::nurbsCurve( Xgl_nurbs_curve* curve, Xgl_bounds_f1d* range,
        Xgl_curve_color_spline*)
{
    XglNurbsCurveData cd(curve, range, NULL);

    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (curve == NULL)
            XGLI_DI_ERROR (sysState, "di-131", getObjType (), NULL, NULL);
        if (curve->order < 1)
            XGLI_DI_ERROR (sysState, "di-130", getObjType (), NULL, NULL);
        if (curve->order > 25)
            XGLI_DI_ERROR (sysState, "di-130", getObjType (), NULL, NULL);
        if (curve->knot_vector == NULL)
            XGLI_DI_ERROR (sysState, "di-132", getObjType (), NULL, NULL);
        if (curve->ctrl_pts.num_pts < curve->order)
            XGLI_DI_ERROR (sysState, "di-134", getObjType (), NULL, NULL);
        if ((curve->num_knots - curve->order) != curve->ctrl_pts.num_pts)
            XGLI_DI_ERROR (sysState, "di-134", getObjType (), NULL, NULL);
        float               *knots = curve->knot_vector;
        for (int i = 0; i < curve->num_knots - 1; i++)
            if (*knots > *(knots + 1))
                XGLI_DI_ERROR (sysState, "di-222", getObjType (), NULL, NULL);
        if (curve->ctrl_pts.pt_type != XGL_PT_F2D &&
            curve->ctrl_pts.pt_type != XGL_PT_F2H &&
	    curve->ctrl_pts.pt_type != XGL_PT_I2D &&
	    curve->ctrl_pts.pt_type != XGL_PT_I2H)
            XGLI_DI_ERROR (sysState, "di-135", getObjType (), NULL, NULL);
        if (curve->ctrl_pts.pt_type == XGL_PT_F2H)
            for (i = 0; i < curve->ctrl_pts.num_pts; i++)
                if ((curve->ctrl_pts.pts.f2h[i].w) <= 0.0)
                    XGLI_DI_ERROR (sysState, "di-223", getObjType (), NULL, 
				   NULL);
        if (range)
            if (range->bmin > range->bmax ||
                range->bmin < curve->knot_vector[curve->order - 1] ||
                range->bmax >
                curve->knot_vector[curve->num_knots - curve->order])
                XGLI_DI_ERROR (sysState, "di-224", getObjType (), NULL, NULL);
    }    

    // Make the currentStroke point to line stroke group
    currentStroke = lineStrokeGroup;

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1NurbsCurve(&cd, NULL, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1NurbsCurve(&cd, NULL);
    }

    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);

}

void XglContext2d::polygon(Xgl_facet_type ftype, Xgl_facet* facet, 
			Xgl_bbox* box, Xgl_usgn32 num_pt_lists, Xgl_pt_list* pl)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO : any more checking of data ?
        if (pl == NULL && num_pt_lists > 0) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (ftype != XGL_FACET_NONE &&
            ftype != XGL_FACET_COLOR &&
            ftype != XGL_FACET_NORMAL &&
            ftype != XGL_FACET_COLOR_NORMAL) {
            XGLI_DI_ERROR(sysState, "di-176", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if ((ftype != XGL_FACET_NONE) && (!facet)) {
            XGLI_DI_ERROR(sysState, "di-176", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }    

    Xgl_facet_list fl;

    fl.facet_type = ftype;
    fl.num_facets = 1;
    switch (ftype) {
    case XGL_FACET_NONE:
	break;
    case XGL_FACET_COLOR:
	fl.facets.color_facets = &(facet->color_facet);
	break;
    case XGL_FACET_NORMAL:
	fl.facets.normal_facets = &(facet->normal_facet);
	break;
    case XGL_FACET_COLOR_NORMAL:
	fl.facets.color_normal_facets = &(facet->color_normal_facet);
	break;
    case XGL_FACET_DATA:
	break;
    case XGL_FACET_COLOR_DATA:
	break;
    case XGL_FACET_NORMAL_DATA:
	break;
    case XGL_FACET_COLOR_NORMAL_DATA:
	break;
    }
    primData.setApiData(num_pt_lists, NULL, NULL, box, pl, &fl);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1Polygon(&primData, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1Polygon(&primData);
    }

    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}

void XglContext2d::strokeText(void* str, Xgl_pt_f2d* pos, Xgl_pt_f3d* dir)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: any more data checking ?
        if (str == NULL) {
            XGLI_DI_ERROR(sysState, "di-138", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (pos == NULL) {
            XGLI_DI_ERROR(sysState, "di-139", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }    

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1StrokeText(str, pos, dir, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1StrokeText(str, pos, dir);
    }

    // Set the viewGroupChanged to false
    updateTable->setViewGroupChanged(FALSE);
}


extern void     xgli_ctx_2d_stroke_text_extent(XglContext *,
					       void*           ,
					       Xgl_bounds_f2d* ,
					       Xgl_pt_f2d*     ); 


void XglContext2d::strokeTextExtent(void*           str,
                                    Xgl_bounds_f2d* rect,
                                    Xgl_pt_f2d*     cat_pt)
{
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: anymore data checking ?
        if (str == NULL) {
            XGLI_DI_ERROR(sysState, "di-138", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (rect == NULL) {
            XGLI_DI_ERROR(sysState, "di-143", XGL_2D_CTX, NULL, NULL);
            return;
        }
        if (cat_pt == NULL) {
            XGLI_DI_ERROR(sysState, "di-144", XGL_2D_CTX, NULL, NULL);
            return;
        }
    }    

    xgli_ctx_2d_stroke_text_extent(this, str, rect, cat_pt);

    // TODO: backing store passing
}

