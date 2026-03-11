/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)analyze.c	1.14	92/07/21 SMI"

/*
 * Analyze a link map.  This routine is called at startup to continue the
 * processing of the main executable, or from a dlopen() to continue the
 * processing a newly opened shared object.
 *
 * For each shared object listed in the supplied link map's needed list,
 * we open that object and load it into memory.  We then run down
 * the list of loaded objects and perform any needed relocations on each.
 *
 * If the environment flag LD_TRACE_LOADED_OBJECTS is set, we load
 * all objects, as above, print out the path name of each, and then exit.
 * If LD_WARN is also set, we also perform relocations, printing out a
 * diagnostic for any unresolved symbol.
 */
#include	<string.h>
#include	<unistd.h>
#include	<sys/stat.h>
#include	<sys/mman.h>
#include	"rtld.h"
#include	"externs.h"
#include	"profile.h"

extern char **_envp;
static Fct * vector[] = {
	&_elf_fct,
#ifdef A_OUT
	&_aout_fct,
#endif A_OUT
	0
};

/*
 * Execute any .init sections.  These are called in the reverse order of
 * the shared objects that have been loaded.  Skip any init defined in the
 * main executable, as this will be called from crt0.
 */
void
_rt_init(Rt_pmap * lm)
{
	if (NEXT(lm))
		_rt_init((Rt_pmap *)NEXT(lm));

	if (NAME(lm)) {
		if (INIT(lm))
			(*(INIT(lm)))();
	}
}

/*
 * Continue to loop through all the link-maps removing (unmapping from
 * process' address space and unlinking the link-map from list) any object
 * whose COUNT has become 0, until no objects are found with COUNT of 0.
 */
void
_rt_cleanup(int dofini)
{
	register Rt_pmap *	lmp;
	register Lm_list *	btp;
	void (*			fptr)();
	int			done = 0;

	PRF_MCOUNT(50, _rt_cleanup);

	/*
	 * Alert debuggers that link_map list is shrinking.
	 */
	_r_debug.r_state = RT_DELETE;
	_r_debug_state();


	/*
	 * Go through link-map list and unmap and remove from link-map list
	 * any objects whose COUNT has become 0; except the executable.
	 */
	while (!done) {
		done = 1;
		for (lmp = (Rt_pmap *)NEXT(_lm_head); lmp;
		    lmp = (Rt_pmap *)NEXT(lmp)) {
			if (COUNT(lmp) <= 0) {

				DPRINTF(DBG_USER, (2,
				    "rtld: _rt_cleanup(): deleting %s\n",
				    (NAME(lmp) ? NAME(lmp) : _proc_name)));

				/*
				 * Check for _fini section; if exists invoke it.
				 */
				if (dofini && (fptr = FINI(lmp))) {
#ifdef	XXXX
					_rt_rw_exit(&_rt_rwlock);
					(void) sigprocmask(SIG_SETMASK,
						&_oset, NULL);
#endif
					(*fptr)();
#ifdef	XXXX
					(void) sigprocmask(SIG_BLOCK, &_iset,
					    &_oset);
					_rt_rw_enter(&_rt_rwlock, RW_WRITER);
#endif
					if (COUNT(lmp) > 0)
						break;
				}

				/*
				 * Decrement COUNT for all link-maps on
				 * boundto list.  If COUNT of any link-map
				 * becomes zero loop through again.
				 */
				for (btp = BOUNDTO(lmp); btp;
				    btp = btp->l_next) {
					if (--COUNT(btp->l_lmp) <= 0)
						done = 0;
					DPRINTF(DBG_USER, (2,
					    "rtld: _rt_cleanup(): %s: "
					    "refcnt=%d\n",
					    (NAME(btp->l_lmp) ? NAME(btp->l_lmp)
					    : _proc_name), COUNT(btp->l_lmp)));
				}

				/*
				 * Unmapped object.
				 */
				LM_UNMAP_SO(lmp)(lmp);

				/*
				 * Unlink link-map from chain.
				 */
				NEXT((Rt_pmap *)PREV(lmp)) = NEXT(lmp);
				if (!NEXT(lmp))
					_lm_tail = (Rt_pmap *)PREV(lmp);
				else
					PREV((Rt_pmap *)NEXT(lmp)) = PREV(lmp);
			}
		}
	}

	/*
	 * Alert debuggers that link_map is consistent again.
	 */
	_r_debug.r_state = RT_CONSISTENT;
	_r_debug_state();
}

