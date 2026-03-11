/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)segments.c	1.4	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdarg.h>
#include	"globals.h"
#include	"_debug.h"

/*
 * Print out a single `segment descriptor' entry.
 */
void
Elf_sg_desc_entry(int ndx, Sg_desc * sgp)
{
	Phdr	phdr =	sgp->sg_phdr;

	Dbg_print("segment[%d] sg_name:  %s", ndx, (sgp->sg_name ?
		(*sgp->sg_name ? sgp->sg_name : Nullstr) : Nullstr));

	Dbg_print("  phdr.p_offset: %#-8x  phdr.p_type:  %s",
		phdr.p_offset, _conv_phdrtyp_str(phdr.p_type));
	Dbg_print("  phdr.p_vaddr:  %#-8x  phdr.p_paddr: %#x",
		phdr.p_vaddr, phdr.p_paddr);
	Dbg_print("  phdr.p_filesz: %#-8x  phdr.p_memsz: %#x",
		phdr.p_filesz, phdr.p_memsz);
	Dbg_print("  phdr.p_align:  %#-8x  phdr.p_flags: %s",
		phdr.p_align, _conv_phdrflg_str(phdr.p_flags));
	Dbg_print("  sg_length:     %#x", sgp->sg_length);
	Dbg_print("  sg_flags:      %s",
		_conv_segaflg_str(sgp->sg_flags));
	if (sgp->sg_sizesym && sgp->sg_sizesym->ls_name)
		Dbg_print("  sg_sizesym:    %s",
			sgp->sg_sizesym->ls_name);
}

void
_Dbg_seg_1()
{
	Dbg_print("");
	Dbg_print("Segment Descriptor List (in use)");
}

void
_Dbg_seg_2(va_list args)
{
	int		ndx =	va_arg(args, int);
	Sg_desc *	sgp =	va_arg(args, Sg_desc *);

	Elf_sg_desc_entry(ndx, sgp);
}

/*
 * Print out all `segment descriptor' entries (reference seg_list).
 */
void
_Dbg_seg_3(va_list args)
{
	List *		lsg =	va_arg(args, List *);
	Boolean		detail = va_arg(args, Boolean);
	Listnode *	lnp;
	Sg_desc *	sgp;
	int		ndx = 1;

	Dbg_print("");
	Dbg_print("Segment Descriptor List (available)");
	for (LIST_TRAVERSE(lsg, lnp, sgp)) {
		Elf_sg_desc_entry(ndx, sgp);
		ndx++;

		if (detail && sgp->sg_osdescs.head != NULL &&
		    sgp->sg_osdescs.head->data != NULL)
			Elf_os_desc_print(&(sgp->sg_osdescs), detail);
	}
}

/*
 * Set up a title for printing the output and input section information.
 */
void
_Dbg_seg_4(va_list args)
{
	Os_desc *	osp =	va_arg(args, Os_desc *);
	int		ndx =	va_arg(args, int);

	Dbg_print("  section[%d] os_name:  %s", ndx, osp->os_name);
	Elf_os_desc_entry(osp, FALSE);
	if (_Dbg_mask & DBG_DETAIL)
		Dbg_print("       insect    vaddr   offset     size");
}

void
_Dbg_seg_5(va_list args)
{
	Is_desc *	isp =	va_arg(args, Is_desc *);

	Elf_is_desc_entry(isp, FALSE);
}
