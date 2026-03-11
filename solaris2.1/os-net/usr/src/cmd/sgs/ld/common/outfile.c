/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)outfile.c	1.15	92/08/20 SMI"	/* SVR4 6.2/18.2 */

/*
 * Write the a.out file.
 *
 * The a.out file format is fully described in the ABI.  Below is a short
 * summary of format to be produced by ld.
 *
 * 	EHDR
 * 	[PHDR]			Only present if the file is executable.
 * 	LOADABLE SECTIONS
 *	...
 * 	NON-LOADABLE SECTIONS	Comments, debug, etc.
 * 	...
 * 	SYMTAB
 * 	STRTAB
 * 	RELOC SECTIONS		Only present if the file is relocatable (-r).
 * 	...
 * 	SHSTRTAB
 * 	SHDR
 */

#include	<stdio.h>
#include	<string.h>
#include	<sys/stat.h>
#include	<fcntl.h>
#include	"link.h"
#include	"globals.h"
#include	"debug.h"

extern	int	errno;

/*
 * Define global pointers into the .symtab and .dynstr data areas.  Notice
 * that these are initialized in one routine but may be referenced in
 * others, this makes the order of building some of the output sections
 * important (refer to order in main()).
 */
static char *	strtab;			/* .symtab table data pointer  */
static char *	dynstr;			/* .dynstr table data pointer */

/*
 * Build the output file dynamic symbol table and the associated hash table.
 */
void
#ifdef	__STDC__
build_odynsym(Ofl_desc * ofl)
#else
build_odynsym(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp1, * lnp2;
	Sg_desc *	sgp;
	Os_desc *	osp;
	Ldsym *		lsp;
	Word		bkt;
	Sym *		dynsym;		/* symbol table pointer */
	Word *		hashtab;	/* hash table pointer */
	Word *		bucket;		/* hash table bucket pointer */
	Word *		chain;		/* hash table chain pointer */
	Word		hashval;	/* value of hash function */
	Word		ndx;		/* index of first free chain slot */

	/*
	 * Initialize the hash table.
	 */
	hashtab = (Word *)(ofl->ofl_ishash->is_indata->d_buf);
	bucket = &hashtab[2];
	chain = &hashtab[2 + ofl->ofl_hashbkts];
	hashtab[0] = ofl->ofl_hashbkts;
	hashtab[1] = ofl->ofl_shdrcnt + ofl->ofl_globcnt + 1;
	ndx = ofl->ofl_shdrcnt + 1;

	/*
	 * Initialize pointers to the symbol table entries and the symbol
	 * table strings.
	 */

	dynsym = (Sym *)ofl->ofl_isdynsym->is_indata->d_buf + 1;
	dynstr = (char *)ofl->ofl_isdynstr->is_indata->d_buf + 1;
/*
	 * Add a section symbol for each output section.
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp))
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp2, osp)) {
			dynsym->st_info = ELF_ST_INFO(STB_LOCAL, STT_SECTION);
			dynsym->st_shndx = osp->os_ndxscnsym;
			dynsym->st_value = osp->os_shdr->sh_addr;
			dynsym++;
		}


	/*
	 * We must now traverse ld's internal symbol table and add the
	 * appropriate symbols to the dynsym symbol table we are
	 * constructing and hash these symbols.
	 */
	for (bkt = 0; bkt < SYM_NBKTS; bkt++)
		for (LIST_TRAVERSE(&(Ldsym_bkt[bkt]), lnp1, lsp)) {
			if (lsp->ls_ref != REF_DYN_SEEN) {
				*dynsym = *(lsp->ls_sym);
				dynsym->st_name = dynstr -
				    (char *)ofl->ofl_isdynstr->is_indata->d_buf;
				(void) strcpy(dynstr, lsp->ls_name);
				dynstr += strlen(lsp->ls_name) + 1;
				dynsym->st_value = lsp->ls_sym->st_value;
				dynsym++;

				hashval = lsp->ls_hash % ofl->ofl_hashbkts;
				chain[ndx] = bucket[hashval];
				bucket[hashval] = ndx;
				ndx++;
			}
		}

	/*
	 * Fill in the dynamic symbol tables string table index and the
	 * first global symbol offset.
	 */
	if ((ofl->ofl_isdynsym->is_osdesc->os_shdr->sh_link =
	    elf_ndxscn(ofl->ofl_isdynstr->is_osdesc->os_scn)) == SHN_UNDEF)
		lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);
	ofl->ofl_isdynsym->is_osdesc->os_shdr->sh_info = ofl->ofl_shdrcnt + 1;

	/*
	 * Fill in the hash tables symbol table index.
	 */
	if ((ofl->ofl_ishash->is_osdesc->os_shdr->sh_link =
	    elf_ndxscn(ofl->ofl_isdynsym->is_osdesc->os_scn)) == SHN_UNDEF)
		lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);
}

