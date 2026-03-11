/*	Copyright (c) 1991 Sun Microsystems, Inc.		*/
/*	All Rights Reserved					*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF		*/
/*	Sun Microsystems, Inc.					*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)stab.c	1.5	92/07/14 SMI"    /* SVR4 6.2/18.2 */

/*
 * This file contains all functions relating to stab processing.  The
 * stab table is compressed by eliminating duplicate include file entries.
 */

/*
 * Imports
 */
#include	<stdio.h>
#include	<string.h>
#include	<stab.h>
#include	<memory.h>
#include	"globals.h"
#ifdef	__STDC__
#include	<unistd.h>
#include	<stdlib.h>
#endif
#include	<signal.h>
#include	<ctype.h>
#include	<sys/param.h>

#ifndef	__STDC__
extern char *	getcwd();
#endif

#define	NINCL_STACK	10		/* Size of the include stack */
#define	INCL_HASH	64		/* Size of header file hash table */
#define	OFFSET		8		/* Byte Offset into struct nlist */
					/* where relocation entry points to */

static int	header_num = 0;	/* Header file number (ordinal) */

/*
 * Data structure that holds persistent data that sbfocus_symbol & sbfocus_close
 * needs. Passing in a pointer to this struct makes them re-entrant.
 */
struct sbld_tag {
	FILE	*fd;
	int	failed;
};

typedef struct sbld_tag *Sbld, Sbld_rec;

static	Sbld_rec	sb_data = { NULL, 0 };	/*
						 * holds information needed
						 * by sbfocus_symbol and
						 * sbfocus_close
						 */
/*
 * Data structure to hold stab relocation information.  This is necessary
 * to enable stab table compression.  The offset field holds the offset
 * (byte) into the .stab section and the entries field holds the number of
 * .stab entries that have been eliminated between this .rela.stab entry
 * and the previous one.
 */

struct stab_rela {
	Word	offset;
	Word	entries;
	Word	exclude;
};

typedef struct stab_rela Stab_rela;

static	Stab_rela	*stab_rela_table;
static	int		stab_rela_entries;
static	int		rem_top = 1;

/*
 * Data structure to keep track of the special stabs that have n_type == 0
 */

typedef struct file_stab File_stab;

struct file_stab {
	struct nlist sym;
	File_stab *next;
};

/*
 * Info about each include file
 */
typedef struct incl Incl;

struct incl {
	char	*name;			/* Name of header file */
	int	nstatic;		/* # of statics in the file */
	int	nsymbols;		/* # of symbols in header file */
	int	checksum;		/* Checksum for header file */
	int	ord;			/* Ordinal # of header file */
	int	exclude;		/* Flag: include/exclude syms */
	struct	nlist	*sym;		/* necessary to adjust size */
	Incl	*next;			/* Linked Hash list */
};

static	Incl	**incl_stack;		/* Include file stack */
static	int	stack_size;			/* Size of incl_stack */
static	Incl	**stkp;			/* Stack pointer */
static	Incl	*incl_table[INCL_HASH];	/* Table saved for pass 2 */
static	Incl	*cur_incl;		/* Current header file */

/*
 * cache the current working directory to prevent repeated calls to getcwd.
 */
static	char	*cwd = NULL;
static	int	cwd_len;		/*  strlen(cwd)  */
static	int	new_size = 0;		/*  size of new string table  */
static	struct	nlist *last_sym;	/*  last sym with n_type == 0  */
static	int	total_strtab_size = 0;	/*  size of existing string table  */
static	int	strtab_offset = 0;	/*  where to write new string  */
static	char	*new_strtab = NULL;	/*  pointer to new string table  */
static	int	first_file;		/*  size of last string table  */

/*
 * List of error messages
 */
static CONST char *Errmsg_missing_scn = "Missing section: %s in file: %s";
static CONST char *Errmsg_extra_scn = "Extra section: %s in file: %s";
static CONST char *Errmsg_malf_tbl = "Malformed %s table";
static CONST char *Errmsg_malf_scn = "Malformed %s section";
static CONST char *Errmsg_sbfocus = "%s SourceBrowser data will be lost.";

/*
 * Local Functions Declarations
 */
LPROTO(void stab_pass1, (Is_desc *, Is_desc *));
LPROTO(void stab_pass2, (Os_desc *, Is_desc *, Is_desc *, Ofl_desc * ofl));
LPROTO(int number_of_entries, (Is_desc *));
LPROTO(int read_stab_rela_entries, (Is_desc *));
LPROTO(void update_stab_rela, (Word));
LPROTO(void rebuild_stab_rela_table, (Ofl_desc *, Os_desc *, Is_desc *));
LPROTO(void invoke_browse_function, (Is_desc *, Is_desc *, Ofl_desc *));
LPROTO(void sbfocus_symbol, (Sbld, CONST char *, char *, char *));
LPROTO(void sbfocus_close, (Sbld));
LPROTO(void add_file_entry, (File_stab **, File_stab **, struct nlist *));
LPROTO(int stabs_remaining, (File_stab *));
LPROTO(void index_pass1, (Is_desc *, Is_desc *));
LPROTO(void index_pass2, (Is_desc *, Is_desc *));
LPROTO(Incl *find_ord, (char *, int));
LPROTO(int find_prev, (Incl *));
LPROTO(int hash, (char *));
LPROTO(void alloc_inclstack, (void));
LPROTO(void start_incl1, (char *, int, struct nlist *));
LPROTO(void end_incl1, (void));
LPROTO(int start_incl2, (struct nlist *, char *, int));
LPROTO(int end_incl2, (void));
LPROTO(void stab1, (struct nlist *, char *));
LPROTO(void merge_headers, (void));
LPROTO(void sigpipe_handler, (void));


