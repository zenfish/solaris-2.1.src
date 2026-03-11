#ifndef lint
static char sccsid[]="@(#)ce_stub.c	1.1 5/15/91 Copyright 1990-1991 Sun Microsystem, Inc.";
#endif
 
/*
 *  Copyright (c) 1990-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */

/*
 *  This file contains stub routines needed when compiling a program
 *  statically (for profiling purposes, for example).
 */

#include <varargs.h>
#include "ce.h"


int
ce_begin(args)
	void	*args;
{
	return(-1);
}

CE_ATTRIBUTE
ce_get_attribute_id(namespace, attr_name)
	CE_NAMESPACE    namespace;
	char           *attr_name;
{

	return(0);
}

CE_ENTRY
ce_get_entry(va_alist)
	va_dcl
{
	return(0);
}

char *
ce_get_attribute(namespace, entry, attribute)
	CE_NAMESPACE    namespace;
	CE_ENTRY        entry;
	CE_ATTRIBUTE    attribute;
{
	return(0);
}

CE_NAMESPACE
ce_get_namespace_id(namespace_name)
	char	*namespace_name;
{
	return(0);
}
