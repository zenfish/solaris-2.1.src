/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)syms.c	1.6	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single `symbol table node' entry.
 */
void
Elf_sym_table_entry(const char * prestr, Sym * sym, const char * sec,
	const char * poststr)
{
	Dbg_print("%10.10s  0x%6.6x 0x%4.4x  %4s %4s  %-10.10s %s",
		prestr,
		sym->st_value, sym->st_size,
		_conv_info_type_str(ELF_ST_TYPE(sym->st_info)),
		_conv_info_bind_str(ELF_ST_BIND(sym->st_info)),
		sec ? sec : _conv_shndx_str(sym->st_shndx),
		poststr);
}

void
_Dbg_syms_1(va_list args)
{
	const char *	file =	va_arg(args, char *);
	int 		found =	va_arg(args, int);

	Dbg_print("");
	Dbg_print("symbol table processing; input file=%s  "
		"[ archive ] %s", file,
		found ? (const char *)"(again)" : "");
}

void
_Dbg_syms_2(va_list args)
{
	int		ndx =	va_arg(args, int);
	Elf_Arsym *	arsym =	va_arg(args, Elf_Arsym *);

	Dbg_print("archive[%d]=%s", ndx, arsym->as_name);
}

void
_Dbg_syms_3(va_list args)
{
	int		ndx =	va_arg(args, int);
	Elf_Arsym *	arsym = va_arg(args, Elf_Arsym *);
	const char *	name =	va_arg(args, char *);

	Dbg_print("archive[%d]=%s  (%s) resolves undefined or tentative "
		"symbol", ndx, arsym->as_name, name);
}

void
_Dbg_syms_4()
{
	Dbg_print("");
	Dbg_print("symbol table processing; building special symbols");
}


void
_Dbg_syms_5(va_list args)
{
	Sym *		sym =	va_arg(args, Sym *);
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Elf_sym_table_entry("entered", sym, NULL,
		_conv_deftag_str(lsp->ls_ref));
}

void
_Dbg_syms_6(va_list args)
{
	Ifl_desc *	ifl =	va_arg(args, Ifl_desc *);

	Dbg_print("");
	Dbg_print("symbol table processing; input file=%s  %s",
		ifl->ifl_name, _conv_etype_str(ifl->ifl_ehdr->e_type));
}

void
_Dbg_syms_7(va_list args)
{
	int		ndx =	va_arg(args, int);
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Dbg_print("symbol[%d]=%s", ndx, lsp->ls_name);
}

void
_Dbg_syms_8(va_list args)
{
	int		ndx =	va_arg(args, int);
	const char  *	name =	va_arg(args, char *);

	Dbg_print("symbol[%d]=%s  (global); adding", ndx, name);
}

void
_Dbg_syms_9()
{
	Dbg_print("");
	Dbg_print("symbol table processing; "
		"determining section symbol's index");
}

void
_Dbg_syms_10(va_list args)
{
	int		ndx =	va_arg(args, int);
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);
	Os_desc *	osp =	va_arg(args, Os_desc *);

	Dbg_print("  segment=%s, section symbol[%d]=%s",
		(*sgp->sg_name ? sgp->sg_name : Nullstr), ndx, osp->os_name);
}

void
_Dbg_syms_11()
{
	Dbg_print("");
	Dbg_print("symbol table processing; final update");
	Dbg_print("             value    size   type "
		"bind  shndx");
}

void
_Dbg_syms_12(va_list args)
{
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Elf_sym_table_entry("old", lsp->ls_sym, NULL, lsp->ls_name);
}

void
_Dbg_syms_13(va_list args)
{
	Sym *		sym =	va_arg(args, Sym *);
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Elf_sym_table_entry("new", sym, NULL, _conv_deftag_str(lsp->ls_ref));
}

void
_Dbg_syms_14(va_list args)
{
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Elf_sym_table_entry("new", lsp->ls_sym, NULL, lsp->ls_name);
}

void
_Dbg_syms_15(va_list args)
{
	Ldsym *		lsp =	va_arg(args, Ldsym *);
	const char *	name =	va_arg(args, char *);

	Dbg_print("symbol=%s; updated", name);
	if (_Dbg_mask & DBG_DETAIL)
		Elf_sym_table_entry(" ", lsp->ls_sym, NULL,
			_conv_deftag_str(lsp->ls_ref));
}

void
_Dbg_syms_16(va_list args)
{
	const char *	name =	va_arg(args, char *);

	Dbg_print("symbol=%s; creating", name);
}

void
_Dbg_syms_17(va_list args)
{
	int		ndx =	va_arg(args, int);
	const char *	name =	va_arg(args, char *);
	int		row =	va_arg(args, int);
	int		col =	va_arg(args, int);

	Dbg_print("symbol[%d]=%s  (global); resolving [%d][%d]",
		ndx, name, row, col);
}
void
_Dbg_syms_18(va_list args)
{
	Sym *		osym =	va_arg(args, Sym *);
	Sym *		nsym =	va_arg(args, Sym *);
	Ldsym *		lsp =	va_arg(args, Ldsym *);
	Ifl_desc *	ifl =	va_arg(args, Ifl_desc *);

	if (_Dbg_mask & DBG_DETAIL) {
		Elf_sym_table_entry("old", osym, NULL, lsp->ls_file->ifl_name);
		Elf_sym_table_entry("new", nsym, NULL, ifl->ifl_name);
	}
}

void
_Dbg_syms_19(va_list args)
{
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Elf_sym_table_entry("resolved", lsp->ls_sym, NULL,
		_conv_deftag_str(lsp->ls_ref));
}
