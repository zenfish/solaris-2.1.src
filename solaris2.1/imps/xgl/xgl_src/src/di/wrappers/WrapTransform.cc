
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapTransform.cc	1.20	92/10/23 SMI"

#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/SysState.h"
#include "xgli/Transform.h"


//
// XglTransform* xform will be assumed
//    1) non-null
//    2) of type XglTransform
//
// (responsibility of the caller)

void xgli_transform_set(XglTransform* xform, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
            case XGL_OBJ_APPLICATION_DATA:
                xform->setApplicationData(va_arg(*vlist, void*));
                break;
            case XGL_TRANS_DATA_TYPE:
		xform->setDataType(va_arg(*vlist, Xgl_data_type));
                break;
            case XGL_TRANS_DIMENSION:
		xform->setDimension(va_arg(*vlist, Xgl_trans_dimension));
                break;
            default:
	      {
		XglSysState*	sys_state;

		sys_state = xform->getSysState();
		if (sys_state->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sys_state, "di-126", XGL_TRANS, buf, NULL);
		}
	      }    
	    break;
        }
	attr_val_num += 2;
    }
}


void xgli_transform_get(XglTransform* xform,Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = xform->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = xform->getSysState();
            break;
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = xform->getObjType();
            break;
        case XGL_TRANS_DATA_TYPE:
            *((Xgl_data_type*) val) = xform->getDataType();
            break;
        case XGL_TRANS_DIMENSION:
            *((Xgl_trans_dimension*) val) = xform->getDimension();
            break;
        default:
	    {
		XglSysState*	sys_state;
 
		sys_state = xform->getSysState();
		if (sys_state->getErrorDetection()) {
		    XGLI_DI_ERROR(sys_state, "di-126", XGL_TRANS, NULL, NULL);
		}
	    }
	    break;
    }
}


void xgl_transform_copy(Xgl_trans dest_trans,
                                   Xgl_trans src_trans)
{
    XglSysState*        sys_state;

    if (!dest_trans) {
        XGLI_DI_ERROR((XglSysState *) NULL, "di-111", XGL_TRANS, NULL, NULL);
	return;
    }
    
    if (!src_trans)  {
        sys_state = ((XglTransform *)dest_trans)->getSysState() ;
        XGLI_DI_ERROR(sys_state, "di-112", XGL_TRANS, NULL, NULL);
	return ;
    }

      // set current operator in System State
    sys_state = ((XglTransform *) dest_trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_COPY);

    ((XglTransform*) dest_trans)->copy((XglTransform*)src_trans);
}


void xgl_transform_identity(Xgl_trans trans)
{
    XglSysState*        sys_state;

    if (!trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-112", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform *) trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_IDENTITY);

    ((XglTransform*) trans)->identity();
}


Xgl_trans xgl_transform_invert(Xgl_trans dest_trans,
                               Xgl_trans src_trans)
{
    XglSysState*        sys_state;

    if (!dest_trans) {
        XGLI_DI_ERROR((XglSysState *) NULL, "di-111", XGL_TRANS, NULL, NULL);
	return (Xgl_trans) NULL;
    }
    
    if (!src_trans)  {
        sys_state = ((XglTransform *)dest_trans)->getSysState() ;
        XGLI_DI_ERROR(sys_state, "di-112", XGL_TRANS, NULL, NULL);
	return (Xgl_trans) NULL;
    }

      // set current operator in System State
    sys_state = ((XglTransform *) dest_trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_INVERT);

    return (Xgl_trans) ((XglTransform*)dest_trans)->
				invert((XglTransform*)src_trans);
}


void xgl_transform_multiply(Xgl_trans dest_trans,
                            Xgl_trans left_trans,
                            Xgl_trans right_trans)
{
    XglSysState*        sys_state;

    if (!dest_trans) {
        XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, NULL, NULL);
	return ;
    }
    if (!left_trans || !right_trans) {
        sys_state = ((XglTransform*)dest_trans)->getSysState() ;
        XGLI_DI_ERROR(sys_state, "di-112", XGL_TRANS, NULL, NULL);
        return;	   
    }

    // set current operator in System State
    sys_state = ((XglTransform*) dest_trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_MULTIPLY);

    ((XglTransform*) dest_trans)->multiply((XglTransform*)left_trans,
                                           (XglTransform*)right_trans);
}



void xgl_transform_point(Xgl_trans trans, Xgl_pt* point)
{
    XglSysState*        sys_state;

    if (!trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_POINT);

    ((XglTransform*) trans)->point(point);
}


void xgl_transform_point_list(Xgl_trans    trans,
                              Xgl_pt_list* src_pt_list,
                              void*        dest_pts)
{
    XglSysState*        sys_state;

    if (!trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_POINT_LIST);

    ((XglTransform*) trans)->pointList(src_pt_list, dest_pts);
}


void xgl_transform_read(Xgl_trans src_trans, void* matrix)
{
    XglSysState*        sys_state;

    if (!src_trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) src_trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_READ);

    ((XglTransform*) src_trans)->read(matrix);
}


void xgl_transform_rotate(Xgl_trans        trans,
                          double           angle,
                          Xgl_axis         axis,
                          Xgl_trans_update update)
{
    XglSysState*        sys_state;

    if (!trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_ROTATE);

    ((XglTransform*) trans)->rotate(angle, axis, update);
}


void xgl_transform_scale(Xgl_trans        trans,
                                    Xgl_pt*          scale_factors,
                                    Xgl_trans_update update)
{
    XglSysState*        sys_state;

    if (!trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_SCALE);

    ((XglTransform*) trans)->scale(scale_factors, update);
}


void xgl_transform_translate(Xgl_trans        trans,
                             Xgl_pt*          offset,
                             Xgl_trans_update update)
{
    XglSysState*        sys_state;

    if (!trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_TRANSLATE);

    ((XglTransform*) trans)->translate(offset, update);
}


void xgl_transform_transpose(Xgl_trans dest_trans,
                             Xgl_trans src_trans)
{
    XglSysState*        sys_state;

    if (!dest_trans) {
        XGLI_DI_ERROR((XglSysState *) NULL, "di-111", XGL_TRANS, NULL, NULL);
	return;
    }
    
    if (!src_trans)  {
        sys_state = ((XglTransform *)dest_trans)->getSysState() ;
        XGLI_DI_ERROR(sys_state, "di-112", XGL_TRANS, NULL, NULL);
	return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) dest_trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_TRANSPOSE);

    ((XglTransform*) dest_trans)->transpose((XglTransform*)src_trans);
}


void xgl_transform_write(Xgl_trans dest_trans, void* matrix)
{
    XglSysState*        sys_state;

    if (!dest_trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
	return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) dest_trans)->getSysState();
    sys_state->setCurOp(XGL_OP_XGL_TRANSFORM_WRITE);

    ((XglTransform*) dest_trans)->writeSpecific(matrix, (Xgl_trans_member) 0);
}


void xgl_transform_write_specific(Xgl_trans        dest_trans, 
				  void*            matrix,
				  Xgl_trans_member memberships)
{
    XglSysState*        sys_state;

    if (!dest_trans) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-111", XGL_TRANS, 
			  NULL, NULL);
        return;
    }

      // set current operator in System State
    sys_state = ((XglTransform*) dest_trans)->getSysState();

    // TODO -- what do we use for current operator here?
    // sys_state->setCurOp();

    ((XglTransform*) dest_trans)->writeSpecific(matrix, memberships);
}