/*
 * Stab table compression
 *
 * A stack of include files is created and manipulated.  There also exists
 * a hash table of include files.  This hash table contains information
 * about include files.
 *
 */

/*
 * Local Functions Definitions
 */

/*
 * Allocate the intial include file stack.
 * The stack will grow if necessary.
 */
static void
alloc_inclstack()
{
	incl_stack = (Incl **) mymalloc(NINCL_STACK*sizeof (Incl *));
	stkp = incl_stack;
	stack_size = NINCL_STACK;
}

/*
 * Enter a new include file.
 * Stack the current one, if it is active.
 * Allocate a structure and initialize it.
 */
static void
start_incl1(str, ord, sym2)
char	*str;
int	ord;
struct	nlist	*sym2;
{
	char	*name;
	int	n;
	register char *namespace;

	if (stkp >= &incl_stack[stack_size]) {
		n = stkp - incl_stack;
		stack_size += NINCL_STACK;
		if ((incl_stack = (Incl **) realloc (incl_stack,
		    stack_size * sizeof (Incl *))) == 0)
			lderror(ERR_FATAL,
			    "ran out of memory (start_incl1)");
		stkp = &incl_stack[n];
	}
	*stkp++ = cur_incl;
	name = str;
	cur_incl = (Incl *) mymalloc(sizeof (Incl));
	namespace = mymalloc(strlen(name) + 1);
	cur_incl->name = strcpy(namespace, name);
	cur_incl->nstatic = 0;
	cur_incl->nsymbols = 0;
	cur_incl->checksum = 0;
	cur_incl->ord = ord;
	cur_incl->exclude = 0;
	cur_incl->next = NULL;
	cur_incl->sym = sym2;
}

/*
 * Found the end of an include file.
 * Hash on its name and enter it into the
 * has table.  Pass two will find it by
 * its name and ordinal number.
 * Also, pop one off of the stack.
 */
static void
end_incl1()
{
	int	h;

	h = hash(cur_incl->name);
	cur_incl->next = incl_table[h];
	incl_table[h] = cur_incl;
	cur_incl = *--stkp;
}

/*
 * Found a dbx symbol in pass one.
 * If there is an active header file, include the info.
 * The checksum is the summation of all the characters except for
 * filenumbers which are digits immediately following an open
 * parenthesis in the n_name field of the nlist
 * structure.
 */
static void
stab1(sym, str)
struct	nlist	*sym;
char	*str;
{
	register char	*cp;

	if (cur_incl == NULL) {
		return;
	}
	cur_incl->nsymbols++;
	if (sym->n_type == N_STSYM || sym->n_type == N_LCSYM ||
	    sym->n_type == N_EXCL) {
		cur_incl->nstatic++;
	}
	cp = str;
	if (sym->n_type != N_EXCL && cp != NULL) {
		while (*cp != '\0') {
			cur_incl->checksum += *cp;
			if (*cp == '(') {
				while (*++cp != '\0' && isdigit(*cp))
					;
				/*
				    If no more symbols then return
				    else continue at the top loop
				*/
				if (*cp == '\0')
					return;
				else
					continue;
			}
			cp++;
		}
	}
}

/*
 * See what header files can be excluded from the final output.
 * The important goal here is to determine how many symbols
 * will be excluded so that sym->n_desc can be adjusted.
 */
static void
merge_headers()
{
	register Incl	*ip;
	register Incl	**ipp;

	for (ipp = incl_table; ipp < &incl_table[INCL_HASH]; ipp++) {
		for (ip = *ipp; ip != NULL; ip = ip->next) {
			ip->exclude = find_prev(ip);
			if (ip->exclude) {
				ip->sym->n_desc -= (ip->nsymbols + 1);
			}
		}
	}
	cur_incl = NULL;
}

/*
 * Found the beginning of a header file in pass2.
 * Find the struct for the header file created in pass1.
 * See if there is an identical struct for a header file
 * with a lower ordinal value.  If so, the symbols in this
 * file can be discarded.
 */
static int
start_incl2(sym, str, ord)
struct	nlist	*sym;
char	*str;
int	ord;
{
	if (stkp >= &incl_stack[stack_size]) {
		lderror(ERR_FATAL, "include stack too deep");
	}
	*stkp++ = cur_incl;
	cur_incl = find_ord(str, ord);
	sym->n_value = cur_incl->checksum;
	if (cur_incl->exclude) {
		sym->n_type = N_EXCL;
	}
	return (cur_incl->exclude);
}

/*
 * End of include file seen.  Pop it off stack and return value
 * to continue excluding properly.
 */
static int
end_incl2()
{
	cur_incl = *--stkp;
	return (cur_incl != NULL && cur_incl->exclude);
}

/*
 * Find a header file with a given ordinal number.
 */
static Incl	*
find_ord(str, ord)
char	*str;
int	ord;
{
	register Incl	*ip;
	int	h;

	h = hash(str);
	for (ip = incl_table[h]; ip != NULL; ip = ip->next) {
		if (ip->ord == ord) {
			return (ip);
		}
	}
	lderror(ERR_FATAL, "no include table entry for header file '%s'",
	    str);
	return (NULL);
}

