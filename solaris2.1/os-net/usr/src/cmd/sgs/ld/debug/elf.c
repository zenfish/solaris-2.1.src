/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)elf.c	1.2	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

static const char
	* Format_edbs =	"Elf Data Buffers",
	* Format_secn =	"  section name:  %s",
	* Format_etil =	"             buf type      size offset al file",
	* Format_emem = "  %3s %#10x %-5s %#8x %#6x %2d %s";


void
Elf_elf_data(const char * str, Elf_Data * data, const char * file)
{
	Dbg_print(Format_emem, str, data->d_buf,
		_conv_d_type_str(data->d_type), data->d_size,
		data->d_off, data->d_align, file);
}

void
Elf_elf_header(Ehdr * ehdr)
{
	Byte *	byte =	&(ehdr->e_ident[0]);

	Dbg_print("");
	Dbg_print("ELF Header");

	Dbg_print("  ei_magic:   { 0x%x, %c, %c, %c }",
		byte[EI_MAG0],
		(byte[EI_MAG1] ? byte[EI_MAG1] : '0'),
		(byte[EI_MAG2] ? byte[EI_MAG2] : '0'),
		(byte[EI_MAG3] ? byte[EI_MAG3] : '0'));
	Dbg_print("  ei_class:   %-12s  ei_data:      %s",
		_conv_eclass_str(ehdr->e_ident[EI_CLASS]),
		_conv_edata_str(ehdr->e_ident[EI_DATA]));
	Dbg_print("  e_machine:  %-12s  e_version:    %s",
		_conv_emach_str(ehdr->e_machine),
		_conv_ever_str(ehdr->e_version));
	Dbg_print("  e_type:     %s", _conv_etype_str(ehdr->e_type));
	Dbg_print("  e_version:  %s", "EV_VERSION");
	Dbg_print("  e_flags:    0x%x", ehdr->e_flags);

	Dbg_print("  e_entry:    %#8x  e_ehsize:     %2d  "
		"e_shstrndx:   %2d",
		ehdr->e_entry, ehdr->e_ehsize, ehdr->e_shstrndx);
	Dbg_print("  e_shoff:    %#8x  e_shentsize:  %2d  "
		"e_shnum:      %2d",
		ehdr->e_shoff, ehdr->e_shentsize, ehdr->e_shnum);
	Dbg_print("  e_phoff:    %#8x  e_phentsize:  %2d  "
		"e_phnum:      %2d",
		ehdr->e_phoff, ehdr->e_phentsize, ehdr->e_phnum);
}


static Boolean	is_title = TRUE;

void
_Dbg_elf_1(va_list args)
{
	Os_desc *	osp =	va_arg(args, Os_desc *);
	Listnode *	lnp;
	Is_desc *	isp;

	if (is_title) {
		Dbg_print("");
		Dbg_print(Format_edbs);
		is_title = FALSE;
	}

	Dbg_print(Format_secn, osp->os_name);
	Dbg_print(Format_etil);

	for (LIST_TRAVERSE(&(osp->os_isdescs), lnp, isp))
		Elf_elf_data("in", isp->is_indata,
			(isp->is_file ? isp->is_file->ifl_name : ""));
}

static Boolean	os_title = TRUE;

void
_Dbg_elf_2(va_list args)
{
	Os_desc *	osp =	va_arg(args, Os_desc *);

	if (os_title) {
		Dbg_print("");
		Dbg_print(Format_edbs);
		os_title = FALSE;
	}

	Dbg_print(Format_secn, osp->os_name);
	Dbg_print(Format_etil);

	Elf_elf_data("out", osp->os_outdata, "");
}

void
_Dbg_elf_3(va_list args)
{
	Ehdr *	ehdr =	va_arg(args, Ehdr *);

	Elf_elf_header(ehdr);
}
