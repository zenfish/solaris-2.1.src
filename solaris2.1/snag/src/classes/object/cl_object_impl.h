/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _CL_OBJECT_IMPL_H
#define _CL_OBJECT_IMPL_H

#pragma	ident	"@(#)cl_object_impl.h	1.2	92/05/29 SMI"

/*
 *	cl_object_impl.h
 *
 *	This file contains definitions methods will need
 */

#define OM_DEBUG	if ( DEBUG_LEVEL > 0) (void) printf
#define OM_DEBUG2	if ( DEBUG_LEVEL > 1) (void) printf
#define OM_DEBUG3	if ( DEBUG_LEVEL > 2) (void) printf

#define OM_SUCCESS	0
#define OM_ERROR	-1
#define OM_ICON		".icon"

#define LIST_METHODS	"List Methods" 
#define FIND_SUPER_CLASS"Find Super Class"
#define FIND_CLASS	"Find Class"
#define FIND_METHOD	"Find method"
#define LIST_CLASS	"List class"
#define HIERARCHY	"hierarchy"
#define METHOD		"method"
#define	CLASS 		"class"
#define HIERARCHY	"hierarchy"

#define DISP_METH_NAME	"admintool.display"

#endif /* !_CL_OBJECT_IMPL_H */
