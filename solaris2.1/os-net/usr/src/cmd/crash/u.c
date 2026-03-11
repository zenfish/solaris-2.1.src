#ident	"@(#)u.c	1.7	92/07/14 SMI"	/* SVr4.0 1.20.12.1 */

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
 * This file contains code for the crash functions:  user, pcb, stack, trace,
 * and kfp.
 */

#include <sys/param.h>
#include <nlist.h>
#include <stdio.h>
#include <sys/signal.h>
#include <time.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <sys/psw.h>
#include <sys/pcb.h>
#include <sys/user.h>
#include <sys/var.h>
#include <sys/acct.h>
#include <sys/file.h>
#include <sys/immu.h>
#include <sys/proc.h>
#include <sys/vnode.h>
#include <sys/lock.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/vmparam.h>
#include "crash.h"

#define	min(a, b) (a > b ? b : a)


#define	DATE_FMT	"%a %b %e %H:%M:%S %Y\n"

/*
 * %a	abbreviated weekday name %b	abbreviated month name %e	day
 * of month %H	hour %M	minute %S	second %Y	year
 */

extern struct user *ubp;	/* ublock pointer */
extern int active;		/* active system flag */
struct proc procbuf;		/* proc entry buffer */
static long Kfp = 0;		/* kernal frame pointer */
static char time_buf[50];	/* holds date and time string */
extern char *strtbl;		/* pointer to string table */
int *stk_bptr;			/* stack pointer */
extern struct xtra_nvr xtranvram;	/* xtra nvram buffer */
extern Elf32_Sym *Panic, *V;	/* namelist symbol pointers */
extern long lseek();
extern char *malloc();
void free();
int *temp;
char kstack[KERNSTACK];
int kstack1[KERNSTACK];

char *limits[] = {
	"cpu time",
	"file size",
	"swap size",
	"stack size",
	"coredump size",
	"file descriptors",
	"address space"
};

/* read ublock into buffer */
int
getublock(slot, addr)
int slot;
long addr;
{
	int i, cnt;
	struct proc *procp;
	proc_t *slot_to_proc();

	if (addr == -1) {
		if (slot == -1)
			slot = getcurproc();
		if (slot >= vbuf.v_proc || slot < 0) {
			prerrmes("%d out of range\n", slot);
			return (-1);
		}
		procp = slot_to_proc(slot);
		if (procp == NULL)
			return (-1);
	} else
		procp = (struct proc *) addr;

	/* Virtmode must be 1 */
	readbuf(procp, 0, 0, -1, &procbuf, sizeof (procbuf),
		"process table");

	if (procbuf.p_stat == SZOMB) {
		prerrmes("%d is a zombie process\n", slot);
		return (-1);
	}
	ubp = kvm_getu(kd, &procbuf);

	return ((ubp == NULL) ? -1 : 0);
}

getlwpblock(tp, lp)
struct _kthread *tp;
struct _klwp *lp;
{

	readmem(tp->t_lwp, 1, -1, lp, sizeof (struct _klwp), "lwp");
}

/* allocate buffer for stack */
unsigned
setbf(top, bottom, slot)
long top;
long bottom;
int slot;
{
	unsigned range;
	char *bptr;
	long remainder;
	long nbyte;
	long paddr;


	if (bottom > top)
		error("Top of stack value less than bottom of stack\n");
	range = (unsigned) (top - bottom);
	if ((stk_bptr = (int *) malloc(range)) == NULL) {
		prerrmes("Insufficient memory available for stack buffering.\n");
		prerrmes("Only the most recently pushed 4K bytes will be dumped from the stack.\n");
		prerrmes("New stack lower bound: %8.8x\n", top - range);
		range = 4096;
		if ((stk_bptr = (int *) malloc(range)) == 0)
			error("Second attempt to allocate memory for stack buffering failed, try again later\n");

	}
	bottom = top - range;
	bptr = (char *) stk_bptr;
	do {
		remainder = ((bottom + NBPP) & ~((long) NBPP - 1)) - bottom;
		nbyte = min(remainder, top - bottom);
		if ((paddr = vtop(bottom, slot)) == -1) {
			free((char *) stk_bptr);
			stk_bptr = NULL;
			error("The stack lower bound, %x, is an invalid address\nThe saved stack frame pointer is %x\n", bottom, top);
		}
		if (lseek(mem, paddr, 0) == -1) {
			free((char *) stk_bptr);
			error("seek error on stack\n");
		}
		if (read(mem, bptr, (unsigned) nbyte) != (unsigned) nbyte) {
			free((char *) stk_bptr);
			stk_bptr = NULL;
			error("read error on stack\n");
		}
		bptr += nbyte;
		bottom += nbyte;
	} while (bottom < top);
	return (range);
}

