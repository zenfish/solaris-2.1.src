/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapRasterWin.cc	1.24	92/10/23 SMI"

#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/GlobalState.h"
#include "xgli/RasterWin.h"
#include "xgli/SysState.h"


Xgl_inquire* xgl_inquire(Xgl_sys_state sys_state, Xgl_obj_desc* desc)
{
    if (!sys_state) {
        XGLI_DI_ERROR((XglSysState*)sys_state, "di-174", XGL_SYS_STATE, NULL, NULL);
        return (Xgl_inquire*)NULL;
    } else {
        // set curOp
        ((XglSysState*) sys_state)->setCurOp(XGL_OP_XGL_INQUIRE);
    }

    return ((XglSysState*) sys_state)->inquire(desc);
}


void xgl_window_raster_resize(Xgl_win_ras  ras)
{
    Xgl_obj_type	 objType;
    XglSysState*         sys_state;
    XglRasterWin*        win_ras = (XglRasterWin*)ras;

    if (!win_ras) {
        XGLI_DI_ERROR((XglSysState*)NULL, "di-8", XGL_WIN_RAS,NULL,NULL);
        return;
    }

    sys_state = win_ras->getSysState();

    if ((objType = win_ras->getObjType()) != XGL_WIN_RAS) {
        XGLI_DI_ERROR(sys_state, "di-173", XGL_WIN_RAS,NULL,NULL);
        return;
    } else {
        ((XglSysState*) sys_state)->setCurOp(XGL_OP_XGL_WINDOW_RASTER_RESIZE);
    }

    win_ras->resize();
}


void xgli_window_raster_set(XglRasterWin* rasWin, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		rasWin->setApplicationData(va_arg(*vlist, void*));
		break;
	    case XGL_DEV_COLOR_MAP:
	    {
		Xgl_cmap color_map = va_arg(*vlist, Xgl_cmap);

		if (color_map != NULL)
		    rasWin->setCmap((XglCmap*)color_map);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_DEV_COLOR_MAP");
                break;
	    }
	    case XGL_DEV_COLOR_TYPE:
		rasWin->setColorType(va_arg(*vlist, Xgl_color_type));
		break;
	    case XGL_DEV_CONTEXTS:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_DEV_CONTEXTS");
		break;
	    case XGL_DEV_CONTEXTS_NUM:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_DEV_CONTEXTS_NUM");
		break;
	    case XGL_DEV_MAXIMUM_COORDINATES:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_DEV_MAXIMUM_COORDINATES");
		break;
	    case XGL_DEV_PICK_BUFFER_SIZE:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_DEV_PICK_BUFFER_SIZE");
		break;
            case XGL_DEV_REAL_COLOR_TYPE:
                XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
                        "XGL_DEV_REAL_COLOR_TYPE");
                break;
	    case XGL_RAS_DEPTH:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_RAS_DEPTH");
		break;
	    case XGL_RAS_HEIGHT:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_RAS_HEIGHT");
		break;
	    case XGL_RAS_WIDTH:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_RAS_WIDTH");
		break;
	    case XGL_RAS_RECT_LIST:
	    {
		Xgl_irect* rect_list = va_arg(*vlist, Xgl_irect*);

		if (rect_list != NULL)
		    rasWin->setRectList(rect_list);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_RAS_RECT_LIST");
                break;
	    }
	    case XGL_RAS_RECT_NUM:
		rasWin->setRectNum(va_arg(*vlist, Xgl_usgn32));
		break;
            case XGL_WIN_RAS_BACKING_STORE:
                rasWin->setBackingStore(va_arg(*vlist, Xgl_boolean));
                break;
	    case XGL_WIN_RAS_BUF_DISPLAY:
		rasWin->setBufDisplay(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_WIN_RAS_BUF_DRAW:
		rasWin->setBufDraw(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_WIN_RAS_BUF_MIN_DELAY:
		rasWin->setBufMinDelay(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_WIN_RAS_BUFFERS_ALLOCATED:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_WIN_RAS_BUFFERS_ALLOCATED");
		break;
	    case XGL_WIN_RAS_BUFFERS_REQUESTED:
		rasWin->setBuffersRequested(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_WIN_RAS_DESCRIPTOR:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_WIN_RAS_DESCRIPTOR");
		break;
	    case XGL_WIN_RAS_PIXEL_MAPPING:
	    {
		Xgl_usgn32* addr = va_arg(*vlist, Xgl_usgn32*);

		if (addr != NULL)
		    rasWin->setPixelMapping(addr);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_WIN_RAS_PIXEL_MAPPING");
                break;
	    }
	    case XGL_WIN_RAS_POSITION:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_WIN_RAS_POSITION");
		break;
            case XGL_WIN_RAS_STEREO_MODE:
		rasWin->setStereoMode(va_arg(*vlist, Xgl_stereo_mode));
		break;
	    case XGL_WIN_RAS_TYPE:
		XGLI_DI_RO_ATTR_ERROR(rasWin, XGL_WIN_RAS,
			"XGL_WIN_RAS_TYPE");
		break;
            // TODO: undocumented attributes used by SunPHIGS 2.0
            //            XGL_WIN_RAS_CLIP_UPDATE_FUNC
            //            XGL_WIN_RAS_CLIP_STATUS
            //            XGL_WIN_RAS_CLIP_RECT_NUM
            //            XGL_WIN_RAS_CLIP_RECT_LIST
            default:
	    {
		XglSysState*	sysState;
 
		sysState = rasWin->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_MEM_RAS, buf, NULL);
		}
	    }
	    break;
	}
	attr_val_num += 2;
    }
}


