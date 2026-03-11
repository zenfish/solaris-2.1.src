/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ecrit.c	1.6	92/08/20 SMI"	/* SVR4.0 6.2/18.2 */

#include	<string.h>
#include	<stdio.h>
#include	"globals.h"
#include	"debug.h"


typedef enum {
	LD_PHDR,	LD_INTERP,	LD_TEXT,	LD_DATA,
	LD_DYNA,	LD_SHLIB,	LD_NOTE,
	LD_EXTRA
} Segtype;


/*
 * The loader uses a `segment descriptor' list to describe the output
 * segments it can potentially create.   Additional segments may be added
 * using a map file.
 */
static Sg_desc seg_descs[] = {
	{{PT_PHDR, 0, 0, 0, 0, 0, PF_R + PF_X, 0},
		"phdr", 0, {NULL, NULL},
		(1 << SGA_TYPE) | (1 << SGA_FLAGS), NULL, 0},
	{{PT_INTERP, 0, 0, 0, 0, 0, PF_R, 0},
		"interp", 0, {NULL, NULL},
		(1 << SGA_TYPE) | (1 << SGA_FLAGS), NULL, 0},
	{{PT_LOAD, 0, 0, 0, 0, 0, PF_R + PF_X, 0},
		"text", 0, {NULL, NULL},
		(1 << SGA_TYPE) | (1 << SGA_FLAGS), NULL, 0},
	{{PT_LOAD, 0, 0, 0, 0, 0, PF_R + PF_W + PF_X, 0},
		"data", 0, {NULL, NULL},
		(1 << SGA_TYPE) | (1 << SGA_FLAGS), NULL, 0},
	{{PT_DYNAMIC, 0, 0, 0, 0, 0, PF_R + PF_W + PF_X, 0},
		"dynamic", 0, {NULL, NULL},
		(1 << SGA_TYPE) | (1 << SGA_FLAGS), NULL, 0},
	{{PT_SHLIB, 0, 0, 0, 0, 0, 0, 0},
		"shlib", 0, {NULL, NULL},
		(1 << SGA_TYPE) | (1 << SGA_FLAGS), NULL, 0},
	{{PT_NOTE, 0, 0, 0, 0, 0, 0, 0},
		"note", 0, {NULL, NULL},
		(1 << SGA_TYPE), NULL, 0},
	{{PT_NULL, 0, 0, 0, 0, 0, 0, 0},
		"", 0, {NULL, NULL},
		(1 << SGA_TYPE), NULL, 0}
};

static Listnode segnodes[] = {
	{(void *) &seg_descs[LD_PHDR], &segnodes[LD_PHDR + 1]},
	{(void *) &seg_descs[LD_INTERP], &segnodes[LD_INTERP + 1]},
	{(void *) &seg_descs[LD_TEXT], &segnodes[LD_TEXT + 1]},
	{(void *) &seg_descs[LD_DATA], &segnodes[LD_DATA + 1]},
	{(void *) &seg_descs[LD_DYNA], &segnodes[LD_DYNA + 1]},
	{(void *) &seg_descs[LD_SHLIB], &segnodes[LD_SHLIB + 1]},
	{(void *) &seg_descs[LD_NOTE], &segnodes[LD_NOTE + 1]},
	{(void *) &seg_descs[LD_EXTRA],	NULL}
};


/*
 * The input processing of the loader involves matching the sections of its
 * input files to an `entrance criteria definition'.  The entrance criteria
 * is different for either a static or dynamic linkage, and may even be
 * modified further using a map file.  Each entrance criteria is associated
 * with a segment descriptor, thus a mapping of input sections to output
 * segments is maintained.
 */
static Ent_crit stat_ent_crit[] = {
	{{NULL, NULL}, ".interp", SHT_PROGBITS, 0, 0,
		&seg_descs[LD_INTERP], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_PROGBITS,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_PROGBITS,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC + SHF_WRITE,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_NOBITS,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC + SHF_WRITE,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_SHLIB, 0, 0,
		&seg_descs[LD_SHLIB], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_NOTE, 0, 0,
		&seg_descs[LD_NOTE], 0, FALSE},
	{{NULL, NULL}, NULL, 0, 0, 0,
		&seg_descs[LD_EXTRA], 0, FALSE}
};

static Ent_crit dyn_ent_crit[] = {
	{{NULL, NULL}, ".interp", SHT_PROGBITS, 0, 0,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_PROGBITS,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, ".dynsym", SHT_DYNSYM,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, ".dynstr", SHT_STRTAB,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, ".hash", SHT_HASH, 0, 0,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_REL,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_RELA,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC,
		&seg_descs[LD_TEXT], 0, FALSE},
	{{NULL, NULL}, ".dynamic", SHT_DYNAMIC, 0, 0,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, ".plt", SHT_PROGBITS, 0, 0,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, ".got", SHT_PROGBITS, 0, 0,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_PROGBITS,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC + SHF_WRITE,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_NOBITS,
		SHF_ALLOC + SHF_WRITE, SHF_ALLOC + SHF_WRITE,
		&seg_descs[LD_DATA], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_SHLIB, 0, 0,
		&seg_descs[LD_SHLIB], 0, FALSE},
	{{NULL, NULL}, NULL, SHT_NOTE, 0, 0,
		&seg_descs[LD_NOTE], 0, FALSE},
	{{NULL, NULL}, NULL, 0, 0, 0,
		&seg_descs[LD_EXTRA], 0, FALSE}
};

static Listnode ecritnodes[(sizeof (dyn_ent_crit) / sizeof (Ent_crit))];


/*
 * All references to the above structures are made through the following two
 * global lists.
 */
