/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Context.cc	1.72	92/09/16 SMI"

// 
// This file holds the XglContext member functions.
// Mainly, all the get() and set() functions
// corresponding to context attributes which existence
// and format doesn't depend on the dimension of the context.
// It also holds the constructor and destructor of the
// XglContext class.
//


#include <stdio.h>
#include <stdlib.h>
#include "xgli/Cmap.h"
#include "xgli/Context.h"
#include "xgli/RasterMem.h"
#include "xgli/RasterWin.h"
#include "xgli/LinePattern.h"
#include "xgli/Marker.h"
#include "xgli/SysState.h"
#include "xgli/Sfont.h"
#include "xgli/StrokeGroup.h"
#include "xgli/Transform.h"
#include "xgli/UpdateTable.h"
#include "xgli/ViewCache.h"
#include "xgli/utils.h"


//
// XglContext class Constructor
//

//
// The main goal of the XglContext class constructor is to 
// initialize all attributes to the XGL API default values
// as well as any relevant cached data.
//
// It requires the founding system state.
//

XglContext::XglContext(XglSysState* sys_state) : XglObject(sys_state)
{
    //
    // Default values of context attributes
    //
    atextCharHeight = 100.0;
    atextCharSlantAngle = 0.0;
    atextCharUpVector.x = 0.0;
    atextCharUpVector.y = 1.0;
    atextStyle = XGL_ATEXT_STYLE_NORMAL;
    atextAlignHoriz = XGL_STEXT_ALIGN_HORIZ_NORMAL;
    atextAlignVert = XGL_STEXT_ALIGN_VERT_NORMAL;
    atextPath = XGL_STEXT_PATH_RIGHT;
    arcFillStyle = XGL_ARC_SECTOR;
    XGLI_BACK_COLOR(backgroundColor);
    clipPlanes = 0;
    deferralMode = XGL_DEFER_ASTI;
    device = NULL;
    edgeAaBlendEq = XGL_BLEND_NONE;
    edgeAaFilterWidth = 1;
    edgeAaFilterShape = XGL_FILTER_GAUSSIAN;
    edgeCap = XGL_CAP_BUTT;
    XGLI_BACK_COLOR(edgeAltColor);
    XGLI_FRONT_COLOR(edgeColor);
    edgeJoin = XGL_JOIN_MITER;
    edgeMiterLimit = 10.0;
    edgePattern = (XglLinePattern*)xgl_lpat_dotted;
    edgePattern->addUser(this, TRUE);
    edgeStyle = XGL_LINE_SOLID;
    edgeWidthScaleFactor = 0.0;
    geomDataIsVolatile = TRUE;
    // Note: by default globalModelTrans is an identity transform
    globalModelTrans = sysState->createTransform();
    defaultGlobalModelTrans = globalModelTrans;
    if (globalModelTrans == NULL) {
        // TODO: error processing
        // furthermore, how do we propagate the failure ???
        // (Uma's idea of an additional return value thru a parameter)
        // All these contructor failure error handling is being postponed
        // because it possibly needs some interface changes and decision
        // on multiple error messages
        return ;
    }
    else {
        globalModelTrans->addUser(this, TRUE);
    }
    XGLI_BACK_COLOR(lineAltColor);
    lineAaBlendEq = edgeAaBlendEq;
    lineAaFilterWidth = edgeAaFilterWidth;
    lineAaFilterShape = edgeAaFilterShape;
    lineCap = XGL_CAP_BUTT;
    lineColor = edgeColor;
    lineColorSelector = XGL_LINE_COLOR_VERTEX;
    lineJoin = XGL_JOIN_MITER;
    lineMiterLimit = 10.0;
    linePattern = edgePattern;
    linePattern->addUser(this, TRUE);
    lineStyle = edgeStyle;
    lineWidthScaleFactor = edgeWidthScaleFactor;
    // Note: by default localModelTrans is an identity transform
    localModelTrans = sysState->createTransform();
    defaultLocalModelTrans = localModelTrans;
    if (localModelTrans == NULL) {
        // TODO: error processing
        // furthermore, how do we propagate the failure ???
        // (Uma's idea of an additional return value thru a parameter)
        // All these contructor failure error handling is being postponed
        // because it possibly needs some interface changes and decision
        // on multiple error messages
        // Is removeUser done here ?
        return ;
    }
    else {
        localModelTrans->addUser(this, TRUE);
    }
    markerAaBlendEq = XGL_BLEND_NONE;
    markerAaFilterWidth = 1;
    markerAaFilterShape = XGL_FILTER_GAUSSIAN;
    XGLI_FRONT_COLOR(markerColor);
    markerColorSelector = XGL_MARKER_COLOR_POINT;
    marker = (XglMarker*)xgl_marker_plus;
    marker->addUser(this, TRUE);
    markerWidthScaleFactor = 1.0;
    maxTessellation = 64;
    minTessellation = 1;
    // Note: the modelTrans is in the view cache
    modelTransStackSize = 0;
    newFrameAction = XGL_CTX_NEW_FRAME_CLEAR;
    nurbsCurveApprox = XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS;
    nurbsCurveApproxValue = 10.0;
    nurbsSurfApprox = XGL_SURF_CONST_PARAM_SUBDIV_BETWEEN_KNOTS;
    nurbsSurfApproxValueU = 10.0;
    nurbsSurfApproxValueV = 10.0;
    nurbsSurfParamStyle = XGL_SURF_PLAIN;
    nurbsIsoCurvePlacement = XGL_ISO_CURVE_BETWEEN_KNOTS;
    nurbsSurfIsoCurveUNum = 0;
    nurbsSurfIsoCurveVNum = 0;
    nurbsSurfLevelPlaneNum = 0;
    nurbsSurfLevelPlanes.point.x = 0.0;
    nurbsSurfLevelPlanes.point.y = 0.0;
    nurbsSurfLevelPlanes.point.z = 0.0;
    nurbsSurfLevelPlanes.normal.x = 0.0;
    nurbsSurfLevelPlanes.normal.y = 0.0;
    nurbsSurfLevelPlanes.normal.z = 0.0;
    nurbsSurfLevelPlanes.plane_offsets = NULL;
    pickBufferSize = 256;
    pickEnable = FALSE;
    pickId1 = 0;
    pickId2 = 0;
    pickStyle = XGL_PICK_LAST_N;
    pickSurfStyle = XGL_PICK_SURF_AS_SOLID;
    planeMask = (Xgl_usgn32)-1;
    rasterFillStyle = XGL_RAS_FILL_COPY;
    rasterFpat = NULL;
    rasterFpatPosition.x = 0;
    rasterFpatPosition.y = 0;
    XGLI_FRONT_COLOR(rasterStippleColor);
    renderBuffer = XGL_RENDER_DRAW_BUFFER;
    rop = XGL_ROP_COPY;
    stextAaBlendEq = XGL_BLEND_NONE;
    stextAaFilterWidth = 1;
    stextAaFilterShape = XGL_FILTER_GAUSSIAN;
    // Note: default sfont is Roman_M

    Xgl_obj_desc desc;

    // create a sfont with name Roman_M, but don't read the file so
    // users who don't want fonts dont have to have them.
    // Before drawing, etc., check to see if font is loaded, and
    // try to load if needed. If load fails, exit
    desc.sfont_name = "";
    sfont0 = sysState->createSfont(&desc);
    sfont0->setName("Roman_M");


    defaultSfont0 = sfont0;
    if (sfont0 == NULL) {
        // TODO: error processing
        // furthermore, how do we propagate the failure ???
        // (Uma's idea of an additional return value thru a parameter)
        // All these contructor failure error handling is being postponed
        // because it possibly needs some interface changes and decision
        // on multiple error messages
        // Is removeUser done here ?
        return ;
    }
    else {
        sfont0->addUser(this, TRUE);
    }
    sfont1 = NULL;
    sfont2 = NULL;
    sfont3 = NULL;
    stextCharEncoding = XGL_SINGLE_STR | XGL_CHAR_MBY;
    stextCharExpansionFactor = 1.0;
    stextCharHeight = 100.0;
    stextCharSlantAngle = 0.0;
    stextCharSpacing = 0.0;
    stextCharUpVector.x = 0.0;
    stextCharUpVector.y = 1.0;
    stextAlignHoriz = XGL_STEXT_ALIGN_HORIZ_NORMAL;
    stextAlignVert = XGL_STEXT_ALIGN_VERT_NORMAL;
    XGLI_FRONT_COLOR(stextColor);
    stextPath = XGL_STEXT_PATH_RIGHT;
    stextPrecision = XGL_STEXT_PRECISION_STROKE;
    surfAaBlendEq = edgeAaBlendEq;
    surfAaFilterWidth = edgeAaFilterWidth;
    surfAaFilterShape = edgeAaFilterShape;
    surfEdgeFlag = FALSE;
    XGLI_FRONT_COLOR(surfFrontFaceAttr.color);
    surfFrontFaceAttr.color_selector = XGL_SURF_COLOR_VERTEX_ILLUM_DEP;
    surfFrontFaceAttr.fill_style = XGL_SURF_FILL_SOLID;
    surfFrontFaceAttr.fpat = NULL;
    surfFrontFaceAttr.fpat_position.x = 0.0;
    surfFrontFaceAttr.fpat_position.y = 0.0;
    surfInteriorRule = XGL_EVEN_ODD;
    surfAttr.surf_attrs = &surfFrontFaceAttr;
    threshold.vectors = 1;
    threshold.circles = 1;
    threshold.polygons = 1;
    vdcMap = XGL_VDC_MAP_DEVICE;
    vdcOrientation = XGL_Y_DOWN_Z_AWAY;
    viewModelDataType = XGL_DATA_FLT;
    // Note: by default it is an identity transform
    viewTrans = sysState->createTransform();
    defaultViewTrans = viewTrans;
    if (viewTrans == NULL) {
        // TODO: error processing
        // furthermore, how do we propagate the failure ???
        // (Uma's idea of an additional return value thru a parameter)
        // All these contructor failure error handling is being postponed
        // because it possibly needs some interface changes and decision
        // on multiple error messages
        // Is removeUser done here ?
        return ;
    }
    else {
        viewTrans->addUser(this, TRUE);
    }

    //
    // Context Cached data
    //
    colorType = XGL_COLOR_RGB;
    pickBuffer.num_events = 0;
    pickBuffer.cur_event = 0;
    pickBuffer.buffer = new Xgl_pick_info[pickBufferSize];
    if (! pickBuffer.buffer) {
	// TODO: error processing - malloc fail
	return;
    }
    realPlaneMask = planeMask;
    modelTransStack = 0;
    modelTransStackIndex = 0;
    stackPointer = NULL;

    //shortcut stuff.  Assume no shortcut unless proven otherwise.
    shortcutProhibited = 1;
}