int
_analyze_so(Rt_pmap * first, int mode)
{
	Rt_pmap *	lm;
	int		error = 1;

	PRF_MCOUNT(51, _analyze_so);
	DPRINTF(DBG_INIT, (2, "rtld: _analyze_so(): pathname=%s, mode=%d\n",
		NAME(first) ? NAME(first) : (const char *)"null", mode));

	/*
	 * Inform debuggers that we are adding to the link map list.
	 */
	_r_debug.r_state = RT_ADD;
	_r_debug_state();

	/*
	 * Map in all shared objects needed by this link map.  Start with the
	 * needed section of the supplied link map, and then go through the
	 * needed sections of all objects just mapped, etc. this result is a
	 * breadth first ordering of all needed objects.
	 */
	for (lm = first; lm; lm = (Rt_pmap *)NEXT(lm)) {
		if (!(LM_LD_NEEDED(lm)(lm, PERMIT(first), (Dl_obj *)0))) {
			if (!_rt_tracing) {
				error = 0;
				goto finish;
			}
		}
	}

	/*
	 * If we are tracing (with ldd(1)) but we don't want to do any further
	 * checks for relocation, exit.
	 */
	if (_rt_tracing && !_rt_warn)
		exit(0);

	/*
	 * Relocate each object just added (except ld.so).
	 */
	for (lm = first; lm; lm = (Rt_pmap *)NEXT(lm))
		if (lm != _lm_rtld)
			if (!LM_RELOC(lm)(lm, mode))
				if (!_rt_warn) {
					error = 0;
					goto finish;
				}

	/*
	 * Perform special copy type relocations.
	 */
	while (_rt_copy_entries) {
		(void) memcpy(_rt_copy_entries->r_to, _rt_copy_entries->r_from,
			_rt_copy_entries->r_size);
		_rt_copy_entries = _rt_copy_entries->r_next;
	}

	if (_rt_tracing)
		exit(0);

	/*
	 * Tell debuggers that the link map list is now in a consistent state.
	 */
finish:
	_r_debug.r_state = RT_CONSISTENT;
	_r_debug_state();
	if (!error)
		_rt_cleanup(0);
	return (error);
}

/*
 * Function that determine the object type of a file.
 */
Fct *
_are_u_this(int fd, const char * path, Fmap * fm)
{
	struct stat	status;
	int		i;

	PRF_MCOUNT(52, _are_u_this);
	DPRINTF(DBG_MEMORY, (2, "rtld: _are_u_this(): fd=%d, pathname=%s\n",
		fd, path ? path : _proc_name));

	/*
	 * Map in the first page of the file, saving the page size and the
	 * total file size in the file mapping descriptor.
	 */
	if ((fm->fm_maddr = (char *)mmap(0, _syspagsz, PROT_READ, MAP_SHARED,
		fd, 0)) == (char *)-1) {
		_rtlasterr(Lstmsg_cmfl, _rt_name, _proc_name, path, errno);
		return (0);
	}
	fm->fm_msize = _syspagsz;
	(void) fstat(fd, &status);
	fm->fm_fsize = status.st_size;

	/*
	 * Search through objects vector to see if we can find
	 * out what kind of object we have.
	 */
	for (i = 0; vector[i]; i++) {
		if ((vector[i]->fct_are_u_this)(fm))
			return (vector[i]);
	}

	/*
	 * Unknown file type - return error.
	 */
	_rtlasterr("%s: %s: %s: unknown file type", _rt_name, _proc_name, path);
	return (0);

}

/*
 * Function that determines whether a file name has already been loaded; if so,
 * returns a pointer to its link map structure; else returns a NULL pointer.
 */
