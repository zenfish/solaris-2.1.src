/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)syms.c	1.15	92/08/26 SMI"   /* SVR4 6.2/18.2 */

/*
 * Symbol table management routines
 */

#include	<stdio.h>
#include	<string.h>
#include	"globals.h"
#include	"debug.h"


static CONST char
	* Errmsg_lsbv = "local symbol `%s' has bogus value:"
			"\n\t(file %s value=%s);",
	* Errmsg_gsib = "global symbol `%s' has non-global binding:"
			"\n\t(file %s value=%s);",
	* Errmsg_nsfs = "No %s segments found.  Setting `%s' to 0",
	* Errmsg_sbto = "Setting `%s' and `%s' to 0",
	* Errmsg_sren = "Symbol referencing errors. No output written to %s",
	* Errmsg_srec = "Symbol referencing errors",
	* Errmsg_usnv = "undefined symbol `%s' with non-zero value encountered";


/*
 * If, during symbol processing, it is necessary to update a symbols value,
 * create a new symbol structure and copy the original symbol contents.
 * The original symbol is part of the input files mapped image and is
 * therefore read only.
 */
static Sym *
#ifdef	__STDC__
sym_copy(Sym * osym)
#else
sym_copy(osym)
	Sym *	osym;
#endif
{
	Sym *	nsym = NEWZERO(Sym);

	nsym->st_name =	osym->st_name;
	nsym->st_value = osym->st_value;
	nsym->st_size =	osym->st_size;
	nsym->st_info =	osym->st_info;
	nsym->st_other = osym->st_other;
	nsym->st_shndx = osym->st_shndx;

	return (nsym);
}

/*
 * Finds a given name in the link editors internal symbol table.  If no
 * hash value is specified it is calculated.  A pointer to the located
 * Ldsym entry is returned, or NULL if the symbol is not found.
 */
Ldsym *
#ifdef	__STDC__
sym_find(CONST char *name, unsigned long hash)
#else
sym_find(name, hash)
	CONST char *	name;
	Word		hash;
#endif
{
	Word		bkt;
	Listnode *	lnp;
	Ldsym *		lsp;

	if (hash == SYM_NOHASH)
		hash = elf_hash((CONST char *)name);
	bkt = hash % SYM_NBKTS;

	for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp, lsp)) {
		if ((hash == lsp->ls_hash) &&
			(strcmp(name, lsp->ls_name) == SAME))
				return (lsp);
	}
	return (NULL);
}

/*
 * Enter a new symbol into the link editors internal symbol table.
 * If the symbol is from an input file, information regarding the input file
 * and input section is also recorded.  Otherwise (file == NULL) the symbol
 * has been internally generated (ie. _etext, _edata, etc.).
 */
Ldsym *
#ifdef	__STDC__
sym_enter(CONST char * name, Sym * sym, Ifl_desc * file)
#else
sym_enter(name, sym, file)
	CONST char *	name;
	Sym *		sym;
	Ifl_desc *	file;
#endif
{
	Word		bkt;
	Ldsym *		lsp;
	Half		shndx = sym->st_shndx;

	lsp = NEWZERO(Ldsym);
	lsp->ls_name = name;
	lsp->ls_sym = sym_copy(sym);
	lsp->ls_file = file;
	lsp->ls_hash = elf_hash((CONST char *)name);
	bkt = lsp->ls_hash % SYM_NBKTS;
	list_append(&Ldsym_bkt[bkt], lsp);

	/*
	 * Record the input filename on the referenced or defined files list
	 * for possible later diagnostics (refer to sym_undef_entry() and
	 * ldmap_out() for these lists usage).
	 */
	if (shndx == SHN_UNDEF)
		list_append(&lsp->ls_rfiles, file->ifl_name);
	else if ((shndx != SHN_COMMON) && (shndx != SHN_ABS) && file &&
		(file->ifl_ehdr->e_type == ET_DYN))
		list_append(&lsp->ls_dfiles, file->ifl_name);

	/*
	 * Record the section index.  This is possible because the
	 * `ifl_isdesc' table is filled before we start symbol processing.
	 */
	if ((shndx == SHN_ABS) || (shndx == SHN_COMMON) || (shndx == SHN_UNDEF))
		lsp->ls_scn = NULL;
	else
		lsp->ls_scn = file->ifl_isdesc[shndx];

	/*
	 * Establish the symbols reference.
	 */
	if ((file == NULL) || (file->ifl_ehdr->e_type == ET_REL))
		lsp->ls_ref = REF_REL_NEED;
	else
		lsp->ls_ref = REF_DYN_SEEN;

	DBG_CALL((DBG_SYMS_5, sym, lsp));
	return (lsp);
}

