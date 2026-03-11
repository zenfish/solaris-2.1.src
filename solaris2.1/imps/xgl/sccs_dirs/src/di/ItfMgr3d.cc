/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ItfMgr3d.cc 1.70	92/10/23 SMI"

//
// This file holds the XglItfMgr3d member functions. This file handles
// the switching between software and device pipelines at LI1 and LI2
// layers and  informing of the ctx changes to the pipelines through the
// update  tables.  This file also handles calling of the Device
// pipeline's LI3 functions.
//

#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/DpCtx3d.h"
#include "xgli/SwpCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/ViewGrp3dItf.h"
#include "xgli/Device.h"
#include "xgli/Drawable.h"
#include "xgli/utils.h"

// This is a macro here instead of an inline because the value returned
// is meaningful only if called within a WIN_LOCK() - don't want to
// make it an interface in case of misuse
#define WIN_NOT_EXPOSED()  (device->getDrawable()->getClipStat() != DRW_EXPOSED)

//
// TODO: Since Software pipeline does not have any
// cached info, we need not mark the swp's updatetable.
// 
// TODO: shadowItfMgr actually doesn't need to mark
//       swp's updatetable as it's the same as parent's
//
// TODO: Maybe we can have a global flag if anything
// changed in the context


//
// Each macro below marks a group in the update table
// Each primitive{LI1/LI2} depends on one or more of 
// these groups
//
//

#define XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(itf_mgr)                          \
    if (itf_mgr->generalVerNum != itf_mgr->ctxUdTable->getGeneralVersion()) {  \
        current_bits = itf_mgr->ctxUdTable->getGeneralGroup();                 \
        itf_mgr->dpUdTable->markGeneralGroup(current_bits);                    \
        itf_mgr->swpUdTable->markGeneralGroup(current_bits);                   \
        itf_mgr->generalVerNum = itf_mgr->ctxUdTable->getGeneralVersion();     \
        marked_udtable = TRUE;                                                 \
    }




#define XGLI_DI_3D_UPDATE_ARC_ATTRIBUTES(itf_mgr)                     \
    if (itf_mgr->arcVerNum != itf_mgr->ctxUdTable->getArcVersion()) { \
        current_bits = itf_mgr->ctxUdTable->getArcGroup();            \
        itf_mgr->dpUdTable->markArcGroup(current_bits);               \
        itf_mgr->swpUdTable->markArcGroup(current_bits);              \
        itf_mgr->arcVerNum = itf_mgr->ctxUdTable->getArcVersion();    \
        marked_udtable = TRUE;                                        \
    }


#define XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(itf_mgr)                        \
    if (itf_mgr->pickVerNum != itf_mgr->ctxUdTable->getPickVersion()) {   \
        current_bits = itf_mgr->ctxUdTable->getPickGroup();               \
        itf_mgr->dpUdTable->markPickGroup(current_bits);                  \
        itf_mgr->swpUdTable->markPickGroup(current_bits);                 \
        itf_mgr->pickVerNum = itf_mgr->ctxUdTable->getPickVersion();      \
        marked_udtable = TRUE;                                            \
    }

#define XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(itf_mgr)                         \
    if (itf_mgr->dcueVerNum != itf_mgr->ctxUdTable->getDepthCueVersion()) {\
        current_bits = itf_mgr->ctxUdTable->getDepthCueGroup();            \
        itf_mgr->dpUdTable->markDepthCueGroup(current_bits);               \
        itf_mgr->swpUdTable->markDepthCueGroup(current_bits);              \
        itf_mgr->dcueVerNum = itf_mgr->ctxUdTable->getDepthCueVersion();   \
        marked_udtable = TRUE;                                             \
    }

#define  XGLI_DI_3D_UPDATE_NURBS_SURF_ATTRIBUTES(itf_mgr)                     \
  if (itf_mgr->nurbsSurfVerNum != itf_mgr->ctxUdTable->getNurbsSurfVersion()){\
        current_bits = itf_mgr->ctxUdTable->getNurbsSurfGroup();              \
        itf_mgr->dpUdTable->markNurbsSurfGroup(current_bits);                 \
        itf_mgr->swpUdTable->markNurbsSurfGroup(current_bits);                \
        itf_mgr->nurbsSurfVerNum = itf_mgr->ctxUdTable->getNurbsSurfVersion();\
        marked_udtable = TRUE;                                                \
   }


#define XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(itf_mgr)                     \
if (itf_mgr->generalSurfVerNum !=itf_mgr->ctxUdTable->getSurfGeneralVersion()){\
    current_bits = itf_mgr->ctxUdTable->getSurfGeneralGroup();                 \
    itf_mgr->dpUdTable->markSurfGeneralGroup(current_bits);                    \
    itf_mgr->swpUdTable->markSurfGeneralGroup(current_bits);                   \
    itf_mgr->generalSurfVerNum = itf_mgr->ctxUdTable->getSurfGeneralVersion(); \
    marked_udtable = TRUE;                                                     \
 }

#define XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(itf_mgr)                        \
    if (itf_mgr->backSurfVerNum != itf_mgr->ctxUdTable->getSurfBackVersion()) {\
        current_bits = itf_mgr->ctxUdTable->getSurfBackGroup();                \
        itf_mgr->dpUdTable->markSurfBackGroup(current_bits);                   \
        itf_mgr->swpUdTable->markSurfBackGroup(current_bits);                  \
        itf_mgr->backSurfVerNum = itf_mgr->ctxUdTable->getSurfBackVersion();   \
        marked_udtable = TRUE;                                                 \
    }

#define XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(itf_mgr)                    \
if (itf_mgr->frontSurfVerNum != itf_mgr->ctxUdTable->getSurfFrontVersion()){\
        current_bits = itf_mgr->ctxUdTable->getSurfFrontGroup();            \
    itf_mgr->dpUdTable->markSurfFrontGroup(current_bits);                   \
    itf_mgr->swpUdTable->markSurfFrontGroup(current_bits);                  \
    itf_mgr->frontSurfVerNum = itf_mgr->ctxUdTable->getSurfFrontVersion();  \
        marked_udtable = TRUE;                                              \
    }

#define XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(itf_mgr)                    \
    if (itf_mgr->ctx->getSurfEdgeFlag()) {                                 \
        if (itf_mgr->edgeVerNum != itf_mgr->ctxUdTable->getEdgeVersion()) {\
            current_bits = itf_mgr->ctxUdTable->getEdgeGroup();            \
            itf_mgr->dpUdTable->markEdgeGroup(current_bits);               \
            itf_mgr->swpUdTable->markEdgeGroup(current_bits);              \
            itf_mgr->edgeVerNum = itf_mgr->ctxUdTable->getEdgeVersion();   \
            marked_udtable = TRUE;                                         \
        }                                                                  \
    }

#define XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(itf_mgr)               \
    if (itf_mgr->curvesVerNum != itf_mgr->ctxUdTable->getCurvesVersion()) {\
        current_bits = itf_mgr->ctxUdTable->getCurvesGroup();              \
        itf_mgr->dpUdTable->markCurvesGroup(current_bits);                 \
        itf_mgr->swpUdTable->markCurvesGroup(current_bits);                \
        itf_mgr->curvesVerNum = itf_mgr->ctxUdTable->getCurvesVersion();   \
        marked_udtable = TRUE;                                             \
    }

#define XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(itf_mgr)                     \
if (itf_mgr->nurbsCurveVerNum != itf_mgr->ctxUdTable->getNurbsCurveVersion()){ \
    current_bits = itf_mgr->ctxUdTable->getNurbsCurveGroup();                  \
    itf_mgr->dpUdTable->markNurbsCurveGroup(current_bits);                     \
    itf_mgr->swpUdTable->markNurbsCurveGroup(current_bits);                    \
    itf_mgr->nurbsCurveVerNum = itf_mgr->ctxUdTable->getNurbsCurveVersion();   \
    marked_udtable = TRUE;                                                     \
}

#define XGLI_DI_3D_UPDATE_RASTER_ATTRIBUTES(itf_mgr)                          \
    if (itf_mgr->rasterVerNum != itf_mgr->ctxUdTable->getRasterVersion()) {   \
        current_bits = itf_mgr->ctxUdTable->getRasterGroup();                 \
        itf_mgr->dpUdTable->markRasterGroup(current_bits);                    \
        itf_mgr->swpUdTable->markRasterGroup(current_bits);                   \
        itf_mgr->rasterVerNum = itf_mgr->ctxUdTable->getRasterVersion();      \
        marked_udtable = TRUE;                                                \
    }


