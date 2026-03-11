#ident	"@(#)rfs.c	1.4	92/09/17 SMI"		/* SVr4.0 1.16.13.1 */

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
 * This file contains code for the crash functions:  gdp, rcvd, sndd and rduser.
 */

#include <stdio.h>
#include <sys/param.h>
#include <nlist.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/file.h>
#include <sys/vnode.h>
#define	_KERNEL
#include <sys/stream.h>
#undef _KERNEL
#include <sys/list.h>
#include <sys/rf_messg.h>
#include <sys/rf_comm.h>
#include <sys/nserve.h>
#include <sys/rf_cirmgr.h>
#include <sys/rf_adv.h>
#include <sys/var.h>
#include "crash.h"

/* Symbol entries of number of various dynamically allocated RFS structures */
static struct nlist Nrduser, Maxgd;
static struct nlist Nrcvd, Nsndd;

/* Start Address of the allocated RFS tables */
static long	Gdp_addr, Rcvd_addr, Sndd_addr, Rduser_addr;



/* check for rfs activity */
int
checkboot()
{
	int rf_state;
	struct nlist rf_boot;

	if (nl_getsym("rf_state", &rf_boot) == -1)
		error("rf_state not found in symbol table\n");

	readmem((long)rf_boot.n_value, 1, -1, (char *)&rf_state,
		sizeof (rf_state), "rf_state");

	if (rf_state != RF_UP) {
		if (rf_state == RF_DOWN)
			prerrmes("rfs not started\n\n");
		else prerrmes("rfs in process of starting\n\n");
	}
}

