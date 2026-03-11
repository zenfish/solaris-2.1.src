/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLibGs.cc	1.21	92/10/23 SMI"	/* SOURCE	*/

#include <sys/fcntl.h>
#include <sys/mman.h>

#ifdef _SOLARIS1
#include <sun/fbio.h>
#include <sun/gpio.h>
#else
#include <stdlib.h>
#include <unistd.h>		// required by ioctl()
#include <sys/ioctl.h>
#include <sys/fbio.h>
#include <sys/gpio.h>
#endif

#include "xgli/Drawable.h"
#include "xgli/SysState.h" 	//for XGLI_*ERROR()
#include "DpLibGs.h"
#include "DpMgrGs.h"
#include "GsInfo.h"
#include "GsMac.h"

class XglDrawable;

extern "C" XglPipeLib*   xgl_create_PipeLib();

Cg12_info* xgli_gs_device_init(const char*, int, int); 
void       xgli_gs_device_free(Cg12_info*);

//
// Interface routine called after pipeline loading
//

XglPipeLib* xgl_create_PipeLib()
{
    TRACE("GS: XglPipeLib* xgl_create_PipeLib()");

    return new XglDpLibGs();
}


XglDpMgr* XglDpLibGs::getDpMgr(Xgl_obj_type, XglDrawable *drawable)
{
    // I can only create one type of device, so I don't care about
    // Xgl_obj_type.

    // TODO: Add in multiple frame buffer handling
    // I would only have one DpMgr for now

    if (dpMgr)
        return dpMgr;
    else {
	int          color_24bit;
	const char  *device_name = drawable->getDeviceName();
	int          device_fd   = drawable->getDevFd();

        switch(drawable->getWindowDepth()) {
            case 8:
                color_24bit= FALSE;
                break;
            case 24:
                color_24bit = TRUE;
                break;
            default:
		//
                // Other depths supported by the GS are 1 (old boards 
                // have a 1 bit overlay) and 4, neither of which we want 
                // to write scan-converters for (ie. let xlib do it).
		// Returning 0 to the core code should signal them to fire
		// up the xlib driver.
		//
                return 0;
	}
        
        fbInfo = xgli_gs_device_init(device_name, device_fd, color_24bit);
	if (!fbInfo) {
            XGLI_GS_TRACE("XglDpLibGs::getDpMgr -- ", "");
            XGLI_GS_TRACE("allocating fbInfo, opening %s, ", device_name);
            XGLI_GS_TRACE("(fd: %d)\n", device_fd);
	}

        // Create XglDpMgrGs object and initialize
        XglDpMgrGs* gs_dev = new XglDpMgrGs(fbInfo);

        return (dpMgr = gs_dev);
    }
}


XglDpLibGs::~XglDpLibGs(void)
{
    TRACE("XglDpLibGs::~XglDpLibGs -- free fbInfo");
    xgli_gs_device_free(fbInfo);
}


