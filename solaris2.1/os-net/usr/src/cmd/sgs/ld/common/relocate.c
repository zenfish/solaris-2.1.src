/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)relocate.c	1.8	92/07/14 SMI"	/* SVR4 6.2/18.2 */

/*
 * set-up for relocations
 */

#include	<string.h>
#include	<stdio.h>
#include	"globals.h"
#include	"debug.h"

extern	Word	orels;

static void
#ifdef	__STDC__
make_rela(Ofl_desc * ofl, Os_desc * osp)
#else
make_rela(ofl, osp)
	Ofl_desc *	ofl;
	Os_desc	*	osp;
#endif
{
	Is_desc	*	rsp;

	rsp = NEWZERO(Is_desc);
	rsp->is_shdr = NEWZERO(Shdr);
	rsp->is_shdr->sh_type = SHT_RELA;
	if (dmode && (osp->os_shdr->sh_flags & SHF_ALLOC)) {
		rsp->is_shdr->sh_flags = SHF_ALLOC;
		if (ofl->ofl_isrela == (Is_desc *)0)
			ofl->ofl_isrela = rsp;
	}
	rsp->is_shdr->sh_size = osp->os_szoutrel;
	rsp->is_shdr->sh_addralign = WORD_ALIGN;
	if ((rsp->is_shdr->sh_entsize = elf_fsize(ELF_T_RELA, 1,
		ofl->ofl_libver)) == 0)
		lderror(ERR_ELF, Errmsg_efsz, ofl->ofl_name);
	rsp->is_name = (char*)mymalloc(strlen(".rela") +
				strlen(osp->os_name) + 1);
	(void) strcpy((char *)rsp->is_name, ".rela");
	(void) strcat((char *)rsp->is_name, osp->os_name);
	rsp->is_osdesc = osp;
	rsp->is_indata = NEWZERO(Elf_Data);
	rsp->is_indata->d_buf = (char *)mymalloc(osp->os_szoutrel);
	rsp->is_indata->d_type = ELF_T_RELA;
	rsp->is_indata->d_size = osp->os_szoutrel;
	rsp->is_indata->d_align = WORD_ALIGN;
	rsp->is_indata->d_version = ofl->ofl_libver;
	osp->os_outrels = rsp;
	place_section(ofl, rsp);
}

/*
 * Count the number of output relocation entries and global offset table or
 * procedure linkage table entries.  This function searches the segment and
 * outsect lists and passes each input reloc section to reloc_count().
 * It allocates space for any output relocations needed.
 */
void
#ifdef	__STDC__
count_relentries(Ofl_desc * ofl)
#else
count_relentries(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	np1, * np2, * np3, * np4;
	Sg_desc	*	sgp;
	Os_desc *	osp;
	Is_desc *	isp;
	Is_desc *	rsp;

	ofl->ofl_gotcnt = GOT_XNumber;
	ofl->ofl_pltcnt = PLT_XNumber;

	for (LIST_TRAVERSE(&seg_list, np1, sgp)) {
	    for (LIST_TRAVERSE(&(sgp->sg_osdescs), np2, osp)) {
		osp->os_szinrel = osp->os_szoutrel = 0;
		    for (LIST_TRAVERSE(&(osp->os_isdescs), np3, isp)){
			for (LIST_TRAVERSE(&(isp->is_relisdesc), np4, rsp)) {
				osp->os_szinrel += rsp->is_shdr->sh_size;
				DBG_CALL((DBG_REL_1, sgp, isp));

				/*
				 * When creating a relocatable object there
				 * are the same number of output relocations
				 * as there are input relocations.
				 */
				if (rflag) {
					osp->os_szoutrel +=
						rsp->is_shdr->sh_size;
					continue;
				}
				reloc_count(ofl, isp, rsp, osp);
			} /* end reloc list traversal */
		    } /* end is_desc list traversal */

		    ofl->ofl_relasz += osp->os_szoutrel;

		    /* Create output relocation section.  */
		    if (osp->os_szoutrel) {
			make_rela(ofl, osp);

			/*
			 * Check for relocations against
			 * non-writable allocatable sections.
			 */
			if (!textrel && ((osp->os_shdr->sh_flags &
			    (SHF_ALLOC|SHF_WRITE)) == SHF_ALLOC))
			    textrel = TRUE;
		    }
		} /* end outsect list traversal */
	} /* end seg_list traversal */

	/*
	 * The total relocation size (to be stored in .dynamic).
	 */
	ofl->ofl_relasz += ofl->ofl_relagotsz + ofl->ofl_relapltsz +
		ofl->ofl_relabsssz;

	/*
	 * Make GOT section.
	 */
	if (ofl->ofl_gotcnt != GOT_XNumber ||
		sym_find(Got_sym, SYM_NOHASH) != 0 ||
		sym_find(Got_usym, SYM_NOHASH) != 0) {
		make_got(ofl);
		if (ofl->ofl_isrela == (Is_desc *)0)
		    ofl->ofl_isrela = ofl->ofl_isgot->is_osdesc->os_outrels;
		allocate_got();
	}

	/*
	 * The following line must always be executed -- no early returns
	 * from this function.
	 */
	if (ofl->ofl_etype != ET_REL)
		make_bss(ofl);

	/*
	 * Allocate copy relocations to the bss section.
	 */
	if (ofl->ofl_relabsssz) {
		ofl->ofl_isbss->is_osdesc->os_szoutrel = ofl->ofl_relabsssz;
		make_rela(ofl, ofl->ofl_isbss->is_osdesc);
	}

	/*
	 * Make the plt section, this is last to ensure that the .rel.plt
	 * section is after all the other .rel sections.
	 */
	if (ofl->ofl_pltcnt != PLT_XNumber) {
		make_plt(ofl);
		if (ofl->ofl_isrela == (Is_desc *)0)
		    ofl->ofl_isrela = ofl->ofl_isplt->is_osdesc->os_outrels;
	}
}