//
// XglContext class Destructor
//

//
// The main goals of the XglContext class destructor are to 
// remove the dying context from the users list of all the
// Device Independent objects it is still using and to trigger
// the destruction of all Device Dependent objects which would
// depend on its existence (ie: interface managers and dp contexts)
//

XglContext::~XglContext()
{
    XGLI_DELETE_ARRAY(modelTransStack);
    XGLI_DELETE_ARRAY(nurbsSurfLevelPlanes.plane_offsets);
    XGLI_DELETE_ARRAY(pickBuffer.buffer);

    if (device) {
        device->removeUser(this);
    }

    if (edgePattern) {
        edgePattern->removeUser(this);
    }

    if (globalModelTrans) {
        globalModelTrans->removeUser(this);
    }
    sysState->objectDestroy(defaultGlobalModelTrans);

    if (linePattern) {
        linePattern->removeUser(this);
    }

    if (localModelTrans) {
        localModelTrans->removeUser(this);
    }
    sysState->objectDestroy(defaultLocalModelTrans);

    if (marker) {
        marker->removeUser(this);
    }

    if (rasterFpat) {
        rasterFpat->removeUser(this);
    }

    if (sfont0) {
        sfont0->removeUser(this);
    }
    sysState->objectDestroy(defaultSfont0);

    if (sfont1) {
        sfont1->removeUser(this);
    }

    if (sfont2) {
        sfont2->removeUser(this);
    }

    if (sfont3) {
        sfont3->removeUser(this);
    }

    if (surfFrontFaceAttr.fpat) {
        surfFrontFaceAttr.fpat->removeUser(this);
    }

    if (viewTrans) {
        viewTrans->removeUser(this);
    }
    sysState->objectDestroy(defaultViewTrans);

    sysState->rmCtxItf(this);
}

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

    /////////////////////
    // Get() functions //
    /////////////////////

// Note: most of the Get functions are inline in ContextInline.h

void XglContext::getNurbsSurfLevelPlanes(Xgl_level_planes* ptr) const
{
    ptr->point.x = nurbsSurfLevelPlanes.point.x; 
    ptr->point.y = nurbsSurfLevelPlanes.point.y;
    ptr->point.z = nurbsSurfLevelPlanes.point.z;
    ptr->normal.x = nurbsSurfLevelPlanes.normal.x;
    ptr->normal.y = nurbsSurfLevelPlanes.normal.y;
    ptr->normal.z = nurbsSurfLevelPlanes.normal.z;
    if(nurbsSurfLevelPlaneNum > 0 && ptr->plane_offsets) {
       for(int i = 0; i < nurbsSurfLevelPlaneNum; i++)
	   *((ptr->plane_offsets)+i) = 
		*((nurbsSurfLevelPlanes.plane_offsets)+i);
    }
    else {
        if (sysState->getErrorDetection()) {
	    if (nurbsSurfLevelPlaneNum > 0 && ptr->plane_offsets == NULL) {
	        // TODO: the di-number should probably be changed
	        XGLI_DI_ERROR(sysState, "di-102", XGL_3D_CTX, 
			      "XGL_CTX_NURBS_SURF_LEVEL_PLANES", NULL);
		return;
	    }
	}
    }
}

XglTransform* XglContext::getModelTrans() const
{
    return viewCache->evalMcToWc();
}

    /////////////////////
    // Set() functions //
    /////////////////////

//
// The generic format of a set() functions is the following
//
// void XglContext::setAttribute(attributeType new_attribute)
// {
//     if (attribute == new_attribute) return;
//
//     if (new_attribute is not allowed) {
//         // do error processing
//         return;
//     }
//
//     attribute = new_attribute;
//     mark the relevant update table(s)
// }
//
// But of course, life being what it is, the rules have always
// exceptions.
//



void XglContext::setAtextCharHeight(float var) 
{ 
    if (atextCharHeight == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var < 0) {
            char buf[XGLI_ERR_MAX_STR_LEN];
            XGLI_ERR_FLT_TO_STR(buf, var);
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ATEXT_CHAR_HEIGHT", buf);
	    return ;
	}
    }	        
    atextCharHeight = var ;
    updateTable->markAtextCharHeightMask();
}

void XglContext::setAtextCharSlantAngle(float var) 
{ 
    if (atextCharSlantAngle == var) 
        return;

// TODO: decide what are the illegal values of var 
//  if (sysState->getErrorDetection()) {
//      if (???)  {			
//	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
// 			"XGL_CTX_ATEXT_CHAR_SLANT_ANGLE", "0");
//	    return;
//	}
//  }
    atextCharSlantAngle = var;
    updateTable->markAtextCharSlantAngleMask();
}

void XglContext::setAtextCharUpVector(const Xgl_pt_f2d& var) 
{ 
    if (atextCharUpVector.x == var.x &&
        atextCharUpVector.y == var.y) 
        return;
	
    atextCharUpVector = var;
    updateTable->markAtextCharUpVectorMask();
}

