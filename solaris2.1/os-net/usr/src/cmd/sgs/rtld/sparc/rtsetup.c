/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)rtsetup.c	1.13	92/07/21 SMI"

/*
 * SPARC specific setup routine  -  relocate ld.so's symbols, setup its
 * environment, map in loadable sections of the executable.
 *
 * Takes base address ld.so was loaded at, address of ld.so's dynamic
 * structure, address of process environment pointers, address of auxiliary
 * vector and * argv[0] (process name).
 * If errors occur, send process signal - otherwise
 * return executable's entry point to the bootstrap routine.
 */
#include	<signal.h>
#include	<stdlib.h>
#include	<fcntl.h>
#include	<sys/auxv.h>
#include	<sys/elf_SPARC.h>
#include	<sys/mman.h>
#include	<sys/types.h>
#include	<link.h>
#include	<unistd.h>
#include	<string.h>
#include	<dlfcn.h>
#include	"sgs.h"
#include	"paths.h"
#include	"externs.h"
#include	"rtld.h"
#ifdef A_OUT
#include	"_a.out.h"
#endif A_OUT
#include	"profile.h"

extern int	_end;
extern int	_etext;
char **		_envp;

static const char
	* Errmsg_unft =	"%s: %s: unknown file type\n";

/*
 * Define for the executable's interpreter.
 * Usually it is ld.so.1, but for the first release of ICL binaries
 * it is libc.so.1.  We keep this information so that we don't end
 * up mapping libc twice if it is the interpreter.
 */
static Interp interp;

