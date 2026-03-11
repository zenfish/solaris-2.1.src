/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)setup.c	1.6	92/07/21 SMI"

/*
 * Run time linker common setup.
 *
 * Called from _rt_setup to get the process going at startup.
 */
#include	<string.h>
#include	<unistd.h>
#include	"rtld.h"
#include	"externs.h"
#include	"profile.h"

extern char **	_envp;

int
_setup(Rt_pmap * lm, int mode)
{
	Listnode *	lnp;
	Rt_pmap *	nlm;
	Rt_pmap *	tlm;
	char *		name;
	char **		addr;
	Elf32_Sym *	sym;

	/*
	 * If we are running setuid/setgid, build the list of trusted
	 * directories.
	 */
	if (_rt_secure && RPATH(lm))
		_trusted = _make_dir_list(RPATH(lm));

	/*
	 * Providing this isn't a secure executable, map in any preloadable
	 * shared objects.  Note, it is valid to preload a 4.x shared object
	 * with a 5.0 executable (or visa-versa), as this functionality is
	 * required by ldd(1).
	 */
	if (!_rt_secure) {
		for (LIST_TRAVERSE(&_preload_list, lnp, name))
			if (_is_so_loaded(name) == 0) {
				if ((tlm = _load_so(name, lm, ~0UL)) == 0)
					if (!_rt_tracing)
						return (0);
				PERMIT(tlm) = PERMIT(lm);
			}
	}

	/*
	 * Load all dependent (needed) objects.
	 */
	if (_analyze_so(lm, mode) == 0)
		return (0);

	/*
	 * Add one to reference count for each object loaded
	 * through main to ensure object is not delete as a
	 * result of a dlclose.
	 */
	for (tlm = lm; tlm; tlm = (Rt_pmap *)NEXT(tlm)) {
		COUNT(tlm)++;
	}

	/*
	 * Lookup up _environ symbol for getenv() support in .init sections.
	 */
	if (sym = LM_LOOKUP_SYM(lm)("_environ", PERMIT(lm), 0, lm, &nlm,
	    LKUP_DEFT)) {
		addr = (char **)sym->st_value;
		if (NAME(nlm))
			addr = (char **)((int)addr + (int)ADDR(nlm));
		*addr = (char *)_envp;
	}

	_rt_init(lm);
	_dz_close();
	return (1);
}
