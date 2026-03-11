#ident	"@(#)lockinfo.c	1.1	91/10/11 SMI"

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
 * This file contains code for the crash functions: lockinfo.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/elf.h>
#include <sys/thread.h>
#include <sys/t_lock.h>
#include <sys/machparam.h>
#include "crash.h"

Elf32_Sym *lock_info, *lock_trace;

getlockinfo()
{
	int c;
	int locktrace_on = 0;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}

	if (!lock_trace)
		if ((lock_trace = symsrch("locktrace")) == NULL)
			error("locktrace not found in symbol table\n");

	if (!lock_info)
		if ((lock_info = symsrch("lockinfo")) == NULL)
			error("lockinfo not found in symbol table\n");

	readmem(lock_trace->st_value, 1, -1, &locktrace_on, sizeof (int),
					"lock trace");

	if (locktrace_on == 0) {
		fprintf(fp,
		    "Lock tracing not enabled, cannot display lockinfo list\n");
		return;
	}

	prlockinfo();
}

#define	HASHLOCKSIZE	((PAGESIZE-4)>>2)

prlockinfo()
{
	lockinfo_t **lockinfo;
	lockinfo_t *lip, lib;
	unsigned lockinfo_addr;
	int i;

	readmem(lock_info->st_value, 1, -1, &lockinfo_addr, sizeof (unsigned),
				"lock info address");
	if ((lockinfo =
	    (lockinfo_t **)malloc(HASHLOCKSIZE * sizeof (lockinfo_t *))) == 0) {
		fprintf(fp, "Could not allocate lockinfo array\n");
		return;
	}
	readmem(lockinfo_addr, 1, -1, lockinfo, sizeof (lockinfo),
				"lock info array");

	fprintf(fp, "HASHBUCKET	  OWNER	PC	SP	ID	TYPE\n");
	for (i = 0; i < HASHLOCKSIZE; i++) {
		for (lip = lockinfo[i]; lip != 0; ) {
			readmem(lip, 1, -1, &lib, sizeof (lib),
						"lockinfo buffer");
			fprintf(fp, "%d	%x	%x	%x	%d	%c\n",
			lib.hashbucket, lib.owner, lib.pc, lib.sp, lib.id,
			lib.type);
			lip = lib.next;
		}
	}
	free(lockinfo);
}
