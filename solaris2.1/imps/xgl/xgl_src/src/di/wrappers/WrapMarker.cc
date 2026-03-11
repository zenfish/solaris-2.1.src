/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapMarker.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

//
// This file contains the C to C++ wrappers pertaining
// to the XGL Marker class (named XglMarker in C++).
// It includes the marker version of xgl_object_set()
// and xgl_object_get() API operators
//

#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/Marker.h"
#include "xgli/SysState.h"

//
// XglMarker* marker will be assumed
//    1) non-null
//    2) of type XglMarker
//
// (responsibility of the caller)

void xgli_marker_set(XglMarker* marker, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg (*vlist, Xgl_attribute)) {
	switch (att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		marker->setApplicationData (va_arg (*vlist, void*));
		break;
	    case XGL_MARKER_DESCRIPTION:
	    {
		Xgl_pt_list_list* pll = va_arg (*vlist, Xgl_pt_list_list*);

		if (pll != NULL)
		    marker->setDescription (*pll);
		else
		    XGLI_DI_NULL_ATTR_ERROR(marker, XGL_MARKER,
			"XGL_MARKER_DESCRIPTION");
		break;
	    }
	    default:
	    {
		XglSysState*	sysState;
 
		sysState = marker->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_MARKER, buf, NULL);
		}
	    }
	    break;
	}
	attr_val_num += 2;
    }
}


void xgli_marker_get(XglMarker* marker, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = marker->getObjType();
            break;
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = marker->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = marker->getSysState();
            break;
        case XGL_MARKER_DESCRIPTION:
            marker->getDescription((Xgl_pt_list_list*) val);
            break;
        default:
	    {
		XglSysState*	sysState;
 
		sysState = marker->getSysState();
		if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-126", XGL_MARKER, NULL, NULL);
		}
	    }
	    break;
    }

}    
