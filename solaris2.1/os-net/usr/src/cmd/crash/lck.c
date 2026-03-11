#ident	"@(#)lck.c	1.3	91/11/12 SMI"		/* SVr4.0 1.9.4.1 */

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
 * This file contains code for the crash function lck.
 */

#include <stdio.h>
#include <fcntl.h>
#include <nlist.h>
#include <sys/types.h>
#include <sys/var.h>
#include <sys/proc.h>
#include <sys/vnode.h>
#include <sys/flock.h>
#include <sys/elf.h>
#include <sys/fs/ufs_inode.h>
#include "crash.h"

static Elf32_Sym *Flckinfo, *Sleeplcks;	/* namelist symbol */
extern struct nlist i_head;
struct procid {				/* effective and sys ids */
	pid_t epid;
	long sysid;
	int valid;
};

struct procid *procptr;		/* pointer to procid structure */

/* get effective and sys ids into table */
int
getprocid()
{
	struct proc *prp, prbuf;
	struct pid pid;
	static int lckinit = 0;
	register i;
	proc_t *slot_to_proc();

	if(lckinit == 0) {
		procptr = (struct procid *)malloc((unsigned)
			(sizeof (struct procid) * vbuf.v_proc));
		lckinit = 1;
	}

	for (i = 0; i < vbuf.v_proc; i++) {
		prp = slot_to_proc(i);
		if (prp == NULL)
			procptr[i].valid = 0;
		else {
			readmem((long)prp,1, -1,(char *)&prbuf,sizeof (proc_t),
				"proc table");
			readmem((long)prbuf.p_pidp,1,-1,
				(char *)&pid,sizeof(struct pid), "pid table");
			procptr[i].epid = prbuf.p_epid;
			procptr[i].sysid = prbuf.p_sysid;
			procptr[i].valid = 1;
		}
	}
}

/* find process with same id and sys id */
int
findproc(pid,sysid)
pid_t pid;
short sysid;
{
	int slot;

	for (slot = 0; slot < vbuf.v_proc; slot++) 
		if ((procptr[slot].valid) &&
		    (procptr[slot].epid == pid) &&
		    (procptr[slot].sysid == sysid))
			return slot;
	return(-1);
}

/* get arguments for lck function */
int
getlcks()
{
	int slot = -1;
	int phys = 0;
	int all = 0;
	long addr = -1;
	long arg1 = -1;
	long arg2 = -1;
	int c;
	struct flckinfo infobuf;

	if (!Flckinfo)
		if (!(Flckinfo = symsrch("flckinfo")))
			error("flckinfo not found in symbol table\n");
	if (!Sleeplcks)
		if (!(Sleeplcks = symsrch("sleeplcks")))
			error("sleeplcks not found in symbol table\n");
	optind = 1;
	while ((c = getopt(argcnt, args, "epw:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			case 'p' :	phys = 1;
					break;
			case 'e' :	all = 1;
					break;
			default  :	longjmp(syn, 0);
		}
	}
	getprocid();
	readmem((long)Flckinfo->st_value, 1, -1, (char *)&infobuf,
		sizeof (infobuf), "flckinfo table");
	fprintf(fp, "\nAdministrative Info:\n");
	fprintf(fp, "Currently_in_use  Total_used\n");
	fprintf(fp, "     %5d             %5d\n\n",
		infobuf.reccnt,
		infobuf.rectot);
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind], 'h')) == -1)
				error("\n");
			fprintf(fp, "TYP WHENCE  START    LEN    EPID  SYSID STAT     PREV     NEXT\n");
			prlcks(phys, addr);
		} while (args[++optind]);
	} else 
		prilcks();
}

