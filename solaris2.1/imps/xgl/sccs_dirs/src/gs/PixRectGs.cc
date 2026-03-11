/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PixRectGs.cc	1.8	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Drawable.h"
#include "PixRectGs.h"
#include "DpDevGs.h"
#include "DpCtxGs.h"
#include "GsMac.h"


// Macro to compute the unsigned char given a linebytes in bytes and a
// x, y in pixels.  This macro assumes there are 4 bytes per pixel which
// is true on the cg12 in True Color 24 bit mode.
//
#define XGLI_GS_GPSI_COMPUTE_COLOR24_PIXEL_ADDR(fb_info, pix_x, pix_y)  \
    ((Xgl_usgn32 *)(fb_info->fb_base + 					\
		   ((pix_y) * fb_info->linebytes) + (4 * (pix_x))))

//
// Macro to compute the unsigned char given a linebytes in bytes and a
// x, y in pixels.
//
#define XGLI_GS_GPSI_COMPUTE_COLOR8_PIXEL_ADDR(fb_info, pix_x, pix_y)   \
    ((Xgl_usgn8 *)(fb_info->fb_base + 					\
		   ((pix_y) * fb_info->linebytes) + (pix_x)))


extern int xgli_gs_gpsi_sync(Shmem_t*, int);



Xgl_usgn32 
XglPixRectGs::getValue(
    Xgl_usgn32 x, 
    Xgl_usgn32 y) const
{
    TRACE("XglPixRectGs::getValue()");

    Xgl_usgn32 pixel;
    XglDrawable* dr = gpsiDevInfo->drawable;

    if (gpsiDevInfo) {
	//
        // Should have already had a post. 
	// Just in case post GPSI buffer, if necessary.
	//
	if (gpsiDevInfo->current_ptr != gpsiDevInfo->current_empty_ptr)
            xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);

	//
        // Wait for GS to finish.
	//
        xgli_gs_gpsi_sync(gpsiDevInfo->shmem_base, gpsiDevInfo->ioctl_fd);
    }

    if (gpsiDevInfo->is24bit) {
        //
        // Physical hardware address of pixel.
        //
        Xgl_usgn32* pix_addr = XGLI_GS_GPSI_COMPUTE_COLOR24_PIXEL_ADDR(
					    fbInfo,
	                                    x + dr->getWindowX(),
                                            y + dr->getWindowY());
	//
	// Read the pixel.
	//
	pixel = *pix_addr;

    } else { // 8bit
        //
        // Physical hardware address of pixel.
        //
        Xgl_usgn8* pix_addr = XGLI_GS_GPSI_COMPUTE_COLOR8_PIXEL_ADDR(
					    fbInfo,
	                                    x + dr->getWindowX(),
                                            y + dr->getWindowY());
	//
	// Read the pixel.
	//
	pixel = (Xgl_usgn32)*pix_addr;

    }

    return pixel;
}