/*
 * Build the output file program header.
 */
void
#ifdef	__STDC__
build_ophdr(Ofl_desc * ofl)
#else
build_ophdr(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp;
	Sg_desc *	sgp;
	Ldsym *		lsp;
	int		nseg = 0;	/* number of segments seen so far */

	/*
	 * Fill in the entry point, using any -e options first, or the
	 * standard entry points `_start' and `main'.  By default the e_entry
	 * will be filled with the start address of the first text segment
	 * (refer update_file()).
	 */
	if (ofl->ofl_entry) {
		if (((lsp = sym_find(ofl->ofl_entry, SYM_NOHASH)) == NULL) ||
			(lsp->ls_ref != REF_REL_NEED))
			lderror(ERR_FATAL, "entry point symbol `%s' is "
				"undefined", ofl->ofl_entry);
		ofl->ofl_ehdr->e_entry = lsp->ls_sym->st_value;
	} else if (((lsp = sym_find("_start", SYM_NOHASH)) != NULL) &&
			(lsp->ls_ref == REF_REL_NEED)) {
		ofl->ofl_ehdr->e_entry = lsp->ls_sym->st_value;
	} else if (((lsp = sym_find("main", SYM_NOHASH)) != NULL) &&
			(lsp->ls_ref == REF_REL_NEED)) {
		ofl->ofl_ehdr->e_entry = lsp->ls_sym->st_value;
	}

	/*
	 * Traverse the segment list and add a phdr table entry for each
	 * non-PT_NULL segment found.
	 */
	for (LIST_TRAVERSE(&seg_list, lnp, sgp)) {
		Phdr *	phdr = &(sgp->sg_phdr);
		if ((dmode && ((phdr->p_type == PT_DYNAMIC) ||
		    (phdr->p_type == PT_PHDR && !Gflag) ||
		    (phdr->p_type == PT_INTERP && !Gflag))) ||
		    (phdr->p_type != PT_NULL && sgp->sg_osdescs.head) ||
		    (!Gflag &&
		    phdr->p_type == PT_SHLIB && sgp->sg_osdescs.head))
			ofl->ofl_phdr[nseg++] = sgp->sg_phdr;
	}
}

/*
 * Build the output file symbol table.
 */
void
#ifdef	__STDC__
build_osymtab(Ofl_desc * ofl)
#else
build_osymtab(ofl)
	Ofl_desc *	ofl;
