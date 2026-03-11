/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)resolve.c	1.8	92/08/20 SMI"   /* SVR4 6.2/18.2 */

/*
 * Symbol table resolution
 */

#include	<stdio.h>
#include	<string.h>
#include	"globals.h"
#include	"debug.h"


static CONST char
	* Errmsg_shdt = "symbol `%s' has differing types:"
			"\n\t(file %s type=%s; file %s type=%s);",
	* Errmsg_shdv = "symbol `%s' has differing %s:"
			"\n\t(file %s value=0x%x; file %s value=0x%x);",
	* Errmsg_simd = "symbol `%s' is multiply defined:"
			"\n\t(file %s and file %s);",
	* Errmsg_snsd = "symbol `%s' in file %s has no section definition",
	* Errmsg_fsdt = "\t%s definition taken",
	* Errmsg_fudt = "\t%s definition taken and updated with larger size",
	* Errmsg_lvap = "\tlargest value applied",
	* Errmsg_tdco = "\ttentative symbol cannot override defined symbol "
			"of smaller size";

/*
 * Override a symbol.
 */
static Error
#ifdef	__STDC__
sym_override(Ldsym * lsp, Sym * nsym, Ifl_desc * ifl, CONST char * name)
#else
sym_override(lsp, nsym, ifl, name)
	Ldsym *		lsp;
	Sym *		nsym;
	Ifl_desc *	ifl;
	CONST char *	name;
#endif
{
	Half		shndx = nsym->st_shndx;
	unsigned char	obind = ELF_ST_BIND(lsp->ls_sym->st_info);
	Sym *		osym = lsp->ls_sym;

	/*
	 * Copy the new symbol contents.
	 */
	osym->st_name = nsym->st_name;
	osym->st_value = nsym->st_value;
	osym->st_size = nsym->st_size;
	osym->st_info = nsym->st_info;
	osym->st_other = nsym->st_other;
	osym->st_shndx = nsym->st_shndx;

	/*
	 * If a symbol being overridden has a storage class of global, insure
	 * that the new symbol is promoted to this class.
	 */
	if ((obind == STB_GLOBAL) &&
	    (ELF_ST_BIND(nsym->st_info) != STB_GLOBAL)) {
		osym->st_info = ELF_ST_INFO(STB_GLOBAL,
					ELF_ST_TYPE(nsym->st_info));
	}

	lsp->ls_file = ifl;
	lsp->ls_GLOBndx = 0;

	/*
	 * Update the input section descriptor to that of the new input file
	 */
	if ((shndx != SHN_ABS) && (shndx != SHN_COMMON) && (shndx != SHN_UNDEF))
		if ((lsp->ls_scn = ifl->ifl_isdesc[shndx]) == 0) {
			lderror(ERR_DEADLY, Errmsg_snsd, name, ifl->ifl_name);
			return (ERR_DEADLY);
		}

	return (0);
}

/*
 * Resolve two real definitions.
 */
static Error
#ifdef	__STDC__
sym_tworeals(Ldsym * lsp, Sym * nsym, Ifl_desc * ifl, CONST char * name)
#else
sym_tworeals(lsp, nsym, ifl, name)
	Ldsym * 	lsp;
	Sym *		nsym;
	Ifl_desc *	ifl;
	CONST char *	name;