/*
 * Print undefined symbols.
 */
static Boolean	undef_title = TRUE;

static void
sym_undef_title()
{
	(void) fprintf(stderr, "Undefined\t\t\tfirst referenced\n");
	(void) fprintf(stderr, " symbol  \t\t\t    in file\n");

	undef_title = FALSE;
}

/*
 * Undefined symbols can fall into one of two types:
 *
 *  o	the symbol is really undefined (SHN_UNDEF).  In this case it's first
 *	occurance would have been recorded in the `ls_rfiles' list.
 *
 *  o	the symbol has been defined by an implicitly supplied library, ie. one
 *	which was encounted because it was NEEDED by another library, rather
 * 	than from a command line supplied library which would become the only
 *	dependency of the output file being produced.  In this case the shared
 *	object supplying the reference has been recorded on the	`ls_dfiles'
 *	list.
 */
static void
#ifdef	__STDC__
sym_undef_entry(Ldsym * lsp)
#else
sym_undef_entry(lsp)
	Ldsym *		lsp;
#endif
{
	CONST char *	format;

	if (undef_title)
		sym_undef_title();

	/*
	 * Choose the output display format depending on the symbol reference.
	 * If an implicity supplied library is responsible for the undefined
	 * symbol reference, print its name as a clue for the user (the user
	 * needs to make this library an explicit command line reference).
	 */
	if (lsp->ls_sym->st_shndx == SHN_UNDEF)
		format = (CONST char *)"%-35.35s %s\n";
	else
		format = (CONST char *)"%-35.35s %s  (%s?)\n";

	(void) fprintf(stderr, format, lsp->ls_name, lsp->ls_rfiles.head->data,
		lsp->ls_file->ifl_name);
}


/*
 * After all symbol table input processing has been finished (ie. no more
 * symbols will be read or generated), validate and count the relevent entries:
 *
 *	o	check and print any undefined symbols remaining.  Note that
 *		if a symbol has been defined by virtue of the inclusion of
 *		an implicit shared library, it is still classed as undefined.
 * 	o	count the number of needed symbols (local and global) present
 *		together with the size of their associated name strings.
 */
void
#ifdef	__STDC__
sym_validate(Ofl_desc * ofl)
#else
sym_validate(ofl)
	Ofl_desc *	ofl;
