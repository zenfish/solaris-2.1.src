/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)files.c	1.15	92/08/20 SMI"	/* SVR4 6.2/18.2 */

/*
 * Processing of objects and shared objects.
 */

#include	<stdio.h>
#include	<string.h>
#include	<fcntl.h>
#ifdef	__STDC__
#include	<unistd.h>
#endif
#include	"link.h"
#include	"globals.h"
#include	"debug.h"

/*
 * Local Variables
 */
static CONST char
	* Errmsg_amif = "file %s: attempted multiple inclusion of file %s",
	* Errmsg_elvh = "file %s: creator ELF library version is higher "
			"than the version known to ld",
	* Errmsg_mfst = "file %s: section %s: malformed string table, "
			"initial or final byte",
	* Errmsg_isos = "input of shared object `%s' in static mode",
	* Errmsg_ivst = "file %s: section %s type %s: is invalid for this file",
	* Errmsg_rfnf = "file %s: required by %s, not found",
	* Errmsg_rnho = "file %s: recorded name `%s' matches that supplied "
			"with -h option",
	* Errmsg_ptol = "`%s/%s' pathname too long",
	* Errmsg_wmbo = "file %s: wrong machine byte order",
	* Errmsg_wmcl = "file %s: wrong machine class",
	* Errmsg_wmty = "file %s: wrong machine type";


/*
 * Search the specified infile List for a match against the specified
 * filename.  If found return the List pointer, otherwise a NULL.
 */
static Ifl_desc *
#ifdef	__STDC__
find_ifl(List * list, CONST char * name, CONST char * soname)
#else
find_ifl(list, name, soname)
	List *		list;
	CONST char *	name;
	CONST char *	soname;
#endif
{
	Listnode *	lnp;
	Ifl_desc *	ifl;

	for (LIST_TRAVERSE(list, lnp, ifl)) {
		if (strcmp(name, ifl->ifl_name) == SAME)
			return (ifl);
		if (soname) {
			if (strcmp(soname, ifl->ifl_name) == SAME)
				return (ifl);
			if ((ifl->ifl_soname) &&
			    (strcmp(soname, ifl->ifl_soname) == SAME))
				return (ifl);
		}
	}
	return (NULL);
}

/*
 * Search the specified Sofile List for a match against the specified
 * filename.  If found return its Sofile pointer, otherwise a NULL.
 */
static Sfl_desc *
#ifdef	__STDC__
find_sfl(List * list, CONST char * filename)
#else
find_sfl(list, filename)
	List *		list;
	CONST char *	filename;
#endif
{
	Listnode *	lnp;
	Sfl_desc *	sfl;

	for (LIST_TRAVERSE(list, lnp, sfl))
		if (strcmp(filename, sfl->sfl_soname) == SAME)
			return (sfl);
	return (NULL);
}

/*
 * Check sanity of file header and allocate an infile descriptor
 * for the file being processed.
 */
static Ifl_desc *
#ifdef	__STDC__
ifl_setup(CONST char * name, CONST char * soname, Elf * elf, int type,
	Ofl_desc * ofl)
#else
ifl_setup(name, soname, elf, type, ofl)
	CONST char *	name;
	CONST char *	soname;
	Elf *		elf;
	int		type;
	Ofl_desc *	ofl;