/* get arguments for user function */
int
getuser()
{
	int slot = -1;
	int full = 0;
	int all = 0;
	int lock = 0;
	long arg1 = -1;
	long arg2 = -1;
	long addr = -1;
	int c;

	optind = 1;
	while ((c = getopt(argcnt, args, "eflw:")) != EOF) {
		switch (c) {
			case 'f':
				full = 1;
				break;
			case 'e':
				all = 1;
				break;
			case 'l':
				lock = 1;
				break;
			case 'w':
				redirect();
				break;
			default:
				longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			getargs(vbuf.v_proc, &arg1, &arg2, 0);
			if (arg1 == -1)
				continue;
			if (arg2 != -1)
				for (slot = arg1; slot <= arg2; slot++)
					pruser(full, slot, addr, lock);
			else {
				if ((unsigned long) arg1 < vbuf.v_proc)
					slot = arg1;
				else
					addr = arg1;
				pruser(full, slot, addr, lock);
			}
			slot = arg1 = arg2 = -1;
		} while (args[++optind]);
	} else if (all) {
		readmem((long) V->st_value, 1, -1, (char *) &vbuf,
			sizeof (vbuf), "var structure");
		for (slot = 0; slot < vbuf.v_proc; slot++)
			pruser(full, slot, addr, lock);
	} else
		pruser(full, slot, addr, lock);
}