#endif
{
	Word		bkt;
	Listnode *	lnp;
	Ldsym *		lsp;
	Sym *		sym;
	Ifl_desc *	ifl;

	int		local, ndx;
	int		flag_undef = FALSE;

	/*
	 * Determine from the input file list if there are any locals to
	 * process.  Skip any section symbols.
	 */
	for (LIST_TRAVERSE(&Ifl_list, lnp, ifl)) {
		if ((local = ifl->ifl_locscnt) == 0)
			continue;
		for (ndx = 1; ndx < local; ndx++) {
			lsp = &(ifl->ifl_locs[ndx]);
			if (lsp->ls_sym->st_info == STT_SECTION)
				continue;
			ofl->ofl_locscnt++;
			if (lsp->ls_name) {
				ofl->ofl_locsstrsz += strlen(lsp->ls_name) + 1;
			}
		}
	}

	/*
	 * If we're generating a dynamic executable make sure any aliased
	 * symbols are promoted to the strongest reference of the two
	 * symbols.  This insures that both weak symbols and their alias
	 * are carried over to the executable.
	 */
	if (ofl->ofl_etype == ET_EXEC) {
		for (bkt = 0; bkt < SYM_NBKTS; bkt++) {
			for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp, lsp)) {
				if (lsp->ls_GLOBndx) {
					Ldsym *	_lsp;

					_lsp = lsp->ls_file->
						ifl_oldndx[lsp->ls_GLOBndx];
					if (lsp->ls_ref < _lsp->ls_ref)
						lsp->ls_ref = _lsp->ls_ref;
					else
						_lsp->ls_ref = lsp->ls_ref;
				}
			}
		}
	}

	/*
	 * Collect the globals from the internal symbol table.
	 */
	for (bkt = 0; bkt < SYM_NBKTS; bkt++) {
		for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp, lsp)) {
			/*
			 * If undefined symbols are allowed we can ignore
			 * any symbols that are not needed.
			 */
			if (!zdflag && (lsp->ls_ref == REF_DYN_SEEN))
				continue;

			/*
			 * Is the symbol undefined and not weak.
			 */
			sym = lsp->ls_sym;
			if ((sym->st_shndx == SHN_UNDEF) &&
			    (ELF_ST_BIND(sym->st_info) != STB_WEAK)) {
				/*
				 * If creating a static executable, or a
				 * dynamic executable with the -zdefs flag
				 * set, or a shared object with the
				 * -Bsymbolic flag is set, print the symbol
				 * in preparation for a final message.
				 */
				if (((!dmode && !rflag) || zdflag) ||
				    (dmode && Gflag && Bflag_symbolic)) {
					sym_undef_entry(lsp);
					flag_undef = TRUE;
				}
			}

			/*
			 * If the symbol is referenced from an implicitly
			 * included shared library (ie. it's not on the
			 * NEEDED list) then the symbol is also undefined.
			 */
			if ((lsp->ls_ref == REF_DYN_NEED) &&
			    (lsp->ls_file->ifl_type & IFL_IMPLICIT) &&
			    (zdflag || !Gflag)) {
				sym_undef_entry(lsp);
				flag_undef = TRUE;
			}

			/*
			 * Count the number of symbols and their
			 * associated name string sizes.
			 */
			if (lsp->ls_ref != REF_DYN_SEEN) {
				ofl->ofl_globcnt++;
				ofl->ofl_globstrsz += strlen(lsp->ls_name) + 1;
			}
		}
	}

	/*
	 * If we observed undefined symbols:  If creating a static executable,
	 * or a dynamic executable with the -zdefs flag set, this condition is
	 * fatal.  If creating a dynamic shared object and the -Bsymbolic flag
	 * is set then this condition is simply a warning.
	 */
	if (flag_undef == TRUE) {
		if ((!dmode && !rflag) || zdflag)
			lderror(ERR_FATAL, Errmsg_sren, ofl->ofl_name);
		else if (dmode && Gflag && Bflag_symbolic)
			lderror(ERR_WARNING, Errmsg_srec);
	}
}

/*
 * Process the symbol table for the specified input file.  At this point all
 * input sections from this input file have been assigned an input section
 * descriptor which is saved in the `ifl_isdesc' array.
 *
 *	o	local symbols are saved (as is) if the input file is a
 *		relocatable object
 *	o	global symbols are added to the linkers internal symbol
 *		table if they are not already present, otherwise a symbol
 *		resolution function is called upon to resolve the conflict.
 */
Error
#ifdef	__STDC__
sym_process(Is_desc * isc, Ifl_desc * ifl)
#else
sym_process(isc, ifl)
	Is_desc *	isc;
	Ifl_desc *	ifl;
