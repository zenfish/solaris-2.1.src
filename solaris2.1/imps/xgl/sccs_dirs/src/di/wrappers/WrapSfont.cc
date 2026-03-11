/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapSfont.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/Sfont.h"
#include "xgli/SysState.h"

//
// XglSfont* font will be assumed
//    1) non-null
//    2) of type XglSfont
//
// (responsibility of the caller)

void xgli_sfont_set(XglSfont* font, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
                font->setApplicationData(va_arg(*vlist, void*));
                break;
	    case XGL_SFONT_COMMENT:
		XGLI_DI_RO_ATTR_ERROR(font, XGL_SFONT,
			"XGL_SFONT_COMMENT");
		break;
	    case XGL_SFONT_DEFAULT_CHARACTER:
                font->setDefaultCharacter(va_arg(*vlist, Xgl_usgn32));
                break;
	    case XGL_SFONT_IS_MONO_SPACED:
		XGLI_DI_RO_ATTR_ERROR(font, XGL_SFONT,
			"XGL_SFONT_IS_MONO_SPACED");
		break;
	    case XGL_SFONT_NAME:
		XGLI_DI_RO_ATTR_ERROR(font, XGL_SFONT,
			"XGL_SFONT_NAME");
		break;
            default:
	      {
		XglSysState*	sysState;

		sysState = font->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_SFONT, buf, NULL);
		}
	      }    
	    break;
	}
	attr_val_num += 2;
    }
}


void xgli_sfont_get(XglSfont* font, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = font->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = font->getSysState();
            break;
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = font->getObjType();
            break;
        case XGL_SFONT_COMMENT:
            *(char**) val = font->getComment();
            break;
        case XGL_SFONT_DEFAULT_CHARACTER:
            *(Xgl_usgn32*) val = font->getDefaultCharacter();
            break;
        case XGL_SFONT_IS_MONO_SPACED:
            *(Xgl_boolean*) val = font->getIsMonoSpaced();
            break;
        case XGL_SFONT_NAME:
            *(char**) val = font->getName();
            break;
        default:
	    {
		XglSysState*	sysState;
 
		sysState = font->getSysState();
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_SFONT, NULL, NULL);
		}
	    }
	    break;
    }
}    
