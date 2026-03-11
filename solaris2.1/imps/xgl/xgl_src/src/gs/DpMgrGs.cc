/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpMgrGs.cc	1.31	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/RasterWin.h"
#include "xgli/Cmap.h"
#include "xgli/SysState.h" 	//for XGLI_*ERROR()
#include "DpMgrGs.h" 
#include "DpDevGs.h"
#include "GsMac.h"

extern     Gpsi_dev_info *xgli_gs_gpsi_open(int, char, Shmem_t*, int);


XglDpDev* XglDpMgrGs::createDpDev(XglDevice* device, Xgl_obj_desc*)
{
    TRACE("XglDpMgrGs::createDpDev()");

    //
    // GS supports up to 10 hw contexts.
    //
    if (fbInfo->hw_ctx_count >= 10) {
	TRACE("XglDpMgrGs::createDpDev - unable to aquire hardware context.");
	return 0;
    }
    (fbInfo->hw_ctx_count)++;

    // Grab Zbuffer if not done yet
    /* TODO - XDgaGrapZbuf
    if (!fbInfo->nb_3d_ctxs) {
        if ((XDgaGrabZbuf(w->x_info.x_display,w->x_info.x_window,1)) == FALSE) {
	   XGLI_DI_ERROR((XglSysState*)NULL,"di-9",XGL_WIN_RAS,NULL,NULL);
           return 0;
        }
    }
    */

    Gpsi_dev_info  *gpsiDevInfo;
    Gpsi_ctx_cache* cachep;

    //
    // Get the current fd in case DGA closed the frame buffer connection.
    //
    fbInfo->fb_fd = device->getDrawable()->getDevFd();

    //
    // Ask the GS for a new (static) context block.  If this fails, then
    // just return, and do everything in software for this context.
    //
    XGLI_GS_TRACE("XglDpMgrGs::createDpDev -- another gpsiDevInfo, ", "");
    if ((gpsiDevInfo = xgli_gs_gpsi_open(fbInfo->fb_fd, fbInfo->minordev,
			                 (Shmem_t*)fbInfo->gp_shmem, 
					 fbInfo->cg_index)) == NULL) {
        return 0;
    }

    if ((cachep = (Gpsi_ctx_cache *) malloc(sizeof(Gpsi_ctx_cache))) == NULL) {
        TRACE("XglDpMgrGs::createDpDev(): error -- COULD NOT ALLOCATE CACHE!");
	XGLI_DI_ERROR((XglSysState*)NULL,"di-1",XGL_WIN_RAS,NULL,NULL);
        XGLI_GS_FREE(Gpsi_dev_info, gpsiDevInfo);
        return 0;
    }
    XGLI_GS_TRACE("cache, ", "");

    //
    // Never cache a drawable received from DpLibGs at this point!
    // It is cached later in DpCtxGs where it is the correct drawable.
    //
    // gpsiDevInfo->drawable       = drawable;
    //
    gpsiDevInfo->cg_index          = fbInfo->cg_index;
    gpsiDevInfo->is24bit           = fbInfo->is24bit;
    gpsiDevInfo->ras_colormap_type = device->getColorType();

    // GS hardware context number. (1 GS hardware context == 1 XGL raster)
    XGLI_GS_TRACE("hw ctx# %d\n", gpsiDevInfo->hw_context);

    return new XglDpDevGs(device, fbInfo, gpsiDevInfo, cachep, this);
}


//
// Defining this dummy destructor eliminates the warning:
//     warning: virtual function XglDpMgrGs::~XglDpMgrGs() cannot
//     be inlined
//
XglDpMgrGs::~XglDpMgrGs(){}


//
// Fill in the inquiry information data structure.
//
void XglDpMgrGs::inquire(
    XglDrawable*,
    Xgl_inquire* gs_inq_info)
{
    TRACE("XglDpMgrGs::inquire()");

    static char fb_name[] = "Sun:GS";

    gs_inq_info->name   = fb_name;
    gs_inq_info->width  = fbInfo->width;
    gs_inq_info->height = fbInfo->height;
    gs_inq_info->depth  = fbInfo->depth;
    gs_inq_info->maximum_buffer = 1;                   // TODO: 2
    gs_inq_info->dga_flag = TRUE;
    gs_inq_info->pt_type.pt_dim_2d = TRUE;
    gs_inq_info->pt_type.pt_dim_3d = TRUE;
    gs_inq_info->pt_type.pt_type_int = TRUE;
    gs_inq_info->pt_type.pt_type_float = TRUE;
    gs_inq_info->pt_type.pt_type_double = FALSE;
    gs_inq_info->db_buffer_is_copy = FALSE;
    gs_inq_info->stereo = FALSE;
    gs_inq_info->picking = XGL_INQ_SOFTWARE;
    gs_inq_info->indexed_color = XGL_INQ_HARDWARE;
    gs_inq_info->hlhsr = XGL_INQ_HARDWARE;
    gs_inq_info->hlhsr_mode = XGL_HLHSR_Z_BUFFER;
    gs_inq_info->double_buffer = XGL_INQ_SOFTWARE;     // TODO: XGL_INQ_HARDWARE
    gs_inq_info->antialiasing = XGL_INQ_SOFTWARE;

    if (gs_inq_info->depth == 8) {
        gs_inq_info->color_type.index = TRUE;
        gs_inq_info->color_type.rgb = FALSE;           // TODO: ?
        gs_inq_info->true_color = XGL_INQ_SOFTWARE;
        gs_inq_info->depth_cueing = XGL_INQ_SOFTWARE;
        gs_inq_info->lighting = XGL_INQ_SOFTWARE;
        gs_inq_info->shading = XGL_INQ_SOFTWARE;

     } else { // 24bit
        gs_inq_info->color_type.index = FALSE;         // TODO: ?
        gs_inq_info->color_type.rgb   = TRUE;
        gs_inq_info->true_color = XGL_INQ_HARDWARE;
        gs_inq_info->depth_cueing = XGL_INQ_SOFTWARE;  // TODO: XGL_INQ_HARDWARE
        gs_inq_info->lighting = XGL_INQ_HARDWARE;
        gs_inq_info->shading = XGL_INQ_HARDWARE;
    }
}
