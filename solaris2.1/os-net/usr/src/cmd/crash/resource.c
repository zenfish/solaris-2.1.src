#ident	"@(#)resource.c	1.5	92/09/17 SMI"		/* SVr4.0 1.3.5.1 */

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
 * This file contains code for the crash functions:  resource, srmount.
 */

#include <nlist.h>
#include <stdio.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <sys/vnode.h>
#include <sys/nserve.h>
#include <sys/list.h>
#include <sys/rf_messg.h>
#include <sys/rf_comm.h>
#include <sys/rf_adv.h>
#include "crash.h"

static struct nlist Resources;			/* namelist symbol */

/* get arguments for resource function */
int
getresrc()
{
	int slot = -1;
	int c;


	optind = 1;
	while ((c = getopt(argcnt, args, "w:")) != EOF) {
		switch (c) {
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}
	checkboot();

	prresrc();

}

int
prresrc()
{
	int slot = -1;
	int i;
	struct rf_resource_head rh;
	struct rf_resource resrc, *next;

	if (nl_getsym("rf_resource_head", &Resources) == -1)
		error("rf_resource_head not found\n");

	readmem((long)Resources.n_value, 1, -1, (char *)&rh, sizeof (rh),
		"rf_resource_head");
	next = rh.rh_nextp;

	fprintf(fp, "          NAME   RMOUNTP   ROOTVP   RCVDP   FLAGS \n");

	while (next != (rf_resource_t *)Resources.n_value){
		readmem(next, 1, -1, &resrc, sizeof (resrc), "resource");

		fprintf(fp, "%14s  %8x %8x %8x", resrc.r_name, resrc.r_mountp,
			resrc.r_rootvp, resrc.r_queuep);

		fprintf(fp, "  %s%s%s\n",
			(resrc.r_flags & R_RDONLY) ? "r" : "-",
			(resrc.r_flags & R_CACHEOK) ? "c" : "-",
			(resrc.r_flags & R_UNADV) ? "u" : "-");

		next = resrc.r_nextp;
	}
}

/* get arguments for srmount function */
int
getsrmount()
{
	int slot = -1;
	int phys = 0;
	long addr = -1;
	int c;


	optind = 1;
	while ((c = getopt(argcnt, args, "pw:")) != EOF) {
		switch (c) {
			case 'p' :	phys = 1;
					break;
			case 'w' :	redirect();
					break;
			default  :	longjmp(syn, 0);
		}
	}

	checkboot();

	if (!args[optind])
		longjmp(syn, 0);

	fprintf(fp, "SYSID   MNDX RCNT  BCOUNT  FLAGS \n");
	do {
		if ((addr = strcon(args[optind++], 'h')) == -1)
			error("\n");
		prsrmount(phys, addr);
	} while (args[optind]);

	fprintf(fp, "\n");
}

/* print server mount list */
int
prsrmount(phys, addr)
int phys;
long addr;
{
	struct sr_mount srmntbuf, *sptr;

	sptr = (struct sr_mount *)addr;
	while (1) {
		readbuf(sptr, 0, phys, -1, &srmntbuf, sizeof (srmntbuf),
			"server mount list");
		fprintf(fp, " %4x %4u %4u  %6u",
			srmntbuf.srm_sysid,
			srmntbuf.srm_mntid,
			srmntbuf.srm_refcnt,
			srmntbuf.srm_slpcnt);
		fprintf(fp, "   %s",
			(srmntbuf.srm_flags & SRM_RDONLY) ? " ro" : " rw");
		fprintf(fp, "%s%s\n",
			(srmntbuf.srm_flags & SRM_LINKDOWN) ? " ldown" : "",
			(srmntbuf.srm_flags & SRM_FUMOUNT) ? " fumnt" : "");
		sptr = srmntbuf.srm_nextp;
		if (sptr == NULL)
			break;
	}
}
