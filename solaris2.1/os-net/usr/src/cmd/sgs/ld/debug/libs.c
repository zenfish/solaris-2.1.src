/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)libs.c	1.4	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print out the current list of library search paths.
 */
static void
Elf_lib_dir_print(List * libdir)
{
	Listnode *	lnp;
	char *   	cp;

	for (LIST_TRAVERSE(libdir, lnp, cp)) {
		Dbg_print("  %s", cp);
	}
}

void
_Dbg_libs_1(va_list args)
{
	Sfl_desc *	sfl =	va_arg(args, Sfl_desc *);
	const char *	name =	va_arg(args, char *);

	Dbg_print("find lib=%s; path=%s (required by %s)",
		sfl->sfl_soname, name, sfl->sfl_rfile);
}

void
_Dbg_libs_2(va_list args)
{
	const char *	name =	va_arg(args, char *);
	const char *	path =	va_arg(args, char *);

	Dbg_print("find lib=-l%s; path=%s", name, path);
}

void
_Dbg_libs_3(va_list args)
{
	const char *	path =	va_arg(args, char *);

	Dbg_print("library path=%s  (LD_LIBRARY_PATH)", path);
}

void
_Dbg_libs_4(va_list args)
{
	const char *	path =	va_arg(args, char *);

	Dbg_print("library path=%s  (LIBPATH or -YP)", path);
}

void
_Dbg_libs_5(va_list args)
{
	List *	libdir =	va_arg(args, List *);

	Dbg_print("Library Search Paths (initial)");
	Elf_lib_dir_print(libdir);
}

void
_Dbg_libs_6(va_list args)
{
	List *	libdir =	va_arg(args, List *);

	Dbg_print("Library Search Paths (-L updated)");
	Elf_lib_dir_print(libdir);
}
