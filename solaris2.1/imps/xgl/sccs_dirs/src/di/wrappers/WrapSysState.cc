/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)WrapSysState.cc 1.9     92/10/23 SMI"

#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/SysState.h"

//
// XglSysState* sys_st will be assumed to be non-NULL
// (responsibility of the caller)
//

void xgli_sys_st_set(XglSysState* sys_st, va_list* vlist)
{
    Xgl_attribute        att_type;
    Xgl_usgn32           attr_val_num = 1;

    sys_st->setCurOp(XGL_OP_XGL_OBJECT_SET);

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		sys_st->setApplicationData(va_arg(*vlist, void*));
		break;
	    case XGL_SYS_ST_ERROR_DETECTION:
                sys_st->setErrorDetection(va_arg(*vlist, Xgl_boolean));
                break;
	    case XGL_SYS_ST_ERROR_FILE_NAME:
		if (sys_st->getErrorDetection()) {
		    XGLI_DI_ERROR(sys_st, "di-126", XGL_SYS_STATE,
				  "XGL_SYS_ST_ERROR_FILE_NAME", NULL);
		}
		(void*)va_arg(*vlist, char*);	// skip past unused attr value
		break;
	    case XGL_SYS_ST_ERROR_INFO:
		if (sys_st->getErrorDetection()) {
		    XGLI_DI_ERROR(sys_st, "di-115", XGL_SYS_STATE,
				  "XGL_SYS_ST_ERROR_INFO", NULL);
		}
		(void*)va_arg(*vlist, char*);	// skip past unused attr value
                break;
	    case XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION:
		// must do weird cast because va_arg is brain-damaged
		sys_st->setErrorNotificationFunc(
			(Xgl_sgn32(*)(Xgl_sys_state))va_arg(*vlist, void*));
		break;
	    case XGL_SYS_ST_SFONT_DIRECTORY:
                sys_st->setSfontDirectory(va_arg(*vlist, char*));
                break;
	    case XGL_SYS_ST_VERSION:
		if (sys_st->getErrorDetection()) {
		    XGLI_DI_ERROR(sys_st, "di-115", XGL_SYS_STATE,
				  "XGL_SYS_ST_VERSION", NULL);
		}
		(void*)va_arg(*vlist, char*);	// skip past unused attr value
                break;
            default:
		if (sys_st->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sys_st, "di-126", XGL_SYS_STATE, buf, NULL);
		}
                break;
        }
        attr_val_num += 2;
    }
}


void xgli_sys_st_get(XglSysState* sys_st, Xgl_attribute attr, void* val)
{
    sys_st->setCurOp(XGL_OP_XGL_OBJECT_GET);

    switch(attr) {
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = sys_st->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = sys_st->getSysState();
            break;
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = sys_st->getObjType();
            break;
        case XGL_SYS_ST_ERROR_DETECTION:
            *(Xgl_boolean*) val = sys_st->getErrorDetection();
            break;
	case XGL_SYS_ST_ERROR_FILE_NAME:
	    if (sys_st->getErrorDetection()) {
		XGLI_DI_ERROR(sys_st, "di-126", XGL_SYS_STATE,
			"XGL_SYS_ST_ERROR_FILE_NAME", NULL);
	    }
	    break;
	case XGL_SYS_ST_ERROR_INFO:
            sys_st->getErrorInfo(*(Xgl_error_info*) val);
            break;
        case XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION:
	    *((Xgl_sgn32(**)(Xgl_sys_state)) val) =
			sys_st->getErrorNotificationFunc();
	    break;
        case XGL_SYS_ST_SFONT_DIRECTORY:
            *(char**) val = sys_st->getSfontDirectory();
            break;
        case XGL_SYS_ST_VERSION:
            *(char**) val = sys_st->getVersion();
            break;
        default:
	    if (sys_st->getErrorDetection()) {
		XGLI_DI_ERROR(sys_st, "di-126", XGL_SYS_STATE, NULL, NULL);
	    }
	    break;
    }
}
