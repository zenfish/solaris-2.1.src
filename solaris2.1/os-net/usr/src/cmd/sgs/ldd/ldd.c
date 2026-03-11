/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)ldd.c	1.4	92/07/14 SMI"

/*
 * Print the list of shared objects required by a dynamic executable or shared
 * library.
 *
 * usage is: ldd [-d | -r] file(s)
 *
 * ldd opens the file and verifies the information in the elf header.
 * If the file is a dynamic executable, we set up some environment variables
 * and exec(2) the file.  If the file is a shared object, we preload the
 * file with a dynamic executable stub. The dynamic linker (ld.so.1) actually
 * provides the diagnostic output, according to the environment variables set.
 *
 * If neither -d nor -r is specified, we set only LD_TRACE_LOADED_OBJECTS.
 * The dynamic linker will print the pathnames of all dynamic objects it
 * loads, and then exit.
 *
 * If -d or -r is specified, we also set LD_WARN=1; the dynamic linker will
 * perform its normal relocations and issue warning messages for unresolved
 * references. It will then exit.
 * If -r is specified, we set LD_BIND_NOW=1, so that the dynamic linker
 * will perform all relocations, otherwise (under -d) the dynamic linker
 * will not perform PLT (function) type relocations.
 */

#include	<fcntl.h>
#include	<stdio.h>
#include	<string.h>
#include	<libelf.h>
#include	<stdlib.h>
#include	<unistd.h>
#include	<wait.h>
#include	"machdep.h"
#include	"a.out.h"

extern int	opterr, optind;

static int	elf_check();
static int	aout_check();
static int	run();

static const char
	* Errmsg_usag = "usage: %s [-d | -r] file(s)\n",
	* Errmsg_cate = "%s: can't add to environment, putenv(3C) failed\n",
	* Errmsg_fnds = "%s: %s: file is not a dynamic executable or "
			"shared object\n",
	* Errmsg_uouf =	"%s: %s: unsupported or unknown file type\n",
	* Errmsg_efai =	"%s: %s: execution failed ",
	* Lddstub =	"/usr/lib/lddstub";

/*
 * The following size definitions provide for allocating space for the string,
 * or the string position at which any modifications to the variable will occur.
 */
#define	LD_PRELOAD_SIZE		11
#define	LD_TRACE_SIZE		25
#define	LD_BIND_SIZE		13
#define	LD_WARN_SIZE		9

static const char
	* preload =	"LD_PRELOAD=";

static char
	* bind =	"LD_BIND_NOW= ",
	* trace =	"LD_TRACE_LOADED_OBJECTS= ",
	* warn =	"LD_WARN= ";


