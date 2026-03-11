/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)libs.c 1.5 91/01/07 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * Library processing
 */

#include	<stdio.h>
#ifdef	__STDC__
#include	<unistd.h>
#endif
#include	<fcntl.h>
#include	<string.h>
#include	<memory.h>
#include	"paths.h"
#include	"globals.h"
#include	"debug.h"

static Listnode *	dirlist_insert;	/* insert place for -L libraries */

/*
 * function to handle -YL and -YU substitutions in LIBPATH
 */
static char *
#ifdef	__STDC__
compat_YL_YU(Ofl_desc * ofl, char * path, int index)
#else
compat_YL_YU(ofl, path, index)
	Ofl_desc *	ofl;
	char *		path;
	int		index;
#endif
{
	/*
	 * User supplied "-YL,libdir", this is the pathname that corresponds
	 * for compatibility to -YL (as defined in sgs/include/sgs.h)
	 */
	if (ofl->ofl_Llibdir && index == YLDIR)
		return (ofl->ofl_Llibdir);

	/*
	 * User supplied "-YU,libdir", this is the pathname that corresponds
	 * for compatibility to -YU (as defined in sgs/include/sgs.h)
	 */
	if (ofl->ofl_Ulibdir && index == YUDIR)
		return (ofl->ofl_Ulibdir);
	return (path);
}

static char *
#ifdef	__STDC__
process_lib_path(Ofl_desc * ofl, char * pathlib, Boolean subsflag)
#else
process_lib_path(ofl, pathlib, subsflag)
	Ofl_desc *	ofl;
	char *		pathlib;
	Boolean		subsflag;
#endif
{
	int	i;
	char *	cp;
	Boolean	seenflg = FALSE;

	for (i = YLDIR; i; i++) {
		cp = strpbrk(pathlib, ";:");
		if (cp == NULL) {
			if (*pathlib == '\0') {
				if (seenflg)
				    list_append(&libdir_list, subsflag ?
					compat_YL_YU(ofl, ".", i) : ".");
			} else
				list_append(&libdir_list, subsflag ?
				    compat_YL_YU(ofl, pathlib, i) : pathlib);
			return (cp);
		}

		if (*cp == ':') {
			if (cp == pathlib)
				list_append(&libdir_list, subsflag ?
					compat_YL_YU(ofl, ".", i) : ".");
			else
				list_append(&libdir_list, subsflag ?
				    compat_YL_YU(ofl, pathlib, i) : pathlib);
			*cp = '\0';
			pathlib = cp + 1;
			seenflg = TRUE;
			continue;
		}

		/* case ";" */

		if (cp != pathlib)
			list_append(&libdir_list, subsflag ?
				compat_YL_YU(ofl, pathlib, i) : pathlib);
		else {
			if (seenflg)
				list_append(&libdir_list, subsflag ?
					compat_YL_YU(ofl, ".", i) : ".");
		}
		return (cp);
	}
	/* NOTREACHED */
}

/*
 * adds the indicated path to those to be searched for libraries.
 */
void
add_libdir(pathlib)
	CONST char	*pathlib;	/* the library path to add */
{
	if (dirlist_insert == NULL) {
		(void) list_prepend(&libdir_list, pathlib);
		dirlist_insert = libdir_list.head;
	} else
		dirlist_insert = list_insert(dirlist_insert, pathlib);

	/*
	 * As -l and -L options can be interspersed, print the library
	 * search paths each time a new path is added.
	 */
	DBG_CALL((DBG_LIBS_6, &libdir_list));
}

/*
 * takes the abbreviated name of a library file and searches for the library
 * in the paths specified in libdir_list; if dmode is TRUE and Bflag_dynamic
 * is also true, first look for a file with full name: path/libfoo.so;
 * then [or else] look for a file with name: path/libfoo.a.
 * If no such file is found, it's a fatal error, otherwise process the file
 * appropriately depending on its type.
 */
Error
#ifdef	__STDC__
find_library(CONST char * name, Ofl_desc * ofl)
#else
find_library(name, ofl)
	CONST char *	name;		/* name to search for */
	Ofl_desc *	ofl;