void XglContext::setAtextStyle(Xgl_atext_style annot_style) 
{
    if (atextStyle == annot_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (annot_style != XGL_ATEXT_STYLE_NORMAL &&
	    annot_style != XGL_ATEXT_STYLE_LINE) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ATEXT_STYLE", NULL);
	    return;
	}
    }
    atextStyle = annot_style;
    updateTable->markAtextStyleMask();
}

void XglContext::setAtextAlignHoriz(Xgl_stext_align_horiz align_horiz) 
{ 
    if (atextAlignHoriz == align_horiz) 
        return;

    if (sysState->getErrorDetection()) {
        if (align_horiz != XGL_STEXT_ALIGN_HORIZ_LEFT &&
	    align_horiz != XGL_STEXT_ALIGN_HORIZ_CENTER &&
	    align_horiz != XGL_STEXT_ALIGN_HORIZ_RIGHT &&
	    align_horiz != XGL_STEXT_ALIGN_HORIZ_NORMAL) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ATEXT_ALIGN_HORIZ", NULL);
	    return;
	}
    }
    atextAlignHoriz = align_horiz;
    updateTable->markAtextAlignHorizMask();
}

void XglContext::setAtextAlignVert(Xgl_stext_align_vert align_vert) 
{ 
    if (atextAlignVert == align_vert) 
        return;

    if (sysState->getErrorDetection()) {
        if (align_vert != XGL_STEXT_ALIGN_VERT_TOP &&
	    align_vert != XGL_STEXT_ALIGN_VERT_CAP &&
	    align_vert != XGL_STEXT_ALIGN_VERT_HALF &&
	    align_vert != XGL_STEXT_ALIGN_VERT_BASE &&
	    align_vert != XGL_STEXT_ALIGN_VERT_BOTTOM &&
	    align_vert != XGL_STEXT_ALIGN_VERT_NORMAL) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ATEXT_ALIGN_VERT", NULL);
	    return;
	}
    }
    atextAlignVert = align_vert;
    updateTable->markAtextAlignVertMask();
}
        
void XglContext::setAtextPath(Xgl_stext_path text_path) 
{ 
    if (atextPath == text_path) 
        return;

    if (sysState->getErrorDetection()) {
        if (text_path != XGL_STEXT_PATH_RIGHT &&
	    text_path != XGL_STEXT_PATH_LEFT &&
	    text_path != XGL_STEXT_PATH_UP &&
	    text_path != XGL_STEXT_PATH_DOWN) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ATEXT_PATH", NULL);
	    return;
	}
    }
    atextPath = text_path;
    updateTable->markAtextPathMask();
}

void XglContext::setArcFillStyle(Xgl_arc_fill_style arc_fill_style) 
{ 
    if (arcFillStyle == arc_fill_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (arc_fill_style != XGL_ARC_OPEN &&
	    arc_fill_style != XGL_ARC_SECTOR &&
	    arc_fill_style != XGL_ARC_CHORD) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ARC_FILL_STYLE", NULL);
	    return;
	}
    }
    arcFillStyle = arc_fill_style;
    updateTable->markArcFillStyleMask();
}

void XglContext::setBackgroundColor(const Xgl_color& var) 
{ 
    if (XGLI_COLOR_NOT_EQUAL(backgroundColor, var, colorType)) {
        backgroundColor = var;
        updateTable->markBackgroundColorMask();
    }
}

void XglContext::setClipPlanes(Xgl_clip_planes clip_planes) 
{
    // TODO: the test here seems to imply that we should
    // have a 2d and a 3d version

    if (clipPlanes == clip_planes) 
        return;

    if (sysState->getErrorDetection()) {
        if (clip_planes & ~(XGL_CLIP_XMIN | XGL_CLIP_XMAX | 
			   XGL_CLIP_YMIN | XGL_CLIP_YMAX | 
			   XGL_CLIP_ZMIN | XGL_CLIP_ZMAX)) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
		 	 "XGL_CTX_CLIP_PLANES", NULL);
	   return; 
	}
    }
    clipPlanes = clip_planes;
    updateTable->setViewGroupChanged(TRUE);
    viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_VCLIP_ACTIVITY);
}

void XglContext::setNurbsCurveApprox(Xgl_curve_approx curve_approx) 
{ 
    if (nurbsCurveApprox == curve_approx) 
        return;

    if (sysState->getErrorDetection()) {
        if (curve_approx != XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS &&
	    curve_approx != XGL_CURVE_METRIC_WC &&
	    curve_approx != XGL_CURVE_METRIC_VDC &&
	    curve_approx != XGL_CURVE_METRIC_DC &&
	    curve_approx != XGL_CURVE_CHORDAL_DEVIATION_WC &&
	    curve_approx != XGL_CURVE_CHORDAL_DEVIATION_VDC &&
	    curve_approx != XGL_CURVE_CHORDAL_DEVIATION_DC &&
	    curve_approx != XGL_CURVE_RELATIVE_WC &&
	    curve_approx != XGL_CURVE_RELATIVE_VDC &&
	    curve_approx != XGL_CURVE_RELATIVE_DC) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_NURBS_CURVE_APPROX", NULL);
	    return;
	}
    }
    nurbsCurveApprox = curve_approx;
    updateTable->markNurbsCurveApproxMask();
}

void XglContext::setNurbsCurveApproxValue(float var) 
{ 
    if (nurbsCurveApproxValue == var) 
        return;
    nurbsCurveApproxValue = var;
    updateTable->markNurbsCurveApproxValueMask();
}

void XglContext::setNurbsSurfApprox(Xgl_surf_approx surf_approx)
{
    if (nurbsSurfApprox == surf_approx) 
        return;

    if (sysState->getErrorDetection()) {
        if(surf_approx != XGL_SURF_UNUSED &&
	   surf_approx != XGL_SURF_CONST_PARAM_SUBDIV_BETWEEN_KNOTS &&
	   surf_approx != XGL_SURF_METRIC_WC &&
	   surf_approx != XGL_SURF_METRIC_VDC &&
	   surf_approx != XGL_SURF_METRIC_DC &&
	   surf_approx != XGL_SURF_PLANAR_DEVIATION_WC &&
	   surf_approx != XGL_SURF_PLANAR_DEVIATION_VDC &&
	   surf_approx != XGL_SURF_PLANAR_DEVIATION_DC &&
	   surf_approx != XGL_SURF_RELATIVE_WC &&
	   surf_approx != XGL_SURF_RELATIVE_VDC &&
	   surf_approx != XGL_SURF_RELATIVE_DC) {
	   XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			"XGL_CTX_NURBS_SURF_APPROX", NULL);
	   return;
	}
    }
    nurbsSurfApprox = surf_approx;
    updateTable->markNurbsSurfApproxMask();
}

void XglContext::setNurbsSurfApproxValueU(float var)
{
    if(nurbsSurfApproxValueU == var) 
        return;

    nurbsSurfApproxValueU = var;
    updateTable->markNurbsSurfApproxValueUMask();
}

void XglContext::setNurbsSurfApproxValueV(float var) 
{ 
    if(nurbsSurfApproxValueV == var) 
        return;
    nurbsSurfApproxValueV = var; 
    updateTable->markNurbsSurfApproxValueVMask(); 
} 

void XglContext::setNurbsSurfParamStyle(Xgl_nurbs_surf_param_style style)
{
    if(nurbsSurfParamStyle == style) 
        return;

    if (sysState->getErrorDetection()) {
        // TODO: is using 0 and 31 OK here ? or should all enum values listed ?
        if((style > 31) || ((style < 0) && 
			    (style != XGL_SURF_DEVICE_DEPENDENT))) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_NURBS_SURF_PARAM_STYLE", NULL);
            return;
	}
    }
    nurbsSurfParamStyle = style;
    updateTable->markNurbsSurfParamStyleMask();
}

void XglContext::setNurbsSurfIsoCurvePlacement(Xgl_iso_curve_placement plc)
{
    if(nurbsIsoCurvePlacement == plc) 
        return;

    if (sysState->getErrorDetection()) {
        if(plc != XGL_ISO_CURVE_BETWEEN_KNOTS &&
	   plc != XGL_ISO_CURVE_BETWEEN_LIMITS) {
	   XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			 "XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT", NULL);
	   return;
	}
    }
    nurbsIsoCurvePlacement = plc;
    updateTable->markNurbsSurfIsoCurvePlacementMask();
}