#define XGLI_DI_3D_UPDATE_STEXT_ATTRIBUTES(itf_mgr)                        \
    if (itf_mgr->textVerNum != itf_mgr->ctxUdTable->getStextVersion()) {   \
        itf_mgr->textVerNum = itf_mgr->ctxUdTable->getStextVersion();      \
        current_bits = itf_mgr->ctxUdTable->getStextGroup();               \
        itf_mgr->dpUdTable->markStextGroup(current_bits);                  \
        itf_mgr->swpUdTable->markStextGroup(current_bits);                 \
        marked_udtable = TRUE;                                             \
    }

#define XGLI_DI_3D_UPDATE_ATEXT_ATTRIBUTES(itf_mgr)                        \
if (itf_mgr->atextVerNum != itf_mgr->ctxUdTable->getAnnotTextVersion()){   \
        itf_mgr->atextVerNum = itf_mgr->ctxUdTable->getAnnotTextVersion(); \
        current_bits = itf_mgr->ctxUdTable->getAnnotTextGroup();           \
        itf_mgr->dpUdTable->markAnnotTextGroup(current_bits);              \
        itf_mgr->swpUdTable->markAnnotTextGroup(current_bits);             \
        marked_udtable = TRUE;                                             \
    }


#define XGLI_DI_3D_UPDATE_MARKER_ATTRIBUTES(itf_mgr)                       \
    if (itf_mgr->markerVerNum != itf_mgr->ctxUdTable->getMarkerVersion()) {\
        itf_mgr->markerVerNum = itf_mgr->ctxUdTable->getMarkerVersion();   \
        current_bits = itf_mgr->ctxUdTable->getMarkerGroup();              \
        itf_mgr->dpUdTable->markMarkerGroup(current_bits);                 \
        itf_mgr->swpUdTable->markMarkerGroup(current_bits);                 \
        marked_udtable = TRUE;                                             \
    }                                                                       

//
// Multi Polyline is also called by stroke text after tesselation and
// potentially markers and other. So, it is necessary to maintain
// stroke groups in the Context and write the bits corresponding
// to the correct stroke group in the update table of the pipelines
//
// if line style is solid, the change in line pattern and alt color
// are not reported. Also, since line pattern is expensive, when changing
// from one stroke to another only if line pattern has changed is the
// bit set.

#define XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(itf_mgr)                  \
    if (itf_mgr->lastStrokeId == cur_stroke->getId()) {                    \
         if (cur_stroke->getVersionNumber() != itf_mgr->strokeVerNum) {    \
             itf_mgr->strokeVerNum = cur_stroke->getVersionNumber() ;      \
             stroke_bits = cur_stroke->getGroup();                         \
             if (cur_stroke->getStyle() == XGL_LINE_SOLID) {               \
                 stroke_bits &= ~(XGLI_LINE_PATTERN_MASK |                 \
                                  XGLI_LINE_ALT_COLOR_MASK);               \
             }                                                             \
             else {                                                        \
                 if (stroke_bits & XGLI_LINE_PATTERN_MASK) {               \
                     itf_mgr->cachedLinePattern = cur_stroke->getPattern();\
                 }                                                         \
             }                                                             \
         }                                                                 \
    }                                                                      \
    else {                                                                 \
       stroke_bits = Xgl_usgn32 (-1);                                      \
       if (cur_stroke->getStyle() != XGL_LINE_SOLID) {                     \
            if (itf_mgr->cachedLinePattern != cur_stroke->getPattern()) {  \
                itf_mgr->cachedLinePattern = cur_stroke->getPattern();     \
            }                                                              \
            else {                                                         \
                 stroke_bits = (stroke_bits & ~XGLI_LINE_PATTERN_MASK)     \
                                 | cur_stroke->getGroup();                 \
            }                                                              \
        }                                                                  \
        else {                                                             \
                 stroke_bits &= ~(XGLI_LINE_PATTERN_MASK |                 \
                                  XGLI_LINE_ALT_COLOR_MASK);               \
        }                                                                  \
                                                                           \
        itf_mgr->lastStrokeId = cur_stroke->getId();                       \
        itf_mgr->strokeVerNum = cur_stroke->getVersionNumber();            \
    }                                                                      \
    if (stroke_bits) {                                                     \
        itf_mgr->swpUdTable->markLineGroup(stroke_bits);                   \
        itf_mgr->dpUdTable->markLineGroup(stroke_bits);                    \
        marked_udtable = TRUE;                                             \
    }                                                                       
                                                                            

//
// Constructors
//

XglItfMgr3d::XglItfMgr3d(XglDevice*    device, 
                         XglContext3d* context,
                         XglDpCtx3d*   dp_ctx) 
            : XglInterfaceMgr(device)
{ 
    TRACE("XglItfMgr3d::XglItfMgr3d"); 
 
    ctx               = context; 
    swp               = context->getSwp(); 
    dp                = dp_ctx; 
    shadowItfMgr      = NULL;

    // Initialize the dp, swp and other update tables and
    // viewGrpItf
    ctxUdTable        = ctx->getUpdateTable();
    dpUdTable         = dp->getUpdateTable();
    swpUdTable        = swp->getUpdateTable();
    dpViewGrpItf      = dp->getViewGrpItf();
    swpViewGrpItf     = swp->getViewGrpItf();

    // Cached data for each group in the update table
    lastStrokeId      = XglStrokeGroup::XGLI_LINE;
    backSurfVerNum    = Xgl_usgn32 (0);
    dcueVerNum        = Xgl_usgn32 (0);
    edgeVerNum        = Xgl_usgn32 (0);
    frontSurfVerNum   = Xgl_usgn32 (0);
    generalVerNum     = Xgl_usgn32 (0);
    generalSurfVerNum = Xgl_usgn32 (0);
    pickVerNum        = Xgl_usgn32 (0);
    strokeVerNum      = Xgl_usgn32 (0);
    textVerNum        = Xgl_usgn32 (0);
    markerVerNum      = Xgl_usgn32 (0);
    curvesVerNum      = Xgl_usgn32 (0);
    nurbsCurveVerNum  = Xgl_usgn32 (0);
    nurbsSurfVerNum   = Xgl_usgn32 (0);
    rasterVerNum      = Xgl_usgn32 (0);
    atextVerNum       = Xgl_usgn32 (0);
    arcVerNum         = Xgl_usgn32 (0);

    cachedLinePattern = ctx->getLinePattern();

    // set pointers in dpCtx
    dp->setItfMgr(this);
} 

//
// Destructor
//

XglItfMgr3d::~XglItfMgr3d()
{
    TRACE("XglItfMgr3d::~XglItfMgr3d");

    // also delete attached dp_ctx
    // which would delete the udtable & viewGrpItf of dp
    XGLI_DELETE(dp);
}


//
//  Internal Functions at the LI1 level
//


//
// The logic of LIs is as follows:
//
//  Mark attribute groups relevant to the primitive
//  if atleast a group has been marked OR
//     if any view related attributes have changed  THEN
//     set dp's and swp's updateTable's updateTableChanged member data to TRUE
//  if sw_override   // Set when dp calls back itfMgr
//       if (sw pipeline primitive rendered is same as last primitive 
//                      succesfully rendered by sw pipeline)
//           set primChanged data in swp`s updateTable as FALSE
//       else
//           set primChanged data in swp's updateTable as TRUE
//       call the swp LI
//  else // sw_override is FALSE
//       if (sw pipeline primitive rendered is same as last primitive 
//                      succesfully rendered by sw pipeline)
//           set primChanged data in dp`s updateTable as FALSE
//       else
//           set primChanged data in dp's updateTable as TRUE
//       if (dp can accelerate the primitive) THEN
//           set the last successfully rendered prim by dp to this prim
//           set the last successfully rendered prim by swp as NONE (Note this
//                         is done only at LI1 - when DP is successful in LI1, //                            meaning swp was never called)
//       else // Dp  cannot accelerate the primitive
//           set the last successfully rendered prim thro' dp as NONE (Note:
//                        This is done only at LI1 to cover the case when at swp
//                        LI1 the whole prim is outside
//           if (sw pipeline primitive rendered is same as last primitive 
//                          succesfully rendered by sw pipeline)
//               set primChanged data in swp`s updateTable as FALSE
//           else
//               set primChanged data in swp's updateTable as TRUE
//           call the swp LI
//           set the swp's successfully rendered prim as this prim.
//

