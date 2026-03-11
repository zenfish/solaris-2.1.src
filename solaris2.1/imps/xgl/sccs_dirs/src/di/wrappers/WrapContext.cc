/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapContext.cc	1.44	92/10/23 SMI"

#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/Context.h"
#include "xgli/SysState.h"

#include "xgli/GlobalState.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/DpCtx2d.h"
#include "xgli/DpCtx3d.h"
#include "xgli/Device.h"
#include "xgli/PrimData.h"
#include "xgli/Drawable.h"
#include "xgli/utils.h"


// TODO : error processing : move as much error handling as possible into 
// C++ layers
// also, for ctx == NULL errors the operator name printed might be wrong 
// since setCurOp() is done later. This should be fixed

void xgl_annotation_text(Xgl_ctx     ctx,
                         void*       str,
                         void*       pos,
                         void*       ann) 
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState*)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    sys_st = ((XglObject*) ctx)->getSysState();

    if (!sys_st) {
        XGLI_DI_ERROR((XglSysState*)NULL, "di-2", XGL_OBJ, 
		      "xgl_annotation_text()", NULL);
        return;
    }
    
    sys_st->setCurOp(XGL_OP_XGL_ANNOTATION_TEXT);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->annotationText(str, (Xgl_pt_f2d*) pos, 
                                                      (Xgl_pt_f2d*) ann);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->annotationText(str, (Xgl_pt_f3d*) pos, 
						      (Xgl_pt_f3d*) ann);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void   xgl_context_check_bbox(Xgl_ctx            ctx, 
                              Xgl_primitive_type prim_type, 
                              Xgl_bbox*          bbox,
                              Xgl_geom_status    *geom_status)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState*)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }   

    sys_st = ((XglObject*) ctx)->getSysState();

    if (!sys_st) {
        XGLI_DI_ERROR((XglSysState*)NULL, "di-2", XGL_OBJ, 
		      "xgl_context_check_bbox()", NULL);
        return;
    }

    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_CHECK_BBOX);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->checkBbox(prim_type, bbox, geom_status);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->checkBbox(prim_type, bbox, geom_status);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
			  NULL, NULL);
	    break;
    }
    return;
}


void xgl_context_copy_buffer(Xgl_ctx         ctx,
                             Xgl_bounds_i2d* rect,
                             Xgl_pt_i2d*     pos,
                             Xgl_ras         ras)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ,  NULL, NULL);
        return;
    }

    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_COPY_BUFFER);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->copyBuffer(rect, pos, (XglRaster*)ras);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->copyBuffer(rect, pos, (XglRaster*)ras);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_context_copy_raster(Xgl_ctx          ctx,
                             Xgl_bounds_i2d*  rect,
                             Xgl_pt_i2d*      pos,
                             Xgl_ras          ras)
{
    // Backward Compatibility:
    // xgl_context_copy_raster() maps to xgl_context_copy_buffer()
    //
    xgl_context_copy_buffer(ctx, rect, pos, ras);
}


Xgl_cache_display
xgl_context_display_gcache(Xgl_ctx     ctx,
			   Xgl_gcache  gcache_obj,
			   Xgl_boolean test,
			   Xgl_boolean display)
{
    XglSysState*        sys_st;
    
    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return (XGL_CACHE_NOT_CHECKED);
    }

    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_DISPLAY_GCACHE);
    
    switch(((XglObject*) ctx)->getObjType()) {
    case XGL_2D_CTX:
        if (!gcache_obj) {
            XGLI_DI_ERROR(sys_st, "di-231", XGL_2D_CTX, NULL, NULL);
	    return (XGL_CACHE_NOT_CHECKED);
	}
        return ((XglContext2d*)ctx)->displayGcache(gcache_obj,
						   test,
						   display);
    case XGL_3D_CTX:
        if (!gcache_obj) {
            XGLI_DI_ERROR(sys_st, "di-231", XGL_3D_CTX, NULL, NULL);
	    return (XGL_CACHE_NOT_CHECKED);
	}
	return ((XglContext3d*)ctx)->displayGcache(gcache_obj,
						   test,
						   display);
    default:
	XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	break;
    }

    return (XGL_CACHE_NOT_CHECKED);
}


void xgl_context_flush(Xgl_ctx ctx, Xgl_flush_action flush_action)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_POST);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->flush(flush_action);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->flush(flush_action);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


