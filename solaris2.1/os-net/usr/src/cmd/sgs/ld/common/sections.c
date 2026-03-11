/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sections.c	1.12	92/08/20 SMI"	/* SVR4 6.2/18.2 */

/*
 * Module sections
 * initialize special sections
 */

/*
 * Imports
 */
#include	<string.h>
#include	<stdio.h>
#ifdef	__STDC__
#include	<unistd.h>
#endif
#include	<link.h>
#include	"paths.h"
#include	"globals.h"


/*
 * Global Function Definitions
 */

/*
 * Build a dummy bss section for allocation of tentative definitions.
 * sh_name, sh_addr, sh_offset, sh_size fields will NOT be set.
 */
void
#ifdef	__STDC__
make_bss(Ofl_desc * ofl)
#else
make_bss(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_NOBITS, SHF_ALLOC | SHF_WRITE,
				(Addr)0, (Off)0, 0, SHN_UNDEF, 0, 0, 0};
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, 0, 0};
	static Is_desc	isec = {NULL, ".bss", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	Word		bkt;
	Listnode *	lnp;
	Ldsym *		lsp;
	size_t		size = 0;

	shdr.sh_addralign = bss_align;
	data.d_align = bss_align;
	data.d_version = ofl->ofl_libver;

	for (bkt = 0; bkt < SYM_NBKTS; bkt++) {
		for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp, lsp)) {
			if ((lsp->ls_sym->st_shndx == SHN_COMMON) &&
			    (lsp->ls_ref != REF_DYN_SEEN))
				size = ROUND(size, lsp->ls_sym->st_value) +
				    lsp->ls_sym->st_size;
		}
	}
	data.d_size = size;
	shdr.sh_size = size;
	place_section(ofl, &isec);

	ofl->ofl_isbss = &isec;
}

/*
 * Build a comment section (-Qy option).
 */
void
#ifdef	__STDC__
make_comment(Ofl_desc * ofl)
#else
make_comment(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_PROGBITS, 0, 0, (Off)0, 0,
				SHN_UNDEF, 0, 1, 1};
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, 0, 0};
	static Is_desc	isec = {NULL, ".comment", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	char *		str;
	size_t		size;

	size = strlen("ld: ") + strlen(Sgu_rel) + 1;
	str = mymalloc(size);
	(void) sprintf(str, "ld: %s", Sgu_rel);

	data.d_buf = str;
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;
	place_section(ofl, &isec);
}

/*
 * Make the dynamic section.  Calculate the size of any strings referenced
 * within this structure, they will be added to the global string table
 * (.dynstr).  These routine should be called before make_dynstr().
 */
