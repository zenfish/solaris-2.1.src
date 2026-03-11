#ident	"@(#)callout.c	1.7	92/07/14 SMI"		/* SVr4.0 1.8 */

/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *		Copyright (C) 1986,1991  Sun Microsystems, Inc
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
 * This file contains code for the crash function callout.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/thread.h>
#include <sys/t_lock.h>
#include <sys/callo.h>
#include <sys/elf.h>
#include "crash.h"

/* get arguments for callout function */
int
getcallout()
{
	int c;
	int lock = 0;
	Elf32_Sym *callout, *calllim;	/* namelist symbol pointer */

	optind = 1;
	while ((c = getopt(argcnt, args, "lw:")) != EOF) {
		switch (c) {
			case 'l' :	lock = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}

	if (!(callout = symsrch("callout")))
		error("callout not found in symbol table\n");
	if (!(calllim = symsrch("calllimit")))
		error("calllimit not found in symbol table\n");

	fprintf(fp, "FUNCTION        ARGUMENT    TIME      ID\n");
	if (args[optind])
		longjmp(syn, 0);
	else prcallout(callout, calllim, lock);
}

int
prcallout(callout, calllim, lock)
Elf32_Sym *callout, *calllim;
int lock;
{
	struct callo callbuf;
	kmutex_t mt;
	caddr_t callop;
	int   limit, i;
	char *name, *kobj_getsymname();

	callop = (caddr_t)callout->st_value;
	kvm_read(kd, (u_long)callop, (char *)&callop, sizeof (callop));
	kvm_read(kd, calllim->st_value, (char *)&limit, sizeof (limit));
	for (i = 0; i < limit; i++) {
		if (kvm_read(kd, (u_long)callop, (char *)&callbuf,
		    sizeof (callbuf)) != sizeof (callbuf))
			error("read error on callout table\n");
		if (!(name = kobj_getsymname((unsigned long)callbuf.c_func)))
			error("%8x does not match in symbol table\n",
				callbuf.c_func);
		else fprintf(fp, "%-15s", name);
		fprintf(fp, " %08lx  %5u  %5u\n",
			callbuf.c_arg,
			callbuf.c_time,
			callbuf.c_id);
		callop += sizeof (callbuf);
		if (lock) {
			if (callbuf.c_mutex == NULL)
				fprintf(fp, "\tc_mutex pointer is NULL\n");
			else {
				readmem(callbuf.c_mutex, 1, -1, &mt,
				    sizeof (mt), "callbuf.c_mutex");
				fprintf(fp, "\tc_mutex:");
				prmutex(&mt);
			}
		}
	}
}