#endif
{
	Sym *		osym = lsp->ls_sym;
	unsigned char   otype = ELF_ST_TYPE(osym->st_info);
	unsigned char   obind = ELF_ST_BIND(osym->st_info);
	unsigned char   ntype = ELF_ST_TYPE(nsym->st_info);
	unsigned char   nbind = ELF_ST_BIND(nsym->st_info);
	Half		ofile = lsp->ls_file->ifl_ehdr->e_type;
	Half		nfile = ifl->ifl_ehdr->e_type;

	/*
	 * If the new symbol is weak and from the same file type simply
	 * ignore it.
	 */
	if (nbind == STB_WEAK)
		if (ofile == nfile)
			return (0);

	/*
	 * If either the original symbol or the new symbol (or both) are
	 * from a shared object then check the symbols type and size.
	 * Note that this warning is a little inconsistant with the fatal
	 * error given if both symbols had originated from relocatable objects.
	 */
	if ((ofile == ET_DYN) || (nfile == ET_DYN)) {
		if (otype != ntype) {
			lderror(ERR_WARNING, Errmsg_shdt, name,
				lsp->ls_file->ifl_name,
				conv_info_type_str(otype),
				ifl->ifl_name, conv_info_type_str(ntype));
			lderror(ERR_CONTINUE, Errmsg_fsdt,
				(nfile == ET_REL) ? ifl->ifl_name :
				lsp->ls_file->ifl_name);
		} else if ((osym->st_size != nsym->st_size) &&
		    (obind != STB_WEAK) && (nbind != STB_WEAK) &&
		    (otype == STT_OBJECT)) {
			if (!tflag) {
				lderror(ERR_WARNING, Errmsg_shdv, name,
					(CONST char *) "sizes",
					lsp->ls_file->ifl_name, osym->st_size,
					ifl->ifl_name, nsym->st_size);
				lderror(ERR_CONTINUE, Errmsg_fsdt,
					(nfile == ET_REL) ? ifl->ifl_name :
					lsp->ls_file->ifl_name);
			}
		}
		/*
		 * Having warned the user take the relocatable symbol or
		 * the first symbol if both symbols are from a shared library.
		 */
		if (nfile == ET_REL)
			return (sym_override(lsp, nsym, ifl, name));
		else
			return (0);
	} else {
		/*
		 * Two definitions in relocatable objects is definitely
		 * not a good thing.
		 */
		lderror(ERR_DEADLY, Errmsg_simd, name,
			lsp->ls_file->ifl_name, ifl->ifl_name);
		return (ERR_DEADLY);
	}
}

/*
 * Resolve a real and tentative definition.
 */
static Error
#ifdef	__STDC__
sym_realtent(Ldsym * lsp, Sym * nsym, Ifl_desc * ifl, CONST char * name,
	Boolean otent, Boolean ntent)
#else
sym_realtent(lsp, nsym, ifl, name, otent, ntent)
	Ldsym *		lsp;
	Sym *		nsym;
	Ifl_desc *	ifl;
	CONST char *	name;
	Boolean		otent;
	Boolean		ntent;
#endif
{
	Sym *		osym = lsp->ls_sym;
	unsigned char	otype = ELF_ST_TYPE(osym->st_info);
	unsigned char   obind = ELF_ST_BIND(osym->st_info);
	unsigned char	ntype = ELF_ST_TYPE(nsym->st_info);
	unsigned char   nbind = ELF_ST_BIND(nsym->st_info);
	Half		ofile = lsp->ls_file->ifl_ehdr->e_type;
	Half		nfile = ifl->ifl_ehdr->e_type;

	/*
	 * If the new symbol is weak and from the same file type simply
	 * ignore it.
	 */
	if (nbind == STB_WEAK)
		if (ofile == nfile)
			return (0);

	/*
	 * Special rules for functions.  If the real symbol definition is a
	 * function within a shared library then we need to retain the
	 * tentative definition.  Note, in this case we need to override the
	 * default `ls_ref' setting.
	 */
	if (ofile != nfile) {
		if ((ofile == ET_DYN) && (otype == STT_FUNC)) {
			lsp->ls_ref = REF_REL_NEED;
			return (sym_override(lsp, nsym, ifl, name));
		}
		if ((nfile == ET_DYN) && (ntype == STT_FUNC)) {
			lsp->ls_ref = REF_REL_NEED;
			return (0);
		}
	}

	/*
	 * If the objects are of a different type warn the user and take the
	 * defined symbol.
	 */
	if (otype != ntype) {
		lderror(ERR_WARNING, Errmsg_shdt, name, lsp->ls_file->ifl_name,
			conv_info_type_str(otype), ifl->ifl_name,
			conv_info_type_str(ntype));
		lderror(ERR_CONTINUE, Errmsg_fsdt, otent ?
			ifl->ifl_name : lsp->ls_file->ifl_name);
		if (otent)
			return (sym_override(lsp, nsym, ifl, name));
		else
			return (0);
	}

	/*
	 * Check the size and warn the user if the value of each symbol
	 * differs.  If the tentative symbol has a larger size we're in trouble.
	 * (Note, weak symbols presently have a zero size field).
	 */
	if ((osym->st_size != nsym->st_size) &&
	    (obind != STB_WEAK) && (nbind != STB_WEAK)) {
		if ((otent && (osym->st_size > nsym->st_size)) ||
		    (ntent && (osym->st_size < nsym->st_size))) {
			lderror(ERR_DEADLY, Errmsg_shdv, name,
			    (CONST char *) "sizes", lsp->ls_file->ifl_name,
			    osym->st_size, ifl->ifl_name, nsym->st_size);
			lderror(ERR_CONTINUE, Errmsg_tdco);
			return (ERR_DEADLY);
		} else {
			if (!tflag) {
				lderror(ERR_WARNING, Errmsg_shdv, name,
				    (CONST char *) "sizes",
				    lsp->ls_file->ifl_name, osym->st_size,
				    ifl->ifl_name, nsym->st_size);
				lderror(ERR_CONTINUE, Errmsg_fsdt, otent ?
				    ifl->ifl_name : lsp->ls_file->ifl_name);
			}
		}
	}

	/*
	 * If the old symbol is tentative then override it with the new
	 * defined symbol.
	 */
	if (otent) {
		return (sym_override(lsp, nsym, ifl, name));
	}
	return (0);
}

