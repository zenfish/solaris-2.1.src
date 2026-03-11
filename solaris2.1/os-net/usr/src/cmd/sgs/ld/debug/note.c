/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)note.c	1.2	92/07/14 SMI"

/* LINTLIBRARY */

#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single `section header' entry.
 */
void
Elf_note_entry(long * np)
{
	long	namesz, descsz;
	int	cnt;

	namesz = *np++;
	descsz = *np++;

	Dbg_print("    type:         %#-8x", *np++);
	if (namesz) {
		char *	name = (char *)np;

		Dbg_print("");
		Dbg_print("    %s", name);
		name += (namesz + (sizeof (long) - 1)) &
			~(sizeof (long) - 1);
		/* LINTED */
		np = (long *)name;
	}
	if (descsz) {
		for (cnt = 1; descsz; np++, cnt++, descsz -= sizeof (long))
			Dbg_print("    desc[%d]:      %#x  (%d)", cnt,
				*np, *np);
	}
}