/* print ublock */
int
pruser(full, slot, addr, lock)
int full, slot;
long addr;
int lock;
{
	register int i, j;
	unsigned offset;

	if (slot == -1 && addr == -1)
		slot = getcurproc();

	if (getublock(slot, addr) == -1)
		return;

	if (addr != -1)
		fprintf(fp, "PER PROCESS USER AREA FOR PROCESS AT ADDRESS %x\n",
			addr);
	else
		fprintf(fp, "PER PROCESS USER AREA FOR PROCESS %d\n", slot);

	fprintf(fp, "PROCESS MISC:\n");
	fprintf(fp, "\tcommand: %s,", ubp->u_comm);
	fprintf(fp, " psargs: %s\n", ubp->u_psargs);
	cftime(time_buf, DATE_FMT, &ubp->u_start);
	fprintf(fp, "\tstart: %s", time_buf);
	fprintf(fp, "\tmem: %x, type: %s%s\n",
		ubp->u_mem,
		ubp->u_acflag & AFORK ? "fork" : "exec",
		ubp->u_acflag & ASU ? " su-user" : "");
	fprintf(fp, "proc/text lock:%s%s%s%s\n",
		ubp->u_lock & TXTLOCK ? " txtlock" : "",
		ubp->u_lock & DATLOCK ? " datlock" : "",
		ubp->u_lock & PROCLOCK ? " proclock" : "",
		ubp->u_lock & (PROCLOCK | TXTLOCK | DATLOCK) ? "" : " none");
	if (ubp->u_cdir)
		fprintf(fp, "\tvnode of current directory: %8x", ubp->u_cdir);
	else
		fprintf(fp, " - ,");
	if (ubp->u_rdir)
		fprintf(fp, ", vnode of root directory: %8x,", ubp->u_rdir);
	fprintf(fp, "\nOPEN FILES AND POFILE FLAGS:");
	for (i = 0, j = 0; i < ubp->u_nofiles; i++) {
		struct ufchunk  uf;
		struct ufchunk *ufp;
		if ((i % NFPCHUNK) == 0) {
			if (i == 0) {
				ufp = &ubp->u_flist;
			} else {
				readmem((long) ufp->uf_next, 1, -1, (char *) &uf,
					sizeof (uf), "user file array");
				ufp = &uf;
			}
		}
		if (ufp->uf_ofile[i % NFPCHUNK] != 0) {
			if ((j++ % 2) == 0)
				fprintf(fp, "\n");
			fprintf(fp, "\t[%d]: F %#.8x, %x\t", i,
				ufp->uf_ofile[i % NFPCHUNK], ufp->uf_pofile[i % NFPCHUNK]);
		}
	}
	fprintf(fp, "\n");
	fprintf(fp, " cmask: %4.4o\n", ubp->u_cmask);
	fprintf(fp, "RESOURCE LIMITS:\n");
	for (i = 0; i < RLIM_NLIMITS; i++) {
		if (limits[i] == 0)
			continue;
		fprintf(fp, "\t%s: ", limits[i]);
		if (ubp->u_rlimit[i].rlim_cur == RLIM_INFINITY)
			fprintf(fp, "unlimited/");
		else
			fprintf(fp, "%d/", ubp->u_rlimit[i].rlim_cur);
		if (ubp->u_rlimit[i].rlim_max == RLIM_INFINITY)
			fprintf(fp, "unlimited\n");
		else
			fprintf(fp, "%d\n", ubp->u_rlimit[i].rlim_max);
	}
	fprintf(fp, "SIGNAL DISPOSITION:");
	for (i = 0; i < MAXSIG; i++) {
		if (!(i & 3))
			fprintf(fp, "\n\t");
		fprintf(fp, "%4d: ", i + 1);
		if ((int) ubp->u_signal[i] == 0 || (int) ubp->u_signal[i] == 1)
			fprintf(fp, "%8s", (int) ubp->u_signal[i] ? "ignore" : "default");
		else
			fprintf(fp, "%-8x", (int) ubp->u_signal[i]);
	}
	fprintf(fp, "\n");
	if (full) {
		fprintf(fp, "\tnshmseg: %d\n",
			ubp->u_nshmseg);
		fprintf(fp, " tsize: %x, dsize: %x\n",
			ubp->u_tsize,
			ubp->u_dsize);
		fprintf(fp, "\tticks: %x\n",
			ubp->u_ticks);
		fprintf(fp, "\tsystrap: %d\n",
			ubp->u_systrap);
		fprintf(fp, "\tentrymask:");
		for (i = 0; i < sizeof (k_sysset_t) / sizeof (long); i++)
			fprintf(fp, " %08x", ubp->u_entrymask.word[i]);
		fprintf(fp, "\n");
		fprintf(fp, "\texitmask:");
		for (i = 0; i < sizeof (k_sysset_t) / sizeof (long); i++)
			fprintf(fp, " %08x", ubp->u_exitmask.word[i]);
		fprintf(fp, "\n");
		fprintf(fp, "\n\tEXDATA:\n");
		fprintf(fp, "\tvp: ");
		if (ubp->u_exdata.vp)
			fprintf(fp, " %8x,", ubp->u_exdata.vp);
		else
			fprintf(fp, " - , ");
		fprintf(fp, "tsize: %x, dsize: %x, bsize: %x, lsize: %x\n",
			ubp->u_exdata.ux_tsize,
			ubp->u_exdata.ux_dsize,
			ubp->u_exdata.ux_bsize,
			ubp->u_exdata.ux_lsize);
		fprintf(fp, "\tmagic#: %o, toffset: %x, doffset: %x, loffset: %x\n",
			ubp->u_exdata.ux_mag,
			ubp->u_exdata.ux_toffset,
			ubp->u_exdata.ux_doffset,
			ubp->u_exdata.ux_loffset);
		fprintf(fp, "\ttxtorg: %x, datorg: %x, entloc: %x, nshlibs: %d\n",
			ubp->u_exdata.ux_txtorg,
			ubp->u_exdata.ux_datorg,
			ubp->u_exdata.ux_entloc,
			ubp->u_exdata.ux_nshlibs);
		fprintf(fp, "\texecsz: %x\n", ubp->u_execsz);
		fprintf(fp, "\n\tRFS:\n");
		fprintf(fp, "\n\tSIGNAL MASK:");
		for (i = 0; i < MAXSIG; i++) {
			if (!(i & 3))
				fprintf(fp, "\n\t");
			fprintf(fp, "%4d: %-8x %-8x", i + 1,
				ubp->u_sigmask[i].__sigbits[0],
				ubp->u_sigmask[i].__sigbits[1]);
		}
	}
	fprintf(fp, "\n");
	if (lock) {
		fprintf(fp, "\ncondition variable: u_cv %d\n", ubp->u_cv.waiters);
		fprintf(fp, "u_flock: ");
		prmutex(&(ubp->u_flock));
	}
}

/* get arguments for pcb function */
int
getpcb()
{
	long addr = -1;
	int c;
	struct syment *sp;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w':
				redirect();
				break;
			default:
				longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind], 'h')) == -1)
				continue;
			prpcb(addr);
		} while (args[++optind]);
	} else {
		prpcb(Curthread);
	}
}

