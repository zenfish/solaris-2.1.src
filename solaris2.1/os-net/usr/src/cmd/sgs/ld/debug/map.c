/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)map.c	1.3	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

static const char *	_Dbgstr = NULL;

void
_Dbg_map_1(va_list args)
{
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Dbg_print("size-symbol declaration (@), symbol added:");
	Elf_sym_table_entry("entered", lsp->ls_sym, NULL, lsp->ls_name);
}

void
_Dbg_map_2(va_list args)
{
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);

	Dbg_print("map sort_seg_list(): original=%s",
		(sgp->sg_name ? (*sgp->sg_name ? sgp->sg_name : Nullstr) :
		Nullstr));
}

void
_Dbg_map_3(va_list args)
{
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);

	Dbg_print("map sort_seg_list(): sorted=%s",
		(sgp->sg_name ? (*sgp->sg_name ? sgp->sg_name : Nullstr) :
		Nullstr));
}

void
_Dbg_map_4(va_list args)
{
	const char *	file =	va_arg(args, char *);

	Dbg_print("");
	Dbg_print("map file=%s", file);
}

void
_Dbg_map_5(va_list args)
{
	Boolean 	new =	va_arg(args, Boolean);

	if (new)
		_Dbgstr = "segment declaration (=), segment added:";
	else
		_Dbgstr = "segment declaration (=), segment updated:";
}

void
_Dbg_map_6(va_list args)
{
	Boolean 	new =	va_arg(args, Boolean);
	Ent_crit *	ecr =	va_arg(args, Ent_crit *);

	Dbg_print("mapping directive (:), entrance criteria added:");
	Elf_ec_list_entry(ecr);
	if (new)
		_Dbgstr = "implicit segment declaration (:), segment added:";
}

void
_Dbg_map_7(va_list args)
{
	Boolean 	new =	va_arg(args, Boolean);

	if (new)
		_Dbgstr = "implicit segment declaration (@), segment added:";
	else
		_Dbgstr = "size-symbol declaration (@), segment updated:";
}

void
_Dbg_map_8(va_list args)
{
	Sg_desc * 	sgp =	va_arg(args, Sg_desc *);

	if (_Dbgstr) {
		Dbg_print("%s", _Dbgstr);
		Elf_sg_desc_entry(0, sgp);
		_Dbgstr = NULL;
	}
}