void XglContext::setNurbsSurfIsoCurveUNum(Xgl_usgn32 var)
{
    if(nurbsSurfIsoCurveUNum == var) 
        return;
    nurbsSurfIsoCurveUNum = var;
    updateTable->markNurbsSurfIsoCurveUNumMask();
}

void XglContext::setNurbsSurfIsoCurveVNum(Xgl_usgn32 var)
{
    if(nurbsSurfIsoCurveVNum == var)
        return;
    nurbsSurfIsoCurveVNum = var;
    updateTable->markNurbsSurfIsoCurveVNumMask();
}

void XglContext::setNurbsSurfLevelPlaneNum(Xgl_usgn32 var)
{
    if (nurbsSurfLevelPlaneNum != var) {
	    nurbsSurfLevelPlaneNum = var;
            updateTable->markNurbsSurfLevelCurvePlanesMask();
    }
}

void XglContext::setNurbsSurfLevelPlanes(Xgl_level_planes& planes)
{
    if (nurbsSurfLevelPlaneNum == 0) {
        nurbsSurfLevelPlanes.point.x = 0.0;
        nurbsSurfLevelPlanes.point.y = 0.0;
        nurbsSurfLevelPlanes.point.z = 0.0;
        nurbsSurfLevelPlanes.normal.x = 0.0;
        nurbsSurfLevelPlanes.normal.y = 0.0;
        nurbsSurfLevelPlanes.normal.z = 0.0;
        XGLI_DELETE_ARRAY(nurbsSurfLevelPlanes.plane_offsets); 
        updateTable->markNurbsSurfLevelCurvePlanesMask();
    }
    else {
        nurbsSurfLevelPlanes.point = planes.point;
        nurbsSurfLevelPlanes.normal = planes.normal;
        XGLI_DELETE_ARRAY(nurbsSurfLevelPlanes.plane_offsets); 
	if(planes.plane_offsets && nurbsSurfLevelPlaneNum > 0) {
	    nurbsSurfLevelPlanes.plane_offsets = 
		new float[nurbsSurfLevelPlaneNum];
	    for(int i = 0; i < nurbsSurfLevelPlaneNum; i++)
		*((nurbsSurfLevelPlanes.plane_offsets)+i) = 
			*((planes.plane_offsets)+i);
	}
	else if(planes.plane_offsets == NULL && nurbsSurfLevelPlaneNum > 0) {
	    if (sysState->getErrorDetection()) {
	        // TODO: the di-number should probably be changed
	        XGLI_DI_ERROR(sysState, "di-102",  XGL_3D_CTX,
			      "XGL_CTX_NURBS_SURF_LEVEL_PLANES", NULL);
	    }
        }
        updateTable->markNurbsSurfLevelCurvePlanesMask();
    }
}


void XglContext::setEdgeAaBlendEq(Xgl_blend_eq var)
{
    if (edgeAaBlendEq == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_EDGE_AA_BLEND_EQ", NULL);
	    return;
	}
    }
    edgeAaBlendEq = var;
    updateTable->markEdgeAaBlendEqMask();
    edgeStrokeGroup->setAaBlendEqMask(var);
}


void XglContext::setEdgeAaFilterWidth(Xgl_usgn32 var)
{
    if (edgeAaFilterWidth == var) 
        return;
    
    edgeAaFilterWidth = var;
    updateTable->markEdgeAaFilterWidthMask();
    edgeStrokeGroup->setAaFilterWidthMask(var);
}

void XglContext::setEdgeCap(Xgl_line_cap cap) 
{ 
    if (edgeCap == cap) 
        return;

    if (sysState->getErrorDetection()) {
        if (cap != XGL_CAP_BUTT &&
	    cap != XGL_CAP_ROUND &&
	    cap != XGL_CAP_SQUARE) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_EDGE_CAP", NULL);
	    return;
	}
    }
    
    edgeCap = cap;
    updateTable->markEdgeCapMask();
    edgeStrokeGroup->setCapMask(cap);

}

void XglContext::setEdgeAltColor(const Xgl_color& var) 
{ 
    if (XGLI_COLOR_NOT_EQUAL(edgeAltColor, var, colorType)) {
        edgeAltColor = var;
        updateTable->markEdgeAltColorMask();
        edgeStrokeGroup->setAltColorMask(edgeAltColor);
    }
}

void XglContext::setEdgeColor(Xgl_color& var) 
{ 
    if (XGLI_COLOR_NOT_EQUAL(edgeColor, var, colorType)) {
        edgeColor = var;
        updateTable->markEdgeColorMask();
        edgeStrokeGroup->setColorMask(var);

    }
}


void XglContext::setEdgeJoin(Xgl_line_join edge_join) 
{
    if (edgeJoin ==edge_join) 
        return;

    if (sysState->getErrorDetection()) {      
        if (edge_join != XGL_JOIN_MITER &&
	    edge_join != XGL_JOIN_ROUND &&
	    edge_join != XGL_JOIN_BEVEL &&
	    edge_join != XGL_JOIN_DEVICE) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_EDGE_JOIN", NULL);
	    return;
	}
    }
    edgeJoin = edge_join;
    updateTable->markEdgeJoinMask();
    edgeStrokeGroup->setJoinMask(edge_join);
}

void XglContext::setEdgeMiterLimit(float var) 
{ 
    if (lineMiterLimit == var) 
        return;

    edgeMiterLimit = var;
    updateTable->markEdgeMiterLimitMask();
    edgeStrokeGroup->setMiterLimitMask(var);
}

void XglContext::setEdgePattern(XglLinePattern* edge_pattern)
{
    // TODO: should we always forbid an edge_pattern == NULL
    // or allow it only if edgeStyle == XGL_LINE_SOLID?
    // This is comes under paranoid error checking !!
    if (exchange(edge_pattern, (XglObject**)&edgePattern)) {
        updateTable->markEdgePatternMask();
        edgeStrokeGroup->setPatternMask(edge_pattern);
    }
}

void XglContext::setEdgeStyle(Xgl_line_style edge_style)
{ 
    if (edgeStyle == edge_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (edge_style != XGL_LINE_SOLID &&
	    edge_style != XGL_LINE_PATTERNED &&
	    edge_style != XGL_LINE_ALT_PATTERNED) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_EDGE_STYLE", NULL);
	    return;
	}
    }
    // TODO: should we forbid a new edge_style != XGL_LINE_SOLID
    // if edgePattern == NULL? paranoid error checking !!

    edgeStyle = edge_style;
    updateTable->markEdgeStyleMask();
    edgeStrokeGroup->setStyleMask(edge_style);
}

void XglContext::setEdgeWidthScaleFactor(float var) 
{ 
    if (edgeWidthScaleFactor == var) 
        return;

    edgeWidthScaleFactor = var;
    updateTable->markEdgeWidthScaleFactorMask();
    edgeStrokeGroup->setWidthScaleFactorMask(var);
}

void XglContext::setGeomDataIsVolatile(Xgl_boolean var) 
{ 
    if (geomDataIsVolatile == var) 
        return;

    geomDataIsVolatile = var;
    updateTable->markGeomDataIsVolatileMask();
}

void XglContext::setGlobalModelTrans(XglTransform* global_model_trans)
{
    if (globalModelTrans == global_model_trans)
        return;

    if (sysState->getErrorDetection()) {
        // TODO:      dimension consistent with object type ???
        if (global_model_trans == NULL) {
	    // TODO: pass "NULL" instead of NULL
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_GEOM_DATA_IS_VOLATILE", NULL);
            return;
	}
    }

    if (exchange(global_model_trans, (XglObject**)&globalModelTrans)) {
        updateTable->setViewGroupChanged(TRUE);
	viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_GMC_TO_WC);
    }
}


