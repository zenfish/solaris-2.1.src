#ident "@(#)dlutil.c	1.4 91/07/07 LIBSUNOSI SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

/*
 * From Server code:
 *
 **** Initializing the table, library, and symbols **
 *
 *	fp = osi_opentbl ("MyTable");
 *	if (fp) {
 *
 *	    ** read the file and build a table of name -> library, etc **
 *	    ** for now, reading the file will be up to you until we    **
 *	    ** stardardize on a table format                           **
 *
 *	    for (i=0; i<NumberOfLibraryEntries; i++) {
 *		handle = osi_dlopen ("MySharedLibrary", mode);
 * #ifdef USE_DYNAMIC_LOADING
 *		init = osi_dlsym (handle, "_library_initialization_routine");
 * #else
 *		init = library_initialization_routine;
 * #endif USE_DYNAMIC_LOADING
 *		(*init)();
 *	    }
 *	    fclose (fp);
 *	}
 *
 **** from your clean-up or termination routine **
 *
 *	if (handle)
 *	    (void)osi_dlclose (handle);
 */

#include <stdio.h>
#include <dlfcn.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>

char    *tbldir = "/etc/openwin/etc/";
char    *libdir = "/etc/openwin/lib/";
char    *serverdir = "/lib/server/";
extern char *openwinhome;


/*
 * osi_opentbl() - search for tbl file and pass back open file descriptor
 *		files will be searched for in the following order:
 *			/etc/openwin/etc
 *			$OPENWINHOME/lib/server
 */
FILE *
osi_opentbl(tblfile)
  char *tblfile;
{
#ifdef USE_DYNAMIC_LOADING
  char tbl[256];        /* PFA */
  struct stat  statbuf;
 
    sprintf (tbl, "%s%s", tbldir, tblfile);
    if (stat(tbl, &statbuf) < 0) {
	sprintf (tbl, "%s%s%s", openwinhome, serverdir, tblfile);
        if (stat(tbl, &statbuf) < 0)
            return (NULL);
    }
    return (fopen (tbl, "r"));
#else
    return NULL;
#endif USE_DYNAMIC_LOADING
}


/*
 * osi_dlopen() - search for shared library and pass back dlopen handle
 *		libraries will be searched for in the following order:
 *			/etc/openwin/lib
 *			$OPENWINHOME/lib/server
 */
void *
osi_dlopen(libname, mode)
  char *libname;
  int  mode;
{
#ifdef USE_DYNAMIC_LOADING
  void *handle;
  struct stat  statbuf;
  char lib[256];        /* PFA */

    sprintf (lib, "%s%s", libdir, libname);
    if (stat(lib, &statbuf) < 0) {
	sprintf (lib, "%s%s%s", openwinhome, serverdir, libname);
        if (stat(lib, &statbuf) < 0)
            return (NULL);
    }
    handle = dlopen (lib, mode);
    if (!handle)
	osi_server_message(MESSAGE_ERROR, "osi_dlopen: %s: %s", lib, dlerror());
    return handle;
#else
    return NULL;
#endif USE_DYNAMIC_LOADING
}


/*
 * osi_dlsym() - find symbol in the shared library and return it up
 */
caddr_t
osi_dlsym(handle, func)
  void *handle;
  char *func;
{
#ifdef USE_DYNAMIC_LOADING
  caddr_t sym;

    if (handle) {
	sym = dlsym (handle, func);
	if (!sym)
	    osi_server_message(MESSAGE_ERROR, "osi_dlsym: %s: %s", func, dlerror());
    }
    return (sym);
#else
    return NULL;
#endif USE_DYNAMIC_LOADING
}


/*
 * osi_dlclose() - close the shared library
 */
int
osi_dlclose(handle)
  void *handle;
{
#ifdef USE_DYNAMIC_LOADING
    if (dlclose(handle)) {
	osi_server_message(MESSAGE_ERROR, "osi_dlclose: %s", dlerror());
	return 1;
    }
    return 0;
#else
    return 1;
#endif USE_DYNAMIC_LOADING
}

