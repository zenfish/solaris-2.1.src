/*	@(#)modinfo.c 1.1 88/12/16 SMI	*/

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <stdio.h>
#include <sys/modctl.h>
#include <sys/errno.h>

int wide;
int count = 0;
int first_mod = 1;

static char *header   = " Id Loadaddr  Size Info Rev Module Name\n";
static char *cheader  =
" Id    Loadcnt Module Name                            State\n";

/*
 * Display information of all loaded modules
 */
main(argc, argv)
	int argc;
	char *argv[];
{
	struct modinfo modinfo;
	void *nextlink;
	int info_all = 1;
	int id;
	char opt;
	extern int optind;
	extern char *optarg;

	extern errno;

	id = -1;	/* assume we're getting all loaded modules */
	nextlink = NULL;

	while ((opt = getopt(argc, argv, "i:w:c")) != -1) {
		switch (opt) {
		case 'i':
			if (sscanf(optarg, "%d", &id) != 1)
				fatal("Invalid id %s\n", optarg);
			if (id == -1)
				id = 0;
			info_all = 0;
			break;
		case 'w':
			wide++;
			break;
		case 'c':
			count++;
			break;
		}
	}
	/*
	 * Next id of -1 means we're getting info on all modules.
	 */
	modinfo.mi_id = modinfo.mi_nextid = id;
	if (info_all)
		modinfo.mi_info = MI_INFO_ALL;
	else
		modinfo.mi_info = MI_INFO_ONE;

	if (count)
		modinfo.mi_info |= MI_INFO_CNT;

	do {
		/*
		 * Get module information.
		 * If modinfo.mi_nextid == -1, get info about the
		 * next installed module with id > "id."
		 * Otherwise, get info about the module with id == "id."
		 */
		if (modctl(MODINFO, id, &modinfo) < 0) {
			if (!info_all)
				error("can't get module information");
			break;
		}

		if (first_mod) {
			first_mod = 0;
			printf(count ? cheader : header);
		}
		if (count)
			print_cinfo(&modinfo);
		else
			print_info(&modinfo);
		/*
		 * If we're getting info about all modules, the next one
		 * we want is the one with an id greater than this one.
		 */
		id = modinfo.mi_id;
	} while (info_all);

	exit(0);
}

/*
 * Display loadcounts.
 */
print_cinfo(struct modinfo *mi)
{
	printf("%3d %10d %-32s", mi->mi_id, mi->mi_loadcnt, mi->mi_name);
	printf(" %s/%s\n", mi->mi_state & MI_LOADED ? "LOADED" : "UNLOADED",
		mi->mi_state & MI_INSTALLED ? "INSTALLED" : "UNINSTALLED");
}

/*
 * Display info about a loaded module.
 */
print_info(mi)
	struct modinfo *mi;
{
	register int i;
	register int n;
	register char p0;
	char namebuf[256];

	for (n = 0; n < MODMAXLINK; n++) {
		if (mi->mi_msinfo[n].msi_linkinfo[0] == '\0')
			break;
		printf("%3d %8x%6x ", mi->mi_id, mi->mi_base, mi->mi_size);

		p0 = mi->mi_msinfo[n].msi_p0;

		if (p0 != -1)
			printf("%3d ", p0 & 0xff);
		else
			printf("  - ");

		printf("  %d  ", mi->mi_rev);

		mi->mi_name[MODMAXNAMELEN - 1] = '\0';
		mi->mi_msinfo[n].msi_linkinfo[MODMAXNAMELEN - 1]
		     = '\0';

		namebuf[0] = '\0';
		if (wide) {
			printf("%s (%s)\n", mi->mi_name, 
			    mi->mi_msinfo[n].msi_linkinfo);
		} else {
			sprintf(&namebuf[strlen(namebuf)], "%.*s (%.*s)",
			    255, mi->mi_name, 
			    252 - (strlen(mi->mi_msinfo[n].msi_linkinfo)),
			    mi->mi_msinfo[n].msi_linkinfo);
			printf("%.42s\n", namebuf);
		}
	}
}

usage()
{
	fatal("usage:  modinfo [-w] [-i <id_number>]\n");
}
