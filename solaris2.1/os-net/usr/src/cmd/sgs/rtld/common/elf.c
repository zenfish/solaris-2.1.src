/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)elf.c	1.15	92/07/21 SMI"

/*
 * Object file dependent suport for ELF objects.
 */
#include	"externs.h"
#include	<sys/mman.h>
#include	<unistd.h>
#include	<string.h>
#include	<limits.h>
#include	"machdep.h"
#include	"paths.h"
#include	"dllib.h"
#include	"_elf.h"
#include	"profile.h"

extern int	errno;
/*
 * Directory search rules for ELF objects.
 */
static int		_elf_search_rules[] = {
	ENVDIRS,	RUNDIRS,	DEFAULT,	0
};

static Pnode		_elf_dflt_dirs[] = {
	{ LIBDIR,	LIBDIRLEN,	(Pnode *)NULL }
};

/*
 * Defines for local functions.
 */
static int		_elf_are_u();
static unsigned long	_elf_entry_pt();
static Rt_pmap *	_elf_map_so();
static Rt_pmap *	_elf_new_lm();
static int		_elf_unmap_so();
static int		_elf_ld_needed();
static Elf32_Sym *	_elf_find_sym();
static char *		_elf_get_so();

/*
 * Functions and data accessed through indirect pointers.
 */
Fct _elf_fct = {
	_elf_are_u,
	_elf_entry_pt,
	_elf_map_so,
	_elf_new_lm,
	_elf_unmap_so,
	_elf_ld_needed,
	_lookup_sym,
	_elf_find_sym,
	_elf_reloc,
	_elf_search_rules,
	_elf_dflt_dirs,
	_elf_dflt_dirs,
	NULL,
	_elf_get_so
};


/*
 * For ABI compliance, if we are asked for ld.so.1, then really
 * give them libsys.so.1 (libsys.so.1 SONAME is ld.so.1).
 */
static const char *
_elf_fix_name(const char * name)
{
	const char * _name = "/usr/lib/libsys.so.1";

	PRF_MCOUNT(43, _elf_fix_name);

	if ((strcmp(name, "/usr/lib/ld.so.1") == 0) ||
	    (strcmp(name, "ld.so.1") == 0)) {
		DPRINTF(DBG_FILE, (2, "rtld: _elf_fix_name(): %s -> %s\n",
			name, _name));
		return (_name);
	} else
		return (name);
}

/*
 * Determine if we have been given an ELF file.  Returns 1 if true.
 */
static int
_elf_are_u(Fmap * fm)
{
	PRF_MCOUNT(30, _elf_are_u);
	if (fm->fm_msize < sizeof (Elf32_Ehdr) ||
	    fm->fm_maddr[EI_MAG0] != ELFMAG0 ||
	    fm->fm_maddr[EI_MAG1] != ELFMAG1 ||
	    fm->fm_maddr[EI_MAG2] != ELFMAG2 ||
	    fm->fm_maddr[EI_MAG3] != ELFMAG3) {
		return (0);
	}
	return (1);
}

/*
 * Return the entry point of the ELF executable.
 */
static unsigned long
_elf_entry_pt()
{
	PRF_MCOUNT(31, _elf_entry_pt);
	return (ENTRY(_lm_head));
}

/*
 * Unmap a given ELF shared object from the address space.
 */
static int
_elf_unmap_so(Rt_pmap * lm)
{
	Elf32_Phdr *	phdr;
	int		addr, msize, cnt;

	PRF_MCOUNT(32, _elf_unmap_so);
	/*
	 * Unmap each segment.  We unmap segments in reverse order as the
	 * program headers are part of the first segment (page).
	 */
	phdr = (Elf32_Phdr *)((unsigned long)PHDR(lm) +
		((PHNUM(lm) - 1) * (PHSZ(lm))));
	for (cnt = (int)PHNUM(lm); cnt; cnt--) {
		if (phdr->p_type == PT_LOAD) {
			addr = phdr->p_vaddr + ADDR(lm);
			msize = phdr->p_memsz + (addr - PTRUNC(addr));
			(void) munmap((caddr_t) PTRUNC(addr), msize);
		}
		phdr = (Elf32_Phdr *) ((unsigned long) phdr - PHSZ(lm));
	}
	return (1);
}

