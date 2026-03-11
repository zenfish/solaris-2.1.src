/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtxGs.cc	1.16	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:	DpCtxGs.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to create and destroy XglDpCtxGs objects.
//

#include "xgli/RefDpCtx2d.h"
#include "xgli/RefDpCtx3d.h"
#include "DpCtxGs.h"
#include "GsMac.h"

//
// XglDpCtxGs::XglDpCtxGs
//
//	The constructor for XglDpCtxGs object performs "one-time"
//	initialization on the shared 2d/3d portion of the cached
//	context.
//

XglDpCtxGs::XglDpCtxGs(
    XglContext*		arg_ctx,	// Pointer to Context object
    XglRasterWin*       raster_info,
    Cg12_info*          fb_info,
    Gpsi_dev_info*      gpsi_dev_info,
    Gpsi_ctx_cache*     cache_info) :

    gs_ctx(arg_ctx),
    ras(raster_info),
    fbInfo(fb_info),
    gpsiDevInfo(gpsi_dev_info),
    cache(cache_info),
    sysSt(arg_ctx->getSysState())
{
    TRACE("XglDpCtxGs::XglDpCtxGs()");

    //
    // Save the current raster.
    // 1 GS hardware context == 1 XGL raster
    //
    gpsiDevInfo->ras = raster_info;

    gpsiDevInfo->current_hw_color.rgb.r = 0.0;
    gpsiDevInfo->current_hw_color.rgb.g = 0.0;
    gpsiDevInfo->current_hw_color.rgb.b = 0.0;

    //
    // Save address of context for context switch test.
    //
    gpsiDevInfo->last_xgl_ctx = (void*)arg_ctx;


    //
    // Assume that primitives are accelerated
    //
    cache->no_accel_marker = 0;
    cache->no_accel_stroke = 0;
    cache->no_accel_surf   = 0;

    //
    // Polygons are initially not closed.
    //
    cache->poly_flags = 0;

    //
    // Initialize current view matrix being used.
    //
    cache->use_matrix = 0;

    //
    // Save the drawable here and not before the DpCtx2dGs or DpCtx3dGs create.
    //
    gpsiDevInfo->drawable = raster_info->getDrawable();


    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 2*sizeof(Shmem_t));
    *gpsiDevInfo->current_ptr++ = GP1_SET_MAT_NUM | 0;

    // *gpsiDevInfo->current_ptr++ = GP1_SET_CLIP_PLANES | 0x3f;
    // No hither or yon clipping.
    *gpsiDevInfo->current_ptr++ = GP1_SET_CLIP_PLANES | 0x3c;

} // End of XglDpCtxGs::XglDpCtxGs


//
// XglDpCtxGs::~XglDpCtxGs
//
//	The destructor for XglDpCtxGs objects frees any memory
//	allocated by the constructor.
//

XglDpCtxGs::~XglDpCtxGs()
{
    TRACE("XglDpCtxGs::~XglDpCtxGs()");

} // End of XglDpCtxGs::~XglDpCtxGs
