#ident	"@(#)init.c	1.3	91/10/16 SMI"		/* SVr4.0 1.7.3.1 */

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
 * This file contains code for the crash initialization.
 */

#include <stdio.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/fcntl.h>
#include <sys/var.h>
#include <sys/proc.h>
#include "crash.h"

#define	VSIZE 160		/* version string length */

char	version[VSIZE];		/* version strings */
extern char *strtbl;		/* pointer to string table in symtab.c */
extern char *dumpfile;
extern char *namelist;
extern int active;		/* flag for active system */
extern Elf32_Sym *Panic, *Start;	/* namelist symbol pointers */

kvm_t *kd;
extern Elf32_Sym *V;

unsigned nproc, procv;
unsigned filev;
unsigned bufv;

extern char *namelist;


/* initialize buffers, symbols, and global variables for crash session */
int
init()
{
	int offset;
	Elf32_Sym *ts_symb = NULL;
	extern void sigint();
	extern kthread_id_t getcurthread();
	int magic;

	if ((mem = open(dumpfile, 0)) < 0)	/* open dump file */
		fatal("cannot open dump file %s\n", dumpfile);
	/*
	 * Set a flag if the dumpfile is of an active system.
	 */
	if (strcmp(dumpfile, "/dev/mem") == 0) {
		active = 1;
		dumpfile = NULL;
	}
	if ((kd = kvm_open(namelist, dumpfile, NULL, O_RDONLY, "crash"))
								== NULL)
		fatal("cannot open kvm - dump file %s\n", dumpfile);

	rdsymtab(); /* open and read the symbol table */

	/* check version */
	ts_symb = symsrch("version");
	if (ts_symb && (kvm_read(kd, ts_symb->st_value, version, VSIZE))
								!= VSIZE)
		fatal("could not process dumpfile with supplied namelist %s\n",
							namelist);

	if (!(V = symsrch("v")))
		fatal("var structure not found in symbol table\n");
	if (!(Start = symsrch("_start")))
		fatal("start not found in symbol table\n");
	if (!(symsrch("file")))
		fatal("file not found in symbol table\n");
	if (!(symsrch("proc_init")))
		fatal("proc not found in symbol table\n");
	readsym("proc_init", &procv, sizeof (int));
	readsym("nproc", &nproc, sizeof (int));
	readsym("file", &filev, sizeof (int));
	readsym("bufchain", &bufv, sizeof (int));
	if (!(Panic = symsrch("panicstr")))
		fatal("panicstr not found in symbol table\n");

	readmem((long)V->st_value, 1, -1, (char *)&vbuf,
		sizeof (vbuf), "var structure");

	Curthread = getcurthread();
	Procslot = getcurproc();

	/* setup break signal handling */
	if (signal(SIGINT, sigint) == SIG_IGN)
		signal(SIGINT, SIG_IGN);
}
