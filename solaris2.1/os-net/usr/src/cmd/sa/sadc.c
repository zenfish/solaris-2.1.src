/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)sadc.c	1.18	92/08/20 SMI"

/*
	sadc.c - writes system activity binary data from /dev/kmem to a
		file or stdout.
	Usage: sadc [t n] [file]
		if t and n are not specified, it writes
		a dummy record to data file. This usage is
		particularly used at system booting.
		If t and n are specified, it writes system data n times to
		file every t seconds.
		In both cases, if file is not specified, it writes
		data to stdout.
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <nlist.h>
#include <unistd.h>
#include <memory.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <kstat.h>

#include <sys/types.h>
#include <sys/time.h>
#include <sys/sysinfo.h>

#include <sys/var.h>
#include <sys/stat.h>
#include <sys/fs/rf_acct.h>

#include <sys/proc.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include "sa.h"

static	kstat_ctl_t	*kc;		/* libkstat cookie */
static	int	ncpus;
static	kstat_t	**cpu_stat_list = NULL;

static	kstat_t	*sysinfo_ksp, *vminfo_ksp, *kmeminfo_ksp, *var_ksp;
static	kstat_t	*flckinfo_ksp, *system_misc_ksp, *ufs_misc_ksp, *rfs_misc_ksp;
static	kstat_t	*rfs_in_ksp, *rfs_out_ksp, *rf_srv_ksp, *rfc_ksp;
static	kstat_named_t	*ufs_ino_new_knp, *nproc_knp, *filecnt_knp;
static	kstat_named_t	*rfs_minserve_knp, *rfs_maxserve_knp;

#define	NULLIODEV (struct iodevinfo *) 0
static	struct	iodevinfo zeroiodev;
static	struct	iodevinfo *firstiodev = NULLIODEV;
static	struct	iodevinfo *lastiodev = NULLIODEV;
static	struct	iodevinfo *snip = NULLIODEV;
static	ulong_t	niodevs;

static	void	all_stat_init(void);
static	int	all_stat_load(void);
static	void	fail(int, char *, ...);
static	void	safe_zalloc(void **, int, int);
static	kid_t	safe_kstat_read(kstat_ctl_t *, kstat_t *, void *);
static	kstat_t	*safe_kstat_lookup(kstat_ctl_t *, char *, int, char *);
static	void	*safe_kstat_data_lookup(kstat_t *, char *);
static	void	init_iodevs(void);
static	int	iodevinfo_load(void);

static	char	*cmdname = "sadc";

static	struct var var;

static	struct sa d;
static	struct flckinfo flckinfo;

extern	time_t	 time();
static	long	ninode;

void
main(int argc, char **argv)
{
	int ct;
	unsigned ti;
	int fp;
	long min;
	struct stat buf;
	char *fname;
	struct iodevinfo *iodev;

	ct = argc >= 3? atoi(argv[2]): 0;
	min = time((long *) 0);
	ti = argc >= 3? atoi(argv[1]): 0;

	if ((kc = kstat_open()) == NULL)
		fail(1, "kstat_open(): can't open /dev/kstat");
	all_stat_init();
	init_iodevs();

	if (argc == 3 || argc == 1) {
		/*
		 * no data file is specified, direct data to stdout.
		 */
		fp = 1;
	} else {
		fname = (argc == 2) ? argv[1] : argv[3];
		/*
		 * Check if the data file is there.
		 * Check if data file is too old.
		 */
		if (stat(fname, &buf) == -1 || min - buf.st_mtime > 86400) {
			/*
			 * Data file does not exist: create one
			 */
			if ((fp = open(fname, O_WRONLY | O_CREAT, 0644)) == -1)
				fail(1, "creat failed");
		} else {
			/*
			 * Data file exists: open for appending
			 */
			if ((fp = open(fname, O_WRONLY | O_APPEND)) == -1)
				fail(1, "can't open data file");
		}
	}

	memset(&d, 0, sizeof (d));

	/*
	 * If n == 0, write the additional dummy record.
	 */
	if (ct == 0) {
		d.valid = 0;
		d.ts = min;
		d.niodevs = niodevs;
		write(fp, &d, sizeof (struct sa));
		for (iodev = firstiodev; iodev; iodev = iodev->next)
			write(fp, iodev, sizeof (struct iodevinfo));
	}

	for (;;) {

		while (kstat_chain_update(kc) ||
		    all_stat_load() || iodevinfo_load()) {
			all_stat_init();
			init_iodevs();
		}

		d.ts = time ((long *) 0);
		d.valid = 1;
		d.niodevs = niodevs;
		write(fp, &d, sizeof (struct sa));
		for (iodev = firstiodev; iodev; iodev = iodev->next)
			write(fp, iodev, sizeof (struct iodevinfo));
		if (--ct > 0) {
			sleep(ti);
		} else {
			close(fp);
			exit(0);
		}
	}
}

/*
 * Get various KIDs for subsequent all_stat_load operations.
 */

