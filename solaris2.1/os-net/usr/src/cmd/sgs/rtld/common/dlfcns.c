/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)dlfcns.c	1.14	92/07/21 SMI"

/*
 * Programmatic interface to the run_time linker.
 */
#include	<string.h>
#include	<dlfcn.h>
#include	<signal.h>
#include	"thread.h"
#include	"externs.h"
#include	"dllib.h"
#include	"profile.h"

static int	valid_handle();

/*
 * Head of dlp free list.
 */
static Dl_obj *	fdlp = NULL;

/*
 * Bit mask for dlopen ids.
 */
static unsigned long id_mask = ~0UL;

/*
 * Return pointer to string describing last occurring error.
 * The notion of the last occurring error is cleared.
 */
#pragma weak dlerror = _dlerror

char *
_dlerror()
{
	char *	etmp;

	PRF_MCOUNT(20, _dlerror);
	etmp = _rt_error;
	DPRINTF(DBG_USER, (2, "rtld: dlerror(): %s\n", etmp ? etmp :
		"(no error)"));
	_rt_error = (char *)0;
	return (etmp);
}

/*
 * Open a shared object.  Uses rtld to map the object into the process'
 * address space and maintains a list of known objects. On success, returns
 * a pointer to the structure containing information about the newly added
 * object. On failure, returns a null pointer.
 */
#pragma weak dlopen = _dlopen

static void *	__dlopen(const char *, int, unsigned int);

static Dl_obj *	new_dlp();
static void	dl_delete(Dl_obj *, int);

void *
_dlopen(const char * path, int mode)
{
	void *	error;

#ifdef	XXXX
	(void) sigprocmask(SIG_BLOCK, &_iset, &_oset);
	_rt_rw_enter(&_rt_rwlock, RW_WRITER);
#endif
	error = __dlopen(path, mode, _caller());
	_dz_close();
#ifdef	XXXX
	_rt_rw_exit(&_rt_rwlock);
	(void) sigprocmask(SIG_SETMASK, &_oset, NULL);
#endif
	return (error);
}

static void *
__dlopen(const char * path, int mode, unsigned int cpc)
{
	Rt_pmap *	clm, * lmp = NULL;
	Dl_obj *	dlp;
	const char *	name;
	unsigned long	permit;

	PRF_MCOUNT(21, __dlopen);
	DPRINTF(DBG_USER, (2, "rtld: dlopen(): file=%s, mode=%d\n",
		path ? path : _zero_str, mode));

	mode &= ~RTLD_GLOBAL;
	if (mode != RTLD_LAZY && mode != RTLD_NOW) {
		_rtlasterr("%s: %s: dlopen: illegal mode %d", _rt_name,
			_proc_name, mode);
		return (0);
	}
	if (path && *path == '\0') {
		_rtlasterr("%s: %s: dlopen: illegal pathname", _rt_name,
			_proc_name);
		return (0);
	}

	/*
	 * Determine whether we already have a link map for this object.
	 * If a null path, then we're operating on "main".
	 */
	if (!path)
		lmp = _lm_head;
	else
		lmp = _is_so_loaded(path);

	/*
	 * Assign a permit id for this dlopen invocation.
	 */
	if (!lmp || !DLP(lmp)) {
		for (permit = 01; permit != 0; permit = permit << 1) {
			if (permit & id_mask) {
				id_mask &= ~permit;
				break;
			}
		}
	} else
		permit = DLP(lmp)->dl_id;
	if (permit == 0) {
		_rtlasterr("%s: %s: dlopen: exceeded allowable number of "
		    "dlopened objects", _rt_name, _proc_name);
		return (0);
	}

	/*
	 * We have already loaded this object.  If already dlopened just
	 * increment reference count.  Otherwise create new dlp struct
	 * for this object.
	 */
	if (lmp) {
		dlp = DLP(lmp);
		if (dlp) {
			dlp->dl_refcnt++;
			DPRINTF(DBG_USER, (2, "rtld: dlopen(): file=%s, "
				"dl_refcnt=%d\n", path ? path : _zero_str,
				dlp->dl_refcnt));
		} else
			dlp = new_dlp(lmp, permit);
		return ((void *)dlp);
	}

	/*
	 * Determine who called us.  The caller address is determined from
	 * the _caller() call in _dlopen().  The link map of the caller
	 * must be passed to _load_so() so that the appropriate search rules
	 * (4.x or 5.0) are used to locate any dependencies.  Also, if we've
	 * been called from a 4.x module it may be necessary to fix the
	 * specified pathname so that it conforms with the 5.0 elf rules.
	 */
	for (clm = 0, lmp = _lm_head; lmp; lmp = (Rt_pmap *)NEXT(lmp)) {
		if ((cpc > ADDR(lmp)) &&
		    (cpc < (ADDR(lmp) + MSIZE(lmp)))) {
			clm = lmp;
			break;
		}
	}

	/*
	 * If we can not figure out the calling link-map assume it's "main".
	 */
	if (!clm)
		clm = _lm_head;

	DPRINTF(DBG_USER, (2, "rtld: dlopen(): dlopened from %s\n",
		(NAME(clm) ? NAME(clm) : _proc_name)));

	if (LM_FIX_NAME(clm))
		name = LM_FIX_NAME(clm)(path);
	else
		name = path;

	/*
	 * Don't have it - so add it.
	 */
	if ((lmp = _load_so(name, clm, permit)) == (Rt_pmap *)0) {
		id_mask |= permit;
		return (0);
	}
	PERMIT(lmp) = permit;

	/*
	 * Add needed shared objects to end of link-map list.
	 */
	if (_analyze_so(lmp, mode) == 0) {
		id_mask |= permit;
		return (0);
	}

	/*
	 * Create new dlp for this object.
	 */
	if ((dlp = new_dlp(lmp, permit)) == (Dl_obj *)0) {
		_rt_cleanup(0);
		return (0);
	}

	/*
	 * Invoke any .init sections.
	 */
#ifdef	XXXX
	_rt_rw_exit(&_rt_rwlock);
	(void) sigprocmask(SIG_SETMASK, &_oset, NULL);
#endif
	_rt_init(lmp);
#ifdef	XXXX
	(void) sigprocmask(SIG_BLOCK, &_iset, &_oset);
	_rt_rw_enter(&_rt_rwlock, RW_WRITER);
#endif
	return ((void *)dlp);
}