void
#ifdef	__STDC__
make_dynamic(Ofl_desc * ofl)
#else
make_dynamic(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_DYNAMIC, SHF_ALLOC | SHF_WRITE,
				(Addr) 0, (Off) 0, 0, SHN_UNDEF, 0,
				WORD_ALIGN, 0};
	static Elf_Data	data = {NULL, ELF_T_DYN, 0, 0, WORD_ALIGN, 0};
	static Is_desc	isec = {NULL, ".dynamic", &shdr, 0, NULL, NULL,
				&data, { NULL, NULL }, 0, 0, (Addr) 0, 0};
	int		cnt = 0;
	Listnode *	lnp;
	Ifl_desc *	ifl;
	char *		rpath;
	Ldsym *		lsp;
	size_t		size;

	/*
	 * Fill in any needed dependencies.
	 */
	for (LIST_TRAVERSE(&soneeded_list, lnp, ifl)) {
		cnt++;
		ofl->ofl_dynstrsz += strlen(ifl->ifl_soname) + 1;
	}

	/*
	 * Fill in any _init() and _fini() section addresses.
	 */
	if (((lsp = sym_find(Init_sym, SYM_NOHASH)) != NULL) &&
		lsp->ls_ref == REF_REL_NEED)
		cnt++;
	if (((lsp = sym_find(Fini_sym, SYM_NOHASH)) != NULL) &&
		lsp->ls_ref == REF_REL_NEED)
		cnt++;

	/*
	 * Fill in the soname and any filter name (shared libs only).
	 */
	if (ofl->ofl_soname) {
		cnt++;
		ofl->ofl_dynstrsz += strlen(ofl->ofl_soname) + 1;
	}
	if (ofl->ofl_filter) {
		cnt++;
		ofl->ofl_dynstrsz += strlen(ofl->ofl_filter) + 1;
	}

	/*
	 * A run path can be specified using the -R option, or historically
	 * using the LD_RUN_PATH environment variable.  If both are
	 * specified the command line option takes precedence.
	 */
	if (ofl->ofl_rpath == NULL) {
		if (((rpath = getenv("LD_RUN_PATH")) != NULL) &&
		    (strcmp(rpath, "") != SAME))
			ofl->ofl_rpath = rpath;
	}
	if (ofl->ofl_rpath) {
		cnt++;
		ofl->ofl_dynstrsz += strlen(ofl->ofl_rpath) + 1;
	}

	/* HASH, STRTAB, SYMTAB, STRSZ, SYMENT */
	cnt += 5;
	if (textrel)			/* TEXTREL */
		cnt++;

	/*
	 * If we have plt's reserve a PLT, PLTSZ, PLTREL and JMPREL entry.
	 */
	if (ofl->ofl_pltcnt != PLT_XNumber)
		cnt += 4;

	/*
	 * If we have any relocations reserve a REL, RELSZ and RELENT entry.
	 */
	if (ofl->ofl_relasz)
		cnt += 3;

	if (dmode && !Gflag)
		cnt++;			/* DEBUG */
	if (Bflag_symbolic)
		cnt++;			/* SYMBOLIC */
	cnt++;				/* NULL */

	size = cnt * sizeof (Dyn);

	data.d_buf = mymalloc(size);
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	if (!(shdr.sh_entsize = elf_fsize(ELF_T_DYN, 1, ofl->ofl_libver)))
		lderror(ERR_ELF, Errmsg_efsz, ofl->ofl_name);
	place_section(ofl, &isec);

	ofl->ofl_isdynamic = &isec;
}

/*
 * Build the GOT section and its associated relocation entries.
 */
void
#ifdef	__STDC__
make_got(Ofl_desc * ofl)
#else
make_got(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_PROGBITS, SHF_ALLOC | SHF_WRITE,
				(Addr)0, (Off)0, 0, SHN_UNDEF, 0, 0,
				WORD_ALIGN};
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, WORD_ALIGN, 0};
	static Is_desc	isec = {NULL, ".got", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size = ofl->ofl_gotcnt * GOTENTSZ;
	size_t		rsize = ofl->ofl_relagotsz;

	data.d_buf = mycalloc(size);
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;
	place_section(ofl, &isec);

	/*
	 * Make a relocation section if required
	 */
	if (rsize) {
		static Shdr	_shdr = {0, SHT_REL_TYPE, SHF_ALLOC,
					(Addr)0, (Off)0, 0, SHN_UNDEF, 0, 0,
					WORD_ALIGN};
		static Elf_Data	_data = {NULL, ELF_T_REL_TYPE, 0, 0,
					WORD_ALIGN, 0};
		static Is_desc	_isec = {NULL, ".rela.got", &_shdr, 0,
					NULL, NULL, &_data, {NULL, NULL}, 0,
					0, (Addr)0, 0};

		_data.d_buf = mymalloc(rsize);
		_data.d_size = rsize;
		_data.d_version = ofl->ofl_libver;
		_shdr.sh_size = rsize;
		place_section(ofl, &_isec);

		isec.is_osdesc->os_outrels = &_isec;
		isec.is_osdesc->os_szoutrel = rsize;
	}

	ofl->ofl_isgot = &isec;
}

/*
 * Build an interp section.
 */
void
#ifdef	__STDC__
make_interp(Ofl_desc * ofl)
#else
make_interp(ofl)
	Ofl_desc * ofl;
