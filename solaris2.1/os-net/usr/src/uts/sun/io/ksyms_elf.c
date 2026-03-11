/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)ksyms_elf.c	1.2	92/07/14 SMI"

/*
 * ksyms_elf.c - the ELF header, section headers, and shstrtab raw data
 * section for the ksyms driver.
 */

#include <sys/ksyms.h>

#define	KSYMS_EOFF(x)	((u_long)&(x) - (u_long)&(ehdr))

/*
 * globals - our preinitialized (for the most part) Elf headers and
 * shstrtab raw data section.
 */
struct ksyms_headers ehdr = {
	/* Elf header */
	{ {	0x7f, 0x45, 0x4c, 0x46, 0x1, 0x2, 0x1, 0x0, 0x0, \
		0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 }, /* e_ident */
		ET_EXEC,		/* e_type */
		EM_SPARC,		/* e_machine */
		EV_CURRENT,		/* e_version */
		0,			/* e_entry */
		KSYMS_EOFF(ehdr.text_phdr),	/* e_phoff */
		KSYMS_EOFF(ehdr.null_shdr),	/* e_shoff */
		0,			/* e_flags */
		sizeof (Elf32_Ehdr),	/* e_ehsize */
		sizeof (Elf32_Phdr),	/* e_phentsize */
		2,			/* e_phnum */
		sizeof (Elf32_Shdr),	/* e_shentsize */
		4,			/* e_shnum */
		3			/* e_shstrndx */
	},
	/* Text program header */
	{	PT_LOAD,	/* p_type */
		0,	/* p_offset */
		0,	/* p_vaddr - set later, when image is built */
		0,	/* p_paddr */
		0,	/* p_filesz */
		0,	/* p_memsz - set later, when image is built. */
		PF_R | PF_X,	/* p_flags */
		0x10000	/* p_align */
	},
	/* Data program header */
	{	PT_LOAD,	/* p_type */
		0,	/* p_offset */
		0,	/* p_vaddr - set later, when image is built */
		0,	/* p_paddr */
		0,	/* p_filesz */
		0,	/* p_memsz - set later, when image is built */
		PF_R | PF_W | PF_X,	/* p_flags */
		0x10000	/* p_align */
	},
	/* Null section header */
	{ 0, 0, 0, 0, 0, 0, 0, 0 },
	/* Symtab section header */
	{
		0x1,			/* sh_name */
		SHT_SYMTAB,		/* sh_type */
		0,			/* sh_flags */
		0,			/* sh_addr */
		KSYMS_EOFF(ehdr.shstr_raw[sizeof (SHSTRTABLE)]), /* offset */
		0,			/* sh_size (set later) */
		2,			/*
					 * sh_link - here, index
					 * to this sect's strtab
					 * shdr.
					 */
		0,			/*
					 * sh_info - here, 0 based
					 * index of 1st non-local
					 * symbol. */
		0x4,			/* sh_addralign */
		sizeof (Elf32_Sym)	/* sh_entsize */
	},
	/* Strtab section header */
	{
		0x9,			/* sh_name */
		SHT_STRTAB,		/* sh_type */
		0,			/* sh_flags */
		0,			/* sh_addr */
		0,			/* sh_offset (set later) */
		0,			/* sh_size (set later) */
		0,			/* sh_link */
		0,			/* sh_info */
		0x1,			/* sh_addralign */
		0			/* sh_entsize */
	},
	/* SHstrtab section header */
	{
		0x11,				/* sh_name */
		SHT_STRTAB,			/* sh_type */
		0,				/* sh_flags */
		0,				/* sh_addr */
		KSYMS_EOFF(ehdr.shstr_raw),	/* sh_offset */
		sizeof (ehdr.shstr_raw),	/* sh_size */
		0,				/* sh_link */
		0,				/* sh_info */
		0x1,				/* sh_addralign */
		0				/* sh_entsize */
	},
	/* shstrtab raw data */
	{ SHSTRTABLE },
};