/*
 * Try to find an identical header file with a lower ordinal number.
 */
static int
find_prev(incl)
register Incl	*incl;
{
	register Incl	*ip;
	int	h;

	if (incl->nstatic > 0) {
		return (0);
	}
	h = hash(incl->name);
	for (ip = incl_table[h]; ip != NULL; ip = ip->next) {
		if (ip->nsymbols == incl->nsymbols &&
		    ip->nstatic == 0 &&
		    ip->checksum == incl->checksum &&
		    ip->ord < incl->ord &&
		    strcmp(incl->name, ip->name) == 0) {
			return (1);
		}
	}
	return (0);
}

/*
 * Compute a hash from a string.
 * Simply sum the characters and mod.
 */
static int
hash(str)
char	*str;
{
	register int	sum;
	register char	*cp;

	sum = 0;
	for (cp = str; *cp; cp++) {
		sum += *cp;
	}
	return (sum % INCL_HASH);
}

/*
 * Scan through list of input sections and match .stab and .stabstr
 * sections.
 */
void
#ifdef	__STDC__
rebuild_stab_table(Ofl_desc * ofl)
#else
rebuild_stab_table(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode	*np1;	/* Node pointer. */
	Sg_desc		*sgp;	/* Segment descriptor pointer. */
	Listnode	*np2;	/* Node pointer. */
	Os_desc		*osp;	/* Output section pointer. */
	Os_desc		*stabptr; /* Pointer to stab segment */
	Os_desc		*stabstrptr; /* Pointer to stab string table */
	Is_desc		*isp1;	/* Input section pointer */
	Is_desc		*isp2;	/* Input section pointer */

	stabptr = NULL;
	stabstrptr = NULL;
	for (LIST_TRAVERSE(&seg_list, np1, sgp))
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), np2, osp)) {
			if (strcmp(osp->os_name, ".stab")  == SAME)
				stabptr = osp;
			if (strcmp(osp->os_name, ".stabstr") == SAME)
				stabstrptr = osp;
		}
	if ((stabptr != NULL && stabstrptr == NULL) ||
	    (stabptr == NULL && stabstrptr != NULL))
		lderror(ERR_FATAL, Errmsg_malf_tbl, "stab");

	/*
	 * No stab section found.  Not compiled with -g or -s flag used
	 */
	if (stabptr == NULL && stabstrptr == NULL)
		return;

	/*
	 * Allocate the include stack.
	 */
	alloc_inclstack();
	/*
	 * Pass1.  One has to traverse a .stab section and its associated
	 * .stabstr section simultaneously.
	 */
	np2 = (&(stabstrptr->os_isdescs))->head;
	for (LIST_TRAVERSE(&(stabptr->os_isdescs), np1, isp1)) {
		if (np2 == NULL)
			lderror(ERR_FATAL, Errmsg_missing_scn,
			    ".stabstr", isp1->is_file->ifl_name);
		isp2 = (Is_desc *)np2->data;
		stab_pass1(isp1, isp2);
		np2 = np2->next;
	}
	if (np2 != NULL)
		lderror(ERR_FATAL, Errmsg_extra_scn,
		    ".stabstr", isp2->is_file->ifl_name);
	header_num = 0;
	merge_headers();
	/*
	 * Pass2.  Write out the compressed stab table.
	 */
	np2 = (&(stabstrptr->os_isdescs))->head;
	for (LIST_TRAVERSE(&(stabptr->os_isdescs), np1, isp1)) {
		isp2 = (Is_desc *)np2->data;
		stab_pass2(stabptr, isp1, isp2, ofl);
		np2 = np2->next;
	}
}

/*
 * First pass of all stabs.
 */
static void
stab_pass1(isp1, isp2)
Is_desc *isp1, *isp2;
{
	struct nlist *sym, *sym1 = NULL;
	char *str;
	int n, tot;
	int strtab_size = 0;
	int first_sym = 1;
	Elf_Void *	data;

	/*
	 * Sanity checks
	 */
	if (isp2 == NULL)
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab");
	if ((isp1->is_indata == NULL && isp2->is_indata != NULL) ||
	    (isp1->is_indata != NULL && isp2->is_indata == NULL))
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab");
	if (strcmp(isp1->is_file->ifl_name,
	    isp2->is_file->ifl_name) != SAME)
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab");

	/*
	 * As we are going to update the data buffer, allocate a new copy.
	 * It would be nice if this could be done after the output data
	 * buffers had been allocated.
	 */
	data = (Elf_Void *)mymalloc(isp1->is_indata->d_size);
	(void) memcpy(data, isp1->is_indata->d_buf, isp1->is_indata->d_size);
	isp1->is_indata->d_buf = data;

	tot = isp1->is_indata->d_size/sizeof (struct nlist);
	/*
	 * Setup index n to traverse stab list
	 */
	tot = isp1->is_indata->d_size/sizeof (struct nlist);
	n = tot;
	while (n) {
		sym = (struct nlist *)isp1->is_indata->d_buf + (size_t)(tot-n);
		if (sym->n_type == 0) {
			if (first_sym)
				first_sym = 0;
			else
				strtab_size += sym1->n_value;
			sym1 = sym;  /*  Keep file stab entry  */
		}
		str = (char *) isp2->is_indata->d_buf +
		    (size_t)sym->n_un.n_strx + strtab_size;
		/*
		 *  0xe0 is what was previously N_STAB.  As a.out.h
		 *  went away and N_STAB did not get into stab.h....
		 */
		if (sym->n_type & 0xe0) {
			if (sym->n_type == N_BINCL) {
			/* Beginning of header file seen */
				start_incl1(str, header_num, sym1);
				header_num++;
			} else if (sym->n_type == N_EINCL) {
			/* End of header file */
					end_incl1();
			} else stab1(sym, str);
		}
		n--;
	}
}