#endif
{
	Sg_desc *	sgp;
	Os_desc *	osp;
	Listnode *	lnp1, * lnp2;
	Ldsym *		lsp;
	Ifl_desc *	ifl;
	Sym *		nsym;		/* new symbol being entered in symtab */
	Word		ndx;
	long		bkt;		/* bucket in the symbol hash table. */

	/*
	 * Point to the start of the new symbol table and its associated
	 * string table (skip the first symbol which is left null).
	 */
	nsym = (Sym *)ofl->ofl_issymtab->is_indata->d_buf + 1;
	strtab = (char *)ofl->ofl_isstrtab->is_indata->d_buf + 1;

	/*
	 * Add the output file name as a symbol and string.
	 */
	nsym->st_info = ELF_ST_INFO(STB_LOCAL, STT_FILE);
	nsym->st_shndx = SHN_ABS;
	nsym->st_name = strtab - (char *)ofl->ofl_isstrtab->is_indata->d_buf;
	(void) strcpy(strtab, ofl->ofl_name);
	strtab += strlen(ofl->ofl_name) + 1;
	nsym++;

	/*
	 * Add a section symbol for each output section.
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp))
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp2, osp)) {
			nsym->st_info = ELF_ST_INFO(STB_LOCAL, STT_SECTION);
			if ((nsym->st_shndx = elf_ndxscn(osp->os_scn)) ==
				SHN_UNDEF)
				lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);
			nsym->st_value = osp->os_shdr->sh_addr;
			nsym++;
		}

	/*
	 * We must now traverse each file's local symbols and add them
	 * to the output symbol table.  Only relocatable object files will
	 * have local symbols saved, they were ignored for .so inputs.
	 */
	for (LIST_TRAVERSE(&Ifl_list, lnp1, ifl)) {
		Sym *		osym;
		int		local;

		if ((local = ifl->ifl_locscnt) == 0)
			continue;
		for (ndx = 1; ndx < local; ndx++) {
			lsp = &(ifl->ifl_locs[ndx]);
			osym = lsp->ls_sym;
			if (ELF_ST_TYPE(osym->st_info) == STT_SECTION)
				continue;
			nsym->st_info = osym->st_info;
			nsym->st_value = osym->st_value;
			nsym->st_size = osym->st_size;
			nsym->st_other = osym->st_other;
			if (ELF_ST_TYPE(osym->st_info) == STT_FILE) {
				nsym->st_shndx = SHN_ABS;
			} else if ((osym->st_shndx == SHN_ABS) ||
			    (osym->st_shndx == SHN_UNDEF)) {
				nsym->st_shndx = osym->st_shndx;
			} else {
				if ((nsym->st_shndx = elf_ndxscn(
				    lsp->ls_scn->is_osdesc->os_scn)) ==
					SHN_UNDEF)
					lderror(ERR_ELF, Errmsg_exsc,
						ofl->ofl_name);
			}
			nsym->st_name = strtab -
			    (char *)ofl->ofl_isstrtab->is_indata->d_buf;
			(void) strcpy(strtab, lsp->ls_name);
			strtab += strlen(lsp->ls_name) + 1;
			nsym++;
		}
	}

	/*
	 * Fill in the index of the first global symbol.
	 */
	ofl->ofl_issymtab->is_osdesc->os_shdr->sh_info =
		ofl->ofl_shdrcnt + ofl->ofl_locscnt + 2;

	/*
	 * Traverse the internal symbol table and add any required globals
	 * to the symbol table.
	 */
	for (bkt = 0; bkt < SYM_NBKTS; bkt++)
		for (LIST_TRAVERSE(&(Ldsym_bkt[bkt]), lnp1, lsp)) {
			if (lsp->ls_ref != REF_DYN_SEEN) {
				*nsym = *(lsp->ls_sym);
				nsym->st_name = strtab -
				    (char *)ofl->ofl_isstrtab->is_indata->d_buf;
				(void) strcpy(strtab, lsp->ls_name);
				strtab += strlen(lsp->ls_name) + 1;

				/*
				 * If a plt index has been assigned to an
				 * undefined function, update the symbols
				 * value to the appropriate plt address.
				 */
				if (dmode && !Gflag && lsp->ls_file &&
				    (lsp->ls_file->ifl_ehdr->e_type ==
				    ET_DYN) &&
				    (ELF_ST_TYPE(lsp->ls_sym->st_info) ==
				    STT_FUNC) && !bflag) {
					if (lsp->ls_PLTndx)
						nsym->st_value =
						    lsp->ls_sym->st_value =
						    ofl->ofl_isplt->is_vaddr +
						    lsp->ls_PLTndx * PLTENTSZ;
				} else
					nsym->st_value =
					    lsp->ls_sym->st_value;
				nsym++;
			}
		}

	/*
	 * Fill in the string table index for this symbol table.
	 */
	if ((ofl->ofl_issymtab->is_osdesc->os_shdr->sh_link =
		elf_ndxscn(ofl->ofl_isstrtab->is_osdesc->os_scn)) == SHN_UNDEF)
		lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);
}