void XglContext::setLineAaBlendEq(Xgl_blend_eq var)
{
    if (lineAaBlendEq == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_LINE_AA_BLEND_EQ", NULL);
	    return;
	}
    }
    
    lineAaBlendEq = var;
    lineStrokeGroup->setAaBlendEqMask(var);
}


void XglContext::setLineAaFilterWidth(Xgl_usgn32 var)
{
    if (lineAaFilterWidth == var) 
        return ;

    lineAaFilterWidth = var;
    lineStrokeGroup->setAaFilterWidthMask(var);
}


void XglContext::setLineAltColor(const Xgl_color& var) 
{ 
    if (XGLI_COLOR_NOT_EQUAL(lineAltColor, var, colorType)) {
        lineAltColor = var;
        lineStrokeGroup->setAltColorMask(lineAltColor);
    }
}

void XglContext::setLineCap(Xgl_line_cap cap) 
{ 
    if (lineCap == cap) 
        return;

    if (sysState->getErrorDetection()) {
        if (cap != XGL_CAP_BUTT &&
	    cap != XGL_CAP_ROUND &&
	    cap != XGL_CAP_SQUARE) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_LINE_CAP", NULL);
	    return;
	}
    }
    
    lineCap = cap;
    lineStrokeGroup->setCapMask(cap);
}

void XglContext::setLineColor(const Xgl_color& var)
{
    if (XGLI_COLOR_NOT_EQUAL(lineColor, var, colorType)) {
        lineColor = var;
        lineStrokeGroup->setColorMask(lineColor);
    }
}

void XglContext::setLineColorSelector(Xgl_line_color_sel line_color_selector)
{ 
    if (lineColorSelector == line_color_selector) 
        return;

    if (sysState->getErrorDetection()) {
        if (line_color_selector != XGL_LINE_COLOR_CONTEXT &&
	    line_color_selector != XGL_LINE_COLOR_VERTEX) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_LINE_COLOR_SELECTOR", NULL);
	    return;
	}
    }
    lineColorSelector = line_color_selector;
    lineStrokeGroup->setColorSelectorMask(line_color_selector);
}

void XglContext::setLineJoin(Xgl_line_join line_join) 
{
    if (lineJoin ==line_join) 
        return;

    if (sysState->getErrorDetection()) {      
        if (line_join != XGL_JOIN_MITER &&
	    line_join != XGL_JOIN_ROUND &&
	    line_join != XGL_JOIN_BEVEL &&
	    line_join != XGL_JOIN_DEVICE) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_LINE_JOIN", NULL);
	    return;
	}
    }
    lineJoin = line_join;
    lineStrokeGroup->setJoinMask(line_join);
}

void XglContext::setLineMiterLimit(float var) 
{ 
    if (lineMiterLimit == var) 
        return;

    lineMiterLimit = var;
    lineStrokeGroup->setMiterLimitMask(var);
}

void XglContext::setLinePattern(XglLinePattern* line_pattern)
{
    // TODO: should we always forbid line_pattern to be NULL
    // or allow it if lineStyle == XGL_LINE_SOLID?
    // paranoid error checking !!

    if (exchange(line_pattern, (XglObject**)&linePattern)) {
        // It is not neccessary to mark the line group of the
        // update table since we are already marking the lineStrokeGroup
        lineStrokeGroup->setPatternMask(line_pattern);
    }
}

void XglContext::setLineStyle(Xgl_line_style line_style)
{
    if (lineStyle == line_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (line_style != XGL_LINE_SOLID &&
	    line_style != XGL_LINE_PATTERNED &&
	    line_style != XGL_LINE_ALT_PATTERNED) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_LINE_STYLE", NULL);
	    return;
	}
    }

    // TODO: should we forbid a line_style != XGL_LINE_SOLID
    // if linePattern == NULL?
    // paranoid error checking !!

    lineStyle = line_style;
    lineStrokeGroup->setStyleMask(line_style);
}

void XglContext::setLineWidthScaleFactor(float var) 
{ 
    if (lineWidthScaleFactor == var) 
        return;

    lineWidthScaleFactor = var;
    lineStrokeGroup->setWidthScaleFactorMask(var);
}

void XglContext::setLocalModelTrans(XglTransform* local_model_trans)
{
    if (localModelTrans == local_model_trans) 
        return;

    if (sysState->getErrorDetection()) {
        // TODO: dimension consistent with object type ???
        if (local_model_trans == NULL) {
	    // TODO: pass the value instead of NULL as the second operand
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_LOCAL_MODEL_TRANS", NULL);
	    return;
	}
    }

    if (exchange(local_model_trans, (XglObject**)&localModelTrans)) {
        updateTable->setViewGroupChanged(TRUE);
	viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_MC_TO_GMC);
    }
}

void XglContext::setMarkerAaBlendEq(Xgl_blend_eq var)
{
    if (markerAaBlendEq == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_MARKER_AA_BLEND_EQ", NULL);
	    return;
	}
    }

    markerAaBlendEq = var;
    updateTable->markMarkerAaBlendEqMask();
    markerStrokeGroup->setAaBlendEqMask(var);
}


void XglContext::setMarkerAaFilterWidth(Xgl_usgn32 var)
{
    if (markerAaFilterWidth == var) 
        return;

    markerAaFilterWidth = var;
    updateTable->markMarkerAaFilterWidthMask();
    markerStrokeGroup->setAaFilterWidthMask(var);
}
        
void XglContext::setMarkerColor(const Xgl_color& var) 
{ 
    if (XGLI_COLOR_NOT_EQUAL(markerColor, var, colorType)) {
        markerColor = var;
        updateTable->markMarkerColorMask();
        markerStrokeGroup->setColorMask(markerColor);
    }
}

void XglContext::setMarkerColorSelector(Xgl_marker_color_sel color_selector) 
{ 
    if (markerColorSelector == color_selector) 
        return;

    if (sysState->getErrorDetection()) {
        if (color_selector != XGL_MARKER_COLOR_CONTEXT &&
	    color_selector != XGL_MARKER_COLOR_POINT) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_MARKER_COLOR_SELECTOR", NULL);
	    return;
	}
    }

    markerColorSelector = color_selector;
    updateTable->markMarkerColorSelectorMask();
    if ( markerColorSelector == XGL_MARKER_COLOR_CONTEXT) {
        markerStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_CONTEXT);
    }
    else {
        markerStrokeGroup->setColorSelectorMask(XGL_LINE_COLOR_VERTEX);
    }
}

void XglContext::setMarker(XglMarker* marker_description)
{
    if (marker_description == NULL) {

	if (sysState->getErrorDetection()) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_MARKER", NULL);
	}
        return;
    }

    if (exchange(marker_description, (XglObject**)&marker)) {
        updateTable->markMarkerMask();
    }
}

void XglContext::setMarkerScaleFactor(float var)
{
    if (markerWidthScaleFactor != var) {
        markerWidthScaleFactor = var;
        updateTable->markMarkerScaleFactorMask();
    }
}

void XglContext::setMaxTessellation(Xgl_usgn32 var)
{
    if (maxTessellation != var) {
        maxTessellation = var;
        updateTable->markMaxTesselationMask();
    }
}

void XglContext::setMinTessellation(Xgl_usgn32 var) 
{ 
    if (minTessellation != var) {
        minTessellation = var;
        updateTable->markMinTesselationMask();
    }
}

void XglContext::setNewFrameAction(Xgl_ctx_new_frame_action new_frame_action) 
{
    if (newFrameAction == new_frame_action) 
        return;

    if (sysState->getErrorDetection()) {
        if (new_frame_action & ~(XGL_CTX_NEW_FRAME_VRETRACE |
				 XGL_CTX_NEW_FRAME_CLEAR |
				 XGL_CTX_NEW_FRAME_HLHSR_ACTION |
				 XGL_CTX_NEW_FRAME_SWITCH_BUFFER)) {
	  
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_NEW_FRAME_ACTION", NULL);
	    return;
	}
    }

    newFrameAction = new_frame_action;
    updateTable->markNewFrameActionMask();
}

