/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Context3d.cc 1.123	92/10/23 SMI"

//
// This file holds the XglContext3d member functions.
// It includes all the get() and set() functions
// corresponding to 3D context attributes (eg:
// getDepthCueColor()) and dimension dependent context 
// attributes (eg: setDcViewport()). It includes the 
// primitive operators available on 3D contexts (eg:
// multiPolyline()).
// It also holds the constructor and destructor of
// the XglContext3d class as well as some internal
// operators such as receive() or getItfMgr() for
// instance.
//


#include "xgli/Context3d.h"
#include "xgli/Cmap.h"
#include "xgli/GlobalState.h"
#include "xgli/SysState.h"
#include "xgli/Light.h"
#include "xgli/Transform.h"
#include "xgli/RasterMem.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/SwpCtx3d.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/ViewCache3d.h"
#include "xgli/ViewGrp3dConfig.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/NurbsData.h"
#include "xgli/ConicData3d.h"
#include "xgli/RectData3d.h"
#include "xgli/CheckBbox.h"
#include "xgli/DmapTexture.h"
#include "xgli/utils.h"
#include <math.h>
#include "xgli/Gcache.h"
#include "xgli/GcachePrim.h"

// TODO: error processing : internal errors (di-2) should be revisited

//
// XglContext3d class Constructor
// 

//
// The main goal of the XglContext3d class constructor is to 
// initialize all attributes to the XGL API default values
// as well as any relevant cached data.
//
// It requires the founding system state.
//

XglContext3d::XglContext3d(XglSysState* sys_state) : XglContext(sys_state)
{
    //
    // Initialize objType
    //
    objType = XGL_3D_CTX;

    //
    // Initialize Context attributes which are dimension dependent
    //
    dcViewport.xmin = -1.0;
    dcViewport.xmax =  1.0;
    dcViewport.ymin = -1.0;
    dcViewport.ymax =  1.0;
    dcViewport.zmin =  0.0;
    dcViewport.zmax =  1.0;
    pickAperture = dcViewport;
    // for some reason (???) pickAperture.zmin default is different
    pickAperture.zmin = -1;
    vdcWindow = dcViewport; // Default vdcMap is XGL_VDC_MAP_DEVICE
    viewClipBounds = vdcWindow;

    //
    // Initialize Context3d specific attributes
    //
    blendDrawMode = XGL_BLEND_DRAW_ALL;
    blendFreezeZBuffer = TRUE;
    XGLI_BACK_COLOR(depthCueColor);
    depthCueInterp = TRUE;
    depthCueMode = XGL_DEPTH_CUE_OFF;
    depthCueRefPlanes[0] = 0.0;
    depthCueRefPlanes[1] = 1.0;
    depthCueScaleFactors[0] = 1.0;
    depthCueScaleFactors[1] = 0.0;
    hlhsrData.z_buffer.z_value = XGLI_INFINITY();
    hlhsrMode = XGL_HLHSR_NONE;
    accumOpDest = XGL_BUFFER_SEL_NONE;
    jitterOffset.x = 0.0;
    jitterOffset.y = 0.0;
    lights = NULL;
    lightNum = 0;
    lightSwitches = NULL;
    lineColorInterp = FALSE;
    modelClipPlanes = NULL;
    modelClipPlaneNum = 0;
    XGLI_FRONT_COLOR(surfBackFaceAttr.color);
    surfBackFaceAttr.color_selector = XGL_SURF_COLOR_VERTEX_ILLUM_DEP;
    // TODO: surfBackFaceAttr.fill_style is different for CGM ???
    surfBackFaceAttr.fill_style = XGL_SURF_FILL_SOLID;
    surfBackFaceAttr.fpat = NULL;
    surfBackFaceAttr.fpat_position.x = 0.0;
    surfBackFaceAttr.fpat_position.y = 0.0;
    surfDcOffset = FALSE;
    surfFaceCull = XGL_CULL_OFF;
    surfFaceDistinguish = FALSE;
    surfBackFaceAttr3d.ambient = 0.0;
    surfFrontFaceAttr3d.ambient = surfBackFaceAttr3d.ambient;
    surfFrontFaceAttr3d.data_map_num = 0;
    surfFrontFaceAttr3d.data_map_obj = NULL;
    surfFrontFaceAttr3d.data_map_switches = NULL;
    surfBackFaceAttr3d.data_map_num = 0;
    surfBackFaceAttr3d.data_map_obj = NULL;
    surfBackFaceAttr3d.data_map_switches = NULL;
    surfBackFaceAttr3d.diffuse = 1.0;
    surfFrontFaceAttr3d.diffuse = surfBackFaceAttr3d.diffuse;
    surfBackFaceAttr3d.illumination = XGL_ILLUM_NONE;
    surfFrontFaceAttr3d.illumination = surfBackFaceAttr3d.illumination;
    surfBackFaceAttr3d.light_component = XGL_LIGHT_ENABLE_COMP_AMBIENT
                           | XGL_LIGHT_ENABLE_COMP_DIFFUSE;
    surfFrontFaceAttr3d.light_component = surfBackFaceAttr3d.light_component;
    surfBackFaceAttr3d.light_type = XGL_LIGHT_ENABLE_TYPE_AMBIENT
                      | XGL_LIGHT_ENABLE_TYPE_DIRECTIONAL
                      | XGL_LIGHT_ENABLE_TYPE_POSITIONAL
                      | XGL_LIGHT_ENABLE_TYPE_SPOT;
    surfFrontFaceAttr3d.light_type = surfBackFaceAttr3d.light_type;
    surfBackFaceAttr3d.specular = 0.0;
    surfFrontFaceAttr3d.specular = surfBackFaceAttr3d.specular;
    XGLI_FRONT_COLOR(surfBackFaceAttr3d.specular_color);
    surfFrontFaceAttr3d.specular_color = surfBackFaceAttr3d.specular_color;
    surfBackFaceAttr3d.specular_power = 32.0;
    surfFrontFaceAttr3d.specular_power = surfBackFaceAttr3d.specular_power;
    surfFrontFaceAttr3d.transp= 0.0;
    surfBackFaceAttr3d.transp = 0.0;
    surfGeomNormal = XGL_GEOM_NORMAL_FIRST_POINTS;
    surfNormalFlip = FALSE;
    surfSilhouetteEdgeFlag = FALSE;
    surfTranspBlendEq = XGL_BLEND_NONE;
    surfTranspMethod = XGL_TRANSP_NONE;
    viewClipPlusWOnly = TRUE;
    zBufferCompMethod = XGL_Z_COMP_LESS_THAN_OR_EQUAL;
    zBufferWriteMask = 0xffffffff;

    //
    // Initialize Context Derived state
    //
    currentStroke     = NULL;
    updateTable       = new XglUpdateTable3d;
    lineStrokeGroup   = new XglStrokeGroup3d(this, XglStrokeGroup::XGLI_LINE);
    textStrokeGroup   = new XglStrokeGroup3d(this, XglStrokeGroup::XGLI_TEXT);
    edgeStrokeGroup   = new XglStrokeGroup3d(this, XglStrokeGroup::XGLI_EDGE);
    markerStrokeGroup = new XglStrokeGroup3d(this, 
					     XglStrokeGroup::XGLI_MARKER);
    surfFrontStrokeGroup =new XglStrokeGroup3d(this, 
				       XglStrokeGroup::XGLI_HOLLOW_SURF_FRONT);
    surfBackStrokeGroup =new XglStrokeGroup3d(this, 
				       XglStrokeGroup::XGLI_HOLLOW_SURF_BACK);
    viewCache         = new XglViewCache3d(this);
    viewGrp	      = new XglViewGrp3dItf(this);
    
    surfFrontAttr.illum_attrs = &surfFrontFaceAttr3d;
    surfFrontAttr.surf_attrs = &surfFrontFaceAttr;
    surfFrontAttr.front = TRUE;
    surfBackAttr.illum_attrs = &surfBackFaceAttr3d;
    surfBackAttr.surf_attrs = &surfBackFaceAttr;
    surfBackAttr.front = FALSE;

    defaultObjects = NULL;

    swp = sysState->getGlobalState()->createSwpCtx(this);
    if (!swp) {
        XGLI_DI_ERROR(sysState, "di-2", XGL_3D_CTX, 
		      "XglContext3d::XglContext3d()", "swp");
    }
}


//
// XglContext3d class Destructor
//

//
// The main goals of the XglContext3d class destructor are to 
// remove the dying context from the users list of all the
// Device Independent objects it is still using and to trigger
// the destruction of all Device Dependent objects which would
// depend on its existence (ie: swp and update tables).
//

XglContext3d::~XglContext3d()
{
    // Pop until we have freed all memory 
    while (stackPointer) pop();

    if (lights) {
        for (Xgl_usgn32 i=0; i<lightNum; i++) {
            lights[i]->removeUser(this);
        }
        XGLI_DELETE_ARRAY(lights);
    }

    if (surfFrontFaceAttr3d.data_map_obj) {
        Xgl_usgn32 dmap_num = surfFrontFaceAttr3d.data_map_num;
        for(Xgl_usgn32 i= 0; i < dmap_num; i++) {
            surfFrontFaceAttr3d.data_map_obj[i]->removeUser(this);
        }
        XGLI_DELETE_ARRAY(surfFrontFaceAttr3d.data_map_obj);
    }


    if (surfBackFaceAttr3d.data_map_obj) {
        Xgl_usgn32 dmap_num = surfBackFaceAttr3d.data_map_num;
        for(Xgl_usgn32 i= 0; i < dmap_num; i++) {
            surfBackFaceAttr3d.data_map_obj[i]->removeUser(this);
        }
        XGLI_DELETE_ARRAY(surfBackFaceAttr3d.data_map_obj);
    }

    XGLI_DELETE_ARRAY(lightSwitches);


    XGLI_DELETE_ARRAY(surfBackFaceAttr3d.data_map_switches);
    XGLI_DELETE_ARRAY(surfFrontFaceAttr3d.data_map_switches);

    XGLI_DELETE_ARRAY(modelClipPlanes);

    if (surfBackFaceAttr.fpat) {
        surfBackFaceAttr.fpat->removeUser(this);
    }

    while (defaultObjects) {
        XglObjectList*    tmp;

        sysState->objectDestroy(defaultObjects->object);
        tmp = defaultObjects->next;
        delete(defaultObjects);
        defaultObjects = tmp;
    }
 
    XGLI_DELETE(swp);
    XGLI_DELETE(updateTable);
    XGLI_DELETE(lineStrokeGroup);
    XGLI_DELETE(textStrokeGroup);
    XGLI_DELETE(edgeStrokeGroup);
    XGLI_DELETE(markerStrokeGroup);
    XGLI_DELETE(surfFrontStrokeGroup);
    XGLI_DELETE(surfBackStrokeGroup);

    XGLI_DELETE(viewCache);
    XGLI_DELETE(viewGrp);
}


//
// External Functions: Map to API
//


  //
  // Get functions
  //

// Note: most of the Get functions are inline in Context3dInline.h

const Xgl_bounds_d3d& XglContext3d::getDcViewport()
{
    if (vdcMap != XGL_VDC_MAP_OFF) {
        // XGL calculates the DC viewport when mapping is not off. 
        dcViewport = ((XglViewCache3d*) viewCache)->getViewportDc();
    }
    return dcViewport;
}

void XglContext3d::getLights (XglLight* var[]) const
{
    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, "XGL_3D_CTX_LIGHTS",
		      NULL);
	return;
    }
    for (Xgl_usgn32 i=0; i<lightNum; i++) {
        var[i] = lights[i];
    }
}