#endif
{
	Listnode *	lnp;		/* temp ptr to node */
	char *		str;		/* data for this list ptr */
	int		dl, nl, fd = -1;
	char		pathname[FILENAME_MAX];
	char		libname[FILENAME_MAX];
	Error		error;

	/*
	 * create the library name from the supplied abbreviated name  (the
	 * worst case name would result in "./lib{very-long-name}.so\0")
	 */
	if ((nl = strlen(name)) > (FILENAME_MAX - 9))
		lderror(ERR_FATAL, "lib%s: library name too long", name);
	(void) strcpy(libname, "/lib");
	(void) strcat(libname, name);

	/* search path list for file */
	for (LIST_TRAVERSE(&libdir_list, lnp, str)) {
		dl = strlen(str);
		if (!dl)
			dl = 1;
		if ((dl + nl + 9) > FILENAME_MAX)
			lderror(ERR_FATAL,
			    "`%s/lib%s' pathname too long", str, name);
		if (str == (char *)0) {
			/* null pathname == current directory */
			pathname[0] = '.';
			pathname[1] = '\0';
		} else
			(void) strcpy(pathname, str);

		if (dmode == TRUE && Bflag_dynamic == TRUE) {
			(void) strcat(pathname, libname);
			(void) strcat(pathname, ".so");

			DBG_CALL((DBG_LIBS_2, name, pathname));
			if ((fd = open(pathname, O_RDONLY)) != -1)
				break;
		}
		(void) strcpy((pathname + dl), libname);
		(void) strcat(pathname, ".a");

		DBG_CALL((DBG_LIBS_2, name, pathname));
		if ((fd = open(pathname, O_RDONLY)) != -1)
			break;
	}
	if (fd == -1) {
		lderror(ERR_FATAL, "library -l%s: not found", name);
	} else {
		Elf *	elf;
		char *	buffer;

		buffer = (char *)mymalloc(strlen(pathname) + 1);
		(void) strcpy(buffer, pathname);
		if ((elf = elf_begin(fd, ELF_C_READ, NULL)) == NULL)
			lderror(ERR_ELF, Errmsg_ebgn, &buffer[dl + 1]);
		error = process_ifl(&buffer[0], &buffer[dl + 1], fd, elf,
			IFL_EXPLICIT, ofl);
#ifdef NSE
		nse_depinfo_ld_add(pathname);
		nse_makestate_ld_add(pathname);
#endif
		(void) close(fd);
	}
	return (error);
}

/*
 * Inspect the LD_LIBRARY_PATH variable (if the -i options has not been
 * specified), and set up the directory list from which to search for
 * libraries.  From the man page:
 *
 *	LD_LIBRARY_PATH=dirlist1;dirlist2
 * and
 *	ld ... -Lpath1 ... -Lpathn ...
 *
 * results in a search order of:
 *
 *	dirlist1 path1 ... pathn dirlist2 LIBPATH
 *
 * If LD_LIBRARY_PATH has no `;' specified, the pathname(s) supplied are
 * all taken as dirlist2.
 */
void
#ifdef	__STDC__
lib_setup(Ofl_desc * ofl)
#else
lib_setup(ofl)
	Ofl_desc *	ofl;
#endif
{
	char *	ld_lib_path;		/* the LD_LIBRARY_PATH variable */
	char *	cp;

	if (!iflag && ((cp = getenv("LD_LIBRARY_PATH")) != NULL)) {
		ld_lib_path = (char *)mymalloc(strlen(cp) + 1);
		(void) strcpy(ld_lib_path, cp);
		DBG_CALL((DBG_LIBS_3, ld_lib_path));

		/*
		 * Process the first path string (anything up to a null or
		 * a `;');
		 */
		ld_lib_path = process_lib_path(ofl, ld_lib_path, FALSE);

		/*
		 * If a `;' was seen then initialize the insert flag to the
		 * tail of this list.  This is where any -L paths will be
		 * added (otherise -L paths are prepended to this list).
		 * Continue to process the remaining path string.
		 */
		if (ld_lib_path) {
			dirlist_insert = libdir_list.tail;
			*ld_lib_path = '\0';
			if (process_lib_path(ofl, ++ld_lib_path, FALSE))
				lderror(ERR_WARNING,
					"LD_LIBRARY_PATH malformed");
		}
	}
	/*
	 * Add the default LIBPATH or any -YP supplied path.
	 */
	DBG_CALL((DBG_LIBS_4, ofl->ofl_libpath));
	if (process_lib_path(ofl, ofl->ofl_libpath, TRUE))
		lderror(ERR_FATAL, "-YP library path malformed");

	DBG_CALL((DBG_LIBS_5, &libdir_list));
}