List ecrit_list = {ecritnodes, NULL};
List seg_list   = {segnodes, &segnodes[LD_EXTRA]};

/*
 * Set entry criteria pointer to proper map, and initialize the global
 * ecrit_list.
 */
void
ecrit_setup()
{
	Ent_crit *	ecp;
	int		i = 0;

	ecp = dmode ? dyn_ent_crit : stat_ent_crit;
	for (; ecp->ec_segment != &seg_descs[LD_EXTRA]; ecp++, i++) {
		/*
		 * Establish links in ecrit_list.
		 */
		ecritnodes[i].data = (void *)ecp;
		ecritnodes[i].next = &ecritnodes[i + 1];
	}
	ecritnodes[i].data = (void *)ecp;
	ecritnodes[i].next = NULL;
	ecrit_list.tail = &ecritnodes[i];

}


/*
 * Print a virtual address map of input and output sections together with
 * mutiple symbol definitions (if they exist).
 */
static Boolean	symbol_title = TRUE;

static void
sym_mulref_title()
{
	(void) printf("\n\n\t\tMULTIPLY DEFINED SYMBOLS\n\n\n");
	(void) printf("symbol\t\t\t\t  definition used"
		"     also defined in\n\n");

	symbol_title = FALSE;
}
void
ldmap_out()
{
	Listnode *	lnp1, * lnp2, * lnp3;
	Os_desc *	osp;
	Sg_desc *	sgp;
	Is_desc *	isp;
	Word		bkt;
	Ldsym *		lsp;

	(void) printf("\t\tLINK EDITOR MEMORY MAP\n\n");
	if (rflag) {
		(void) printf("\noutput\t\tinput\t\tnew");
		(void) printf("\nsection\t\tsection\t\tdisplacement\tsize\n");
	} else {
		(void) printf("\noutput\t\tinput\t\tvirtual");
		(void) printf("\nsection\t\tsection\t\taddress\t\tsize\n");
	}

	for (LIST_TRAVERSE(&seg_list, lnp1, sgp)) {
		if (sgp->sg_phdr.p_type != PT_LOAD)
			continue;
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), lnp2, osp)) {
			(void) printf("%-8.8s\t\t\t%08.2lx\t%08.2lx\n",
				osp->os_name, osp->os_shdr->sh_addr,
				osp->os_shdr->sh_size);
			for (LIST_TRAVERSE(&(osp->os_isdescs), lnp3, isp)) {
			    (void) printf("\t\t%-8.8s\t%08.2lx\t%08.2lx %s\n",
				isp->is_name, (rflag) ?
				isp->is_displ : isp->is_vaddr,
				isp->is_shdr->sh_size,
				((isp->is_file != NULL) ?
				(char *)(isp->is_file->ifl_name) : Nullstr));
			}
		}
	}

	if (rflag)
		return;

	/*
	 * Check for any multiply referenced symbols (ie. symbols that have
	 * been overridden from a shared library).
	 */
	for (bkt = 0; bkt < SYM_NBKTS; bkt++) {
		for (LIST_TRAVERSE(&Ldsym_bkt[bkt], lnp1, lsp)) {
			CONST char *	name = lsp->ls_name;
			CONST char *	ducp, * adcp;

			/*
			 * Files that define a symbol are saved on the
			 * `ls_dfiles' list, if the head and tail of this
			 * list differ there must have been more than one
			 * symbol definition.  Ignore symbols that aren't
			 * needed, and any special symbols that the link editor
			 * may produce (generaly type ABS).
			 */
			if ((lsp->ls_ref == REF_DYN_SEEN) ||
			    (lsp->ls_dfiles.head == lsp->ls_dfiles.tail) ||
			    (lsp->ls_sym->st_shndx == SHN_ABS) ||
			    (strcmp(Fini_sym, name) == SAME) ||
			    (strcmp(Init_sym, name) == SAME) ||
			    (strcmp(Libv_sym, name) == SAME))
				continue;

			if (symbol_title)
				sym_mulref_title();

			ducp = lsp->ls_file->ifl_name;
			(void) printf("%-35.35s %s\n", name, ducp);
			for (LIST_TRAVERSE(&(lsp->ls_dfiles), lnp2, adcp)) {
				/*
				 * Ignore the referenced symbol.
				 */
				if (strcmp(adcp, ducp) != SAME)
					(void) printf((CONST char *)
						"\t\t\t\t\t\t\t%s\n", adcp);
			}
		}
	}
}

/*
 * Traverse the entrance criteria list searching for those sections
 * that havent been met and print error message.  (only in the case
 * of reordering)
 */
void
check_ent_crit()
{
	Listnode *	lnp;
	Ent_crit *	ecp;

	/*
	 *  Try to give as much information to the user about the specific
	 *  line in the mapfile.  If the line contains a file name then
	 *  output the filename too.  Hence we have two warning lines -
	 *  one for criterias where a filename is used and the other
	 *  for those without a filename.
	 */
	for (LIST_TRAVERSE(&ecrit_list, lnp, ecp)) {
		if ((ecp->ec_segment->sg_order) &&
		    !ecp->ec_used && ecp->ec_ndx) {
			if (ecp->ec_files.head != NULL &&
			    ecp->ec_files.head->data != NULL &&
			    (char *)(ecp->ec_files.head->data) != NULL) {
				lderror(ERR_WARNING, "mapfile: %s: %s: %s: "
				    "Entrance criteria not met",
				ecp->ec_segment->sg_name,
				ecp->ec_name,
				(char *)(ecp->ec_files.head->data));
			} else {
				lderror(ERR_WARNING, "mapfile: %s: %s:  "
				    "Entrance criteria not met",
				ecp->ec_segment->sg_name,
				ecp->ec_name);
			}
		}
	}
}