main(int argc, char ** argv)
{
	char *	cname = argv[0];
	char *	fname;

	Elf *	elf;
	int	dflag = 0;
	int	rflag = 0;
	int	error = 0;
	int	nfile;
	int	var;

	/*
	 * verify command line syntax and process arguments
	 */
	opterr = 0;				/* disable getopt error mesg */
	while ((var = getopt(argc, argv, "dr")) != EOF) {
		switch (var) {
		case 'd' :			/* perform data relocations */
			dflag = 1;
			if (rflag)
				error++;
			break;
		case 'r' :			/* perform all relocations */
			rflag = 1;
			if (dflag)
				error++;
			break;
		default :
			error++;
			break;
		}
		if (error)
			break;
	}
	if (error) {
		(void) fprintf(stderr, Errmsg_usag, cname);
		exit (1);
	}

	/*
	 * Set the appropriate relocation environment variables (Note unsetting
	 * the environemnt variables is done just in case the user already
	 * has these in their environment ... sort of thing the test folks
	 * would do :-)
	 */
	warn[LD_WARN_SIZE - 1] = (dflag || rflag) ? '1' : '\0';
	bind[LD_BIND_SIZE - 1] = (rflag) ? '1' : '\0';

	if ((putenv(warn) != 0) || (putenv(bind) != 0)) {
		(void) fprintf(stderr, Errmsg_cate, cname);
		exit (1);
	}

	/*
	 * coordinate libelf's version information
	 */
	if (elf_version(EV_CURRENT) == EV_NONE) {
		(void) fprintf(stderr, "%s: libelf is out of date", cname);
		exit (1);
	}

	/*
	 * Loop through remaining arguments.  Note that from here on there
	 * are no exit conditions so that we can process a list of files,
	 * any error condition is retained for a final exit status.
	 */
	nfile = argc - optind;
	for (; optind < argc; optind++) {
		fname = argv[optind];
		/*
		 * Open file (do this before checking access so that we can
		 * provide the user with better diagnostics).
		 */
		if ((var = open(fname, O_RDONLY)) == -1) {
			(void) fprintf(stderr, "%s: ", cname);
			perror(fname);
			error = 1;
			continue;
		}

		/*
		 * Check that the file is executable (dynamic objects must be
		 * executable to be exec'ed, shared objects need not be, but
		 * by convention should be executable).
		 */
		if (access(fname, X_OK) != 0) {
			(void) fprintf(stderr, "%s: %s: is not executable\n",
				cname, fname);
			(void) close(var);
			error = 1;
			continue;
		}

		/*
		 * Get the files elf descriptor and process it as an elf or
		 * a.out (4.x) file.
		 */
		elf = elf_begin(var, ELF_C_READ, (Elf *)0);
		switch (elf_kind(elf)) {
		case ELF_K_AR :
			(void) fprintf(stderr, Errmsg_fnds, cname, fname);
			error = 1;
			break;
		case ELF_K_COFF:
			(void) fprintf(stderr, Errmsg_uouf, cname, fname);
			error = 1;
			break;
		case ELF_K_ELF:
			if (elf_check(nfile, fname, cname, elf) != NULL)
				error = 1;
			break;
		default:
			/*
			 * This is either an unknown file or an aout format
			 */
			if (aout_check(nfile, fname, cname, var) != NULL)
				error = 1;
			break;
		}
		(void) elf_end(elf);
		(void) close(var);
	}
	return (error);
}

static int
elf_check(int nfile, char * fname, char * cname, Elf * elf)
{
	Elf32_Ehdr *	ehdr;
	Elf32_Phdr *	phdr;
	int		dynamic, cnt;

	/*
	 * verify information in file header
	 */
	if ((ehdr = elf32_getehdr(elf)) == (Elf32_Ehdr *)0) {
		(void) fprintf(stderr, "%s: %s: can't read ELF header\n",
			cname, fname);
		return (1);
	}

	/*
	 * check class and encoding
	 */
	if (ehdr->e_ident[EI_CLASS] != M_CLASS ||
	    ehdr->e_ident[EI_DATA] != M_DATA) {
		(void) fprintf(stderr, "%s: %s: has wrong class or data "
			"encoding\n", cname, fname);
		return (1);
	}

	/*
	 * check type
	 */
	if ((ehdr->e_type != ET_EXEC) && (ehdr->e_type != ET_DYN)) {
		(void) fprintf(stderr, "%s: %s: bad magic number\n",
			cname, fname);
		return (1);
	}
	if (ehdr->e_machine != M_MACH) {
		(void) fprintf(stderr, "%s: %s: wrong machine type\n",
			cname, fname);
		return (1);
	}

	/*
	 * read program header and check for dynamic section
	 */
	if ((phdr = elf32_getphdr(elf)) == (Elf32_Phdr *)0) {
		(void) fprintf(stderr, "%s: %s: can't read program header\n",
			cname, fname);
		return (1);
	}

	for (dynamic = 0, cnt = 0; cnt < (int)ehdr->e_phnum; cnt++) {
		if (phdr->p_type == PT_DYNAMIC) {
			dynamic = 1;
			break;
		}
		phdr = (Elf32_Phdr *)((unsigned long)phdr + ehdr->e_phentsize);
	}
	if (!dynamic) {
		(void) fprintf(stderr, Errmsg_fnds, cname, fname);
		return (1);
	}

	/*
	 * Run the required program.
	 */
	if (ehdr->e_type == ET_DYN)
		return (run(nfile, cname, fname, (char *)Lddstub));
	else
		return (run(nfile, cname, fname, fname));
}

