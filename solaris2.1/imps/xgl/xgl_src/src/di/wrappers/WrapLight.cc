/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapLight.cc	1.15	92/10/23 SMI"	/* SOURCE	*/


#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/Light.h"
#include "xgli/SysState.h"

//
// XglLight* obj will be assumed
//    1) non-null
//    2) of type XglLight
//
// (responsibility of the caller)

void xgli_light_set(XglLight* light, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		light->setApplicationData(va_arg(*vlist, void*));
		break;
	    case XGL_LIGHT_ATTENUATION_1:
                light->setAttenuation1(va_arg(*vlist, double));
                break;
	    case XGL_LIGHT_ATTENUATION_2:
                light->setAttenuation2(va_arg(*vlist, double));
                break;
	    case XGL_LIGHT_COLOR:
            {
                Xgl_color* pcolor = va_arg(*vlist, Xgl_color*);

                if (pcolor != NULL) light->setColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(light, XGL_LIGHT,
			"XGL_LIGHT_COLOR");
                break;
            }
	    case XGL_LIGHT_DIRECTION:
            {
                Xgl_pt_f3d* pdir = va_arg(*vlist, Xgl_pt_f3d*);

                if (pdir != NULL) light->setDirection(*pdir);
		else
		    XGLI_DI_NULL_ATTR_ERROR(light, XGL_LIGHT,
			"XGL_LIGHT_DIRECTION");
                break;
            }
	    case XGL_LIGHT_POSITION:
            {
                Xgl_pt_d3d* ppos = va_arg(*vlist, Xgl_pt_d3d*);

                if (ppos != NULL) light->setPosition(*ppos);
		else
		    XGLI_DI_NULL_ATTR_ERROR(light, XGL_LIGHT,
			"XGL_LIGHT_POSITION");
		break;
            }
	    case XGL_LIGHT_SPOT_ANGLE:
                light->setSpotAngle(va_arg(*vlist, double));
                break;
	    case XGL_LIGHT_SPOT_EXPONENT:
                light->setSpotExponent(va_arg(*vlist, double));
                break;
	    case XGL_LIGHT_TYPE:
                light->setType(va_arg(*vlist, Xgl_light_type));
                break;
            default:
                {
                    XglSysState*        sysState;

                    sysState = light->getSysState();
                    if (sysState->getErrorDetection()) {
                        char buf[20];
                        XGLI_ERR_INT_TO_STR(buf, attr_val_num);
                        XGLI_DI_ERROR(sysState, "di-126", XGL_LIGHT,
                                buf, NULL);
                    }
                }
                break;
        }
        attr_val_num += 2;
    }
}


void xgli_light_get(XglLight* light, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = light->getObjType();
            break;
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = light->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = light->getSysState();
            break;
        case XGL_LIGHT_ATTENUATION_1:
            *(float*) val = light->getAttenuation1();
            break;
        case XGL_LIGHT_ATTENUATION_2:
            *(float*) val = light->getAttenuation2();
            break;
        case XGL_LIGHT_COLOR:
            *(Xgl_color*) val = light->getColor();
            break;
        case XGL_LIGHT_DIRECTION:
            *(Xgl_pt_f3d*) val = light->getDirection();
            break;
        case XGL_LIGHT_POSITION:
            *(Xgl_pt_d3d*) val = light->getPosition();
            break;
        case XGL_LIGHT_SPOT_ANGLE:
            *(float*) val = light->getSpotAngle();
            break;
        case XGL_LIGHT_SPOT_EXPONENT:
            *(float*) val = light->getSpotExponent();
            break;
        case XGL_LIGHT_TYPE:
            *(Xgl_light_type*) val = light->getType();
            break;
        default:
            {   
                XglSysState*        sysState;

                sysState = light->getSysState();
                if (sysState->getErrorDetection()) {
                    XGLI_DI_ERROR(sysState, "di-126", XGL_LIGHT, NULL, NULL);
                }
            }    
            break;
    }
}    


void xgl_light_copy(Xgl_light dest_light, Xgl_light src_light)
{
    XglSysState*        sysState;

    if (!dest_light) {
        XGLI_DI_ERROR((XglSysState *) NULL, "di-111", XGL_LIGHT, NULL, NULL);
	return;
    }
    
    if (!src_light)  {
        sysState = ((XglLight *)dest_light)->getSysState() ;
        XGLI_DI_ERROR(sysState, "di-112", XGL_LIGHT, NULL, NULL);
	return ;
    }
   
    // set current operator in System State
    sysState = ((XglLight*) dest_light)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_LIGHT_COPY);

    ((XglLight*)dest_light)->copy((XglLight*)src_light);
}