//
//  dpPrevPrim keeps track of the primitive and layer successfully rendered
//  through dp
//  SwpPrevPrim keeps track of the primitive and layer successfully rendered
//  through swp
//  The 2 member data are set during each call. 
//  If there is case when for a LI
//  call dp is never called(e.g. when dp cannot accelerate at LI1 and calls swp
//  which never calls li2 since all the points are outside), dpPrevPrim is set
//  to NONE.
//  The same is TRUE with swp, if for a LI call swp is never called (e.g. when
//  dp accelerates at LI1, swp is never called), swpPrevPrim is set to NONE
//
int XglItfMgr3d::li1NewFrame(Xgl_boolean sw_override,
                             Xgl_boolean do_retained)
{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Mark the relevant Update table groups
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)

    // If Update table has been touched then 
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag(); 
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) 
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag(); 
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }
            
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_CONTEXT_NEW_FRAME);
        status = swp->li1NewFrame();
        swpPrevPrim = XGLI_3D_LI1_CONTEXT_NEW_FRAME;
    }
    else { 
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_CONTEXT_NEW_FRAME);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1NewFrame()) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1NewFrame();
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_CONTEXT_NEW_FRAME;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim!=XGLI_3D_LI1_CONTEXT_NEW_FRAME);
                status = swp->li1NewFrame(TRUE);
                swpPrevPrim = XGLI_3D_LI1_CONTEXT_NEW_FRAME;
            }
        }
        else {
            if (status = dp->li1NewFrame()) {
                dpPrevPrim = XGLI_3D_LI1_CONTEXT_NEW_FRAME;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim!=XGLI_3D_LI1_CONTEXT_NEW_FRAME);
                status = swp->li1NewFrame();
                swpPrevPrim = XGLI_3D_LI1_CONTEXT_NEW_FRAME;
            }
        }
    }

    return (status);
}

int XglItfMgr3d::li1Accumulate(Xgl_bounds_i2d* rect,
                               Xgl_pt_i2d*     pos,
			       float           src_wt,
                               float           dst_wt,
                               Xgl_buffer_sel  copy_buf,
                               Xgl_boolean     sw_override,
                               Xgl_boolean     do_retained)

{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)

            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
    }



    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_ACCUMULATE);
        status = swp->li1Accumulate(rect, pos, src_wt, dst_wt, copy_buf);
        swpPrevPrim = XGLI_3D_LI1_ACCUMULATE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_ACCUMULATE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1Accumulate(rect, pos, src_wt, dst_wt, copy_buf)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1Accumulate(rect, pos, src_wt, dst_wt,
                                                copy_buf);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_ACCUMULATE;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_ACCUMULATE);
                status = swp->li1Accumulate(rect, pos, src_wt, dst_wt, copy_buf, TRUE);
                swpPrevPrim = XGLI_3D_LI1_ACCUMULATE;
            }
        }
        else {
            if (status = dp->li1Accumulate(rect, pos, src_wt, dst_wt, copy_buf)) {
                dpPrevPrim = XGLI_3D_LI1_ACCUMULATE;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_ACCUMULATE);
                status = swp->li1Accumulate(rect, pos, src_wt, dst_wt,copy_buf);
                swpPrevPrim = XGLI_3D_LI1_ACCUMULATE;
            }
        }
    }

    return status;


}



int XglItfMgr3d::li1ClearAccumulation(Xgl_color*    color,
                              Xgl_boolean    sw_override, 
                              Xgl_boolean    do_retained)
{
    int                status = 0;


    // Mark the relevant Update table groups
    // No groups to mark

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_CLEAR_ACCUMULATION);
        status = swp->li1ClearAccumulation(color);
        swpPrevPrim = XGLI_3D_LI1_CLEAR_ACCUMULATION;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_CLEAR_ACCUMULATION);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1ClearAccumulation(color)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1ClearAccumulation(color);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_CLEAR_ACCUMULATION;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_CLEAR_ACCUMULATION);
                status = swp->li1ClearAccumulation(color, TRUE);
                swpPrevPrim = XGLI_3D_LI1_CLEAR_ACCUMULATION;
            }
        }
        else {
            if (status = dp->li1ClearAccumulation(color)) {
                dpPrevPrim = XGLI_3D_LI1_CLEAR_ACCUMULATION;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_CLEAR_ACCUMULATION);
                status = swp->li1ClearAccumulation(color);
                swpPrevPrim = XGLI_3D_LI1_CLEAR_ACCUMULATION;
            }
        }
    }

    return status;
}


int XglItfMgr3d::li1CopyBuffer(Xgl_bounds_i2d* rect,
                               Xgl_pt_i2d*     pos,
                               XglRaster*      ras,
                               Xgl_boolean     sw_override,
                               Xgl_boolean     do_retained)
{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Mark the relevant Update table groups
    XGLI_DI_3D_UPDATE_RASTER_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)

    // If Update table has been touched then 
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            XGLI_DI_3D_UPDATE_RASTER_ATTRIBUTES(shadowItfMgr)
            XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
            XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)

            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearRasterGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_COPY_BUFFER);
        status = swp->li1CopyBuffer(rect, pos, ras);
        swpPrevPrim = XGLI_3D_LI1_COPY_BUFFER;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_COPY_BUFFER);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1CopyBuffer(rect, pos, ras)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1CopyBuffer(rect, pos, ras);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_COPY_BUFFER;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_COPY_BUFFER);
                status = swp->li1CopyBuffer(rect, pos, ras, TRUE);
                swpPrevPrim = XGLI_3D_LI1_COPY_BUFFER;
            }
        }
        else {
            if (status = dp->li1CopyBuffer(rect, pos, ras)) {
                dpPrevPrim = XGLI_3D_LI1_COPY_BUFFER;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_COPY_BUFFER);
                status = swp->li1CopyBuffer(rect, pos, ras);
                swpPrevPrim = XGLI_3D_LI1_COPY_BUFFER;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1GetPixel(Xgl_pt_i2d*  position,
                             Xgl_color*   color,
                             Xgl_boolean* obscured,
                             Xgl_boolean  sw_override,
                             Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // TODO: enable this when Cmap/PixelMapping changes
    //       are in GENERAL_ATTRIBUTES(this)
    //XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    // Note: nothing is needed for the Z-buffer read back

    // If Update table has been touched then 
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            // TODO: enable this when Cmap/PixelMapping changes
            //       are in GENERAL_ATTRIBUTES(shadowItfMgr)
            //XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
            // Note: nothing is needed for the Z-buffer read back
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        // TODO: enable this when Cmap/PixelMapping changes
        // ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_GET_PIXEL);
        status = swp->li1GetPixel(position, color, obscured);
        swpPrevPrim = XGLI_3D_LI1_GET_PIXEL;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_GET_PIXEL);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1GetPixel(position, color, obscured)) {
                if (*obscured && shadowItfMgr) { // WIN_NOT_EXPOSED() must be true
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1GetPixel(position, color, obscured);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_GET_PIXEL;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_GET_PIXEL);
                status = swp->li1GetPixel(position, color, obscured, TRUE);
                swpPrevPrim = XGLI_3D_LI1_GET_PIXEL;
            }
        }
        else {
            if (status = dp->li1GetPixel(position, color, obscured)) {
                dpPrevPrim = XGLI_3D_LI1_GET_PIXEL;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_GET_PIXEL);
                status = swp->li1GetPixel(position, color, obscured);
                swpPrevPrim = XGLI_3D_LI1_GET_PIXEL;
            }
       }
    }

    return status;
}

int XglItfMgr3d::li1Image(Xgl_pt_f3d*     pos,
                          Xgl_bounds_i2d* rect,
                          XglRaster*      ras,
                          Xgl_boolean     sw_override,
                          Xgl_boolean     do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;

    // Marking of the Update table relevant to li1Image
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        // Marking of the ViewGroup
        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_IMAGE);
        status = swp->li1Image(pos, rect, ras);
        swpPrevPrim = XGLI_3D_LI1_IMAGE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_IMAGE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1Image(pos, rect, ras)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1Image(pos, rect, ras);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_IMAGE;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_IMAGE);
                status = swp->li1Image(pos, rect, ras, TRUE);
                swpPrevPrim = XGLI_3D_LI1_IMAGE;
            }
        }
        else {
            if (status = dp->li1Image(pos, rect, ras)) {
               dpPrevPrim = XGLI_3D_LI1_IMAGE;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_IMAGE);
                status = swp->li1Image(pos, rect, ras);
                swpPrevPrim = XGLI_3D_LI1_IMAGE;
            }
        }
    }   
 
    return(status);
}

int XglItfMgr3d::li1SetMultiPixel(Xgl_usgn32   count,
                                  Xgl_pt_i2d*  pos,
                                  Xgl_color*   colors,
                                  Xgl_boolean  sw_override,
                                  Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Marking of the Update table relevant to li1SetMultiPixel
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_MULTI_PIXEL);
        status = swp->li1SetMultiPixel(count, pos, colors);
        swpPrevPrim = XGLI_3D_LI1_SET_MULTI_PIXEL;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_SET_MULTI_PIXEL);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1SetMultiPixel(count, pos, colors)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1SetMultiPixel(count, pos, colors);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_SET_MULTI_PIXEL;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_MULTI_PIXEL);
                status = swp->li1SetMultiPixel(count, pos, colors, TRUE);
                swpPrevPrim = XGLI_3D_LI1_SET_MULTI_PIXEL;
            }
        }
        else {
            if (status = dp->li1SetMultiPixel(count, pos, colors)) {
                dpPrevPrim = XGLI_3D_LI1_SET_MULTI_PIXEL;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_MULTI_PIXEL);
                status = swp->li1SetMultiPixel(count, pos, colors);
                swpPrevPrim = XGLI_3D_LI1_SET_MULTI_PIXEL;
            }
       }
    }

    return status;
}