/* print user, kernel, or active pcb */
int
prpcb(addr)
long addr;
{
	int i, j;
	struct pcb *pcbp;
	struct _klwp lwpb;
	struct _kthread threadb;


	fprintf(fp, "PCB for thread %x\n", addr);

	readmem(addr, 1, -1, (char *) &threadb, sizeof (threadb), "thread");

	if (getlwpblock(&threadb, &lwpb) == -1)
		return;

	pcbp = &lwpb.lwp_pcb;

	fprintf(fp, "pc:   %08x\tsp:    %08x\tuwm:  %08x\n",
		threadb.t_pcb.val[0],
		threadb.t_pcb.val[1],
		pcbp->pcb_uwm);
	fprintf(fp, "wbuf: %08x\twbcnt: %08d\tpcb_fpu_q: %08x\n",
		pcbp->pcb_wbuf,
		pcbp->pcb_wbcnt,
		pcbp->pcb_fpu_q);
	fprintf(fp, "spbuf:\n");
	for (i = 0; i < MAXWIN; i++) {
		fprintf(fp, "%8x ", pcbp->pcb_spbuf[i]);
		if ((i % 8) == 7)
			fprintf(fp, "\n");
	}
	fprintf(fp, "\nflags: %08d\twocnt: %08d\twucnt: %08d\n",
		pcbp->pcb_flags,
		pcbp->pcb_wocnt,
		pcbp->pcb_wucnt);
	fprintf(fp, "fsr %x\tqcnt  %d\n",
		pcbp->pcb_fpu.fpu_fsr,
		pcbp->pcb_fpu.fpu_qcnt);
	fprintf(fp, "fpu regs:\n");
	for (i = 0; i < 32; i++) {
		fprintf(fp, "%8x ", pcbp->pcb_fpu.fpu_fr.fpu_regs[i]);
		if ((i % 8) == 7)
			fprintf(fp, "\n");
	}
}

/* get arguments for stack function */
int
getstack()
{
	int proc = Procslot;
	int phys = 0;
	char type = 'k';
	unsigned addr = -1;
	long slot = -1;
	int arg1 = -1;
	int arg2 = -1;
	int c;
	Elf32_Sym *sp;

	optind = 1;
	while ((c = getopt(argcnt, args, "ukpw:")) != EOF) {
		switch (c) {
			case 'w':
				redirect();
				break;
			case 'p':
				phys = 1;
				break;
			case 'u':
				type = 'u';
				break;
			case 'k':
				type = 'k';
				break;
			default:
				longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind], 'h')) == -1)
				continue;
			if (type == 'u')
				prustk(addr, phys);
			else
				prkstk(addr, phys);
		} while (args[++optind]);
	} else {
		if (type == 'u')
			prustk(Curthread, phys);
		else
			prkstk(Curthread, phys);
	}
}


/* print kernel stack */
int
prkstk(addr, phys)
unsigned addr;
int phys;
{
	long stkfp;
	unsigned stklo, stkhi;
	struct _kthread threadb;

	readmem(addr, !phys, -1, (char *) &threadb, sizeof (threadb),
		"thread");
	stkhi = (int) threadb.t_stk;
	stklo = stkhi - threadb.t_stksize;
	stkfp = threadb.t_sp;
	if ((stkfp > stklo) && (stkfp < stkhi))
		prstack("kernel stack", stklo, stkhi, stkfp);
	else
		fprintf(fp, "kernel stack out of range\n");
}

prstack(type, stklo, stkhi, stkfp)
char *type;
unsigned stklo, stkhi, stkfp;
{
	int stksize, i;
	char *stk;
	int *stkp;

	fprintf(fp, "\n%s:\nFP: %8x ", type, stkfp);
	fprintf(fp, "end of stack: %8x\n", stkhi);

	stksize = stkhi - stkfp;
	if ((stk = (char *) malloc(stksize)) == NULL) {
		fprintf(fp, "crash: prstack: Could not allocate memory\n");
		return;
	}
	readmem(stkfp, 1, -1, stk, stksize, type);
	for (i = 0, stkp = (int *) stk; stkfp < stkhi; i++, stkfp += 4,
		stkp++) {
		if ((i % 4) == 0)
			fprintf(fp, "\n%8.8x: ", stkfp);
		fprintf(fp, "  %8.8x  ", *stkp);
	}
	fprintf(fp, "\n");
	free(stk);
}


