/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)args.c	1.2	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

void
_Dbg_args_1(va_list args)
{
	int	ndx =	va_arg(args, int);
	int	c =	va_arg(args, int);

	Dbg_print("arg[%d]\tflag=-%c", ndx, c);
}

void
_Dbg_args_2(va_list args)
{
	int	ndx =	va_arg(args, int);
	char *	file =	va_arg(args, char *);

	Dbg_print("arg[%d]\tfile=%s", ndx, file);
}