/*
 * Second pass.  The actual stab deletions are being done here.  Act
 * upon information obtained from pass1.
 */
static void
#ifdef	__STDC__
stab_pass2(Os_desc * osp, Is_desc * isp1, Is_desc * isp2, Ofl_desc * ofl)
#else
stab_pass2(osp, isp1, isp2, ofl)
	Os_desc *	osp;
	Is_desc *	isp1, * isp2;
	Ofl_desc *	ofl;
#endif
{
	struct nlist *sym, *sym1, *tsym, sym0;
	char *str;
	int n, tot;
	int exclude = 0;
	int ret;
	File_stab *head = NULL, *tail = NULL;
	int strtab_size = 0;
	int first_sym = 1;

	stab_rela_entries = number_of_entries(isp1);
	/* Read in all entries from .rela.stab section */
	if (stab_rela_entries) {
		stab_rela_table = (Stab_rela *)
		    mycalloc (stab_rela_entries * sizeof (Stab_rela));
		ret = read_stab_rela_entries(isp1);
		/* Make sure number of entries read in match */
		if (ret != stab_rela_entries)
			lderror(ERR_FATAL,
			    "Incorrect number of stab relocations read in");
	}

	tot = isp1->is_indata->d_size/sizeof (struct nlist);
	n = tot;
	/*
	 * Loop through all the existing stabs and look for include files.
	 * Also look for source browser stabs and take the appropriate action.
	 */
	(void) memset(&sym0, 0, sizeof (struct nlist));
	while (n) {
		sym = (struct nlist *)isp1->is_indata->d_buf + (size_t)(tot-n);
		if (sym->n_type == 0) {
			if (first_sym)
				first_sym = 0;
			else
				strtab_size += sym0.n_value;
			sym0 = *sym;
			/*  Special stab entry - filename */
			add_file_entry(&head, &tail, sym);
		}
		str = (char *) isp2->is_indata->d_buf +
		    (size_t)sym->n_un.n_strx + strtab_size;
		if (tot == n) {
			sym1 = sym;  /*  Keep first stab entry  */
			tsym = sym1;
		}
		/*
		 * If stab is of type N_BROWS call sbfocus_symbol with the
		 * appropriate arguments.
		 */
		if (sym->n_type == N_BROWS) {
			if (rflag) {
				sbfocus_symbol(&sb_data, ofl->ofl_name,
				    "-r", str);
			} else {
				sbfocus_symbol(&sb_data, ofl->ofl_name,
				    "-x", str);
			}
		}
		if (sym->n_type & 0xe0) {
			if (sym->n_type == N_BINCL) {
				exclude = start_incl2(sym, str, header_num);
				header_num++;
				*tsym++ = *sym;
			} else if (sym->n_type == N_EINCL) {
				if (exclude) {
					exclude = end_incl2();
					/*
					 * stab entry being excluded, update
					 * relocation entries.
					 */
					update_stab_rela((Word)(sym-sym1)
					    * sizeof (struct nlist));
				} else {
					exclude = end_incl2();
					*tsym++ = *sym;
				}
			} else if (!exclude) {
				*tsym++ = *sym;
			} else if (exclude) {
				/*
				 * stab entry being excluded, update
				 * relocation entries.
				 */
				update_stab_rela((Word)(sym-sym1)
				    * sizeof (struct nlist));
			}
		} else
			*tsym++ = *sym;
		n--;
	}
	/*
	 * Adjust the section header sh_size and also the d_size.
	 * As we're now about to walk all over the shdr we'ed better allocate
	 * a new one.
	 */
	{
		Shdr *	shdr = (Shdr *)mymalloc(sizeof (Shdr));
		(void) memcpy(shdr, isp1->is_shdr, sizeof (Shdr));
		isp1->is_shdr = shdr;
	}

	isp1->is_indata->d_size = stabs_remaining(head) *
	    sizeof (struct nlist);
	isp1->is_shdr->sh_size = isp1->is_indata->d_size;
	if (stab_rela_entries) {
		/*
		 * Rebuild the .rela.stab section with the correct
		 * offsets as some of the stab entries have been
		 * deleted.
		 */
		rebuild_stab_rela_table(ofl, osp, isp1);
		free (stab_rela_table);
	}
	rem_top = 1;
}

/*
 * How many entries exist in the list of .rela.stab sections.
 */
static int
number_of_entries(isp)
Is_desc *isp;
{
	register int sum = 0;
	Listnode		*np1; /*  Temporary node pointer */
	register Is_desc	*isp1; /* Temporary insect pointer */

	for (LIST_TRAVERSE(&(isp->is_relisdesc), np1, isp1)) {
		sum += isp1->is_shdr->sh_size/isp1->is_shdr->sh_entsize;
	}
	return (sum);
}