/* VARARGS */
unsigned long
_rt_setup(Elf32_Boot * ebp, Elf32_Dyn * ld_dyn)
{
	unsigned long	symval, off, reladdr, rend, etext, ld_base = 0;
	unsigned long	raddend, strtab, soname, entry, interp_base = 0;
	char *		p, * rtname, ** envp, ** argv, * pname = 0;
	int		flags, pagsz, phsize, phnum, i, bmode = RTLD_LAZY;
	int		aoutflag = 0;
	Elf32_Dyn *	dyn_ptr;
	Elf32_Phdr *	phdr;
	int		fd = -1;
	int		dz_fd = DZ_UNAVAIL;
	Fct *		ftp;
	auxv_t *	auxv;
	size_t		n;
	uid_t		uid = -1, euid = -1;
	gid_t		gid = -1, egid = -1;
#ifdef	A_OUT
	struct link_dynamic *aoutdyn;
#endif	A_OUT
#ifdef	PROF
	unsigned long *	hashaddr;
#endif

	/*
	 * Scan the bootstrap structure to pick up the basics.
	 */
	for (; ebp->eb_tag != EB_NULL; ebp++)
		switch (ebp->eb_tag) {
		case EB_DYNAMIC:
			aoutflag = 1;
#ifdef A_OUT
			aoutdyn = (struct link_dynamic *)ebp->eb_un.eb_val;
#endif A_OUT
			break;
		case EB_LDSO_BASE:
			ld_base = (long)ebp->eb_un.eb_val;
			break;
		case EB_ARGV:
			argv = (char **)ebp->eb_un.eb_ptr;
			pname = *argv;
			break;
		case EB_ENVP:
			envp = (char **)ebp->eb_un.eb_ptr;
			break;
		case EB_AUXV:
			auxv = (auxv_t *)ebp->eb_un.eb_ptr;
			break;
		case EB_DEVZERO:
			dz_fd = (int)ebp->eb_un.eb_val;
			break;
		case EB_PAGESIZE:
			pagsz = (int)ebp->eb_un.eb_val;
			break;
		}

	/*
	 * Search the aux. vector for the information passed by exec.
	 */
	for (; auxv->a_type != AT_NULL; auxv++) {
		switch (auxv->a_type) {
		case AT_EXECFD:
			/* this is the old exec that passes a file descriptor */
			fd = auxv->a_un.a_val;
			break;
		case AT_FLAGS:
			/* processor flags (MAU available, etc) */
			flags = auxv->a_un.a_val;
			break;
		case AT_PAGESZ:
			/* system page size */
			pagsz = auxv->a_un.a_val;
			break;
		case AT_PHDR:
			/* address of the segment table */
			phdr = (Elf32_Phdr *) auxv->a_un.a_ptr;
			break;
		case AT_PHENT:
			/* size of each segment header */
			phsize = auxv->a_un.a_val;
			break;
		case AT_PHNUM:
			/* number of program headers */
			phnum = auxv->a_un.a_val;
			break;
		case AT_BASE:
			/* interpreter base address */
			if (ld_base == 0)
				ld_base = auxv->a_un.a_val;
			interp_base = auxv->a_un.a_val;
			break;
		case AT_ENTRY:
			/* entry point for the executable */
			entry = auxv->a_un.a_val;
			break;
		case AT_SUN_UID:
			/* effective user id for the executable */
			euid = auxv->a_un.a_val;
			break;
		case AT_SUN_RUID:
			/* real user id for the executable */
			uid = auxv->a_un.a_val;
			break;
		case AT_SUN_GID:
			/* effective group id for the executable */
			egid = auxv->a_un.a_val;
			break;
		case AT_SUN_RGID:
			/* real group id for the executable */
			gid = auxv->a_un.a_val;
			break;
		}
	}

	/*
	 * Get needed info from ld.so's dynamic structure.
	 */
	/* LINTED */
	dyn_ptr = (Elf32_Dyn *)((char *)ld_dyn + ld_base);
	for (ld_dyn = dyn_ptr; ld_dyn->d_tag != DT_NULL; ld_dyn++) {
		switch (ld_dyn->d_tag) {
		case DT_RELA:
			reladdr = ld_dyn->d_un.d_ptr + ld_base;
			break;
		case DT_RELASZ:
			rend = ld_dyn->d_un.d_val;
			break;
		case DT_STRTAB:
			strtab = ld_dyn->d_un.d_ptr + ld_base;
			break;
		case DT_SONAME:
			soname = ld_dyn->d_un.d_val;
			break;
#ifdef	PROF
		case DT_HASH:
			hashaddr = (unsigned long *)(ld_dyn->d_un.d_ptr +
				ld_base);
			break;
#endif
		}
	}

	/*
	 * Relocate all symbols in ld.so.
	 */
	rend = rend + reladdr;
	while (reladdr < rend) {
		off = (unsigned long)((Elf32_Rela *)reladdr)->r_offset +
			ld_base;
		raddend = (long) (((Elf32_Rela *)reladdr)->r_addend);

		/*
		 * Insert value calculated at reference point we should only
		 * have 1 kind of relocation in ld.so because of the way it was
		 * linked: R_SPARC_RELATIVE - we simply add the base address.
		 */
		if (ELF32_R_TYPE(((Elf32_Rela *)reladdr)->r_info)
			!= R_SPARC_RELATIVE) {
			_rtfprintf(2, "ld.so.1: internal: invalid "
				"relocation type %d at 0x%x\n", _rt_name,
				ELF32_R_TYPE(((Elf32_Rela *)reladdr)->r_info),
				off);
			(void) kill(getpid(), _sigkill);
		}
		symval = *((long *)off);
		symval += ld_base + raddend;
		((long *)off)[0] = symval;

		reladdr += sizeof (Elf32_Rela);
	}

	/*
	 * Now that ld.so has relocated itself, initialize any global
	 * variables.
	 */
	if (pname)
		_proc_name = (const char *)pname;
	_flags = flags;
	if (dz_fd != DZ_UNAVAIL)
		_dz_init(dz_fd);

	/*
	 * If pagesize is unspecified find its value.
	 */
	if ((_syspagsz = pagsz) == 0)
		_syspagsz = sysconf(_SC_PAGESIZE);

	/*
	 * Determine whether we have a secure executable.
	 */
	if (uid == -1)
		uid = getuid();
	if (euid == -1)
		euid = geteuid();
	if (uid != euid)
		_rt_secure++;
	else {
		if (gid == -1)
			gid = getgid();
		if (egid == -1)
			egid = getegid();
		if (gid != egid)
			_rt_secure++;
	}

	/*
	 * Look for environment strings (allows debugging to get
	 * switched on).
	 */
	_envp = envp;
	_envdirs = _readenv((const char **)envp, &bmode);

#ifdef	PROF
	/*
	 * Have we been requested to profile ourselves.
	 */
	if (_profile_name && (strcmp(_profile_name, LDSO_NAME) == 0))
		_profile_rtld = _profile((caddr_t)ld_base, (caddr_t)&_etext,
			hashaddr[1], LDSO_NAME);
	PRF_MCOUNT(5, _rt_setup);
#endif

	DPRINTF(DBG_INIT, (2,
		"rtld: _rt_setup(): ld.so base=0x%x, name=%s\n"
		"rtld:   envp=0x%x, auxv=0x%x, dynamic=0x%x\n",
		ld_base, _proc_name, (unsigned long)envp,
		auxv, (unsigned long)ld_dyn));

	/*
	 * Add the unused portion of the last data page to the free space list.
	 * The page size must be set before doing this.  _end here refers to
	 * the end of the dynamic linker's bss.  Note that we do not use the
	 * unused data pages from any included .so's to supliment this free
	 * space as badly behaved .os's may corrupt this data space, and in so
	 * doing ruin our data.
	 */
	n = _syspagsz - (size_t)&_end % _syspagsz;

	if (n != 0) {
		_zero((caddr_t)&_end, n);
		_rtmkspace((char *)&_end, n);
	}

	/*
	 * Map in the file, if exec has not already done so.  If it has,
	 * simply create a new link map structure for the executable.
	 */
	if (fd != -1) {
		Fmap	fmap;
		/*
		 * Find out what type of object we have.
		 */
		if ((ftp = _are_u_this(fd, _proc_name, &fmap)) == 0) {
			_rtfprintf(2, Errmsg_unft, _rt_name, _proc_name);
			(void) kill(getpid(), _sigkill);
		}

		/*
		 * Map in object.
		 */
		if ((_lm_head = (ftp->fct_map_so)(fd, _proc_name, &fmap,
			_proc_name)) == 0) {
			_rtfprintf(2, "%s\n", _dlerror());
			(void) kill(getpid(), _sigkill);
		}
	} else {
		/*
		 * Set up function ptr and arguments according to the type
		 * of file class the executable is. (Currently only supported
		 * types are ELF and a.out format.)  Then create a link map
		 * for the executable.
		 */
		if (aoutflag) {
#ifdef A_OUT
			ftp = &_aout_fct;
			if (!(_lm_head = (ftp->fct_new_lm)(0, aoutdyn,
				0, 0))) {
				_rtfprintf(2, "%s\n", _dlerror());
				(void) kill(getpid(), _sigkill);
			}
#else
			_rtfprintf(2, Errmsg_unft, _rt_name, _proc_name);
			(void) kill(getpid(), _sigkill);
#endif A_OUT
		} else {
			Elf32_Phdr *pptr;
			Elf32_Phdr *firstptr = 0;
			Elf32_Phdr *lastptr;
			Elf32_Dyn *mld;
			Elf32_Off i_offset;

			/*
			 * Extract the needed information from the segment
			 * headers.
			 */
			for (i = 0, pptr = phdr; i < phnum; i++) {
				if (pptr->p_type == PT_INTERP) {
					_rt_intp = &interp;
					i_offset = pptr->p_offset;
					_rt_intp->i_faddr =
					    (caddr_t)interp_base;
				}
				if (pptr->p_type == PT_LOAD) {
					if (!firstptr)
						firstptr = pptr;
					lastptr = pptr;
					if ((pptr->p_offset <= i_offset) &&
					    (i_offset <= (pptr->p_memsz +
					    pptr->p_offset))) {
						_rt_intp->i_name = (char *)
						    pptr->p_vaddr + i_offset -
						    pptr->p_offset;
					}
					if (!(pptr->p_flags & PF_W))
						etext = pptr->p_vaddr +
							pptr->p_memsz;
				} else if (pptr->p_type == PT_DYNAMIC)
					mld = (Elf32_Dyn *)(pptr->p_vaddr);
				pptr = (Elf32_Phdr *)
				    ((unsigned long)pptr + phsize);
			}
			ftp = &_elf_fct;
			if (!(_lm_head = (ftp->fct_new_lm)(0, mld,
			    firstptr->p_vaddr, etext,
			    (lastptr->p_vaddr + lastptr->p_memsz) -
			    firstptr->p_vaddr, entry, phdr, phnum, phsize,
			    ~0UL))) {
				_rtfprintf(2, "%s\n", _dlerror());
				(void) kill(getpid(), _sigkill);
			}
		}
	}

	/*
	 * _lm_head and _lm_tail point to head and tail of link map list.
	 */
	_lm_tail = _lm_head;
	PERMIT(_lm_head) = ~0UL;

	/*
	 * Initialize debugger information structure some parts of
	 * this structure were initialized statically.
	 */
	_r_debug.r_map = (struct link_map *)_lm_head;
	_r_debug.r_ldbase = ld_base;

	/*
	 * We copy rtld's name here rather than just setting a pointer
	 * to it so that it will appear in the data segment and
	 * thus in any core file.
	 */
	p = (char *) strtab + soname;
	if ((rtname = _rtmalloc(strlen(p) + 1)) == 0) {
		_rtfprintf(2, "%s\n", _dlerror());
		(void) kill(getpid(), _sigkill);
	}
	(void) strcpy(rtname, p);

	/*
	 * Create a link map structure for ld.so.
	 */
	ftp = &_elf_fct;
	if ((_lm_rtld = ftp->fct_new_lm(rtname, dyn_ptr, ld_base,
	    (unsigned long)&_etext, 0, 0, 0, 0, 0, ~0UL)) == 0) {
		_rtfprintf(2, "%s\n", _dlerror());
		(void) kill(getpid(), _sigkill);
	}
	NEXT(_lm_rtld) = 0;
	PERMIT(_lm_rtld) = ~0UL;
#ifdef	PROF
	PROFILED(_lm_rtld) = _profile_rtld;
#endif


	/*
	 * Continue with generic startup processing.
	 */
	if (_setup(_lm_head, bmode) == 0) {
		_rtfprintf(2, "%s\n", _dlerror());
		(void) kill(getpid(), _sigkill);
	}

	DPRINTF(DBG_MAX, (2, "rtld:\nrtld: calling %s\nrtld:\n", _proc_name));
	return (LM_ENTRY_PT(_lm_head)());
}