/*
 * Create new dlp for this dlopened object.  Create a list
 * of pointers to dependent (needed) link-map structures
 * with dlopened object's link-map at the head of the list.
 */
static Dl_obj *
new_dlp(Rt_pmap * lmp, unsigned long permit)
{
	Dl_obj *	dlp;		/* newly made dlp */
	Lm_list *	wdlmp;		/* dependent list walker */
	Lm_list *	dlmp;		/* head of dependent list */

	PRF_MCOUNT(22, new_dlp);
	DPRINTF(DBG_USER, (2, "rtld: new_dlp(): file=%s: permit=0x%x\n",
		(NAME(lmp) ? NAME(lmp) : _proc_name), permit));

	/*
	 * Increment COUNT of this dlopened object, and it's
	 * REFLM if there is one.
	 */
	COUNT(lmp)++;
	if (REFLM(lmp) != lmp)
		COUNT(REFLM(lmp))++;

	/*
	 * Take dlp off the free list if there is one to take.
	 * Otherwise create a new one.
	 */
	if ((dlp = fdlp) != 0) {
		fdlp = dlp->dl_next;
	} else
		if ((dlp = (Dl_obj *)_rtmalloc(sizeof (Dl_obj))) == 0)
			return (0);
	DLP(lmp) = dlp;
	dlp->dl_refcnt = 1;
	dlp->dl_id = permit;
	dlp->dl_magic = DL_MAGIC;
	dlp->dl_cigam = DL_CIGAM;
	dlp->dl_next = NULL;

	/*
	 * Create head node for the dependent link-map list.
	 * The head node holds link-map of this dlopened object.
	 */
	if ((dlmp = (Lm_list *)_rtmalloc(sizeof (Lm_list))) == 0) {
		(void) dl_delete(dlp, 0);
		return (0);
	}
	dlp->dl_lmps = dlmp;
	dlmp->l_lmp = lmp;
	dlmp->l_next = NULL;

	/*
	 * Loop through the needed list and add their link-map pointers
	 * to the dependent link-map list.
	 */
	for (wdlmp = dlmp; wdlmp; wdlmp = wdlmp->l_next) {
		if (!(LM_LD_NEEDED(wdlmp->l_lmp)(wdlmp->l_lmp, 0, dlp,
		    &wdlmp))) {
			(void) dl_delete(dlp, 0);
			return (0);
		}
	}
	return (dlp);
}

/*
 * If nlmp is not already on the dependent link-map list for this
 * dlopened object, then add it and increment it's COUNT.
 */
