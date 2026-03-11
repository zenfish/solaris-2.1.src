/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _CL_OBJECT_PARMS_H
#define _CL_OBJECT_PARMS_H

#pragma	ident	"@(#)cl_object_parms.h	1.2	92/07/17 SMI"

#define	OBJ_CLASS	"object"
#define	CL_OBJECT	OBJ_CLASS

/*
 * Methods
 */
#define OBJ_LISTCLASS_MTHD		"listclass"
#define OBJ_LISTCLASSPATH_MTHD		"listclasspath"
#define OBJ_FINDCLASSICON_MTHD		"findclassicon"
#define OBJ_ADMINTOOL_STUBS_MTHD	"admintool_stubs"
#define OBJ_COMMENT_STUBS_MTHD		"comment_stubs"
#define OBJ_WHERE_AM_I_MTHD		"where_am_i"
#define OBJ_TELLABOUT_MTHD		"admintool.tellabout"

/*
 * Parameters
 */
#define OBJ_CLASS_NAME_PAR		"class_name"
#define OBJ_CLASS_GENERIC_NAME_PAR	"class_generic_name"
#define OBJ_CLASS_PATH_PAR		"class_path"
#define OBJ_INFOSTR_PAR			"info_string"
#define OBJ_DISPLAY_TYPE_PAR		"display_type"

/*
 * Well-known values for some parameters
 */
#define	OBJ_VAL_YES		"yes"
#define	OBJ_VAL_NO		"no"

/*
 * Default values for some parameters
 */

#endif	/* !_CL_OBJECT_PARMS_H */