void XglContext3d::getLightSwitches (Xgl_boolean var[]) const
{
    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, 
		      "XGL_3D_CTX_LIGHT_SWITCHES",
		      NULL);
	return;
    }
    for (Xgl_usgn32 i=0; i<lightNum; i++) {
        var[i] = lightSwitches[i];
    }
}

void XglContext3d::getModelClipPlanes (Xgl_plane var[]) const
{
    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, 
		      "XGL_3D_CTX_MODEL_CLIP_PLANES",
		      NULL);
	return;
    }
    for (Xgl_usgn32 i=0; i<modelClipPlaneNum; i++) {
        var[i] = modelClipPlanes[i];
    }
}

XglTransform* XglContext3d::getNormalTrans() const 
{ 
    return ((XglViewCache3d*) viewCache)->evalWcToMc();
}


void XglContext3d::getSurfBackDataMap(XglDataMap* var[]) const
{
    Xgl_usgn32 dmap_num = surfBackFaceAttr3d.data_map_num;

    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_BACK_DMAP", NULL);
	return;
    }
    for (Xgl_usgn32 i = 0; i < dmap_num; i++) {
        var[i] = surfBackFaceAttr3d.data_map_obj[i];
    }
}


void XglContext3d::getSurfFrontDataMap(XglDataMap* var[]) const
{
    Xgl_usgn32 dmap_num = surfFrontFaceAttr3d.data_map_num;

    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_FRONT_DMAP", NULL);
	return;
    }
    for (Xgl_usgn32 i = 0; i < dmap_num; i++) {
        var[i] = surfFrontFaceAttr3d.data_map_obj[i];
    }
}


void XglContext3d::getSurfFrontDataMapSwitches(Xgl_boolean var[]) const
{
    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_FRONT_DMAP_SWITCHES", NULL);
	return;
    }
    for (Xgl_usgn32 i=0; i < surfFrontFaceAttr3d.data_map_num; i++) {
        var[i] = surfFrontFaceAttr3d.data_map_switches[i];
    }
}

void XglContext3d::getSurfBackDataMapSwitches(Xgl_boolean var[]) const
{
    if (sysState->getErrorDetection() && !var) {
        XGLI_DI_ERROR(sysState, "di-183", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_BACK_DMAP_SWITCHES", NULL);
	return;
    }
    for (Xgl_usgn32 i=0; i < surfBackFaceAttr3d.data_map_num; i++) {
        var[i] = surfBackFaceAttr3d.data_map_switches[i];
    }
}

  //
  // Set functions
  //

//
// The generic format of a set() functions is the following
//
// void XglContext3d::setAttribute(attributeType new_attribute) {
//     if (new_attribute is not allowed) {
//         // Error processing
//         return;
//     }
//
//     if (attribute != new_attribute) {
//         attribute = new_attribute;
//         mark the relevant update table(s)
//     }
// }
//
// But of course, life being what it is, the rules have always
// exceptions.
//

void XglContext3d::setDeferralMode(Xgl_deferral_mode deferral_mode)
{
    if (deferralMode == deferral_mode) 
        return;

    if (sysState->getErrorDetection()) {
        if (deferral_mode != XGL_DEFER_ASTI &&
	    deferral_mode != XGL_DEFER_ASAP) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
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

void XglContext3d::setDevice (XglDevice* new_device)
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
        updateTable->markSurfGeneralGroup(Xgl_usgn32 (-1));
        updateTable->markArcGroup(Xgl_usgn32 (-1));
        updateTable->markGeneralGroup(Xgl_usgn32 (-1));
        ((XglUpdateTable3d*)updateTable)->markDepthCueGroup(Xgl_usgn32 (-1));
        ((XglUpdateTable3d*)updateTable)->markSurfBackGroup(Xgl_usgn32 (-1));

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

      
        itfMgr = (XglItfMgr3d*)device->retriItfMgr(this);
        
        // switch the itfMgr that swp is pointing to
        swp->setItfMgr(itfMgr);

        // TODO: The Ctx should get the Interface manager's cached max dev
        // coords and  should check it against the dev coord of the device
        // if they are different, should call 
        //          updateTable->markDevMaxCoordMask()

        //
        // Tell the viewCache dcViewport has changed
        //
	((XglViewCache3d*) viewCache)->invalidateData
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
        realPlaneMask = planeMask & device->getCmap()->getPlaneMaskMask();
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

void XglContext3d::setPickBufferSize(Xgl_usgn32 var)
{
    if (sysState->getErrorDetection() && (pickEnable != FALSE)) {
        XGLI_DI_ERROR(sysState, "di-169", XGL_3D_CTX,
                      "XGL_CTX_PICK_BUFFER_SIZE", NULL);
        return;
    }

    // Flush any remaining HW picks, even if size has not changed
    // retained window doesn't care about picking
    itfMgr->li1PickBufferFlush();

    if (pickBufferSize != var) {
        pickBufferSize = var;

        XGLI_DELETE_ARRAY(pickBuffer.buffer);
        pickBuffer.buffer = new Xgl_pick_info[pickBufferSize];
        updateTable->markPickBufferSizeMask();
        if (pickBuffer.buffer == NULL) {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, 
			  "XGL_CTX_PICK_BUFFER_SIZE", NULL);
            return;
        }
    }    

    // "Clear" the pick buffer, even if size has not changed
    pickBuffer.num_events = 0;
    pickBuffer.cur_event = 0;
}

void XglContext3d::setVdcMap(Xgl_vdc_map vdc_map) 
{ 

    if (sysState->getErrorDetection()) {
        if (vdc_map != XGL_VDC_MAP_OFF &&
	    vdc_map != XGL_VDC_MAP_ALL &&
	    vdc_map != XGL_VDC_MAP_ASPECT &&
	    vdc_map != XGL_VDC_MAP_DEVICE) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, "XGL_CTX_VDC_MAP",
			  NULL);
	    return;
	}
    }

    if (vdcMap != vdc_map) {
        vdcMap = vdc_map;
        // Reprocess the dcViewport and realVdcWindow
        ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_VDC_MAP);
    }
}

void XglContext3d::setVdcOrientation(Xgl_vdc_orientation vdc_orientation) 
{ 

    if (sysState->getErrorDetection()) {
        if (vdc_orientation != XGL_Y_DOWN_Z_AWAY &&
	    vdc_orientation != XGL_Y_UP_Z_TOWARD) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_CTX_VDC_ORIENTATION", NULL);
	    return;
	}
    }

    if (vdcOrientation != vdc_orientation) {
        // TODO: look-up 2.0; in 3d, if depthCueMode is
        //       XGL_DEPTH_CUE_SCALED, the vdcOrientation
        //       and the depthCueRefPlanes must be consistent
        // This would mean that setVdcOrientation becomes 2d/3d
        vdcOrientation = vdc_orientation;
        ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
	((XglViewCache3d*) viewCache)->invalidateData 
				(XGLI_VIEW_3D_INVALIDATE_VDC_ORIENTATION);
    }
}

void XglContext3d::setDcViewport (const Xgl_bounds_d3d& dc_viewport)
{
    if (sysState->getErrorDetection()) {
        if ( dc_viewport.xmax <= dc_viewport.xmin ||
	    dc_viewport.ymax <= dc_viewport.ymin ||
	    dc_viewport.zmax <= dc_viewport.zmin) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_CTX_DC_VIEWPORT", NULL);
	    return;
	}
	if (vdcMap != XGL_VDC_MAP_OFF) {
	    XGLI_DI_ERROR(sysState, "di-105", XGL_3D_CTX,
			  "XGL_CTX_DC_VIEWPORT", NULL);
	    return ;
	}
    }

    if (vdcMap == XGL_VDC_MAP_OFF) {
         if (dc_viewport.xmin != dcViewport.xmin ||
             dc_viewport.xmax != dcViewport.xmax ||
             dc_viewport.ymin != dcViewport.ymin ||
             dc_viewport.ymax != dcViewport.ymax ||
             dc_viewport.zmin != dcViewport.zmin ||
             dc_viewport.zmax != dcViewport.zmax) {
             dcViewport = dc_viewport;
             ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
	     ((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_DC_VIEWPORT);
         }
    }
}

void XglContext3d::setPickAperture (const Xgl_bounds_d3d& var)
{
    if (var.xmin != pickAperture.xmin ||
        var.xmax != pickAperture.xmax ||
        var.ymin != pickAperture.ymin ||
        var.ymax != pickAperture.ymax ||
        var.zmin != pickAperture.zmin ||
        var.zmax != pickAperture.zmax) {
        pickAperture = var;
        ((XglUpdateTable3d*)updateTable)->markPickApertureMask();
    }
}

void XglContext3d::setVdcWindow (const Xgl_bounds_d3d& var)
{
    if (var.xmin != vdcWindow.xmin ||
        var.xmax != vdcWindow.xmax ||
        var.ymin != vdcWindow.ymin ||
        var.ymax != vdcWindow.ymax ||
        var.zmin != vdcWindow.zmin ||
        var.zmax != vdcWindow.zmax ) {
        vdcWindow = var;
        ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_VDC_WINDOW);
    }
}

void XglContext3d::setViewClipBounds (const Xgl_bounds_d3d& var)
{
    if (var.xmin != viewClipBounds.xmin ||
        var.xmax != viewClipBounds.xmax ||
        var.ymin != viewClipBounds.ymin ||
        var.ymax != viewClipBounds.ymax ||
        var.zmin != viewClipBounds.zmin ||
        var.zmax != viewClipBounds.zmax ) {
        viewClipBounds = var;
        ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
        ((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_VCLIP_BOUNDS);
    }
}


void XglContext3d::setSurfAaBlendEq(Xgl_blend_eq var) 
{
    if (surfAaBlendEq == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX,
			  "XGL_CTX_SURF_AA_BLEND_EQ", NULL);
	    return;
	}
    }
    surfAaBlendEq = var;
    updateTable->markSurfAaBlendEqMask();
    surfFrontStrokeGroup->setAaBlendEqMask(var);
    surfBackStrokeGroup->setAaBlendEqMask(var);
}
    
void XglContext3d::setSurfAaFilterWidth(Xgl_usgn32 var) 
{
    if (surfAaFilterWidth == var) 
        return;
    
    surfAaFilterWidth = var;
    updateTable->markSurfAaFilterWidthMask();
    surfFrontStrokeGroup->setAaFilterWidthMask(var);
    surfBackStrokeGroup->setAaFilterWidthMask(var);
}



void XglContext3d::setBlendDrawMode(Xgl_blend_draw_mode var)
{

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_DRAW_ALL &&
	    var != XGL_BLEND_DRAW_NOT_BLENDED &&
	    var != XGL_BLEND_DRAW_BLENDED) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_BLEND_DRAW_MODE", NULL);
	    return;
	}
    }
    if (blendDrawMode != var) {
        blendDrawMode = var;
        ((XglUpdateTable3d*)updateTable)->markBlendDrawModeMask();
    }
}

void XglContext3d::setBlendFreezeZBuffer (Xgl_boolean var)
{
    if (blendFreezeZBuffer != var) {
        blendFreezeZBuffer = var;
        ((XglUpdateTable3d*)updateTable)->markBlendFreezeZBufferMask();
    }
}


void XglContext3d::setDepthCueColor (const Xgl_color& var)
{
    if (XGLI_COLOR_NOT_EQUAL(depthCueColor, var, colorType)){
        depthCueColor = var;
        ((XglUpdateTable3d*)updateTable)->markDepthCueColorMask();
    }
}