/*
 * Search through the dynamic section for DT_NEEDED entries and perform one
 * of two functions.  If only the first argument is specified then load the
 * defined shared object, otherwise add the link map representing the defined
 * link map the the dlopen list.
 */
static int
_elf_ld_needed(Rt_pmap * lm, unsigned long permit, Dl_obj * dlp,
	Lm_list ** dlpp)
{
	Rt_pmap	*	nlm;
	Elf32_Dyn *	need;
	const char *	name;

	PRF_MCOUNT(33, _elf_ld_needed);
	/*
	 * Process each shared object on needed list.
	 */
	for (need = (Elf32_Dyn *)DYN(lm); need->d_tag != DT_NULL; need++) {
		if (need->d_tag != DT_NEEDED) {
			continue;
		}
		name = _elf_fix_name((char *)STRTAB(lm) + need->d_un.d_val);
		nlm = _is_so_loaded(name);

		if (!dlp) {

			/*
			 * If the named link map does not already exist,
			 * load it.
			 */
			if (!nlm) {
				if ((nlm = _load_so(name, lm, permit)) == 0)
					if (_rt_tracing)
						continue;
					else
						return (0);
			}
			/*
			 * Set the permission of the link map just added,
			 * or update the link map of a object that has been
			 * previously loaded.
			 */
			PERMIT(nlm) |= permit;
		} else {

			/*
			 * If this request comes from a dlopen, then add the
			 * new link map to the dlp dependent link-map list.
			 */
			if (!_dl_listadd(nlm, dlp, dlpp))
				return (0);
		}
	}
	return (1);
}

/*
 * Compute the elf hash value (as defined in the ELF access library).
 * The form of the hash table is:
 *
 *	|--------------|
 *	| # of buckets |
 *	|--------------|
 *	| # of chains  |
 *	|--------------|
 *	|   bucket[]   |
 *	|--------------|
 *	|   chain[]    |
 *	|--------------|
 */
unsigned long
_elf_hash(const char * ename)
{
	unsigned long	hval = 0;

	PRF_MCOUNT(34, _elf_hash);

	while (*ename) {
		unsigned long	g;
		hval = (hval << 4) + *ename++;
		if ((g = (hval & 0xf0000000)) != 0)
			hval ^= g >> 24;
		hval &= ~g;
	}
	return (hval);
}

/*
 * If flag argument has LKUP_SPEC set, we treat undefined symbols of type
 * function specially in the executable - if they have a value, even though
 * undefined, we use that value.  This allows us to associate all references
 * to a function's address to a single place in the process: the plt entry
 * for that function in the executable.  Calls to lookup from plt binding
 * routines do NOT set LKUP_SPEC in the flag.
 */
static Elf32_Sym *
_elf_find_sym(const char * ename, Rt_pmap * lm, Rt_pmap ** defined,
	int flag, unsigned long hash)
{
	unsigned long		ndx, htmp, buckets;
	Elf32_Sym *		sym;
	Elf32_Sym *		symtabptr;
	char *			strtabptr;
	unsigned long *		hashtabptr;

	PRF_MCOUNT(35, _elf_find_sym);
	DPRINTF(DBG_SYMBOL, (2, "rtld: _elf_find_sym():  %s (%d) file=%s\n",
		ename, flag, (NAME(lm) ? NAME(lm) : _proc_name)));

	buckets = HASH(lm)[0];
	htmp = hash % buckets;

	/*
	 * Get the first symbol on hash chain and initialize the string
	 * and symbol table pointers.
	 */
	ndx = HASH(lm)[htmp + 2];
	hashtabptr = HASH(lm) + 2 + buckets;
	strtabptr = STRTAB(lm);
	symtabptr = SYMTAB(lm);

	while (ndx) {
		sym = symtabptr + ndx;
		/*
		 * Compare the symbol found with the name required.  If the
		 * names don't match continue with the next hash entry.
		 */
		if (strcmp(strtabptr + sym->st_name, ename)) {
			ndx = hashtabptr[ndx];
			continue;

		/*
		 * If we find a match and the symbol is defined, return the
		 * symbol pointer and the link map in which it was found.
		 */
		} else if (sym->st_shndx != SHN_UNDEF) {
				*defined = lm;
				return (sym);

		/*
		 * If we find a match and the symbol is undefined, the symbol
		 * type is a function, and the value of the symbol is non
		 * zero, then this is a special case.  This allows the
		 * resolution of a function address to the plt[] entry.  See
		 * SPARC ABI, Dynamic Linking, Function Addresses for more
		 * details.
		 */
		} else if (((flag & LKUP_SPEC) == LKUP_SPEC) && !NAME(lm) &&
			(sym->st_value != 0) &&
			(ELF32_ST_TYPE(sym->st_info) == STT_FUNC)) {
				*defined = lm;
				return (sym);
		}

		/*
		 * Local or undefined symbol.
		 */
		break;
	}

	/*
	 * If here, then no match was found.
	 */
	return ((Elf32_Sym *)0);
}

