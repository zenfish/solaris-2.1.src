/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)shdr.c	1.3	92/07/14 SMI"

/* LINTLIBRARY */

#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single `section header' entry.
 */
void
Elf_shdr_entry(Shdr * shdr)
{
	Dbg_print("    sh_addr:      %#-8x  sh_flags:   %s",
		shdr->sh_addr, _conv_secflg_str(shdr->sh_flags));
	Dbg_print("    sh_size:      %#-8x  sh_type:    %s",
		shdr->sh_size, _conv_sectyp_str(shdr->sh_type));
	Dbg_print("    sh_offset:    %#-8x  sh_entsize: %#x",
		shdr->sh_offset, shdr->sh_entsize);
	Dbg_print("    sh_link:      %#-8d  sh_info:    %d",
		shdr->sh_link, shdr->sh_info);
	Dbg_print("    sh_addralign: %#-8x", shdr->sh_addralign);
}
