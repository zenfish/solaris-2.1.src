/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)WrapError.cc 1.6     92/10/23 SMI"

#include <strings.h>

#include <xgl/xgl.h>
#include "xgli/SysState.h"


void
xgli_error(Xgl_sys_state sys_state,
		Xgl_error_type type,
		Xgl_error_category category,
		char* error_id,
		Xgl_obj_type obj_type,
		char* op1,
		char* op2)
{
    XglSysState	*sysStateObject = (XglSysState*)sys_state;

    XGLI_ERROR(sysStateObject, type, category, error_id, obj_type, op1, op2);
}

