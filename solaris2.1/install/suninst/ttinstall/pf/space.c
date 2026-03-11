/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)space.c 1.5 92/06/22"
#endif

#include <stdio.h>
#include <signal.h>
#include <sys/param.h>
#include <fcntl.h>
#include <locale.h>
#include <libintl.h>
#include "func.h"
#include "install.h"

extern LocalFS	lfs[];

int
set_space_used(char* fsname, int fssize)
{
	int i;
	static float    Overhead = 1.15;


	for (i = 0; i < N_LOCAL_FS; i++) {
		if (strncmp(fsname, lfs[i].mnt_pt, strlen(fsname)) == 0) {
			lfs[i].reqd = (fssize * KBYTE) / Overhead;  
       	       		return(NOERR);
		}
	}

	return (ERROR);
}

void
print_time_estimate()
{
    Product        *prod = get_current_product();
    int             npkgs = walklist(prod->packages, package_selected);
    float           t_per_pkg = 1.1;
    float           ttime = ((float) npkgs) * t_per_pkg;
    int             hrs = ttime / 60.0;
    int             min = ((int) ttime) % 60;

        if (hrs > 0)
            (void) fprintf(stdout, gettext(
"Starting install... done in approximately %-d hour%c and %-d minutes...\n")
				, hrs, (hrs > 1 ? 's' : '\0'), min);
        else
            (void) fprintf(stdout, gettext(
        "Starting install... done in approximately %-d minutes...\n"), min);

        (void) fflush(stdout);
} 