Rt_pmap *
_is_so_loaded(const char * name)
{
	const char *	cp;
	int		slash = 0;
	Rt_pmap *	lm;

	PRF_MCOUNT(53, _is_so_loaded);
	DPRINTF(DBG_FILE, (2, "rtld: _is_so_loaded(): file=%s\n", name));

	/*
	 * Does name contain any '/'s ?
	 */
	for (cp = name; *cp; cp++) {
		if (*cp == '/') {
			slash++;
			break;
		}
	}

	/*
	 * If name had any '/'s, compare it as is with names stored
	 * in each link map; else compare it with last component of each
	 * link map name.
	 */
	for (lm = (Rt_pmap *)NEXT(_lm_head); lm; lm = (Rt_pmap *)NEXT(lm)) {
		cp = NAME(lm);
		if (!slash) {
			const char *	_cp = cp;
			/*
			 * Find first character past last '/'.
			 */
			while (*_cp)
				if (*_cp++ == '/')
					cp = _cp;
		}
		if (!strcmp(cp, name))
			return (lm);
	}
	return ((Rt_pmap *)0);
}

/*
 * This function ensures that the named file is loaded and returns a
 * pointer to its link map.  It is assumed that the caller has already checked
 * that the file is not already loaded before calling this function.
 * Find and open the file, map it into memory, add it to the end of the list
 * of link maps and return a pointer to the new link map.  Return 0 on error.
 */
Rt_pmap *
_load_so(const char * name, Rt_pmap * lmp, unsigned long permit)
{
	Rt_pmap *	lm;		/* link map of object to load */
	Fct *		ftp;		/* file class table ptr */
	char *		path;		/* full pathname of object */
	Fmap		fmap;		/* initial file mapping info */

	PRF_MCOUNT(54, _load_so);

	/*
	 * If the file is the run time linker then its already loaded.
	 */
	if (name && (!strcmp(name, NAME(_lm_rtld))))
		lm = _lm_rtld;
	else {
		int	error = 0;
		/*
		 * Not the run-time linker - find and open file.
		 */
		int	fd = _so_find(name, lmp, (const char **)&path);

		/*
		 * Tracing is enabled by the LD_TRACE_LOADED_OPTIONS environment
		 * variable which is normally set from ldd(1).  For each link
		 * map we load, print the load name and the full pathname of the
		 * shared object.  Loaded objects are skipped until _rt_tracing
		 * is 1 (ldd(1) uses higher values to skip preloaded shared
		 * libraries).
		 */
		if (_rt_tracing) {
			if (_rt_tracing != 1)
				_rt_tracing--;
			else {
				/*
				 * A zero file descriptor indicates the file
				 * could not be found.
				 */
				if (fd == -1) {
					_rtfprintf(1, "\t%s =>\t "
						"(not found)\n", name);
					return (0);
				}
				/*
				 * If the load name isn't a full pathname print
				 * its associated pathname.
				 */
				else if (*name == '/')
					_rtfprintf(1, "\t%s\n", name);
				else
					_rtfprintf(1, "\t%s =>\t %s\n",
						name, path);
			}
		}
		if (fd == -1) {
			_rtlasterr("%s: %s: can't find file %s", _rt_name,
				_proc_name, name);
			return (0);
		}

		/*
		 * Find out what type of object we have and map it in.
		 */
		fmap.fm_maddr = (char *)-1;
		if (((ftp = _are_u_this(fd, path, &fmap)) == 0) ||
		    ((lm = (ftp->fct_map_so)(fd, path, &fmap, name,
		    permit)) == (Rt_pmap *)0)) {
			error++;
		}
		(void) close(fd);

		/*
		 * At this point we can unmap the initial page of the file,
		 * as any pointers have been reset to point to the complete
		 * files mapped image.  An issue here is that some profiling
		 * evidence indicates that this unmapping may be slightly
		 * more expensive overall than simply leaving it be.  Trouble
		 * is that if a process was to perform multiple dlopen and
		 * dlclose calls, we're going to accummulate pages.
		 */
		if (fmap.fm_maddr != (char *)-1)
			(void) munmap((caddr_t)fmap.fm_maddr, fmap.fm_msize);
		if (error)
			return (0);
	}

	/*
	 * Add the mapped object to the end of the link map list.
	 */
	NEXT(_lm_tail) = (struct link_map *)lm;
	PREV(lm) = (struct link_map *)_lm_tail;
	_lm_tail = lm;
	return (lm);
}