/*
 * Read in the entries from the .rela.stab sections.
 */
static int
read_stab_rela_entries(isp)
Is_desc *isp;
{
	Listnode		*np1; /*  Temporary node pointer */
	register Is_desc	*isp1; /* Temporary insect pointer */
	register int 	k, n = 0, ent;
	register Rel	*rlp;

	for (LIST_TRAVERSE(&(isp->is_relisdesc), np1, isp1)) {
		ent = isp1->is_shdr->sh_size/isp1->is_shdr->sh_entsize;
		for (k = 0; k < ent; k++) {
			rlp = (Rel *) isp1->is_indata->d_buf+(size_t)k;
			stab_rela_table[k+n].offset =  rlp->r_offset;
		}
		n += ent;
	}
	return (n);
}

/*
 * Find out which .rela.stab entry should be modified to account for
 * stabs being deleted due to stab table compression.
 */
static void
update_stab_rela(off)
Word off;
{
	int top = rem_top;
	int mid;
	int bottom = stab_rela_entries-1;

	/*  If the number of stab relocations is zero return */
	if (stab_rela_entries == 0)
		return;

	/*
	 *  If the offset in the first stab relocation is greater than
	 *  the byte offset of the stab entry being eliminated, update
	 *  entries.
	 */
	if (stab_rela_table[0].offset > off) {
		stab_rela_table[0].entries++;
		if (stab_rela_table[0].offset == (off + OFFSET))
			stab_rela_table[0].exclude = 1;
		return;
	}

	/*
	 *  Check for other boundary condition.  If stab entry being
	 *  eliminated is at a byte offset greater than the offset in
	 *  last .rela.stab entry, do nothing.
	 */
	if (stab_rela_table[stab_rela_entries-1].offset < off)
		return;
	/*
	 *  Remembered the last point where .rela.stab entry was
	 *  affected.  IMPORTANT - This algorithm assumes that all the
	 *  .rela.stab entries have monotonically increasing r_offset
	 *  fields.
	 */
	if (stab_rela_table[top].offset > off &&
	    stab_rela_table[top-1].offset < off) {
		stab_rela_table[top].entries++;
		if (stab_rela_table[top].offset == (off + OFFSET))
			stab_rela_table[top].exclude = 1;
		return;
	}

	/*
	 * If all the above cases fail, then initiate a binary search and when
	 * an entry is found, remember where it was found and use it to minimize
	 * the search time the next time.  The search will obviously be
	 * initiated from the remembered point to the end of list.
	 */
	while (top <= bottom) {
		mid = (top + bottom)/2;
		if (off < stab_rela_table[mid].offset &&
			off > stab_rela_table[mid-1].offset) {
			stab_rela_table[mid].entries++;
			rem_top = mid;
			if (stab_rela_table[mid].offset == (off + OFFSET))
				stab_rela_table[mid].exclude = 1;
			return;
		} else if (off > stab_rela_table[mid].offset) {
			top = mid + 1;
		} else {
			bottom = mid - 1;
		}
	}
}

/*
 * Write out the new offsets back out to .rela.stab section(s).
 */
static void
rebuild_stab_rela_table(ofl, osp, isp)
Ofl_desc * ofl;
Os_desc *osp;
Is_desc *isp;
{
	Listnode		*np1; /*  Temporary node pointer */
	register Is_desc	*isp1; /* Temporary insect pointer */
	register int 	k, n = 0, ent;
	register int cum = 0;
	register Rel	*rlp, *trlp;
	int del;

	for (LIST_TRAVERSE(&(isp->is_relisdesc), np1, isp1)) {
		Elf_Void * data = (Elf_Void *)mymalloc(isp1->is_indata->d_size);
		(void) memcpy(data, isp1->is_indata->d_buf,
			isp1->is_indata->d_size);
		isp1->is_indata->d_buf = data;

		ent = isp1->is_shdr->sh_size/isp1->is_shdr->sh_entsize;
		trlp = (Rel *)isp1->is_indata->d_buf;
		for (k = 0, del = 0; k < ent; k++) {
			if (stab_rela_table[k+n].exclude == 1) {
				del++;
				cum += stab_rela_table[k+n].entries;
				continue;
			}
			rlp = (Rel *) isp1->is_indata->d_buf+k;
			cum += stab_rela_table[k+n].entries;
			rlp->r_offset -= (cum * sizeof (struct nlist));
			*trlp++ = *rlp;
		}
		n += ent;
		/*
		 * As we're now about to walk all over shdr's we'ed better
		 * allocate a new ones.
		 */
		if (osp->os_szoutrel != 0 && del != 0) {
			osp->os_szoutrel -= del * isp1->is_shdr->sh_entsize;
			{
				Shdr *	shdr = (Shdr *)mymalloc(sizeof (Shdr));
				(void) memcpy(shdr, osp->os_outrels->is_shdr,
					sizeof (Shdr));
				osp->os_outrels->is_shdr = shdr;
			}
			osp->os_outrels->is_shdr->sh_size -=
			    del * isp1->is_shdr->sh_entsize;
			osp->os_outrels->is_indata->d_size -=
			    del * isp1->is_shdr->sh_entsize;
			ofl->ofl_relasz -= del * isp1->is_shdr->sh_entsize;
		}

		{
			Shdr *	shdr = (Shdr *)mymalloc(sizeof (Shdr));
			(void) memcpy(shdr, isp1->is_shdr, sizeof (Shdr));
			isp1->is_shdr = shdr;
		}
		isp1->is_shdr->sh_size -= del * isp1->is_shdr->sh_entsize;
	}
}