/* print lock information relative to ufs_inodes (default) */
int
prilcks()
{
	struct	filock	*actptr,*slptr,fibuf;
	struct flckinfo info;
	long iptr;
	struct inode ibuf;
	int active = 0;
	int free = 0;
	int sleep = 0;
	int slot,next,prev;
	struct nlist UFSNinode;
	int u_ninode;

	if (nl_getsym("ihead", &i_head))
		error("ihead inode table not found in symbol table\n");

	if (nl_getsym("ufs_ninode", &UFSNinode))
		error("cannot determine UFS inode table size\n");

	readmem(UFSNinode.n_value, 1, -1, &u_ninode, sizeof (u_ninode),
		"size of UFS inode table");

	fprintf(fp,"Active Locks:\n");
	fprintf(fp,"INO   TYP WHENCE   START    LEN     PROC   EPID    SYSID     WAIT\n\tPREV     NEXT\n");

	for (slot = 0; slot < u_ninode; slot++) {
		if (slot_to_inode(slot, -1, 0, &ibuf)) {
			if(ibuf.i_mode == 0)
				continue;
			actptr = (struct filock *)ibuf.i_vnode.v_filocks;
			while(actptr) {
				readmem((long)actptr,1,-1,(char *)&fibuf,
					sizeof (fibuf),"filock information");
				++active;
				fprintf(fp,"%3d ",slot);
				if(fibuf.set.l_type == F_RDLCK) 
					fprintf(fp,"  r  ");
				else if(fibuf.set.l_type == F_WRLCK) 
					fprintf(fp,"  w  ");
				else fprintf(fp,"  ?  ");
				fprintf(fp,"  %1-d        %8-x %6-d %4-d   %8-d %8-d %4x\n",
					fibuf.set.l_whence,
					fibuf.set.l_start,
					fibuf.set.l_len,
					findproc(fibuf.set.l_pid,fibuf.set.l_sysid),
					fibuf.set.l_pid,
					fibuf.set.l_sysid,
					fibuf.stat.granted_flag);
				fprintf(fp,"\t%8-x   %8-x\n",
					fibuf.prev,
					fibuf.next);
				actptr = fibuf.next;
			}
		} else
			error("Could not find inode\n");
	}

	fprintf(fp,"\nSleep  Locks:\n");
	fprintf(fp,"TYP WHENCE START    LEN    LPROC   EPID    SYSID    BPROC  EPID   SYSID\n");
	fprintf(fp,"\tPREV     NEXT\n");
	readmem((long)Sleeplcks->st_value,1,-1,(char *)&slptr,
		sizeof slptr,"sleep lock information table");
	while (slptr) {
		readmem((long)slptr,1,-1,(char *)&fibuf,sizeof fibuf,
			"sleep lock information table slot");
		++sleep;
		if(fibuf.set.l_type == F_RDLCK) 
			fprintf(fp," r  ");
		else if(fibuf.set.l_type == F_WRLCK) 
			fprintf(fp," w  ");
		else fprintf(fp," ?  ");
		fprintf(fp,"%1-d      %8-x %6-d %4-d     %6-d %8-d   %4-d %6-d   %8-d\n",
			fibuf.set.l_whence,
			fibuf.set.l_start,
			fibuf.set.l_len,
			findproc(fibuf.set.l_pid,fibuf.set.l_sysid),
			fibuf.set.l_pid,
			fibuf.set.l_sysid,
			findproc(fibuf.stat.blk->set.l_pid,fibuf.stat.blk->set.l_sysid),
			fibuf.stat.blk->set.l_pid,
			fibuf.stat.blk->set.l_sysid);
		fprintf(fp,"\t%8-x %8-x\n",
			fibuf.prev,
			fibuf.next);
		slptr = fibuf.next;
	}

	fprintf(fp,"\nSummary From Actual Lists:\n");
	fprintf(fp," TOTAL    ACTIVE  SLEEP\n");
	fprintf(fp," %4d    %4d    %4d\n",
		active+sleep,
		active,
		sleep);
}    

/* print linked list of locks */
int
prlcks(phys, addr)
int phys;
long addr;
{
	struct filock fibuf;

	readbuf(addr, 0, phys, -1, (char *)&fibuf, sizeof (fibuf), "frlock");
	if (fibuf.set.l_type == F_RDLCK)
		fprintf(fp, " r ");
	else if (fibuf.set.l_type == F_WRLCK)
		fprintf(fp, " w ");
	else if (fibuf.set.l_type == F_UNLCK)
		fprintf(fp, " u ");
	else
		fprintf(fp, " - ");
	fprintf(fp, " %1d       %8-x %6-d %6-d %6-d %6-d %8-x %8-x\n",
		fibuf.set.l_whence,
		fibuf.set.l_start,
		fibuf.set.l_len,
		fibuf.set.l_pid,
		fibuf.set.l_sysid,
		fibuf.stat.granted_flag,
		fibuf.prev,
		fibuf.next);
}
