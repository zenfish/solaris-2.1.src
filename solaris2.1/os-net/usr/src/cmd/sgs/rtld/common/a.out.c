/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)a.out.c	1.9	92/07/21 SMI"

/*
 * Object file dependent support for a.out format objects.
 */
#include	"externs.h"
#include	<sys/mman.h>
#include	<unistd.h>
#include	<string.h>
#include	<limits.h>
#include	"_a.out.h"
#include	"cache.h"
#include	"paths.h"
#include	"dllib.h"
#include	"machdep.h"
#include	"profile.h"

extern	int	errno;
/*
 * Directory search rules for a.out format objects.
 */
static int		_aout_search_rules[] = {
	ENVDIRS, RUNDIRS, DEFAULT, 0
};

static Pnode		_aout_dflt_dirs[] = {
	{ LIBDIR4X,	LIBDIR4XLEN,	&_aout_dflt_dirs[1] },
	{ LIBDIR,	LIBDIRLEN,	&_aout_dflt_dirs[2] },
	{ LIBDIRLCL,	LIBDIRLCLLEN,	(Pnode *)NULL }
};

static Pnode		_aout_secure_dirs[] = {
	{ LIBDIR4X,	LIBDIR4XLEN,	&_aout_secure_dirs[1] },
	{ LIBDIR,	LIBDIRLEN,	&_aout_secure_dirs[2] },
	{ LIBDIRUCB,	LIBDIRUCBLEN,	&_aout_secure_dirs[3] },
	{ LIBDIRLCL,	LIBDIRLCLLEN,	(Pnode *)NULL }
};

/*
 * Defines for local functions.
 */
static int		_aout_are_u();
static unsigned long	_aout_entry_pt();
static Rt_pmap *	_aout_map_so();
static Rt_pmap *	_aout_new_lm();
static int		_aout_unmap_so();
static int		_aout_ld_needed();
extern Elf32_Sym *	_aout_lookup_sym();
static Elf32_Sym *	_aout_find_sym();
static char *		_aout_get_so();
static const char *	_aout_fix_name();

/*
 * Functions and data accessed through indirect pointers.
 */
Fct _aout_fct = {
	_aout_are_u,
	_aout_entry_pt,
	_aout_map_so,
	_aout_new_lm,
	_aout_unmap_so,
	_aout_ld_needed,
	_aout_lookup_sym,
	_aout_find_sym,
	_aout_reloc,
	_aout_search_rules,
	_aout_dflt_dirs,
	_aout_secure_dirs,
	_aout_fix_name,
	_aout_get_so
};

static const char * Formsg_lbso = "lib%s.so.%d.%d";

/*
 * Determine if we have been given an A_OUT file.  Returns 1 if true.
 */
static int
_aout_are_u(Fmap * fm)
{
	struct exec * exec;

	PRF_MCOUNT(6, _aout_are_u);
	/* LINTED */
	exec = (struct exec *)fm->fm_maddr;
	if (fm->fm_msize < sizeof (exec) || (exec->a_machtype != M_SPARC) ||
	    (N_BADMAG(*exec))) {
		return (0);
	}
	return (1);
}

/*
 * Return the entry point the A_OUT executable. This is always zero.
 */
static unsigned long
_aout_entry_pt()
{
	PRF_MCOUNT(7, _aout_entry_pt);
	return (0);
}

/*
 * Unmap a given A_OUT shared object from the address space.
 */
static int
_aout_unmap_so(Rt_pmap * lm)
{
	caddr_t addr;

	PRF_MCOUNT(8, _aout_unmap_so);
	addr = (caddr_t)ADDR(lm);
	/* LINTED */
	(void) munmap(addr, max(SIZE(*(struct exec *)addr),
	    N_SYMOFF((*(struct exec *)addr)) + sizeof (struct nlist)));
	return (1);
}

/*
 * Search through the dynamic section for DT_NEEDED entries and perform one
 * of two functions.  If only the first argument is specified then load the
 * defined shared object, otherwise add the link map representing the defined
 * link map the the dlopen list.
 */
