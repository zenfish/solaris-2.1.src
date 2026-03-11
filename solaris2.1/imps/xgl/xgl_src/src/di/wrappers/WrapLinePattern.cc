/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapLinePattern.cc	1.8	92/10/23 SMI"


#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/LinePattern.h"
#include "xgli/SysState.h"

//
// XglLinePattern* lpat will be assumed
//    1) non-null
//    2) of type XglLinePattern
//
// (responsibility of the caller)

void xgli_line_pattern_set(XglLinePattern* lpat, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg (*vlist, Xgl_attribute)) {
	switch (att_type) {
	  case XGL_OBJ_APPLICATION_DATA:
	    lpat->setApplicationData (va_arg (*vlist, void *));
	    break;
	  case XGL_LPAT_BALANCED_DASH:
	    lpat->setBalancedDash (va_arg (*vlist, Xgl_lpat_bal_dash));
	    break;
	  case XGL_LPAT_COORD_SYS:
	    lpat->setCoordSys (va_arg (*vlist, Xgl_lpat_coord_sys));
	    break;
	  case XGL_LPAT_DATA_TYPE:
	    lpat->setDataType (va_arg (*vlist, Xgl_data_type));
	    break;
	  case XGL_LPAT_DATA_SIZE:
	    lpat->setDataSize (va_arg (*vlist, Xgl_usgn32));
	    break;
	  case XGL_LPAT_DATA:
	    lpat->setData (va_arg (*vlist, void*));
	    break;
	  case XGL_LPAT_OFFSET:
	    lpat->setOffset (va_arg (*vlist, double));
	    break;
	  case XGL_LPAT_STYLE:
	    lpat->setStyle (va_arg (*vlist, Xgl_lpat_style));
	    break;
	  default:
	    {
		XglSysState*	sysState;
 
		sysState = lpat->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_LPAT, buf, NULL);
		}
	    }
	    break;
	}
	attr_val_num += 2;
    }
}


void xgli_line_pattern_get(XglLinePattern* lpat, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = lpat->getObjType();
            break;
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = lpat->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = lpat->getSysState();
            break;
        case XGL_LPAT_BALANCED_DASH:
            *(Xgl_lpat_bal_dash*) val = lpat->getBalancedDash();
            break;
        case XGL_LPAT_COORD_SYS:
            *(Xgl_lpat_coord_sys*) val = lpat->getCoordSys();
            break;
        case XGL_LPAT_DATA_TYPE:
            *(Xgl_data_type*) val = lpat->getDataType();
            break;
        case XGL_LPAT_DATA_SIZE:
            *(Xgl_usgn32*) val = lpat->getDataSize();
            break;
        case XGL_LPAT_DATA:
            lpat->getData((void*) val);
            break;
        case XGL_LPAT_OFFSET:
            *(float*) val = lpat->getOffset();
            break;
        case XGL_LPAT_STYLE:
            *(Xgl_lpat_style*) val = lpat->getStyle();
            break;
        default:
	    {
		XglSysState*	sysState;
 
		sysState = lpat->getSysState();
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_LPAT, NULL, NULL);
		}
	    }
	    break;
    }
}    