#endif
{
	Ifl_desc *	ifl;
	Ehdr *		ehdr;

	if ((ehdr = elf_getehdr(elf)) == NULL)
		lderror(ERR_ELF, Errmsg_egeh, name);

	/*
	 * check the validity of the elf header information for compatability
	 * with this machine and our own internal elf library.
	 */
	if (ehdr->e_machine != MACHINE_TYPE)
		lderror(ERR_FATAL, Errmsg_wmty, name);
	if (ehdr->e_version > ofl->ofl_libver)
		lderror(ERR_FATAL, Errmsg_elvh, name);
	if (ehdr->e_ident[EI_CLASS] != MACHINE_CLASS)
		lderror(ERR_FATAL, Errmsg_wmcl, name);
	if (ehdr->e_ident[EI_DATA] != BYTE_ORDER)
		lderror(ERR_FATAL, Errmsg_wmbo, name);

	ifl = NEWZERO(Ifl_desc);
	ifl->ifl_name = name;
	ifl->ifl_elf = elf;
	ifl->ifl_ehdr = ehdr;
	ifl->ifl_type = type;
	ifl->ifl_isdesc = (Is_desc **)mycalloc(ehdr->e_shnum *
		sizeof (Is_desc *));

	/*
	 * If this is a shared library record the soname.  If no soname
	 * is specified use the pathname.  This entry may be overridden
	 * if the files dynamic section specifies an DT_SONAME value.
	 */
	if (ifl->ifl_ehdr->e_type == ET_DYN) {
		if (soname == NULL)
			ifl->ifl_soname = ifl->ifl_name;
		else
			ifl->ifl_soname = soname;
	}
	list_append(&Ifl_list, ifl);
	return (ifl);
}

/*
 * Allocate and initialize a new Is_desc structure for this input section.
 */
static Is_desc *
#ifdef	__STDC__
is_desc_setup(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn * scn)
#else
is_desc_setup(name, ifl, shdr, scn)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
#endif
{
	Is_desc *	isp = NEWZERO(Is_desc);

	isp->is_scn = scn;
	isp->is_shdr = shdr;
	if ((isp->is_ndx = elf_ndxscn(scn)) == SHN_UNDEF)
		lderror(ERR_ELF, Errmsg_exsc, name);
	isp->is_file = ifl;
	isp->is_osdesc = NULL;
	isp->is_name = name;
	return (isp);
}

/*
 * Process a generic section.  The appropriate section information is added
 * to the files input descriptor list.
 */