void XglContext::setPickEnable(Xgl_boolean pick_enable) 
{ 
    if (pickEnable == pick_enable) 
        return;
    
    pickEnable = pick_enable;
    updateTable->markPickEnableMask();
}

void XglContext::setPickId1(Xgl_usgn32 var) 
{ 
    if (pickId1 == var) 
        return;

    pickId1 = var;
    updateTable->markPickId1Mask();
}

void XglContext::setPickId2(Xgl_usgn32 var) 
{ 
    if (pickId2 == var) 
        return ;

    pickId2 = var;
    updateTable->markPickId2Mask();
}

void XglContext::setPickStyle(Xgl_pick_style pick_style) 
{ 
    if (sysState->getErrorDetection()) {
        if (pick_style != XGL_PICK_LAST_N && pick_style != XGL_PICK_FIRST_N) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_PICK_STYLE", NULL);
	    return;
        }
    }

    if (pickEnable == FALSE) {
        if (pickStyle != pick_style) {
            pickStyle = pick_style;
            updateTable->markPickStyleMask();
        }
    }
    else {
        XGLI_DI_ERROR(sysState, "di-168", getObjType(), 
			  "XGL_CTX_PICK_STYLE", NULL);
    }
}

void XglContext::setPickSurfStyle(Xgl_pick_surf_style pick_surf_style) 
{
    if (pickSurfStyle == pick_surf_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (pick_surf_style != XGL_PICK_SURF_AS_SOLID &&
	    pick_surf_style != XGL_PICK_SURF_AS_FILL_STYLE) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_PICK_SURF_STYLE", NULL);
	    return;
	}
    }
    
    pickSurfStyle = pick_surf_style;
    updateTable->markPickSurfStyleMask();
}

void XglContext::setPlaneMask(Xgl_usgn32 var) 
{ 
    if (planeMask == var)
        return;

    planeMask = var;
    realPlaneMask =
        planeMask & ((XglDevice*)device)->getCmap()->getPlaneMaskMask();
    updateTable->markPlaneMaskMask();
}

void XglContext::setRasterFillStyle(Xgl_raster_fill_style raster_fill_style) 
{ 
    if (rasterFillStyle == raster_fill_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (raster_fill_style != XGL_RAS_FILL_COPY &&
	    raster_fill_style != XGL_RAS_FILL_STIPPLE &&
	    raster_fill_style != XGL_RAS_FILL_OPAQUE_STIPPLE &&
	    raster_fill_style != XGL_RAS_FILL_PATTERN &&
	    raster_fill_style != XGL_RAS_FILL_STENCIL) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_RASTER_FILL_STYLE", NULL);
	    return;
	}
    }

    // TODO: should we forbid raster_fill_style != XGL_RAS_FILL_COPY if
    // rasterFpat == NULL ?
    // paranoid error checking !!

    rasterFillStyle = raster_fill_style;
    updateTable->markRasterFillStyleMask();
}

void XglContext::setRasterFpat(XglRasterMem* raster_fpat)
{
    // TODO:     depth == 1 ?
    //           should we allow raster_fpat == NULL if
    //           rasterFillStyle == XGL_RAS_FILL_COPY ?
    // paranoid error checking !!

    if (exchange(raster_fpat, (XglObject**)&rasterFpat)) {
        updateTable->markRasterFpatMask();
    }
}

void XglContext::setRasterFpatPosition(const Xgl_pt_i2d& var) 
{ 
    if (rasterFpatPosition.x != var.x ||
        rasterFpatPosition.y != var.y) {
        rasterFpatPosition = var;
        updateTable->markRasterFpatPositionMask();
    }
}



void XglContext::setRasterStippleColor(const Xgl_color& var)
{
    if (XGLI_COLOR_NOT_EQUAL(rasterStippleColor, var, colorType)) {
        rasterStippleColor = var;
        updateTable->markRasterStippleColorMask();
    }
}

void XglContext::setRenderBuffer(Xgl_render_mode var) 
{
    if (renderBuffer == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var & ~(XGL_RENDER_DRAW_BUFFER |
		    XGL_RENDER_DISPLAY_BUFFER |
		    XGL_RENDER_Z_BUFFER)) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_RENDER_BUFFER", NULL);
	    return;
	}
    }

    //
    // Get the buffers to render into based on
    // dbuf_mode and type of device
    //
    realRenderBuffer &= ~(XGL_RENDER_DRAW_BUFFER|XGL_RENDER_DISPLAY_BUFFER);
    if (device) {
        if (device->getObjType() == XGL_WIN_RAS) {
            if (((XglRasterWin*)device)->getBuffersAllocated() > 1) {
                realRenderBuffer |=
                       var & (XGL_RENDER_DRAW_BUFFER|XGL_RENDER_DISPLAY_BUFFER);
            }
            else {
                realRenderBuffer |= (var & XGL_RENDER_DRAW_BUFFER);
                realRenderBuffer &= ~XGL_RENDER_DISPLAY_BUFFER;
            }
        }
        else {
            realRenderBuffer |= (var & XGL_RENDER_DRAW_BUFFER);
            realRenderBuffer &= ~XGL_RENDER_DISPLAY_BUFFER;
        }
    }
    renderBuffer = var;
    updateTable->markRenderBufferMask();
}


void XglContext::setRop(Xgl_rop_mode var) 
{
    if (rop == var) 
        return;

    if (var & (~XGL_ROP_SET)) {

	if (sysState->getErrorDetection()) {
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_ROP", NULL);
	}
        return;
    }
    rop = var;
    updateTable->markRopMask();
}

void XglContext::setStextAaBlendEq(Xgl_blend_eq var)
{
    if (stextAaBlendEq == var) 
        return;

    if (sysState->getErrorDetection()) {
        if (var != XGL_BLEND_NONE &&
	    var != XGL_BLEND_ARBITRARY_BG &&
	    var != XGL_BLEND_CONST_BG &&
	    var != XGL_BLEND_ADD_TO_BG) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_STEXT_AA_BLEND_EQ", NULL);
	    return;
	}
    }

    stextAaBlendEq = var;
    updateTable->markStextAaBlendEqMask();
    textStrokeGroup->setAaBlendEqMask(var);
}


void XglContext::setStextAaFilterWidth(Xgl_usgn32 var)
{
    if (stextAaFilterWidth == var) 
        return;

    stextAaFilterWidth = var;
    updateTable->markStextAaFilterWidthMask();
    textStrokeGroup->setAaFilterWidthMask(var);
}

void XglContext::setSfont0(XglSfont* sfont)
{
    // TODO: do we allow sfont == NULL
    //       for the relevant values of stextCharEncoding ?

    if (exchange(sfont, (XglObject**)&sfont0)) {
        updateTable->markSfont0Mask();
    }
}

void XglContext::setSfont1(XglSfont* sfont)
{
    // TODO: do we allow sfont == NULL
    //       for the relevant values of stextCharEncoding ?

    if (exchange(sfont, (XglObject**)&sfont1)) {
        updateTable->markSfont1Mask();
    }
}

void XglContext::setSfont2(XglSfont* sfont)
{
    // TODO: do we allow sfont == NULL
    //       for the relevant values of stextCharEncoding ?

    if (exchange(sfont, (XglObject**)&sfont2)) {
        updateTable->markSfont2Mask();
    }
}

void XglContext::setSfont3(XglSfont* sfont)
{
    // TODO: do we allow sfont == NULL
    //       for the relevant values of stextCharEncoding ?

    if (exchange(sfont, (XglObject**)&sfont3)) {
        updateTable->markSfont3Mask();
    }
}

void XglContext::setStextCharEncoding(Xgl_char_encoding var) 
{
    // TODO: error processing
    if (stextCharEncoding == var)
        return;

    stextCharEncoding = var;
    updateTable->markStextCharEncodingMask();
}

void XglContext::setStextCharExpansionFactor(float var)
{ 
    if (stextCharExpansionFactor == var)
        return;

    stextCharExpansionFactor = var;
    updateTable->markStextCharExpansionFactorMask();
}