#endif
{
	static Shdr	shdr = {0, SHT_PROGBITS, SHF_ALLOC, (Addr)0, (Off)0,
				0, SHN_UNDEF, 0, 0, 0};
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, 0, 0};
	static Is_desc	isec = {NULL, ".interp", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	CONST char *	iname = ofl->ofl_interp;
	size_t		size;

	/*
	 * If we are building a static executable only add an interpreter
	 * section if the user had specifically specified the -I option.
	 */
	if (!dmode && !iname)
		return;

	/*
	 * If a specific interpreter has not been specified apply a default.
	 */
	if (!iname)
		iname = LDSO_PATH;

	size = strlen(iname) + 1;
	data.d_buf = mymalloc(size);
	(void) strcpy((char *)data.d_buf, iname);
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;
	place_section(ofl, &isec);

	ofl->ofl_isinterp = &isec;
}

/*
 * Build the PLT section and its associated relocation entries.
 */
void
#ifdef	__STDC__
make_plt(Ofl_desc * ofl)
#else
make_plt(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_PROGBITS,
				(SHF_ALLOC | SHF_EXECINSTR | SHF_WRITE),
				(Addr)0, (Off)0, 0, SHN_UNDEF, 0, 0,
				WORD_ALIGN };
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, WORD_ALIGN, 0};
	static Is_desc	isec = {NULL, ".plt", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size = ofl->ofl_pltcnt * PLTENTSZ;
	size_t		rsize = ofl->ofl_relapltsz;

	/*
	 * Account for the NOP at the end of the plt.
	 */
	size += sizeof (Word);

	data.d_buf = mycalloc(size);
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;
	place_section(ofl, &isec);

	/*
	 * Make a relocation section if required.
	 */
	if (rsize) {
		static Shdr	_shdr = {0, SHT_REL_TYPE, SHF_ALLOC,
					(Addr)0, (Off)0, 0, SHN_UNDEF, 0,
					0, WORD_ALIGN};
		static Elf_Data	_data = {NULL, ELF_T_REL_TYPE, 0, 0,
					WORD_ALIGN, 0 };
		static Is_desc	_isec = {NULL, ".rela.plt", &_shdr, 0,
					NULL, NULL, &_data, {NULL, NULL},
					0, 0, (Addr)0, 0};

		_data.d_buf = mycalloc(rsize);
		_data.d_size = rsize;
		_data.d_version = ofl->ofl_libver;
		_shdr.sh_size = rsize;
		place_section(ofl, &_isec);

		ofl->ofl_isrelaplt = &_isec;

		isec.is_osdesc->os_outrels = &_isec;
		isec.is_osdesc->os_szoutrel = rsize;
	}

	ofl->ofl_isplt = &isec;
}


/*
 * Make the hash table.  Only built for dynamic executables and shared
 * libraries, and provides hashed lookup into the global symbol table
 * (.dynsym) for the run-time linker to resolve symbol lookups.
 *
 * The following bucket sizes are a sequence of prime numbers that seem
 * to provide the best concentration of single entry hash lists (within
 * the confines of the present elf_hash() functionality.
 */
static const hashsize[] = {
	3,	7,	13,	31,	53,	67,	83,	97,
	101,	151,	211,	251,	307,	353,	401,	457,	503,
	557,	601,	653,	701,	751,	809,	859,	907,	953,
	1009,	1103,	1201,	1301,	1409,	1511,	1601,	1709,	1801,
	1901,	2003,	2111,	2203,	2309,	2411,	2503,	2609,	2707,
	2801,	2903,	3001,	3109,	3203,	3301,	3407,	3511,	3607,
	3701,	3803,	3907,	4001,	5003,	6101,	7001,	8101,	9001,
	SYM_NBKTS
};