void XglContext3d::setDepthCueInterp (Xgl_boolean depth_cue_interp)
{
    if (depthCueInterp != depth_cue_interp) {
        depthCueInterp = depth_cue_interp;
        ((XglUpdateTable3d*)updateTable)->markDepthCueInterpMask();
    }
}

void XglContext3d::setDepthCueMode (Xgl_depth_cue_mode depth_cue_mode)
{

    if (sysState->getErrorDetection()) {
        if (depth_cue_mode != XGL_DEPTH_CUE_OFF &&
	    depth_cue_mode != XGL_DEPTH_CUE_LINEAR &&
	    depth_cue_mode != XGL_DEPTH_CUE_SCALED) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_DEPTH_CUE_MODE", NULL);
	    return;
	}
    }

    if (depthCueMode != depth_cue_mode) {
        depthCueMode = depth_cue_mode;
        if (depthCueMode == XGL_DEPTH_CUE_SCALED) {
            // TODO: look-up 2.0; the vdcOrientation and the
            //       depthCueRefPlanes must be consistent
        }
        ((XglUpdateTable3d*)updateTable)->markDepthCueModeMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_DEPTH_CUE_MODE);
    }
}

void XglContext3d::setDepthCueRefPlanes (const double var[])
{
    if (depthCueRefPlanes[0] != var[0] ||
        depthCueRefPlanes[1] != var[1] ) {
        if (depthCueMode == XGL_DEPTH_CUE_SCALED) {
            // TODO: look-up 2.0; the vdcOrientation and the
            //       depthCueRefPlanes must be consistent
        }
        depthCueRefPlanes[0] = var[0];
        depthCueRefPlanes[1] = var[1];
        ((XglUpdateTable3d*)updateTable)->markDepthCueRefPlanesMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_DCUE_PLANES);
    }
}

void XglContext3d::setDepthCueScaleFactors (const float var[])
{
    if (depthCueScaleFactors[0] != var[0] ||
        depthCueScaleFactors[1] != var[1] ) {
        depthCueScaleFactors[0] = var[0];
        depthCueScaleFactors[1] = var[1];
        ((XglUpdateTable3d*)updateTable)->markDepthCueScaleFactorsMask();
    }
}

void XglContext3d::setHlhsrData (const Xgl_hlhsr_data& var)
{
    if (hlhsrData.z_buffer.z_value != var.z_buffer.z_value) {
        hlhsrData = var;
        ((XglUpdateTable3d*)updateTable)->markHlhsrDataMask();
    }
}

void XglContext3d::setHlhsrMode (Xgl_hlhsr_mode hlhsr_mode)
{

    if (sysState->getErrorDetection()) {
        if (hlhsr_mode != XGL_HLHSR_NONE &&
	    hlhsr_mode != XGL_HLHSR_Z_BUFFER) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_HLHSR_MODE", NULL);
	    return;
	}
    }

    if( hlhsrMode != hlhsr_mode) {
        hlhsrMode = hlhsr_mode;
        ((XglUpdateTable3d*)updateTable)->markHlhsrModeMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_HLHSR_MODE);

        if (hlhsrMode == XGL_HLHSR_Z_BUFFER) {
            realRenderBuffer |= XGL_RENDER_Z_BUFFER;
        }
        else {
            realRenderBuffer &= ~XGL_RENDER_Z_BUFFER;
        }
    }
}

void XglContext3d::setAccumOpDest(Xgl_buffer_sel var)
{

    if (sysState->getErrorDetection()) {
        if (var != XGL_BUFFER_SEL_NONE &&
	    var != XGL_BUFFER_SEL_ACCUM &&
	    var != XGL_BUFFER_SEL_DISPLAY) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_ACCUM_OP_DEST", NULL);
	    return;
	}
    }
    if (accumOpDest != var) {
        accumOpDest = var;
        ((XglUpdateTable3d*)updateTable)->markAccumOpDestMask();
    }
}

void XglContext3d::setJitterOffset(const Xgl_pt_d2d& var)
{
    if (var.x != jitterOffset.x ||
        var.y != jitterOffset.y) {
        jitterOffset = var;
        ((XglUpdateTable3d*)updateTable)->markJitterOffsetMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_JITTER_OFFSET);
    }
}


void XglContext3d::setLights(XglLight* const new_lights[])
{
    Xgl_boolean lights_have_changed = FALSE;

    if (new_lights == NULL) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, "XGL_3D_CTX_LIGHTS",
		      NULL);
	return;
    }

    for (Xgl_usgn32 i=0; i<lightNum; i++) {
        lights_have_changed = exchange(new_lights[i], (XglObject**)&lights[i])
                              || lights_have_changed;
    }
    if (lights_have_changed) {
         ((XglUpdateTable3d*)updateTable)->markLightsMask();
	 ((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_LIGHTS);
        // TODO: we might want to do this on a per light basis ...
    }
}

void XglContext3d::setLightNum(Xgl_usgn32 new_num)
{
    XglLight**    new_lights = NULL;
    Xgl_boolean*  new_switches = NULL;

    if (new_num != lightNum) {
        if (new_num != 0) {
            // Allocate the new pointers and switches arrays
            new_lights = new XglLight*[new_num];
            new_switches = new Xgl_boolean[new_num];
            if (new_lights == NULL || new_switches == NULL) {
	        // TODO: setLightNum: change the di-number, operands ?
	        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, 
			      "XGL_3D_CTX_LIGHT_NUM", NULL);
                XGLI_DELETE_ARRAY(new_lights);
                XGLI_DELETE_ARRAY(new_switches);
                return;
            }

            // Copy the relevant light pointers and switches
            Xgl_usgn32 light_num = XGLI_MIN(new_num,lightNum);

            for (Xgl_usgn32 i=0; i<light_num; i++) {
                new_lights[i]   = lights[i];
                new_switches[i] = lightSwitches[i];
            }

            if (new_num > lightNum) {
                XglObjectList* default_object;
                  
                // Create new lights and set the switches on
                for (Xgl_usgn32 i=lightNum; i<new_num; i++) {
                    new_lights[i] = sysState->createLight();
                    new_lights[i]->addUser(this, TRUE);
                    new_switches[i] = TRUE;
                    default_object = new XglObjectList;
                    default_object->object = new_lights[i];
                    default_object->next = defaultObjects;
                    defaultObjects = default_object;
                }   
            }
        }

        if (lightNum != 0) {
            if (new_num < lightNum) {
                // Deregister from unused lights
                for (Xgl_usgn32 i=new_num; i<lightNum; i++) {
                    lights[i]->removeUser(this);
                }
            }

            // Get rid of the old arrays of pointers and switches
            XGLI_DELETE_ARRAY(lights);
            XGLI_DELETE_ARRAY(lightSwitches);
        }    

        lights        = new_lights;
        lightSwitches = new_switches;
        lightNum      = new_num;
        ((XglUpdateTable3d*)updateTable)->markLightNumMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_LIGHTS);
    }
}

void XglContext3d::setLightSwitches(const Xgl_boolean switches[])
{
    Xgl_boolean switches_have_changed = FALSE;

    if (!switches) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
		      "XGL_3D_CTX_LIGHT_SWITCHES", NULL);
        return;
    }

    for (Xgl_usgn32 i=0; i<lightNum; i++) {
        if (lightSwitches[i] != switches[i]) {
            lightSwitches[i] = switches[i];
            switches_have_changed = TRUE;
        }
    }
    if (switches_have_changed) {
        ((XglUpdateTable3d*)updateTable)->markLightSwitchesMask();
        // TODO: we might want to do this on a per light basis ...
    }
}

void XglContext3d::setLineColorInterp(Xgl_boolean var)
{
    if (lineColorInterp != var) {
        lineColorInterp = var;
        ((XglStrokeGroup3d* )lineStrokeGroup)->setColorInterpMask(var);
    }
}

void XglContext3d::setModelClipPlanes (const Xgl_plane var[])
{
    // Note: we take the last number of model clip planes set
    //       to be the correct one.
    XGLI_DELETE_ARRAY(modelClipPlanes);
    if (modelClipPlaneNum != 0) {
        modelClipPlanes = new Xgl_plane[modelClipPlaneNum];
        if (modelClipPlanes != NULL) {
	    for (Xgl_usgn32 i=0; i<modelClipPlaneNum; i++) {
	        modelClipPlanes[i] = var[i];
	    }
        }
        else {
            // TODO: setModelClipPlanes: change the di-number, operands ?
            XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX,
			  "XGL_3D_CTX_MODEL_CLIP_PLANES", NULL);
            return;
        }
    }

    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
    ((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_MCLIP_PLANES);
}

void XglContext3d::setModelClipPlaneNum (Xgl_usgn32 var)
{
    if (modelClipPlaneNum != var) {
        modelClipPlaneNum = var;
        ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
        // View Group invalidates only when the model clip planes
        // are changed.
    }
}

void XglContext3d::setSurfBackColor (const Xgl_color& var)
{
    if (XGLI_COLOR_NOT_EQUAL(surfBackFaceAttr.color, var, colorType)) {    
        surfBackFaceAttr.color = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackColorMask();
        ((XglStrokeGroup3d*)surfBackStrokeGroup)->setColorMask(surfBackFaceAttr.color);
    }
}

void XglContext3d::setSurfBackColorSelector (Xgl_surf_color_sel surf_color_sel)
{

    if (sysState->getErrorDetection()) {
        if (surf_color_sel != XGL_SURF_COLOR_CONTEXT &&
	    surf_color_sel != XGL_SURF_COLOR_FACET &&
	    surf_color_sel != XGL_SURF_COLOR_VERTEX_ILLUM_DEP &&
	    surf_color_sel != XGL_SURF_COLOR_VERTEX_ILLUM_INDEP) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR", NULL);
	    return;
	}
    }

    if (surfBackFaceAttr.color_selector != surf_color_sel) {
        surfBackFaceAttr.color_selector = surf_color_sel;
        ((XglUpdateTable3d*)updateTable)->markSurfBackColorSelectorMask();
    }
}

void XglContext3d::setSurfBackFillStyle (Xgl_surf_fill_style surf_fill_style)
{

    if (sysState->getErrorDetection()) {
        if (surf_fill_style != XGL_SURF_FILL_SOLID &&
	    surf_fill_style != XGL_SURF_FILL_STIPPLE &&
	    surf_fill_style != XGL_SURF_FILL_OPAQUE_STIPPLE &&
	    surf_fill_style != XGL_SURF_FILL_PATTERN &&
	    surf_fill_style != XGL_SURF_FILL_HOLLOW &&
	    surf_fill_style != XGL_SURF_FILL_EMPTY) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_BACK_FILL_STYLE", NULL);
	    return;
	}
    }

    // TODO: should we allow fill styles which mandate a pattern
    // if surfBackFaceAttr.fpat == NULL ?
    // paranoid error checking !!
    if (surfBackFaceAttr.fill_style != surf_fill_style) {
        surfBackFaceAttr.fill_style = surf_fill_style;
        ((XglUpdateTable3d*)updateTable)->markSurfBackFillStyleMask();
    }
}

void XglContext3d::setSurfBackFpat (XglRasterMem* surf_back_fpat)
{
    // TODO: setSurfBackFpat:
    //           depth == 1 ?
    //           should we allow surf_back_fpat == NULL if
    //           surfBackFillStyle doesn't a pattern ?
    // paranoid error checking !!

    if (exchange(surf_back_fpat, (XglObject**)&surfBackFaceAttr.fpat)) {
        ((XglUpdateTable3d*)updateTable)->markSurfBackFpatMask();
    }
}