/*
 * Resolve two tentative symbols.
 */
static Error
#ifdef	__STDC__
sym_twotent(Ldsym * lsp, Sym * nsym, Ifl_desc * ifl, CONST char * name)
#else
sym_twotent(lsp, nsym, ifl, name)
	Ldsym *		lsp;
	Sym * 		nsym;
	Ifl_desc * 	ifl;
	CONST char *	name;
#endif
{
	Sym *		osym = lsp->ls_sym;
	unsigned char   obind = ELF_ST_BIND(osym->st_info);
	unsigned char   nbind = ELF_ST_BIND(nsym->st_info);
	Half		ofile = lsp->ls_file->ifl_ehdr->e_type;
	Half		nfile = ifl->ifl_ehdr->e_type;
	unsigned int	size = 0;
	unsigned int	value = 0;
	Error		error = 0;

	/*
	 * (Note, weak symbols presently have a zero size field).
	 */
	if ((obind == STB_WEAK) || (nbind == STB_WEAK))
		return (0);

	/*
	 * If the alignment of the symbols differ take the largest (note that
	 * this can only be tested for if the symbols are not real definitions
	 * to a SHT_NOBITS section (were originally tentative), as in this case
	 * the symbol would have a displacement value rather than an alignment).
	 */
	if ((osym->st_value != nsym->st_value) &&
	    (osym->st_shndx == SHN_COMMON) && (nsym->st_shndx == SHN_COMMON)) {
		if (!tflag) {
			lderror(ERR_WARNING, Errmsg_shdv, name,
				(CONST char *) "alignments",
				lsp->ls_file->ifl_name, osym->st_value,
				ifl->ifl_name, nsym->st_value);
			lderror(ERR_CONTINUE, Errmsg_lvap);
		}
		if (osym->st_value < nsym->st_value)
			value = nsym->st_value;
		else
			value = osym->st_value;
	}

	/*
	 * Check the size of the symbols and take the largest in each case.
	 */
	if (osym->st_size != nsym->st_size) {
		/*
		 * Depending on the input file types the symbol definition may
		 * be overriden.
		 */
		if (!tflag) {
			lderror(ERR_WARNING, Errmsg_shdv, name,
				(CONST char *) "sizes",
				lsp->ls_file->ifl_name, osym->st_size,
				ifl->ifl_name, nsym->st_size);
		}

		/*
		 * If both files are the same type simply take the largest
		 * symbol reference.  Otherwise take the relocatable object
		 * reference and apply the largest symbol size.
		 */
		if (ofile == nfile) {
			if (osym->st_size < nsym->st_size)
				error = sym_override(lsp, nsym, ifl, name);
		} else {
			if (nfile == ET_REL) {
				if (osym->st_size > nsym->st_size)
					size = osym->st_size;
				error = sym_override(lsp, nsym, ifl, name);
			} else
				if (osym->st_size < nsym->st_size)
					size = nsym->st_size;
		}

		/*
		 * Finish the warning message by informing the user what we've
		 * done.
		 */
		if (!tflag) {
			if (size)
				lderror(ERR_CONTINUE, Errmsg_fudt,
					lsp->ls_file->ifl_name);
			else
				lderror(ERR_CONTINUE, Errmsg_fsdt,
					lsp->ls_file->ifl_name);
		}
		if (size)
			osym->st_size = size;

	} else {
		/*
		 * If the sizes are the same simply take the first reference if
		 * the file types are the same, otherwise take the relocatable
		 * object.
		 */
		if ((ofile != nfile) && (nfile == ET_REL))
			error = sym_override(lsp, nsym, ifl, name);
	}


	/*
	 * Enforce the largest alignment if necessary.
	 */
	if (value)
		osym->st_value = value;
	return (error);
}