void
#ifdef	__STDC__
make_hash(Ofl_desc * ofl)
#else
make_hash(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_HASH, SHF_ALLOC, (Addr)0, (Off)0,
				0, SHN_UNDEF, 0, sizeof (Word),
				sizeof (ELF_T_WORD)};
	static Elf_Data	data = {NULL, ELF_T_WORD, 0, 0, WORD_ALIGN, 0};
	static Is_desc	isec = {NULL, ".hash", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size;
	Word		ndx, nsyms = ofl->ofl_globcnt;

	/*
	 * Place the section first since it will affect the local symbol
	 * count.
	 */
	place_section(ofl, &isec);

	/*
	 * Calculate the number of output hash buckets.
	 */
	for (ndx = 0; ndx <= (sizeof (hashsize) / sizeof (int)); ndx++) {
		if (nsyms > hashsize[ndx])
			continue;
		ofl->ofl_hashbkts = hashsize[ndx];
		break;
	}
	if (!ofl->ofl_hashbkts)
		ofl->ofl_hashbkts = SYM_NBKTS;

	/*
	 * The size of the hash table is determined by
	 *
	 *	i.	the initial nbucket and nchain entries
	 *	ii.	the number of buckets (calculated above)
	 *	iii.	the number of chains (this is based on the number of
	 *		symbols in the .dynsym array.  At this point we have
	 *		to account for sections .dynsym, .strtab, .symtab,
	 *		and .shstrtab that have not been processed yet.
	 *		Refer to processing order in main()).
	 *
	 * Below, 5 = i) and ii), .dynsym and .shstrtab, and initial null
	 * symbol entry.
	 */
	size = (size_t)(5 + ofl->ofl_shdrcnt + ofl->ofl_globcnt +
		ofl->ofl_hashbkts);
	if (!sflag || rflag)
		size += 2;

	if ((size = elf_fsize(ELF_T_WORD, size, ofl->ofl_libver)) == 0)
		lderror(ERR_ELF, Errmsg_efsz, ofl->ofl_name);

	data.d_buf = mycalloc(size);
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;

	ofl->ofl_ishash = &isec;
}

/*
 * Generate the standard symbol table.  Contains all locals and globals,
 * and resides in a non-allocatable section (ie. it can be stripped).
 */
void
#ifdef	__STDC__
make_symtab(Ofl_desc * ofl)
#else
make_symtab(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_SYMTAB, 0, (Addr)0, (Off)0,
				0, SHN_UNDEF, 0, WORD_ALIGN, 0};
	static Elf_Data	data = {NULL, ELF_T_SYM, 0, 0, WORD_ALIGN, 0};
	static Is_desc	isec = {NULL, ".symtab", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size;

	if (!(shdr.sh_entsize = elf_fsize(ELF_T_SYM, 1, ofl->ofl_libver)))
		lderror(ERR_ELF, Errmsg_efsz, ofl->ofl_name);
	place_section(ofl, &isec);

	/*
	 * Calculated number of symbols, which need to be augmented by
	 * the null first entry, the FILE symbol, and the .shstrtab entry.
	 * Note, although we are not sure of any real use of the output
	 * file symbol, dbx assumes its there and jumps over it accordingly.
	 */
	size = (3 + ofl->ofl_shdrcnt + ofl->ofl_globcnt + ofl->ofl_locscnt) *
		shdr.sh_entsize;

	data.d_buf = mycalloc(size);
	data.d_size = size;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;

	ofl->ofl_issymtab = &isec;
}


/*
 * Build a dynamic symbol table.  Contains only globals symbols and resides
 * in the text segment of a dynamic executable or shared library.
 */
void
#ifdef	__STDC__
make_dynsym(Ofl_desc * ofl)
#else
make_dynsym(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_DYNSYM, SHF_ALLOC, (Addr)0, (Off)0,
				0, SHN_UNDEF, 1, WORD_ALIGN, 0};
	static Elf_Data	data = {NULL, ELF_T_SYM, 0, 0, WORD_ALIGN, 0};
	static Is_desc	isec = {NULL, ".dynsym", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size;
	Word		cnt;

	if (!(shdr.sh_entsize = elf_fsize(ELF_T_SYM, 1, ofl->ofl_libver)))
		lderror(ERR_ELF, Errmsg_efsz, ofl->ofl_name);
	place_section(ofl, &isec);

	/*
	 * We need to account for additional section entries that have not
	 * been processed (refer to calling order in main()):
	 *
	 *	i.	initial null entry
	 *	ii.	.strtab and .symtab entries (if not stripped)
	 *	iii.	.shstrtab entry
	 */
	cnt = 2 + ofl->ofl_shdrcnt + ofl->ofl_globcnt;
	if (!sflag || rflag)
		cnt += 2;
	size = cnt * shdr.sh_entsize;

	data.d_buf = mycalloc(size);
	data.d_size = size;
	data.d_align = WORD_ALIGN;
	data.d_version = ofl->ofl_libver;
	shdr.sh_size = size;

	ofl->ofl_isdynsym = &isec;
}