static caddr_t
_elf_map_it(
	int		fd,
	const char *	name,		/* actual name stored for pathname */
	Elf32_Off	mlen,		/* total mapping claim */
	Elf32_Ehdr *	ehdr,		/* ELF header of file */
	Elf32_Phdr **	phdr,		/* first Phdr in file */
	Elf32_Phdr *	fph,		/* first loadable Phdr */
	Elf32_Phdr *	lph,		/* last loadable Phdr */
	Fmap *		fm,
	int is_main)
{
	int		i, j, r;	/* general temporary */
	caddr_t		addr;		/* working mapping address */
	caddr_t		faddr;		/* first program mapping address */
	caddr_t		maddr, smaddr;	/* pointer to mapping claim */
	caddr_t		zaddr;		/* /dev/zero working mapping addr */
	Elf32_Off	foff;		/* file offset for segment mapping */
	Elf32_Off	flen;		/* file length for segment mapping */
	Elf32_Phdr *	pptr;		/* working Phdr */
	int		dz_fd;		/* File descriptor for anon memory */

	PRF_MCOUNT(36, _elf_map_it);
	/*
	 * Determine whether or not to let system reserve address space
	 * based on whether or not we have a "dynamic" executable.  Determine
	 * amount of address space to be used.
	 */
	maddr = ehdr->e_type == ET_DYN ? 0 :
	    (caddr_t)ALIGN(fph->p_vaddr, _syspagsz);

	/*
	 * Map enough address space to hold the program (as opposed to the
	 * file) represented by ld.so.  The amount to be assigned is the
	 * range between the end of the last loadable segment and the
	 * beginning of the first PLUS the alignment of the first segment.
	 * mmap() can assign us any page-aligned address, but the relocations
	 * assume the alignments included in the program header.  As an
	 * optimization, however, let's assume that mmap() will actually
	 * give us an aligned address -- since if it does, we can save
	 * an munmap() later on.  If it doesn't -- then go try it again.
	 *
	 * N.B.: change this to PROT_NONE when 2001568 is fixed.
	 */
	if ((maddr = (caddr_t)mmap(maddr, mlen, PROT_READ | PROT_EXEC,
	    MAP_SHARED, fd, 0)) == (caddr_t)-1) {
		_rtlasterr(Lstmsg_cmfl, _rt_name, _proc_name, name, errno);
		return (0);
	}
	faddr = (caddr_t)ROUND(maddr, fph->p_align);

	DPRINTF(DBG_MEMORY, (2, Dbgmsg_pmff, faddr, mlen, name));

	/*
	 * Check to see whether alignment skew was really needed.
	 */
	if (faddr != maddr) {
		(void) munmap(maddr, mlen);
		mlen = PROUND((lph->p_vaddr + lph->p_memsz) -
		    ALIGN(fph->p_vaddr, fph->p_align) + fph->p_align);
		maddr = ehdr->e_type == ET_DYN ? 0 :
		    (caddr_t)ALIGN(fph->p_vaddr, fph->p_align);
		if ((maddr = (caddr_t)mmap(maddr, mlen, PROT_READ | PROT_EXEC,
		    MAP_SHARED, fd, 0)) == (caddr_t)-1) {
			_rtlasterr(Lstmsg_cmfl, _rt_name, _proc_name, name,
				errno);
			return (0);
		}
		faddr = (caddr_t)ROUND(maddr, fph->p_align);

		/*
		 * If we've remapped the file we need to keep the first
		 * page containing the elf and program headers.
		 */
		fm->fm_maddr = (char *)-1;
	} else {
		/*
		 * We will need to re-point the program header pointer to
		 * this new mapping so that any unmappings (on error
		 * conditions) use this information.  However, only use
		 * this new pointer after the MAP_FIXED mappings are done,
		 * to avoid any unnecessary page faults.
		 */
		smaddr = maddr;
	}

	/*
	 * We have the address space reserved, so map each loadable segment.
	 */
	for (i = 0, pptr = *phdr; i < (int)ehdr->e_phnum; i++,
	    pptr = (Elf32_Phdr *)((Elf32_Off)pptr + ehdr->e_phentsize)) {

		/*
		 * Skip non-loadable segments or segments that don't occupy
		 * any memory.
		 */
		if ((pptr->p_type != PT_LOAD) || (pptr->p_memsz == 0))
			continue;

		/*
		 * Determine the file offset to which the mapping will be
		 * directed (must be aligned) and how much to map (might
		 * be more than the file in the case of .bss).
		 */
		foff = ALIGN(pptr->p_offset, _syspagsz);
		flen = pptr->p_memsz + (pptr->p_offset - foff);

		/*
		 * Set address of this segment relative to our base.
		 */
		addr = (caddr_t)ALIGN(pptr->p_vaddr + (is_main ? 0 : faddr),
		    _syspagsz);

		/*
		 * Unmap anything from the last mapping address to this one.
		 */
		if (addr - maddr) {
			(void) munmap(maddr, addr - maddr);
			mlen -= addr - maddr;
		}

		/*
		 * Determine the mapping protection from the section
		 * attributes.  Also determine the etext address from the
		 * last loadable segment which has no write access.
		 */
		j = 0;
		if (pptr->p_flags & PF_R)
			j |= PROT_READ;
		if (pptr->p_flags & PF_X)
			j |= PROT_EXEC;
		if (pptr->p_flags & PF_W)
			j |= PROT_WRITE;
		else
			fm->fm_etext = pptr->p_vaddr + pptr->p_memsz +
				(unsigned long)(is_main ? 0 : faddr);
		if ((caddr_t)mmap((caddr_t)addr, flen, j,
		    MAP_FIXED | MAP_PRIVATE, fd, foff) == (caddr_t)-1) {
			_rtlasterr(Lstmsg_cmsg, _rt_name, _proc_name, name,
				errno);
			return (0);
		}

		DPRINTF(DBG_MEMORY, (2, Dbgmsg_smfo, addr, flen, foff));

		/*
		 * If the memory occupancy of the segment overflows the
		 * definition in the file, we need to "zero out" the
		 * end of the mapping we've established, and if necessary,
		 * map some more space from /dev/zero.
		 */
		if (pptr->p_memsz > pptr->p_filesz) {
			foff = (Elf32_Off) (faddr + pptr->p_vaddr +
			    pptr->p_filesz);
			zaddr = (caddr_t) PROUND(foff);
			DPRINTF(DBG_MEMORY, (2, "rtld:   addr=0x%x, 0x%x "
				"bytes; seg zeroed (.bss)\n", foff,
				(int) (zaddr - foff)));
			_zero((caddr_t) foff, (int) (zaddr - foff));
			r = (faddr + pptr->p_vaddr + pptr->p_memsz) - zaddr;
			if (r > 0) {
				if ((dz_fd = _dz_open()) == DZ_UNAVAIL)
					return (0);
				if ((caddr_t)mmap((caddr_t)zaddr, r, j,
				    MAP_FIXED|MAP_PRIVATE, dz_fd, 0) ==
				    (caddr_t)-1) {
					_rtlasterr(Lstmsg_cmdz, _rt_name,
						_proc_name, name, errno);
					return (0);
				}

				DPRINTF(DBG_MEMORY, (2, Dbgmsg_smfb, zaddr, r,
					_dz_name));
			}
		}

		/*
		 * Update the mapping claim pointer.
		 */
		maddr = addr + PROUND(flen);
		mlen -= maddr - addr;
	}

	/*
	 * Unmap any final reservation.
	 */
	if (mlen != 0)
		(void) munmap(maddr, mlen);

	/*
	 * Reset the program header (which will be saved in the objects
	 * link map, and may be used for later unmapping operations) to this
	 * mapping so that we can unmap the original first page on return.
	 */
	if (fm->fm_maddr != (char *)-1) {
		/* LINTED */
		ehdr = (Elf32_Ehdr *)smaddr;
		/* LINTED */
		*phdr = (Elf32_Phdr *)((char *)ehdr + ehdr->e_ehsize);
	}

	return (faddr);
}