Xgl_boolean xgl_context_get_pixel(Xgl_ctx     ctx,
                                  Xgl_pt_i2d* pt_i2d,
                                  Xgl_color*  pix_color)
{
    XglSysState*        sys_st;
    Xgl_boolean         obscured;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return TRUE;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_GET_PIXEL);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            obscured = ((XglContext2d*)ctx)->getPixel(pt_i2d, pix_color);
            break;
        case XGL_3D_CTX:
            obscured = ((XglContext3d*)ctx)->getPixel(pt_i2d, pix_color);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
    return obscured;
}


void xgl_context_new_frame(Xgl_ctx ctx)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_NEW_FRAME);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->newFrame();
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->newFrame();
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_context_pop(Xgl_ctx ctx)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_POP);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->pop();
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->pop();
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}

void xgl_context_post(Xgl_ctx ctx, Xgl_boolean await_flag)
{
    if (await_flag) {
        xgl_context_flush(ctx, XGL_FLUSH_SYNCHRONIZE);
    }
    else {
        xgl_context_flush(ctx, XGL_FLUSH_BUFFERS);
    }
}
 
void xgl_context_push(Xgl_ctx ctx, Xgl_attribute attr_list[])
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_PUSH);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->push(attr_list);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->push(attr_list);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_context_set_multi_pixel(Xgl_ctx     ctx,
                                 Xgl_usgn32   count,
                                 Xgl_pt_i2d* position,
                                 Xgl_color*  value)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_SET_MULTI_PIXEL);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->setMultiPixel(count, position, value);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->setMultiPixel(count, position, value);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_context_set_pixel(Xgl_ctx     ctx,
                           Xgl_pt_i2d* position,
                           Xgl_color*  value)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_SET_PIXEL);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->setPixel(position, value);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->setPixel(position, value);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_context_set_pixel_row(Xgl_ctx     ctx,
                               Xgl_usgn32   stcol,
                               Xgl_usgn32   row,
                               Xgl_usgn32   count,
                               Xgl_color*  value)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_SET_PIXEL_ROW);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->setPixelRow(stcol, row, count, value);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->setPixelRow(stcol, row, count, value);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_context_update_model_trans(Xgl_ctx                 ctx,
                                    Xgl_model_trans_request request)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
	return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_CONTEXT_UPDATE_MODEL_TRANS);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->updateModelTrans(request);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->updateModelTrans(request);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_image(Xgl_ctx         ctx,
               void*           pos,
               Xgl_bounds_i2d* image,
               Xgl_ras         ras)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_IMAGE);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->image((Xgl_pt_f2d*)pos, image, 
					(XglRaster*)ras);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->image((Xgl_pt_f3d*)pos, image, 
					(XglRaster*)ras);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


// TODO: this function should be in WrapContext3d.cc
//       (Not supported in 2D)
void xgl_multi_elliptical_arc(Xgl_ctx ctx, Xgl_ell_list* ell_list)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_MULTI_ELLIPTICAL_ARC);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->multiEllipticalArc(ell_list);
            break;
        case XGL_2D_CTX:
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


//
//  Define a null facet list to use if the facet pointer is NULL
//
static  Xgl_facet_list null_facet = { XGL_FACET_NONE };