/* print user stack */
int
prustk(addr, phys)
unsigned addr;
int phys;
{
	long stklo, stkhi, intstack, tmp;
	long stkfp;
	struct _kthread threadb;
	struct proc procb;
	struct _klwp lwpb;
	struct regs rg;

	fprintf(fp, "prustk: addr %x\n", addr);
	readmem(addr, !phys, -1, (char *) &threadb, sizeof (threadb),
		"thread entry");
	readmem(threadb.t_procp, 1, -1, (char *) &procb, sizeof (procb),
		"proc");
	ubp = kvm_getu(kd, &procb);
	readmem(threadb.t_lwp, 1, -1, (char *) &lwpb, sizeof (lwpb),
		"lwp entry");

	if (lwpb.lwp_ar0 == 0)
		fprintf(fp, "No access to user registers\n");
	else {
		readmem(lwpb.lwp_ar0, 1, -1, &rg, sizeof (rg), "ar0 registers");
		fprintf(fp, "psr %x  pc %x  npc %x\n", rg.r_psr, rg.r_pc, rg.r_npc);
		fprintf(fp, "y %x  g1 %x  g2 %x\n", rg.r_y, rg.r_g1, rg.r_g2);
		fprintf(fp, "g3 %x  g4 %x  g5 %x\n", rg.r_g3, rg.r_g4, rg.r_g5);
		fprintf(fp, "g6 %x  g7 %x  o0 %x\n", rg.r_g6, rg.r_g7, rg.r_o0);
		fprintf(fp, "o1 %x  o2 %x  o3 %x\n", rg.r_o1, rg.r_o2, rg.r_o3);
		fprintf(fp, "o4 %x  o5 %x  o6 %x\n", rg.r_o4, rg.r_o5, rg.r_o6);
		fprintf(fp, "o7 %x\n", rg.r_o7);
		stkhi = (int) USRSTACK;
		stklo = stkhi - procb.p_stksize;
		stkfp = rg.r_sp;
		if ((stkfp > stklo) && (stkfp < stkhi))
			prstack("user stack", stklo, stkhi, stkfp);
		else
			fprintf(fp, "user stack out of range\n");
	}
}