/*
 * Because a tentative symbol may cause the extraction of an archive member,
 * make sure that the potential member is really required.  If the archive
 * member has a defined data symbol it will be extracted, if it simply
 * contains another tentative definition, or a defined function symbol,
 * then it will not be used.
 */
static
#ifdef	__STDC__
process_member(Ar_mem * amp, CONST char * name)
#else
process_member(amp, name)
	Ar_mem *	amp;
	CONST char *	name;
#endif
{
	Sym *		syms;
	int		symn, cnt = 0;
	char *		strs;

	/*
	 * Find the first symbol table in the archive member, obtain its
	 * data buffer and determine the number of global symbols (Note,
	 * there must be a symbol table present otherwise the archive would
	 * never have been able to generate its own symbol entry for this
	 * member).
	 */
	if (!(amp->am_flags & FLG_ARTENTCHK)) {
		Elf_Scn *	scn = NULL;
		Shdr *		shdr;
		Elf_Data *	data;

		while (scn = elf_nextscn(amp->am_elf, scn)) {
			if ((shdr = elf_getshdr(scn)) == NULL)
				lderror(ERR_ELF, Errmsg_egsh, amp->am_path);

			if ((shdr->sh_type == SHT_SYMTAB) ||
			    (shdr->sh_type == SHT_DYNSYM))
				break;
		}
		if ((data = elf_getdata(scn, NULL)) == NULL)
			lderror(ERR_ELF, Errmsg_egdt, amp->am_path);

		syms = (Sym *)data->d_buf;
		syms += shdr->sh_info;
		symn = shdr->sh_size / shdr->sh_entsize;
		symn -= shdr->sh_info;


		/*
		 * Get the data for the associated string table.
		 */
		if ((scn = elf_getscn(amp->am_elf, shdr->sh_link)) == NULL)
			lderror(ERR_ELF, Errmsg_egsc, amp->am_path);
		if ((data = elf_getdata(scn, NULL)) == NULL)
			lderror(ERR_ELF, Errmsg_egdt, amp->am_path);

		strs = data->d_buf;

		/*
		 * Initialize the archive member structure  in case we have to
		 * come through here again.
		 */
		amp->am_syms = syms;
		amp->am_strs = strs;
		amp->am_symn = symn;
		amp->am_flags |= FLG_ARTENTCHK;
	} else {
		syms = amp->am_syms;
		strs = amp->am_strs;
		symn = amp->am_symn;
	}

	/*
	 * Loop through the symbol table entries looking for a match.
	 * If the symbol is defined then this member should be extracted.
	 */
	while (cnt < symn) {
		int		shndx = syms->st_shndx;
		unsigned char	type = ELF_ST_TYPE(syms->st_info);

		if ((shndx != SHN_ABS) && (shndx != SHN_COMMON) &&
		    (shndx != SHN_UNDEF) && (type != STT_FUNC) &&
		    (strcmp(strs + syms->st_name, name) == NULL))
			return (0);

		syms++;
		cnt++;
	}
	return (1);
}

/*
 * Create an archive descriptor.  By maintining a list of archives any duplicate
 * occurances of the same archive specified by the user can pick off where the
 * last processing finished.
 */
static Ar_desc *
ar_setup(const char * name, Elf * elf)
{
	Ar_desc *	arp;

	arp = (Ar_desc *)mymalloc(sizeof (Ar_desc));
	arp->ar_name = name;
	arp->ar_elf = elf;
	arp->ar_members.head = 0;
	arp->ar_members.tail = 0;

	list_append(&Ar_list, arp);
	return (arp);
}