void xgl_multi_simple_polygon(Xgl_ctx         ctx,
                              Xgl_facet_flags flags,
                              Xgl_facet_list* facets,
                              Xgl_bbox*       bounding_box,
                              Xgl_usgn32      num_pt_lists,
                              Xgl_pt_list*    pl)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:{
	    XglContext2d* ctx2 = (XglContext2d*)ctx;
	    XglItfMgr2d* itfm = ctx2->itfMgr;

	    if(!facets) facets = &null_facet;

	    if(!ctx2->getShortcutProhibited()){

		if(sys_st->getCurOp() == XGL_OP_XGL_MULTI_SIMPLE_POLYGON &&
		pl->pt_type == sys_st->getCurPtType() &&
		facets->facet_type == sys_st->getCurFacetType() &&
		sys_st->getCurCtx() == ctx2){
		    //can shortcut

		    XglPrimData* pd = &(ctx2->primData);
		    XglItfMgr2d* itfm = ctx2->itfMgr;
		    XglDpCtx2d* dp = itfm->dp;

		    (pd)->setBbox(bounding_box);
		    (pd)->setFlags(flags);
		    (pd)->setNumPl(num_pt_lists);
		    (pd)->setPtLists(pl);
		    (pd)->setFacetList(facets);
		    (pd)->initL0();

		    (itfm)->initGlobalUdTableFlag();
		    if(!(dp->li1MultiSimplePolygon(pd))){
			//failed, go to SW override
			(itfm)->li1MultiSimplePolygon(&(ctx2->primData), TRUE, FALSE);
			(itfm)->invalidateDpPrevPrim();
			ctx2->setShortcutProhibited(1);	//force no shortcut next time;
		    } else {
			(itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		    }

		    break;
		}
	    }

	    sys_st->setCurPtType(pl->pt_type);
	    sys_st->setCurFacetType(facets->facet_type);
	    sys_st->setCurCtx(ctx2);
	    sys_st->setCurOp(XGL_OP_XGL_MULTI_SIMPLE_POLYGON);

            (ctx2)->multiSimplePolygon(flags, facets, bounding_box, 
			    num_pt_lists, pl);
            break;
	}
        case XGL_3D_CTX:{
	    XglContext3d* ctx3 = (XglContext3d*)ctx;
	    XglItfMgr3d* itfm = ctx3->itfMgr;

	    if(!facets) facets = &null_facet;

	    if(!ctx3->getShortcutProhibited()){

		if(sys_st->getCurOp() == XGL_OP_XGL_MULTI_SIMPLE_POLYGON &&
		pl->pt_type == sys_st->getCurPtType() &&
		facets->facet_type == sys_st->getCurFacetType() &&
		sys_st->getCurCtx() == ctx3){
		    //can shortcut

		    XglPrimData* pd = &(ctx3->primData);
		    XglItfMgr3d* itfm = ctx3->itfMgr;
		    XglDpCtx3d* dp = itfm->dp;

		    (pd)->setBbox(bounding_box);
		    (pd)->setFlags(flags);
		    (pd)->setNumPl(num_pt_lists);
		    (pd)->setPtLists(pl);
		    (pd)->setFacetList(facets);
		    (pd)->initL0();

		    (itfm)->initGlobalUdTableFlag();
		    if(!(dp->li1MultiSimplePolygon(pd))){
			//failed, go to SW override
			(itfm)->li1MultiSimplePolygon(&(ctx3->primData), TRUE, FALSE);
			(itfm)->invalidateDpPrevPrim();
			ctx3->setShortcutProhibited(1);	//force no shortcut next time;
		    } else {
			(itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		    }

		    break;
		}
	    }

	    sys_st->setCurPtType(pl->pt_type);
	    sys_st->setCurFacetType(facets->facet_type);
	    sys_st->setCurCtx(ctx3);
	    sys_st->setCurOp(XGL_OP_XGL_MULTI_SIMPLE_POLYGON);

            (ctx3)->multiSimplePolygon(flags, facets, bounding_box, 
			    num_pt_lists, pl);
            break;
	}
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_multiarc(Xgl_ctx ctx, Xgl_arc_list* arc_list)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_MULTIARC);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->multiArc(arc_list);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->multiArc(arc_list);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_multicircle(Xgl_ctx ctx, Xgl_circle_list* circle_list)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_MULTICIRCLE);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->multiCircle(circle_list);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->multiCircle(circle_list);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_multimarker(Xgl_ctx ctx, Xgl_pt_list *pl)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:{
	    XglContext2d* ctx2 = (XglContext2d*)ctx;
	    XglItfMgr2d* itfm = ctx2->itfMgr;

	    if(!ctx2->getShortcutProhibited()){

		if(sys_st->getCurOp() == XGL_OP_XGL_MULTIMARKER &&
		pl->pt_type == sys_st->getCurPtType() &&
		sys_st->getCurCtx() == ctx2){
		    //can shortcut

		    XglPrimData* pd = &(ctx2->primData);
		    XglItfMgr2d* itfm = ctx2->itfMgr;
		    XglDpCtx2d* dp = itfm->dp;

		    (pd)->setBbox((Xgl_bbox*)NULL);
		    (pd)->setNumPl(1);
		    (pd)->setPtLists(pl);
		    (pd)->initL0();

		    (itfm)->initGlobalUdTableFlag();
		    if(!(dp->li1MultiMarker(pd))){
			//failed, go to SW override
			(itfm)->li1MultiMarker(&(ctx2->primData), TRUE, FALSE);
			(itfm)->invalidateDpPrevPrim();
			ctx2->setShortcutProhibited(1);	//force no shortcut next time;
		    } else {
			(itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		    }

		    break;
		}
	    }

	    sys_st->setCurPtType(pl->pt_type);
	    sys_st->setCurCtx(ctx2);
	    sys_st->setCurOp(XGL_OP_XGL_MULTIMARKER);

            (ctx2)->multiMarker(pl);
            break;
	}
        case XGL_3D_CTX:{
	    XglContext3d* ctx3 = (XglContext3d*)ctx;
	    XglItfMgr3d* itfm = ctx3->itfMgr;

	    if(!ctx3->getShortcutProhibited()){

		if(sys_st->getCurOp() == XGL_OP_XGL_MULTIMARKER &&
		pl->pt_type == sys_st->getCurPtType() &&
		sys_st->getCurCtx() == ctx3){
		    //can shortcut

		    XglPrimData* pd = &(ctx3->primData);
		    XglItfMgr3d* itfm = ctx3->itfMgr;
		    XglDpCtx3d* dp = itfm->dp;

		    (pd)->setBbox((Xgl_bbox*)NULL);
		    (pd)->setNumPl(1);
		    (pd)->setPtLists(pl);
		    (pd)->initL0();

		    (itfm)->initGlobalUdTableFlag();
		    if(!(dp->li1MultiMarker(pd))){
			//failed, go to SW override
			(itfm)->li1MultiMarker(&(ctx3->primData), TRUE, FALSE);
			(itfm)->invalidateDpPrevPrim();
			ctx3->setShortcutProhibited(1);	//force no shortcut next time;
		    } else {
			(itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		    }

		    break;
		}
	    }

	    sys_st->setCurPtType(pl->pt_type);
	    sys_st->setCurCtx(ctx3);
	    sys_st->setCurOp(XGL_OP_XGL_MULTIMARKER);

            (ctx3)->multiMarker(pl);
            break;
	}

        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}

void xgl_multipolyline(Xgl_ctx      ctx,
                       Xgl_bbox*    bounding_box,
                       Xgl_usgn32   num_pt_lists,
                       Xgl_pt_list* pl)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:{
	    XglContext2d* ctx2 = (XglContext2d*)ctx;
	    XglItfMgr2d* itfm = ctx2->itfMgr;

	    if(!ctx2->getShortcutProhibited()){

		if(sys_st->getCurOp() == XGL_OP_XGL_MULTIPOLYLINE &&
		pl->pt_type == sys_st->getCurPtType() &&
		sys_st->getCurCtx() == ctx2){
		    //can shortcut

		    XglPrimData* pd = &(ctx2->primData);
		    XglItfMgr2d* itfm = ctx2->itfMgr;
		    XglDpCtx2d* dp = itfm->dp;

		    (pd)->setBbox(bounding_box);
		    (pd)->setNumPl(num_pt_lists);
		    (pd)->setPtLists(pl);
		    (pd)->initL0();

		    (itfm)->initGlobalUdTableFlag();
		    if(!(dp->li1MultiPolyline(pd))){
			//failed, go to SW override
			(itfm)->li1MultiPolyline(&(ctx2->primData), TRUE, FALSE);
			(itfm)->invalidateDpPrevPrim();
			ctx2->setShortcutProhibited(1);	//force no shortcut next time;
		    } else {
			(itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		    }

		    break;
		}
	    }

	    sys_st->setCurPtType(pl->pt_type);
	    sys_st->setCurCtx(ctx2);
	    sys_st->setCurOp(XGL_OP_XGL_MULTIPOLYLINE);

            (ctx2)->multiPolyline(bounding_box, num_pt_lists, pl);
            break;
	}
        case XGL_3D_CTX:{
	    XglContext3d* ctx3 = (XglContext3d*)ctx;
	    XglItfMgr3d* itfm = ctx3->itfMgr;


	    if(!ctx3->getShortcutProhibited()){

		if(sys_st->getCurOp() == XGL_OP_XGL_MULTIPOLYLINE &&
		pl->pt_type == sys_st->getCurPtType() &&
		sys_st->getCurCtx() == ctx3){
		    //can shortcut

		    XglPrimData* pd = &(ctx3->primData);
		    XglItfMgr3d* itfm = ctx3->itfMgr;
		    XglDpCtx3d* dp = itfm->dp;

		    (pd)->setBbox(bounding_box);
		    (pd)->setNumPl(num_pt_lists);
		    (pd)->setPtLists(pl);
		    (pd)->initL0();

		    (itfm)->initGlobalUdTableFlag();
		    if(!(dp->li1MultiPolyline(pd))){
			//failed, go to SW override
			(itfm)->li1MultiPolyline(&(ctx3->primData), TRUE, FALSE);
			(itfm)->invalidateDpPrevPrim();
			ctx3->setShortcutProhibited(1);	//force no shortcut next time;
		    } else {
			(itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		    }

		    break;
		}
	    }
	    sys_st->setCurPtType(pl->pt_type);
	    sys_st->setCurCtx(ctx3);
	    sys_st->setCurOp(XGL_OP_XGL_MULTIPOLYLINE);

	    (ctx3)->multiPolyline(bounding_box, num_pt_lists, pl);
	    break;
	}
			
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_multirectangle(Xgl_ctx ctx, Xgl_rect_list* rect_list)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_MULTIRECTANGLE);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->multiRectangle(rect_list);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->multiRectangle(rect_list);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_nurbs_curve(Xgl_ctx                 ctx,
                     Xgl_nurbs_curve*        curve,
                     Xgl_bounds_f1d*         range,
                     Xgl_curve_color_spline* color_spline)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_NURBS_CURVE);

    switch(((XglObject*) ctx)->getObjType()) {
	case XGL_2D_CTX:
	    ((XglContext2d*)ctx)->nurbsCurve(curve, range, color_spline);
	    break;
	case XGL_3D_CTX:
	    ((XglContext3d*)ctx)->nurbsCurve(curve, range, color_spline);
	    break;
	default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


// This function is only for backward compatibility. This function will
// not be supported in the later release. Use xgl_nurbs_curve instead.

void xgl_nu_bspline_curve(Xgl_ctx ctx, Xgl_nu_bspline_curve* curve)
{
    Xgl_nurbs_curve nurbs_curve;

    nurbs_curve.order = curve->order;
    nurbs_curve.num_knots = curve->num_knots;
    nurbs_curve.knot_vector = curve->knot_vector;
    nurbs_curve.ctrl_pts = curve->ctrl_pts;

    xgl_nurbs_curve(ctx, &nurbs_curve, &(curve->range), NULL);
}


// TODO: this function should be in WrapContext3d.cc
//       (Not supported in 2D)
void xgl_nurbs_surface(Xgl_ctx                     ctx,
                       Xgl_nurbs_surf*             surface,
                       Xgl_trim_loop_list*         trimming,
                       Xgl_nurbs_surf_simple_geom* hints,
                       Xgl_surf_color_spline*      color_splines, 
                       Xgl_surf_data_spline_list*  data_splines)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_NURBS_SURFACE);

    switch(((XglObject*) ctx)->getObjType()) {
	case XGL_3D_CTX:
            ((XglContext3d*)ctx)->nurbsSurf(surface, trimming, hints,
                                color_splines, data_splines);
	    break;
        case XGL_2D_CTX:
	default:
	    XGLI_DI_ERROR(sys_st, "di-106", 
			  ((XglObject*) ctx)->getObjType(), NULL, NULL);
	    break;
    }
}