/* get arguments for trace function */
int
gettrace()
{
	int proc = Procslot;
	int phys = 0;
	long addr = -1;
	long arg1 = -1;
	long arg2 = -1;
	int c;
	unsigned lastproc;
	struct syment *sp;

	optind = 1;
	while ((c = getopt(argcnt, args, "prw:")) != EOF) {
		switch (c) {
			case 'w':
				redirect();
				break;
			case 'p':
				phys = 1;
				break;
			default:
				longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		do {
			if ((addr = strcon(args[optind], 'h')) == -1)
				continue;
			prktrace(addr);
		} while (args[++optind]);
	} else
		prktrace(Curthread);
}

#define	LDONE 4
#define	RDONE 5

/* Trace command left print label */
static char    *llabel[6][2] = {
	{"outs |", "|"},
	{"locals |", "|"},
	{"ins |", "|"},
	{"", ""},
	{"ins |", "|"},
	{"", ""},
};

/* Trace command right print label */
static char    *rlabel[6][2] = {
	{"| ins", "|"},
	{"", ""},
	{"| outs", "|"},
	{"| locals", "|"},
	{"", ""},
	{"| ins", "|"},
};

/* Trace command blank line print label */
static char    *blabel[6][2] = {
	{"|", "|"},
	{"|", "|"},
	{"", "|"},
	{"", "|"},
	{"", ""},
	{"", ""},
};




/* print kernel trace */
prktrace(tp)
unsigned long   tp;
{
	long stkfp, cur_pc, next_sp;
	struct _kthread threadb;
	struct _klwp lwpb;
	struct regs rg;
	unsigned range;
	int label_index = 0;

	fprintf(fp, "STACK TRACE FOR THREAD %x:\n", tp);

	readmem(tp, 1, -1, (char *) &threadb, sizeof (threadb),
		"thread");
	readmem(threadb.t_lwp, 1, -1, (char *) &lwpb, sizeof (lwpb),
		"lwp entry");
	readmem(lwpb.lwp_ar0, 1, -1, &rg, sizeof (rg), "register set");

	stkfp = rg.r_sp;
	cur_pc = rg.r_pc;

	/* Print global registers */
	fprintf(fp, "globals   0x%08x  0x%08x  0x%08x  0x%08x\n",
		rg.r_g1, rg.r_g2, rg.r_g3, rg.r_g4);
	fprintf(fp, "\t   0x%08x  0x%08x  0x%08x\n",
		rg.r_g5, rg.r_g6, rg.r_g7);

	/* Only write the outs if we are not done */

	if (stkfp != 0) {
		/* Write out the address */
		fprintf(fp, "0x%08x\n", cur_pc);

		fprintf(fp, "%12s0 0x%08x 0x%08x 0x%08x 0x%08x\n",
			llabel[label_index][0],
			rg.r_o0, rg.r_o1, rg.r_o2, rg.r_o3);
		fprintf(fp, "%12s4 0x%08x 0x%08x 0x%08x 0x%08x\n",
			llabel[label_index][1],
			rg.r_o4, rg.r_o5, rg.r_o6, rg.r_o7);
		fprintf(fp, "%12s\t\t\t\t\t\t  %-10s\n",
			blabel[label_index][0],
			blabel[label_index][1]);

		label_index = 1;
	}
	/* Loop until we have a NULL stack pointer */
	while (stkfp != 0) {
		/* Print the set of local registers from the stack */
		fprintf(fp, "%12s0 0x%08x 0x%08x 0x%08x 0x%08x %-10s\n",
			llabel[label_index][0],
			((struct rwindow *) stkfp)->rw_local[0],
			((struct rwindow *) stkfp)->rw_local[1],
			((struct rwindow *) stkfp)->rw_local[2],
			((struct rwindow *) stkfp)->rw_local[3],
			rlabel[label_index][0]);
		fprintf(fp, "%12s4 0x%08x 0x%08x 0x%08x 0x%08x %-10s\n",
			llabel[label_index][1],
			((struct rwindow *) stkfp)->rw_local[4],
			((struct rwindow *) stkfp)->rw_local[5],
			((struct rwindow *) stkfp)->rw_local[6],
			((struct rwindow *) stkfp)->rw_local[7],
			rlabel[label_index][0]);

		label_index = (label_index + 1) % 4;


		/* Set the address to next */
		cur_pc = (long) ((struct rwindow *) stkfp)->rw_in[7];
		/* Set the next stack pointer */
		next_sp = (long) ((struct rwindow *) stkfp)->rw_in[6];

		/* Determine if this is the last print */
		if (next_sp == 0) {
			if (label_index == 0) {
				label_index = RDONE;
				fprintf(fp, "\t\t\t\t\t\t\t  |\n");
			} else {
				label_index = LDONE;
				fprintf(fp, "\t   |\t\t\t\t\t\t\n", "|");
			}
		} else {
			if (label_index == 0) {
				fprintf(fp, "0x%08x\t\t\t\t\t\t  |\n",
					cur_pc);
			} else {
				fprintf(fp, "\t   |\t\t\t\t\t\t  0x%08x\n",
					cur_pc);
			}
		}

		/* Print the set of local registers from the stack */
		fprintf(fp, "%12s0 0x%08x 0x%08x 0x%08x 0x%08x %-10s\n",
			llabel[label_index][0],
			((struct rwindow *) stkfp)->rw_in[0],
			((struct rwindow *) stkfp)->rw_in[1],
			((struct rwindow *) stkfp)->rw_in[2],
			((struct rwindow *) stkfp)->rw_in[3],
			rlabel[label_index][0]);
		fprintf(fp, "%12s4 0x%08x 0x%08x 0x%08x 0x%08x %-10s\n",
			llabel[label_index][1],
			((struct rwindow *) stkfp)->rw_in[4],
			((struct rwindow *) stkfp)->rw_in[5],
			((struct rwindow *) stkfp)->rw_in[6],
			((struct rwindow *) stkfp)->rw_in[7],
			rlabel[label_index][1]);

		if (next_sp != 0) {
			fprintf(fp, "%12s\t\t\t\t\t\t  %-10s\n",
				blabel[label_index][0],
				blabel[label_index][1]);

			label_index = (label_index + 1) % 4;
		}
		/* Set the stack pointer to next */
		stkfp = next_sp;
	}
}

/* get arguments for kfp function */
int
getkfp()
{
	int c;
	long addr;

	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w':
				redirect();
				break;
			default:
				longjmp(syn, 0);
		}
	}
	if (args[optind]) {
		if ((addr = strcon(args[optind], 'h')) == -1)
			error("\n");
		prkfp(addr);
	} else
		prkfp(Curthread);
}

/* print kfp */
int
prkfp(addr)
long addr;
{
	struct _kthread   tb;

	readmem(addr, 1, -1, &tb, sizeof (tb), "thread structure");

	fprintf(fp, "kfp: %8.8x\n", tb.t_sp);
}
