/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsDblBuff.cc 1.8     92/10/23 SMI"        /* SOURCE       */

#ifdef _SOLARIS1
#  include <sys/ioctl.h>
#  include <sun/fbio.h>
#else
#  include <unistd.h>
#  include <sys/fbio.h>
#endif
#include "xgli/RasterWin.h"
#include "xgli/DrawableClient.h"
#include "DpDevGs.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"

void xgli_gs_gpsi_set_draw_buffer(Gpsi_dev_info *dp,
                                  int            draw_buffer)
{
    register Shmem_t *sp;
    int      planes;

    XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof(Shmem_t)+sizeof(int));
    sp = dp->current_ptr;
    *sp++ = GP3_SET_DB_PLANES_RGB;
    if (draw_buffer == 0)
        planes = 0xf0f0f0;
    else    
        planes = 0x0f0f0f;
    GP1_PUT_I(sp, planes);
    dp->current_ptr = sp;
}

void xgli_gs_gpsi_set_display_buffer(Gpsi_dev_info *dp,
                                     int            draw_buffer)
{
    register Shmem_t *sp;
    int      planes;

    XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof(Shmem_t)+sizeof(int));
    sp = dp->current_ptr;
    *sp++ = GP3_SET_DB_PLANES_RGB;
    if (draw_buffer == 0)
        planes = 0x0f0f0f;
    else    
        planes = 0xf0f0f0;
    GP1_PUT_I(sp, planes);
    dp->current_ptr = sp;
}

void xgli_gs_gpsi_dbuf_off(Gpsi_dev_info *dp)
{
  register Shmem_t  *ptr;
           int       plane_mask = 0xFFFFFF;

  XGLI_GS_GPSI_MAKE_ROOM (dp, 2 * sizeof (Shmem_t) + sizeof (int));


  ptr = dp->current_ptr;

  *ptr++ = GP2_SET_DITHER | 0;
  *ptr++ = GP3_SET_DB_PLANES_RGB;
  GP1_PUT_I (ptr, plane_mask);

  dp->current_ptr = ptr;
}


void xgli_gs_gpsi_dbuf_on(Gpsi_dev_info *dp)
{
  XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof (Shmem_t));
  *dp->current_ptr++ = GP2_SET_DITHER | 1;
}


static int xgli_gpsi_24bit_restore(XglDrawableClient*);
static int xgli_gpsi_db_visfunc();


Xgl_usgn32  XglDpDevGs::setBuffersRequested(
    Xgl_usgn32		num)
{
    XglDrawableClient* 	drawable = (XglDrawableClient*) ras->getDrawable();

    //
    //  Temp - disable double-buffering
    //
    num = 1;

    //
    //  See if the number requested is the same as the current number set.
    //
    if (num == ras->getBuffersAllocated())
	return(num);

    switch(num) {
      case 0:
	// TODO: error
	return(1);

      case 1:

	//
	//  Switch from double to single buffering.
	//
	drawable->unGrabBuffers();
        CG12_SET_REG_TO_COLOR24(fbInfo);
        CG12_SAVE_REG(fbInfo);
        xgli_gpsi_24bit_restore(drawable);
        break;

      case 2:

	//
	//  Switch from single to double - this is only supported on 24bit
	//  rasters.
	//
	if (fbInfo->is24bit) {
	    if (! drawable->grabBuffers(2)) {
		// TODO: error
		return(1);
	    }

	    //
	    //  Start with draw == display == 0
	    //
	    drawBuffer = displayBuffer = CG12_DBL_BUFF_0;
	    drawable->setReadBuffer(CG12_DBL_BUFF_0, NULL, 0);
            drawable->setWriteBuffer(CG12_DBL_BUFF_0, NULL, 0);
            CG12_SET_REG_TO_DRAW_DBL_0(fbInfo);
            CG12_SAVE_REG(fbInfo);

	    //
	    //  Set the WID to show buffer 0.
	    //
	    drawable->setDisplayBuffer(CG12_DBL_BUFF_0,
						xgli_gpsi_db_visfunc, 0);
	    return(2);
	}
	break;
      default:
	// TODO error
	break;
    }
    return(num);
}


int xgli_gpsi_24bit_restore(
    XglDrawableClient*	drawable)
{
    struct fb_wid_item  wid_item;
    struct fb_wid_list  wid_list;

    wid_item.wi_index = (int) drawable->dbGetWid();
    wid_item.wi_type  = 0;
    wid_item.wi_attrs = (1 << CG12_WID_24_BIT);
    wid_item.wi_values[CG12_WID_24_BIT] = 8;
 
    wid_list.wl_flags = 0;
    wid_list.wl_count = 1;
    wid_list.wl_list  = &wid_item;

    return(0);
}


int xgli_gpsi_db_visfunc()
{
    return(0);
}