Cg12_info* 
xgli_gs_device_init(const char *fb_name, int fb_fd, int color_24bit) {

    Cg12_info	    *fb_info;
    Xgl_boolean     is_hr = FALSE;
    caddr_t         va, va1;        // Virtual mmap address
    Xgl_usgn32      fb_mmapoffset, fb_mmapsize;
    Xgl_usgn32      shmem_mmapoffset, shmem_mmapsize;
    struct  fbgattr fbd_gattr;
    struct  fbinfo  hw_info;
    Xgl_sgn32       hw_fb_type = XGLI_FB_TYPE_CG12;

    if ((fb_fd < 0) && (fb_name != NULL)) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-9",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    fb_info = (Cg12_info *)malloc(sizeof(Cg12_info));
    if (fb_info == NULL) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-1",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    //
    // Get frame buffer hardware "type" attributes.
    //
    fb_info->fb_fd = fb_fd;
    if (ioctl(fb_fd, FBIOGATTR, (caddr_t)&fbd_gattr) == -1) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-19",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    //
    // Verify this driver is of appropriate type.
    //
    if (fbd_gattr.real_type != hw_fb_type) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-9",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    //
    // Get frame buffer hardware "info" attributes.
    //
    // hw_info = {0, 0, 0, 0, NULL, 0}; TODO remove if no problems?
    if (ioctl(fb_fd, FBIOGINFO, (caddr_t)&hw_info) == -1) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-19",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    //
    // Check if high res.
    //
    if (fbd_gattr.fbtype.fb_width == WIDTH_HR)
        is_hr = TRUE;

    fb_info->cg_index = hw_info.fb_unit;
    
    fb_mmapsize    = (is_hr ?  CG12_FBCTL_SIZE_HR : CG12_FBCTL_SIZE);
    fb_mmapoffset   = 0;

    va =  mmap((caddr_t) 0, (int)fb_mmapsize,
        PROT_READ | PROT_WRITE, MAP_PRIVATE,
        fb_fd, fb_mmapoffset);
    if (va ==  (caddr_t) -1) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-19",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }
    //
    // Basic virtual mmap address.
    // This basic address is converted to 8/24 bit color mapping in 
    // XglDpDevGs::setCmap().
    //
    fb_info->va = va;

    fb_info->overlay = (Xgl_usgn8 *) (va + 
			(is_hr ? CG12_VOFF_OVERLAY_HR : CG12_VOFF_OVERLAY));

    fb_info->hw_fb_type = hw_fb_type;
    fb_info->length  = fb_mmapsize;
    fb_info->width   = fbd_gattr.fbtype.fb_width;
    fb_info->height  = fbd_gattr.fbtype.fb_height;
    fb_info->is_hr = is_hr;
    fb_info->is24bit = color_24bit;
    fb_info->hw_ctx_count = 0;    // cg12 supports up to 12 hw contexts.

    fb_info->zbuf_base = (Xgl_usgn16 *)(va + 
			  (is_hr ? CG12_VOFF_ZBUF_HR : CG12_VOFF_ZBUF));
    fb_info->zbuf_width = fb_info->width;

    fb_info->ctl_sp  = (struct cg12_ctl_sp *)(va + 
			(is_hr ? CG12_VOFF_CTL_HR : CG12_VOFF_CTL));

    //
    // mmap shared memory
    //
    shmem_mmapsize = CG12_SHMEM_SIZE;
    shmem_mmapoffset = (is_hr ? CG12_VOFF_SHMEM_HR : CG12_VOFF_SHMEM);

    va1 =  mmap((caddr_t) 0, (int)shmem_mmapsize,
        PROT_READ | PROT_WRITE, MAP_SHARED,
        fb_fd, shmem_mmapoffset);
    if (va1 ==  (caddr_t) -1) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-19",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    fb_info->shmem_mmapsize = shmem_mmapsize;   
    fb_info->gp_shmem = (char *) va1;

    //
    // Get the true minor device number (needed by gp_alloc).
    //
    if (ioctl(fb_fd, GP1IO_GET_TRUMINORDEV, (caddr_t)&fb_info->minordev) == -1){
	XGLI_DI_ERROR((XglSysState*)NULL,"di-19",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

/* TODO remove?
    if (color_24bit) {
	//
        // Set up for 24 bit color register access.
	//
        fb_info->depth   = 32;

        fb_info->fb_base = (Xgl_usgn8 *) (va + 
			    (is_hr ? CG12_VOFF_COLOR24_HR : CG12_VOFF_COLOR24));
        fb_info->linebytes  = 4 * fb_info->width;

	//
        // Set registers to 24 bit color.
	//
	// CG12_SET_REG_TO_COLOR24(fb_info)
        // CG12_SAVE_REG(fb_info)

    } else {
	//
        // Set up for 8 bit color register access.
	//
        fb_info->depth   = 8;
        fb_info->fb_base = (Xgl_usgn8 *) (va + 
			    (is_hr ? CG12_VOFF_COLOR8_HR : CG12_VOFF_COLOR8));
        fb_info->linebytes  = fb_info->width;

	//
        // Set registers to 8 bit color.
	//
	// CG12_SET_REG_TO_COLOR8(fb_info)
        // CG12_SAVE_REG(fb_info)
    }
*/
    return(fb_info);
}


void
xgli_gs_device_free(Cg12_info *fb_info)
{
    //
    // unmap the memory.
    //
    if (munmap((caddr_t)fb_info->overlay, (int)fb_info->length) == -1) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-20",XGL_WIN_RAS,NULL,NULL);
    }

    if (fb_info->shmem_mmapsize > 0) {
        if (munmap(fb_info->gp_shmem, (int)fb_info->shmem_mmapsize) == -1) {
	    XGLI_DI_ERROR((XglSysState*)NULL,"di-20",XGL_WIN_RAS,NULL,NULL);
        }
    
    }
    fb_info->gp_shmem = NULL;
    free((char*)fb_info);
}