/*
 * Create an archive member descriptor.  Any references to archive members are
 * first checked to see if they have already been processed by comparing the
 * offset of the member.  Members may be partialy processed in that the member
 * may be analyzed, but found not to supply a non-tentative symbol. In this case
 * the elf structures are maintained in case another pass through the library
 * causes the same member to be inspected.  After processing the complete
 * archive, any unused members are freed.
 */
static Ar_mem *
armem_enter(Ar_desc * arp, size_t offset, Elf * elf, char * path)
{
	Ar_mem *	amp;

	amp = (Ar_mem *)mymalloc(sizeof (Ar_mem));
	amp->am_offset = offset;
	amp->am_elf = elf;
	amp->am_path = path;
	amp->am_flags = FLG_ARINITIAL;
	list_append(&arp->ar_members, amp);
	return (amp);
}

static Ar_mem *
armem_find(Ar_desc * arp, size_t offset)
{
	Listnode *	lnp;
	Ar_mem *	amp;

	for (LIST_TRAVERSE(&arp->ar_members, lnp, amp)) {
		if (amp->am_offset == offset)
			return (amp);
	}
	return ((Ar_mem *)NULL);
}


static CONST char
	* Errmsg_eula = "file %s: unable to locate archive symbol table",
	* Errmsg_eulm = "file %s: unable to locate archive member;\n"
			"\toffset=%x, symbol[%d]=%s";


/*
 * Read in the archive's symbol table; for each symbol in the table check
 * whether that symbol satisifies an unresolved, or tentative reference in
 * ld's internal symbol table; if so, the corresponding object from the
 * archive is processed.  The archive symbol table is searched until we go
 * through a complete pass without satisifying any unresolved symbols
 */
Error
#ifdef	__STDC__
process_archive(CONST char * name, int fd, Elf * elf, Ofl_desc * ofl)
#else
process_archive(name, fd, elf, ofl)
	CONST char *	name;
	int		fd;
	Elf *		elf;
	Ofl_desc *	ofl;