#endif
{
	Sym *		sym = (Sym *)isc->is_indata->d_buf;
	Shdr *		shdr = isc->is_shdr;
	Ldsym *		lsp;
	int		gndx, ndx, shndx, total, local;
	char *		str;
	unsigned char	type, bind;
	Error		_error, error = 0;

	/*
	 * Its possible that a file may contain more that one symbol table,
	 * ie. .dynsym and .symtab in a shared library.  Only process the
	 * first table (here, we assume .dynsym comes before .symtab).
	 */
	if (ifl->ifl_symscnt)
		return (0);

	DBG_CALL((DBG_SYMS_6, ifl));

	/*
	 * From the symbol tables section header information determine which
	 * strtab table is needed to locate the actual symbol names.
	 */
	ndx = shdr->sh_link;
	str = ifl->ifl_isdesc[ndx]->is_indata->d_buf;

	/*
	 * Determine the number of local symbols togther with the total
	 * number we have to process.
	 */
	total = shdr->sh_size / shdr->sh_entsize;
	local = shdr->sh_info;

	/*
	 * Allocate a symbol table index array and a local symbol array
	 * (global symbols are processed and added to the Ldsym_bkt[] array).
	 * If we are not dealing with a relocatable object there is no
	 * need to process any local symbols.
	 */
	ifl->ifl_oldndx = mycalloc(total * sizeof (Ldsym *));
	if ((ifl->ifl_ehdr->e_type == ET_REL) && local) {
		ifl->ifl_locs = mycalloc(local * sizeof (Ldsym));
		ifl->ifl_locscnt = local;
	}
	ifl->ifl_symscnt = total;

	/*
	 * If there are local symbols to save add them to the symbol table
	 * index array.
	 */
	if (ifl->ifl_locscnt) {
		for (sym++, ndx = 1; ndx < local; sym++, ndx++) {
			lsp = &(ifl->ifl_locs[ndx]);
			lsp->ls_sym = sym_copy(sym);
			lsp->ls_name = str + sym->st_name;

			/*
			 * Determine the symbols section index.
			 */
			type = ELF_ST_TYPE(sym->st_info);
			shndx = sym->st_shndx;
			if (type == STT_SECTION) {
				if ((shndx == SHN_COMMON) ||
				    (shndx == SHN_UNDEF)) {
					lderror(ERR_WARNING, Errmsg_lsbv,
						ifl->ifl_name, lsp->ls_name,
						conv_shndx_str(shndx));
					lsp->ls_scn = NULL;
				} else if (shndx == SHN_ABS) {
					lsp->ls_scn = NULL;
				} else {
					lsp->ls_scn = ifl->ifl_isdesc[shndx];
				}
			} else if (type != STT_FILE) {
				if ((shndx != SHN_ABS) &&
				    (shndx != SHN_COMMON) &&
				    (shndx != SHN_UNDEF)) {
					lsp->ls_scn = ifl->ifl_isdesc[shndx];
				}
			}
			lsp->ls_ref = REF_REL_NEED;
			ifl->ifl_oldndx[ndx] = lsp;
			DBG_CALL((DBG_SYMS_7, ndx, lsp));
		}
	}

	/*
	 * Now scan the global symbols entering them in the internal symbol
	 * table or resolving them as necessary.
	 */
	sym = (Sym *)isc->is_indata->d_buf;
	sym += local;
	for (ndx = local; ndx < total; sym++, ndx++) {
		char *	name = (char *)str + sym->st_name;

		bind = ELF_ST_BIND(sym->st_info);
		if ((bind != STB_GLOBAL) && (bind != STB_WEAK)) {
			lderror(ERR_WARNING, Errmsg_gsib, name,
				ifl->ifl_name, conv_info_bind_str(bind));
			continue;
		}

		type = ELF_ST_TYPE(sym->st_info);
		shndx = sym->st_shndx;
		/*
		 * If this a weak object symbol in a shared object locate
		 * the associated global alias.  If the weak definition
		 * should migrate to a dynamic executable it will be copied
		 * to the executables address space, thus we must also copy
		 * its global alias.
		 */
		gndx = 0;
		if ((ifl->ifl_ehdr->e_type == ET_DYN) && (bind == STB_WEAK) &&
		    (type == STT_OBJECT) && (shndx != SHN_UNDEF) &&
		    (shndx < SHN_LORESERVE)) {
			int	ndx;
			Sym *	gsym = (Sym *)isc->is_indata->d_buf;
			gsym += local;
			for (ndx = local; ndx < total; gsym++, ndx++) {
				if ((gsym->st_value == sym->st_value) &&
				    (ELF_ST_BIND(gsym->st_info) ==
				    STB_GLOBAL) &&
				    (ELF_ST_TYPE(gsym->st_info) ==
				    STT_OBJECT) &&
				    (gsym->st_shndx != SHN_UNDEF) &&
				    (gsym->st_shndx < SHN_LORESERVE)) {
					gndx = ndx;
					break;
				}
			}
		}

		/*
		 * If the symbol does not already exist in the internal
		 * symbol table add it, otherwise resolve the conflict.
		 */
		if ((lsp = sym_find(name, SYM_NOHASH)) == NULL) {
			DBG_CALL((DBG_SYMS_8, ndx, name));
			lsp = sym_enter(name, sym, ifl);
			lsp->ls_GLOBndx = gndx;
		} else {
			if (_error = sym_resolve(lsp, sym, ifl, name, ndx))
				error = _error;

			/*
			 * Retain the global alias only if we have resolved
			 * in favor of the present files symbol.
			 */
			if (gndx && (lsp->ls_GLOBndx == 0) &&
			    (lsp->ls_file == ifl))
				lsp->ls_GLOBndx = gndx;
		}
		ifl->ifl_oldndx[ndx] = lsp;

		/*
		 * Make sure the .bss alignment is acturate.
		 */
		if (!rflag && (shndx == SHN_COMMON) &&
			(sym->st_value > bss_align)) {
			bss_align = sym->st_value;
		}
	}
	return (error);
}