//
// Fastest way to make a point. After running some tests on a SS2GS:
//
//     Memory mapped (but no way double buffering could work properly):
//     (sccs revision 1.3)
//     2D setValue()'s per second: 27,926
//     3D setValue()'s per second:  8,092
//
//     Drawn as GPSI polylines (sccs revision 1.4):
//     2D setValue()'s per second:  5,010
//     3D setValue()'s per second:  8,300
//
//     GP1_MARKER_PHIGS_DOT (sccs revision 1.5):
//     2D setValue()'s per second:  9,390
//     3D setValue()'s per second:  7,078
//
void
XglPixRectGs::setValue(
    Xgl_usgn32 x, 
    Xgl_usgn32 y, 
    Xgl_usgn32 pixel)
{
    TRACE("XglPixRectGs::setValue()");

    register Shmem_t*    sp;
    Xgl_pt_f3d           flt_pt;
    int                  byte_usage;
    register Xgl_boolean ctx_3d = (gpsiDevInfo->flags & THREE_D_CTX);

    flt_pt.x = x;
    flt_pt.y = y;

    if (gpsiDevInfo->ras->getDepth() == 8)
	pixel = pixel | (pixel << 8) | (pixel << 16);

    //
    //  Work out how many points we can write into the current buffer.
    //  The header is broken down:
    //          color command:          4 bytes
    //          color:                  2
    //         	GP1_XF_POINT_FLT_2D:	2
    //         	scale:			2
    //          offset:                 4
    //         	GP1_MARKER_PHIGS_DOT	2
    //         	number of points	2
    //
    byte_usage = 6;                 // For the color.
    byte_usage += (ctx_3d) ? 6 : 4; // For the points.
    XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, 12 * sizeof(Shmem_t) + byte_usage);

    sp = gpsiDevInfo->current_ptr;

    //
    // Send the color.
    //
    *sp++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_PACK;
    GP1_PUT_I(sp, pixel);

    *sp++ = (ctx_3d) ? GP1_XF_POINT_FLT_3D : GP1_XF_POINT_FLT_2D;
    *sp++ = 1;                                  // GS scale.
    *sp++ = 0;
    *sp++ = 0;
    *sp++ = GP1_MARKER_PHIGS_DOT;               // GS marker type.
    *sp++ = 1;                                  // GS number of points.

    GP1_PUT_F(sp, flt_pt.x);
    GP1_PUT_F(sp, flt_pt.y);
    if (ctx_3d) {
        flt_pt.z = 0.0;
        GP1_PUT_F(sp, flt_pt.z);
    }

    gpsiDevInfo->current_ptr = sp;
}


//
// This method passes DpDev level frame buffer info to the PixRectGs
// class. The first, third and forth arguments are not required. These
// agruments are only there to be consistant with XglPixRectMem::reassign()
//
void
XglPixRectGs::reassign(
    void*,                         // baseAddrs for PixRectMem
    Xgl_usgn32  win_width,
    Xgl_usgn32  win_height,
    Xgl_usgn32  win_depth,         
    Xgl_usgn32)                    // linebytes for PixRectMem
{
    this->setWrapOriginX(0);
    this->setWrapOriginY(0);

    width  = win_width;
    height = win_height;
    depth = win_depth;

    //
    // TRUE if pixels are accessible through memory mapping.
    // Not accessable as memory since we have our own PixRectGs class.
    //
    isMemoryFlag = FALSE;
}


//
// Memory maps cursor to the frame buffer.
//
void
xgliCursorRopGs(
    XglDevice* device, 
    int x, int y, int width, int height, int depth, 
    int        linebytes, 
    caddr_t    memptr,
    caddr_t) // client_data)
{
    TRACE("xgliCursorRopGs()");

    //
    // Copy width x height region of pixels addressed by memptr to 
    // coordinates (x,y) within the device.  The drawable has already 
    // been locked. (x,y) coordinates are relative to the screen, not 
    // the window.
    //

    register int        i, j;
    register Xgl_usgn8* ptr;
    register Xgl_usgn8* base = (Xgl_usgn8 *)memptr;
    register Cg12_info* fbInfo = ((XglDpDevGs*)device->getDpDev())->getFbInfo();

    for(j = 0; j < height; ++j) {
        ptr = base;
        for(i = 0; i < width; ++i) {
	    //
            // Here is the equivalent of what we want to do:
	    //   pixel(x+i,y+j) = *ptr++;
	    //
            // pix_addr is the physical hardware address of pixel.
	    //
            if (depth == 8) {
                Xgl_usgn8* pix_addr = XGLI_GS_GPSI_COMPUTE_COLOR8_PIXEL_ADDR(
					             fbInfo,
	                                             x+i, y+j);
                *pix_addr = (Xgl_usgn8)*ptr++;

            } else { // 24bit
                Xgl_usgn32* pix_addr = XGLI_GS_GPSI_COMPUTE_COLOR24_PIXEL_ADDR(
					             fbInfo,
	                                             x+i, y+j);
                *pix_addr = *ptr++;
            }
        }
        base += linebytes;
    }
}