#endif
{
	Ar_desc *	arp;
	Elf_Arsym *	arsym;
	Elf_Arhdr *	arhdr;
	Elf *		arelf;
	Ldsym *		lsp;
	char *		arname, * arpath;
	int		found_one = 0;
	Error		_error, error = 0;
	int		ndx;
	Listnode *	lnp;

	/*
	 * Determine if we have already processed this file, and if not
	 * establish an archive descriptor.
	 */
	for (LIST_TRAVERSE(&Ar_list, lnp, arp))
		if (strcmp(name, arp->ar_name) == 0) {
			found_one++;
			break;
		}
	if (!found_one) {
		arp = ar_setup(name, elf);

		/*
		 * Get the archive symbol table.  If this fails see if the file
		 * is really an elf archive so that we can provide a more
		 * meaningful error message.
		 */
		if ((arp->ar_start = elf_getarsym(elf, (size_t *)0)) == 0) {
			(void) elf_rand(elf, 0);
			if (((arelf = elf_begin(fd, ELF_C_READ, elf)) != 0) &&
			    (elf_kind(arelf) != ELF_K_ELF))
				lderror(ERR_FATAL, Errmsg_ufte, name);
			else
				lderror(ERR_ELF, Errmsg_eula, name);
		}
	} else {
		/*
		 * If we've previously processed this file we'll use the
		 * original elf structures.
		 */
		(void) elf_end(elf);
		found_one = 0;
	}

	/*
	 * Loop through archive symbol table until we make a complete pass
	 * without satisfying an unresolved reference.  For each archive
	 * symbol, see if there is a symbol with the same name in ld's
	 * symbol table.  If so, and if that symbol is still unresolved or
	 * tentative, process the corresponding archive member.
	 */
	do {
		DBG_CALL((DBG_OBJ_2, name, found_one));
		DBG_CALL((DBG_SYMS_1, name, found_one));

		ndx = 1;
		found_one = 0;
		for (arsym = arp->ar_start; arsym->as_name; ++arsym, ndx++) {
			Ar_mem *	amp;

			lsp = sym_find(arsym->as_name, arsym->as_hash);

			/*
			 * If the symbol is undefined or tentative, and is
			 * not weak, this archive member is a candidate for
			 * extraction.
			 */
			if ((lsp == 0) ||
			    ((lsp->ls_sym->st_shndx != SHN_UNDEF) &&
			    (lsp->ls_sym->st_shndx != SHN_COMMON)) ||
			    ELF_ST_BIND(lsp->ls_sym->st_info) != STB_GLOBAL) {
				DBG_CALL((DBG_SYMS_2, ndx, arsym));
				continue;
			}

			/*
			 * Determine if we have already extracted this member.
			 * Because tentative symbols can cause archive
			 * extraction, we could get in a loop trying to extract
			 * a member we've already processed.
			 */
			if ((amp = armem_find(arp, arsym->as_off)) != 0) {
				if (amp->am_flags & FLG_AREXTRACT) {
					DBG_CALL((DBG_SYMS_2, ndx, arsym));
					continue;
				}
				arelf = amp->am_elf;
				arpath = amp->am_path;

			} else {
				/*
				 * Process this new member.
				 */
				if (elf_rand(arp->ar_elf, arsym->as_off) !=
				    arsym->as_off)
					lderror(ERR_ELF, Errmsg_eulm, name,
					    arsym->as_off, ndx, arsym->as_name);

				if ((arelf = elf_begin(fd, ELF_C_READ,
				    arp->ar_elf)) == NULL)
					lderror(ERR_ELF, Errmsg_ebgn, name);

				/*
				 * Construct the member filename.
				 */
				if ((arhdr = elf_getarhdr(arelf)) == NULL)
					lderror(ERR_ELF, Errmsg_eahd, name);
				arname = arhdr->ar_name;

				/*
				 * Construct the members full pathname
				 */
				arpath = (char *)mymalloc(strlen(name) +
					strlen(arname) + 3);
				(void) sprintf(arpath, "%s(%s)", name, arname);

				/*
				 * Append member to members list to allow for
				 * possible future processing.
				 */
				amp = armem_enter(arp, arsym->as_off, arelf,
					arpath);
			}

			/*
			 * If the symbol for which this archive member is
			 * being processed is a tentative symbol, then this
			 * member must be verified to insure that it is
			 * going to provided a symbol definition that will
			 * override the tentative symbol.
			 */
			if (lsp->ls_sym->st_shndx == SHN_COMMON) {
				if (process_member(amp, arsym->as_name))  {
					DBG_CALL((DBG_SYMS_2, ndx, arsym));
					continue;
				}
			}

			/*
			 * Process the archive member.  Retain any error
			 * for return to the caller.  Regardless of error, mark
			 * the member as processed so that we don't attempt to
			 * inspect it again.
			 */
			DBG_CALL((DBG_SYMS_3, ndx, arsym, arname));
			if (_error = process_ifl(arpath, NULL, fd, arelf,
			    (IFL_EXPLICIT | IFL_FROMAR), ofl))
				error = _error;
			else
				found_one++;

			amp->am_flags = FLG_AREXTRACT;
			DBG_CALL((DBG_UTIL_1));
		}
	} while (found_one);


	/*
	 * Now that we've done processing the archive, free up any members that
	 * had been processed but were not really needed.  Note: it's possible
	 * that this library will be encountered again as part of the link line,
	 * and thus we may need to reprocess some of these elements we are about
	 * to free.  However, if we wait to free the unused members after all
	 * input files have been processed we may have already consumed far too
	 * much memory.
	 */
	{
		Listnode *	tlnp, * olnp = 0;
		Ar_mem *	amp;

		lnp = arp->ar_members.head;
		while (lnp) {
			tlnp = lnp;
			amp = tlnp->data;
			lnp = lnp->next;
			if ((amp == 0) || (amp->am_flags & FLG_AREXTRACT)) {
				olnp = tlnp;
				continue;
			}

			(void) elf_end(amp->am_elf);
			(void) free(amp->am_path);
			(void) free(amp);
			if (olnp) {
				olnp->next = lnp;
				if (lnp == NULL) {
					arp->ar_members.tail = olnp;
					(void) free(tlnp);
					break;
				}
			} else {
				arp->ar_members.head = lnp;
				if (lnp == NULL) {
					arp->ar_members.tail = NULL;
					(void) free(tlnp);
					break;
				}
			}
			(void) free(tlnp);
		}
	}
	return (error);
}