void
#ifdef	__STDC__
sym_update(Ofl_desc * ofl)
#else
sym_update(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp1, * lnp2;
	Ldsym *		lsp, * elsp = NULL, * eulsp = NULL;
	Sg_desc *	sgp, * tlast = NULL, * dlast = NULL;
	Os_desc *	osp;
	long		bkt;
	Ifl_desc *	ifl;
	Word		ndx;
	Addr		bss_addr;	/* Vaddr of pseudo bss isdesc */
	Half		bss_ndx = 0;
#ifdef	__STDC__
	List		weak = {NULL, NULL};
#else
	List		weak;

	weak.head = NULL;
	weak.tail = NULL;
#endif

	/*
	 * Provide each symbol an index for use by those that must reference
	 * the symbol.  If we are building a dynamic executable or shared
	 * library, all references will be to the .dynsym table, otherwise
	 * references will be to the standard .symtab table.  The first
	 * symbol table entry is null, and for the .symtab the second entry
	 * will hold the file symbol.
	 */
	ndx = dmode ? 1 : 2;

	/*
	 * Traverse symbol table, update information, allocate common.
	 */
	DBG_CALL((DBG_SYMS_9));

	/*
	 * Update the index section symbol for each section to be the index
	 * into the output symbol table  (used in build_reloc()).
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp)) {
		Phdr *	phd = &(sgp->sg_phdr);
		if (phd->p_type == PT_LOAD) {
			if (sgp->sg_osdescs.head != NULL) {
				Word	flags = phd->p_flags & (PF_W | PF_R);
				if (flags == PF_R)
					tlast = sgp;
				else if (flags == (PF_W | PF_R))
					dlast = sgp;
			}
		}

		for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp2, osp)) {
			DBG_CALL((DBG_SYMS_10, ndx, sgp, osp));
			osp->os_ndxscnsym = ndx;
			ndx++;
		}
	}

	/*
	 * For each local symbol assign a new virtual address or displacment
	 * (value).
	 */
	for (LIST_TRAVERSE(&Ifl_list, lnp1, ifl)) {
		Word		lndx;
		Is_desc *	isc;
		Sym *		sym;
		int		local;
		if ((local = ifl->ifl_locscnt) == 0)
			continue;
		for (lndx = 1; lndx < local; lndx++) {
			lsp = &(ifl->ifl_locs[lndx]);
			sym = lsp->ls_sym;
			if (sym->st_shndx == SHN_ABS) {
				if (!dmode)
					lsp->ls_outndx = ndx++;
				continue;
			}
			isc = lsp->ls_scn;
			if (ELF_ST_TYPE(sym->st_info) == STT_SECTION) {
				if ((isc != NULL) && (isc != (Is_desc *)(-1))) {
					if (isc->is_shdr->sh_flags & SHF_ALLOC)
					    sym->st_value = isc->is_vaddr;
					else
					    sym->st_value = isc->is_displ;
				}
			} else {
				if (!dmode)
					lsp->ls_outndx = ndx++;
				if (isc) {
					if (!rflag)
					    sym->st_value += isc->is_vaddr;
					else
					    sym->st_value += isc->is_displ;
					if ((sym->st_shndx =
					    elf_ndxscn(isc->
					    is_osdesc->os_scn)) == SHN_UNDEF)
						lderror(ERR_ELF, Errmsg_exsc,
							ofl->ofl_name);
				}
			}
		}
	}

	/*
	 * Any warnings.
	 */
	if (!rflag) {
		if (tlast == NULL)
			lderror(ERR_WARNING, Errmsg_nsfs, "read-only",
				Etext_usym);
		if (dlast == NULL)
			lderror(ERR_WARNING, Errmsg_nsfs, "read-write",
				Edata_usym);
		if (ofl->ofl_isbss) {
			bss_addr = ofl->ofl_isbss->is_vaddr;
			bss_ndx = elf_ndxscn(ofl->ofl_isbss->is_osdesc->os_scn);
			if (bss_ndx == SHN_UNDEF)
				lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);
		}
	}

	/*
	 * Traverse the internal symbol table updating information and
	 * allocating common.
	 */
	DBG_CALL((DBG_SYMS_11));
	for (bkt = 0; bkt < SYM_NBKTS; bkt++) {
		for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp1, lsp)) {
			CONST char *	name;
			Sym *		sym;

			/*
			 * Only needed symbols will be copied to the output
			 * symbol table.
			 */
			if (lsp->ls_ref == REF_DYN_SEEN)
				continue;

			/*
			 * Assign index in output [dynamic] symbol table
			 */
			lsp->ls_outndx = ndx++;

			/*
			 * If we have a weak symbol for which we need the
			 * real symbol also, save this processing until later.
			 */
			if (lsp->ls_GLOBndx) {
				if ((lsp->ls_file->ifl_oldndx[
				    lsp->ls_GLOBndx])->ls_ref != REF_DYN_SEEN) {
					list_append(&weak, lsp);
					continue;
				}
			}

			DBG_CALL((DBG_SYMS_12, lsp));

			/*
			 * assign new symbol value.
			 */
			name = lsp->ls_name;
			sym = lsp->ls_sym;
			switch (sym->st_shndx) {
			case SHN_ABS:
				if ((strcmp(name, Etext_sym) == SAME) ||
				    (strcmp(name, Etext_usym) == SAME)) {
					if (tlast != NULL)
						sym->st_value =
						    tlast->sg_phdr.p_vaddr +
						    tlast->sg_phdr.p_filesz;
					else
						sym->st_value = (Addr)0;
				} else if ((strcmp(name, Edata_sym) == SAME) ||
				    (strcmp(name, Edata_usym) == SAME)) {
					if (dlast != NULL)
						sym->st_value =
						    dlast->sg_phdr.p_vaddr +
						    dlast->sg_phdr.p_filesz;
					else
						sym->st_value = (Addr)0;
				} else if ((strcmp(name, Dyn_sym) == SAME) ||
				    (strcmp(name, Dyn_usym) == SAME)) {
					if (dmode) {
						sym->st_value =
						    ofl->ofl_isdynamic->
							is_vaddr;
						lsp->ls_GOTndx = GOT_XDYNAMIC;
					} else
						sym->st_value = (Addr)0;
				} else if ((strcmp(name, Got_sym) == SAME) ||
				    (strcmp(name, Got_usym) == SAME)) {
					/*
					 * Symbol bias for negative growing
					 * tables is stored in symbol's value
					 * during allocate_got().
					 */
					sym->st_value +=
						ofl->ofl_isgot->is_vaddr;
					lsp->ls_GOTndx = 0;
				} else if ((strcmp(name, End_sym) == SAME) ||
				    (strcmp(name, End_usym) == SAME)) {
					if (dlast != NULL)
						sym->st_value =
						    dlast->sg_phdr.p_vaddr +
						    dlast->sg_phdr.p_filesz;
					else
						sym->st_value = (Addr)0;
					if (strcmp(name, End_sym) == SAME)
						elsp = lsp;
					else
						eulsp = lsp;
				}
				break;

			case SHN_UNDEF:
				if (sym->st_value != 0) {
					lderror(ERR_WARNING, Errmsg_usnv, name);
					break;
				}
				if (!rflag) {
					/*
					 * Undefined weak global, output as an
					 * absolute zero.
					 */
					if (ELF_ST_BIND(sym->st_info) ==
					    STB_WEAK)
						sym->st_shndx = SHN_ABS;
				}
				break;

			case SHN_COMMON:
				/*
				 * If allocating common assign it an address
				 * in the .bss section, otherwise leave it as
				 * is.
				 */
				if (!rflag) {
					sym->st_shndx = bss_ndx;
					sym->st_value = ROUND(bss_addr,
					    sym->st_value);
					bss_addr = sym->st_value +
					    sym->st_size;
				}
				break;

			default:
				if (lsp->ls_ref == REF_DYN_NEED) {
					sym->st_shndx = SHN_UNDEF;
					sym->st_value = 0;
				} else if (lsp->ls_ref == REF_REL_NEED) {
					if ((sym->st_shndx = elf_ndxscn(
					    lsp->ls_scn->is_osdesc->
					    os_scn)) == SHN_UNDEF)
						lderror(ERR_ELF, Errmsg_exsc,
							ofl->ofl_name);
				}
				/*
				 * In an executable, the new symbol value is
				 * the old value (offset into defining section)
				 * plus virtual address of defining section.
				 * In a relocatable, the new value is the old
				 * value plus the displacement of the section
				 * within the file.
				 */
				if (!rflag)
					sym->st_value +=
					    lsp->ls_scn->is_vaddr;
				else
					sym->st_value +=
					    lsp->ls_scn->is_displ;
				break;
			}
			DBG_CALL((DBG_SYMS_13, sym, lsp));
		}

	}

	/*
	 * Now that all the symbols have been processed update any weak
	 * symbols information.  As both symbols will be represented in the
	 * output, return the symbol to its correct type.
	 */
	for (LIST_TRAVERSE(&weak, lnp1, lsp)) {
		Ldsym *	_lsp;
		Sym *	_sym, * sym = lsp->ls_sym;

		_lsp = lsp->ls_file->ifl_oldndx[lsp->ls_GLOBndx];
		_sym = _lsp->ls_sym;

		DBG_CALL((DBG_SYMS_12, lsp));
		sym->st_value = _sym->st_value;
		sym->st_size = _sym->st_size;
		sym->st_other = _sym->st_other;
		sym->st_shndx = _sym->st_shndx;
		sym->st_info = ELF_ST_INFO(STB_WEAK,
			ELF_ST_TYPE(_sym->st_info));
		DBG_CALL((DBG_SYMS_13, sym, lsp));
	}

	/*
	 * Update memory size of last readable/writable loadable segment
	 * to reflect BSS.  Also update value of END_USYM and END_SYM.
	 */
	if (!rflag) {
		Sg_desc *	esgp;

		if (dlast == NULL) {
			if (tlast == NULL)
				goto warn;
			else
				esgp = tlast;
		} else if (tlast == NULL)
			esgp = dlast;
		else if (dlast->sg_phdr.p_vaddr > tlast->sg_phdr.p_vaddr)
			esgp = dlast;
		else if (dlast->sg_phdr.p_vaddr < tlast->sg_phdr.p_vaddr)
			esgp = tlast;
		else {
warn:
			lderror(ERR_WARNING,  Errmsg_sbto, End_sym, End_usym);
			esgp = NULL;
		}
		if (elsp) {
			if (esgp != NULL)
				elsp->ls_sym->st_value =
				    ROUND(esgp->sg_phdr.p_vaddr +
				    esgp->sg_phdr.p_memsz, WORD_ALIGN);
			else
				elsp->ls_sym->st_value = (Addr) 0;
			DBG_CALL((DBG_SYMS_14, elsp));
		}
		if (eulsp) {
			if (esgp != NULL)
				eulsp->ls_sym->st_value  =
				    ROUND(esgp->sg_phdr.p_vaddr +
				    esgp->sg_phdr.p_memsz, WORD_ALIGN);
			else
				eulsp->ls_sym->st_value = (Addr) 0;
			DBG_CALL((DBG_SYMS_14, eulsp));
		}
	}
}

