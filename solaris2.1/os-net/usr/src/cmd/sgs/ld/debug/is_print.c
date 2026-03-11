/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)is_print.c	1.3	92/07/14 SMI"	/* SVR4.0 6.2/18.2 */

/*LINTLIBRARY*/

#include	"globals.h"
#include	"debug.h"


/*
 * Print out a single `input section descriptor' entry.
 */
void
#ifdef	__STDC__
Dbg_is_desc_entry(Is_desc * isp, Boolean detail)
#else
Dbg_is_desc_entry(isp, detail)
	Is_desc *	isp;
	Boolean		detail;		/* Short or long listing. */
#endif
{
	if (detail) {
		lderror(MSG_DEBUG, "  is_name:    %s", isp->is_name);
		Dbg_shdr_entry(isp->is_shdr);
		lderror(MSG_DEBUG, "  is_vaddr:   %#-8x  is_ndx:   %d",
			isp->is_vaddr, isp->is_ndx);
		lderror(MSG_DEBUG, "  is_offset:  %#-8x  is_displ: %#x",
			isp->is_offset, isp->is_displ);
		lderror(MSG_DEBUG, "  is_osdesc:  %#-8x  is_file:  %s",
			isp->is_osdesc, (isp->is_file ?
			isp->is_file->ifl_name : Nullstr));
		lderror(MSG_DEBUG, "  is_indata:  type=%d, size=%#x, "
			"offset=%#x, align=%d", isp->is_indata->d_type,
			isp->is_indata->d_size, isp->is_indata->d_off,
			isp->is_indata->d_align);
	} else
		lderror(MSG_DEBUG, "    %9s %#8x %#8x %#8x  %s",
			isp->is_name,
			(rflag) ? isp->is_displ : isp->is_vaddr,
			isp->is_offset, isp->is_shdr->sh_size,
			(isp->is_file ? isp->is_file->ifl_name : Nullstr));
}