void XglContext::setStextCharHeight(float var) 
{ 
    if (stextCharHeight == var)
        return;

    stextCharHeight = var;
    updateTable->markStextCharHeightMask();
}

void XglContext::setStextCharSlantAngle(float var) 
{ 
    if (stextCharSlantAngle == var)
        return;

    stextCharSlantAngle = var;
    updateTable->markStextCharSlantAngleMask();
}

void XglContext::setStextCharSpacing(float var) 
{ 
    if (stextCharSpacing == var)
        return;

    stextCharSpacing = var;
    updateTable->markStextCharSpacingMask();
}

void XglContext::setStextCharUpVector(const Xgl_pt_f2d& var) 
{ 
    if (stextCharUpVector.x == var.x  && stextCharUpVector.y == var.y)
        return;

    stextCharUpVector = var;
    updateTable->markStextCharUpVectorMask();
}

void XglContext::setStextAlignHoriz(Xgl_stext_align_horiz align_horiz) 
{ 
    if (stextAlignHoriz == align_horiz) 
        return;

    if (sysState->getErrorDetection()) {      
        if (align_horiz != XGL_STEXT_ALIGN_HORIZ_LEFT &&
	    align_horiz != XGL_STEXT_ALIGN_HORIZ_CENTER &&
	    align_horiz != XGL_STEXT_ALIGN_HORIZ_RIGHT &&
	    align_horiz != XGL_STEXT_ALIGN_HORIZ_NORMAL) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_STEXT_ALIGN_HORIZ", NULL);
	    return;
	}
    }
    
    stextAlignHoriz = align_horiz;
    updateTable->markStextAlignHorizMask();
}

void XglContext::setStextAlignVert(Xgl_stext_align_vert align_vert) 
{ 
    if (stextAlignVert == align_vert) 
        return;
    
    if (sysState->getErrorDetection()) {
        if (align_vert != XGL_STEXT_ALIGN_VERT_TOP &&
	    align_vert != XGL_STEXT_ALIGN_VERT_CAP &&
	    align_vert != XGL_STEXT_ALIGN_VERT_HALF &&
	    align_vert != XGL_STEXT_ALIGN_VERT_BASE &&
	    align_vert != XGL_STEXT_ALIGN_VERT_BOTTOM &&
	    align_vert != XGL_STEXT_ALIGN_VERT_NORMAL) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_STEXT_ALIGN_VERT", NULL);
	    return;
	}
    }

    stextAlignVert = align_vert;
    updateTable->markStextAlignVertMask();
}

void XglContext::setStextColor(const Xgl_color& var) 
{
    if (XGLI_COLOR_NOT_EQUAL(stextColor, var, colorType)) {
        stextColor = var;
        updateTable->markStextColorMask();
        textStrokeGroup->setColorMask(stextColor);
    }
}

void XglContext::setStextPath(Xgl_stext_path text_path) 
{
    if (stextPath == text_path)
        return;

    if (sysState->getErrorDetection()) {
        if (text_path != XGL_STEXT_PATH_RIGHT &&
	    text_path != XGL_STEXT_PATH_LEFT &&
	    text_path != XGL_STEXT_PATH_UP &&
	    text_path != XGL_STEXT_PATH_DOWN) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_STEXT_PATH", NULL);
	    return;
	}
    }

    stextPath = text_path;
    updateTable->markStextPathMask();
}

void XglContext::setStextPrecision(Xgl_stext_precision text_prec) 
{ 
    if (stextPrecision == text_prec) 
        return;

    if (sysState->getErrorDetection()) {
        if (text_prec != XGL_STEXT_PRECISION_STROKE &&
	    text_prec != XGL_STEXT_PRECISION_CHAR &&
	    text_prec != XGL_STEXT_PRECISION_STRING) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_STEXT_PRECISION", NULL);
	    return;
	}
    }

    stextPrecision = text_prec;
    updateTable->markStextPrecisionMask();
}


void XglContext::setSurfEdgeFlag(Xgl_boolean edge_flag) 
{ 
    if (surfEdgeFlag == edge_flag) 
        return;

    surfEdgeFlag = edge_flag;
    updateTable->markSurfEdgeFlagMask();
}

void XglContext::setSurfFrontColor(const Xgl_color& var) 
{ 
    if (XGLI_COLOR_NOT_EQUAL(surfFrontFaceAttr.color, var, colorType) ) {
        surfFrontFaceAttr.color = var;
        updateTable->markSurfFrontColorMask();
        surfFrontStrokeGroup->setColorMask(surfFrontFaceAttr.color);
    }
}

void XglContext::setSurfFrontColorSelector(Xgl_surf_color_sel surf_color_sel)
{ 
    if (surfFrontFaceAttr.color_selector == surf_color_sel) 
        return;

    if (sysState->getErrorDetection()) {
        if (surf_color_sel != XGL_SURF_COLOR_CONTEXT &&
	    surf_color_sel != XGL_SURF_COLOR_FACET &&
	    surf_color_sel != XGL_SURF_COLOR_VERTEX_ILLUM_DEP &&
	    surf_color_sel != XGL_SURF_COLOR_VERTEX_ILLUM_INDEP) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_SURF_FRONT_COLOR_SELECTOR", NULL);
	    return;
	}
    }

    surfFrontFaceAttr.color_selector = surf_color_sel;
    updateTable->markSurfFrontColorSelectorMask();
}

void XglContext::setSurfFrontFillStyle(Xgl_surf_fill_style surf_fill_style)
{ 
    if (surfFrontFaceAttr.fill_style == surf_fill_style) 
        return;

    if (sysState->getErrorDetection()) {
        if (surf_fill_style != XGL_SURF_FILL_SOLID &&
	    surf_fill_style != XGL_SURF_FILL_STIPPLE &&
	    surf_fill_style != XGL_SURF_FILL_OPAQUE_STIPPLE &&
	    surf_fill_style != XGL_SURF_FILL_PATTERN &&
	    surf_fill_style != XGL_SURF_FILL_HOLLOW &&
	    surf_fill_style != XGL_SURF_FILL_EMPTY) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_SURF_FRONT_FILL_STYLE", NULL);
	    return;
	}
    }

    // TODO:   should we allow fill styles which mandate a pattern
    //         if surfFrontFaceAttr.fpat == NULL ?
    // paranoid error checking !!

    surfFrontFaceAttr.fill_style = surf_fill_style;
    updateTable->markSurfFrontFillStyleMask();
}

void XglContext::setSurfFrontFpat(XglRasterMem* surf_front_fpat)
{
    // TODO:     depth == 1 ?
    //           should we allow surf_front_fpat == NULL if
    //           surfFrontFillStyle doesn't a pattern ?
    // paranoid error checking !!

    if (exchange(surf_front_fpat, (XglObject**)&surfFrontFaceAttr.fpat)) {
        updateTable->markSurfFrontFpatMask();
    }
}

void XglContext::setSurfFrontFpatPosition(const Xgl_pt_i2d& var) 
{ 
    if (surfFrontFaceAttr.fpat_position.x == var.x &&
        surfFrontFaceAttr.fpat_position.y == var.y)
        return;

    surfFrontFaceAttr.fpat_position = var;
    updateTable->markSurfFrontFpatPositionMask();
}

void XglContext::setSurfInteriorRule(Xgl_interior_rule surf_interior_rule)
{
    if (surfInteriorRule == surf_interior_rule) 
        return;

    if (sysState->getErrorDetection()) {
        if (surf_interior_rule != XGL_NONZERO_WINDING_NUM &&
	    surf_interior_rule != XGL_EVEN_ODD) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_SURF_INTERIOR_RULE", NULL);
	    return;
	}
    }

    surfInteriorRule = surf_interior_rule;
    updateTable->markSurfInteriorRuleMask();
}