void XglContext3d::setSurfBackFpatPosition (const Xgl_pt_i2d& var)
{
    if (var.x != surfBackFaceAttr.fpat_position.x ||
        var.y != surfBackFaceAttr.fpat_position.y) {
        surfBackFaceAttr.fpat_position = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackFpatPositionMask();
    }
}

void XglContext3d::setSurfDcOffset (Xgl_boolean var)
{
    if (surfDcOffset != var) {
        surfDcOffset = var;
        ((XglUpdateTable3d*)updateTable)->markSurfDcOffsetMask();
        ((XglStrokeGroup3d*)surfFrontStrokeGroup)->setDcOffsetMask(var);
        ((XglStrokeGroup3d*)surfBackStrokeGroup)->setDcOffsetMask(var);
    }
}

void XglContext3d::setSurfFaceCull (Xgl_surf_cull_mode surf_face_cull)
{

    if (sysState->getErrorDetection()) {
        if (surf_face_cull != XGL_CULL_OFF &&
	    surf_face_cull != XGL_CULL_FRONT &&
	    surf_face_cull != XGL_CULL_BACK) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_FACE_CULL", NULL);
	    return;
	}
    }

    if (surfFaceCull != surf_face_cull) {
        surfFaceCull = surf_face_cull;
        ((XglUpdateTable3d*)updateTable)->markSurfFaceCullMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_FACE_CULL);
    }
}

void XglContext3d::setSurfFaceDistinguish (Xgl_boolean var)
{
    if (surfFaceDistinguish != var) {
        surfFaceDistinguish = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFaceDistinguishMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_FACE_DISTINGUISH);
    }
}

void XglContext3d::setSurfBackAmbient (float var)
{
    if (surfBackFaceAttr3d.ambient != var) {
        surfBackFaceAttr3d.ambient = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackAmbientMask();
    }
}

void XglContext3d::setSurfFrontAmbient (float var)
{
    if (surfFrontFaceAttr3d.ambient != var) {
        surfFrontFaceAttr3d.ambient = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontAmbientMask();
    }
}

void XglContext3d::setSurfBackDataMap(XglDataMap* const new_dmaps[])
{

    Xgl_boolean dmaps_changed = FALSE;
    Xgl_usgn32 dmap_num = surfBackFaceAttr3d.data_map_num;

    if (new_dmaps == NULL) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX,
                      "XGL_3D_CTX_SURF_BACK_DMAP",NULL);
	return;
    }
  
    for (Xgl_usgn32 i=0; i < dmap_num; i++) {
        dmaps_changed = exchange(new_dmaps[i],
            (XglObject**)&surfBackFaceAttr3d.data_map_obj[i]) || dmaps_changed;
    }
    if (dmaps_changed) {
        ((XglUpdateTable3d*)updateTable)->markSurfBackDataMapMask();
        // TODO: we might want to do this on a per dmap basis ...
    }
}


void XglContext3d::setSurfFrontDataMap(XglDataMap* const new_dmaps[])
{
    Xgl_boolean dmaps_changed = FALSE;
    Xgl_usgn32 dmap_num = surfFrontFaceAttr3d.data_map_num;

    if (new_dmaps == NULL) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
                      "XGL_3D_CTX_SURF_FRONT_DMAP", NULL);
	return;
    }
  
    for (Xgl_usgn32 i=0; i < dmap_num; i++) {
        dmaps_changed = exchange(new_dmaps[i], 
           (XglObject**)&surfFrontFaceAttr3d.data_map_obj[i]) || dmaps_changed;
    }
    if (dmaps_changed) {
        ((XglUpdateTable3d*)updateTable)->markSurfFrontDataMapMask();
        // TODO: we might want to do this on a per dmap basis ...
    }
}



void XglContext3d::setSurfBackDataMapNum(Xgl_usgn32 new_num)
{
    Xgl_usgn32   old_dmap_num = surfBackFaceAttr3d.data_map_num;
    XglDmapTexture** new_dmaps = NULL;
    Xgl_boolean*  new_switches = NULL;

    if (old_dmap_num != new_num) {
        if (new_num != 0) {
            // Allocate the new pointers
            new_dmaps = new XglDmapTexture*[new_num];
            new_switches = new Xgl_boolean[new_num];
            if (new_dmaps == NULL || new_switches == NULL) {
	        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, 
			      "XGL_3D_CTX_SURF_BACK_DMAP_NUM", NULL);
                XGLI_DELETE_ARRAY(new_dmaps);
                XGLI_DELETE_ARRAY(new_switches);
                return;
            }
            // copy the relevant data map pointers
            Xgl_usgn32 dmap_num = XGLI_MIN(new_num,old_dmap_num);

            for (Xgl_usgn32 i = 0; i < dmap_num; i++) {
                new_dmaps[i] = 
                         ((XglDmapTexture*)surfBackFaceAttr3d.data_map_obj[i]);
                new_switches[i] = surfBackFaceAttr3d.data_map_switches[i];
            }
            if (new_num > old_dmap_num) {
                XglObjectList* default_object;

                // Create new dmap objects
                for (Xgl_usgn32 i=old_dmap_num; i < new_num; i++) {
                    new_dmaps[i]= sysState->createDmapTexture();
                    new_dmaps[i]->addUser(this, TRUE);
                    new_switches[i] = TRUE;
                    default_object = new XglObjectList;
                    default_object->object = new_dmaps[i];
                    default_object->next = defaultObjects;
                    defaultObjects = default_object;
                }
            }
         }
         if (old_dmap_num != 0) {
             if (new_num < old_dmap_num) {
                 // Deregister the ununsed data maps
                 for (Xgl_usgn32 i=new_num; i < old_dmap_num; i++) {
                     surfBackFaceAttr3d.data_map_obj[i]->removeUser(this);
                 }            
             }

             // Get rid of the old array of data map object pointers & switches
             XGLI_DELETE_ARRAY(surfBackFaceAttr3d.data_map_obj);
             XGLI_DELETE_ARRAY(surfBackFaceAttr3d.data_map_switches);
         }
         surfBackFaceAttr3d.data_map_obj = (XglDataMap**)new_dmaps;
         surfBackFaceAttr3d.data_map_switches = new_switches;
         surfBackFaceAttr3d.data_map_num = new_num;
         ((XglUpdateTable3d*)updateTable)->markSurfBackDataMapNumMask();
    }

}


void XglContext3d::setSurfFrontDataMapNum(Xgl_usgn32 new_num)
{
    Xgl_usgn32 old_dmap_num = surfFrontFaceAttr3d.data_map_num;
    XglDmapTexture** new_dmaps = NULL;
    Xgl_boolean*  new_switches = NULL;

    if (old_dmap_num != new_num) {
        if (new_num != 0) {
            // Allocate the new pointers
            new_dmaps = new XglDmapTexture*[new_num];
            new_switches = new Xgl_boolean[new_num];
            if (new_dmaps == NULL || new_switches == NULL) {
	        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, 
			      "XGL_3D_CTX_SURF_FRONT_DMAP_NUM", NULL);
                XGLI_DELETE_ARRAY(new_dmaps);
                return;
            }
            // copy the relevant data map pointers
            Xgl_usgn32 dmap_num = XGLI_MIN(new_num,old_dmap_num);
            
            for (Xgl_usgn32 i = 0; i < dmap_num; i++) {
                new_dmaps[i] = 
                        ((XglDmapTexture*)surfFrontFaceAttr3d.data_map_obj[i]);
                new_switches[i] = surfFrontFaceAttr3d.data_map_switches[i];
            }
            if (new_num > old_dmap_num) {
                XglObjectList* default_object;

                // Create new dmap objects
                for (Xgl_usgn32 i=old_dmap_num; i < new_num; i++) {
                    new_dmaps[i]= sysState->createDmapTexture();
                    new_dmaps[i]->addUser(this, TRUE);
                    new_switches[i] = TRUE;
                    default_object = new XglObjectList;
                    default_object->object = new_dmaps[i];
                    default_object->next = defaultObjects;
                    defaultObjects = default_object; 
                }
            }
         }
         if (old_dmap_num != 0) {
             if (new_num < old_dmap_num) {
                 // Deregister the ununsed data maps
                 for (Xgl_usgn32 i=new_num; i < old_dmap_num; i++) {
                     surfFrontFaceAttr3d.data_map_obj[i]->removeUser(this);
                 }            
             }
             // Get rid of the old array of data map object pointers
             XGLI_DELETE_ARRAY(surfFrontFaceAttr3d.data_map_obj);
             XGLI_DELETE_ARRAY(surfFrontFaceAttr3d.data_map_switches);
         }
         surfFrontFaceAttr3d.data_map_obj = (XglDataMap**)new_dmaps;
         surfFrontFaceAttr3d.data_map_switches = new_switches;
         surfFrontFaceAttr3d.data_map_num = new_num;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontDataMapNumMask();
    }
}

void XglContext3d::setSurfBackDataMapSwitches(const Xgl_boolean switches[])
{

    Xgl_boolean switches_have_changed = FALSE;
    if (!surfBackFaceAttr3d.data_map_switches) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_BACK_DMAP_SWITCHES", NULL);
        return;
    }

    for (Xgl_usgn32 i=0; i<surfBackFaceAttr3d.data_map_num; i++) {
        if (surfBackFaceAttr3d.data_map_switches[i] != switches[i]) {
            surfBackFaceAttr3d.data_map_switches[i] = switches[i];
            switches_have_changed = TRUE;
        }
    }
    if (switches_have_changed) {
        ((XglUpdateTable3d*)updateTable)->markSurfBackDataMapSwitchesMask();
    }
}

void XglContext3d::setSurfFrontDataMapSwitches(const Xgl_boolean switches[])
{
    Xgl_boolean switches_have_changed = FALSE;
    if (!surfFrontFaceAttr3d.data_map_switches) {
        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_FRONT_DMAP_SWITCHES", NULL);
        return;
    }

    for (Xgl_usgn32 i=0; i<surfFrontFaceAttr3d.data_map_num; i++) {
        if (surfFrontFaceAttr3d.data_map_switches[i] != switches[i]) {
            surfFrontFaceAttr3d.data_map_switches[i] = switches[i];
            switches_have_changed = TRUE;
        }
    }
    if (switches_have_changed) {
        ((XglUpdateTable3d*)updateTable)->markSurfFrontDataMapSwitchesMask();
    }
}


void XglContext3d::setSurfBackDiffuse (float var)
{
    if (surfBackFaceAttr3d.diffuse != var) {
        surfBackFaceAttr3d.diffuse = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackDiffuseMask();
    }
}

void XglContext3d::setSurfFrontDiffuse (float var)
{
    if (surfFrontFaceAttr3d.diffuse != var) {
        surfFrontFaceAttr3d.diffuse = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontDiffuseMask();
    }
}

void XglContext3d::setSurfBackIllumination (Xgl_surf_illumination illumination)
{

    if (sysState->getErrorDetection()) {
        if (illumination != XGL_ILLUM_NONE &&
	    illumination != XGL_ILLUM_NONE_INTERP_COLOR &&
	    illumination != XGL_ILLUM_PER_FACET &&
	    illumination != XGL_ILLUM_PER_VERTEX &&
	    illumination != XGL_ILLUM_PER_PIXEL_DOT &&
	    illumination != XGL_ILLUM_PER_PIXEL_NORMAL) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_BACK_ILLUMINATION", NULL);
	    return;
	}
    }

    if (surfBackFaceAttr3d.illumination != illumination) {
        surfBackFaceAttr3d.illumination = illumination;
        ((XglUpdateTable3d*)updateTable)->markSurfBackIlluminationMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_BACK_ILLUM);
    }
}