void xgli_window_raster_get(XglRasterWin* rasWin, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = rasWin->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = rasWin->getSysState();
            break;
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = rasWin->getObjType();
            break;
        case XGL_DEV_COLOR_MAP:
            *(XglCmap**) val = rasWin->getCmap();
            break;
        case XGL_DEV_COLOR_TYPE:
            *(Xgl_color_type*) val = rasWin->getColorType();
            break;
        case XGL_DEV_CONTEXTS:
            rasWin->getContexts(((XglContext**) val));
            break;
        case XGL_DEV_CONTEXTS_NUM:
            *(Xgl_usgn32*) val = rasWin->getContextNum();
            break;
        case XGL_DEV_MAXIMUM_COORDINATES:
            *(Xgl_pt_d3d*) val = rasWin->getMaximumCoordinates();
            break;
        case XGL_DEV_PICK_BUFFER_SIZE:
            *(Xgl_usgn32*) val = rasWin->getPickBufferSize();
            break;
        case XGL_DEV_REAL_COLOR_TYPE:
            *(Xgl_color_type*) val = rasWin->getRealColorType();
        case XGL_RAS_DEPTH:
            *(Xgl_usgn32*) val = rasWin->getDepth();
            break;
        case XGL_RAS_HEIGHT:
            *(Xgl_usgn32*) val = rasWin->getHeight();
            break;
        case XGL_RAS_WIDTH:
            *(Xgl_usgn32*) val = rasWin->getWidth();
            break;
        case XGL_RAS_RECT_LIST:
            rasWin->getRectList((Xgl_irect*)val);
            break;
        case XGL_RAS_RECT_NUM:
            *(Xgl_usgn32*) val = rasWin->getRectNum();
            break;
        case XGL_WIN_RAS_BACKING_STORE:
            *(Xgl_boolean*) val = rasWin->getBackingStore();
            break;
        case XGL_WIN_RAS_BUF_DISPLAY:
            *(Xgl_usgn32*) val = rasWin->getBufDisplay();
            break;
        case XGL_WIN_RAS_BUF_DRAW:
            *(Xgl_usgn32*) val = rasWin->getBufDraw();
            break;
        case XGL_WIN_RAS_BUF_MIN_DELAY:
            *(Xgl_usgn32*) val = rasWin->getBufMinDelay();
            break;
        case XGL_WIN_RAS_BUFFERS_ALLOCATED:
            *(Xgl_usgn32*) val = rasWin->getBuffersAllocated();
            break;
        case XGL_WIN_RAS_BUFFERS_REQUESTED:
            *(Xgl_usgn32*) val = rasWin->getBuffersRequested();
            break;
        case XGL_WIN_RAS_DESCRIPTOR:
            rasWin->getDescriptor(val);
            break;
        case XGL_WIN_RAS_PIXEL_MAPPING:
            rasWin->getPixelMapping((Xgl_usgn32*)val);
            break;
        case XGL_WIN_RAS_POSITION:
            *(Xgl_pt_i2d*) val = rasWin->getPosition();
            break;
        case XGL_WIN_RAS_TYPE:
            *(Xgl_window_type*) val = rasWin->getType();
            break;
        case XGL_WIN_RAS_STEREO_MODE:
            *(Xgl_stereo_mode*) val = rasWin->getStereoMode();
            break;
        default:
	    {
		XglSysState*	sysState;
 
		sysState = rasWin->getSysState();
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_WIN_RAS, NULL, NULL);
		}
	    }
	    break;
    }
}