/*
 * Symbol lookup routine - takes an ELF symbol name, a pointer to an initial
 * link map to search first, and a list of link maps to search if that fails.
 * If successful, returns a pointer to symbol table entry and a pointer to the
 * link map of the enclosing object. Else returns a null pointer.
 *
 * To improve elf performance, we first compute the elf hash value and pass
 * it to each find_sym() routine.  The elf function will use this value to
 * locate the symbol, the a.out function will simply ignore it.
 */
Elf32_Sym *
_lookup_sym(const char * name, unsigned long permit, Rt_pmap * init,
	Rt_pmap * list, Rt_pmap ** defined, int flag)
{
	Elf32_Sym *	sym;
	Rt_pmap *	lm;
	unsigned long	hash;

	PRF_MCOUNT(55, _lookup_sym);
	hash = _elf_hash(name);

	/*
	 * Search the initial link map for the required symbol.
	 */
	if (init) {
		if (sym = SYMINTP(init)(name, init, defined, flag, hash))
			return (sym);
	}

	/*
	 * Now examine the list of link maps, skipping the first one (if
	 * we encounter it) and any whose symbols are "denied" to the rest
	 * of the program.
	 */
	for (lm = list; lm; lm = (Rt_pmap *)NEXT(lm))
		if ((lm != init) && (PERMIT(lm) & permit)) {
			if (sym = SYMINTP(lm)(name, lm, defined, flag, hash)) {
				return (sym);
			}
		}

	/*
	 * If here - no match
	 */
	return ((Elf32_Sym *)0);
}

/*
 * Reference checking routine - if the defining shared object's link-map
 * is not already in the referencing link-map's boundto list, then add
 *  it and bump the COUNT of the defining shared object.
 */
_so_btsave(
	Rt_pmap	*	ref_lmp,	/* referencing link-map */
	Rt_pmap	*	def_lmp)	/* defining link-map */
{
	Lm_list	*	btp;		/* ptr to link-map's boundto struct */
	int		found = 0;	/* is SO already on boundto list */

	PRF_MCOUNT(56, _so_btsave);

	/*
	 * Determine if the object which hold the symbol definition
	 * is already on the BOUNDTO list of the referencing object.
	 */
	for (btp = BOUNDTO(ref_lmp); btp; btp = btp->l_next) {
		if (def_lmp == btp->l_lmp) {
			found = 1;
			break;
		}
	}

	/*
	 * Link-map which defines symbol is not already on the boundto
	 * list, so bump it's COUNT and then add it to the boundto list
	 * of the referencing (caller's) link-map.
	 */
	if (!found) {
		COUNT(def_lmp)++;
		DPRINTF(DBG_USER, (2,
		    "rtld: _so_btsave(): reflmp=%s\tdeflmp=%s\n",
		    (NAME(ref_lmp) ? NAME(ref_lmp) : _proc_name),
		    (NAME(def_lmp) ? NAME(def_lmp) : _proc_name)));
		DPRINTF(DBG_USER, (2, "rtld: _so_btsave(): %s: refcnt=%d\n",
		    (NAME(def_lmp) ? NAME(def_lmp) : _proc_name),
		    COUNT(def_lmp)));
		if ((btp = (Lm_list *)_rtmalloc(sizeof (Lm_list))) == 0) {
			return (0);
		}
		*(BTTAIL(ref_lmp)) = btp;
		BTTAIL(ref_lmp) = &btp->l_next;
		btp->l_lmp = def_lmp;
		btp->l_next = NULL;
	}
	return (1);
}