static int
aout_check(int nfile, char * fname, char * cname, int fd)
{
	struct exec	aout;

	if (lseek(fd, 0, SEEK_SET) != 0) {
		(void) fprintf(stderr, "%s: %s: can't lseek\n", cname, fname);
		return (1);
	}
	if (read(fd, (char *)&aout, sizeof (struct exec)) !=
	    sizeof (struct exec)) {
		(void) fprintf(stderr, "%s: \n", cname);
		perror(fname);
		return (1);
	}
	if (aout.a_machtype != M_SPARC) {
		(void) fprintf(stderr, Errmsg_uouf, cname, fname);
		return (1);
	}
	if (N_BADMAG(aout) || !aout.a_dynamic) {
		(void) fprintf(stderr, Errmsg_fnds, cname, fname);
		return (1);
	}

	/*
	 * Run the required program.
	 */
	if ((aout.a_magic == ZMAGIC) && (aout.a_entry <= sizeof (struct exec)))
		return (run(nfile, cname, fname, (char *)Lddstub));
	else
		return (run(nfile, cname, fname, fname));
}


/*
 * Run the required program, setting the preload and trace environment
 * variables accordingly.
 */
static int
run(int nfile, char * cname, char * fname, char * ename)
{
	char *		str;
	char		ndx;
	int		pid, status;
	const char *	format = "%s./%s";

	if (fname != ename) {
		for (str = fname; *str; str++)
			if (*str == '/') {
				format = (const char *)"%s%s";
				break;
		}
		str = (char *)malloc(strlen(fname) + LD_PRELOAD_SIZE + 3);
		(void) sprintf(str, format, preload, fname);
		ndx = '2';

		if (putenv(str) != 0) {
			(void) fprintf(stderr, Errmsg_cate, cname);
			return (1);
		}
	} else
		ndx = '1';

	trace[LD_TRACE_SIZE - 1] = ndx;
	if (putenv(trace) != 0) {
		(void) fprintf(stderr, Errmsg_cate, cname);
		return (1);
	}

	if ((pid = fork()) == -1) {
		(void) fprintf(stderr, "%s: ", cname);
		perror(fname);
		return (1);
	}

	if (pid) {				/* parent */
		while (wait(&status) != pid)
			;
		if (WIFSIGNALED(status)) {
			(void) fprintf(stderr, Errmsg_efai, cname, fname);
			(void) fprintf(stderr, "due to signal %d %s\n",
				(WSIGMASK & status), ((status & WCOREFLG) ?
				(const char *)"(core dumped)" : ""));
			status = 1;
		} else if (WHIBYTE(status)) {
			(void) fprintf(stderr, Errmsg_efai, cname, fname);
			(void) fprintf(stderr, "with exit status %d\n",
				WHIBYTE(status));
			status = 1;
		}
	} else {				/* child */
		if (nfile > 1)
			(void) printf("%s:\n", fname);
		(void) fflush(stdout);
		if ((execl(ename, ename, (char *)0)) == -1) {
			(void) fprintf(stderr, Errmsg_efai, cname, fname);
			perror(ename);
			_exit(0);
			/* NOTREACHED */
		}
	}

	/*
	 * If there is more than one filename to process make sure the
	 * preload environment variable is unset.
	 */
	if ((nfile > 1) && (fname != ename)) {
		str[LD_PRELOAD_SIZE] = '\0';
		if (putenv(str) != 0) {
			(void) fprintf(stderr, Errmsg_cate, cname);
			return (1);
		}
		free(str);
	}
	return (status);
}