static void
/* ARGSUSED6 */
#ifdef	__STDC__
process_section(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
process_section(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	Is_desc *	isp;

	/*
	 * Creat a new input file descriptor.  If this is a NOBITS section
	 * elf_getdata() will still create a data buffer (the buf will be
	 * null and the size will reflect that actual memory size).
	 */
	isp = is_desc_setup(name, ifl, shdr, scn);
	if ((isp->is_indata = elf_getdata(scn, NULL)) == NULL)
		lderror(ERR_ELF, Errmsg_egdt, name);

	/*
	 * Add the new input section to the files input section list and
	 * to the output section list (some sections like .strtab and
	 * .shstrtab are not added to the output section list).
	 */
	ifl->ifl_isdesc[ndx] = isp;

	if (out)
		place_section(ofl, isp);
}

/*
 * Simply process the section so that we have pointers to the data for use in
 * later routines, however don't add the section to the output section list
 * as we will be creating our own replacement sections later (ie. symtab and
 * relocation).
 */
static void
/* ARGSUSED5 */
#ifdef	__STDC__
process_input(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
process_input(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	process_section(name, ifl, shdr, scn, ndx, FALSE, ofl);
}


/*
 * Process a string table section.  A valid section contains an initial and
 * final null byte.
 */
static void
#ifdef	__STDC__
process_strtab(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
process_strtab(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	char *		data;
	size_t		size;
	Is_desc *	isp;

	/*
	 * Never include .stab.excl sections in any output file.
	 * If the -s flag has been specified strip any .stab sections.
	 */
	if ((sflag && (strncmp(name, ".stab", 5) == SAME)) ||
	    (strcmp(name, ".stab.exclstr") == SAME))
		return;

	/*
	 * .shstrab and .strtab sections are not added to the output
	 * section list.
	 */
	if ((out != FALSE) && ((strcmp(name, ".strtab") == SAME) ||
	    (strcmp(name, ".shstrtab") == SAME)))
		out = FALSE;

	process_section(name, ifl, shdr, scn, ndx, out, ofl);

	/*
	 * String tables should start and end with a NULL byte.  Note, it
	 * has been known that empty string tables can be produced by the
	 * assembler, so check the size before attempting to verify the
	 * data itself.
	 */
	isp = ifl->ifl_isdesc[ndx];
	size = isp->is_indata->d_size;
	if (size) {
		data = isp->is_indata->d_buf;
		if (data[0] != '\0' || data[size - 1] != '\0')
			lderror(ERR_WARNING, Errmsg_mfst, ifl->ifl_name, name);
	}
}

/*
 * Invalid sections produce a warning and are skipped.
 */
static void
/* ARGSUSED3 */
#ifdef	__STDC__
invalid_section(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
invalid_section(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	lderror(ERR_WARNING, Errmsg_ivst, ifl->ifl_name, name,
		conv_sectyp_str(shdr->sh_type));
}


/*
 * Process a shared library section
 */
static void
#ifdef	__STDC__
process_shlib(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
process_shlib(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	if ((dmode && Gflag) || (!dmode && rflag) ||
	    (ifl->ifl_ehdr->e_type == ET_DYN)) {
		lderror(ERR_FATAL, Errmsg_ivst, ifl->ifl_name, name,
			conv_sectyp_str(shdr->sh_type));
	}
	process_section(name, ifl, shdr, scn, ndx, out, ofl);
}

/*
 * Process a progbits section.
 */
static void
#ifdef	__STDC__
process_progbits(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
process_progbits(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	/*
	 * Never include .stab.excl sections in any output file.
	 * If the -s flag has been specified strip any .stab sections.
	 */
	if (strcmp(name, ".stab.excl") == SAME)
		return;
	if (sflag) {
		if ((strncmp(name, ".stab", 5) == SAME) ||
		    (strcmp(name, ".debug") == SAME) ||
		    (strcmp(name, ".line") == SAME))
			return;
	}

	if (strcmp(name, ".got") == SAME)
		out = FALSE;
	process_section(name, ifl, shdr, scn, ndx, out, ofl);
}

/*
 * Process a dynamic section.  We need to identify all new .so's that are
 * NEEDED by this target, so that we can search them later to determine
 * symbol status.  We also save any run-path defined by the target.
 * If an SONAME is specified, this is recorded in the input file structure
 * so that it can be added to the dependency information of the output file.
 */
static void
/* ARGSUSED5 */
#ifdef	__STDC__
process_dynamic(CONST char * name, Ifl_desc * ifl, Shdr * shdr, Elf_Scn *scn,
	Word ndx, Boolean out, Ofl_desc * ofl)
#else
process_dynamic(name, ifl, shdr, scn, ndx, out, ofl)
	CONST char *	name;
	Ifl_desc *	ifl;
	Shdr *		shdr;
	Elf_Scn *	scn;
	Word		ndx;
	Boolean		out;
	Ofl_desc *	ofl;
#endif
{
	Dyn *		data, * dyn;
	char *		rpath = NULL;
	CONST char *	soname;
	CONST char *	needed;
	Sfl_desc *	sfl;

	process_section(name, ifl, shdr, scn, ndx, FALSE, ofl);
	data = (Dyn *)ifl->ifl_isdesc[ndx]->is_indata->d_buf;

	/*
	 * First loop through the dynamic section looking for a run path.
	 */
	for (dyn = data; dyn->d_tag != DT_NULL; dyn++)
		if (dyn->d_tag == DT_RPATH) {
			if ((rpath = elf_strptr(ifl->ifl_elf, shdr->sh_link,
			    (size_t)dyn->d_un.d_val)) == NULL)
				continue;
			break;
		}

	/*
	 * Now look for any needed dependencies (which may use the rpath)
	 * or a new SONAME.
	 */
	for (dyn = data; dyn->d_tag != DT_NULL; dyn++) {
		if (dyn->d_tag == DT_SONAME) {
			if ((soname = elf_strptr(ifl->ifl_elf, shdr->sh_link,
			    (size_t)dyn->d_un.d_val)) == NULL)
				continue;

			/*
			 * If the soname entry is already recorded in the
			 * infile list then we have already processed this
			 * file.
			 *
			 * XXX - this should probably have some form of
			 * warning as there is a name clash of some sort,
			 * trouble is the use of lib.so -> lib.so.1 may
			 * cause unnecessary warnings.
			 */
			if (find_ifl(&Ifl_list, soname, soname))
				return;

			/*
			 * If the soname is the same as the name the user
			 * wishes to record when building a dynamic library
			 * we have a name clash.
			 */
			if (ofl->ofl_soname &&
			    strcmp(ofl->ofl_soname, soname) == NULL) {
				lderror(ERR_FATAL, Errmsg_rnho,
					ifl->ifl_name, soname);
			}

			/*
			 * Update the input file structure with this new
			 * name.
			 */
			ifl->ifl_soname = soname;

		} else if (dyn->d_tag == DT_NEEDED) {
			if ((needed = elf_strptr(ifl->ifl_elf, shdr->sh_link,
			    (size_t)dyn->d_un.d_val)) == NULL)
				continue;

			/*
			 * If the needed entry is not already recorded in the
			 * soneeded or sodepended lists save if for later
			 * processing in finish_libs().
			 *
			 * XXX - shouldn't the soneeded check be carried out
			 * in finish_libs(), ie. after all command
			 * line libraries have been read in.
			 */
			if (find_ifl(&soneeded_list, needed, needed) != NULL)
				continue;
			if (find_sfl(&sodepended_list, needed) != NULL)
				continue;

			/*
			 * If the needed entry is the same as the name the
			 * user wishes to record when building a dynamic
			 * library we have a name clash
			 */
			if (ofl->ofl_soname &&
			    strcmp(ofl->ofl_soname, needed) == NULL) {
				lderror(ERR_FATAL, Errmsg_rnho,
					ifl->ifl_name, needed);
			}

			/*
			 * Add a new sofile structure to the sodepend list.
			 */
			sfl = NEWZERO(Sfl_desc);
			sfl->sfl_soname = needed;
			if (rpath) {
				sfl->sfl_rpath =
					(char *)mymalloc(strlen(rpath) + 1);
				(void) strcpy(sfl->sfl_rpath, rpath);
			}
			sfl->sfl_rfile = ifl->ifl_name;
			list_append(&sodepended_list, sfl);
		}
	}
}


/*
 * Process a relocation entry. At this point all input sections from this
 * input file have been assigned an input section descriptor which is saved
 * in the `ifl_isdesc' array.
 */
static Error
#ifdef	__STDC__
rel_process(Is_desc * isc, Ifl_desc * ifl)
#else
rel_process(isc, ifl)
	Is_desc *	isc;
	Ifl_desc *	ifl;
#endif
{
	Word 		rndx;
	Is_desc *	risc;

	/*
	 * From the rel section headers information determine which section
	 * needs the actual relocation, and add this rel section to the
	 * relocation sections `is_reladesc' list.  Note that the relocation
	 * section may be null if it is not required (ie. .debug, .stabs, etc).
	 */
	rndx = isc->is_shdr->sh_info;
	if ((risc = ifl->ifl_isdesc[rndx]) != 0)
		list_append(&(risc->is_relisdesc), isc);
	return (0);
}


/*
 * Section procesing state table.  `Initial' describes the required initial
 * procedure to be called (if any), `Final' describes the final processing
 * procedure (ie. things that can only be done when all required sections
 * have been collected).
 */
static void (*Initial[12][2])() = {

/*			ET_REL			ET_DYN			*/

/* SHT_NULL	*/	NULL,			NULL,
/* SHT_PROGBITS	*/	process_progbits,	process_progbits,
/* SHT_SYMTAB	*/	process_input,		process_input,
/* SHT_STRTAB	*/	process_strtab,		process_strtab,
/* SHT_RELA	*/	process_input,		NULL,
/* SHT_HASH	*/	invalid_section,	NULL,
/* SHT_DYNAMIC	*/	invalid_section,	process_dynamic,
/* SHT_NOTE	*/	process_section,	NULL,
/* SHT_NOBITS	*/	process_section,	process_section,
/* SHT_REL	*/	process_input,		NULL,
/* SHT_SHLIB	*/	process_shlib,		invalid_section,
/* SHT_DYNSYM	*/	invalid_section,	process_input

};

static Error (*Final[12][2])() = {

/* SHT_NULL	*/	NULL,			NULL,
/* SHT_PROGBITS	*/	NULL,			NULL,
/* SHT_SYMTAB	*/	sym_process,		sym_process,
/* SHT_STRTAB	*/	NULL,			NULL,
/* SHT_RELA	*/	rel_process,		NULL,
/* SHT_HASH	*/	NULL,			NULL,
/* SHT_DYNAMIC	*/	NULL,			NULL,
/* SHT_NOTE	*/	NULL,			NULL,
/* SHT_NOBITS	*/	NULL,			NULL,
/* SHT_REL	*/	rel_process,		NULL,
/* SHT_SHLIB	*/	NULL,			NULL,
/* SHT_DYNSYM	*/	NULL,			sym_process

};

/*
 * Process an elf file.  Each section is compared against the section state
 * table to determine whether it should be processed (saved), ignored, or
 * is invalid for the type of input file being processed.
 */
static Error
#ifdef	__STDC__
process_elf(Ifl_desc * ifl, Ofl_desc * ofl)
#else
process_elf(ifl, ofl)
	Ifl_desc *	ifl;
	Ofl_desc *	ofl;
#endif
{
	Elf_Scn *	scn;
	Shdr *		shdr;
	Word		ndx, sndx;
	char *		str, * name;
	Word		row, column;
	Boolean		out;
	Error		_error, error = 0;

	/*
	 * First process the .shstrtab section so that later sections can
	 * reference their name.
	 */
	sndx = ifl->ifl_ehdr->e_shstrndx;
	if ((scn = elf_getscn(ifl->ifl_elf, sndx)) == NULL)
		lderror(ERR_ELF, Errmsg_egsc, ifl->ifl_name);
	if ((shdr = elf_getshdr(scn)) == NULL)
		lderror(ERR_ELF, Errmsg_egsh, ifl->ifl_name);
	if ((name = elf_strptr(ifl->ifl_elf, sndx, shdr->sh_name)) == NULL)
		lderror(ERR_ELF, Errmsg_estr, ifl->ifl_name);

	process_strtab(name, ifl, shdr, scn, sndx, FALSE, ofl);
	str = ifl->ifl_isdesc[sndx]->is_indata->d_buf;

	/*
	 * Determine the state table column from the input file type.  Note,
	 * shared library sections are not added to the output section list.
	 */
	if (ifl->ifl_ehdr->e_type == ET_DYN) {
		column = 1;
		out = FALSE;
	} else {
		column = 0;
		out = TRUE;
	}

	DBG_CALL((DBG_OBJ_1, ifl));
	ndx = 0;
	scn = NULL;
	while (scn = elf_nextscn(ifl->ifl_elf, scn)) {
		ndx++;
		/*
		 * As we've already processed the .shstrtab don't do it again.
		 */
		if (ndx == sndx)
			continue;
		if ((shdr = elf_getshdr(scn)) == NULL)
			lderror(ERR_ELF, Errmsg_egsh, ifl->ifl_name);

		name = str + (size_t)(shdr->sh_name);
		row = shdr->sh_type;

		/*
		 * If the section is user specific simply save it
		 */
		if (row > SHT_NUM) {
			if ((row > (Word)SHT_LOUSER) &&
			    (row < (Word)SHT_HIUSER))
				process_section(name, ifl, shdr, scn, ndx,
					out, ofl);
			else
				lderror(ERR_WARNING, Errmsg_ivst, ifl->ifl_name,
					name, conv_sectyp_str(shdr->sh_type));
			continue;
		}

		/*
		 * Call the appropriate action routine.
		 */
		if (Initial[row][column] != NULL)
			Initial[row][column](name, ifl, shdr, scn, ndx,
				out, ofl);
	}

	/*
	 * Having collected the appropriate sections carry out any
	 * additional processing if necessary.  From this point return any
	 * return codes (ie. we may have DEADLY symbol processing errors).
	 */
	for (ndx = 0; ndx < ifl->ifl_ehdr->e_shnum; ndx++) {
		Is_desc *	isp;
		if ((isp = ifl->ifl_isdesc[ndx]) == 0)
			continue;
		row = isp->is_shdr->sh_type;

		/*
		 * Call the appropriate action routine.
		 */
		if (Final[row][column] != NULL)
			if (_error = Final[row][column](isp, ifl))
				error = _error;
	}
	return (error);
}

/*
 * Determine the file type, and process the current input file.  If the
 * `add' flag is specified the file is saved as a dependency (ie. this is
 * the case for all input files except implicit .so files).
 */
Error
#ifdef	__STDC__
process_ifl(CONST char * name, CONST char * soname, int fd,
	Elf * elf, int type, Ofl_desc * ofl)
#else
process_ifl(CONST name, CONST soname, fd, elf, type, ofl)
	CONST char *	name;
	CONST char *	soname;
	int		fd;
	Elf *		elf;
	int		type;
	Ofl_desc *	ofl;
#endif
{
	Ifl_desc *	ifl;
	Error		error = 0;

	switch (elf_kind(elf)) {
	case ELF_K_AR:
		error = process_archive(name, fd, elf, ofl);
		break;
	case ELF_K_ELF:
		/*
		 * If we've already seen this file, skip it.  If this file
		 * is explicitly defined also warn the user.
		 */
		if (!(type & IFL_FROMAR)) {
			if (find_ifl(&Ifl_list, name, soname) != NULL) {
				if (type & IFL_EXPLICIT) {
					lderror(ERR_WARNING, Errmsg_amif, name,
						(soname ? soname : ""));
					error = ERR_WARNING;
				}
				break;
			}
		}
		ifl = ifl_setup(name, soname, elf, type, ofl);
		switch (ifl->ifl_ehdr->e_type) {
		case ET_REL:
			error = process_elf(ifl, ofl);
			break;
		case ET_DYN:
			if (!dmode || !Bflag_dynamic) {
				lderror(ERR_FATAL, Errmsg_isos, name);
			}
			error = process_elf(ifl, ofl);
			/*
			 * Any explicitly defined shared libraries must	be
			 * recorded on the soneeded list for later addition
			 * to the output files dynamic section.
			 */
			if (type & IFL_EXPLICIT)
				list_append(&soneeded_list, ifl);
			break;
		default:
			lderror(ERR_FATAL, Errmsg_ufte, name);
			break;
		}
		break;
	default:
		lderror(ERR_FATAL, Errmsg_ufte, name);
		break;
	}
	return (error);
}

/*
 * Finish any library processing.
 *
 *  o	Free any archive elf and linker data structures.  Any members extracted
 *	from the archives will have their own defining structures.
 *
 *  o	Walk the list of so's that have been listed as "included" by sos we have
 *	previously processed.  Examine them, without adding them as explicit
 *	dependents of this program, in order to complete our symbol definition
 *	process.
 */
Error
#ifdef	__STDC__
finish_libs(Ofl_desc * ofl)
#else
finish_libs(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp1, * lnp2;
	Sfl_desc *	sfl;
	int		dl, nl, fd = -1;
	CONST char *	str;
	char		pathname[FILENAME_MAX];	/* name we're building */
	Error		_error, error = 0;

	/*
	 * Walk the input archive list, freeing any elements possible.
	 */
	lnp1 = Ar_list.head;
	while (lnp1) {
		Ar_desc *	arp = lnp1->data;
		Listnode *	lnp3 = lnp1;

		lnp1 = lnp1->next;
		if (arp == 0)
			continue;

		lnp2 = arp->ar_members.head;
		while (lnp2) {
			Ar_mem *	amp = lnp2->data;
			Listnode *	lnp4 = lnp2;

			lnp2 = lnp2->next;
			if (amp == 0)
				continue;

			(void) free(amp);
			(void) free(lnp4);
		}

		(void) elf_end(arp->ar_elf);
		(void) free(arp);
		(void) free(lnp3);
	}
	Ar_list.head = Ar_list.tail = 0;


	/*
	 * Make sure we are back in dynamic mode.
	 */
	Bflag_dynamic = TRUE;

	for (LIST_TRAVERSE(&sodepended_list, lnp1, sfl)) {
		/*
		 * If current element embeds a "/", then it's to be taken
		 * "as is", with no searching involved.
		 */
		for (str = sfl->sfl_soname; *str; str++)
			if (*str == '/')
				break;
		if (*str) {
			fd = open((str = sfl->sfl_soname), O_RDONLY);
			goto out;
		}

		/*
		 * Have to search for the `sofile' name in standard library
		 * places.  The "standard search" may be augmented by the
		 * "local rules" provided by the shared library.  Try these
		 * directories first.
		 */
		nl = strlen(sfl->sfl_soname);
		if (sfl->sfl_rpath != NULL) {
			if ((str = strtok(sfl->sfl_rpath, ":")) != NULL) {
				do {
					if ((dl = strlen(str)) == 0) {
						str = ".";
						dl = 1;
					}
					if ((dl + nl + 1) > FILENAME_MAX) {
						lderror(ERR_FATAL, Errmsg_ptol,
							str, sfl->sfl_soname);
					}
					(void) strcpy(pathname, str);
					(void) strcat(pathname, "/");
					(void) strcat(pathname,
					    sfl->sfl_soname);
					DBG_CALL((DBG_LIBS_1, sfl, pathname));
					if ((fd = open(str = pathname,
					    O_RDONLY)) != -1)
						goto out;
				} while ((str = strtok(NULL, ":")) != NULL);
			}
		}

		/*
		 * Otherwise try the standard library search directories.
		 */
		for (LIST_TRAVERSE(&libdir_list, lnp2, str)) {
			if ((dl = strlen(str)) == 0) {
				str = ".";
				dl = 1;
			}
			if ((dl + nl + 1) > FILENAME_MAX) {
				lderror(ERR_FATAL, Errmsg_ptol, str,
				    sfl->sfl_soname);
			}
			(void) strcpy(pathname, str);
			(void) strcat(pathname, "/");
			(void) strcat(pathname, sfl->sfl_soname);
			DBG_CALL((DBG_LIBS_1, sfl, pathname));
			if ((fd = open(str = pathname, O_RDONLY)) != -1)
				goto out;
		}
out:
		if (fd == -1) {
			lderror(ERR_WARNING, Errmsg_rfnf,
				sfl->sfl_soname, sfl->sfl_rfile);
		} else {
			Elf *	elf;
			char *	buffer;

			buffer = (char *)mymalloc(dl + nl + 1);
			(void) strcpy(buffer, pathname);
			if ((elf = elf_begin(fd, ELF_C_READ, NULL)) == NULL)
				lderror(ERR_ELF, Errmsg_ebgn, sfl->sfl_soname);

			if (_error = process_ifl(&buffer[0], &buffer[dl + 1],
			    fd, elf, IFL_IMPLICIT, ofl))
				error = _error;
#ifdef NSE
			nse_depinfo_ld_add(pathname);
			nse_makestate_ld_add(pathname);
#endif
			(void) close(fd);
		}
	}
	return (error);
}
