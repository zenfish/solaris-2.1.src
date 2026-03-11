/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapCmap.cc	1.16	92/10/23 SMI"	/* SOURCE	*/

#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/Cmap.h"
#include "xgli/SysState.h"

//
// XglCmap* cmap will be assumed
//    1) non-null
//    2) of type XglCmap
//
// (responsibility of the caller)

void xgli_cmap_set(XglCmap* cmap, va_list* vlist)
{
    Xgl_attribute        att_type;
    Xgl_usgn32           attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		cmap->setApplicationData(va_arg(*vlist, void*));
		break;
	    case XGL_CMAP_COLOR_CUBE_BSIZE:
		cmap->setColorCubeBsize(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CMAP_COLOR_CUBE_GSIZE:
		cmap->setColorCubeGsize(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CMAP_COLOR_CUBE_RSIZE:
		cmap->setColorCubeRsize(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CMAP_COLOR_CUBE_SIZE:
	    {
		Xgl_usgn32*	sizes = va_arg(*vlist, Xgl_usgn32*);

		if (sizes != NULL)
		    cmap->setColorCubeSize(sizes);
		else
		    XGLI_DI_NULL_ATTR_ERROR(cmap, XGL_CMAP,
			"XGL_CMAP_COLOR_CUBE_SIZE");
		break;
	    }
	    case XGL_CMAP_COLOR_MAPPER:
                cmap->setColorMapper(
                    (void (*)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean))
                    va_arg(*vlist, void*));
                break;
	    case XGL_CMAP_INVERSE_COLOR_MAPPER:
                cmap->setInverseColorMapper(
                    (void (*)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean))
                    va_arg(*vlist, void*));
                break;
	    case XGL_CMAP_COLOR_TABLE:
            {
                Xgl_color_list* pclist = va_arg(*vlist, Xgl_color_list*);

		if (pclist != NULL) cmap->setColorTable(*pclist);
		else
		    XGLI_DI_NULL_ATTR_ERROR(cmap, XGL_CMAP,
			"XGL_CMAP_COLOR_TABLE");
		break;
            }
	    case XGL_CMAP_COLOR_TABLE_SIZE:
		cmap->setColorTableSize(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CMAP_MAX_COLOR_TABLE_SIZE:
                XGLI_DI_RO_ATTR_ERROR(cmap, XGL_CMAP,
			"XGL_CMAP_MAX_COLOR_TABLE_SIZE");
                break;
	    case XGL_CMAP_DITHER_MASK:
                cmap->setDitherMask(
                    (const Xgl_usgn32* const*)va_arg(*vlist, void*));
		break;
	    case XGL_CMAP_DITHER_MASK_N:
                XGLI_DI_RO_ATTR_ERROR(cmap, XGL_CMAP,
			"XGL_CMAP_DITHER_MASK_N");
                break;
	    case XGL_CMAP_NAME:
		cmap->setName(va_arg(*vlist, Xgl_usgn32));
                break;
	    case XGL_CMAP_RAMP_LIST:
            {
		Xgl_segment* seg = va_arg(*vlist, Xgl_segment*);

		if (seg != NULL) cmap->setRampList(seg);
		else
		    XGLI_DI_NULL_ATTR_ERROR(cmap, XGL_CMAP,
			"XGL_CMAP_RAMP_LIST");
		break;
            }
		break;
	    case XGL_CMAP_RAMP_NUM:
		cmap->setRampNum(va_arg(*vlist, Xgl_usgn32));
		break;
            default:
		{
		    XglSysState*        sysState; 
 
		    sysState = cmap->getSysState(); 
		    if (sysState->getErrorDetection()) {
			char buf[20];
			XGLI_ERR_INT_TO_STR(buf, attr_val_num);
			XGLI_DI_ERROR(sysState, "di-126", XGL_CMAP,
				buf, NULL);
		    }
		}
                break;
        }
        attr_val_num += 2;
    }
}


void xgli_cmap_get(XglCmap* cmap, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = cmap->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = cmap->getSysState();
            break;
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = cmap->getObjType();
            break;
        case XGL_CMAP_COLOR_CUBE_BSIZE:
            *((Xgl_usgn32*) val) = cmap->getColorCubeBsize();
            break;
        case XGL_CMAP_COLOR_CUBE_GSIZE:
            *((Xgl_usgn32*) val) = cmap->getColorCubeGsize();
            break;
        case XGL_CMAP_COLOR_CUBE_RSIZE:
            *((Xgl_usgn32*) val) = cmap->getColorCubeRsize();
            break;
        case XGL_CMAP_COLOR_CUBE_SIZE:
            cmap->getColorCubeSize((Xgl_usgn32*) val);
            break;
        case XGL_CMAP_COLOR_MAPPER:
            *((void (**)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean)) val)
                = cmap->getColorMapper();
            break;
        case XGL_CMAP_INVERSE_COLOR_MAPPER:
            *((void (**)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean)) val)
                = cmap->getInverseColorMapper();
            break;
        case XGL_CMAP_COLOR_TABLE:
            cmap->getColorTable(*(Xgl_color_list*) val);
            break;
        case XGL_CMAP_COLOR_TABLE_SIZE:
            *(Xgl_usgn32*)val = cmap->getColorTableSize();
            break;
        case XGL_CMAP_MAX_COLOR_TABLE_SIZE:
            *(Xgl_usgn32*)val = cmap->getMaxColorTableSize();
            break;
        case XGL_CMAP_DITHER_MASK:
            cmap->getDitherMask((Xgl_usgn32**) val);
            break;
        case XGL_CMAP_DITHER_MASK_N:
            *((Xgl_usgn32*) val) = cmap->getDitherMaskN();
            break;
        case XGL_CMAP_NAME:
            *(Xgl_usgn32*)val = cmap->getName();
            break;
        case XGL_CMAP_RAMP_NUM:
            *(Xgl_usgn32*)val = cmap->getRampNum();
            break;
        case XGL_CMAP_RAMP_LIST:
            cmap->getRampList((Xgl_segment*) val);
            break;
        default:
	    {
		XglSysState*        sysState; 
 
		sysState = cmap->getSysState(); 
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_CMAP, NULL, NULL);
		}
	    }
            break;
    }
}    