int XglItfMgr3d::li1SetPixel(Xgl_pt_i2d*  pos,
                             Xgl_color*   color,
                             Xgl_boolean  sw_override,
                             Xgl_boolean  do_retained)
{
    // TODO: what do we need to mark exactly in li1SetPixel

    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Marking of the Update table relevant to li1SetMultiPixel
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_PIXEL);
        status = swp->li1SetPixel(pos, color);
        swpPrevPrim = XGLI_3D_LI1_SET_PIXEL;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_SET_PIXEL);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1SetPixel(pos, color)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1SetPixel(pos, color);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_SET_PIXEL;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_PIXEL);
                status = swp->li1SetPixel(pos, color, TRUE);
                swpPrevPrim = XGLI_3D_LI1_SET_PIXEL;
            }
        }
        else {
            if (status = dp->li1SetPixel(pos, color)) {
                dpPrevPrim = XGLI_3D_LI1_SET_PIXEL;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_PIXEL);
                status = swp->li1SetPixel(pos, color);
                swpPrevPrim = XGLI_3D_LI1_SET_PIXEL;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1SetPixelRow(Xgl_usgn32 stcol,
                               Xgl_usgn32  row,
                               Xgl_usgn32  count,
                               Xgl_color*  colors,
                               Xgl_boolean sw_override,
                               Xgl_boolean do_retained)
{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Marking of the Update table relevant to li1SetMultiPixel
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_PIXEL_ROW);
        status = swp->li1SetPixelRow(stcol, row, count, colors);
        swpPrevPrim = XGLI_3D_LI1_SET_PIXEL_ROW;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_SET_PIXEL_ROW);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1SetPixelRow(stcol, row, count, colors)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1SetPixelRow(stcol, row, count, colors);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_SET_PIXEL_ROW;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_PIXEL_ROW);
                status = swp->li1SetPixelRow(stcol, row, count, colors, TRUE);
                swpPrevPrim = XGLI_3D_LI1_SET_PIXEL_ROW;
            }
        }
        else {
            if (status = dp->li1SetPixelRow(stcol, row, count, colors)) {
                dpPrevPrim = XGLI_3D_LI1_SET_PIXEL_ROW;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_SET_PIXEL_ROW);
                status = swp->li1SetPixelRow(stcol, row, count, colors);
                swpPrevPrim = XGLI_3D_LI1_SET_PIXEL_ROW;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1AnnotationText(void* str,
                                   Xgl_pt_f3d* pos,
                                   Xgl_pt_f3d* dir,
                                   Xgl_boolean sw_override,
                                   Xgl_boolean do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;

    TRACE("XglItfMgr3d::li1AnnotationText");

    // Mark the update table entries relevant to annotation text
    XGLI_DI_3D_UPDATE_STEXT_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_ATEXT_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        // Marking of the ViewGroup if relevant to li1AnnotationText
        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_STEXT_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_ATEXT_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearStextGroup(Xgl_usgn32(-1));
        ctxUdTable->clearAnnotTextGroup(Xgl_usgn32(-1));
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_ANNOTATION_TEXT);
        status = swp->li1AnnotationText(str, pos, dir);
        swpPrevPrim = XGLI_3D_LI1_ANNOTATION_TEXT;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_ANNOTATION_TEXT);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here
            if (status = dp->li1AnnotationText(str, pos, dir)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1AnnotationText(str, pos, dir);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_ANNOTATION_TEXT;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_ANNOTATION_TEXT);
                status = swp->li1AnnotationText(str, pos, dir, TRUE);
                swpPrevPrim = XGLI_3D_LI1_ANNOTATION_TEXT;
            }
        }
        else {
            if (status = dp->li1AnnotationText(str, pos, dir)) {
               dpPrevPrim = XGLI_3D_LI1_ANNOTATION_TEXT;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_ANNOTATION_TEXT);
                status = swp->li1AnnotationText(str, pos, dir);
                swpPrevPrim = XGLI_3D_LI1_ANNOTATION_TEXT;
            }
        }
    }  
  
    return(status);
}

int XglItfMgr3d::li1MultiArc(XglConicData3d* conic_data,
                             Xgl_boolean     sw_override,
                             Xgl_boolean     do_retained)
{
    TRACE("XglItfMgr3d::li1MultiArc");

    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;
    Xgl_usgn32         stroke_bits = 0;
    XglStrokeGroup3d* cur_stroke;

    // Marking of the Update table relevant to li1MultiArc
    if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
        //
        // Line attrs need to be marked in the lineGroup of
        // the dp`s and swp`s updateTable
        //
        ctx->assignCurStrokeAsLine();
        cur_stroke = ctx->getContextStroke();
        XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(this)
    }
    else {
        XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
        XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
        XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
        XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    }
    XGLI_DI_3D_UPDATE_ARC_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
                    XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(shadowItfMgr)
                }
                else {
                    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                }
                XGLI_DI_3D_UPDATE_ARC_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(shadowItfMgr)
            }
           
            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
            cur_stroke->clearGroup(stroke_bits);                     
        }
        else {
            ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
            ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
            ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
            ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        }

        ctxUdTable->clearArcGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearCurvesGroup(Xgl_usgn32(-1));
        ctxUdTable->clearNurbsCurveGroup(Xgl_usgn32(-1));
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_ARC);
        status = swp->li1MultiArc(conic_data);
        swpPrevPrim = XGLI_3D_LI1_MULTI_ARC;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTI_ARC);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiArc(conic_data)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiArc(conic_data);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTI_ARC;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_ARC);
                status = swp->li1MultiArc(conic_data, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTI_ARC;
            }
        }
        else {
            if (status = dp->li1MultiArc(conic_data)) {
                dpPrevPrim = XGLI_3D_LI1_MULTI_ARC;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_ARC);
                status = swp->li1MultiArc(conic_data);
                swpPrevPrim = XGLI_3D_LI1_MULTI_ARC;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1MultiCircle(XglConicData3d* circ_data,
                                Xgl_boolean     sw_override,
                                Xgl_boolean     do_retained)
{
    TRACE("XglItfMgr3d::li1MultiCircle");

    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Marking of the Update table relevant to li1MultiCircle
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(this)


    // If Update table has been touched then
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearCurvesGroup(Xgl_usgn32(-1));
        ctxUdTable->clearNurbsCurveGroup(Xgl_usgn32(-1));
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_CIRCLE);
        status = swp->li1MultiCircle(circ_data);
        swpPrevPrim = XGLI_3D_LI1_MULTI_CIRCLE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTI_CIRCLE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiCircle(circ_data)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiCircle(circ_data);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTI_CIRCLE;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_CIRCLE);
                status = swp->li1MultiCircle(circ_data, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTI_CIRCLE;
            }
        }
        else {
            if (status = dp->li1MultiCircle(circ_data)) {
                dpPrevPrim = XGLI_3D_LI1_MULTI_CIRCLE;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_CIRCLE);
                status = swp->li1MultiCircle(circ_data);
                swpPrevPrim = XGLI_3D_LI1_MULTI_CIRCLE;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1MultiEllipticalArc(XglConicData3d* ell_data,
                                       Xgl_boolean     sw_override,
                                       Xgl_boolean     do_retained)
{
    TRACE("XglItfMgr3d::li1MultiEllipticalArc");

    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;
    Xgl_usgn32         stroke_bits = 0;
    XglStrokeGroup3d*  cur_stroke;

    // Marking of the Update table relevant to li1MultiEllipticalArc
    if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
        //
        // Line attrs need to be marked in the lineGroup of
        // the dp`s and swp`s updateTable
        //
        ctx->assignCurStrokeAsLine();
        cur_stroke = ctx->getContextStroke();
        XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(this)
    }
    else {
        XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
        XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
        XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
        XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    }
    XGLI_DI_3D_UPDATE_ARC_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
                    XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(shadowItfMgr)
                }
                else {
                    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                }
                XGLI_DI_3D_UPDATE_ARC_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

  
        if (ctx->getArcFillStyle() == XGL_ARC_OPEN) {
            cur_stroke->clearGroup(stroke_bits);                     
        }
        else {
            ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
            ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
            ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
            ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        }
        ctxUdTable->clearArcGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearCurvesGroup(Xgl_usgn32(-1));
        ctxUdTable->clearNurbsCurveGroup(Xgl_usgn32(-1));
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC);
        status = swp->li1MultiEllipticalArc(ell_data);
        swpPrevPrim = XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiEllipticalArc(ell_data)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiEllipticalArc(ell_data);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC);
                status = swp->li1MultiEllipticalArc(ell_data, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC;
            }
        }
        else {
            if (status = dp->li1MultiEllipticalArc(ell_data)) {
                dpPrevPrim = XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC);
                status = swp->li1MultiEllipticalArc(ell_data);
                swpPrevPrim = XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1MultiMarker(XglPrimData* pd,
                                Xgl_boolean  sw_override,
                                Xgl_boolean  do_retained)
{
    TRACE("XglItfMgr3d::li1MultiMarker");

    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;
 
    // Mark the update table entries relevant to multimarker
    XGLI_DI_3D_UPDATE_MARKER_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_MARKER_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }
 
        ctxUdTable->clearMarkerGroup(Xgl_usgn32(-1));
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTIMARKER);
        status = swp->li1MultiMarker(pd);
        swpPrevPrim = XGLI_3D_LI1_MULTIMARKER;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTIMARKER);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiMarker(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiMarker(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTIMARKER;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTIMARKER);
                status = swp->li1MultiMarker(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTIMARKER;
            }
        }
        else {
            if (status = dp->li1MultiMarker(pd)) {
                dpPrevPrim = XGLI_3D_LI1_MULTIMARKER;
                swpPrevPrim = XGLI_3D_LI_NONE;
		dpUdTable->setPrimChanged(FALSE);
			    //in case of shortcut next prim
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTIMARKER);
                status = swp->li1MultiMarker(pd);
                swpPrevPrim = XGLI_3D_LI1_MULTIMARKER;
		ctx->setShortcutProhibited(1);	//force no shortcut next time;
            }
        }
    }

    return (status);
}