/*
 * Add an undefined symbol to the symbol table (ie. from -u name option)
 */
void
#ifdef	__STDC__
sym_add_usym(CONST char * name)
#else
sym_add_usym(name)
	CONST char *	name;
#endif
{
	Sym *		sym;
	Ifl_desc *	ifl;

	/*
	 * The only symbols that could exist in the symbol table
	 * are those seen via -u option.
	 */
	if (!(sym_find(name, SYM_NOHASH))) {
		sym = NEWZERO(Sym);
		sym->st_info = ELF_ST_INFO(STB_GLOBAL, STT_NOTYPE);
		sym->st_shndx = SHN_UNDEF;

		ifl = NEWZERO(Ifl_desc);
		ifl->ifl_name = "(command line)";
		ifl->ifl_ehdr = NEWZERO(Ehdr);
		ifl->ifl_ehdr->e_type = ET_REL;

		DBG_CALL((DBG_SYMS_6, ifl));
		DBG_CALL((DBG_SYMS_8, 0, name));
		(void) sym_enter(name, sym, ifl);
	}

}

/*
 * Add a special symbol to the symbol table.  Takes special symbol name with
 * and without underscores:
 *
 *	o	If definitions for either name exists, the symbol is left alone.
 *	o	If a reference for either name exists, the reference becomes an
 *		absolute symbol with value == value.
 *	o	If symbol name with an underscore does not exist, create an
 *		absolute symbol.
 *	o	return pointer to underscore symbol.
 */
