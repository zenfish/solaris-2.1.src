/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapMipMapTexture.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


#include <stdarg.h>
  
#include <xgl/xgl.h>
#include "xgli/MipMapTexture.h"
#include "xgli/SysState.h"


class XglRasterMem;

void xgli_mipmap_texture_set(XglMipMapTexture* texture, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;
    while (att_type = va_arg (*vlist, Xgl_attribute)) {
	switch (att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		texture->setApplicationData (va_arg (*vlist, void*));
		break;
	    case XGL_MIPMAP_TEXTURE_DEPTH:
		XGLI_DI_RO_ATTR_ERROR(texture, XGL_MIPMAP_TEXTURE,
			"XGL_MIPMAP_TEXTURE_DEPTH");
		break;
	    case XGL_MIPMAP_TEXTURE_HEIGHT:
		XGLI_DI_RO_ATTR_ERROR(texture, XGL_MIPMAP_TEXTURE,
			"XGL_MIPMAP_TEXTURE_HEIGHT");
		break;
	    case XGL_MIPMAP_TEXTURE_WIDTH:
		XGLI_DI_RO_ATTR_ERROR(texture, XGL_MIPMAP_TEXTURE,
			"XGL_MIPMAP_TEXTURE_WIDTH");
		break;
	    case XGL_MIPMAP_TEXTURE_LEVELS:
	        texture->setLevels(va_arg(*vlist, Xgl_usgn32));
	        break;
	    case XGL_MIPMAP_TEXTURE_MEM_RAS_LIST:
                {
                    XglRasterMem**  mem_list;
                    mem_list = va_arg(*vlist, XglRasterMem**);
                    if (mem_list) texture->setMemRasList(mem_list);
                    else 
                    XGLI_DI_NULL_ATTR_ERROR(texture, XGL_MIPMAP_TEXTURE,
                        "XGL_MIPMAP_TEXTURE_MEM_RAS_LIST");
                    break;
                }
	    default:
	    {
		XglSysState*	sysState;
 
		sysState = texture->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_MIPMAP_TEXTURE, buf, NULL);
		}
	    }
	    break;
	}
	attr_val_num += 2;
    }
}


void xgli_mipmap_texture_get(XglMipMapTexture* texture, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = texture->getObjType();
            break;
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = texture->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = texture->getSysState();
            break;
/*
	case XGL_MIPMAP_TEXTURE_DEPTH:
            *(Xgl_usgn32*) val = texture->getDepth();
            break;
*/
	case XGL_MIPMAP_TEXTURE_HEIGHT:
            *(Xgl_usgn32*) val = texture->getHeight();
            break;
	case XGL_MIPMAP_TEXTURE_WIDTH:
            *(Xgl_usgn32*) val = texture->getWidth();
            break;
        case XGL_MIPMAP_TEXTURE_MEM_RAS_LIST:
            texture->getMemRasList((XglRasterMem**)val);
	    break;
        default:
	    {
		XglSysState*	sysState;
 
		sysState = texture->getSysState();
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_MIPMAP_TEXTURE, NULL, NULL);
		}
	    }
	    break;
    }
}



void  xgl_mipmap_texture_build(Xgl_mipmap_texture texture, Xgl_mem_ras mem_ras, 
		                    Xgl_texture_boundary u_bound, 
				    Xgl_texture_boundary v_bound)
{

    Xgl_obj_type	 objType;
    XglSysState*         sys_state;
    XglMipMapTexture*    mipmap = (XglMipMapTexture*)texture;

    if (!mipmap) {
        XGLI_DI_ERROR((XglSysState*)NULL, "di-8", XGL_MIPMAP_TEXTURE,NULL,NULL);
        return;
    }

    sys_state = mipmap->getSysState();

    if ((objType = mipmap->getObjType()) != XGL_MIPMAP_TEXTURE) {
        XGLI_DI_ERROR(sys_state, "di-173", XGL_MIPMAP_TEXTURE,NULL,NULL);
        return;
    } else {
/* Remove comment after XGL_OP_XGL_MIPMAP_TEXTURE_BUILD is added in  xgl_ops.h
        ((XglSysState*) sys_state)->setCurOp(XGL_OP_XGL_MIPMAP_TEXTURE_BUILD);
*/
    }

    mipmap->build((XglRasterMem*)mem_ras, u_bound, v_bound);
}
