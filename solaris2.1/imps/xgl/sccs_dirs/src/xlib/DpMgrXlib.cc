
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpMgrXlib.cc 1.11     92/10/23 SMI"
 
#include <X11/Xlib.h>
#include "xgl/xgl.h"
#include "xgli/DrawableXlib.h"
#include "xgli/utils.h"
#include "DpMgrXlib.h" 
#include "DpDevXlib.h"

class XglRasterWin;

static char fb_name[] = "XLIB";


XglDpMgrXlib::~XglDpMgrXlib()
{
    // This function is here to avoid the generation of a default
    // offline static destructor by the compiler
}


XglDpDev* XglDpMgrXlib::createDpDev(XglDevice* device, Xgl_obj_desc*)
{
    TRACE("XglDpMgrXlib::createDpDev");

    return new XglDpDevXlib((XglRasterWin*)device);
}


void XglDpMgrXlib::inquire(XglDrawable* drawable, Xgl_inquire *inq_info)
{
    TRACE("XglDpMgrXlib::inquire");

    inq_info->name = fb_name;

    Xgl_X_window        user_win;
    drawable->getDescriptor((void*)&user_win);

    Display*            display = (Display *)user_win.X_display;
    Window              window = (Window)user_win.X_window;
    XWindowAttributes   w_attr;

    int event_base, error_base;

    // First get properties of root window
    XGetWindowAttributes(display, DefaultRootWindow(display), &w_attr);

    inq_info->dga_flag = FALSE;
    inq_info->width = w_attr.width;
    inq_info->height = w_attr.height;
    inq_info->pt_type.pt_dim_2d = FALSE;
    inq_info->pt_type.pt_dim_3d = FALSE;
    inq_info->pt_type.pt_type_int = FALSE;
    inq_info->pt_type.pt_type_float = FALSE;
    inq_info->pt_type.pt_type_double = FALSE;
    inq_info->hlhsr_mode = XGL_HLHSR_NONE;
    inq_info->picking = XGL_INQ_SOFTWARE;
    inq_info->double_buffer = XGL_INQ_HARDWARE;
    inq_info->depth_cueing = XGL_INQ_SOFTWARE;
    inq_info->lighting = XGL_INQ_SOFTWARE;
    inq_info->shading = XGL_INQ_SOFTWARE;
    inq_info->hlhsr = XGL_INQ_SOFTWARE;
    inq_info->antialiasing = XGL_INQ_SOFTWARE;
    inq_info->stereo = FALSE;

    // Does the server support doble buffering?
    if (XmbufQueryExtension(display, &event_base, &error_base))
        inq_info->maximum_buffer = 2;     // server supports multi buffers
    else
        inq_info->maximum_buffer = 1;

    inq_info->db_buffer_is_copy = FALSE;    // don't know what this is !!

    // Get properties of user window
    XGetWindowAttributes(display, window, &w_attr);
    inq_info->depth = w_attr.depth;
    switch(w_attr.visual->c_class) {
        case StaticGray:
        case GrayScale:
        case StaticColor:
        case PseudoColor:
            inq_info->color_type.index = TRUE;
            inq_info->color_type.rgb = FALSE;
            inq_info->indexed_color = XGL_INQ_HARDWARE;
            inq_info->true_color = XGL_INQ_SOFTWARE;
            break;
        case TrueColor:
        case DirectColor:
            inq_info->color_type.index = FALSE;
            inq_info->color_type.rgb = TRUE;
            inq_info->indexed_color = XGL_INQ_SOFTWARE;
            inq_info->true_color = XGL_INQ_HARDWARE;
            break;
        default:
            // TODO - error messasges
            break;
    }
}