/*
 * Function to modify the N_OBJ stabs in the .stab.index section
 */
void
update_index_section()
{
	Listnode	*np1;	/* Node pointer. */
	Sg_desc		*sgp;	/* Segment descriptor pointer. */
	Listnode	*np2;	/* Node pointer. */
	Os_desc		*osp;	/* Output section pointer. */
	Os_desc		*indexptr; /* Pointer to stab segment */
	Os_desc		*indexstrptr; /* Pointer to stab string table */
	register Is_desc	*isp1;	/* Input section pointer */
	register Is_desc *isp2;	/* Input section pointer */

	indexptr = NULL;
	indexstrptr = NULL;
	for (LIST_TRAVERSE(&seg_list, np1, sgp))
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), np2, osp)) {
			if (strcmp(osp->os_name, ".stab.index")  == SAME)
				indexptr = osp;
			if (strcmp(osp->os_name, ".stab.indexstr") == SAME)
				indexstrptr = osp;
		}
	if ((indexptr != NULL && indexstrptr == NULL) ||
	    (indexptr == NULL && indexstrptr != NULL))
		lderror(ERR_FATAL, Errmsg_malf_tbl, "stab.index");

	if (indexptr == NULL && indexstrptr == NULL)
		return;

	np2 = (&(indexstrptr->os_isdescs))->head;
	for (LIST_TRAVERSE(&(indexptr->os_isdescs), np1, isp1)) {
		if (np2 == NULL)
			lderror(ERR_FATAL, Errmsg_missing_scn,
			    ".stab.indexstr", isp1->is_file->ifl_name);
		isp2 = (Is_desc *)np2->data;
		index_pass1(isp1, isp2);
		np2 = np2->next;
	}
	if (np2 != NULL)
		lderror(ERR_FATAL, Errmsg_extra_scn,
		    ".stab.index", isp2->is_file->ifl_name);
	if (new_size == 0)
		/* No change in any entries */
		return;
	/*
	 *  Add the newly created string table to end of the string table
	 *  of the last input section structure.  Now copy the existing string
	 *  table into the newly allocated structure.
	 */
	last_sym->n_value += new_size;
	new_strtab = (char *) mymalloc(isp2->is_indata->d_size +
	    new_size);
	(void) memcpy(new_strtab, isp2->is_indata->d_buf,
	    isp2->is_indata->d_size);
	(void) strcpy(new_strtab + isp2->is_indata->d_size, cwd);
	first_file = isp2->is_indata->d_size;
	strtab_offset =  cwd_len + 1;
	np2 = (&(indexstrptr->os_isdescs))->head;
	for (LIST_TRAVERSE(&(indexptr->os_isdescs), np1, isp1)) {
		isp2 = (Is_desc *)np2->data;
		index_pass2(isp1, isp2);
		np2 = np2->next;
	}
	isp2->is_indata->d_buf = new_strtab;
	isp2->is_indata->d_size += new_size;
}

/*
 * Update the string table associated with .stab.index with the
 * the current working directory and the object file name.  The
 * object file may be an archive component.
 */
static void
index_pass1(isp1, isp2)
Is_desc *isp1, *isp2;
{
	struct nlist *sym;
	char *str;
	int n, tot;
	int obj_first = 0;
	int filename_len;
	int strtab_size = 0;
	int first_sym = 1;
	Elf_Void *	data;

	if (isp2 == NULL)
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab.index");
	if ((isp1->is_indata == NULL && isp2->is_indata != NULL) ||
	    (isp1->is_indata != NULL && isp2->is_indata == NULL))
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab.index");
	if (strcmp(isp1->is_file->ifl_name, isp2->is_file->ifl_name)
		!= SAME)
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab.index");

	/*
	 * As we are going to update the data buffer, allocate a new copy.
	 * It would be nice if this could be done after the output data
	 * buffers had been allocated.
	 */
	data = (Elf_Void *)mymalloc(isp1->is_indata->d_size);
	(void) memcpy(data, isp1->is_indata->d_buf, isp1->is_indata->d_size);
	isp1->is_indata->d_buf = data;

	tot = isp1->is_indata->d_size/sizeof (struct nlist);
	n = tot;
	while (n) {
		sym = (struct nlist *)isp1->is_indata->d_buf + (size_t)(tot-n);
		if (sym->n_type == 0) {
			if (first_sym)
				first_sym = 0;
			else
				strtab_size += last_sym->n_value;
			last_sym = sym;
			total_strtab_size += last_sym->n_value;
		}
		str = (char *) isp2->is_indata->d_buf +
		    (size_t)sym->n_un.n_strx + strtab_size;
		/*
		 * Check for stabs of the type N_OBJ and make changes to the
		 * associated string table and update the stab too
		 */
		if (sym->n_type == N_OBJ && obj_first == 0 && *str == '\0') {
			/* First blank N_OBJ stab seen, get cwd */
			obj_first = 1;
			if (cwd == NULL) {
				if ((cwd = getcwd(NULL, MAXPATHLEN)) == NULL) {
				    lderror(ERR_FATAL, "getcwd call failed");
				}
				cwd_len = strlen(cwd);
				new_size += cwd_len + 1;
			}
		} else if (sym->n_type == N_OBJ && obj_first == 1 &&
		    *str == '\0') {
			obj_first = 0;
			filename_len = strlen(isp2->is_file->ifl_name);
			new_size += filename_len + 1;
		}
		n--;
	}
}

