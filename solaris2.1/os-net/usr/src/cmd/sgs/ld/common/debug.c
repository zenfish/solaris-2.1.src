/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)debug.c	1.2	92/07/14 SMI"

#include	<stdio.h>
#include	<dlfcn.h>
#include	"globals.h"
#include	"debug.h"

static int	dbg_error = 0;

#ifndef	DEBUG

void
/* ARGSUSED0 */
#ifdef	__STDC__
dbg_setup(CONST char * options)
#else
dbg_setup(options)
	CONST char * options;
#endif
{
	if (!dbg_error) {
		lderror(ERR_WARNING, "debugging is not enabled; "
			"recompile ld with -DDEBUG");
		dbg_error++;
	}
}

#else

int	dbg_mask;
void (*	dbg_call)(DBG_ndx, ...);

static CONST char
	* Dbg_libpath =	DBG_LIBPATH,
	* Dbg_setup =	DBG_SETUP,
	* Errmsg_updl =	"debugging disabled; unable to "
			"process debug library:\n\t%s";
void
#ifdef	__STDC__
dbg_setup(CONST char * options)
#else
dbg_setup(options)
	CONST char * options;
#endif
{
	void *	handle;
	void (* fptr)();

	if (dbg_error)
		return;

	/*
	 * Open the linker debugging library
	 */
	if ((handle = dlopen((char *)Dbg_libpath, RTLD_LAZY)) == NULL) {
		lderror(ERR_WARNING, Errmsg_updl, dlerror());
		dbg_error++;
		return;
	}

	/*
	 * Obtain the Dbg_setup() symbol
	 */
	if ((fptr = (void (*)())dlsym(handle, (char *)Dbg_setup)) == NULL) {
		lderror(ERR_WARNING, Errmsg_updl, dlerror());
		dbg_error++;
		return;
	}

	/*
	 * Call the debugging setup routine to initialize the mask and
	 * debug function array.
	 */
	(* fptr)(options, &dbg_mask, &dbg_call);
}
#endif