#ifdef	PROF
/*
 * Set up for profiling an elf library.  We need the end of text address to
 * calculate the range of addresses to monitor, and the number of symbols
 * to calculate the call graph array size.
 */
static int
_elf_profile(Rt_pmap * lm, const char * name)
{
	PRF_MCOUNT(37, _elf_profile);
	return (_profile((caddr_t)ADDR(lm), (caddr_t)ETEXT(lm),
		HASH(lm)[1], name));
}
#endif

/*
 * Map in an ELF object.
 * Takes an open file descriptor for the object to map and
 * its pathname; returns a pointer to a Rt_pmap structure
 * for this object, or 0 on error.
 */
/* ARGSUSED3 */
static Rt_pmap *
_elf_map_so(int fd, const char * pname, Fmap * fm, const char * profile,
	unsigned long permit)
{
	int		is_main = 0;	/* is this the executable */
	int		i; 		/* general temporary */
	Elf32_Off	memsize = 0;	/* total memory size of pathname */
	Elf32_Off	mentry;		/* entry point */
	Elf32_Ehdr *	ehdr;		/* ELF header of ld.so */
	Elf32_Phdr *	phdr;		/* first Phdr in file */
	Elf32_Phdr *	pptr;		/* working Phdr */
	Elf32_Phdr *	lph;		/* last loadable Phdr */
	Elf32_Phdr *	fph = 0;	/* first loadable Phdr */
	Elf32_Dyn *	mld;		/* DYNAMIC structure for pathname */
	size_t		size;		/* size of elf and program headers */
	caddr_t		faddr;		/* mapping address of pathname */
	const char *	name;		/* actual name stored for pathname */
	Rt_pmap *	lm;		/* link map created */

	PRF_MCOUNT(38, _elf_map_so);
	/*
	 * Is object the executable?
	 */
	if (pname == (char *)0) {
		name = _proc_name;
		is_main = 1;
	} else
		name = pname;

	/*
	 * Check class and encoding.
	 */
	/* LINTED */
	ehdr = (Elf32_Ehdr *)fm->fm_maddr;
	if (ehdr->e_ident[EI_CLASS] != M_CLASS ||
		ehdr->e_ident[EI_DATA] != M_DATA) {
		_rtlasterr("%s: %s: %s: wrong class or data encoding",
			_rt_name, _proc_name, name);
		return (0);
	}

	/*
	 * Check magic number.
	 */
	if (is_main) {
		if (ehdr->e_type != ET_EXEC) {
			_rtlasterr("%s: %s: %s: not an executable file",
				_rt_name, _proc_name, name);
			return (0);
		}
	} else {
		/*
		 * Shared object.
		 */
		if (ehdr->e_type != ET_DYN) {
			_rtlasterr("%s: %s: %s: not a shared object",
				_rt_name, _proc_name, name);
			return (0);
		}
	}

	/*
	 * Check machine type.
	 */
	if (ehdr->e_machine != M_MACH) {
		_rtlasterr("%s: %s: %s: bad machine type", _rt_name,
			_proc_name, name);
		return (0);
	}

	/*
	 * Check flags.
	 */
	if (ehdr->e_flags != _flags) {
		_rtlasterr("%s: %s: %s: bad flags value %x", _rt_name,
			_proc_name, name, ehdr->e_flags);
		return (0);
	}

	/*
	 * Verify ELF version.  ??? is this too restrictive ???
	 */
	if (ehdr->e_version > EV_CURRENT) {
		_rtlasterr("%s: %s: %s: bad file version",
			_rt_name, _proc_name, name);
		return (0);
	}

	/*
	 * If our original mapped page was not large enough to hold all
	 * the program headers remap them.
	 */
	size = (size_t)((char *)ehdr->e_phoff +
		(ehdr->e_phnum * ehdr->e_phentsize));
	if (fm->fm_fsize < size) {
		_rtlasterr(Lstmsg_cotf, _rt_name, _proc_name, name);
		return (0);
	}
	if (size > fm->fm_msize) {
		(void) munmap((caddr_t)fm->fm_maddr, fm->fm_msize);
		if ((fm->fm_maddr = (char *)mmap(0, size, PROT_READ,
			MAP_SHARED, fd, 0)) == (char *)-1) {
			_rtlasterr(Lstmsg_cmfl, _rt_name, _proc_name, name,
				errno);
			return (0);
		}
		fm->fm_msize = size;
		/* LINTED */
		ehdr = (Elf32_Ehdr *)fm->fm_maddr;
	}
	/* LINTED */
	phdr = (Elf32_Phdr *)((char *)ehdr + ehdr->e_ehsize);

	/*
	 * Get entry point.
	 */
	mentry = ehdr->e_entry;

	/*
	 * Point at program headers and perform some basic validation.
	 */
	for (i = 0, pptr = phdr; i < (int)ehdr->e_phnum; i++,
	    pptr = (Elf32_Phdr *)((Elf32_Off)pptr + ehdr->e_phentsize)) {
		if (pptr->p_type == PT_LOAD) {
			if (fph == 0) {
				fph = pptr;
			/* LINTED argument lph is initialized in first pass */
			} else if (pptr->p_vaddr <= lph->p_vaddr) {
				_rtlasterr("%s: %s: %s: invalid program "
					"header, segments out of order",
					_rt_name, _proc_name, name);
				return (0);
			}
			lph = pptr;
		} else if (pptr->p_type == PT_DYNAMIC)
			mld = (Elf32_Dyn *)(pptr->p_vaddr);
	}

	/*
	 * We'd better have at least one loadable segment.
	 */
	if (fph == 0) {
		_rtlasterr("%s: %s: %s: no loadable segments found",
			_rt_name, _proc_name, name);
		return (0);
	}

	/*
	 * Check that the files size accounts for the loadable sections
	 * we're going to map in (failure to do this may cause spurious
	 * bus errors if we're given a truncated file).
	 */
	if (fm->fm_fsize < ((size_t)lph->p_offset + lph->p_filesz)) {
		_rtlasterr(Lstmsg_cotf, _rt_name, _proc_name, name);
		return (0);
	}

	memsize = PROUND((lph->p_vaddr + lph->p_memsz) -
	    ALIGN(fph->p_vaddr, _syspagsz));

	/*
	 * Check if this is the interpreter;
	 * If it is, then it has already been mapped and we have
	 * the address so don't map it again.
	 */
	if (_rt_intp && !(strcmp(name, _rt_intp->i_name)))
		faddr = _rt_intp->i_faddr;
	else {
		if (!(faddr = _elf_map_it(fd, name, memsize, ehdr, &phdr,
		    fph, lph, fm, is_main)))
			return (0);
	}

	/*
	 * Calculate absolute base addresses and entry points.
	 */
	if (!is_main) {
		/* LINTED */
		mld = (Elf32_Dyn *)((Elf32_Off)mld + faddr);
		mentry += (Elf32_Off)faddr;
	}

	/*
	 * Create new link map structure for newly mapped shared object.
	 */
	if (!(lm = _elf_new_lm(pname, mld, (unsigned long)faddr, fm->fm_etext,
	    memsize, mentry, phdr, ehdr->e_phnum, ehdr->e_phentsize,
	    permit))) {
		(void) munmap((caddr_t) faddr, memsize);
		return (0);
	}

#ifdef	PROF
	/*
	 * If the filename matches the profile name, set up for profil(2).
	 */
	if (_profile_name && (strcmp(_profile_name, profile) == 0))
		PROFILED(lm) = _elf_profile(lm, profile);
#endif
	return (lm);
}