int XglItfMgr3d::li1MultiPolyline(XglPrimData* pd,
                                  Xgl_boolean  sw_override,
                                  Xgl_boolean  do_retained) 
{
    TRACE("XglItfMgr3d::li1MultiPolyline");

    int               status = 0;
    Xgl_usgn32        current_bits = 0;
    Xgl_usgn32        stroke_bits = 0;
    XglStrokeGroup3d* cur_stroke = ctx->getContextStroke();
    Xgl_boolean       marked_udtable = FALSE;                              

    // Mark the update table entries relevant to multipolyline
    XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(this)  
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(shadowItfMgr)  
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        cur_stroke->clearGroup(stroke_bits);                     
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_POLYLINE);
        status = swp->li1MultiPolyline(pd);
        swpPrevPrim = XGLI_3D_LI1_MULTI_POLYLINE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTI_POLYLINE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiPolyline(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiPolyline(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTI_POLYLINE;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock before punting to swp

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_POLYLINE);
                status = swp->li1MultiPolyline(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTI_POLYLINE;
            }
        }
        else {
            if (status = dp->li1MultiPolyline(pd)) {
               dpPrevPrim = XGLI_3D_LI1_MULTI_POLYLINE;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
		dpUdTable->setPrimChanged(FALSE);
			    //in case of shortcut next prim
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_POLYLINE);
                status = swp->li1MultiPolyline(pd);
                swpPrevPrim = XGLI_3D_LI1_MULTI_POLYLINE;
		ctx->setShortcutProhibited(1);	//force no shortcut next time;
            }
        }
    }

    return(status);
}

int XglItfMgr3d::li1MultiRectangle(XglRectData3d* rect_data,
                                   Xgl_boolean    sw_override,
                                   Xgl_boolean    do_retained)
{
    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    TRACE("XglItfMgr2d::li1MultiRectangle");

    // Marking of the Update table relevant to li1MultiRectangle
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_RECTANGLE);
        status = swp->li1MultiRectangle(rect_data);
        swpPrevPrim = XGLI_3D_LI1_MULTI_RECTANGLE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTI_RECTANGLE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiRectangle(rect_data)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiRectangle(rect_data);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTI_RECTANGLE;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_RECTANGLE);
                status = swp->li1MultiRectangle(rect_data, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTI_RECTANGLE;
            }
        }
        else {
            if (status = dp->li1MultiRectangle(rect_data)) {
                dpPrevPrim = XGLI_3D_LI1_MULTI_RECTANGLE;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_MULTI_RECTANGLE);
                status = swp->li1MultiRectangle(rect_data);
                swpPrevPrim = XGLI_3D_LI1_MULTI_RECTANGLE;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1MultiSimplePolygon(XglPrimData* pd,
                                       Xgl_boolean  sw_override,
                                       Xgl_boolean  do_retained)
{
    TRACE("XglItfMgr3d::li1MultiSimplePolygon");

    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              
 
    // Mark the update table entries relevant to li1MultiSimplePolygon
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
               XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim!= XGLI_3D_LI1_MULTI_SIMPLE_POLYGON);
        status = swp->li1MultiSimplePolygon(pd);
        swpPrevPrim = XGLI_3D_LI1_MULTI_SIMPLE_POLYGON;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_MULTI_SIMPLE_POLYGON);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1MultiSimplePolygon(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1MultiSimplePolygon(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_MULTI_SIMPLE_POLYGON;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim !=
                                            XGLI_3D_LI1_MULTI_SIMPLE_POLYGON);
                status = swp->li1MultiSimplePolygon(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_MULTI_SIMPLE_POLYGON;
            }
        }
        else {
            if (status = dp->li1MultiSimplePolygon(pd)) {
                dpPrevPrim = XGLI_3D_LI1_MULTI_SIMPLE_POLYGON;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
		dpUdTable->setPrimChanged(FALSE);
			    //in case of shortcut next prim
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim !=
                                            XGLI_3D_LI1_MULTI_SIMPLE_POLYGON);
                status = swp->li1MultiSimplePolygon(pd);
                swpPrevPrim = XGLI_3D_LI1_MULTI_SIMPLE_POLYGON;
		ctx->setShortcutProhibited(1);	//force no shortcut next time;
            }
        }
    }

    return (status);
}

int XglItfMgr3d::li1NurbsCurve(XglNurbsCurveData* cd,
			       void*		  gcache,
                               Xgl_boolean        sw_override,
                               Xgl_boolean        do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_usgn32         stroke_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li1NurbsCurve");

    // Since the line attrs are used in Nurbs, make sure we mark
    // the line attrs in the lineGroup of the updateTable.
    ctx->assignCurStrokeAsLine();
    XglStrokeGroup3d*  cur_stroke = ctx->getContextStroke();

    // Mark the update table entries relevant to li1NurbsCurve
    XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_NURBS_CURVES_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        cur_stroke->clearGroup(stroke_bits);                     
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearCurvesGroup(Xgl_usgn32(-1));
        ctxUdTable->clearNurbsCurveGroup(Xgl_usgn32(-1));
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_NURBS_CURVE);
        status = swp->li1NurbsCurve(cd, gcache);
        swpPrevPrim = XGLI_3D_LI1_NURBS_CURVE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_NURBS_CURVE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1NurbsCurve(cd, gcache)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1NurbsCurve(cd, gcache);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_NURBS_CURVE;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_NURBS_CURVE);
                status = swp->li1NurbsCurve(cd, gcache, TRUE);
                swpPrevPrim = XGLI_3D_LI1_NURBS_CURVE;
            }
        }
        else {
            if (status = dp->li1NurbsCurve(cd, gcache)) {
               dpPrevPrim = XGLI_3D_LI1_NURBS_CURVE;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_NURBS_CURVE);
                status = swp->li1NurbsCurve(cd, gcache);
                swpPrevPrim = XGLI_3D_LI1_NURBS_CURVE;
            }
        }
    }

    return(status);
}

int XglItfMgr3d::li1NurbsSurf(XglNurbsSurfData* sd,
			      void*		gcache,		
                              Xgl_boolean       sw_override,
                              Xgl_boolean       do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              
 
    TRACE("XglItfMgr3d::li1BsplineSurface");
 
    // Mark the update table entries relevant to li1NurbsSurf
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)
 
    // Update the general curves attributes
    XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(this)

    // update the nurbs surf related attributes
    XGLI_DI_3D_UPDATE_NURBS_SURF_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_CURVES_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_NURBS_SURF_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
        ctxUdTable->clearNurbsSurfGroup(Xgl_usgn32(-1));             
        ctxUdTable->clearCurvesGroup(Xgl_usgn32(-1));
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_NURBS_SURF);
        status = swp->li1NurbsSurf(sd, gcache);
        swpPrevPrim = XGLI_3D_LI1_NURBS_SURF;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_NURBS_SURF);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1NurbsSurf(sd, gcache)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1NurbsSurf(sd, gcache);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_NURBS_SURF;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_NURBS_SURF);
                status = swp->li1NurbsSurf(sd, gcache, TRUE);
                swpPrevPrim = XGLI_3D_LI1_NURBS_SURF;
            }
        }
        else {
            if (status = dp->li1NurbsSurf(sd, gcache)) {
               dpPrevPrim = XGLI_3D_LI1_NURBS_SURF;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_NURBS_SURF);
                status = swp->li1NurbsSurf(sd, gcache);
                swpPrevPrim = XGLI_3D_LI1_NURBS_SURF;
            }
        }
    }

    return(status);
}

