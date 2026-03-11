/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)objects.c	1.3	92/08/20 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

void
_Dbg_obj_1(va_list args)
{
	Ifl_desc * ifl =	va_arg(args, Ifl_desc *);

	Dbg_print("object=%s  %s", ifl->ifl_name,
		_conv_etype_str(ifl->ifl_ehdr->e_type));
}

void
_Dbg_obj_2(va_list args)
{
	const char *	name =	va_arg(args, char *);
	int		found = va_arg(args, int);

	Dbg_print("object=%s  [ archive ] %s", name,
		found ? (const char *)"(again)" : "");
}
