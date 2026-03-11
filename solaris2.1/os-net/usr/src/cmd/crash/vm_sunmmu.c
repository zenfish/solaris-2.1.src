#ident	"@(#)vm_sunmmu.c	1.2	92/07/14 SMI"

/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * This file contains code for the crash functions that deal with
 * the sunmmu as used in sun4c and sun4 kernel architecture machines.
 */

#include <stdio.h>
#include <sys/types.h>
#define	_KERNEL
#include <vm/hat.h>
#include <vm/hat_sunm.h>
#include <sys/pte.h>
#undef	_KERNEL
#include "crash.h"

gethat()
{
	char c;
	unsigned long addr = -1;
	int all = 0;

	optind = 1;
	while ((c = getopt(argcnt, args, "aw:")) != EOF) {
		switch (c) {
			case 'a' :	all = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	fprintf(fp, "OP       AS       NEXT\n");
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			prhat(all, addr);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prhat(all, addr)
int all;
unsigned long addr;
{
	struct hat hbuf;

	do {
		readmem(addr, 1, -1, &hbuf, sizeof (hbuf), "hat entry");
		fprintf(fp, "%8-x %8-x %8-x\n",
			hbuf.hat_op, hbuf.hat_as, hbuf.hat_next);
		fprintf(fp, "\tSUNM: CTX      PMGRPS   SMGRPS   PGMLDCNT\n");
		fprintf(fp, "\t      %8-x %8-x %8-x %8-x\n",
			hbuf.hat_data[0], hbuf.hat_data[1],
			hbuf.hat_data[2], hbuf.hat_data[3]);
		addr = (unsigned)hbuf.hat_next;
	} while (all && (addr != NULL));
}

getctx()
{
	char c;
	unsigned long addr = -1;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	fprintf(fp, "LOCK     CLEAN    NUM      TIME     AS\n");
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			prctx(addr);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prctx(addr)
unsigned long addr;
{
	struct ctx cbuf;

	readmem(addr, 1, -1, &cbuf, sizeof (cbuf), "ctx entry");
	fprintf(fp, "%8-x %8-x %8-d %8-d %8-x\n",
		cbuf.c_lock, cbuf.c_clean, cbuf.c_num,
		cbuf.c_time, cbuf.c_as);
}

getsmgrp()
{
	char c;
	unsigned long addr = -1;
	int all = 0;

	optind = 1;
	while ((c = getopt(argcnt, args, "aw:")) != EOF) {
		switch (c) {
			case 'a' :	all = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	fprintf(fp, "LOCK     NUM      KEEPCNT  AS       BASE\n");
	fprintf(fp, "\tNEXT     PREV     SME\n");
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			prsmgrp(all, addr);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prsmgrp(all, addr)
int all;
unsigned long addr;
{
	struct smgrp sbuf;

	do {
		readmem(addr, 1, -1, &sbuf, sizeof (sbuf), "smgrp entry");
		fprintf(fp, "%8-x %8-d %8-d %8-x %8-x\n",
			sbuf.smg_lock, sbuf.smg_num, sbuf.smg_keepcnt,
			sbuf.smg_as, sbuf.smg_base);
		fprintf(fp, "\t%8-x %8-x %8-x\n",
			sbuf.smg_next, sbuf.smg_prev, sbuf.smg_sme);
		addr = (unsigned)sbuf.smg_next;
	} while (all && (addr != NULL));
}

getpmgrp()
{
	char c;
	unsigned long addr = -1;
	int all = 0;

	optind = 1;
	while ((c = getopt(argcnt, args, "aw:")) != EOF) {
		switch (c) {
			case 'a' :	all = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	fprintf(fp, "LOCK     MAPPED   NUM      KEEPCNT  AS       BASE\n");
	fprintf(fp, "\tNEXT     PREV      HME      PTE     SME\n");
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			prpmgrp(all, addr);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prpmgrp(all, addr)
int all;
unsigned long addr;
{
	struct pmgrp pbuf;

	do {
		readmem(addr, 1, -1, &pbuf, sizeof (pbuf), "pmgrp entry");
		fprintf(fp, "%8-x %8-d %8-d %8-d %8-x %8-x\n",
			pbuf.pmg_lock, pbuf.pmg_mapped, pbuf.pmg_num,
			pbuf.pmg_keepcnt, pbuf.pmg_as, pbuf.pmg_base);
		fprintf(fp, "\t%8-x %8-x %8-x %8-x %8-x\n",
			pbuf.pmg_next, pbuf.pmg_prev, pbuf.pmg_hme,
			pbuf.pmg_pte, pbuf.pmg_sme);
		addr = (unsigned)pbuf.pmg_next;
	} while (all && (addr != NULL));
}

getsment()
{
	char c;
	unsigned long addr = -1;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	fprintf(fp, "PMG      VALID\n");
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			prsment(addr);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prsment(addr)
unsigned long addr;
{
	struct sment sbuf;

	readmem(addr, 1, -1, &sbuf, sizeof (sbuf), "sment entry");
	fprintf(fp, "%8-x %8-d\n",
		sbuf.sme_pmg, sbuf.sme_valid);
}


getpte()
{
	char c;
	unsigned long addr = -1;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	fprintf(fp, "VALID    PROT     NC       TYPE     REF      MOD      PFNUM\n");
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind++], 'h')) == -1)
				continue;
			prpte(addr);
		} while (args[optind]);
	} else longjmp(syn, 0);
}

prpte(addr)
unsigned long addr;
{
	struct pte pbuf;

	readmem(addr, 1, -1, &pbuf, sizeof (pbuf), "pte entry");
	fprintf(fp, "%8-x %8-x %8-x %8-x %8-x %8-x %8-d\n",
		pbuf.pg_v, pbuf.pg_prot, pbuf.pg_nc, pbuf.pg_type,
		pbuf.pg_r, pbuf.pg_m, pbuf.pg_pfnum);
}