void XglContext3d::setSurfFrontIllumination (Xgl_surf_illumination 
					     illumination)
{
    if (sysState->getErrorDetection()) {
        if (illumination != XGL_ILLUM_NONE &&
	    illumination != XGL_ILLUM_NONE_INTERP_COLOR &&
	    illumination != XGL_ILLUM_PER_FACET &&
	    illumination != XGL_ILLUM_PER_VERTEX &&
	    illumination != XGL_ILLUM_PER_PIXEL_DOT &&
	    illumination != XGL_ILLUM_PER_PIXEL_NORMAL) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_FRONT_ILLUMINATION", NULL);
	    return;
	}
    }

    if (surfFrontFaceAttr3d.illumination != illumination) {
        surfFrontFaceAttr3d.illumination = illumination;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontIlluminationMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_FRONT_ILLUM);
    }
}

void XglContext3d::setSurfBackLightComponent (Xgl_light_enable_component comp)
{

    if (sysState->getErrorDetection()) {
        if (comp & ~(XGL_LIGHT_ENABLE_COMP_AMBIENT |
		     XGL_LIGHT_ENABLE_COMP_DIFFUSE |
		     XGL_LIGHT_ENABLE_COMP_SPECULAR)) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT", NULL);
	    return;
	}
    }

    if (surfBackFaceAttr3d.light_component != comp) {
        surfBackFaceAttr3d.light_component = comp;
        ((XglUpdateTable3d*)updateTable)->markSurfBackLightComponentMask();
    }
}

void XglContext3d::setSurfFrontLightComponent (Xgl_light_enable_component comp)
{

    if (sysState->getErrorDetection()) {
        if (comp & ~(XGL_LIGHT_ENABLE_COMP_AMBIENT |
		     XGL_LIGHT_ENABLE_COMP_DIFFUSE |
		     XGL_LIGHT_ENABLE_COMP_SPECULAR)) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT", NULL);
	    return;
	}
    }

    if (surfFrontFaceAttr3d.light_component != comp) {
        surfFrontFaceAttr3d.light_component = comp;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontLightComponentMask();
    }
}

void XglContext3d::setSurfBackLightType (Xgl_light_enable_type light_type)
{

    if (sysState->getErrorDetection()) {
        if (light_type & ~(XGL_LIGHT_ENABLE_TYPE_AMBIENT |
			   XGL_LIGHT_ENABLE_TYPE_DIRECTIONAL |
			   XGL_LIGHT_ENABLE_TYPE_POSITIONAL |
			   XGL_LIGHT_ENABLE_TYPE_SPOT)) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_BACK_LIGHT_TYPE", NULL);
	    return;
	}
    }

    if (surfBackFaceAttr3d.light_type != light_type) {
        surfBackFaceAttr3d.light_type = light_type;
        ((XglUpdateTable3d*)updateTable)->markSurfBackLightTypeMask();
    }
}

void XglContext3d::setSurfFrontLightType (Xgl_light_enable_type light_type)
{

    if (sysState->getErrorDetection()) {
        if (light_type & ~(XGL_LIGHT_ENABLE_TYPE_AMBIENT |
			   XGL_LIGHT_ENABLE_TYPE_DIRECTIONAL |
			   XGL_LIGHT_ENABLE_TYPE_POSITIONAL |
			   XGL_LIGHT_ENABLE_TYPE_SPOT)) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE", NULL);
	    return;
	}
    }

    if (surfFrontFaceAttr3d.light_type != light_type) {
        surfFrontFaceAttr3d.light_type = light_type;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontLightTypeMask();
    }
}

void XglContext3d::setSurfBackSpecular (float var)
{
    if (surfBackFaceAttr3d.specular != var) {
        surfBackFaceAttr3d.specular = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackSpecularMask();
    }
}

void XglContext3d::setSurfFrontSpecular (float var)
{
    if (surfFrontFaceAttr3d.specular != var) {
        surfFrontFaceAttr3d.specular = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontSpecularMask();
    }
}

void XglContext3d::setSurfBackSpecularColor (const Xgl_color& var)
{
    if (XGLI_COLOR_NOT_EQUAL(surfBackFaceAttr3d.specular_color,
                             var, colorType)) {
        surfBackFaceAttr3d.specular_color = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackSpecularColorMask();
    }
}

void XglContext3d::setSurfFrontSpecularColor (const Xgl_color& var)
{
    if (XGLI_COLOR_NOT_EQUAL(surfFrontFaceAttr3d.specular_color,
                     var, colorType)) {
        surfFrontFaceAttr3d.specular_color = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontSpecularColorMask();
    }
}

void XglContext3d::setSurfBackSpecularPower (float var)
{
    if (surfBackFaceAttr3d.specular_power != var) {
        surfBackFaceAttr3d.specular_power = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackSpecularPowerMask();
    }
}

void XglContext3d::setSurfFrontSpecularPower (float var)
{
    if (surfFrontFaceAttr3d.specular_power != var) {
        surfFrontFaceAttr3d.specular_power = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontSpecularPowerMask();
    }
}

void XglContext3d::setSurfBackTransp (float var)
{

    if (sysState->getErrorDetection()) {
        if (var < 0.0 || var > 1.0) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_BACK_TRANSP", NULL);
	    return;
	}
    }

    if (surfBackFaceAttr3d.transp != var) {
        surfBackFaceAttr3d.transp = var;
        ((XglUpdateTable3d*)updateTable)->markSurfBackTranspMask();
    }
}



void XglContext3d::setSurfFrontTransp (float var)
{
    if (sysState->getErrorDetection()) {
        if (var < 0.0 || var > 1.0) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
		      "XGL_3D_CTX_SURF_BACK_TRANSP", NULL);
	    return;
	}
    }
    if (surfFrontFaceAttr3d.transp != var) {
        surfFrontFaceAttr3d.transp = var;
        ((XglUpdateTable3d*)updateTable)->markSurfFrontTranspMask();
    }
}


void XglContext3d::setSurfGeomNormal (Xgl_geom_normal surf_geom_normal)
{

    if (sysState->getErrorDetection()) {
        if (surf_geom_normal != XGL_GEOM_NORMAL_FIRST_POINTS &&
	    surf_geom_normal != XGL_GEOM_NORMAL_LAST_POINTS) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_GEOM_NORMAL", NULL);
	    return;
	}
    }

    if (surfGeomNormal != surf_geom_normal) {
        surfGeomNormal = surf_geom_normal;
        ((XglUpdateTable3d*)updateTable)->markSurfGeomNormalMask();
    }
}

void XglContext3d::setSurfNormalFlip (Xgl_boolean var)
{
    if (surfNormalFlip != var) {
        surfNormalFlip = var;
        ((XglUpdateTable3d*)updateTable)->markSurfNormalFlipMask();
    }
}

void XglContext3d::setSurfSilhouetteEdgeFlag (Xgl_boolean var)
{
    if (surfSilhouetteEdgeFlag != var) {
        surfSilhouetteEdgeFlag = var;
        ((XglUpdateTable3d*)updateTable)->markSurfSilhouetteEdgeFlagMask();
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_SILHOUETTE_EDGE);
    }
}

void XglContext3d::setSurfTranspBlendEq(Xgl_blend_eq var)
{

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_TRANSP_BLEND_EQ", NULL);
	    return ;
	}
    }

    if (surfTranspBlendEq != var) {
        surfTranspBlendEq = var;
        ((XglUpdateTable3d*)updateTable)->markSurfTranspBlendEqMask();
    }
}

void XglContext3d::setSurfTranspMethod(Xgl_transp_method var)
{

    if (sysState->getErrorDetection()) {
        if (var != XGL_TRANSP_NONE &&
	    var != XGL_TRANSP_SCREEN_DOOR &&
	    var != XGL_TRANSP_BLENDED) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_SURF_TRANSP_METHOD", NULL);
	    return;
	}
    }

    if (surfTranspMethod != var) {
        surfTranspMethod = var;
        ((XglUpdateTable3d*)updateTable)->markSurfTranspMethodMask();
    }
}

void XglContext3d::setViewClipPlusWOnly (Xgl_boolean var)
{
    if (viewClipPlusWOnly != var) {
        viewClipPlusWOnly = var;
        ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(TRUE);
	((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_VCLIP_PLUS_W);
    }
}


void XglContext3d::setZBufferCompMethod(Xgl_z_comp_method var)
{

    if (sysState->getErrorDetection()) {
        if (var != XGL_Z_COMP_LESS_THAN &&
	    var != XGL_Z_COMP_LESS_THAN_OR_EQUAL &&
	    var != XGL_Z_COMP_EQUAL &&
	    var != XGL_Z_COMP_GREATER_THAN &&
	    var != XGL_Z_COMP_GREATER_THAN_OR_EQUAL &&
	    var != XGL_Z_COMP_NOT_EQUAL &&
	    var != XGL_Z_COMP_NEVER &&
	    var != XGL_Z_COMP_ALWAYS) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_Z_BUFFER_COMP_METHOD", NULL);
	    return;
	}
    }

    if (zBufferCompMethod != var) {
        zBufferCompMethod = var;
        ((XglUpdateTable3d*)updateTable)->markZBufferCompMethodMask();
    }
}

void XglContext3d::setZBufferWriteMask(Xgl_usgn32 var)
{

    if (sysState->getErrorDetection()) {
        if (var != Xgl_usgn32 (0) &&
	    var != Xgl_usgn32 (-1)) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			  "XGL_3D_CTX_Z_BUFFER_WRITE_MASK", NULL);
	    return;
	}
    }

    if (zBufferWriteMask != var) {
        zBufferWriteMask = var;
        ((XglUpdateTable3d*)updateTable)->markZBufferWriteMask();
    }
}

//
// 3D context Primitive Operators
//

//
// Those functions are the C++ interface corresponding to the
// XGL C API primitive operators. They are called from the
// C to C++ wrappers.
//

void XglContext3d::flush(Xgl_usgn32 flush_action)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // TODO: error processing: reject incorrect flush_action ???

    if (device->getDoRetained() && !pickEnable) {

        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1Flush(flush_action, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1Flush(flush_action);
    }

    // Note: we don't need this:
    //((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::newFrame()
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // No generic error checking relevant for this primitive

    if (device->getDoRetained() && !pickEnable) {

        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1NewFrame(FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1NewFrame();
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::pickClear(void)
{
    // TODO: isn't there something to do even when no device attached?
    if (device == (XglDevice *) 0) {
        return;
    }

    // No generic error checking relevant for this primitive

    // backing store is irrelevant for picking

    // Initialize the update flag as not changed
    itfMgr->initGlobalUdTableFlag();

    // Flush any latent Device pipeline pick
    itfMgr->li1PickBufferFlush();

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);

    pickBuffer.num_events = 0;
    pickBuffer.cur_event = 0;
}

void XglContext3d::pickGetIdentifier(
    Xgl_usgn32*		count,
    Xgl_pick_info	user_list[])
{
    Xgl_usgn32		i, j, k;

    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (count == NULL || user_list == NULL) {
	    // TODO: pickGetIdentifier: create a new di-number for this
	    XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }
 
    // backing store is irrelevant for picking

    // Initialize the update flag as not changed
    itfMgr->initGlobalUdTableFlag();

    // Flush any latent Device pipeline pick
    itfMgr->li1PickBufferFlush(); 

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);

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
    // clear the pick buffer counts
    pickBuffer.num_events = pickBuffer.cur_event = 0;
}

void XglContext3d::checkBbox(Xgl_primitive_type prim_type,
                             Xgl_bbox*          bbox,
                             Xgl_geom_status*   bbox_status)
{
    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (bbox == NULL || bbox_status == NULL) {
	    // TODO: checkBbox: create a new di-number for this
	    XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, NULL, NULL);
	    return;
        }
    }    

    *bbox_status = XgliUt3dCheckBbox(this, prim_type, bbox);
}