/*
 * Build the dynamic section
 */
void
#ifdef	__STDC__
build_odynamic(Ofl_desc * ofl)
#else
build_odynamic(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp;
	Ifl_desc *	ifl;
	int		ndx = 0;
	Ldsym *		lsp;
	Dyn *		dyn = (Dyn *)ofl->ofl_isdynamic->is_indata->d_buf;

	if ((ofl->ofl_isdynamic->is_osdesc->os_shdr->sh_link =
	    elf_ndxscn(ofl->ofl_isdynstr->is_osdesc->os_scn)) == SHN_UNDEF)
		lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);

	for (LIST_TRAVERSE(&soneeded_list, lnp, ifl)) {
		dyn[ndx].d_tag = DT_NEEDED;
		dyn[ndx].d_un.d_val = dynstr -
			(char *)(ofl->ofl_isdynstr->is_indata->d_buf);
		(void) strcpy(dynstr, ifl->ifl_soname);
		dynstr += strlen(ifl->ifl_soname) + 1;
		ndx++;
	}
	if (((lsp = sym_find(Init_sym, SYM_NOHASH)) != NULL) &&
		lsp->ls_ref == REF_REL_NEED) {
		dyn[ndx].d_tag = DT_INIT;
		dyn[ndx].d_un.d_ptr = lsp->ls_sym->st_value;
		ndx++;
	}
	if (((lsp = sym_find(Fini_sym, SYM_NOHASH)) != NULL) &&
		lsp->ls_ref == REF_REL_NEED) {
		dyn[ndx].d_tag = DT_FINI;
		dyn[ndx].d_un.d_ptr = lsp->ls_sym->st_value;
		ndx++;
	}
	if (ofl->ofl_soname){
		dyn[ndx].d_tag = DT_SONAME;
		dyn[ndx].d_un.d_val = dynstr -
			(char *)(ofl->ofl_isdynstr->is_indata->d_buf);
		(void) strcpy(dynstr, ofl->ofl_soname);
		dynstr += strlen(ofl->ofl_soname) + 1;
		ndx++;
	}
	if (ofl->ofl_filter) {
		dyn[ndx].d_tag = DT_FILTER;
		dyn[ndx].d_un.d_val = dynstr -
			(char *)(ofl->ofl_isdynstr->is_indata->d_buf);
		(void) strcpy(dynstr, ofl->ofl_filter);
		dynstr += strlen(ofl->ofl_filter) + 1;
		ndx++;
	}

	if (ofl->ofl_rpath) {
		dyn[ndx].d_tag = DT_RPATH;
		dyn[ndx].d_un.d_val = dynstr -
			(char *)(ofl->ofl_isdynstr->is_indata->d_buf);
		(void) strcpy(dynstr, ofl->ofl_rpath);
		dynstr += strlen(ofl->ofl_rpath) + 1;
		ndx++;
	}
	dyn[ndx].d_tag = DT_HASH;
	dyn[ndx].d_un.d_ptr = ofl->ofl_ishash->is_vaddr;
	ndx++;
	dyn[ndx].d_tag = DT_STRTAB;
	dyn[ndx].d_un.d_ptr = ofl->ofl_isdynstr->is_vaddr;
	ndx++;
	dyn[ndx].d_tag = DT_SYMTAB;
	dyn[ndx].d_un.d_ptr = ofl->ofl_isdynsym->is_vaddr;
	ndx++;
	dyn[ndx].d_tag = DT_STRSZ;
	dyn[ndx].d_un.d_ptr = ofl->ofl_isdynstr->is_shdr->sh_size;
	ndx++;
	dyn[ndx].d_tag = DT_SYMENT;
	dyn[ndx].d_un.d_ptr = ofl->ofl_isdynsym->is_shdr->sh_entsize;
	ndx++;
	if (dmode && !Gflag) {
		dyn[ndx].d_tag = DT_DEBUG;
		dyn[ndx].d_un.d_ptr = 0;
		ndx++;
	}

	if (textrel) {
		/*
		 * Only the presence of this entry is used in this
		 * implementation, not the value stored.
		 */
		dyn[ndx].d_tag = DT_TEXTREL;
		dyn[ndx].d_un.d_val = 0;
		ndx++;
	}
	if (ofl->ofl_pltcnt != PLT_XNumber) {
		dyn[ndx].d_tag = DT_PLTGOT;
		dyn[ndx].d_un.d_ptr = ofl->ofl_isplt->is_vaddr;
		ndx++;
		dyn[ndx].d_tag = DT_PLTRELSZ;
		dyn[ndx].d_un.d_ptr = ofl->ofl_isrelaplt->is_shdr->sh_size;
		ndx++;
		dyn[ndx].d_tag = DT_PLTREL;
		dyn[ndx].d_un.d_ptr = DT_REL_TYPE;
		ndx++;
		dyn[ndx].d_tag = DT_JMPREL;
		dyn[ndx].d_un.d_ptr = ofl->ofl_isrelaplt->is_vaddr;
		ndx++;
	}

	if (ofl->ofl_relasz) {
		dyn[ndx].d_tag = DT_REL_TYPE;
		dyn[ndx].d_un.d_ptr = ofl->ofl_isrela->is_vaddr;
		ndx++;
		dyn[ndx].d_tag =
			(DT_REL_TYPE == DT_REL ? DT_RELSZ : DT_RELASZ);
		dyn[ndx].d_un.d_ptr = ofl->ofl_relasz;
		ndx++;
		dyn[ndx].d_tag =
			(DT_REL_TYPE == DT_REL ? DT_RELENT : DT_RELAENT);
		dyn[ndx].d_un.d_ptr = sizeof (Rel);
		ndx++;
	}
	if (Bflag_symbolic) {
		dyn[ndx].d_tag = DT_SYMBOLIC;
		ndx++;
	}
	dyn[ndx].d_tag = DT_NULL;
	dyn[ndx].d_un.d_val = 0;
}

