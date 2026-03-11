/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__ELF_DOT_H
#define	__ELF_DOT_H

#ident	"@(#)_elf.h	1.5	92/07/14 SMI"

#include	<sys/types.h>
#include	"rtld.h"

/*
 * Extern functions for ELF file class.
 */
extern	unsigned long	_elf_bndr(caddr_t, unsigned long, Rt_pmap *, caddr_t);
extern	int		_elf_reloc(Rt_pmap *, int);
extern	void		_elf_plt_init(caddr_t, Rt_pmap *);
extern	void		_elf_plt_write(caddr_t, unsigned long);
extern	void		_elf_plt_cg_write(caddr_t, int);
extern	void		_elf_reloc_write(unsigned long *, unsigned long, int);
extern	int		_elf_set_prot(Rt_pmap *, int);

/*
 * Private data for an ELF file class.
 */
typedef struct _rt_elf_private {
	void *e_symtab;			/* symbol table */
	unsigned long *e_hash;		/* hash table */
	char *e_strtab;			/* string table */
	void *e_reloc;			/* relocation table */
	unsigned long *e_pltgot;	/* addrs for procedure linkage table */
	void *e_jmprel;			/* plt relocations */
	unsigned long e_pltrelsize;	/* size of PLT relocation entries */
	unsigned long e_relsz;		/* size of relocs */
	unsigned long e_relent;		/* size of base reloc entry */
	unsigned long e_syment;		/* size of symtab entry */
	int e_symbolic;			/* compiled Bsymbolic? */
	unsigned long e_entry;		/* entry point for file */
	void  *e_phdr;			/* program header of object */
	unsigned short e_phnum;		/* number of segments */
	unsigned short e_phentsize;	/* size of phdr entry */
} Rt_elfp;

/*
 * Macros for getting to linker ELF private data.
 */
#define	ELFPRV(X)	((X)->r_priv)
#define	SYMTAB(X)	(((Rt_elfp *)(X)->r_priv)->e_symtab)
#define	HASH(X)		(((Rt_elfp *)(X)->r_priv)->e_hash)
#define	STRTAB(X)	(((Rt_elfp *)(X)->r_priv)->e_strtab)
#define	REL(X)		(((Rt_elfp *)(X)->r_priv)->e_reloc)
#define	PLTGOT(X)	(((Rt_elfp *)(X)->r_priv)->e_pltgot)
#define	JMPREL(X)	(((Rt_elfp *)(X)->r_priv)->e_jmprel)
#define	PLTRELSZ(X)	(((Rt_elfp *)(X)->r_priv)->e_pltrelsize)
#define	RELSZ(X)	(((Rt_elfp *)(X)->r_priv)->e_relsz)
#define	RELENT(X)	(((Rt_elfp *)(X)->r_priv)->e_relent)
#define	SYMENT(X)	(((Rt_elfp *)(X)->r_priv)->e_syment)
#define	SYMBOLIC(X)	(((Rt_elfp *)(X)->r_priv)->e_symbolic)
#define	ENTRY(X)	(((Rt_elfp *)(X)->r_priv)->e_entry)
#define	PHDR(X)		(((Rt_elfp *)(X)->r_priv)->e_phdr)
#define	PHNUM(X)	(((Rt_elfp *)(X)->r_priv)->e_phnum)
#define	PHSZ(X)		(((Rt_elfp *)(X)->r_priv)->e_phentsize)

#endif
