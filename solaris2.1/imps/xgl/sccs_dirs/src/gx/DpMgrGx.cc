/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpMgrGx.cc	1.24	92/10/23 SMI"	/* SOURCE	*/

#include <sys/mman.h> // for munmap()

#include "xgli/utils.h"
#include "xgli/RasterWin.h"
#include "xgli/Cmap.h"
#include "xgli/SysState.h" //for XGLI_ERROR
#include "DpMgrGx.h" 
#include "DpDevGx.h"
#include "GxRegs.h"
#include "GxMac.h"


void XglDpMgrGx::inquire(XglDrawable*, Xgl_inquire* inq)
{
    TRACE("XglDpMgrGx::inquire");
    static char xgliGxInqName[] = "Sun:GX";

    //don't need to check to see if inq == NULL; di code does it for you
    inq->name = xgliGxInqName;
    inq->dga_flag = TRUE;
    inq->color_type.index = 1;
    inq->depth = 8;
    inq->width = getFbWid();
    inq->height = getFbHt();
    if(getHwDbuf()) //h/w double buffering supported?
	inq->maximum_buffer = 2;
    else
	inq->maximum_buffer = 1;
    inq->db_buffer_is_copy = TRUE; //copys to do double buffering
    inq->pt_type.pt_dim_2d = 1;
    inq->pt_type.pt_dim_3d = 1;
    inq->pt_type.pt_type_int = 1;
    inq->pt_type.pt_type_float = 1;
    inq->hlhsr_mode = XGL_HLHSR_NONE;
    inq->picking = XGL_INQ_SOFTWARE; //TODO change to hardware when done by GX
    if(getHwDbuf()) //hw dbuff available on this Gx?
	inq->double_buffer = XGL_INQ_HARDWARE;
    else
	inq->double_buffer = XGL_INQ_SOFTWARE;

    inq->indexed_color = XGL_INQ_HARDWARE;
    inq->true_color = XGL_INQ_SOFTWARE;
    inq->depth_cueing = XGL_INQ_SOFTWARE; //TODO change to h/wa when done by GX
    inq->lighting = XGL_INQ_SOFTWARE;
    inq->shading = XGL_INQ_SOFTWARE;
    inq->hlhsr = XGL_INQ_SOFTWARE;
    inq->antialiasing = XGL_INQ_SOFTWARE;
    inq->stereo = FALSE;
}

XglDpDev* XglDpMgrGx::createDpDev(XglDevice* device, Xgl_obj_desc*)
{
    TRACE("XglDpMgrGx::createDpDev");
    XglDpDevGx* dev = new XglDpDevGx(this, device);

    //Need to override virtual functions here to handle device attributes
    //Look up class hierarchy and check XGL_DEV_* to figure out which ones
    //to use.

    dev->rasWin = (XglRasterWin *)device;


    TRACE("	initialize device attributes");
    dev->cMap = dev->rasWin->getCmap(); // initialize current colormap
    TRACE("	cmap done");

    dev->dbufWin = 1; //default, no double buffering
    dev->drawBuf = 0; //read and write to buffer 0 //TODO: or 3; write to 0 and 1?
    dev->dispBuf = 0; //display buffer 0

    return dev;
}



XglDpMgrGx::XglDpMgrGx()
{
    TRACE("XglDpMgrGx::XglDpMgrGx");

    // any basic setting of XglDpMgrGx state should go here:

    fbc = NULL; // get all pointers null for unmapping
    tec = NULL;
    frameBuf = NULL;
    gxConfig = 0;
    lastDrawable = NULL ;
    fbname = NULL ;
    next = NULL ;

    fcolor = 0;
    bcolor = 0;
    planemask = 0;
    rasterop = XGL_ROP_COPY;
    buffs = ~0; //a value that is guaranteed to change
    teczclip = 0; //z view clipping initially turned off
    // from xgli_cg6_initialize_cached_data() in Xgl-2.0

    cached_data.cliprect = NULL;
    cached_data.last_prim_op = XGL_OP_LAST;    // never an op
    cached_data.rop = -1;		       // cannot be a legit rop
    cached_data.bg_index = -1;		       // indexes are 0-255
    cached_data.clipcheck = -1;		       //can't be a legit TEC_CLIPCHECK
    cached_data.pt_type = (Xgl_pt_type)99999;  // not presently a point type
    cached_data.pat_loaded = CG6_PAT_LOADED_INIT; // no pattern loaded
}

XglDpMgrGx::~XglDpMgrGx()
{

    TRACE("XglDpMgrGx::~XglDpMgrGx");

    if(fbname != NULL)
	free(fbname);

    //might as well keep going
    if((munmap((caddr_t)fbc, GX_BLOCK)) == -1) { //TODO should systate = NULL?
	XGLI_ERROR((XglSysState*)NULL, XGL_ERROR_NONRECOVERABLE,
		   XGL_ERROR_SYSTEM, "gx-8", XGL_WIN_RAS, NULL, NULL);
    } else {
	TRACE("unmapped GX registers");
    }
    //might as well keep going
    if((munmap((caddr_t)frameBuf, (int)fbSize)) == -1) {//TODO systate = NULL?
	XGLI_ERROR((XglSysState*)NULL, XGL_ERROR_NONRECOVERABLE,
		   XGL_ERROR_SYSTEM, "gx-8", XGL_WIN_RAS, NULL, NULL);
    } else {
	TRACE("unmapped GX dumb frame buffer");
    }
}