/* get arguments for gdp function */
int
getgdp()
{
	int slot = -1;
	int full = 0;
	int all = 0;
	int phys = 0;
	long addr = -1;
	long arg1 = -1;
	long arg2 = -1;
	int c;
	char *heading = "SLOT MNT SYSID ISTATE 1SHOT  HDRADDR IDATADDR HL DLEN TIDU CONSTATE\n";
	struct nlist gdpsym;
	int maxgdp;

	if (nl_getsym("gdp", &gdpsym) == -1)
		error("gdp table not found\n");

	readmem(gdpsym.n_value, 1, -1, (char *)&Gdp_addr,
		sizeof (Gdp_addr), "Address of gift descriptor table");

	if (nl_getsym("maxgdp", &Maxgd) == -1)
		error("cannot determine size of gift descriptor table\n");

	readmem((long)Maxgd.n_value, 1, -1, (char *)&maxgdp,
		sizeof (maxgdp), "size of gift descriptor table");

	optind = 1;
	while ((c = getopt(argcnt, args, "efpw:")) != EOF) {
		switch (c) {
			case 'e' :	all = 1;
					break;
			case 'f' :	full = 1;
					break;
			case 'p' :	phys = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	checkboot();
	fprintf(fp, "GDP MAX SIZE = %d\n", maxgdp);
	if (!full )
		fprintf(fp, "%s", heading);
	if (args[optind]) {
		all = 1;
		do {
			getargs(maxgdp, &arg1, &arg2, phys);
			if (arg1 == -1)
				continue;
			if (arg2 != -1)
				for (slot = arg1; slot <= arg2; slot++)
					prgdp(full, all, slot, phys, addr,
						heading, maxgdp);
			else {
				if ((unsigned long)arg1 < maxgdp)
					slot = arg1;
				else addr = arg1;
				prgdp(full, all, slot, phys, addr, heading,
					maxgdp);
			}
			slot = addr = arg1 = arg2 = -1;
		} while (args[++optind]);
	} else for (slot = 0; slot < maxgdp; slot++)
		prgdp(full, all, slot, phys, addr, heading, maxgdp);
}

/* print gdp table */
int
prgdp(full, all, slot, phys, addr, heading, max)
int full, all, slot, phys, max;
long addr;
char *heading;
{
	struct gdp gdpbuf;
	char temp[MAXDNAME+1];

	readbuf(addr, (long)(Gdp_addr + slot * sizeof (gdpbuf)), phys, -1,
		(char *)&gdpbuf, sizeof (gdpbuf), "gdp structures");
	if (!gdpbuf.queue && !all)
		return;
	if (full )
		fprintf(fp, "%s", heading);
	if (addr > -1)
		slot = getslot(addr, Gdp_addr, sizeof (gdpbuf), phys, max);
	if (slot == -1)
		fprintf(fp, "  - ");
	else fprintf(fp, "%4d", slot);
	fprintf(fp, "  %2d  %4x      %1d     ",
		gdpbuf.mntcnt,
		gdpbuf.sysid,
		gdpbuf.input.istate);
	if (gdpbuf.input.oneshot)
		fprintf(fp, "1");
	else	fprintf(fp, "0");
	if (gdpbuf.hdr)
		fprintf(fp, " %8x", gdpbuf.hdr);
	else fprintf(fp, "   -     ");
	if (gdpbuf.idata)
		fprintf(fp, " %8x", gdpbuf.idata);
	else fprintf(fp, "   -     ");
	fprintf(fp, " %2d %4d %4d %s%s%s\n",
		gdpbuf.hlen,
		gdpbuf.dlen,
		gdpbuf.maxpsz,
		(gdpbuf.constate & GDPDISCONN) ? " dis" : "",
		(gdpbuf.constate & GDPRECOVER) ? " rec" : "",
		(gdpbuf.constate & GDPCONNECT) ? " con" : "");
	if (full) {
		fprintf(fp, "\tQUEUEADDR  FILEADDR\n");
		fprintf(fp, "\t%#.8x %#.8x\n", gdpbuf.queue, gdpbuf.file);
		fprintf(fp, "\tHET VER   UID   GID       TIME\n");
		fprintf(fp, "\t%3x  %2d %5x %5x %10d\n",
			gdpbuf.hetero,
			gdpbuf.version,
			gdpbuf.idmap[0],
			gdpbuf.idmap[1],
			gdpbuf.timeskew_sec);
		strncpy(temp, gdpbuf.token.t_uname, MAXDNAME);
		fprintf(fp, "\tTOKEN ID:  %4x    TOKEN NAME:  %s\n",
			gdpbuf.token.t_id,
			temp);
		fprintf(fp, "\n");
	}
}

/* get arguments for rcvd function */
int
getrcvd()
{
	int slot = -1;
	int full = 0;
	int all = 0;
	int lock = 0;
	int phys = 0;
	long addr = -1;
	long arg1 = -1;
	long arg2 = -1;
	int c;
	struct nlist rcvdsym, snddsym;
	int nrcvd;
	char *heading = "SLOT  QTYPE   VN/SD   QCNT  RCNT STATE\n";

	if (nl_getsym("rcvd", &rcvdsym) == -1)
		error("receive descriptor table not found\n");

	readmem(rcvdsym.n_value, 1, -1, (char *)&Rcvd_addr,
		sizeof (Rcvd_addr), "Address of receive descriptor table");

	if (nl_getsym("sndd", &snddsym) == -1)
		error("send descriptor table not found\n");

	readmem(snddsym.n_value, 1, -1, (char *)&Sndd_addr,
		sizeof (Sndd_addr), "Address of send descriptor table");

	if (nl_getsym("nrcvd", &Nrcvd) == -1)
		error("cannot determine size of receive descriptor table\n");

	if (nl_getsym("nsndd", &Nsndd) == -1)
		error("cannot determine size of send descriptor table\n");

	optind = 1;
	while ((c = getopt(argcnt, args, "eflpw:")) != EOF) {
		switch (c) {
			case 'e' :	all = 1;
					break;
			case 'f' :	full = 1;
					break;
			case 'l' :	lock = 1;
					break;
			case 'p' :	phys = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	checkboot();
	readmem((long)Nrcvd.n_value, 1, -1, (char *)&nrcvd,
		sizeof (nrcvd), "size of receive descriptor table");
	fprintf(fp, "RECEIVE DESCRIPTOR TABLE SIZE = %d\n", nrcvd);
	if (!full && !lock)
		fprintf(fp, "%s", heading);
	if (args[optind]) {
		all = 1;
		do {
			getargs(nrcvd, &arg1, &arg2, phys);
			if (arg1 == -1)
				continue;
			if (arg2 != -1)
				for (slot = arg1; slot <= arg2; slot++)
					prrcvd(all, full, slot, phys, addr,
						heading, nrcvd, lock);
			else {
				if ((unsigned long)arg1 < nrcvd)
					slot = arg1;
				else addr = arg1;
				prrcvd(all, full, slot, phys, addr, heading,
					nrcvd, lock);
			}
			slot = addr = arg1 = arg2 = -1;
		} while (args[++optind]);
	} else for (slot = 0; slot < nrcvd; slot++)
		prrcvd(all, full, slot, phys, addr, heading, nrcvd, lock);
}

/* print rcvd table */
int
prrcvd(all, full, slot, phys, addr, heading, size, lock)
int all, full, slot, phys, size;
long addr;
char *heading;
int lock;
{
	struct rcvd rcvdbuf;
	struct rd_user userbuf;
	struct rd_user *next;
	int nsndd;

	readbuf(addr, (long)(Rcvd_addr + slot * sizeof (rcvdbuf)), phys, -1,
		(char *)&rcvdbuf, sizeof (rcvdbuf), "received descriptor table");
	readmem((long)Nsndd.n_value, 1, -1, (char *)&nsndd,
		sizeof (nsndd), "size of send descriptor table");
	if (((rcvdbuf.rd_stat == RDUNUSED)) && !all)
		return;
	if (full || lock)
		fprintf(fp, "%s", heading);
	if (full)
		streaminit();
	if (addr > -1)
		slot = getslot(addr, Rcvd_addr, sizeof (rcvdbuf), phys, size);
	if (slot == -1)
		fprintf(fp, "  - ");
	else fprintf(fp, "%4d", slot);
	if (rcvdbuf.rd_qtype & RDGENERAL) {
		if (rcvdbuf.rd_vp)
			fprintf(fp, "   G   %8x ", rcvdbuf.rd_vp);
		else
			fprintf(fp, "   G       -    ");
	} else if (rcvdbuf.rd_qtype & RDSPECIFIC) {
		slot = ((long)rcvdbuf.rd_sdp - Sndd_addr)/
			sizeof (struct sndd);
		if ((slot >= 0) && (slot < nsndd))
			fprintf(fp, "   S   %4d     ", slot);
		else fprintf(fp, "   S       -    ");
	} else
		fprintf(fp, "   ?      -     ");

	fprintf(fp, " %5u %4u",
		rcvdbuf.rd_qcnt,
		rcvdbuf.rd_refcnt);
	fprintf(fp, " %s%s",
		(rcvdbuf.rd_stat & RDUSED) ? " used" : "",
		(rcvdbuf.rd_stat & RDUNUSED) ? " unused" : "",
		(rcvdbuf.rd_stat & RDLINKDOWN) ? " lnkdown" : "",
		(rcvdbuf.rd_stat & RDWANT) ? " rdwant" : "");
	fprintf(fp, "\n");
	if (lock) {
		fprintf(fp, "\tcondition variable: rd_qslp_cv %d\n\n",
				rcvdbuf.rd_qslp_cv.waiters);
	}
	if (full) {
		fprintf(fp, "\tGEN   NEXT     RCVDQ\n");
		fprintf(fp, "\t%5-d", rcvdbuf.rd_gen);
		slot = ((long)rcvdbuf.rd_next - Rcvd_addr)/
			sizeof (struct rcvd);
		if ((slot >= 0) && (slot < size))
			fprintf(fp, " %4d", slot);
		else fprintf(fp, "  -  ");
		fprintf(fp, " %8-x", rcvdbuf.rd_rcvdq);
		if (rcvdbuf.rd_user_list) {
			fprintf(fp, "\n\t   USER_LIST: %8x",
				rcvdbuf.rd_user_list);
			if (rcvdbuf.rd_qtype & RDGENERAL) {
				next = rcvdbuf.rd_user_list;
				if (next)
					fprintf(fp, "\n\tQUEUEADDR SRMNT  VCNT  RWCNT  RCNT  WCNT   NEXT   FLAG \n");
				while (next) {
					readmem((long)next, 1, -1, (char *)&userbuf,
						sizeof (userbuf), "user list");
					if (userbuf.ru_queue)
						fprintf(fp, "\t%9x", userbuf.ru_queue);
					else fprintf(fp, "\t   - ");
					fprintf(fp, " %5d", userbuf.ru_srmntid);
					fprintf(fp, " %5d %5d %5d %5d",
						userbuf.ru_vcount,
						userbuf.ru_frwcnt,
						userbuf.ru_frcnt,
						userbuf.ru_fwcnt);
					next = userbuf.ru_next;
					if (next)
						fprintf(fp, " %8x", next);
					else fprintf(fp, "    -    ");
					fprintf(fp, " %s%s%s\n",
						(userbuf.ru_flag) ? "" : " off",
						(userbuf.ru_flag & RU_CACHE_ON) ?
						" ena" : "",
						(userbuf.ru_flag & RU_CACHE_DISABLE)
						? " dis" : "");
					if (lock) {
						fprintf(fp, "\tcondition variable ru_flag_cv %d\n",
						userbuf.ru_flag_cv.waiters);
					}
					if (userbuf.ru_vcount == 0)
						break;
				}
			} else fprintf(fp, "\n");
		} else fprintf(fp, "\n");
		fprintf(fp, "\n");
	}
}

/* get arguments for sndd function */
int
getsndd()
{
	int slot = -1;
	int full = 0;
	int all = 0;
	int lock = 0;
	int phys = 0;
	long addr = -1;
	long arg1 = -1;
	long arg2 = -1;
	int c;
	struct nlist snddsym;
	int nsndd;
	char *heading =
		"SLOT  SIZE  MNDX CONID/GEN PROC SQUEADDR NEXT  STATE\n";

	if (nl_getsym("sndd", &snddsym) == -1)
		error("send descriptor table not found\n");

	readmem(snddsym.n_value, 1, -1, (char *)&Sndd_addr,
		sizeof (Sndd_addr), "Address of send descriptor table");

	if (nl_getsym("nsndd", &Nsndd) == -1)
		error("cannot determine size of send descriptor table\n");

	optind = 1;
	while ((c = getopt(argcnt, args, "eflpw:")) != EOF) {
		switch (c) {
			case 'e' :	all = 1;
					break;
			case 'f' :	full = 1;
					break;
			case 'l' :	lock = 1;
					break;
			case 'p' :	phys = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	checkboot();
	readmem((long)Nsndd.n_value, 1, -1, (char *)&nsndd,
		sizeof (nsndd), "size of send descriptor table");
	fprintf(fp, "SEND DESCRIPTOR TABLE SIZE = %d\n", nsndd);
	if (!full && !lock)
		fprintf(fp, "%s", heading);
	if (args[optind]) {
		all = 1;
		do {
			getargs(nsndd, &arg1, &arg2, phys);
			if (arg1 == -1)
				continue;
			if (arg2 != -1)
				for (slot = arg1; slot <= arg2; slot++)
					prsndd(all, full, slot, phys, addr,
						heading, nsndd, lock);
			else {
				if ((unsigned long)arg1 < nsndd)
					slot = arg1;
				else addr = arg1;
				prsndd(all, full, slot, phys, addr, heading,						nsndd, lock);
			}
			slot = addr = arg1 = arg2 = -1;
		} while (args[++optind]);
	} else for (slot = 0; slot < nsndd; slot++)
		prsndd(all, full, slot, phys, addr, heading, nsndd, lock);
}

/* print sndd function */
int
prsndd(all, full, slot, phys, addr, heading, size, lock)
int all, full, slot, phys, size;
long addr;
char *heading;
int lock;
{
	struct sndd snddbuf;

	readbuf(addr, (long)(Sndd_addr + slot * sizeof (snddbuf)), phys, -1,
		(char *)&snddbuf, sizeof (snddbuf), "send descriptor table");
	if ((snddbuf.sd_stat == SDUNUSED) && !all)
		return;
	if (full || lock)
		fprintf(fp, "%s", heading);
	if (addr > -1)
		slot = getslot(addr, Sndd_addr, sizeof (snddbuf), phys, size);
	if (slot == -1)
		fprintf(fp, "  - ");
	else fprintf(fp, "%4d", slot);
	fprintf(fp, " %6d %4d %4d %4d",
		snddbuf.sd_size,
		snddbuf.sd_mntid,
		snddbuf.sd_gift.gift_id,
		snddbuf.sd_gift.gift_gen);
	slot = proc_to_slot((long)snddbuf.sd_srvproc);
	if (slot == -1)
		fprintf(fp, "  -  ");
	else
		fprintf(fp, " %4d", slot);
	if (snddbuf.sd_queue)
		fprintf(fp, " %8x", snddbuf.sd_queue);
	else fprintf(fp, "  -      ");
	slot = ((long)snddbuf.sd_free.ls_next - Sndd_addr)/
		sizeof (struct sndd);
	if ((slot >= 0) && (slot < size))
		fprintf(fp, " %4d", slot);
	else fprintf(fp, "  -  ");
	fprintf(fp, "%s%s%s%s%s%s%s",
		(snddbuf.sd_stat & SDUSED) ? " used" : "",
		(snddbuf.sd_stat & SDLOCKED) ? " lck" : "",
		(snddbuf.sd_stat & SDSERVE) ? " serve" : "",
		(snddbuf.sd_stat & SDLINKDOWN) ? " ldown" : "",
		(snddbuf.sd_stat & SDWANT) ? " want" : "",
		(snddbuf.sd_stat & SDCACHE) ? " cache" : "",
		(snddbuf.sd_stat & SDMNDLCK) ? " mndlck" : "");
	fprintf(fp, "\n");
	if (lock) {
		fprintf(fp, "\tcondition variable sd_stat_cv %d\n\n",
			snddbuf.sd_stat_cv.waiters);
	}
	if (full) {
		fprintf(fp, "\t FHANDLE   VCODE   STASHP \n");
		fprintf(fp, "\t%8x  %6d %8x \n",
			snddbuf.sd_fhandle,
			snddbuf.sd_vcode,
			snddbuf.sd_stashp);

		fprintf(fp, "\tVCNT RMAJ/MIN  VFSPTR VFILOCKS    \n");
		fprintf(fp, "\t %3d %3u,%-3u",
			snddbuf.sd_vn.v_count,
			getemajor(snddbuf.sd_vn.v_rdev),
			geteminor(snddbuf.sd_vn.v_rdev));
		fprintf(fp, " %8x %8x",
			snddbuf.sd_vn.v_vfsp,
			snddbuf.sd_vn.v_filocks);
		fprintf(fp, "\n");

	}
}

/* get arguments for rduser function */
int
getrduser()
{
	int slot = -1;
	int all = 0;
	int lock = 0;
	int phys = 0;
	long addr = -1;
	long arg1 = -1;
	long arg2 = -1;
	int c;
	struct nlist rdusersym;
	int nuser;
	char *heading = "SLOT     NEXT  QUEUE  SRMNTINDX FCNT VCNT FRCNT  FWCNT  CFLAG \n";

	if (nl_getsym("rd_user", &rdusersym) == -1)
		error("rcvd user table not found\n");

	readmem(rdusersym.n_value, 1, -1, (char *)&Rduser_addr,
		sizeof (Rduser_addr), "Address of rcvd user table");

	if (nl_getsym("nrduser", &Nrduser) == -1)
		error("cannot determine size of rduser table\n");

	optind = 1;
	while ((c = getopt(argcnt, args, "elpw:")) != EOF) {
		switch (c) {
			case 'e' :	all = 1;
					break;
			case 'l' :	lock = 1;
					break;
			case 'p' :	phys = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	checkboot();
	readmem((long)Nrduser.n_value, 1, -1, (char *)&nuser,
		sizeof (nuser), "size of rcvd user table");
	fprintf(fp, "RCVD USER TABLE SIZE = %d\n", nuser);
	if (!lock)
		fprintf(fp, "%s", heading);
	if (args[optind]) {
		all = 1;
		do {
			getargs(nuser, &arg1, &arg2, phys);
			if (arg1 == -1)
				continue;
			if (arg2 != -1)
				for (slot = arg1; slot <= arg2; slot++)
					prrduser(all, slot, phys, addr,
						heading, nuser, lock);
			else {
				if ((unsigned long)arg1 < nuser)
					slot = arg1;
				else addr = arg1;
				prrduser(all, slot, phys, addr, heading,
					nuser, lock);
			}
			slot = addr = arg1 = arg2 = -1;
		} while (args[++optind]);
	} else for (slot = 0; slot < nuser; slot++)
		prrduser(all, slot, phys, addr, heading, nuser, lock);
}

/* print rd_user function */
int
prrduser(all, slot, phys, addr, heading, size, lock)
int all, slot, phys, size;
long addr;
char *heading;
int lock;
{
	struct rd_user rduser;

	readbuf(addr, (long)(Rduser_addr + slot * sizeof (rduser)), phys, -1,
		(char *)&rduser, sizeof (rduser), "rcvd user table");
	if ((rduser.ru_vcount == 0) && !all)
		return;
	if (lock)
		fprintf(fp, "%s", heading);
	if (addr > -1)
		slot = getslot(addr, Rduser_addr, sizeof (rduser),
			phys, size);
	if (slot == -1)
		fprintf(fp, "  - ");
	else fprintf(fp, "%4d", slot);
	fprintf(fp, " %8x %8x   %4u   %3u %3u %6u %6u",
		rduser.ru_next,
		rduser.ru_queue,
		rduser.ru_srmntid,
		rduser.ru_frwcnt,
		rduser.ru_vcount,
		rduser.ru_frcnt,
		rduser.ru_fwcnt);
	fprintf(fp, "   %c%c%c", rduser.ru_flag ? '-' : 'o',
		rduser.ru_flag & RU_CACHE_ON ? 'e' : '-',
		rduser.ru_flag & RU_CACHE_DISABLE ? 'd' : '-');
	fprintf(fp, "\n");
	if (lock) {
		fprintf(fp, "\tcondition variable ru_flag_cv: %d\n\n",
			rduser.ru_flag_cv.waiters);
	}
}
