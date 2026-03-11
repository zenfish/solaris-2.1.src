/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)ecrit.c	1.4	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single `entry criteria' entry.
 */
void
Elf_ec_list_entry(Ent_crit * ecp)
{
	Listnode *	lnp;
	char *		cp;

	Dbg_print("  ec_name:       %-8s  ec_attrmask:  %s",
		(ecp->ec_name ? ecp->ec_name : Nullstr),
		_conv_secflg_str(ecp->ec_attrmask));
	Dbg_print("  ec_segment:    %-8s  ec_attrbits:  %s",
		(ecp->ec_segment->sg_name ? ecp->ec_segment->sg_name : Nullstr),
		_conv_secflg_str(ecp->ec_attrbits));
	Dbg_print("  ec_type:       %s",
		_conv_sectyp_str(ecp->ec_type));
	if (ecp->ec_files.head) {
		Dbg_print("  ec_files:");
		for (LIST_TRAVERSE(&(ecp->ec_files), lnp, cp))
			Dbg_print("    %s", cp);
	}
}


/*
 * Print out all `entrance criteria' entries (reference ecrit_list).
 */
void
_Dbg_ecr_1(va_list args)
{
	List *		lec =	va_arg(args, List *);
	Boolean 	dmode =	va_arg(args, Boolean);
	Listnode *	lnp;
	Ent_crit *	ecp;
	int		ndx = 1;

	Dbg_print("");
	Dbg_print("%s Entrance Criteria List (available)",
		(dmode ? "Dynamic" : "Static"));
	for (LIST_TRAVERSE(lec, lnp, ecp)) {
		Dbg_print("entrance criteria[%d]", ndx);
		Elf_ec_list_entry(ecp);
		ndx++;
	}
}