int
_dl_listadd(Rt_pmap * nlmp, Dl_obj * dlp, Lm_list ** dlmp)
{
	Lm_list *	wdlmp;

	PRF_MCOUNT(23, _dl_listadd);
	DPRINTF(DBG_USER, (2, "rtld: _dl_listadd():  file=%s\n",
	    (NAME(nlmp) ? NAME(nlmp) : _proc_name)));

	/*
	 * Check if already on the dependent link-map list.
	 */
	for (wdlmp = dlp->dl_lmps; wdlmp; wdlmp = wdlmp->l_next) {
		if (nlmp == wdlmp->l_lmp) {
			return (1);
		}
	}

	/*
	 * It is not already on the list so add it and increment
	 * it's COUNT.
	 */
	if ((wdlmp = (Lm_list *)_rtmalloc(sizeof (Lm_list))) == 0)
		return (0);
	(*dlmp)->l_next = wdlmp;
	wdlmp->l_lmp = nlmp;
	wdlmp->l_next = NULL;
	*dlmp = wdlmp;
	COUNT(nlmp)++;
	DPRINTF(DBG_USER, (2, "rtld: _dl_listadd(); %s(%d): boundto %s\n",
	    NAME(nlmp) ? NAME(nlmp) : _proc_name, COUNT(nlmp),
	    NAME(dlp->dl_lmps->l_lmp) ? NAME(dlp->dl_lmps->l_lmp) :
	    _proc_name));

	/*
	 * If there is a REFLM then increment it's COUNT as well.
	 */
	if (REFLM(nlmp) != nlmp) {
		COUNT(REFLM(nlmp))++;
		DPRINTF(DBG_USER, (2,
		    "rtld: _dl_listadd(); REFLM(%s)(%d): boundto %s\n",
		    NAME(REFLM(nlmp)) ? NAME(REFLM(nlmp))
		    : _proc_name, COUNT(REFLM(nlmp)),
		    NAME(dlp->dl_lmps->l_lmp) ? NAME(dlp->dl_lmps->l_lmp) :
		    _proc_name));
	}
	return (1);
}

/*
 * Search for the given symbol in the shared object specified and in all
 * objects in the specified object's needed list.  Returns the address
 * of the symbol if found; else 0.
 */
#pragma weak dlsym = _dlsym

static void *	__dlsym(void *, char *);

void *
_dlsym(void * handle, char * name)
{
	void *	error;

#ifdef	XXXX
	_rt_rw_enter(&_rt_rwlock, RW_READER);
#endif
	error = __dlsym(handle, name);
	_dz_close();
#ifdef	XXXX
	_rt_rw_exit(&_rt_rwlock);
#endif
	return (error);
}

static void *
__dlsym(void * handle, char * name)
{
	unsigned long	permit;
	Rt_pmap *	lmp;
	Elf32_Sym *	sym;
	unsigned int	addr;
	Lm_list *	dlmp;
	Dl_obj *	dlp = (Dl_obj *)handle;

	PRF_MCOUNT(24, __dlsym);

	if (!valid_handle(dlp))
		return (0);

	DPRINTF(DBG_USER, (2, "rtld: dlsym(): handle=0x%x(%s) name=%s\n",
		handle, NAME(dlp->dl_lmps->l_lmp) ?
		NAME(dlp->dl_lmps->l_lmp) : _proc_name,
		name ? name : _zero_str));

	/*
	 * For each object on list, lookup name in that object's symbol table.
	 */
	permit = dlp->dl_id;
	for (dlmp = dlp->dl_lmps; dlmp; dlmp = dlmp->l_next) {
		if ((sym = LM_LOOKUP_SYM(dlmp->l_lmp)(name, permit,
		    dlmp->l_lmp, 0, &lmp, LKUP_DEFT)) != (Elf32_Sym *)0)
			break;
	}
	if (!sym) {
		_rtlasterr("%s: %s: dlsym: can't find symbol %s",
			_rt_name, _proc_name, name);
		return (0);
	}
	addr = sym->st_value;
	if (NAME(lmp))
		addr += ADDR(lmp);
	return ((void *)addr);
}

/*
 * Close the shared object associated with handle
 * Returns 0 on success, 1 on failure.
 */
#pragma weak dlclose = _dlclose

static int 	__dlclose(void *);

int
_dlclose(void * handle)
{
	int 	error;

#ifdef	XXXX
	(void) sigprocmask(SIG_BLOCK, &_iset, &_oset);
	_rt_rw_enter(&_rt_rwlock, RW_WRITER);
#endif
	error = __dlclose(handle);
	_dz_close();
#ifdef	XXXX
	_rt_rw_exit(&_rt_rwlock);
	(void) sigprocmask(SIG_SETMASK, &_oset, NULL);
#endif
	return (error);
}