void XglContext::setThreshold(const Xgl_threshold& var) 
{
    Xgl_boolean changed = FALSE;

    // TODO: should we set threshold.xxx to 1 if var.xxx == 0 ???

    if (threshold.vectors != var.vectors  && var.vectors) {
        threshold.vectors = var.vectors;
        changed = TRUE;
    }
    if (threshold.circles != var.circles  && var.circles) {
        threshold.circles = var.circles;
        changed = TRUE;
    }
    if (threshold.polygons != var.polygons  && var.polygons) {
        threshold.polygons = var.polygons;
        changed = TRUE;
    }

    if (changed != FALSE) {
        // TODO: do we want 1 or 3 masks???
        updateTable->markThresholdMask();
    }
}

void XglContext::setViewModelDataType(Xgl_data_type data_type) 
{ 
    if (viewModelDataType == data_type) 
        return;

    if (sysState->getErrorDetection()) {
        if (data_type != XGL_DATA_INT &&
	    data_type != XGL_DATA_FLT) {

	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_VIEW_MODEL_DATA_TYPE", NULL);
	    return;
	}
    }

    viewModelDataType = data_type;
    updateTable->setViewGroupChanged(TRUE);
    viewCache->setViewModelDataType(data_type);
}

void XglContext::setViewTrans(XglTransform* view_trans)
{
    if (viewTrans == view_trans)
        return;

    if (sysState->getErrorDetection()) {
        // TODO: dimension consistent with object type ???
        if (view_trans == NULL) {
	    // TODO: pass the value instead of NULL as the second operand
	    XGLI_DI_ERROR(sysState, "di-102", getObjType(), 
			  "XGL_CTX_VIEW_TRANS", NULL);
            return;
	}
    }

    if (exchange(view_trans, (XglObject**)&viewTrans)) {
        updateTable->setViewGroupChanged(TRUE);
	viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_WC_TO_VDC);
    }
}


//
// The context is using many other Device Independent Objects
// to which changes it registered itself as interested.
// Therefore when a used object changes, it should call this
// function which mainly marks the relevant update table(s).
//
// Note: this receive() function is actually called from
// the XglContext3d::receive function as well as directly
// from objects used by an XglContext2d (which doesn't
// redefine receive(). It forwards the message to the 
// XglObject receive() function.
//

void XglContext::receive(XglObject* obj, const XglMsg& msg)
{
    switch (obj->getObjType()) {
    case XGL_CGM_DEV:
    case XGL_WIN_RAS:
        // TODO: Process device messages
        if (obj == device) {
            TRACE("******Gosh! My device changed !!!!*****");
            // TODO: mark the bits based on message, could be:
            // 1. Due to resize
            //        Triggers XGLI_VIEW_3D_INVALIDATE_DC_VIEWPORT
            // 2. Due to a change in the pixel mapping array or the Cmap
            //        Triggers realPlaneMask re-evalution
            // 3. Anything else (buffers, ...)
            realPlaneMask = planeMask & 
                            ((XglDevice*)obj)->getCmap()->getPlaneMaskMask();
	    updateTable->setViewGroupChanged(TRUE);
            updateTable->markDeviceMask();
	    viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_DC_VIEWPORT);
            updateTable->markPlaneMaskMask();
            

            // re-evaluate the number of buffer to render to based on
            // bufferAllocated and the context attribute XGL_CTX_RENDER_BUFFER
            if (((XglRasterWin*)device)->getBuffersAllocated() > 1) {
                realRenderBuffer |=
              renderBuffer & (XGL_RENDER_DRAW_BUFFER|XGL_RENDER_DISPLAY_BUFFER);
            }
            else {
                realRenderBuffer |= (renderBuffer & XGL_RENDER_DRAW_BUFFER);
                realRenderBuffer &= ~XGL_RENDER_DISPLAY_BUFFER;
            }
        }
        break;
    case XGL_LPAT:
        if( obj == edgePattern) {
            updateTable->markEdgePatternMask();
            edgeStrokeGroup->setPatternMask(edgePattern);
        }
        if( obj == linePattern) {
            updateTable->markLinePatternMask();
            // It is not neccessary to mark the line group of the
            // update table since we are already marking the lineStrokeGroup
            lineStrokeGroup->setPatternMask(linePattern);
        }
        break;
    case XGL_MARKER:
        if( obj == marker) {
            updateTable->markMarkerMask();
        }
        break;
    case XGL_MEM_RAS:
        if( obj == rasterFpat) {
            TRACE("******Gosh! My rasterFpat changed !!!!*****");
            updateTable->markRasterFpatMask();
        }
        if( obj == surfFrontFaceAttr.fpat) {
            TRACE("******Gosh! My surfFrontFaceAttr.fpat changed !!!!*****");
            updateTable->markSurfFrontFpatMask();
        }
        // TODO: Process device messages
        if (obj == device) {
            TRACE("******Gosh! My device changed !!!!*****");
            // TODO: We should optimize the action based on a more
            // precise message
            // 1. Due to resize
            // 2. Could be due to color map change
            // we should mark the bits based on message
	    updateTable->setViewGroupChanged(TRUE);
            updateTable->markDeviceMask();
	    viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_DC_VIEWPORT);
            realPlaneMask = planeMask & 
                            ((XglDevice*)obj)->getCmap()->getPlaneMaskMask();
            updateTable->markPlaneMaskMask();
        }
        break;
    case XGL_SFONT:
        if( obj == sfont0) {
            TRACE("******Gosh! My sfont0 changed !!!!*****");
            updateTable->markSfont0Mask();
        }
        if( obj == sfont1) {
            TRACE("******Gosh! My sfont1 changed !!!!*****");
            updateTable->markSfont1Mask();
        }
        if( obj == sfont2) {
            TRACE("******Gosh! My sfont2 changed !!!!*****");
            updateTable->markSfont2Mask();
        }
        if( obj == sfont3) {
            TRACE("******Gosh! My sfont3 changed !!!!*****");
            updateTable->markSfont3Mask();
        }
        break;
    case XGL_TRANS:
        if( obj == globalModelTrans) {
            updateTable->setViewGroupChanged(TRUE);
	    viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_GMC_TO_WC);
        }
        if( obj == localModelTrans) {
            updateTable->setViewGroupChanged(TRUE);
	    viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_MC_TO_GMC);
        }
        if( obj == viewTrans) {
            updateTable->setViewGroupChanged(TRUE);
	    viewCache->invalidateData(XGLI_VIEW_3D_INVALIDATE_WC_TO_VDC);
        }
        break;
    default:
        break;
    }

    // Forward to Parent class
    XglObject::receive(obj, msg);
}


//
//  XglContext::addPickToBuffer:
//	Device independent routine to add a pick hit to the pick buffer.
//

void XglContext::addPickToBuffer(Xgl_usgn32 pick_id1, Xgl_usgn32 pick_id2)
{
    Xgl_pick_info*	pi;

    //
    //  Ignore if this event is the same as the last one.
    //
    if (pickBuffer.num_events > 0) {

	Xgl_sgn32	last = pickBuffer.cur_event - 1;

	pi = &pickBuffer.buffer[last];
	if (pi->id1 == pick_id1 && pi->id2 == pick_id2)
	    return;
    }

    if (pickStyle == XGL_PICK_FIRST_N) {

	//
	//  If buffer is full, then ignore this event.
	//
	if (pickBuffer.cur_event == pickBufferSize)
	    return;

	pi = &pickBuffer.buffer[pickBuffer.cur_event];
	pi->id1 = pick_id1;
	pi->id2 = pick_id2;

	pickBuffer.num_events++;
	pickBuffer.cur_event++;
    } else {

	//
	//  In pick-last mode we wrap around if the buffer is full.
	//
	if (pickBuffer.cur_event == pickBufferSize)
	    pickBuffer.cur_event = 0;

	pi = &pickBuffer.buffer[pickBuffer.cur_event];
	pi->id1 = pick_id1;
	pi->id2 = pick_id2;

	pickBuffer.cur_event++;
	if (pickBuffer.num_events < pickBufferSize)
	    pickBuffer.num_events++;
    }
}