/*
 * Find symbol interpreter.
 * This function is called when the symbols from a shared object should
 * be resolved from the shared objects reference link map instead of
 * from within ifself.
 */
static Elf32_Sym *
_elf_intp_find_sym(const char * ename, Rt_pmap * lm, Rt_pmap ** defined,
	int flag, unsigned long hash)
{
	Elf32_Sym *	sym;

	PRF_MCOUNT(39, _elf_intp_find_sym);
	/*
	 * First check that the symbol is actually defined in the shared
	 * object.  If it is, then find the symbol using the reference link
	 * map.
	 */
	if (LM_FIND_SYM(lm)(ename, lm, defined, flag, hash) == 0)
		return ((Elf32_Sym *)0);
	if (sym = LM_FIND_SYM(lm)(ename, REFLM(lm), defined, flag, hash))
		return (sym);
	else
		return ((Elf32_Sym *)0);
}

/*
 * Create a new Rt_pmap structure for an ELF object and initialize
 * all values.
 */
static Rt_pmap *
_elf_new_lm(const char * pname, Elf32_Dyn * ld, unsigned long addr,
	unsigned long etext, unsigned long msize, unsigned long entry,
	Elf32_Phdr * phdr, unsigned int phnum, unsigned int phsize,
	unsigned long permit)
{
	Rt_pmap *	lm;
	unsigned long	offset,	fltr = 0;
	char *		fltrname;
	int		rpath = 0;

	PRF_MCOUNT(40, _elf_new_lm);
	DPRINTF(DBG_INIT, (2,
		"rtld: _elf_new_lm():  base=0x%x, size=0x%x, name=%s\n"
		"rtld:   phdr=0x%x, entry=0x%x, dynamic=0x%x, phnum=%d\n"
		"rtld:   permit=0x%x\n",
		addr, msize, (pname ? pname : _proc_name),
		(unsigned long)phdr, entry, (unsigned long)ld, phnum,
		permit));

	/*
	 * Allocate space.
	 */
	if ((lm = (Rt_pmap *)_rtmalloc(sizeof (Rt_pmap))) == 0)
		return (0);
	if ((ELFPRV(lm) = (Rt_elfp *)_rtmalloc(sizeof (Rt_elfp))) == 0)
		return (0);

	/*
	 * All fields not filled in were set to 0 by _rtmalloc.
	 */
	NAME(lm) = (char *)pname;
	DYN(lm) = ld;
	ADDR(lm) = addr;
	BTTAIL(lm) = &BOUNDTO(lm);
	MSIZE(lm) = msize;
	ENTRY(lm) = entry;
	PHDR(lm) = (void *)phdr;
	PHNUM(lm) = (unsigned short)phnum;
	PHSZ(lm) = (unsigned short)phsize;
	SYMINTP(lm) = _elf_find_sym;
	REFLM(lm) = lm;
	ETEXT(lm) = etext;
	FCT(lm) = &_elf_fct;

	/*
	 * Fill in rest of the link map entries with info the from the file's
	 * dynamic structure.  If shared object, add base address to each
	 * address; if executable, use address as is.
	 */
	if (pname)
		offset = addr;
	else
		offset = 0;

	/*
	 * Read dynamic structure into an arry of ptrs to Elf32_Dyn
	 * unions - array[i] is pointer to Elf32_Dyn with tag == i.
	 */
	/* CSTYLED */
	for ( ; ld->d_tag != DT_NULL; ++ld) {
		switch (ld->d_tag) {
		case DT_SYMTAB:
			SYMTAB(lm) = (char *)ld->d_un.d_ptr + offset;
			break;
		case DT_STRTAB:
			STRTAB(lm) = (char *)ld->d_un.d_ptr + offset;
			break;
		case DT_SYMENT:
			SYMENT(lm) = ld->d_un.d_val;
			break;
		case DT_REL:
		case DT_RELA:
			/*
			 * At this time we can only handle 1 type of
			 * relocation per object.
			 */
			REL(lm) = (char *)ld->d_un.d_ptr + offset;
			break;
		case DT_RELSZ:
		case DT_RELASZ:
			RELSZ(lm) = ld->d_un.d_val;
			break;
		case DT_RELENT:
		case DT_RELAENT:
			RELENT(lm) = ld->d_un.d_val;
			break;
		case DT_HASH:
			HASH(lm) = (unsigned long *)(ld->d_un.d_ptr +
				offset);
			break;
		case DT_PLTGOT:
			PLTGOT(lm) = (unsigned long *)(ld->d_un.d_ptr +
				offset);
			break;
		case DT_PLTRELSZ:
			PLTRELSZ(lm) = ld->d_un.d_val;
			break;
		case DT_JMPREL:
			JMPREL(lm) = (char *)(ld->d_un.d_ptr) + offset;
			break;
		case DT_INIT:
			INIT(lm) = (void (*)())((unsigned long)ld->d_un.d_ptr +
				offset);
			break;
		case DT_FINI:
			FINI(lm) = (void (*)())((unsigned long)ld->d_un.d_ptr +
				offset);
			break;
		case DT_SYMBOLIC:
			SYMBOLIC(lm) = 1;
			break;
		case DT_RPATH:
			rpath = 1;
			RPATH(lm) = (char *) ld->d_un.d_val;
			break;
		case DT_FILTER:
			fltr = ld->d_un.d_val;
			break;
		case DT_DEBUG:
			/*
			 * Set pointer to debugging information in executable's
			 * dynamic structure.
			 */
			ld->d_un.d_ptr = (Elf32_Addr)&_r_debug;
			break;
		}
	}
	if (rpath)
		RPATH(lm) = (char *)((unsigned long)RPATH(lm) +
			(char *)STRTAB(lm));

	/*
	 * Determine if this object has a filter and thus needs a
	 * special interpreter and reference link map.
	 */
	if (fltr) {
		fltrname = (char *)(fltr + STRTAB(lm));
		if (!(strcmp(fltrname, NAME(_lm_rtld))))
			REFLM(lm) = _lm_rtld;
		else {
			if ((REFLM(lm) = _is_so_loaded(fltrname)) == 0)
				if ((REFLM(lm) = _load_so(fltrname, lm,
				    permit)) == (Rt_pmap *)0)
					return (0);
			PERMIT(REFLM(lm)) |= permit;
		}
		SYMINTP(lm) = _elf_intp_find_sym;
	}
	return (lm);
}