Ldsym *
#ifdef	__STDC__
sym_add_specsym(CONST char *name, CONST char *uname)
#else
sym_add_specsym(name, uname)
	CONST char *	name;
	CONST char *	uname;
#endif
{
	Ldsym *		lsp;
	Ldsym *		ulsp;
	Sym *		sym;

	lsp  = sym_find(name, SYM_NOHASH);
	ulsp = sym_find(uname, SYM_NOHASH);

	if (ulsp) {
		/* Symbol already exists. */
		if (ulsp->ls_sym->st_shndx == SHN_UNDEF) {
			/* Undefined reference, update values. */
			ulsp->ls_sym->st_shndx = SHN_ABS;
			ulsp->ls_sym->st_info =
				ELF_ST_INFO(STB_GLOBAL, STT_OBJECT);
		}
		if (ulsp->ls_ref == REF_DYN_SEEN) {
			ulsp->ls_ref = REF_DYN_NEED;
		}
		DBG_CALL((DBG_SYMS_15, ulsp, uname));
	} else {
		/* Symbol does not exist - create it. */
		sym = NEWZERO(Sym);
		sym->st_shndx = SHN_ABS;
		sym->st_info = ELF_ST_INFO(STB_GLOBAL, STT_OBJECT);
		DBG_CALL((DBG_SYMS_16, uname));
		ulsp = sym_enter(uname, sym, (Ifl_desc *)NULL);
	}

	if (lsp) {
		/* Symbol already exists. */
		if (lsp->ls_sym->st_shndx == SHN_UNDEF) {
			lsp->ls_sym->st_shndx = SHN_ABS;
			lsp->ls_sym->st_info = ELF_ST_INFO(STB_WEAK,
				ELF_ST_TYPE(lsp->ls_sym->st_info));
			ulsp->ls_sym->st_info = ELF_ST_INFO(
				ELF_ST_BIND(lsp->ls_sym->st_info), STT_OBJECT);
		}
		if (lsp->ls_ref == REF_DYN_SEEN) {
			lsp->ls_ref = REF_DYN_NEED;
		}

		DBG_CALL((DBG_SYMS_15, lsp, uname));
	}
	return (ulsp);
}