/*
 * Build a generic string table, used for .strtab, .dynstrtab and .shstrtab.
 */
static void
#ifdef	__STDC__
make_string(Ofl_desc * ofl, Elf_Data * data, size_t size)
#else
make_string(ofl, data, size)
	Ofl_desc *	ofl;
	Elf_Data *	data;
	size_t		size;
#endif
{
	data->d_buf = mymalloc(size);
	data->d_size = size;
	data->d_version = ofl->ofl_libver;

	/*
	 * Insure the section has a leading and trailing null.
	 */
	((char *)data->d_buf)[0] = ((char *)data->d_buf)[size - 1] = '\0';
}


/*
 * Build a string table for the section headers.
 */
void
#ifdef	__STDC__
make_shstrtab(Ofl_desc * ofl)
#else
make_shstrtab(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_STRTAB, 0, (Addr)0, (Off)0,
				0, SHN_UNDEF, 0, 0, 0};
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, 0, 0};
	static Is_desc	isec = {NULL, ".shstrtab", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size;

	/*
	 * Place the section first, as it may effect the number of section
	 * headers to account for.
	 */
	place_section(ofl, &isec);

	/*
	 * Account for the null byte at the beginning of the section.
	 */
	size = 1 + ofl->ofl_shdrstrsz;

	shdr.sh_size = size;
	make_string(ofl, &data, size);

	ofl->ofl_isshstrtab = &isec;
}

/*
 * Build a string section for the standard symbol table.
 */
void
#ifdef	__STDC__
make_strtab(Ofl_desc * ofl)
#else
make_strtab(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_STRTAB, 0, (Addr)0, (Off)0,
				0, SHN_UNDEF, 0, 0, 0};
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, 0, 0};
	static Is_desc	isec = {NULL, ".strtab", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size;

	/*
	 * This string table consists of all the global and local symbols.
	 * Account for null bytes at end of the file name and the beginning
	 * of section.
	 */
	size = 2 + ofl->ofl_globstrsz + ofl->ofl_locsstrsz +
		strlen(ofl->ofl_name);

	shdr.sh_size = size;
	make_string(ofl, &data, size);
	place_section(ofl, &isec);

	ofl->ofl_isstrtab = &isec;
}

/*
 * Build a string table for the dynamic symbol table.
 */
void
#ifdef	__STDC__
make_dynstr(Ofl_desc * ofl)
#else
make_dynstr(ofl)
	Ofl_desc *	ofl;
#endif
{
	static Shdr	shdr = {0, SHT_STRTAB, SHF_ALLOC, (Addr)0, (Off)0,
				0, SHN_UNDEF, 0, 0, 0 };
	static Elf_Data	data = {NULL, ELF_T_BYTE, 0, 0, 0, 0};
	static Is_desc	isec = {NULL, ".dynstr", &shdr, 0, NULL, NULL,
				&data, {NULL, NULL}, 0, 0, (Addr)0, 0};
	size_t		size;

	/*
	 * Account for the null byte at beginning of the section and any
	 * strings referenced by the .dynamic entries.
	 */
	size = 1 + ofl->ofl_globstrsz + ofl->ofl_dynstrsz;

	shdr.sh_size = size;
	make_string(ofl, &data, size);
	place_section(ofl, &isec);

	ofl->ofl_isdynstr = &isec;
}
