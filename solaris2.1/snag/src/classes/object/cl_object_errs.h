/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _CL_OBJECT_ERRS_H
#define _CL_OBJECT_ERRS_H

#pragma	ident	"@(#)cl_object_errs.h	1.1	92/05/29 SMI"

#define OBJ_ERR_NOERR		0
#define OBJ_ERR_REQ_PAR		1
#define OBJ_ERR_OPT_PAR		2
#define OBJ_ERR_BAD_VAL		3
#define OBJ_ERR_IN_LIB		4
#define OBJ_ERR_IN_LIB_2	5
#define OBJ_ERR_NO_CLASS	6
#define OBJ_ERR_NO_OBJECT	7
#define OBJ_ERR_NOERR_TXT	"Success"
#define OBJ_ERR_REQ_PAR_TXT	"%1$s: Missing parameter '%2$s'"
#define OBJ_ERR_OPT_PAR_TXT	"%1$s: Requires one or more of the parameters %2$s"
#define OBJ_ERR_BAD_VAL_TXT	"%1$s: '%2$s' is not a valid value for parameter '%3$s'"
#define OBJ_ERR_IN_LIB_TXT	"%1$s: %2$s: %3:s"
#define OBJ_ERR_IN_LIB_2_TXT	"%1$s: Library function %2$s(%3$s): %4$s"
#define OBJ_ERR_NO_CLASS_TXT	"%1$s: Could not find class %2$s"
#define OBJ_ERR_NO_OBJECT_TXT	"%1$s: Could not find object dir in path %2$s"

#endif	/* !_CL_OBJECT_ERRS_H */