void xgl_pick_clear(Xgl_ctx ctx)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_PICK_CLEAR);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->pickClear();
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->pickClear();
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_pick_get_identifiers(Xgl_ctx       ctx,
                              Xgl_usgn32*   count,
                              Xgl_pick_info pick_id_list[])
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_PICK_GET_IDENTIFIERS);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->pickGetIdentifier(count, pick_id_list);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->pickGetIdentifier(count, pick_id_list);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_polygon(Xgl_ctx        ctx,
                 Xgl_facet_type ftype,
                 Xgl_facet*     facets,
                 Xgl_bbox*      bbox,
                 Xgl_usgn32     npl,
                 Xgl_pt_list*   pl)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_POLYGON);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->polygon(ftype, facets, bbox, npl, pl);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->polygon(ftype, facets, bbox, npl, pl);
            break;
        default:
            XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_stroke_text(Xgl_ctx     ctx,
                     void*       str,
                     void*       pos,
                     void*       dir)
{
    XglSysState*        sys_st;

    if (!ctx) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_STROKE_TEXT);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
	    // TODO: remove third argument; not needed for 2D.
            ((XglContext2d*)ctx)->strokeText(str, (Xgl_pt_f2d*) pos, 
						  (Xgl_pt_f3d*) NULL);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->strokeText(str, (Xgl_pt_f3d*) pos, 
						  (Xgl_pt_f3d*) dir);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


void xgl_stroke_text_extent(Xgl_ctx         ctx,
                            void*           text,
                            Xgl_bounds_f2d* rect,
                            Xgl_pt_f2d*     cat_pt)    
{
    XglSysState*        sys_st;

    if (!ctx) {
        TRACE("Context is NULL");
        XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_OBJ, NULL, NULL);
        return;
    }

    // set current operator in System State
    sys_st = ((XglObject*) ctx)->getSysState();
    sys_st->setCurOp(XGL_OP_XGL_STROKE_TEXT_EXTENT);

    switch(((XglObject*) ctx)->getObjType()) {
        case XGL_2D_CTX:
            ((XglContext2d*)ctx)->strokeTextExtent(text, rect, cat_pt);
            break;
        case XGL_3D_CTX:
            ((XglContext3d*)ctx)->strokeTextExtent(text, rect, cat_pt);
            break;
        default:
	    XGLI_DI_ERROR(sys_st, "di-106", ((XglObject*) ctx)->getObjType(),
                          NULL, NULL);
	    break;
    }
}