/*
 * Generate a text fill buffer.
 */
static void
#ifdef	__STDC__
fill_text(Ofl_desc * ofl, Elf_Scn * scn, Word size)
#else
fill_text(ofl, scn, size)
	Ofl_desc *	ofl;
	Elf_Scn *	scn;
	Word		size;
#endif
{
	static Word	nops[] = {
			NOP, NOP, NOP, NOP, NOP, NOP, NOP, NOP,
			NOP, NOP, NOP, NOP, NOP, NOP, NOP, NOP
			};
	Elf_Data *	data;
	Word *		nbuf = nops;
	Word		nsize = sizeof (nops);

	/*
	 * If the above buffer isn't large enough for the fill buffer
	 * required, allocate a new one and fill it with NOP's.
	 */
	if (size > nsize - 4) {
		nsize = ROUND(size, 4) + 4;
		nbuf = (Word *) malloc(nsize);
		(void) memset((unsigned char *) nbuf, NOP, nsize);
	}

	/*
	 * Attatch the new data buffer to the appropriate section.
	 */
	if ((data = elf_newdata(scn)) == NULL)
		lderror(ERR_ELF, Errmsg_endt, ofl->ofl_name);
	data->d_buf = (char *) nbuf;
	data->d_type = ELF_T_BYTE;
	data->d_size = size;
	data->d_align = 1;
	data->d_version = ofl->ofl_libver;
}