/*
 * Symbol resolution state tables.  `Action' describes the required
 * procedure to be called (if any), and `Reference' describes the
 * resulting symbol definition tag.
 */
static Error (*Action[REF_NUM * SYM_NUM * 2][SYM_NUM])() = {

/*				defined		undef		tent	*/
/*				ET_REL		ET_REL		ET_REL	*/

/*  0 defined REF_DYN_SEEN */	sym_tworeals,	NULL,		sym_realtent,
/*  1   undef REF_DYN_SEEN */	sym_override,	sym_override,	sym_override,
/*  2    tent REF_DYN_SEEN */	sym_realtent,	NULL,		sym_twotent,
/*  3 defined REF_DYN_NEED */	sym_tworeals,	NULL,		sym_realtent,
/*  4   undef REF_DYN_NEED */	sym_override,	sym_override,	sym_override,
/*  5    tent REF_DYN_NEED */	sym_realtent,	NULL,		sym_twotent,
/*  6 defined REF_REL_NEED */	sym_tworeals,	NULL,		sym_realtent,
/*  7   undef REF_REL_NEED */	sym_override,	NULL,		sym_override,
/*  8    tent REF_REL_NEED */	sym_realtent,	NULL,		sym_twotent,

/*				defined		undef		tent	*/
/*				ET_DYN		ET_DYN		ET_DYN	*/

/*  9 defined REF_DYN_SEEN */	sym_tworeals,	NULL,		sym_realtent,
/* 10   undef REF_DYN_SEEN */	sym_override,	NULL,		sym_override,
/* 11    tent REF_DYN_SEEN */	sym_realtent,	NULL,		sym_twotent,
/* 12 defined REF_DYN_NEED */	sym_tworeals,	NULL,		sym_realtent,
/* 13   undef REF_DYN_NEED */	sym_override,	NULL,		sym_override,
/* 14    tent REF_DYN_NEED */	sym_realtent,	NULL,		sym_twotent,
/* 15 defined REF_REL_NEED */	sym_tworeals,	NULL,		sym_realtent,
/* 16   undef REF_REL_NEED */	sym_override,	NULL,		sym_override,
/* 17    tent REF_REL_NEED */	sym_realtent,	NULL,		sym_twotent

};

static CONST Symref Reference[REF_NUM * SYM_NUM * 2][SYM_NUM] = {

/*				defined		undef		tent	*/
/*				ET_REL		ET_REL		ET_REL	*/

/*  0 defined REF_DYN_SEEN */	REF_REL_NEED,	REF_DYN_NEED,	REF_DYN_NEED,
/*  1   undef REF_DYN_SEEN */	REF_REL_NEED,	REF_REL_NEED,	REF_REL_NEED,
/*  2    tent REF_DYN_SEEN */	REF_REL_NEED,	REF_DYN_NEED,	REF_REL_NEED,
/*  3 defined REF_DYN_NEED */	REF_REL_NEED,	REF_DYN_NEED,	REF_DYN_NEED,
/*  4   undef REF_DYN_NEED */	REF_REL_NEED,	REF_REL_NEED,	REF_REL_NEED,
/*  5    tent REF_DYN_NEED */	REF_REL_NEED,	REF_DYN_NEED,	REF_DYN_NEED,
/*  6 defined REF_REL_NEED */	REF_REL_NEED,	REF_REL_NEED,	REF_REL_NEED,
/*  7   undef REF_REL_NEED */	REF_REL_NEED,	REF_REL_NEED,	REF_REL_NEED,
/*  8    tent REF_REL_NEED */	REF_REL_NEED,	REF_REL_NEED,	REF_REL_NEED,

/*				defined		undef		tent	*/
/*				ET_DYN		ET_DYN		ET_DYN	*/

/*  9 defined REF_DYN_SEEN */	REF_DYN_SEEN,	REF_DYN_SEEN,	REF_DYN_SEEN,
/* 10   undef REF_DYN_SEEN */	REF_DYN_SEEN,	REF_DYN_SEEN,	REF_DYN_SEEN,
/* 11    tent REF_DYN_SEEN */	REF_DYN_SEEN,	REF_DYN_SEEN,	REF_DYN_SEEN,
/* 12 defined REF_DYN_NEED */	REF_DYN_NEED,	REF_DYN_NEED,	REF_DYN_NEED,
/* 13   undef REF_DYN_NEED */	REF_DYN_NEED,	REF_DYN_NEED,	REF_DYN_NEED,
/* 14    tent REF_DYN_NEED */	REF_DYN_NEED,	REF_DYN_NEED,	REF_DYN_NEED,
/* 15 defined REF_REL_NEED */	REF_REL_NEED,	REF_REL_NEED,	REF_REL_NEED,
/* 16   undef REF_REL_NEED */	REF_DYN_NEED,	REF_REL_NEED,	REF_DYN_NEED,
/* 17    tent REF_REL_NEED */	REF_DYN_NEED,	REF_REL_NEED,	REF_REL_NEED,

};