static void
all_stat_init(void)
{
	kstat_t *ksp;

	/*
	 * Initialize global statistics
	 */

	sysinfo_ksp	= safe_kstat_lookup(kc, "unix", 0, "sysinfo");
	vminfo_ksp	= safe_kstat_lookup(kc, "unix", 0, "vminfo");
	kmeminfo_ksp	= safe_kstat_lookup(kc, "unix", 0, "kmeminfo");
	var_ksp		= safe_kstat_lookup(kc, "unix", 0, "var");
	flckinfo_ksp	= safe_kstat_lookup(kc, "unix", 0, "flckinfo");
	system_misc_ksp	= safe_kstat_lookup(kc, "unix", 0, "system_misc");
	ufs_misc_ksp	= kstat_lookup(kc, "ufs", 0, "ufs_misc");
	rfs_misc_ksp	= kstat_lookup(kc, "rfs", 0, "rfs_misc");

	safe_kstat_read(kc, system_misc_ksp, NULL);
	filecnt_knp	= safe_kstat_data_lookup(system_misc_ksp, "filecnt");
	nproc_knp	= safe_kstat_data_lookup(system_misc_ksp, "nproc");

	if (ufs_misc_ksp != NULL) {
		safe_kstat_read(kc, ufs_misc_ksp, NULL);
		ufs_ino_new_knp = safe_kstat_data_lookup(ufs_misc_ksp,
			"ino_new");
		ninode = ((kstat_named_t *) safe_kstat_data_lookup(ufs_misc_ksp,
			"ufs_ninode"))->value.l;
	}

	if (rfs_misc_ksp != NULL) {
		safe_kstat_read(kc, rfs_misc_ksp, NULL);
		rfs_minserve_knp = safe_kstat_data_lookup(rfs_misc_ksp,
			"minserve");
		rfs_maxserve_knp = safe_kstat_data_lookup(rfs_misc_ksp,
			"maxserve");
		rfs_in_ksp = safe_kstat_lookup(kc, "rfs", 0, "rfsr_fsinfo");
		rfs_out_ksp = safe_kstat_lookup(kc, "rfs", 0, "rfcl_fsinfo");
		rf_srv_ksp = safe_kstat_lookup(kc, "rfs", 0, "rf_srv_info");
		rfc_ksp = safe_kstat_lookup(kc, "rfs", 0, "rfc_info");
	}

	/*
	 * Load constant values now -- no need to reread each time
	 */

	safe_kstat_read(kc, var_ksp, (void *) &var);

	/*
	 * Initialize per-CPU statistics
	 */

	ncpus = 0;
	for (ksp = kc->kc_chain; ksp; ksp = ksp->ks_next)
		if (strncmp(ksp->ks_name, "cpu_stat", 8) == 0)
			ncpus++;

	safe_zalloc((void **) &cpu_stat_list, ncpus * sizeof (kstat_t *), 1);

	ncpus = 0;
	for (ksp = kc->kc_chain; ksp; ksp = ksp->ks_next)
		if (strncmp(ksp->ks_name, "cpu_stat", 8) == 0 &&
		    kstat_read(kc, ksp, NULL) != -1)
			cpu_stat_list[ncpus++] = ksp;

	if (ncpus == 0)
		fail(1, "can't find any cpu statistics");
}

/*
 * load statistics, summing across CPUs where needed
 */

static int
all_stat_load(void)
{
	int i, j;
	cpu_stat_t cs;
	ulong *np, *tp;

	memset(&d, 0, sizeof (d));

	/*
	 * Global statistics
	 */

	safe_kstat_read(kc, sysinfo_ksp, (void *) &d.si);
	safe_kstat_read(kc, vminfo_ksp, (void *) &d.vmi);
	safe_kstat_read(kc, kmeminfo_ksp, (void *) &d.kmi);
	safe_kstat_read(kc, flckinfo_ksp, (void *) &flckinfo);
	safe_kstat_read(kc, system_misc_ksp, NULL);

	if (ufs_misc_ksp != NULL) {
		safe_kstat_read(kc, ufs_misc_ksp, NULL);
		d.szinode = ufs_ino_new_knp->value.ul;
	}

	d.szfile = filecnt_knp->value.ul;
	d.szproc = nproc_knp->value.ul;
	d.szlckr = flckinfo.reccnt;

	d.mszinode = ninode;
	d.mszfile = 0;
	d.mszproc = var.v_proc;
	d.mszlckr = 0;

	if (rfs_misc_ksp != NULL) {
		safe_kstat_read(kc, rfs_misc_ksp, NULL);
		d.minserve = rfs_minserve_knp->value.ul;
		d.maxserve = rfs_maxserve_knp->value.ul;
		safe_kstat_read(kc, rfs_in_ksp, (void *) &d.rfs_in);
		safe_kstat_read(kc, rfs_out_ksp, (void *) &d.rfs_out);
		safe_kstat_read(kc, rf_srv_ksp, (void *) &d.rf_srv);
		safe_kstat_read(kc, rfc_ksp, (void *) &d.rfc);
	}

	/*
	 * Per-CPU statistics.
	 */

	for (i = 0; i < ncpus; i++) {
		if (kstat_read(kc, cpu_stat_list[i], (void *) &cs) == -1)
			return (1);
		np = (ulong *) &d.csi;
		tp = (ulong *) &cs.cpu_sysinfo;
		for (j = 0; j < sizeof (cpu_sysinfo_t); j += sizeof (ulong_t))
			*np++ += *tp++;
		np = (ulong *) &d.cvmi;
		tp = (ulong *) &cs.cpu_vminfo;
		for (j = 0; j < sizeof (cpu_vminfo_t); j += sizeof (ulong_t))
			*np++ += *tp++;
	}

	/*
	 * Normalize CPU time for MP machines
	 */

	for (i = 0; i < CPU_STATES; i++)
		d.csi.cpu[i] /= ncpus;
	return (0);
}

