/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)dynamic.c	1.2	92/07/14 SMI"

/* LINTLIBRARY */

#include	<link.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print out the dynamic section entries.
 */
void
Elf_dyn_print(Elf32_Dyn * dyn, const char * names)
{
	const char *	name;
	int		index = 1;

	Dbg_print("\tindex   tag\t  value");

	while (dyn->d_tag != DT_NULL) {
		/*
		 * Print the information numerically, and if possible
		 * as a string.
		 */
		if ((dyn->d_tag == DT_NEEDED) ||
		    (dyn->d_tag == DT_SONAME) ||
		    (dyn->d_tag == DT_FILTER) ||
		    (dyn->d_tag == DT_RPATH))
			name = names + dyn->d_un.d_ptr;
		else
			name = (const char *)"";

		Dbg_print("\t[%d]\t%-8s  %-10#x  %s", index,
			_conv_dyntag_str(dyn->d_tag), dyn->d_un.d_val,
			name);

		index++;
		dyn++;
	}
}
