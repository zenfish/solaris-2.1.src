/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ERROR_MACROS_H
#define _XGLI_ERROR_MACROS_H

#pragma ident  "@(#)ErrorMacros.h 1.6     92/10/23 SMI"

//
// Macros used to report errors
//

#define XGLI_ERR_MAX_STR_LEN	20
#define XGLI_ERR_INT_TO_STR(STR, N)	sprintf(STR, "%d", (N))

#define XGLI_ERR_FLT_TO_STR(STR, N)	sprintf(STR, "%f", (N))

#define XGLI_ERROR(sysSt, type, category, id, obj, op1, op2)\
    (sysSt)->reportError(__FILE__, __LINE__,		\
			(type), (category), (id), (obj), (op1), (op2));

#define XGLI_DI_ERROR(sysSt, id, obj, op1, op2)		\
    (sysSt)->reportDiError(__FILE__, __LINE__,		\
			(id), (obj), (op1), (op2));


#define XGLI_DI_NULL_ATTR_ERROR(obj, obj_type, attr)	\
    {	/* null attribute error */			\
	XglSysState*	sysState;			\
							\
	sysState = (obj)->getSysState();		\
	if (sysState->getErrorDetection()) {		\
	    XGLI_DI_ERROR(sysState, "di-221", (obj_type), \
				attr, NULL);		\
	}						\
    }


#define XGLI_DI_RO_ATTR_ERROR(obj, obj_type, attr)	\
    {	/* read-only attribute error */			\
	XglSysState*	sysState;			\
							\
	sysState = (obj)->getSysState();		\
	if (sysState->getErrorDetection()) {		\
	    XGLI_DI_ERROR(sysState, "di-115", (obj_type), \
				attr, NULL);		\
	}						\
	(void*)va_arg(*vlist, char*); /* skip past unused attr value */	\
    }

#endif /* _XGLI_ERROR_MACROS_H */