Xgl_cache_display
XglContext3d::displayGcache(Xgl_gcache	gcache_obj,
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
	!prim->getSavedCtxIs3d() ) {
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
	Xgl_usgn32	num_model_clip_planes;
	
	if (prim->wasModelClipped() &&
	    ((ret_val == XGL_CACHE_DISPLAY_OK) ||
	     gcache->getBypassModelClip())) {
	    num_model_clip_planes = getModelClipPlaneNum();
	    setModelClipPlaneNum(0);
	}
	else
	    num_model_clip_planes = 0;

	prim->display(this);

	if (num_model_clip_planes > 0) 
	    setModelClipPlaneNum(num_model_clip_planes);
    }
    
    return ret_val;

}

//
// Accumulation Operations
//
void XglContext3d::accumulate(Xgl_bounds_i2d* rect,
                              Xgl_pt_i2d*     pos,
                              float           src_wt,
                              float           dst_wt,
                              Xgl_buffer_sel  copy_buf)
{
    if (device == (XglDevice*)0) {
        return;
    }

    // TODO: Do the error checking that Accum buffer is only
    // supported for 24 Bit RGB devices 

    Xgl_bounds_i2d   new_rect;

    if (!rect) {
        Xgl_pt_d3d max_dev;

        new_rect.xmin = new_rect.ymin = 0;

        max_dev = device->getMaximumCoordinates();
        new_rect.xmax = max_dev.x;
        new_rect.ymax = max_dev.y;
        rect = &new_rect;
    }
                     
    Xgl_pt_i2d  new_pos;
                     
    if (!pos) {      
        new_pos.x = new_pos.y = 0;
        pos = &new_pos;
    }                
    
    if (device->getDoRetained() && !pickEnable) {
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1Accumulate(rect, pos, src_wt, dst_wt, copy_buf, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1Accumulate(rect, pos, src_wt, dst_wt, copy_buf);
    }
}


void XglContext3d::clearAccumulation(Xgl_color* color)
{
    if (device == (XglDevice*)0) {
        return;
    }

    // TODO: Do the error checking that Accum buffer is only
    // supported for 24 Bit RGB devices 

    if (device->getDoRetained() && !pickEnable) {
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1ClearAccumulation(color, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1ClearAccumulation(color);
    }

}

//
// Raster Operations
//

void XglContext3d::copyBuffer(Xgl_bounds_i2d* rect,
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
            XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, NULL, NULL);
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
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1CopyBuffer(rect, pos, ras, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1CopyBuffer(rect, pos, ras);
    }
 
    // Note: we don't need ¨updateTable->setViewGroupChanged(FALSE);"
}

Xgl_boolean XglContext3d::getPixel(Xgl_pt_i2d* position, Xgl_color* color)
{
    Xgl_boolean obscured = TRUE;

    if (device == (XglDevice *) 0) {
        return obscured;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (position == NULL) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
	    return obscured;
	}
	if (color == NULL) {
	    XGLI_DI_ERROR(sysState, "di-180", XGL_3D_CTX, NULL, NULL);
            return obscured;
        }
    }
 
    if (device->getDoRetained() && !pickEnable) {
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1GetPixel(position, color, &obscured, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1GetPixel(position, color, &obscured);
    }

    // Note: we don't need this:
    //((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);

    return obscured;
}

void XglContext3d::image(Xgl_pt_f3d*     pos,
                         Xgl_bounds_i2d* rect,
                         XglRaster*      src_ras)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (pos == NULL || src_ras == NULL) {
	    // TODO: image: create a new di-number for this
	    XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, NULL, NULL);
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
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1Image(pos, rect, src_ras, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1Image(pos, rect, src_ras);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::setMultiPixel(Xgl_usgn32   count,
                                 Xgl_pt_i2d* pos,
                                 Xgl_color*  colors)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (pos == NULL) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
	    return;
	}
        if (colors == NULL) {
	    XGLI_DI_ERROR(sysState, "di-180", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }
 
    if (device->getDoRetained() && !pickEnable) {
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1SetMultiPixel(count, pos, colors, FALSE, TRUE);
    }
    else {
        // Initialize the update flag as not changed
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1SetMultiPixel(count, pos, colors);
    }

    // Note: we don't need this:
    //((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::setPixel(Xgl_pt_i2d* pos, Xgl_color* color)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (pos == NULL) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
	    return;
	}
        if (color == NULL) {
	    XGLI_DI_ERROR(sysState, "di-180", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }

    if (device->getDoRetained() && !pickEnable) {
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1SetPixel(pos, color, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1SetPixel(pos, color);
    }

    // Note: we don't need this:
    //((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::setPixelRow(Xgl_usgn32  stcol,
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
	    XGLI_DI_ERROR(sysState, "di-180", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }

    if (device->getDoRetained() && !pickEnable) {
        // Initialize the update flag as not changed
        initItfMgrUdTableFlag();
        itfMgr->li1SetPixelRow(stcol, row, count, colors, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1SetPixelRow(stcol, row, count, colors); 
    }

    // Note: we don't need this:
    //((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::annotationText(void*       str,
                                  Xgl_pt_f3d* ref_pos, 
                                  Xgl_pt_f3d* ann_pos)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        if (str == NULL) {
	    XGLI_DI_ERROR(sysState, "di-138", XGL_3D_CTX, NULL, NULL);
	    return;
	}
	if (ref_pos == NULL || ann_pos == NULL) {
    	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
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
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::multiArc(Xgl_arc_list* arc_list)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: multiArc: contents of arc_list checking ???
        if (arc_list == NULL) {
    	    XGLI_DI_ERROR(sysState, "di-137", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }
 
    XglConicData3d data(XGLI_CONIC_ARC, (void *) arc_list, &primData);

    if (this->getArcFillStyle() == XGL_ARC_OPEN) {
        // Make the currentStroke point to line stroke group
        currentStroke = (XglStrokeGroup3d*) lineStrokeGroup;
    }

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1MultiArc(&data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiArc(&data);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::multiCircle(Xgl_circle_list* circle_list) 
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: multiCircle: contents of circle_list checking ???
        if (circle_list == NULL) {
    	    XGLI_DI_ERROR(sysState, "di-137", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }
 
    XglConicData3d data(XGLI_CONIC_CIRCLE, (void *) circle_list, &primData);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1MultiCircle(&data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiCircle(&data);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::multiEllipticalArc(Xgl_ell_list* ell_list)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: contents of ell_list checking ???
        if (ell_list == NULL) {
    	    XGLI_DI_ERROR(sysState, "di-137", XGL_3D_CTX, NULL, NULL);	  
            return;
        }
    }
 
    XglConicData3d data(XGLI_CONIC_ELLIPTICAL_ARC, (void *) ell_list,
			&primData);

    if (this->getArcFillStyle() == XGL_ARC_OPEN) {
        // Make the currentStroke point to line stroke group
        currentStroke = (XglStrokeGroup3d*) lineStrokeGroup;
    }

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1MultiEllipticalArc(&data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiEllipticalArc(&data);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::multiMarker(Xgl_pt_list* pl)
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
    	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);	  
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

    if (device->getDoRetained()) {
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
     ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::multiPolyline(Xgl_bbox*    bounding_box,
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
    	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);	  
            return;
        }
    }

    // Make the currentStroke point to line stroke group
    currentStroke = (XglStrokeGroup3d*) lineStrokeGroup;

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
 
    if (device->getDoRetained()){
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
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::multiRectangle(Xgl_rect_list* rect_list)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // Generic error checking relevant for this primitive
    if (sysState->getErrorDetection ()) {
        // TODO: more checking of contents of rect_list ???
        if (rect_list == NULL) {
	    // TODO: change di-number a new one is needed here
    	    XGLI_DI_ERROR(sysState, "di-143", XGL_3D_CTX, NULL, NULL);	
            return;
        }
    }
 
    XglRectData3d data(rect_list, &primData);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1MultiRectangle(&data, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1MultiRectangle(&data);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}


//
//  Define a null facet list to use if the facet pointer is NULL
//
static  Xgl_facet_list null_facet = { XGL_FACET_NONE };


void XglContext3d::multiSimplePolygon(Xgl_facet_flags flags,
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
    	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);	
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
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::nurbsCurve( Xgl_nurbs_curve* curve, Xgl_bounds_f1d* range, 
        Xgl_curve_color_spline* cspline)
{ 
    XglNurbsCurveData cd(curve, range, cspline); 
 
    if (device == (XglDevice *) 0) { 
        return;
    }

    if (sysState->getErrorDetection ()) {
	if (curve == NULL)
	    XGLI_DI_ERROR (sysState, "di-131", XGL_3D_CTX, NULL, NULL);
	if (curve->order < 1)
	    XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, NULL, NULL);
	if (curve->order > 25)
	    XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, NULL, NULL);
	if (curve->knot_vector == NULL)
	    XGLI_DI_ERROR (sysState, "di-132", XGL_3D_CTX, NULL, NULL);
	if (curve->ctrl_pts.num_pts < curve->order)
	    XGLI_DI_ERROR (sysState, "di-134", XGL_3D_CTX, NULL, NULL);
	if ((curve->num_knots - curve->order) != curve->ctrl_pts.num_pts)
	    XGLI_DI_ERROR (sysState, "di-134", XGL_3D_CTX, NULL, NULL);
	float               *knots = curve->knot_vector;
	for (int i = 0; i < curve->num_knots - 1; i++)
	    if (*knots > *(knots + 1))
		XGLI_DI_ERROR (sysState, "di-222", XGL_3D_CTX, NULL, NULL);
	if (curve->ctrl_pts.pt_type != XGL_PT_F3D &&
	    curve->ctrl_pts.pt_type != XGL_PT_F3H)
	    XGLI_DI_ERROR (sysState, "di-135", XGL_3D_CTX, NULL, NULL);
	if (curve->ctrl_pts.pt_type == XGL_PT_F3H)
	    for (i = 0; i < curve->ctrl_pts.num_pts; i++)
		if ((curve->ctrl_pts.pts.f3h[i].w) <= 0.0)
		    XGLI_DI_ERROR (sysState, "di-223", XGL_3D_CTX, NULL, 
				   NULL);
	if (range)
	    if (range->bmin > range->bmax ||
		range->bmin < curve->knot_vector[curve->order - 1] ||
		range->bmax >
		curve->knot_vector[curve->num_knots - curve->order])
		XGLI_DI_ERROR (sysState, "di-224", XGL_3D_CTX, NULL, NULL);
	if (cspline) {
	    if (cspline->order < 1)
		XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, NULL, NULL);
	    if (cspline->order > 25)
		XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, NULL, NULL);
	    if (cspline->knot_vector == NULL)
		XGLI_DI_ERROR (sysState, "di-132", XGL_3D_CTX, NULL, NULL);
	    knots = cspline->knot_vector;
	    for (int i = 0; i < cspline->num_knots - 1; i++)
		if (*knots > *(knots + 1))
		    XGLI_DI_ERROR (sysState, "di-222", XGL_3D_CTX, NULL, 
				   NULL);
	    for (i = 0; i < (cspline->order + cspline->num_knots); i++)
		if ((cspline->colors[i].rgbw.w) <= 0.0)
		    XGLI_DI_ERROR (sysState, "di-223", XGL_3D_CTX, NULL, 
				   NULL);
	}
    }

    // Make the currentStroke point to line stroke group
    currentStroke = (XglStrokeGroup3d*) lineStrokeGroup;

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1NurbsCurve(&cd, NULL, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1NurbsCurve(&cd, NULL);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::nurbsSurf( Xgl_nurbs_surf* surface,
        Xgl_trim_loop_list* trimming, Xgl_nurbs_surf_simple_geom* hints,
        Xgl_surf_color_spline* color_spline,
        Xgl_surf_data_spline_list* dsplines )
{
    if (device == (XglDevice *) 0) {
        return;
    }

    if (sysState->getErrorDetection ()) {
	if (surface == NULL)
	    XGLI_DI_ERROR (sysState, "di-226", XGL_3D_CTX, NULL, NULL);
	if (surface->order_u < 1 || surface->order_v < 1)
	    XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, NULL, NULL);
	if (surface->order_u > 25 || surface->order_v > 25)
	    XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, NULL, NULL);
	if (surface->knot_vector_u == NULL || surface->knot_vector_v == NULL)
	    XGLI_DI_ERROR (sysState, "di-132", XGL_3D_CTX, NULL, NULL);
	if (surface->ctrl_pts.num_pts < surface->order_u * surface->order_v)
	    XGLI_DI_ERROR (sysState, "di-134", XGL_3D_CTX, NULL, NULL);
	if ((surface->num_knots_u - surface->order_u) *
	    (surface->num_knots_v - surface->order_v) !=
	    surface->ctrl_pts.num_pts)
	    XGLI_DI_ERROR (sysState, "di-134", XGL_3D_CTX, NULL, NULL);
	float               *uknots = surface->knot_vector_u;
	float               *vknots = surface->knot_vector_v;
	for (int i = 0; i < surface->num_knots_u - 1; i++)
	    if (*uknots > *(uknots + 1))
		XGLI_DI_ERROR (sysState, "di-222", XGL_3D_CTX, NULL, NULL);
	for (i = 0; i < surface->num_knots_v - 1; i++)
	    if (*vknots > *(vknots + 1))
		XGLI_DI_ERROR (sysState, "di-222", XGL_3D_CTX, NULL, NULL);
	if (surface->ctrl_pts.pt_type != XGL_PT_F3D &&
	    surface->ctrl_pts.pt_type != XGL_PT_F3H)
	    XGLI_DI_ERROR (sysState, "di-135", XGL_3D_CTX, NULL, NULL);
	if (surface->ctrl_pts.pt_type == XGL_PT_F3H)
	    for (i = 0; i < surface->ctrl_pts.num_pts; i++)
		if ((surface->ctrl_pts.pts.f3h[i].w) <= 0.0)
		    XGLI_DI_ERROR (sysState, "di-223", XGL_3D_CTX, NULL, 
				   NULL);
	if (trimming) {
	    for (i = 0; i < trimming->num_loops; i++) {
		Xgl_trim_curve      *tc = trimming->trim_loops[i].curves;
		for (int j = 0; j < trimming->trim_loops[i].num_curves; j++) {
		    if (tc[j].order < 2.0)
			XGLI_DI_ERROR (sysState, "di-130", XGL_3D_CTX, 
				       NULL, NULL);
		    if (tc[j].knot_vector == NULL)
			XGLI_DI_ERROR (sysState, "di-132", XGL_3D_CTX, 
				       NULL, NULL);
		    if (tc[j].ctrl_pts.num_pts < tc[j].order)
		        XGLI_DI_ERROR (sysState, "di-134", XGL_3D_CTX, 
				       NULL, NULL);
		    if ((tc[j].ctrl_pts.num_pts + tc[j].order) !=
			tc[j].num_knots)
			XGLI_DI_ERROR (sysState, "di-134", XGL_3D_CTX, 
				       NULL, NULL);
		    for (int k = 0; k < tc[j].num_knots - 1; k++)
			if (tc[j].knot_vector[k] > tc[j].knot_vector[k + 1])
			    XGLI_DI_ERROR (sysState, "di-222", XGL_3D_CTX, 
					   NULL, NULL);
		    if (tc[j].ctrl_pts.pt_type != XGL_PT_F2D &&
			tc[j].ctrl_pts.pt_type != XGL_PT_F2H)
			XGLI_DI_ERROR (sysState, "di-135", XGL_3D_CTX, 
				       NULL, NULL);
		    if (tc[j].ctrl_pts.pt_type == XGL_PT_F2H)
			for (k = 0; k < tc[j].ctrl_pts.num_pts; k++)
			    if ((tc[j].ctrl_pts.pts.f2h[k].w) <= 0.0)
				XGLI_DI_ERROR (sysState, "di-223", 
					       XGL_3D_CTX, NULL, NULL);
		    if (tc[j].range.bmin > tc[j].range.bmax ||
			tc[j].range.bmin <
			tc[j].knot_vector[tc[j].order - 1] ||
			tc[j].range.bmax >
			tc[j].knot_vector[tc[j].num_knots - tc[j].order])
			XGLI_DI_ERROR (sysState, "di-228", XGL_3D_CTX, 
				       NULL, NULL);
		    if (tc[j].trim_curve_approx !=
			XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS
			&& tc[j].trim_curve_approx !=
			XGL_TRIM_CURVE_VIEW_DEPENDENT)
			XGLI_DI_ERROR (sysState, "di-227", XGL_3D_CTX, 
				       NULL, NULL);
		}
	    }

	}
	if (hints) {
	    if (hints->surf_type != XGL_SURF_NURBS &&
		hints->surf_type != XGL_SURF_PLANAR &&
		hints->surf_type != XGL_SURF_CYLINDRICAL &&
		hints->surf_type != XGL_SURF_CONICAL &&
		hints->surf_type != XGL_SURF_SPHERICAL)
		XGLI_DI_ERROR (sysState, "di-229", XGL_3D_CTX, NULL, NULL);
	    switch (hints->surf_type) {
	    case XGL_SURF_PLANAR:
		if (hints->geom_desc.planar.normal.x == 0.0 &&
		    hints->geom_desc.planar.normal.y == 0.0 &&
		    hints->geom_desc.planar.normal.z == 0.0)
		    XGLI_DI_ERROR (sysState, "di-229", XGL_3D_CTX, NULL, 
				   NULL);
		break;
	    case XGL_SURF_CYLINDRICAL:
		if (hints->geom_desc.cylindrical.radius <= 0.0 ||
		    (hints->geom_desc.cylindrical.axis_dir.x == 0.0 &&
		     hints->geom_desc.cylindrical.axis_dir.y == 0.0 &&
		     hints->geom_desc.cylindrical.axis_dir.z == 0.0))
		    XGLI_DI_ERROR (sysState, "di-229", XGL_3D_CTX, NULL, 
				   NULL);
		break;
	    case XGL_SURF_CONICAL:
		if (hints->geom_desc.conical.cone_angle >= M_PI_2 ||
		    (hints->geom_desc.conical.axis_dir.x == 0.0 &&
		     hints->geom_desc.conical.axis_dir.y == 0.0 &&
		     hints->geom_desc.conical.axis_dir.z == 0.0))
		    XGLI_DI_ERROR (sysState, "di-229", XGL_3D_CTX, NULL, 
				   NULL);
		break;
	    case XGL_SURF_SPHERICAL:
		if (hints->geom_desc.cylindrical.radius <= 0.0)
		    XGLI_DI_ERROR (sysState, "di-229", XGL_3D_CTX, NULL, 
				   NULL);
		break;
	    case XGL_SURF_NURBS:
		break;
	    }
	}
	if (color_spline) {
	    if (color_spline->order_u < 1 || color_spline->order_v < 1)
		XGLI_DI_ERROR (sysState, "di-225", XGL_3D_CTX, NULL, NULL);
	    if (color_spline->order_u > 25 || color_spline->order_v > 25)
		XGLI_DI_ERROR (sysState, "di-225", XGL_3D_CTX, NULL, NULL);
	    if (color_spline->knot_vector_u == NULL ||
		color_spline->knot_vector_v == NULL)
		XGLI_DI_ERROR (sysState, "di-225", XGL_3D_CTX, NULL, NULL);
	    uknots = color_spline->knot_vector_u;
	    vknots = color_spline->knot_vector_v;
	    for (i = 0; i < color_spline->num_knots_u - 1; i++)
		if (*uknots > *(uknots + 1))
		    XGLI_DI_ERROR (sysState, "di-225", XGL_3D_CTX, NULL, 
				   NULL);
	    for (i = 0; i < color_spline->num_knots_v - 1; i++)
		if (*vknots > *(vknots + 1))
		    XGLI_DI_ERROR (sysState, "di-225", XGL_3D_CTX, NULL, 
				   NULL);
	    Xgl_usgn32           num_color = (color_spline->order_u +
					      color_spline->num_knots_u) *
	    (color_spline->order_v +
	     color_spline->num_knots_v);
	    for (i = 0; i < num_color; i++)
		if ((color_spline->colors[i].rgbw.w) <= 0.0)
		    XGLI_DI_ERROR (sysState, "di-225", XGL_3D_CTX, NULL, 
				   NULL);
	}
	if (dsplines) {
	    for (i = 0; i < dsplines->num_data_splines; i++) {
		Xgl_surf_data_spline ds = dsplines->data_splines[i];
		if (ds.order_u < 1 || ds.order_v < 1)
		    XGLI_DI_ERROR (sysState, "di-230", XGL_3D_CTX, NULL, 
				   NULL);
		if (ds.order_u > 25 || ds.order_v > 25)
		    XGLI_DI_ERROR (sysState, "di-230", XGL_3D_CTX, NULL, 
				   NULL);
		if (ds.knot_vector_u == NULL || ds.knot_vector_v == NULL)
		    XGLI_DI_ERROR (sysState, "di-230", XGL_3D_CTX, NULL, 
				   NULL);
		uknots = ds.knot_vector_u;
		vknots = ds.knot_vector_v;
		for (i = 0; i < ds.num_knots_u - 1; i++)
		    if (*uknots > *(uknots + 1))
			XGLI_DI_ERROR (sysState, "di-230", XGL_3D_CTX, 
				       NULL, NULL);
		for (i = 0; i < ds.num_knots_v - 1; i++)
		    if (*vknots > *(vknots + 1))
			XGLI_DI_ERROR (sysState, "di-230", XGL_3D_CTX, 
				       NULL, NULL);
		Xgl_usgn32           num_data = (ds.order_u + ds.num_knots_u) *
		(ds.order_v + ds.num_knots_v);
		for (i = 0; i < num_data; i++)
		    if ((ds.data[i].w) <= 0.0)
			XGLI_DI_ERROR (sysState, "di-230", XGL_3D_CTX, 
				       NULL, NULL);
	    }
	}
    }

    XglNurbsSurfData sd(surface, trimming, hints, color_spline, dsplines);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1NurbsSurf(&sd, NULL, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1NurbsSurf(&sd, NULL);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::polygon(Xgl_facet_type	ftype,
                           Xgl_facet*		facet, 
                           Xgl_bbox*		box,
                           Xgl_usgn32		num_pt_lists,
                           Xgl_pt_list*		pl)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    if (sysState->getErrorDetection ()) {
        // TODO: error processing : more testing of data's properties
        if (pl == NULL && num_pt_lists > 0) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
            return;
	}
	if (ftype != XGL_FACET_NONE &&
	    ftype != XGL_FACET_COLOR &&
	    ftype != XGL_FACET_NORMAL &&
	    ftype != XGL_FACET_COLOR_NORMAL) {
	    XGLI_DI_ERROR(sysState, "di-176", XGL_3D_CTX, NULL, NULL);
	    return;
	}
	if ((ftype != XGL_FACET_NONE) && (!facet)) {
	    XGLI_DI_ERROR(sysState, "di-176", XGL_3D_CTX, NULL, NULL);
	    return;
        }
    }

    Xgl_facet_list       fl;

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
    // TODO: process the facet types including "Data" when defined
    case XGL_FACET_DATA:
	break;
    case XGL_FACET_COLOR_DATA:
	break;
    case XGL_FACET_NORMAL_DATA:
	break;
    case XGL_FACET_COLOR_NORMAL_DATA:
	break;
    }

    primData.setApiData (num_pt_lists, NULL, NULL, box, pl, &fl);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1Polygon(&primData, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1Polygon(&primData);
    }    

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::quadrilateralMesh(Xgl_usgn32		row_dim,
				     Xgl_usgn32		col_dim,
                                     Xgl_facet_list*	fl,
				     Xgl_pt_list*	pl)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    if (sysState->getErrorDetection ()) {
        // TODO: error processing : more testing of data's properties
        if ((pl != NULL && (row_dim == 0 || col_dim == 0)) ||
	    (pl == NULL && (row_dim != 0 || col_dim != 0)) ) {
	    XGLI_DI_ERROR(sysState, "di-179", XGL_3D_CTX, NULL, NULL);
            return;
        }
	if (fl && !(fl->facets.color_facets) &&
	    (fl->facet_type != XGL_FACET_NONE)) {
	    XGLI_DI_ERROR(sysState, "di-176", XGL_3D_CTX, NULL, NULL);
	    return;
	}
    }

    primData.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, pl, fl);

    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();
        itfMgr->li1QuadrilateralMesh(row_dim, col_dim, &primData, FALSE, TRUE);
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1QuadrilateralMesh(row_dim, col_dim, &primData);
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::strokeText(void* str, Xgl_pt_f3d* pos, Xgl_pt_f3d* dir)
{
    if (device == (XglDevice *) 0) {
        return;
    }

    // TODO: error processing : more testing of data's properties
    if (sysState->getErrorDetection ()) {
        if (str == NULL) {
	    XGLI_DI_ERROR(sysState, "di-138", XGL_3D_CTX, NULL, NULL);
	    return;
	}
	if (pos == NULL) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
	    return;
	}
	if (dir == NULL) {
	    XGLI_DI_ERROR(sysState, "di-142", XGL_3D_CTX, NULL, NULL);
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
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}    

void XglContext3d::strokeTextExtent(void*           str,
                                    Xgl_bounds_f2d* rect,
                                    Xgl_pt_f2d*     cat_pt)
{
    extern void xgli_ctx_3d_stroke_text_extent(XglContext*,
                                               void*,
                                               Xgl_bounds_f2d*,
                                               Xgl_pt_f2d*);

    if (device == (XglDevice *) 0) {
        return;
    }

    if (sysState->getErrorDetection ()) {
        // TODO: error processing : more testing of data's properties
        if (str == NULL) {
	    XGLI_DI_ERROR(sysState, "di-138", XGL_3D_CTX, NULL, NULL);
	    return;
	}
        if (rect == NULL) {
	    XGLI_DI_ERROR(sysState, "di-143", XGL_3D_CTX, NULL, NULL);
	    return;
	}
	if (cat_pt == NULL) {
	    XGLI_DI_ERROR(sysState, "di-144", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }
 
    // DI processing of strokeTextExtent
    xgli_ctx_3d_stroke_text_extent(this, str, rect, cat_pt);

    // TODO: backing store passing
}

void XglContext3d::triangleStrip(Xgl_facet_list* fl, Xgl_pt_list* pl)
{
    shortcutProhibited = 0;	//if we dont find out otherwise, shortcut OK
				//next time
    if (device == (XglDevice *) 0) {
        shortcutProhibited = 1;
	return;
    }

    if (sysState->getErrorDetection ()) {
	shortcutProhibited = 1;

        // TODO: error processing : more testing of data's properties
        if (pl == NULL) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }

    if(!fl) fl = &null_facet;

    //bypass full primdata setting if possible
    if(primData.getPointType() == pl->pt_type &&
    primData.getFacetType() == fl->facet_type){
	//facet and tlist flags are ignored
	primData.setBbox((Xgl_bbox*)NULL);
	primData.setFlags(NULL);
	primData.setNumPl(1);
	primData.setPtLists(pl);
	primData.setFacetList(fl);
	primData.initL0();
    } else
	primData.setApiData(1, NULL, NULL, (Xgl_bbox*)NULL, pl, fl);

    if (device->getDoRetained()){
	shortcutProhibited = 1;
	if(!pickEnable) {
	    initItfMgrUdTableFlag();
	    itfMgr->li1TriangleStrip(&primData, FALSE, TRUE);   
	} else {
	    itfMgr->initGlobalUdTableFlag();
	    itfMgr->li1TriangleStrip(&primData);   
	}
    } else {
        itfMgr->initGlobalUdTableFlag();
        itfMgr->li1TriangleStrip(&primData);   
    }

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}

void XglContext3d::triangleList(Xgl_facet_list*	fl,
				Xgl_pt_list*	pl,
				Xgl_tlist_flags	flags)
{
    int         status;

    if (device == (XglDevice *) 0) {
        return;
    }

    if (sysState->getErrorDetection ()) {
        // TODO: error processing : more testing of data's properties
        if (pl == NULL) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_3D_CTX, NULL, NULL);
            return;
        }
    }

    primData.setApiData(1, NULL, flags, (Xgl_bbox*)NULL, pl, fl);


    if (device->getDoRetained() && !pickEnable) {
        initItfMgrUdTableFlag();

        status = itfMgr->li1TriangleList(&primData, FALSE, TRUE); 
    }
    else {
        itfMgr->initGlobalUdTableFlag();
        status = itfMgr->li1TriangleList(&primData); 
    }
// TODO: error processing : get rid of next check...this is used for safety
//       while tlist is being implemented.
    if (status)
        XGLI_DI_ERROR(sysState, "di-3", XGL_3D_CTX, NULL, NULL);

    // Set the viewGroupChanged to false
    ((XglUpdateTable3d*)updateTable)->setViewGroupChanged(FALSE);
}   



//
// Internal Functions
//  

//
// The XglContext3d is using many other Device Independent Objects
// to which changes it registered itself as interested.
// Therefore when a used object changes, it should call this
// function which mainly marks the relevant update table(s).
//

void XglContext3d::receive(XglObject* obj, const XglMsg& msg)
{
    TRACE("XglContext3d::receive");

    switch (obj->getObjType()) {
	case XGL_LIGHT:
        {
            for (Xgl_usgn32 i=0; i<lightNum; i++) {
                if (obj == lights[i]) {
		    TRACE("******Gosh! A light changed !!!!*****");
                    ((XglUpdateTable3d*)updateTable)->markLightsMask();
		    ((XglViewCache3d*) viewCache)->invalidateData
				(XGLI_VIEW_3D_INVALIDATE_LIGHTS);

                    // TODO: we might want to do this on a per light basis ...
		}
	    }
	    break;
        }
	case XGL_MEM_RAS:
	    if (obj == surfBackFaceAttr.fpat) {
                TRACE("******Gosh! My surfBackFaceAttr.fpat changed !!!!****");
                ((XglUpdateTable3d*)updateTable)->markSurfBackFpatMask();
	    }
	    break;
        case XGL_DMAP_TEXTURE:
        {
            // check if it is one of the front data map objects
            Xgl_usgn32 dmap_num = surfFrontFaceAttr3d.data_map_num;
            Xgl_usgn32 i;

            for (i=0; i<dmap_num; i++) {
                if (obj == surfFrontFaceAttr3d.data_map_obj[i]) {
		    TRACE("******Gosh! A Front data map changed !!!!*****");
                   ((XglUpdateTable3d*)updateTable)->markSurfFrontDataMapMask();
                    // TODO: we might want to do this on a per dmap basis ...
		}
	    }
            // check if it is one of the back data map objects
            dmap_num = surfBackFaceAttr3d.data_map_num;
            for (i=0; i<dmap_num; i++) {
                if (obj == surfBackFaceAttr3d.data_map_obj[i]) {
		    TRACE("******Gosh! A back data map changed !!!!*****");
                    ((XglUpdateTable3d*)updateTable)->markSurfBackDataMapMask();
                    // TODO: we might want to do this on a per dmap basis ...
		}
	    }
	    break;
        }
	default:
	    break;
    }

    // Forward to Parent class
    XglContext::receive(obj, msg);
}

    //
    // This is called only from LI2, by this time
    // illumination has already taken place
    // The mapping would be:
    //                   SURF COLOR SELECTOR
    //
    //                    context              facet          vertex
    // ILLUM TYPE                                        (Illum Indep)
    //                     -------              -----       -------------
    //
    // Illum None          context              (1)             (2)
    //
    // Illm_None_Intrp_Col context              (1)             point
    //                                                       (interp = TRUE)
    // Illum per Facet   ----------------------(1)---------------------
    //
    // Illum per Vert     point                 point            point
    //                                 interp = TRUE
    //
    // (1) & (2) - COlor selector is context

void XglContext3d::assignCurStrokeAsSurfFront() 
{
    TRACE("XglContext3d::assignCurStrokeAsSurfFront");

    if (surfFrontFaceAttr3d.illumination == XGL_ILLUM_PER_VERTEX) {
        surfFrontStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_VERTEX);
        ((XglStrokeGroup3d*)surfFrontStrokeGroup)->setColorInterpMask(TRUE);
    }
    else if (surfFrontFaceAttr3d.illumination == XGL_ILLUM_PER_FACET) {
        surfFrontStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
    }
    else if (surfFrontFaceAttr3d.illumination == XGL_ILLUM_NONE) {
        surfFrontStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
    }
    else  { // illum_none_interp_color - Note: Illum_dep will go away
        if (surfFrontFaceAttr.color_selector == 
	    XGL_SURF_COLOR_VERTEX_ILLUM_INDEP ||
            surfFrontFaceAttr.color_selector == 
	    XGL_SURF_COLOR_VERTEX_ILLUM_DEP) {
            surfFrontStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_VERTEX);
            ((XglStrokeGroup3d*)surfFrontStrokeGroup)->setColorInterpMask(TRUE);
        }
        else {
            surfFrontStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
        }
    }

    currentStroke = (XglStrokeGroup3d*) surfFrontStrokeGroup;
}


void XglContext3d::assignCurStrokeAsSurfBack() 
{
    TRACE("XglContext3d::assignCurStrokeAsSurfBack");

    if (surfBackFaceAttr3d.illumination == XGL_ILLUM_PER_VERTEX) {
        surfBackStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_VERTEX);
        surfBackStrokeGroup->setColorInterpMask(TRUE);
    }
    else if (surfBackFaceAttr3d.illumination == XGL_ILLUM_PER_FACET) {
        surfBackStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
    }
    else if (surfBackFaceAttr3d.illumination == XGL_ILLUM_NONE) {
        surfBackStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
    }
    else {  // illum_none_interp_color  - Note: Illum_dep will go away
        if (surfBackFaceAttr.color_selector == 
	    XGL_SURF_COLOR_VERTEX_ILLUM_INDEP ||
            surfBackFaceAttr.color_selector == 
	    XGL_SURF_COLOR_VERTEX_ILLUM_DEP) {
            surfBackStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_VERTEX);
            surfBackStrokeGroup->setColorInterpMask(TRUE);
        }
        else {
            surfBackStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
        }
    }
    currentStroke =  surfBackStrokeGroup;
}
