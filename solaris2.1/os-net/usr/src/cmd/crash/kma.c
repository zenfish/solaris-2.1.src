#ident	"@(#)kma.c	1.3	92/01/16 SMI"		/* SVr4.0 1.1.1.1 */

/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *		Copyright (C) 1991  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 *		RESTRICTED RIGHTS LEGEND:
 *   Use, duplication, or disclosure by the Government is subject
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of
 *   the Rights in Technical Data and Computer Software clause at
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA
 *   FAR Supplement.
 */

/*
 * This file contains code for the crash function kmastat.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include <sys/elf.h>
#include "crash.h"

extern Elf32_Sym *Kmeminfo, *Km_pools;

static void	kmainit(), prkmastat();

kmeminfo_t kmem_info;

/* get arguments for kmastat function */
int
getkmastat()
{
	int c;

	kmainit();
	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	(void) redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	prkmastat();
	return (0);
}

/* print kernel memory allocator statistics */
static void
prkmastat()
{
	int	km_pools[KMEM_NCLASS];

	(void) kvm_read(kd, Kmeminfo->st_value, (char *)&kmem_info,
	    sizeof (kmeminfo_t));
	(void) kvm_read(kd, Km_pools->st_value, (char *)km_pools,
	    sizeof (km_pools));

	(void) fprintf(fp,
	"                       total bytes     total bytes\n");
	(void) fprintf(fp,
	"size        # pools       in pools       allocated     # failures\n");
	(void) fprintf(fp,
	"-----------------------------------------------------------------\n");

	(void) fprintf(fp,
	"small       %3u         %10u      %10u     %3u\n",
		km_pools[KMEM_SMALL], kmem_info.km_mem[KMEM_SMALL],
		kmem_info.km_alloc[KMEM_SMALL], kmem_info.km_fail[KMEM_SMALL]);
	(void) fprintf(fp,
	"big         %3u         %10u      %10u     %3u\n",
		km_pools[KMEM_LARGE], kmem_info.km_mem[KMEM_LARGE],
		kmem_info.km_alloc[KMEM_LARGE], kmem_info.km_fail[KMEM_LARGE]);
	(void) fprintf(fp,
	"outsize       -                  -      %10u     %3u\n",
		kmem_info.km_alloc[KMEM_OSIZE], kmem_info.km_fail[KMEM_OSIZE]);

	return;
}

/* initialization for namelist symbols */
static void
kmainit()
{
	static int kmainit_done = 0;

	if (kmainit_done)
		return;
	if (!Kmeminfo)
		if (!(Kmeminfo = symsrch("kmeminfo")))
			(void) error("kmeminfo not found in symbol table\n");
	if (!Km_pools)
		if (!(Km_pools = symsrch("Km_pools")))
			(void) error("Km_pools not found in symbol table\n");
	kmainit_done = 1;
	return;
}
