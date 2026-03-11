/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)sections.c	1.4	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single output section descriptor entry.
 */
void
Elf_os_desc_entry(Os_desc * osp, Boolean detail)
{
	Listnode *	lnp;
	Is_desc *	isp;

	Elf_shdr_entry(osp->os_shdr);

	if (detail && osp->os_isdescs.head) {
		Dbg_print("       insect    vaddr   offset     size");
		for (LIST_TRAVERSE(&(osp->os_isdescs), lnp, isp))
			Elf_is_desc_entry(isp, FALSE);
	}
}


/*
 * Print all `output section descriptor' entries for the supplied list.
 */
void
Elf_os_desc_print(List * lp, Boolean detail)
{
	Listnode *	lnp;
	Os_desc *	osp;
	int		count = 1;

	Dbg_print("  output section descriptor list");
	for (LIST_TRAVERSE(lp, lnp, osp)) {
		Dbg_print("  section[%d] os_name:  %s",
			count, osp->os_name);
		if (detail)
			Elf_os_desc_entry(osp, detail);
		count++;
	}
}

/*
 * Print out a single `input section descriptor' entry.
 */
void
Elf_is_desc_entry(Is_desc * isp, Boolean detail)
{
	if (detail) {
		Dbg_print("  is_name:    %s", isp->is_name);
		Elf_shdr_entry(isp->is_shdr);
		Dbg_print("  is_vaddr:   %#-8x  is_ndx:   %d",
			isp->is_vaddr, isp->is_ndx);
		Dbg_print("  is_offset:  %#-8x  is_displ: %#x",
			isp->is_offset, isp->is_displ);
		Dbg_print("  is_osdesc:  %#-8x  is_file:  %s",
			isp->is_osdesc, (isp->is_file ?
			isp->is_file->ifl_name : Nullstr));
		Dbg_print("  is_indata:  type=%d, size=%#x, "
			"offset=%#x, align=%d", isp->is_indata->d_type,
			isp->is_indata->d_size, isp->is_indata->d_off,
			isp->is_indata->d_align);
	} else
		Dbg_print("    %9s %#8x %#8x %#8x  %s",
			isp->is_name, isp->is_vaddr,
			isp->is_offset, isp->is_shdr->sh_size,
			(isp->is_file ? isp->is_file->ifl_name : Nullstr));
}

void
_Dbg_sec_1(va_list args)
{
	Is_desc *	isp =	va_arg(args, Is_desc *);

	Dbg_print("section=%s; input from object=%s",
		isp->is_name, ((isp->is_file != NULL) ?
		(char *)(isp->is_file->ifl_name) : Nullstr));
}

void
_Dbg_sec_2(va_list args)
{
	Os_desc *	osp =	va_arg(args, Os_desc *);
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);

	Dbg_print("section=%s; added to segment=%s",
		osp->os_name, (sgp->sg_name ? (*sgp->sg_name ?
		sgp->sg_name : Nullstr) : Nullstr));
}

void
_Dbg_sec_3(va_list args)
{
	Os_desc *	osp =	va_arg(args, Os_desc *);
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);

	Dbg_print("section=%s; added to segment=%s (created)",
		osp->os_name, (sgp->sg_name ? (*sgp->sg_name ?
		sgp->sg_name : Nullstr) : Nullstr));
}