int XglItfMgr3d::li1Polygon(XglPrimData* pd,
                            Xgl_boolean  sw_override,
                            Xgl_boolean  do_retained)
{
    TRACE("XglItfMgr3d::li1Polygon");

    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              
 
    // Mark the update table entries relevant to li1Polygon
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim!= XGLI_3D_LI1_POLYGON);
        status = swp->li1Polygon(pd);
        swpPrevPrim = XGLI_3D_LI1_POLYGON;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_POLYGON);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1Polygon(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1Polygon(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_POLYGON;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_POLYGON);
                status = swp->li1Polygon(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_POLYGON;
            }
        }
        else {
            if (status = dp->li1Polygon(pd)) {
               dpPrevPrim = XGLI_3D_LI1_POLYGON;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_POLYGON);
                status = swp->li1Polygon(pd);
                swpPrevPrim = XGLI_3D_LI1_POLYGON;
            }
        }
    }

    return (status);
}

int XglItfMgr3d::li1QuadrilateralMesh(Xgl_usgn32   row_dim,
                                      Xgl_usgn32   col_dim,
                                      XglPrimData* pd,
                                      Xgl_boolean  sw_override,
                                      Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li1QuadrilateralMesh");

    // Mark the update table entries relevant to li1QuadrilateralMesh
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim!= XGLI_3D_LI1_QUADRILATERAL_MESH);
        status = swp->li1QuadrilateralMesh(row_dim, col_dim, pd);
        swpPrevPrim = XGLI_3D_LI1_QUADRILATERAL_MESH;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_QUADRILATERAL_MESH);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1QuadrilateralMesh(row_dim, col_dim, pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1QuadrilateralMesh(row_dim, col_dim, pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_QUADRILATERAL_MESH;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim !=
                                               XGLI_3D_LI1_QUADRILATERAL_MESH);
                status = swp->li1QuadrilateralMesh(row_dim, col_dim, pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_QUADRILATERAL_MESH;
            }
        }
        else {
            if (status = dp->li1QuadrilateralMesh(row_dim, col_dim, pd)) {
                dpPrevPrim = XGLI_3D_LI1_QUADRILATERAL_MESH;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim !=
                                               XGLI_3D_LI1_QUADRILATERAL_MESH);
                status = swp->li1QuadrilateralMesh(row_dim, col_dim, pd);
                swpPrevPrim = XGLI_3D_LI1_QUADRILATERAL_MESH;
            }
        }
    }

    return(status);
}

int XglItfMgr3d::li1StrokeText(void*       str,
                               Xgl_pt_f3d* pos,
                               Xgl_pt_f3d* dir,
                               Xgl_boolean sw_override,
                               Xgl_boolean do_retained) 
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li1StrokeText");

    // Mark the update table entries relevant to stroke text
    XGLI_DI_3D_UPDATE_STEXT_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();                          
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
               XGLI_DI_3D_UPDATE_STEXT_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearStextGroup(Xgl_usgn32(-1));
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_STROKE_TEXT);
        status = swp->li1StrokeText(str, pos, dir);
        swpPrevPrim = XGLI_3D_LI1_STROKE_TEXT;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_STROKE_TEXT);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1StrokeText(str, pos, dir)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1StrokeText(str, pos, dir);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_STROKE_TEXT;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_STROKE_TEXT);
                status = swp->li1StrokeText(str, pos, dir, TRUE);
                swpPrevPrim = XGLI_3D_LI1_STROKE_TEXT;
            }
        }
        else {
            if (status = dp->li1StrokeText(str, pos, dir)) {
               dpPrevPrim = XGLI_3D_LI1_STROKE_TEXT;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_STROKE_TEXT);
                status = swp->li1StrokeText(str, pos, dir);
                swpPrevPrim = XGLI_3D_LI1_STROKE_TEXT;
            }
        }
    }

    return(status);
}

// TODO: li1TriangleList is not defined completely yet!
int XglItfMgr3d::li1TriangleList(XglPrimData* pd,
                                 Xgl_boolean  sw_override,
                                 Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li1TriangleList");

    // Mark the update table entries relevant to li1TriangleList
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_TRIANGLE_LIST);
        status = swp->li1TriangleList(pd);
        swpPrevPrim = XGLI_3D_LI1_TRIANGLE_LIST;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_TRIANGLE_LIST);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1TriangleList(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1TriangleList(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_TRIANGLE_LIST;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_TRIANGLE_LIST);
                status = swp->li1TriangleList(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_TRIANGLE_LIST;
           }
        }
        else {
            if (status = dp->li1TriangleList(pd)) {
                dpPrevPrim = XGLI_3D_LI1_TRIANGLE_LIST;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_TRIANGLE_LIST);
                status = swp->li1TriangleList(pd);
                swpPrevPrim = XGLI_3D_LI1_TRIANGLE_LIST;
           }
        }
    }

    return(status);
}

int XglItfMgr3d::li1TriangleStrip(XglPrimData* pd,
                                  Xgl_boolean  sw_override,
                                  Xgl_boolean  do_retained) 
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li1TriangleStrip");

    // Mark the update table entries relevant to li1TriangleStrip
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)


    // If any update table groups or if viewcache has been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }
 
        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_TRIANGLE_STRIP);
        status = swp->li1TriangleStrip(pd);
        swpPrevPrim = XGLI_3D_LI1_TRIANGLE_STRIP;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_TRIANGLE_STRIP);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1TriangleStrip(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1TriangleStrip(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_TRIANGLE_STRIP;
                swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_TRIANGLE_STRIP);
                status = swp->li1TriangleStrip(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI1_TRIANGLE_STRIP;
            }
        }
        else {
            if (status = dp->li1TriangleStrip(pd)) {
               dpPrevPrim = XGLI_3D_LI1_TRIANGLE_STRIP;
               swpPrevPrim = XGLI_3D_LI_NONE;  // Needs to be done only at LI level
	       dpUdTable->setPrimChanged(FALSE);
			    //in case of shortcut next prim
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_TRIANGLE_STRIP);
                status = swp->li1TriangleStrip(pd);
                swpPrevPrim = XGLI_3D_LI1_TRIANGLE_STRIP;
		ctx->setShortcutProhibited(1);	//force no shortcut next time;
            }
        }
    }

    return(status);
}

int XglItfMgr3d::li1Flush(Xgl_usgn32  flush_action,
                          Xgl_boolean sw_override,
                          Xgl_boolean do_retained)
{
    TRACE("XglItfMgr3d::li1Flush");

    int                status = 0;
    Xgl_boolean        marked_udtable = FALSE;
    Xgl_usgn32         current_bits = 0;

    // Marking of the Update table relevant to li1Flush
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)

    // If Update table has been touched then
    if (marked_udtable) {
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_FLUSH);
        status = swp->li1Flush(flush_action);
        swpPrevPrim = XGLI_3D_LI1_FLUSH;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_FLUSH);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li1Flush(flush_action)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1Flush(flush_action);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_FLUSH;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_FLUSH);
                status = swp->li1Flush(flush_action, TRUE);
                swpPrevPrim = XGLI_3D_LI1_FLUSH;
            }
        }
        else {
            if (status = dp->li1Flush(flush_action)) {
                dpPrevPrim = XGLI_3D_LI1_FLUSH;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
                dpPrevPrim = XGLI_3D_LI_NONE;
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_FLUSH);
                status = swp->li1Flush(flush_action);
                swpPrevPrim = XGLI_3D_LI1_FLUSH;
            }
        }
    }

    return status;
}

int XglItfMgr3d::li1PickBufferFlush(Xgl_boolean sw_override,
                                    Xgl_boolean do_retained)
{
    int                status = 0;

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_PICK_BUFFER_FLUSH);
        status = swp->li1PickBufferFlush();
        swpPrevPrim = XGLI_3D_LI1_PICK_BUFFER_FLUSH;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI1_PICK_BUFFER_FLUSH);

        // TODO: remove this or leave it for possible "pick & render"??
        // Note: do_retained should never happen with picking
        if (do_retained) {
            // before getting into dp, may create/destroy shadowItfMgr here
            WIN_LOCK(device->getDrawable());
 
            if (status = dp->li1PickBufferFlush()) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1PickBufferFlush();
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI1_PICK_BUFFER_FLUSH;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {
               WIN_UNLOCK(device->getDrawable());        // release the lock before punting to swp
               dpPrevPrim = XGLI_3D_LI_NONE;
               swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_PICK_BUFFER_FLUSH);
               status = swp->li1PickBufferFlush(TRUE);
               swpPrevPrim = XGLI_3D_LI1_PICK_BUFFER_FLUSH;
           }
        }
        else {	// do_retained == FALSE
            if (status = dp->li1PickBufferFlush()) {
                dpPrevPrim = XGLI_3D_LI1_PICK_BUFFER_FLUSH;
                swpPrevPrim = XGLI_3D_LI_NONE;
            }
            else {   
               dpPrevPrim = XGLI_3D_LI_NONE;
               swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI1_PICK_BUFFER_FLUSH);
               status = swp->li1PickBufferFlush(TRUE);
               swpPrevPrim = XGLI_3D_LI1_PICK_BUFFER_FLUSH;
           }
        }
    }

    return status;
}


