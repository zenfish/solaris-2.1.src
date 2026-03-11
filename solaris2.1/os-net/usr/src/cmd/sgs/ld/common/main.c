/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)main.c	1.15	92/08/26 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * ld -- link/editor main program
 */
#include	"paths.h"
#include	"globals.h"
#include	"debug.h"

static CONST char
	* Errmsg_fper = "File processing errors.  No output written to %s",
	* Errmsg_liod = "libelf is out of date";

static Ofl_desc Ofl;			/* Make sure ofl is zero */

/*
 * The main program
 */
void
#ifdef	__STDC__
main(int argc, char ** argv)
#else
main(argc, argv)
	int	argc;
	char **	argv;
#endif
{
	char *		ld_options;	/* LD_OPTIONS environment string */
	Ofl_desc *	ofl = &Ofl;	/* Output file descriptor */

	init_signals(ofl);
	ofl->ofl_libver = EV_CURRENT;
	if (elf_version(EV_CURRENT) == EV_NONE)
		lderror(ERR_ELF, Errmsg_liod);

	/*
	 * Check the LD_OPTIONS environment variable, and if present prepend
	 * the arguments specified to the command line argument list.
	 */
	if ((ld_options = getenv("LD_OPTIONS")) != NULL)
		prepend_argv(ld_options, &argc, &argv);

	/*
	 * Allocate the internal symbol array.
	 */
	Ldsym_bkt = (List *)mycalloc(sizeof (List) * SYM_NBKTS);

	/*
	 * Argument pass one.  Get all the input flags (skip any files) and
	 * check for consistancy.  After this point any map file processing
	 * would have been completed and the entrance criteria and segment
	 * descriptor lists will be complete.
	 */
	process_flags(ofl, argc, argv);
	check_flags(ofl, argc);

	if (ofl->ofl_name == NULL)		/* If the user didn't supply */
		ofl->ofl_name = "a.out";	/*	an output file name, */
	if (ofl->ofl_libpath == NULL)		/* 	or a library path, */
		ofl->ofl_libpath = LIBPATH;	/*	supply defaults. */

	DBG_CALL((DBG_ECR_1, &ecrit_list, dmode));
	DBG_CALL((DBG_SEG_3, &seg_list, FALSE));

	/*
	 * Argument pass two.  Input all libraries and objects.
	 */
	lib_setup(ofl);
	if (process_files(ofl, argc, argv) > ERR_WARNING)
		lderror(ERR_FATAL, Errmsg_fper, ofl->ofl_name);

	/*
	 * Generate any necessary symbols, and once all symbol processing is
	 * complete see if any undefined references still remain.
	 */
	if (ofl->ofl_etype != ET_REL) {
		DBG_CALL((DBG_SYMS_4));
		(void) sym_add_specsym(Etext_sym, Etext_usym);
		(void) sym_add_specsym(Edata_sym, Edata_usym);
		(void) sym_add_specsym(End_sym, End_usym);
		(void) sym_add_specsym(Dyn_sym, Dyn_usym);

		if (sym_find(Got_usym, SYM_NOHASH))
			(void) sym_add_specsym(Got_sym, Got_usym);
	}

	sym_validate(ofl);

	/*
	 * Generate any special sections.
	 */
	if (Qflag == SET_TRUE)
		make_comment(ofl);
	if (ofl->ofl_etype == ET_EXEC)
		make_interp(ofl);

	count_relentries(ofl);

	/*
	 * The following sections are built last and the order is important
	 * (because the addition of a section adds a new symbol there is
	 * a chicken and egg problem of maintaining the appropriate counts.
	 * By maintaining a known order the individual routines can
	 * compensate for later, known, additions.
	 */
	if (dmode) {
		make_dynamic(ofl);
		make_dynstr(ofl);
		make_hash(ofl);
		make_dynsym(ofl);
	}
	if (!sflag || rflag) {
		make_strtab(ofl);
		make_symtab(ofl);
	}

	make_shstrtab(ofl);


	open_outfile(ofl);
	update_outfile(ofl);
	if (mflag)
		ldmap_out();

	sym_update(ofl);

	if (!rflag)
		build_ophdr(ofl);
	if (!sflag || rflag)
		build_osymtab(ofl);
	if (dmode) {
		build_odynsym(ofl);
		build_odynamic(ofl);
	}
	if ((ofl->ofl_ehdr->e_shstrndx =
	    elf_ndxscn(ofl->ofl_isshstrtab->is_osdesc->os_scn)) == SHN_UNDEF)
		lderror(ERR_ELF, Errmsg_exsc, ofl->ofl_name);

	remap_outfile(ofl);
	reloc_process(ofl);

	if (elf_update(ofl->ofl_elf, ELF_C_WRITE) == -1)
		lderror(ERR_ELF, Errmsg_eupd, ofl->ofl_name);

#ifdef NSE
	nse_depinfo_ld_done();
	nse_makestate_ld_done();
#endif
	exit(EXIT_SUCCESS);
	/* NOTREACHED */
}
