/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)phdr.c	1.2	92/07/14 SMI"

/* LINTLIBRARY */

#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single `section header' entry.
 */
void
Elf_phdr_entry(Phdr * phdr)
{
	Dbg_print("    p_vaddr:      %#-8x  p_flags:    %s",
		phdr->p_vaddr, _conv_phdrflg_str(phdr->p_flags));
	Dbg_print("    p_paddr:      %#-8x  p_type:     %s",
		phdr->p_paddr, _conv_phdrtyp_str(phdr->p_type));
	Dbg_print("    p_filesz:     %#-8x  p_memsz:    %#x",
		phdr->p_filesz, phdr->p_memsz);
	Dbg_print("    p_offset:     %#-8x  p_align:    %#x",
		phdr->p_offset, phdr->p_align);
}