//
//  Internal Functions at the LI2 level
//

// TODO: Some of the groups may not be relevant in LI2 (eg: DCUE_ATTR)

int XglItfMgr3d::li2GeneralPolygon(XglPrimData* pd,
                                   Xgl_boolean  sw_override,
                                   Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              
 
    TRACE("XglItfMgr3d::li2GeneralPolygon");
 
    // Mark the update table entries relevant to li2Polygon
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_GENERAL_POLYGON);
        status = swp->li2GeneralPolygon(pd);
        swpPrevPrim = XGLI_3D_LI2_GENERAL_POLYGON;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI2_GENERAL_POLYGON);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li2GeneralPolygon(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li2GeneralPolygon(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI2_GENERAL_POLYGON;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_GENERAL_POLYGON);
                status = swp->li2GeneralPolygon(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI2_GENERAL_POLYGON;
            }
        }
        else {
            if (status = dp->li2GeneralPolygon(pd)) {
                dpPrevPrim = XGLI_3D_LI2_GENERAL_POLYGON;
            }
            else {
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_GENERAL_POLYGON);
                status = swp->li2GeneralPolygon(pd);
                swpPrevPrim = XGLI_3D_LI2_GENERAL_POLYGON;
            }
        }
    }
    return (status);
}


int XglItfMgr3d::li2MultiDot(XglPrimData* pd,
                             Xgl_boolean  sw_override,
                             Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              
 
    TRACE("XglItfMgr3d::li2MultiDot");
 
    // Mark the update table entries relevant to li2MultiDot
    XGLI_DI_3D_UPDATE_MARKER_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_MARKER_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            dpViewGrpItf->markChangeFlag();
            swpViewGrpItf->markChangeFlag();
            dpUdTable->setUpdateTableChanged(TRUE);
            swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearMarkerGroup(Xgl_usgn32(-1));
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_MULTI_DOT);
        status = swp->li2MultiDot(pd);
        swpPrevPrim = XGLI_3D_LI2_MULTI_DOT;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI2_MULTI_DOT);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li2MultiDot(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li2MultiDot(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI2_MULTI_DOT;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_MULTI_DOT);
                status = swp->li2MultiDot(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI2_MULTI_DOT;
            }
        }
        else {
            if (status = dp->li2MultiDot(pd)) {
                dpPrevPrim = XGLI_3D_LI2_MULTI_DOT;
            }
            else {
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_MULTI_DOT);
                status = swp->li2MultiDot(pd);
                swpPrevPrim = XGLI_3D_LI2_MULTI_DOT;
            }
        }
    }
    return (status);
}


int XglItfMgr3d::li2MultiPolyline(XglPrimData* pd,
                                  Xgl_boolean  sw_override,
                                  Xgl_boolean  do_retained) 
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_usgn32         stroke_bits = 0;
    XglStrokeGroup3d*  cur_stroke = ctx->getContextStroke();
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li2MultiPolyline");

    // Mark the update table entries relevant to multipolyline
    XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(this)  
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_STROKEGROUP_ATTRIBUTES(shadowItfMgr)  
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        cur_stroke->clearGroup(stroke_bits);                     
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_MULTI_POLYLINE);
        status = swp->li2MultiPolyline(pd);
        swpPrevPrim = XGLI_3D_LI2_MULTI_POLYLINE;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI2_MULTI_POLYLINE);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li2MultiPolyline(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li2MultiPolyline(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI2_MULTI_POLYLINE;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_MULTI_POLYLINE);
                status = swp->li2MultiPolyline(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI2_MULTI_POLYLINE;
            }
        }
        else {
            if (status = dp->li2MultiPolyline(pd)) {
                dpPrevPrim = XGLI_3D_LI2_MULTI_POLYLINE;
            }
            else {
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_MULTI_POLYLINE);
                status = swp->li2MultiPolyline(pd);
                swpPrevPrim = XGLI_3D_LI2_MULTI_POLYLINE;
            }
        }
    }

    return(status);
}


int XglItfMgr3d::li2MultiSimplePolygon(XglPrimData* pd,
                                       Xgl_boolean  sw_override,
                                       Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              
 
    TRACE("XglItfMgr3d::li2MultiSimplePolygon");
 
    // Mark the update table entries relevant to li2MultiSimplePolygon
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim!= XGLI_3D_LI2_MULTI_SIMPLE_POLYGON);
        status = swp->li2MultiSimplePolygon(pd);
        swpPrevPrim = XGLI_3D_LI2_MULTI_SIMPLE_POLYGON;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI2_MULTI_SIMPLE_POLYGON);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li2MultiSimplePolygon(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li2MultiSimplePolygon(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI2_MULTI_SIMPLE_POLYGON;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                swpUdTable->setPrimChanged(swpPrevPrim != 
                                            XGLI_3D_LI2_MULTI_SIMPLE_POLYGON);
                status = swp->li2MultiSimplePolygon(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI2_MULTI_SIMPLE_POLYGON;
            }
        }
        else {
            if (status = dp->li2MultiSimplePolygon(pd)) {
                dpPrevPrim = XGLI_3D_LI2_MULTI_SIMPLE_POLYGON;
            }
            else {
                swpUdTable->setPrimChanged(swpPrevPrim != 
                                            XGLI_3D_LI2_MULTI_SIMPLE_POLYGON);
                status = swp->li2MultiSimplePolygon(pd);
                swpPrevPrim = XGLI_3D_LI2_MULTI_SIMPLE_POLYGON;
            }
        }
    }
    return (status);
}


// TODO: li2TriangleList is not defined completely yet!
int XglItfMgr3d::li2TriangleList(XglPrimData* pd,
                                 Xgl_boolean  sw_override,
                                 Xgl_boolean  do_retained)
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li2TriangleList");

    // Mark the update table entries relevant to li2TriangleList
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }

        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_TRIANGLE_LIST);
        status = swp->li2TriangleList(pd);
        swpPrevPrim = XGLI_3D_LI2_TRIANGLE_LIST;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI2_TRIANGLE_LIST);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li2TriangleList(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li1NewFrame();
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI2_TRIANGLE_LIST;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_TRIANGLE_LIST);
                status = swp->li2TriangleList(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI2_TRIANGLE_LIST;
            }
        }
        else {
            if (status = dp->li2TriangleList(pd)) {
                dpPrevPrim = XGLI_3D_LI2_TRIANGLE_LIST;
            }
            else {
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_TRIANGLE_LIST);
                status = swp->li2TriangleList(pd);
                swpPrevPrim = XGLI_3D_LI2_TRIANGLE_LIST;
            }
        }
    }

    return(status);
}