static int
_aout_ld_needed(Rt_pmap * lm, unsigned long permit, Dl_obj * dlp,
	Lm_list ** dlpp)
{
	Rt_pmap	*	nlm;
	void *		need;
	const char *	name;

	PRF_MCOUNT(9, _aout_ld_needed);
	for (need = &TEXTBASE(lm)[AOUTDYN(lm)->v2->ld_need];
		need != &TEXTBASE(lm)[0];
		need = &TEXTBASE(lm)[((Lnk_obj *)(need))->lo_next]) {
		name = &TEXTBASE(lm)[((Lnk_obj *)(need))->lo_name];

		if (((Lnk_obj *)(need))->lo_library) {
			/*
			 * If lo_library field is not NULL then this needed
			 * library was linked in using the "-l" option.
			 * Thus we need to rebuild the library name before
			 * trying to load it.
			 */
			Pnode *	dir, *dirlist = (Pnode *)0;
			char *	file;

			/*
			 * Allocate name length plus 20 for full library name.
			 * lib.so.. = 7 + (2 * short) + NULL = 7 + 12 + 1 = 20
			 */
			if ((file = (char *)_rtmalloc(strlen(name) + 20)) == 0)
				return (0);
			_rtsprintf(file, Formsg_lbso, name,
				((Lnk_obj *)(need))->lo_major,
				((Lnk_obj *)(need))->lo_minor);

			/*
			 * We need to determine what filename will match the
			 * the filename specified (ie, a libc.so.1.2 may match
			 * to a libc.so.1.3).  It's the real pathname that is
			 * recorded in the link maps.  If we are presently
			 * being traced, skip this pathname generation so
			 * that we fall through into _load_so() to print the
			 * appropriate diagnostics.  I don't like this at all.
			 */
			if (_rt_tracing)
				name = (const char *)file;
			else {
				const char *	path = (char *)0;
				for (dir = _get_next_dir(&dirlist, lm); dir;
					dir = _get_next_dir(&dirlist, lm)) {
					if (path = _so_gen_path(dir, file, lm))
						break;
				}
				if (!path) {
					_rtlasterr("%s: %s: can't find file %s",
						_rt_name, _proc_name, file);
					return (0);
				}
				name = path;
			}
		} else {
			/*
			 * If the library is specified as a pathname, see if
			 * it must be fixed to specify the current working
			 * directory (ie. libc.so.1.2 -> ./libc.so.1.2).
			 */
			name = _aout_fix_name(name);
		}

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

static Elf32_Sym *
_aout_symconvert(struct nlist *sp)
{
	static Elf32_Sym sym;

	PRF_MCOUNT(11, _aout_symconvert);
	sym.st_shndx = 0;
	sym.st_value = sp->n_value;
	switch (sp->n_type) {
	case N_EXT+N_ABS:
		sym.st_shndx = SHN_ABS;
		break;
	case N_COMM:
		sym.st_shndx = SHN_COMMON;
		break;
	case N_EXT+N_UNDF:
		sym.st_shndx = SHN_UNDEF;
		break;
	default:
		break;
	}
	return (&sym);
}

/*
 * Process a.out format commons.
 */
static struct nlist *
_aout_find_com(struct nlist * sp, const char * name)
{
	static struct rtc_symb *	rtcp = 0;
	struct rtc_symb *		rs, * trs;
	const char *			sl;
	char *				cp;

	PRF_MCOUNT(12, _aout_find_com);
	/*
	 * See if common is already allocated.
	 */
	trs = rtcp;
	while (trs) {
		sl = name;
		cp = trs->rtc_sp->n_un.n_name;
		while (*sl == *cp++)
			if (*sl++ == '\0')
				return (trs->rtc_sp);
		trs = trs->rtc_next;
	}

	/*
	 * If we got here, common is not already allocated so allocate it.
	 */
	rs = (struct rtc_symb *) _rtmalloc(sizeof (struct rtc_symb));
	rs->rtc_sp = (struct nlist *)_rtmalloc(sizeof (struct nlist));
	trs = rtcp;
	rtcp = rs;
	rs->rtc_next = trs;
	*(rs->rtc_sp) = *sp;
	rs->rtc_sp->n_un.n_name = (char *) _rtmalloc(strlen(name) + 1);
	(void) strcpy(rs->rtc_sp->n_un.n_name, name);
	rs->rtc_sp->n_type = N_COMM;
	rs->rtc_sp->n_value = (long)_rtmalloc(rs->rtc_sp->n_value);
	return (rs->rtc_sp);
}

/*
 * Find a.out format symbol in the specified link map.  Unlike the sister
 * elf routine we re-calculate the symbols hash value for each link map
 * we're looking at.
 */
static struct nlist *
_aout_findsb(const char * aname, Rt_pmap *lm, int flag)
{
	const char *	name = aname;
	char *		cp;
	struct fshash *	p;
	int		i;
	struct nlist *	sp;
	unsigned long	hval = 0;

	PRF_MCOUNT(13, _aout_findsb);

#define	HASHMASK	0x7fffffff
#define	RTHS		126

	/*
	 * The name passed to us is in ELF format, thus it is necessary to
	 * map this back to the A_OUT format to compute the hash value (see
	 * mapping rules in _aout_lookup_sym()).  Basically the symbols are
	 * mapped according to whether a leading `.' exists.
	 *
	 *	elf symbol		a.out symbol
	 * i.	   .bar		->	   .bar		(LKUP_LDOT)
	 * ii.	   .nuts	->	    nuts
	 * iii.	    foo		->	   _foo
	 */
	if (*name == '.') {
		if (!(flag & LKUP_LDOT))
			name++;
	} else
		hval = '_';

	while (*name)
		hval = (hval << 1) + *name++;
	hval = hval & HASHMASK;

	i = hval % (AOUTDYN(lm)->v2->ld_buckets == 0 ? RTHS :
		AOUTDYN(lm)->v2->ld_buckets);
	p = LM2LP(lm)->lp_hash + i;

	if (p->fssymbno != -1)
		do {
			sp = &LM2LP(lm)->lp_symtab[p->fssymbno];
			cp = &LM2LP(lm)->lp_symstr[sp->n_un.n_strx];
			name = aname;
			if (*name == '.') {
				if (!(flag & LKUP_LDOT))
					name++;
			} else {
				cp++;
			}
			while (*name == *cp++) {
				if (*name++ == '\0')
					return (sp);	/* found */
			}
			if (p->next == 0)
				return (0);		/* not found */
			else
				continue;
		} while ((p = &LM2LP(lm)->lp_hash[p->next]) != 0);
	return (0);
}

/*
 * The symbol name we have been asked to look up is in A_OUT format, this
 * symbol is mapped to the appropriate ELF format which is the standard by
 * which symbols are passed around ld.so.1.  The symbols are mapped
 * according to whether a leading `_' or `.' exists.
 *
 *	a.out symbol		elf symbol
 * i.	   _foo		->	    foo
 * ii.	   .bar		->	   .bar		(LKUP_LDOT)
 * iii.	    nuts	->	   .nuts
 */
Elf32_Sym *
_aout_lookup_sym(const char * aname, long permit, Rt_pmap * init,
	Rt_pmap * list, Rt_pmap ** defined, int flag)
{
	char	name[PATH_MAX];

	PRF_MCOUNT(14, _aout_lookup_sym);
	DPRINTF(DBG_SYMBOL, (2, "rtld: _aout_lookup_sym(): %s\n", aname));

	if (*aname == '_')
		++aname;
	else if (*aname == '.')
		flag |= LKUP_LDOT;
	else {
		name[0] = '.';
		(void) strcpy(&name[1], aname);
		aname = name;
	}

	/*
	 * Call the generic lookup routine to cycle through the specified
	 * link maps.
	 */
	return (_lookup_sym(aname, permit, init, list, defined, flag));
}

/*
 * Symbol lookup for an a.out format module.
 */
/* ARGSUSED4 */
static Elf32_Sym *
_aout_find_sym(const char * aname, Rt_pmap * lm, Rt_pmap ** defined,
	int flag, unsigned long hash)
{
	struct nlist *	sp;

	PRF_MCOUNT(15, _aout_find_sym);
	DPRINTF(DBG_SYMBOL, (2, "rtld: _aout_find_sym(): %s (%d) file=%s\n",
		aname, flag, (NAME(lm) ? NAME(lm) : _proc_name)));

	if (sp = _aout_findsb(aname, lm, flag)) {
		if (sp->n_value != 0) {
			/*
			 * is it a common?
			 */
			if (sp->n_type == (N_EXT + N_UNDF)) {
				sp = _aout_find_com(sp, aname);
			}
			*defined = lm;
			return (_aout_symconvert(sp));
		}
	}

	/*
	 * If here, then no match was found.
	 */
	return ((Elf32_Sym *)0);
}

/*
 * Map in an a.out format object.
 * Takes an open file descriptor for the object to map and
 * its pathname; returns a pointer to a Rt_pmap structure
 * for this object, or 0 on error.
 */
/* ARGSUSED3 */
static Rt_pmap *
_aout_map_so(int fd, const char * pname, Fmap * fm, const char * profile,
	unsigned long permit)
{
	struct exec *	exec;		/* working area for object headers */
	caddr_t		addr;		/* mmap result temporary */
	struct link_dynamic *ld;	/* dynamic pointer of object mapped */
	size_t		size;		/* size of object */
	const char *	name;		/* actual name stored for pathname */
	Rt_pmap *	lm;		/* link map created */
	int		dz_fd;		/* File descriptor for anon memory */

	PRF_MCOUNT(16, _aout_map_so);
	/*
	 * Is object the executable?
	 */
	if (pname == (char *)0)
		name = _proc_name;
	else
		name = pname;

	/*
	 * Map text and allocate enough address space to fit the whole
	 * library.  Note that we map enough to catch the first symbol
	 * in the symbol table and thereby avoid an "lseek" & "read"
	 * pair to pick it up.
	 */
	/* LINTED */
	exec = (struct exec *)fm->fm_maddr;
	size = max(SIZE(*exec), N_SYMOFF(*exec) + sizeof (struct nlist));
	if ((addr = mmap(0, size, PROT_READ | PROT_EXEC, MAP_PRIVATE,
	    fd, 0)) == (caddr_t)-1) {
		_rtlasterr(Lstmsg_cmfl, _rt_name, _proc_name, name, errno);
		return (0);
	}

	DPRINTF(DBG_MEMORY, (2, Dbgmsg_pmff, addr, size, name));

	/*
	 * Grab the first symbol entry while we've got it mapped aligned
	 * to file addresses.  We assume that this symbol describes the
	 * object's link_dynamic.
	 */
	ld = (struct link_dynamic *)&addr[
		/* LINTED */
		((struct nlist *)&addr[N_SYMOFF(*exec)])->n_value];

	/*
	 * Map the initialized data portion of the file to the correct
	 * point in the range of allocated addresses.  This will leave
	 * some portion of the data segment "doubly mapped" on machines
	 * where the text/data relocation alignment is not on a page
	 * boundaries.  However, leaving the file mapped has the double
	 * advantage of both saving the munmap system call and of leaving
	 * us a contiguous chunk of address space devoted to the object --
	 * in case we need to unmap it all later.
	 */
	if (mmap((caddr_t)(addr + SROUND(exec->a_text)), (int) exec->a_data,
	    PROT_READ | PROT_WRITE | PROT_EXEC, MAP_FIXED | MAP_PRIVATE,
	    fd, (off_t) exec->a_text) == (caddr_t)-1) {
		_rtlasterr(Lstmsg_cmsg, _rt_name, _proc_name, name, errno);
		return (0);
	}

	DPRINTF(DBG_MEMORY, (2, Dbgmsg_smfo, (addr + SROUND(exec->a_text)),
		exec->a_data, exec->a_text));

	/*
	 * Allocate pages for the object's bss, if necessary.
	 */
	if (exec->a_bss != 0) {
		if ((dz_fd = _dz_open()) == DZ_UNAVAIL)
			goto error;
		if (mmap(addr + SROUND(exec->a_text) + exec->a_data,
		    (int) exec->a_bss,
		    PROT_READ | PROT_WRITE | PROT_EXEC, MAP_FIXED | MAP_PRIVATE,
		    dz_fd, 0) == (caddr_t)-1) {
			_rtlasterr(Lstmsg_cmdz, _rt_name, _proc_name, name,
				errno);
			goto error;
		}
		DPRINTF(DBG_MEMORY, (2, Dbgmsg_smfb,
			(addr + SROUND(exec->a_text) + exec->a_data),
			exec->a_bss, _dz_name));
	}

	/*
	 * Create link map structure for newly mapped shared object.
	 */
	ld->v2 = (struct link_dynamic_2 *)((int)ld->v2 + (int)addr);
	if (!(lm = _aout_new_lm(pname, ld, addr, size)))
		goto error;

	return (lm);

	/*
	 * Error returns: close off file and free address space.
	 */
error:
	(void) munmap((caddr_t) addr, size);
	return (0);
}

/*
 * Create a new Rt_pmap structure for an a.out format object and
 * initializes all values.
 */
static Rt_pmap *
_aout_new_lm(const char * pname, struct link_dynamic * ld,
	caddr_t addr, size_t size)
{
	Rt_pmap *	lm;
	caddr_t 	offset;

	PRF_MCOUNT(17, _aout_new_lm);
	DPRINTF(DBG_INIT, (2,
		"rtld: _aout_new_lm(): base=0x%x, name=%s\n",
		addr, (pname ? pname : _proc_name)));

	/*
	 * Allocate space.
	 */
	if ((lm = (Rt_pmap *)_rtmalloc(sizeof (Rt_pmap))) == 0)
		return (0);
	if ((AOUTPRV(lm) = (Rt_aoutp *)_rtmalloc(sizeof (Rt_aoutp))) == 0)
		return (0);
	if ((((Rt_aoutp *)AOUTPRV(lm))->lm_lpd = (struct ld_private *)_rtmalloc
	    (sizeof (struct ld_private))) == 0)
		return (0);

	/*
	 * All fields not filled in were set to 0 by _rtmalloc.
	 */
	NAME(lm) = (char *)pname;
	ADDR(lm) = (unsigned long)addr;
	BTTAIL(lm) = &BOUNDTO(lm);
	MSIZE(lm) = (unsigned long)size;
	SYMINTP(lm) = _aout_find_sym;
	REFLM(lm) = lm;
	FCT(lm) = &_aout_fct;

	/*
	 * Specific settings for a.out format.
	 */
	if (pname)
		offset = addr;
	else
		offset = (caddr_t)MAIN_BASE;

	ETEXT(lm) = (unsigned long)&offset[ld->v2->ld_text];

	AOUTDYN(lm) = ld;
	if ((RPATH(lm) = (char *)&offset[ld->v2->ld_rules]) == offset)
		RPATH(lm) = 0;
	LM2LP(lm)->lp_symbol_base = addr;
	/* LINTED */
	LM2LP(lm)->lp_plt = (struct jbind *)(&addr[JMPOFF(ld)]);
	LM2LP(lm)->lp_rp =
	/* LINTED */
	    (struct relocation_info *)(&offset[RELOCOFF(ld)]);
	/* LINTED */
	LM2LP(lm)->lp_hash = (struct fshash *)(&offset[HASHOFF(ld)]);
	/* LINTED */
	LM2LP(lm)->lp_symtab = (struct nlist *)(&offset[SYMOFF(ld)]);
	LM2LP(lm)->lp_symstr = &offset[STROFF(ld)];
	LM2LP(lm)->lp_textbase = offset;
	LM2LP(lm)->lp_refcnt++;
	LM2LP(lm)->lp_dlp = NULL;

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
_aout_set_prot(Rt_pmap * lm, int permission)
{
	int		prot;		/* protection setting */
	caddr_t		et;		/* cached _etext of object */
	size_t		size;		/* size of text segment */

	PRF_MCOUNT(18, _aout_set_prot);
	DPRINTF(DBG_INIT, (2,
	    "rtld: _aout_set_prot(): name=%s, permission=%d\n",
	    (NAME(lm) ? NAME(lm) : _proc_name), permission));

	et = (caddr_t)ETEXT(lm);
	size = PROUND((unsigned long)(et - TEXTBASE(lm)));
	prot = PROT_READ | PROT_EXEC | permission;
	if (mprotect((caddr_t)TEXTBASE(lm), size, prot) == -1) {
		_rtlasterr(Lstmsg_csps, _rt_name, _proc_name,
			(NAME(lm) ? NAME(lm) : _proc_name), errno);
		return (0);
	}
	return (1);
}

/*
 * In 4.x, a needed file or a dlopened file that was a simple file name
 * implied that the file be found in the present working directory.  To
 * simulate this lookup within the elf rules it is necessary to add a
 * preceeding `./' to the filename.
 */
static const char *
_aout_fix_name(const char * name)
{
	char *	cp;		/* temporary name pointer */

	/*
	 * If this is the main routine, just return.
	 */
	if (!name)
		return (0);

	/*
	 * Check for slash in name, if none, prepend "./",
	 * otherwise just return name given.
	 */
	for (cp = (char *)name; *cp; cp++) {
		if (*cp == '/')
			return (name);
	}

	if ((cp = (char *)_rtmalloc(strlen(name) + 3)) == 0)
		return (0);
	_rtsprintf(cp, "./%s", name);
	return ((const char *)cp);
}

/*
 * Build full pathname of shared object from the given directory name and
 * filename.
 */
static char *
_aout_get_so(char * dir, char * file)
{
	struct db *	dbp;
	char *		path = NULL;

	PRF_MCOUNT(19, _aout_get_so);
	if (dbp = lo_cache(dir)) {
		path = ask_db(dbp, file);
	}
	return (path);
}
