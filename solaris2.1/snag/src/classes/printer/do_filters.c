/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)do_filters.c	1.4	92/06/18 SMI"

/*
 * do_filters
 *
 * This file has routines for adding/deleting/listing print filters
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


static
char *PS_filters[] = {
	"download",
	"dpost",
	"postdaisy",
	"postdmd",
	"postio",
	"postior",
	"postmd",
	"postplot",
	"postprint",
	"postreverse",
	"posttek",
	""
};

static int
add_filter(char *filtername, char *methodname)
{
	char lpfiltercmd[PRT_MAXSTRLEN];
	int err;

	/*
	 * Check to see if the filter is already there:
	 * (For Now, we are just going to add it anyway)
	 */

	sprintf(lpfiltercmd, "%s -f %s -F %s/%s.fd", PRT_LPFILTER,
			filtername, PRT_FILTERDIR, filtername);

	err = do_system(lpfiltercmd, methodname);

	return (err);
}

static int
del_filter(char *filtername, char *methodname)
{
	char lpfiltercmd[PRT_MAXSTRLEN];
	int err;

	/*
	 * Remove a filter via the "-x" switch to lpfilter
	 */

	sprintf(lpfiltercmd, "PRT_LPFILTER -f %s -x", filtername);

	err = do_system(lpfiltercmd, methodname);

	return (err);
}

/*
 * Restore (?) a filter
 */
static int
restore_filter(char *filtername, char *methodname)
{
	char lpfiltercmd[PRT_MAXSTRLEN];
	int err;

	/*
	 * Remove a filter via the "-x" switch to lpfilter
	 */

	sprintf(lpfiltercmd, "PRT_LPFILTER -f %s -x", filtername);

	err = do_system(lpfiltercmd, methodname);

	return (err);
}

static int
view_filter(char *filtername)
{
	char lpfiltercmd[PRT_MAXSTRLEN];
	int err;

	/*
	 * View a filter via the "-l" switch to lpfilter
	 */

	/*
	 * haven't implemented anything here yet
	 */

	return (ADM_SUCCESS);
}

static int
list_filters(char *methodname)
{
	char lpfiltercmd[PRT_MAXSTRLEN];
	int err;

	/*
	 * List all filters via the "-l" switch to lpfilter
	 */

	sprintf(lpfiltercmd, "PRT_LPFILTER -f all -l");

	err = do_system(lpfiltercmd, methodname);

	return (err);
}



int
setup_postscript_filters(char *methodname)
{
	char **filptr;
	int err;

	filptr = &PS_filters[0];
	while (strcmp(*filptr, "") != 0) {
		err = add_filter(*filptr++, methodname);
		if (err != ADM_SUCCESS) {
/*
 *			return (err);
 */
			return (ADM_SUCCESS);
		}
	}
	return (ADM_SUCCESS);
}

