/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapRasterMem.cc	1.14	92/10/23 SMI"

#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/RasterMem.h"
#include "xgli/SysState.h"

class XglSysState;

void xgli_memory_raster_set(XglRasterMem* rasMem, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		rasMem->setApplicationData(va_arg(*vlist, void*));
		break;
	    case XGL_DEV_COLOR_MAP:
	    {
		Xgl_cmap color_map = va_arg(*vlist, Xgl_cmap);

		if (color_map != NULL)
		    rasMem->setCmap((XglCmap*)color_map);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_DEV_COLOR_MAP");
                break;
	    }
	    case XGL_DEV_COLOR_TYPE:
		rasMem->setColorType(va_arg(*vlist, Xgl_color_type));
		break;
	    case XGL_DEV_CONTEXTS:
		XGLI_DI_RO_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_DEV_CONTEXTS");
		break;
	    case XGL_DEV_CONTEXTS_NUM:
		XGLI_DI_RO_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_DEV_CONTEXTS_NUM");
		break;
	    case XGL_DEV_MAXIMUM_COORDINATES:
		XGLI_DI_RO_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_DEV_MAXIMUM_COORDINATES");
		break;
	    case XGL_DEV_PICK_BUFFER_SIZE:
		XGLI_DI_RO_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_DEV_PICK_BUFFER_SIZE");
		break;
            case XGL_DEV_REAL_COLOR_TYPE:
                XGLI_DI_RO_ATTR_ERROR(rasMem, XGL_MEM_RAS,
                        "XGL_DEV_REAL_COLOR_TYPE");
                break;
            case XGL_MEM_RAS_IMAGE_BUFFER_ADDR:
	    {
		Xgl_usgn32* addr = va_arg(*vlist, Xgl_usgn32*);

		if (addr != NULL)
		    rasMem->setImageBufferAddr(addr);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_MEM_RAS_IMAGE_BUFFER_ADDR");
                break;
	    }
            case XGL_MEM_RAS_Z_BUFFER_ADDR:
	    {
		Xgl_usgn32* addr = va_arg(*vlist, Xgl_usgn32*);

		if (addr != NULL)
		    rasMem->setZBufferAddr(addr);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_MEM_RAS_Z_BUFFER_ADDR");
                break;
	    }
	    case XGL_RAS_DEPTH:
		rasMem->setDepth(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_RAS_HEIGHT:
		rasMem->setHeight(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_RAS_WIDTH:
		rasMem->setWidth(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_RAS_RECT_LIST:
	    {
		Xgl_irect* rect_list = va_arg(*vlist, Xgl_irect*);

		if (rect_list != NULL)
		    rasMem->setRectList(rect_list);
		else
		    XGLI_DI_NULL_ATTR_ERROR(rasMem, XGL_MEM_RAS,
			"XGL_RAS_RECT_LIST");
                break;
	    }
	    case XGL_RAS_RECT_NUM:
		rasMem->setRectNum(va_arg(*vlist, Xgl_usgn32));
		break;
            default:
	    {
		XglSysState*	sysState;
 
		sysState = rasMem->getSysState();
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


void xgli_memory_raster_get(XglRasterMem* rasMem, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = rasMem->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = rasMem->getSysState();
            break;
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = rasMem->getObjType();
            break;
        case XGL_DEV_COLOR_MAP:
            *(XglCmap**) val = rasMem->getCmap();
            break;
        case XGL_DEV_COLOR_TYPE:
            *(Xgl_color_type*) val = rasMem->getColorType();
            break;
        case XGL_DEV_CONTEXTS:
            rasMem->getContexts(((XglContext**) val));
            break;
        case XGL_DEV_CONTEXTS_NUM:
            *(Xgl_usgn32*) val = rasMem->getContextNum();
            break;
        case XGL_DEV_MAXIMUM_COORDINATES:
            *(Xgl_pt_d3d*) val = rasMem->getMaximumCoordinates();
            break;
        case XGL_DEV_PICK_BUFFER_SIZE:
            *(Xgl_usgn32*) val = rasMem->getPickBufferSize();
            break;
        case XGL_DEV_REAL_COLOR_TYPE:
            *(Xgl_color_type*) val = rasMem->getRealColorType();
            break;
        case XGL_MEM_RAS_IMAGE_BUFFER_ADDR:
            *(Xgl_usgn32**) val = rasMem->getImageBufferAddr();
            break;
        case XGL_MEM_RAS_Z_BUFFER_ADDR:
            *(Xgl_usgn32**) val = rasMem->getZBufferAddr();
            break;
        case XGL_RAS_DEPTH:
            *(Xgl_usgn32*) val = rasMem->getDepth();
            break;
        case XGL_RAS_HEIGHT:
            *(Xgl_usgn32*) val = rasMem->getHeight();
            break;
        case XGL_RAS_WIDTH:
            *(Xgl_usgn32*) val = rasMem->getWidth();
            break;
        case XGL_RAS_RECT_LIST:
            rasMem->getRectList((Xgl_irect*)val);
            break;
        case XGL_RAS_RECT_NUM:
            *(Xgl_usgn32*) val = rasMem->getRectNum();
            break;
        default:
	    {
		XglSysState*	sysState;
 
		sysState = rasMem->getSysState();
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_MEM_RAS, NULL, NULL);
		}
	    }
	    break;
    }
}