/*
 * Process relocations.  Finds every input relocation section for each output
 * section and invokes reloc_sec() to relocate that section.
 */
void
#ifdef	__STDC__
reloc_process(Ofl_desc * ofl)
#else
reloc_process(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	np1, * np2, * np3, * np4;
	Sg_desc *	sgp;
	Os_desc *	osp;
	Is_desc *	isp, * rsp;
	unsigned	ndx = 0;

	/*
	 * Determine the index of the symbol table referenced.
	 */
	if (dmode)
		ndx = elf_ndxscn(ofl->ofl_isdynsym->is_osdesc->os_scn);
	else if (!sflag || rflag)
		ndx = elf_ndxscn(ofl->ofl_issymtab->is_osdesc->os_scn);

	/*
	 * Calculate offset of PLT relocations within output relocation
	 * sections - used for creating PLT entries.
	 * Set link and info fields in GOT and PLT section headers.
	 */
	if (dmode) {
		Os_desc	*	osc;
		Shdr *		shdr;

		if (ofl->ofl_isplt) {
			osc = ofl->ofl_isplt->is_osdesc;
			if (osc->os_szoutrel) {
				shdr = osc->os_outrels->is_osdesc->os_shdr;
				shdr->sh_link = ndx;
				shdr->sh_info = elf_ndxscn(osc->os_scn);
			}
		}
		if (ofl->ofl_isgot) {
			osc = ofl->ofl_isgot->is_osdesc;
			if (osc->os_szoutrel) {
				shdr = osc->os_outrels->is_osdesc->os_shdr;
				shdr->sh_link = ndx;
				shdr->sh_info = elf_ndxscn(osc->os_scn);
			}
		}
		if (ofl->ofl_isbss){
			osc = ofl->ofl_isbss->is_osdesc;
			if (osc->os_szoutrel) {
				shdr = osc->os_outrels->is_osdesc->os_shdr;
				shdr->sh_link = ndx;
				shdr->sh_info = elf_ndxscn(osc->os_scn);
			}
		}
	}

	/*
	 * Re-initialize counters. These are used to provide relocation
	 * offsets within the output buffers.
	 */
	ofl->ofl_relapltsz = 0;
	ofl->ofl_relagotsz = 0;
	ofl->ofl_relabsssz = 0;

	/*
	 * read through segment list for output sections and process each
	 * output section in this segment
	 */
	for (LIST_TRAVERSE(&seg_list, np1, sgp)) {
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), np2, osp)) {
			if (osp->os_szoutrel) {
				if (!dmode && sflag && !rflag)
					lderror(ERR_FATAL,
					    "internal error, output relocations"
					    " for output section %s with sflag "
					    "set", osp->os_name);
				osp->os_outrels->is_osdesc->
				    os_shdr->sh_link = ndx;
				osp->os_outrels->is_osdesc->
				    os_shdr->sh_info =
				    elf_ndxscn(osp->os_scn);
			}

			if (osp->os_szinrel == 0)
				continue;

			/*
			 * Process each input section in this output
			 * section and find each relocation section.
			 */
			orels = 0;
			for (LIST_TRAVERSE(&(osp->os_isdescs), np3, isp)) {
				for (LIST_TRAVERSE(&(isp->is_relisdesc),
				    np4, rsp)) {
					DBG_CALL((DBG_REL_2, sgp, isp));
					reloc_sec(ofl, isp, rsp, osp);
				}
			}

			/*
			 * If -z text option was given, and we have
			 * output relocations for non-writable, allocatable
			 * sections, we issue a diagnostic and exit
			 */
			if (dmode && ztflag) {
				if (osp->os_szoutrel &&
					((osp->os_shdr->sh_flags &
					(SHF_ALLOC|SHF_WRITE)) == SHF_ALLOC))
					lderror(ERR_FATAL,
						"relocations remain against "
						"allocatable but non-writable "
						"sections");
			}

		}
	}
	if (dmode && ofl->ofl_isgot)
		fillin_gotplt(ofl);
}

/*
 * If relocations remain against allocatable but non-writable sections, ie.
 * the -ztext test, print offending symbols in tabular form similar to the
 * way undefined symbols are presented.  Called from reloc_count().
 */
static Boolean	reloc_title = TRUE;

static void
reloc_remain_title()
{
	(void) fprintf(stderr, "Text relocation remains\t\t\t      "
		"referenced\n");
	(void) fprintf(stderr, "    against symbol\t\t    "
		"offset\tin file\n");

	reloc_title = FALSE;
}

void
#ifdef	__STDC__
reloc_remain_entry(CONST char * symbol, Word offset, CONST char * file)
#else
reloc_remain_entry(symbol, offset, file)
	CONST char *	symbol;
	Word  		offset;
	CONST char *	file;
#endif
{
	if (reloc_title)
		reloc_remain_title();

	(void) fprintf(stderr, "%-35s 0x%-8x\t%s\n", symbol,
		(int) offset, file);
}