static int
__dlclose(void * handle)
{
	Dl_obj *	dlp = (Dl_obj *)handle;

	PRF_MCOUNT(25, __dlclose);

	if (!valid_handle(dlp))
		return (1);

	DPRINTF(DBG_USER, (2, "rtld: dlclose(): handle=0x%x(%s)\n", handle,
		NAME(dlp->dl_lmps->l_lmp) ?
		NAME(dlp->dl_lmps->l_lmp) : _proc_name));

	/*
	 * Decrement reference counts of this object.
	 */
	if (--(dlp->dl_refcnt)) {
		return (0);
	}

	(void) dl_delete(dlp, 1);
	return (0);
}

/*
 * Loop through all objects on the dependent link-map list and decrement
 * their COUNT.  Free dlp, but save the permit and indicate in the
 * effected link-maps that we are deleting/changing their PERMIT field.
 * The _fini sections are called in _rt_cleanup so we must leave permit
 * in the link-maps until we return.  Called _rt_cleanup to loop through
 * all the link-maps and remove all the ones that are no longer in use.
 * Clear the permit from effected link-maps when _rt_cleanup returns.
 */
static void
dl_delete(Dl_obj * dlp, int dofini)
{
	Lm_list *	dlmp, * btp;
	Rt_pmap *	lmp;
	unsigned long	permit;

	PRF_MCOUNT(26, dl_delete);
	DPRINTF(DBG_USER, (2, "rtld: dl_delete(): free: %s\n",
	    (NAME(dlp->dl_lmps->l_lmp) ? NAME(dlp->dl_lmps->l_lmp)
	    : _proc_name)));

	/*
	 * Go through the dependency list and decrement their COUNT.
	 */
	for (dlmp = dlp->dl_lmps; dlmp; dlmp = dlmp->l_next) {
		lmp = dlmp->l_lmp;
		if ((--COUNT(lmp)) <= 0)
			if (REFLM(lmp) != lmp)
				--COUNT(REFLM(lmp));
		DELPERMIT(lmp) = 1;
		DPRINTF(DBG_USER, (2, "rtld: dl_delete(): %s: dlcount=%d\n",
		    (NAME(lmp) ? NAME(lmp) : _proc_name), COUNT(lmp)));
	}

	/*
	 * Free dlp.
	 */
	permit = dlp->dl_id;
	DLP(dlp->dl_lmps->l_lmp) = NULL;
	dlp->dl_magic = 0;
	dlp->dl_cigam = 0;
	dlp->dl_id = 0;
	dlp->dl_next = fdlp;
	fdlp = dlp;

	_rt_cleanup(dofini);

	/*
	 * Delete this permit from all link-maps that had it set.
	 */
	for (lmp = _lm_head; lmp; lmp = (Rt_pmap *)NEXT(lmp)) {
		if (DELPERMIT(lmp)) {
			PERMIT(lmp) &= ~permit;

			/*
			 * Check if PERMIT bit has gone to zero.  If it
			 * has we assume there is a circular dependency
			 * here so free boundto and call _rt_cleanup
			 * again if COUNT has gone to zero.
			 */
			if (!PERMIT(lmp)) {
				for (btp = BOUNDTO(lmp); btp;
				    btp = btp->l_next) {
					--COUNT(btp->l_lmp);
					DPRINTF(DBG_USER, (2,
					    "rtld: dlclose(): %s: refcnt=%d\n",
					    (NAME(btp->l_lmp) ? NAME(btp->l_lmp)
					    : _proc_name), COUNT(btp->l_lmp)));
				}
				BOUNDTO(lmp) = (Lm_list *)0;
				_rt_cleanup(dofini);
			}
			DELPERMIT(lmp) = 0;
		}
	}
	id_mask |= permit;
}

/*
 * Sanity check a program-provided dlp handle.
 */
static int
valid_handle(dlp)
	Dl_obj *	dlp;
{
	PRF_MCOUNT(27, valid_handle);

	if (dlp) {
		if ((dlp->dl_magic == DL_MAGIC) &&
		    (dlp->dl_cigam == DL_CIGAM) &&
		    (dlp->dl_refcnt != 0) &&
		    (dlp->dl_lmps != NULL))
			return (1);
	}
	_rtlasterr("%s: %s: invalid handle", _rt_name, _proc_name);
	return (0);
}