/*
 *  This function assumes that all the string tables will be concatenated.
 *  The stab with n_type == 0 is important.  The n_value field of this
 *  special stab contains the size of associated string table.  This field
 *  is used to maintain the correct index into the respective string
 *  tables.  If -r has been used to create this object file there will be
 *  more than one stab with n_type == 0.  Care had to be taken to maintain
 *  the string table index properly.
 */
static void
index_pass2(isp1, isp2)
Is_desc *isp1, *isp2;
{
	struct nlist *sym, *sym1 = NULL;
	char *str;
	int n, tot;
	int obj_first = 0;
	int strtab_size = 0;
	int first_sym = 1;

	tot = isp1->is_indata->d_size/sizeof (struct nlist);
	n = tot;
	while (n) {
		sym = (struct nlist *)isp1->is_indata->d_buf + (size_t)(tot-n);
		if (sym->n_type == 0) {
			if (first_sym) {
				first_sym = 0;
			} else {
				strtab_size += sym1->n_value;
				total_strtab_size -= sym1->n_value;
			}
			sym1 = sym;
		}
		str = (char *) isp2->is_indata->d_buf +
		    (size_t)sym->n_un.n_strx + strtab_size;
		/*
		 * Check for stabs of the type N_OBJ and make changes to the
		 * associated string table and update the stab too
		 */
		if (sym->n_type == N_OBJ && obj_first == 0 && *str == '\0') {
			/* First blank N_OBJ stab seen, get cwd */
			obj_first = 1;
			sym->n_un.n_strx = total_strtab_size;
		} else if (sym->n_type == N_OBJ && obj_first == 1 &&
		    *str == '\0') {
			obj_first = 0;
			/* Copy object file name to end of string table. */
			(void) strcpy(new_strtab + first_file + strtab_offset,
			    isp2->is_file->ifl_name);
			/*
			 * update the n_strx (index into string table)
			 */
			sym->n_un.n_strx = strtab_offset + total_strtab_size;
			strtab_offset += strlen(isp2->is_file->ifl_name) + 1;
		}
		n--;
	}
	total_strtab_size -= sym1->n_value;
}

/*
 * Read list of input sections and get matching pairs of .stab.sbfocus
 * and .stab.sbfocusstr sections.
 */
void
#ifdef	__STDC__
handle_browser_section(Ofl_desc * ofl)
#else
handle_browser_section(ofl)
	Ofl_desc *	ofl;
#endif
{
	Listnode	*np1;	/* Node pointer. */
	Sg_desc		*sgp;	/* Segment descriptor pointer. */
	Listnode	*np2;	/* Node pointer. */
	Os_desc		*osp;	/* Output section pointer. */
	Os_desc		*browsptr; /* Pointer to stab segment */
	Os_desc		*browsstrptr; /* Pointer to stab string table */
	register Is_desc	*isp1;	/* Input section pointer */
	register Is_desc *isp2;	/* Input section pointer */

	browsptr = NULL;
	browsstrptr = NULL;
	for (LIST_TRAVERSE(&seg_list, np1, sgp))
		for (LIST_TRAVERSE(&(sgp->sg_osdescs), np2, osp)) {
			if (strcmp(osp->os_name, ".stab.sbfocus")  == SAME)
				browsptr = osp;
			if (strcmp(osp->os_name, ".stab.sbfocusstr") == SAME)
				browsstrptr = osp;
		}
	if ((browsptr != NULL && browsstrptr == NULL) ||
	    (browsptr == NULL && browsstrptr != NULL))
		lderror(ERR_FATAL, Errmsg_malf_tbl, "stab.sbfocus");

	if (browsptr == NULL && browsstrptr == NULL) {
		sbfocus_close(&sb_data);
		return;
	}

	np2 = (&(browsstrptr->os_isdescs))->head;
	for (LIST_TRAVERSE(&(browsptr->os_isdescs), np1, isp1)) {
		if (np2 == NULL)
			lderror(ERR_FATAL, Errmsg_missing_scn,
			    ".stab.sbfocusstr", isp1->is_file->ifl_name);
		isp2 = (Is_desc *)np2->data;
		invoke_browse_function(isp1, isp2, ofl);
		np2 = np2->next;
	}
	if (np2 != NULL)
		lderror(ERR_FATAL, Errmsg_extra_scn,
		    ".stab.sbfocus", isp2->is_file->ifl_name);

	/*
	 * If there were any N_BROWS stabs, the following call should complete
	 * the processing of sb stab strings.
	 */
	sbfocus_close(&sb_data);
}

/*
 * Maintain a linked list of all .stab entries that have their n_type == 0
 * This is necessary because the n_desc field of this entry contains the
 * total number of stabs and n_value field the string table size.  These
 * two fields have to be update because of stab table compression and
 * updating of .stab.indexstr string tables!!
 */
static void
add_file_entry(head, tail, ent)
File_stab **head, **tail;
struct nlist *ent;
{
	File_stab *tmp;
	tmp = (File_stab *) mymalloc(sizeof (File_stab));
	tmp->sym = *ent;
	tmp->next = NULL;
	if (*tail == NULL) {
		*head = tmp;
		*tail = tmp;
	} else {
		(*tail)->next = tmp;
		*tail = tmp;
	}
}