/*
 * Function to correct protection settings.
 * Segments are all mapped initially with permissions as given in
 * the segment header, but we need to turn on write permissions
 * on a text segment if there are any relocations against that segment,
 * and them turn write permission back off again before returning control
 * to the program.  This function turns the permission on or off depending
 * on the value of the argument.
 */
int
_elf_set_prot(Rt_pmap *lm, int permission)
{
	int		i, prot;
	Elf32_Phdr *	phdr;
	size_t		size;
	unsigned long	addr;

	PRF_MCOUNT(41, _elf_set_prot);
	DPRINTF(DBG_INIT, (2,
	    "rtld: _elf_set_prot():  name=%s, permission=%d\n",
	    (NAME(lm) ? NAME(lm) : _proc_name), permission));

	phdr = (Elf32_Phdr *)PHDR(lm);

	/*
	 * Process all loadable segments.
	 */
	for (i = 0; i < (int)PHNUM(lm); i++) {
		if ((phdr->p_type == PT_LOAD) &&
		    ((phdr->p_flags & PF_W) == 0)) {
			prot = PROT_READ | permission;
			if (phdr->p_flags & PF_X)
				prot |=  PROT_EXEC;
			addr = (unsigned long)phdr->p_vaddr + (NAME(lm) ?
				ADDR(lm) : 0);
			size = phdr->p_memsz + (addr - PTRUNC(addr));
			if (mprotect((caddr_t)PTRUNC(addr), size, prot) == -1){
				_rtlasterr(Lstmsg_csps, _rt_name, _proc_name,
					(NAME(lm) ? NAME(lm) : _proc_name),
					errno);
				return (0);
			}
		}
		phdr = (Elf32_Phdr *)((unsigned long)phdr + PHSZ(lm));
	}
	return (1);
}

/*
 * Build full pathname of shared object from given directory name and filename.
 */
static char *
_elf_get_so(char * dir, const char * file)
{
	static char	pname[PATH_MAX];

	PRF_MCOUNT(42, _elf_get_so);
	(void) strcpy(pname, dir);
	(void) strcat(pname, "/");
	(void) strcat(pname, file);
	return (pname);
}
