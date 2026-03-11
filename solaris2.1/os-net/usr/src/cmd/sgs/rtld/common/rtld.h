/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	_RTLD_DOT_H
#define	_RTLD_DOT_H

#ident	"@(#)rtld.h	1.14	92/07/14 SMI"

/*
 * Common header for run-time linker.
 */
#include	<link.h>
#include	<sys/elf.h>
#include	<sys/types.h>
#include	"dllib.h"

/*
 * Types of directory search rules.
 */
#define	ENVDIRS 1
#define	RUNDIRS 2
#define	DEFAULT 3

/*
 * Linked list of directory names in a search path.
 */
typedef struct pnode {
	const char *	p_name;
	int		p_len;
	struct pnode *	p_next;
} Pnode;

/*
 * Linked list of link-map structures.
 */
typedef struct lm_list {
	struct rt_pmap*	l_lmp;
	struct lm_list*	l_next;
} Lm_list;

/*
 * Run-time linker private data maintained for each shared object -
 * connected to link map structure for that object.
 */
typedef struct rt_pmap {
	struct link_map	r_public;	/* public data */
	void (*		r_init)();	/* address of _init */
	void (*		r_fini)();	/* address of _fini */
	char *		r_runpath;	/* LD_RUN_PATH */
	long		r_count;	/* reference count */
	int		r_btbit;	/* bound to bit */
	Lm_list *	r_boundto;	/* libraries this one is bound to */
	Lm_list **	r_bttail;	/* tail of boundto list */
	Dl_obj *	r_dlp;		/* pointer to a dlopened object */
	unsigned long	r_permit;	/* ids permitted to access this lm */
	char		r_delpermit;	/* deleting/changing permit bit */
	char		r_profiled;	/* image is being profiled */
	unsigned long	r_msize;	/* total memory mapped */
	unsigned long	r_etext;	/* etext address */
	struct fct *	r_fct;		/* file class table for this object */
	struct rt_pmap *r_reflm;	/* reference link map */
	Elf32_Sym   *(*	r_symintp)();	/* link map symbol interpreter */
	void *		r_priv;		/* object specific private data area */
} Rt_pmap;

/*
 * Data structure for file class specific functions and data.
 */
typedef struct fct {
	int (*		fct_are_u_this)();	/* determine type of object */
	unsigned long (*fct_entry_pt)();	/* get entry point */
	Rt_pmap * (*	fct_map_so)();		/* map in a shared object */
	Rt_pmap * (*	fct_new_lm)();		/* make a new link map */
	int (*		fct_unmap_so)();	/* unmap a shared object */
	int (*		fct_ld_needed)();	/* determine needed objects */
	Elf32_Sym * (*	fct_lookup_sym)();	/* initialize symbol lookup */
	Elf32_Sym * (*	fct_find_sym)();	/* find symbol in load map */
	int (*		fct_reloc)();		/* relocate shared object */
	int *		fct_search_rules;	/* search path rules */
	Pnode * 	fct_dflt_dirs;		/* list of default dirs to */
						/*	search */
	Pnode * 	fct_secure_dirs;	/* list of secure dirs to */
						/*	search (set[ug]id) */
	const char * (*	fct_fix_name)();	/* prepend ./ to pathname */
						/*	without a slash */
	char * (*	fct_get_so)();		/* get shared object */
} Fct;

/*
 * Macros for getting to link_map data.
 */
#define	ADDR(X)		((X)->r_public.l_addr)
#define	NAME(X)		((X)->r_public.l_name)
#define	DYN(X)		((X)->r_public.l_ld)
#define	NEXT(X)		((X)->r_public.l_next)
#define	PREV(X)		((X)->r_public.l_prev)

/*
 * Macros for getting to linker private data.
 */
