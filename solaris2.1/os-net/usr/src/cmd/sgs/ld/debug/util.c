/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)util.c	1.3	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"machdep.h"
#include	"_debug.h"

/*
 * Print out the input file list.
 */
void
Elf_ifl_print(va_list args)
{
	List *		lfl =	va_arg(args, List *);
	Listnode *	lnp;
	Ifl_desc *	ifl;
	Half		sec;

	Dbg_print("Input File List");
	for (LIST_TRAVERSE(lfl, lnp, ifl)) {
		Dbg_print("input file=%s  (%d)", ifl->ifl_name,
			ifl->ifl_ehdr->e_shnum);
		for (sec = 0; sec < ifl->ifl_ehdr->e_shnum; sec++) {
			if (ifl->ifl_isdesc[sec] == (Is_desc *)0)
				Dbg_print("  section[%d]=0", sec);
			else
				Dbg_print("  section[%d]=%s  (%d)",
					sec, ifl->ifl_isdesc[sec]->is_name,
					ifl->ifl_isdesc[sec]->is_ndx);
		}
	}
}

void
_Dbg_util_1()
{
	Dbg_print("");
}

void
_Dbg_util_2(va_list args)
{
	int	num =	va_arg(args, int);

	Dbg_print("calloc %d Listnodes", num);
}

void
_Dbg_util_3(va_list args)
{
	int	num =	va_arg(args, int);

	Dbg_print("calloc %d Is_desc", num);
}

void
_Dbg_util_4(va_list args)
{
	int	num =	va_arg(args, int);

	Dbg_print("calloc %d Ldsyms", num);
}

void
_Dbg_util_5(va_list args)
{
	unsigned int	bytes =	va_arg(args, unsigned int);
	void *		mem =	va_arg(args, void *);

	Dbg_print("  malloc %#x bytes, return addr=%#x", bytes, mem);
}

void
_Dbg_util_6(va_list args)
{
	unsigned int	bytes =	va_arg(args, unsigned int);
	void *		mem =	va_arg(args, void *);

	Dbg_print("  calloc %#x bytes, return addr=%#x", bytes, mem);
}