/* ARGSUSED4 */
Error
#ifdef	__STDC__
sym_resolve(Ldsym * lsp, Sym * nsym, Ifl_desc * ifl, CONST char * name, int ndx)
#else
sym_resolve(lsp, nsym, ifl, name, ndx)
	Ldsym *		lsp;
	Sym *		nsym;
	Ifl_desc *	ifl;
	CONST char *	name;
	int		ndx;
#endif
{
	int		row, column;	/* State table coordinates */
	Error		error = 0;
	Sym *		osym = lsp->ls_sym;
	Is_desc *	isp;
	Boolean		otent = FALSE;
	Boolean		ntent = FALSE;
	Half		nfile = ifl->ifl_ehdr->e_type;

	switch (osym->st_shndx) {
		case SHN_ABS:
			row = SYM_DEFINED;
			break;
		case SHN_UNDEF:
			row = SYM_UNDEFINED;
			break;
		case SHN_COMMON:
			row = SYM_TENTATIVE;
			otent = TRUE;
			break;
		default:
			row = SYM_DEFINED;
			/*
			 * If the old symbol is from a shared library and it
			 * is associated with a SHT_NOBITS section then this
			 * symbol originated from a tentative symbol.
			 */
			if (lsp->ls_ref != REF_REL_NEED) {
			    isp = lsp->ls_scn;
				if (isp->is_shdr->sh_type == SHT_NOBITS) {
					row = SYM_TENTATIVE;
					otent = TRUE;
				}
			}
			break;
	}
	row = row + (REF_NUM * lsp->ls_ref);
	if (nfile == ET_DYN)
		row += (REF_NUM * SYM_NUM);

	switch (nsym->st_shndx) {
		case SHN_ABS:
			column = SYM_DEFINED;
			break;
		case SHN_UNDEF:
			column = SYM_UNDEFINED;
			break;
		case SHN_COMMON:
			column = SYM_TENTATIVE;
			ntent = TRUE;
			break;
		default:
			column = SYM_DEFINED;
			/*
			 * If the new symbol is from a shared library and it
			 * is associated with a SHT_NOBITS section then this
			 * symbol originated from a tentative symbol.
			 */
			if (nfile == ET_DYN) {
			    isp = ifl->ifl_isdesc[nsym->st_shndx];
				if (isp->is_shdr->sh_type == SHT_NOBITS) {
					column = SYM_TENTATIVE;
					ntent = TRUE;
				}
			}
			break;
	}

	DBG_CALL((DBG_SYMS_17, ndx, name, row, column));
	DBG_CALL((DBG_SYMS_18, osym, nsym, lsp, ifl));

	/*
	 * Update weak bindings if necessary.
	 */
	if ((ELF_ST_BIND(osym->st_info) == STB_WEAK) &&
	    (ELF_ST_BIND(nsym->st_info) == STB_GLOBAL)) {
		osym->st_info = ELF_ST_INFO(STB_GLOBAL,
				ELF_ST_TYPE(osym->st_info));

	}

	/*
	 * If the new symbol is defined within a shared object retain a
	 * reference for possible future diagnostics (refer to
	 * sym_undef_entry() and ldmap_out() for usage).
	 */
	if (nfile == ET_DYN) {
		Half	shndx = nsym->st_shndx;
		if ((shndx != SHN_UNDEF) && (shndx != SHN_COMMON) &&
		    (shndx != SHN_ABS))
			list_append(&lsp->ls_dfiles, ifl->ifl_name);
	}


	/*
	 * Perform the resolution.
	 */
	lsp->ls_ref = Reference[row][column];
	if (Action[row][column] != NULL)
		error = Action[row][column](lsp, nsym, ifl, name, otent, ntent);

	DBG_CALL((DBG_SYMS_19, lsp));


	return (error);
}