#define	INIT(X)		((X)->r_init)
#define	FINI(X)		((X)->r_fini)
#define	RPATH(X)	((X)->r_runpath)
#define	COUNT(X)	((X)->r_count)
#define	BTBIT(X)	((X)->r_btbit)
#define	BOUNDTO(X)	((X)->r_boundto)
#define	BTTAIL(X)	((X)->r_bttail)
#define	DLP(X)		((X)->r_dlp)
#define	PERMIT(X)	((X)->r_permit)
#define	DELPERMIT(X)	((X)->r_delpermit)
#define	PROFILED(X)	((X)->r_profiled)
#define	MSIZE(X)	((X)->r_msize)
#define	ETEXT(X)	((X)->r_etext)
#define	FCT(X)		((X)->r_fct)
#define	REFLM(X)	((X)->r_reflm)
#define	SYMINTP(X)	((X)->r_symintp)

/*
 * Macros for getting to the file class table.
 */
#define	LM_ENTRY_PT(X)		((X)->r_fct->fct_entry_pt)
#define	LM_UNMAP_SO(X)		((X)->r_fct->fct_unmap_so)
#define	LM_LD_NEEDED(X)		((X)->r_fct->fct_ld_needed)
#define	LM_LOOKUP_SYM(X)	((X)->r_fct->fct_lookup_sym)
#define	LM_FIND_SYM(X)		((X)->r_fct->fct_find_sym)
#define	LM_RELOC(X)		((X)->r_fct->fct_reloc)
#define	LM_SEARCH_RULES(X)	((X)->r_fct->fct_search_rules)
#define	LM_DFLT_DIRS(X)		((X)->r_fct->fct_dflt_dirs)
#define	LM_SECURE_DIRS(X)	((X)->r_fct->fct_secure_dirs)
#define	LM_FIX_NAME(X)		((X)->r_fct->fct_fix_name)
#define	LM_GET_SO(X)		((X)->r_fct->fct_get_so)

/*
 * Data structure to hold interpreter information.
 */
typedef struct interp {
	char *		i_name;		/* interpreter name */
	caddr_t		i_faddr;	/* address interpreter is mapped at */
} Interp;

/*
 * Data structure used to keep track of special R1_COPY relocations.
 */
typedef struct rel_copy	{
	void *		r_to;		/* copy to address */
	void *		r_from;		/* copy from address */
	unsigned long	r_size;		/* copy size bytes */
	struct rel_copy *r_next;	/* next on list */
} Rel_copy;

/*
 * Data structure to hold initial file mapping information.  Used to
 * communicate during initial object mapping and provide for error recovery.
 */
typedef struct fil_map {
	char *		fm_maddr;	/* Address of initial mapping */
	size_t		fm_msize;	/* Size of initial mapping */
	size_t		fm_fsize;	/* Actual file size */
	unsigned long	fm_etext;	/* End of text segment */
} Fmap;

/*
 * /dev/zero file descriptor availablity flag.
 */
#define	DZ_UNAVAIL	-1

/*
 * Flags for lookup_sym (and hence find_sym) routines.
 */
#define	LKUP_DEFT	0x0	/* Simple lookup request */
#define	LKUP_SPEC	0x1	/* Special ELF lookup (allows address */
				/*	resolutions to plt[] entries. */
#define	LKUP_LDOT	0x2	/* Indicates the original A_OUT symbol */
				/*	had a leading `.' present. */

/*
 * Return the greater of the two arguements.
 */
#define	max(a, b) ((a) < (b) ? (b) : (a))

/*
 * Debugger information.  Define flags and diagnostic message macro:
 *	Usage: DPRINTF(DBG_MAIN, (MSG_DEBUG, "I am here"));
 */
#define	DBG_VERSION	1	/* debugging version */

#ifdef DEBUG
#define	DBG_INIT	0x01	/* display startup/load-map initialization */
#define	DBG_FILE	0x02	/* display file and directory processing */
#define	DBG_MEMORY	0x04	/* display memory information (malloc/mmap) */
#define	DBG_FUNC	0x08	/* display function binding processing */
#define	DBG_RELOC	0x10	/* display relocation processing */
#define	DBG_SYMBOL	0x20	/* display symbol processing */
#define	DBG_USER	0x40	/* display user interface (dl*) functions */
#define	DBG_MAX		0xff	/* maximum debugging level */

#define	DPRINTF(D, M)	if (_debugflag & (D)) _rtfprintf M
#else
#define	DPRINTF(D, M)
#endif

#endif
