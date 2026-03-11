/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)relocate.c	1.5	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print a relocation entry. This can either be an input or output
 * relocation record, and specifies the relocation section for which is
 * associated.
 */
void
Elf_reloc_entry(const char * prestr, const char * type, Word offset,
	Word addend, const char * sec, const char * name)
{
	Dbg_print("  %3s %-16s %10#x %10#x  %-11.11s %s",
		prestr, type, offset, addend, sec, name);
}

/*
 * Print the actual relocation being applied to the specified output
 * section, the offset represents the actual relocation address, and the
 * value is the new data being written to that address).
 */
static void
Elf_reloc_apply(Word offset, Word value, const char * sec)
{
	Dbg_print("\t\t\t      %10#x %10#x  %-11.11s",
		offset, value, sec);
}

/*
 * Print out relocation header information.  Can be used for relocation
 * counting and processing.
 */
static void
Elf_reloc_print(const char * prestr, Sg_desc * sgp, Is_desc * isp,
	Boolean detail)
{
	Dbg_print("");
	Dbg_print("%s: segment=%s, file=%s", prestr,
		(sgp->sg_name ?
		(*sgp->sg_name ? sgp->sg_name : Nullstr) : Nullstr),
		((isp->is_file != NULL) ?
		isp->is_file->ifl_name : Nullstr));
	if (detail) {
		Dbg_print("\t\ttype\t\t  offset     addend  "
			"section     symbol");
		Dbg_print("\t\t\t\t\t      value");
	}
}

void
_Dbg_rel_1(va_list args)
{
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);
	Is_desc *	isp =	va_arg(args, Is_desc *);

	Elf_reloc_print("relocation counting", sgp, isp, FALSE);
}

void
_Dbg_rel_2(va_list args)
{
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);
	Is_desc *	isp =	va_arg(args, Is_desc *);

	Elf_reloc_print("relocation processing", sgp, isp,
		(_Dbg_mask & DBG_DETAIL));
}

void
_Dbg_rel_3(va_list args)
{
	Word		rtype =	va_arg(args, Word);
	Addr		off =	va_arg(args, Addr);
	Elf32_Sword	add =	va_arg(args, Elf32_Sword);
	const char *	name =	va_arg(args, char *);
	Os_desc *	osp =	va_arg(args, Os_desc *);

	Elf_reloc_entry("out", _conv_rel_type_str(rtype), off, add,
		osp->os_outrels->is_name, name);
}

void
_Dbg_rel_4(va_list args)
{
	Ldsym *		lsp =	va_arg(args, Ldsym *);

	Elf_sym_table_entry("updated", lsp->ls_sym, NULL, lsp->ls_name);
}

void
_Dbg_rel_5(va_list args)
{
	Word		rtype =	va_arg(args, Word);
	Addr		off =	va_arg(args, Addr);
	Elf32_Sword	add =	va_arg(args, Elf32_Sword);
	const char *	name =	va_arg(args, char *);
	Is_desc *	isp =	va_arg(args, Is_desc *);

	Elf_reloc_entry("in", _conv_rel_type_str(rtype), off, add,
		isp->is_name, name);
}
void
_Dbg_rel_6(va_list args)
{
	Word		off =	va_arg(args, Word);
	Word		value =	va_arg(args, Word);
	const char *	name =	va_arg(args, char *);

	Elf_reloc_apply(off, value, (name ? name : ""));
}