int XglItfMgr3d::li2TriangleStrip(XglPrimData* pd,
                                  Xgl_boolean  sw_override,
                                  Xgl_boolean  do_retained) 
{
    int                status = 0;
    Xgl_usgn32         current_bits = 0;
    Xgl_boolean        marked_udtable = FALSE;                              

    TRACE("XglItfMgr3d::li2TriangleStrip");

    // Mark the update table entries relevant to li2TriangleStrip
    XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(this)
    XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(this)

    // If any update table groups have been touched
    // set the updateTableChanged field to TRUE
    if (marked_udtable || ctxUdTable->getViewGroupChanged()) {

        dpViewGrpItf->markChangeFlag();
        swpViewGrpItf->markChangeFlag();
        dpUdTable->setUpdateTableChanged(TRUE);
        swpUdTable->setUpdateTableChanged(TRUE);

        if (shadowItfMgr) {
            if (marked_udtable) {
                XGLI_DI_3D_UPDATE_FRONT_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_BACK_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_SURF_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_SURF_EDGE_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_GENERAL_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_PICK_ATTRIBUTES(shadowItfMgr)
                XGLI_DI_3D_UPDATE_DCUE_ATTRIBUTES(shadowItfMgr)
            }

            shadowItfMgr->dpViewGrpItf->markChangeFlag();
            shadowItfMgr->swpViewGrpItf->markChangeFlag();
            shadowItfMgr->dpUdTable->setUpdateTableChanged(TRUE);
            shadowItfMgr->swpUdTable->setUpdateTableChanged(TRUE);
        }
 
        ctxUdTable->clearSurfFrontGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfBackGroup(Xgl_usgn32(-1));
        ctxUdTable->clearSurfGeneralGroup(Xgl_usgn32(-1));
        ctxUdTable->clearEdgeGroup(Xgl_usgn32(-1));        
        ctxUdTable->clearGeneralGroup(Xgl_usgn32(-1));                
        ctxUdTable->clearPickGroup(Xgl_usgn32(-1));              
        ctxUdTable->clearDepthCueGroup(Xgl_usgn32(-1));           
	dpViewGrpItf->clearSrcChangeFlag();
    }

    if (sw_override) {
        swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_TRIANGLE_STRIP);
        status = swp->li2TriangleStrip(pd);
        swpPrevPrim = XGLI_3D_LI2_TRIANGLE_STRIP;
    }
    else {
        dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI2_TRIANGLE_STRIP);

        if (do_retained) {
            WIN_LOCK(device->getDrawable());   // before getting into dp, may create/destroy shadowItfMgr here

            if (status = dp->li2TriangleStrip(pd)) {
                if (shadowItfMgr && WIN_NOT_EXPOSED()) {
                    switchDevice(shadowItfMgr);
                    shadowItfMgr->li2TriangleStrip(pd);
                    // switch swpCtx's pointer back to the parent itfMgr
                    switchDevice(this);
                }
                WIN_UNLOCK(device->getDrawable());          // release the lock

                dpPrevPrim = XGLI_3D_LI2_TRIANGLE_STRIP;
            }
            else {
                WIN_UNLOCK(device->getDrawable());          // release the lock

                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_TRIANGLE_STRIP);
                status = swp->li2TriangleStrip(pd, TRUE);
                swpPrevPrim = XGLI_3D_LI2_TRIANGLE_STRIP;
            }
        }
        else {
            if (status = dp->li2TriangleStrip(pd)) {
                dpPrevPrim = XGLI_3D_LI2_TRIANGLE_STRIP;
            }
            else {
                swpUdTable->setPrimChanged(swpPrevPrim != XGLI_3D_LI2_TRIANGLE_STRIP);
                status = swp->li2TriangleStrip(pd);
                swpPrevPrim = XGLI_3D_LI2_TRIANGLE_STRIP;
            }
        }
    }
    return(status);
}



//*******************LI-3 Functions*************************************

void XglItfMgr3d::li3CopyFromDpBuffer(const Xgl_bounds_i2d* bounds,
                                      const Xgl_pt_i2d*     pos,
                                      Xgl_buffer_sel        sel,
                                      XglPixRectMem*        pix_rect,
                                      Xgl_boolean           do_retained)
{
    dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI3_COPY_FROM_DP_BUFFER);
   
    if (do_retained) {
        WIN_LOCK(device->getDrawable());
 
        dp->li3CopyFromDpBuffer(bounds, pos, sel, pix_rect);
        if (shadowItfMgr && WIN_NOT_EXPOSED()) {
            // TODO: what about picked?? 
            switchDevice(shadowItfMgr);
            shadowItfMgr->li3CopyFromDpBuffer(bounds, pos, sel, pix_rect);
            // switch swpCtx's pointer back to the parent itfMgr
            switchDevice(this);
        }
 
        WIN_UNLOCK(device->getDrawable());
    }
    else
        dp->li3CopyFromDpBuffer(bounds, pos, sel, pix_rect);
    dpPrevPrim = XGLI_3D_LI3_COPY_FROM_DP_BUFFER;
}

void XglItfMgr3d::li3CopyToDpBuffer(const Xgl_bounds_i2d*      bounds,
                                    const Xgl_pt_i2d*          pos,
                                    Xgl_buffer_sel             sel,
                                    const XglPixRectMem*       pix_rect,
                                    Xgl_boolean                do_retained)
{

    dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI3_COPY_TO_DP_BUFFER);

    if (do_retained) { 
        WIN_LOCK(device->getDrawable());
  
        dp->li3CopyToDpBuffer(bounds, pos, sel, pix_rect);
        if (shadowItfMgr && WIN_NOT_EXPOSED()) { 
            // TODO: what about picked??
            switchDevice(shadowItfMgr);
            shadowItfMgr->li3CopyToDpBuffer(bounds, pos, sel, pix_rect);
            // switch swpCtx's pointer back to the parent itfMgr 
            switchDevice(this); 
        } 
  
        WIN_UNLOCK(device->getDrawable()); 
    }   
    else 
        dp->li3CopyToDpBuffer(bounds, pos, sel, pix_rect);
    dpPrevPrim = XGLI_3D_LI3_COPY_TO_DP_BUFFER;
}

void XglItfMgr3d::li3MultiDot(const XglPrimData* 	pd,
			      const Xgl_color*   	color,
			      Xgl_boolean*		picked,
                              Xgl_boolean               do_retained)
{
    dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI3_MULTI_DOT);

    if (do_retained) {
        WIN_LOCK(device->getDrawable());
 
        dp->li3MultiDot(pd, color, picked);
        if (shadowItfMgr && WIN_NOT_EXPOSED()) {
            // TODO: what about picked??
            switchDevice(shadowItfMgr);
            shadowItfMgr->li3MultiDot(pd, color, picked);
            // switch swpCtx's pointer back to the parent itfMgr
            switchDevice(this);
        }
 
        WIN_UNLOCK(device->getDrawable());
    }   
    else 
        dp->li3MultiDot(pd, color, picked);
    dpPrevPrim = XGLI_3D_LI3_MULTI_DOT;
}
    
Xgl_usgn32 XglItfMgr3d::li3Vector(const Xgli_vector_3d*	vector,
				  const Xgl_color*	color,
				  Xgl_boolean*		picked,
                                  Xgl_boolean           do_retained)
{
    Xgl_usgn32 count;
    
    dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI3_VECTOR);

    if (do_retained) {
        WIN_LOCK(device->getDrawable());

        count = dp->li3Vector(vector, color, picked);
        if (shadowItfMgr && WIN_NOT_EXPOSED()) {
            // TODO: what about picked??
            switchDevice(shadowItfMgr);
            count += shadowItfMgr->li3Vector(vector, color, picked);
            // switch swpCtx's pointer back to the parent itfMgr
            switchDevice(this);
        }

        WIN_UNLOCK(device->getDrawable());
    }
    else
        count = dp->li3Vector(vector, color, picked);
    dpPrevPrim = XGLI_3D_LI3_VECTOR;

    return count;
}

void XglItfMgr3d::li3MultiSpan(const Xgli_span_list_3d*	span_list,
			       const Xgl_color*		color,
			       Xgl_boolean*		picked,
                               Xgl_boolean              do_retained)
{
    dpUdTable->setPrimChanged(dpPrevPrim != XGLI_3D_LI3_MULTI_SPAN);
 
    if (do_retained) { 
        WIN_LOCK(device->getDrawable()); 
 
        dp->li3MultiSpan(span_list, color, picked);
        if (shadowItfMgr && WIN_NOT_EXPOSED()) {
            // TODO: what about picked??
            switchDevice(shadowItfMgr); 
            shadowItfMgr->li3MultiSpan(span_list, color, picked);
            // switch swpCtx's pointer back to the parent itfMgr   
            switchDevice(this); 
        } 
 
        WIN_UNLOCK(device->getDrawable()); 
    } 
    else 
        dp->li3MultiSpan(span_list, color, picked);
    dpPrevPrim = XGLI_3D_LI3_MULTI_SPAN;
}


const Xgli_dot_control_3d&
XglItfMgr3d::li3GetDotControl() const
{
    return dp->li3GetDotControl();
}

const Xgli_vector_control_3d&
XglItfMgr3d::li3GetVectorControl() const
{
    return dp->li3GetVectorControl();
}

const Xgli_span_control_3d&
XglItfMgr3d::li3GetSpanControl() const
{
    return dp->li3GetSpanControl();
}


void XglItfMgr3d::li3SetDotControl(const Xgli_dot_control_3d& dc)
{
    dp->li3SetDotControl(dc);
    if (shadowItfMgr) 
        shadowItfMgr->li3SetDotControl(dc);
}

void XglItfMgr3d::li3SetVectorControl(const Xgli_vector_control_3d& vc)
{
    dp->li3SetVectorControl(vc);
    if (shadowItfMgr)
        shadowItfMgr->li3SetVectorControl(vc);
}

void XglItfMgr3d::li3SetSpanControl(const Xgli_span_control_3d& sc)
{
    dp->li3SetSpanControl(sc);
    if (shadowItfMgr)
        shadowItfMgr->li3SetSpanControl(sc);
}


Xgli_layer_prim XglItfMgr3d::getLastPrimRendered(XglPipeCtx3d* pipe_ctx) const
{
    if (pipe_ctx == (XglPipeCtx3d*) dp) {
        return dpPrevPrim;
    }
    else if (pipe_ctx == (XglPipeCtx3d*) swp) {
        return swpPrevPrim;
    }
}