/*
 * How many stabs remain in this .stab section.  This is the sum total
 * of all n_desc entries of all .stab entries with their n_type == 0.
 */
static int
stabs_remaining(head)
File_stab *head;
{
	int sum = 0;
	File_stab *tmp;

	for (tmp = head; tmp != NULL; tmp = tmp->next)
		sum += tmp->sym.n_desc + 1;
	return (sum);
}

/*
 * At least one .stab.sbfocus section has been seen.  So take the
 * appropriate action.
 */
static void
#ifdef	__STDC__
invoke_browse_function(Is_desc * isp1, Is_desc * isp2, Ofl_desc * ofl)
#else
invoke_browse_function(isp1, isp2, ofl)
	Is_desc *	isp1, * isp2;
	Ofl_desc *	ofl;
#endif
{
	struct nlist *sym, *sym1 = NULL;
	char *str;
	int n, tot;
	int strtab_size = 0;
	int first_sym = 1;

	if (isp2 == NULL)
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab.sbfocus");
	if ((isp1->is_indata == NULL && isp2->is_indata != NULL) ||
	    (isp1->is_indata != NULL && isp2->is_indata == NULL))
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab.sbfocus");
	if (strcmp(isp1->is_file->ifl_name, isp2->is_file->ifl_name)
		!= SAME)
		lderror(ERR_FATAL, Errmsg_malf_scn, ".stab.sbfocus");

	tot = isp1->is_indata->d_size/sizeof (struct nlist);
	n = tot;
	while (n) {
		sym = (struct nlist *)isp1->is_indata->d_buf + (size_t)(tot-n);

		if (sym->n_type == 0) {
			if (first_sym)
				first_sym = 0;
			else
				strtab_size += sym1->n_value;
			sym1 = sym;
		}
		str = (char *) isp2->is_indata->d_buf +
		    (size_t)sym->n_un.n_strx + strtab_size;

		if (sym->n_type == N_BROWS) {
			if (rflag) {
				sbfocus_symbol(&sb_data, ofl->ofl_name,
				    "-r", str);
			} else {
				sbfocus_symbol(&sb_data, ofl->ofl_name,
				    "-x", str);
			}
		}
		n--;
	}
}
/*
 * sbfocus_symbol() will write one symbol to a pipe that has the program
 * "sbfocus" at the receiving end. If the program has not been started yet,
 * it is started, and the pipe established. "sbfocus" is started with the
 * function arguments "type" and "name" as its arguments, in that order.
 *
 * sbfocus_symbol() should be called with four arguments:
 *	data	Pointer to a Sbld struct that the caller has allocated in
 *		permanent storage. It must be the same struct for all related
 *		calls to sbfocus_symbol().
 *	name	This is the string name of the library/executable being built.
 *	type	A string, should be one of:
 *			"-x": Building an executable or shared object
 *			"-r": Concatenating object files
 *	symbol	The string that should be written to "sbfocus". If this
 *		argument is NULL "sbfocus" is started, but no symbol is
 *		written to it.
 */
static void
sbfocus_symbol(data, name, type, symbol)
	Sbld		data;
	CONST char	*name;
	char		*type;
	char		*symbol;
{
	int	fd[2];

	if (data->failed) {
		return;
	}

#ifdef	__STDC__
	(void) signal(SIGPIPE, (void (*)(int)) sigpipe_handler);
#else
	(void) signal(SIGPIPE, (void (*)()) sigpipe_handler);
#endif

	if (data->fd == NULL) {
		data->failed = 0;
		(void) pipe(fd);

		switch (fork()) {
		case -1:
			lderror(ERR_WARNING, Errmsg_sbfocus,
			    "fork() failed.");
			data->failed = 1;
			(void) close(fd[0]);
			(void) close(fd[1]);
			return;

		/*
		 * Child process
		 */
		case 0:
			(void) close(fd[1]);
			(void) dup2(fd[0], fileno(stdin));
			(void) close(fd[0]);
			(void) execlp("sbfocus", "sbfocus", type, name, 0);
			lderror(ERR_WARNING, Errmsg_sbfocus,
			    "`sbfocus' would not start.");
			exit(-1);

		/*
		 * Parent process
		 */
		default:
			(void) close(fd[0]);
			data->fd = fdopen(fd[1], "w");
			break;
		}
	}
	if (symbol != NULL) {
		(void) fputs(symbol, data->fd);
		(void) putc('\n', data->fd);
	}
}

/*
 * sbfocus_close() will close the pipe to "sbfocus", causing it to terminate.
 *
 * sbfocus_close() should be called with one argument, a pointer to the data
 * block used with sbfocus_symbol().
 */
static void
sbfocus_close(data)
	Sbld	data;
{
	if ((data->fd != NULL) && (data->failed == 0)) {
		(void) fclose(data->fd);
	}
	data->fd = NULL;
	data->failed = 0;
}

/*
 *  Signal handler is called when a SIGPIPE is encountered.  This would
 *  happen in case `sbfocus' did not exist and `ld' is writing down a
 *  pipe with no reader.  Trap signal and set failed field so that no
 *  more subsequent writes occur.
 */
static void
sigpipe_handler()
{
	sb_data.failed = 1;
}