static CONST char
	* Errmsg_invt =	"file %s: invalid type for output file";

/*
 * Open the a.out and create an EHDR and PHDR.
 */
void
#ifdef	__STDC__
open_outfile(Ofl_desc * ofl)
#else
open_outfile(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp1, * lnp2, * lnp3;
	Sg_desc *	sgp;
	Os_desc *	osp;
	Is_desc *	isp;
	Elf_Scn	*	scn;		/* A new section descriptor. */
	Shdr *		shdr;		/* A new section header. */
	char *		str;		/* section header string table */
	unsigned int	nseg = 0;	/* number of segments, */
					/* used to create program header */
	mode_t		mask, mode;	/* output file mode */
	struct stat	status;		/* file status */
	int		exists = 0;

	str = (char *)ofl->ofl_isshstrtab->is_indata->d_buf + 1;

	/*
	 * Determine the required file mode from the type of output file we
	 * are creating.
	 */
	if (ofl->ofl_etype == ET_EXEC || ofl->ofl_etype == ET_DYN)
		mode = 0777;
	else
		mode = 0666;

	/*
	 * Determine if the output file already exists.  If it does and the
	 * file isn't a regular file then the user must mistakenly be
	 * pointing at an aready existing special file (the elf(3e) calls
	 * are going to barf in this case, and then our normal cleanup
	 * will try and unlink this file).
	 */
	if (stat(ofl->ofl_name, &status) == 0) {
		exists++;
		if ((status.st_mode & S_IFMT) != S_IFREG)
			lderror(ERR_FATAL, Errmsg_invt, ofl->ofl_name);
	}

	/*
	 * Open (or create) the output file name (ofl_fd acts as a global
	 * flag to ldexit() signifying whether the output file should be
	 * removed or not).
	 */
	if ((ofl->ofl_fd = open(ofl->ofl_name, O_RDWR | O_CREAT | O_TRUNC,
		mode)) < 0) {
		lderror(ERR_FATAL, Errmsg_file, ofl->ofl_name,
		    (CONST char *)"open", errno);
	}

	/*
	 * If we've just created this file the modes will be fine, however if
	 * the file had already existed make sure the modes are correct.
	 */
	if (exists) {
		mask = umask(0);
		(void) umask(mask);
		(void) chmod(ofl->ofl_name, mode & ~mask);
	}

	/*
	 * Tell the access library about our new temporary file.
	 */
	if ((ofl->ofl_elf = elf_begin(ofl->ofl_fd, ELF_C_WRITE, NULL)) == NULL)
		lderror(ERR_ELF, Errmsg_ebgn, ofl->ofl_name);

	/*
	 * Build the EHDR and fill the fields for which we have information.
	 */
	if ((ofl->ofl_ehdr = elf_newehdr(ofl->ofl_elf)) == NULL) {
		lderror(ERR_ELF, Errmsg_eneh, ofl->ofl_name);
	}
	ofl->ofl_ehdr->e_ident[EI_DATA] = BYTE_ORDER;
	ofl->ofl_ehdr->e_type = ofl->ofl_etype;
	ofl->ofl_ehdr->e_machine = MACHINE_TYPE;
	ofl->ofl_ehdr->e_version = ofl->ofl_libver;
	ofl->ofl_ehdr->e_flags = ehdr_flags;

	DBG_CALL((DBG_ELF_3, ofl->ofl_ehdr));

	for (LIST_TRAVERSE(&seg_list, lnp1, sgp)) {
		/*
		 * Count the number of segments that will go in the program
		 * header. If a segment is empty, ignore it.
		 */
		Phdr *	phdr = &(sgp->sg_phdr);
		if ((dmode && ((phdr->p_type == PT_DYNAMIC) ||
		    (phdr->p_type == PT_PHDR && !Gflag) ||
		    (phdr->p_type == PT_INTERP && !Gflag))) ||
		    (phdr->p_type != PT_NULL && sgp->sg_osdescs.head))
			nseg++;
		if (((!dmode && !rflag) || (dmode && !Gflag)) &&
		    (phdr->p_type == PT_SHLIB) && sgp->sg_osdescs.head) {
			nseg++;
			firstseg_origin = LIBFIRSTSEG_ORIGIN;
		}

		for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp2, osp)) {
			off_t	old_offset = 0;
			Boolean	fill_required = FALSE;

			/*
			 * Get a section descriptor for the section.
			 */
			if ((scn = elf_newscn(ofl->ofl_elf)) == NULL)
				lderror(ERR_ELF, Errmsg_ensc, ofl->ofl_name);
			osp->os_scn = scn;

			/*
			 * Get a new section header table entry and copy the
			 * pertinent information from the in-core descriptor.
			 */
			if ((shdr = elf_getshdr(scn)) == NULL)
				lderror(ERR_ELF, Errmsg_egsh, ofl->ofl_name);
			*shdr = *(osp->os_shdr);
			free(osp->os_shdr);
			osp->os_shdr = shdr;

			/*
			 * Create an SHSTRTAB entry for this output section.
			 */
			shdr->sh_name = str -
				(char *)ofl->ofl_isshstrtab->is_indata->d_buf;
			(void) strcpy(str, osp->os_name);
			str += strlen(osp->os_name) + 1;

			/*
			 * Traverse the list of input sections that will be
			 * merged to form this output section.  Loadable
			 * program sections are filled with NOP's.
			 */
			if (phdr->p_type == PT_LOAD) {
				Shdr *	shdr = osp->os_shdr;
				if ((shdr->sh_type == SHT_PROGBITS) &&
				    (shdr->sh_flags & SHF_EXECINSTR))
					fill_required = TRUE;
			}

			for (LIST_TRAVERSE(&(osp->os_isdescs), lnp3, isp)) {
				Elf_Data *	ndata, *odata;

				if (fill_required) {
					off_t fill_bytes = ROUND(old_offset,
					    isp->is_shdr->sh_addralign) -
					    old_offset;
					if (fill_bytes)
						fill_text(ofl, scn,
							(Word)fill_bytes);
					old_offset += fill_bytes +
						isp->is_shdr->sh_size;
				}
				/*
				 * Create new output data buffers for each
				 * of the input data buffers, thus linking
				 * the new buffers to the new elf output
				 * structures.  Simply make the new data
				 * buffers point to the old data.
				 */
				if ((ndata = elf_newdata(scn)) == NULL) {
					lderror(ERR_ELF, Errmsg_endt,
						ofl->ofl_name);
				}
				odata = isp->is_indata;
				ndata->d_buf = odata->d_buf;
				ndata->d_type = odata->d_type;
				ndata->d_size = odata->d_size;
				ndata->d_align = odata->d_align;
				ndata->d_version = odata->d_version;
				isp->is_indata = ndata;
			}
			DBG_CALL((DBG_ELF_1, osp));
		}
	}

	/*
	 * Process any stab sections
	 */
	if (!sflag) {
		rebuild_stab_table(ofl);
		handle_browser_section(ofl);
		update_index_section();
	}

	/*
	 * Build an empty PHDR. We just traversed the seg_list data
	 * structure and counted the entries, to get the size.
	 */
	if (!rflag) {
		if ((ofl->ofl_phdr = elf_newphdr(ofl->ofl_elf, nseg)) == NULL)
			lderror(ERR_ELF, Errmsg_enph, ofl->ofl_name);
		sizePHDR = elf_fsize(ELF_T_PHDR, nseg, ofl->ofl_libver);
	} else
		sizePHDR = 0;

	if (elf_update(ofl->ofl_elf, ELF_C_NULL) == -1)
		lderror(ERR_ELF, Errmsg_eupd, ofl->ofl_name);
}