static void
fail(int do_perror, char *message, ...)
{
	va_list args;

	va_start(args, message);
	fprintf(stderr, "%s: ", cmdname);
	vfprintf(stderr, message, args);
	va_end(args);
	if (do_perror)
		fprintf(stderr, ": %s", strerror(errno));
	fprintf(stderr, "\n");
	exit(2);
}

static void
safe_zalloc(void **ptr, int size, int free_first)
{
	if (free_first && *ptr != NULL)
		free(*ptr);
	if ((*ptr = (void *) malloc (size)) == NULL)
		fail(1, "malloc failed");
	memset(*ptr, 0, size);
}

kid_t
safe_kstat_read(kstat_ctl_t *kc, kstat_t *ksp, void *data)
{
	kid_t kstat_chain_id = kstat_read(kc, ksp, data);

	if (kstat_chain_id == -1)
		fail(1, "kstat_read(%x, '%s') failed", kc, ksp->ks_name);
	return (kstat_chain_id);
}

kstat_t *
safe_kstat_lookup(kstat_ctl_t *kc, char *ks_module, int ks_instance,
	char *ks_name)
{
	kstat_t *ksp = kstat_lookup(kc, ks_module, ks_instance, ks_name);

	if (ksp == NULL)
		fail(0, "kstat_lookup('%s', %d, '%s') failed",
			ks_module == NULL ? "" : ks_module,
			ks_instance,
			ks_name == NULL ? "" : ks_name);
	return (ksp);
}

void *
safe_kstat_data_lookup(kstat_t *ksp, char *name)
{
	void *fp = kstat_data_lookup(ksp, name);

	if (fp == NULL)
		fail(0, "kstat_data_lookup('%s', '%s') failed",
			ksp->ks_name, name);
	return (fp);
}

static void
init_iodevs(void)
{
	struct iodevinfo *iodev, *previodev, *comp;
	kstat_t *ksp;

	zeroiodev.next = NULLIODEV;
	iodev = &zeroiodev;
	niodevs = 0;

	/*
	 * Patch the snip in the iodevinfo list (see below)
	 */
	if (snip)
		lastiodev->next = snip;

	for (ksp = kc->kc_chain; ksp; ksp = ksp->ks_next) {

		if (ksp->ks_type != KSTAT_TYPE_IO)
			continue;
		previodev = iodev;
		if (iodev->next)
			iodev = iodev->next;
		else {
			safe_zalloc((void **) &iodev->next,
				sizeof (struct iodevinfo), 0);
			iodev = iodev->next;
			iodev->next = NULLIODEV;
		}
		iodev->ksp = ksp;
		iodev->ks = *ksp;
		memset ((void *) &iodev->kios, 0, sizeof (kstat_io_t));
		iodev->kios.wlastupdate = iodev->ks.ks_crtime;
		iodev->kios.rlastupdate = iodev->ks.ks_crtime;

		/*
		 * Insertion sort on ks_name
		 */
		comp = &zeroiodev;
		while (strcmp(iodev->ks.ks_name, comp->next->ks.ks_name) > 0)
			comp = comp->next;
		if (previodev != comp) {
			previodev->next = iodev->next;
			iodev->next = comp->next;
			comp->next = iodev;
			iodev = previodev;
		}
		niodevs++;
	}
	/*
	 * Put a snip in the linked list of iodevinfos.  The idea:
	 * If there was a state change such that now there are fewer
	 * iodevs, we snip the list and retain the tail, rather than
	 * freeing it.  At the next state change, we clip the tail back on.
	 * This prevents a lot of malloc/free activity, and it's simpler.
	 */
	lastiodev = iodev;
	snip = iodev->next;
	iodev->next = NULLIODEV;

	firstiodev = zeroiodev.next;
}

static int
iodevinfo_load(void)
{
	struct iodevinfo *iodev;

	for (iodev = firstiodev; iodev; iodev = iodev->next) {
		if (kstat_read(kc, iodev->ksp, (void *) &iodev->kios) == -1)
			return (1);
	}
	return (0);
}
