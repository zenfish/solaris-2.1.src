/*	Copyright (c) 1988 AT&T	*/
/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)machdep.h	1.7	92/07/14 SMI"	/* SVR4 6.2/18.2 */
/*
 * Machine dependent declarations
 */

#ifndef	MACHDEP_DOT_H
#define	MACHDEP_DOT_H

#include	"sys/elf_SPARC.h"

/*
 * Make machine class dependent data types transparent to the common code
 */
#define	Word	Elf32_Word
#define	Sword	Elf32_Sword
#define	Half	Elf32_Half
#define	Addr	Elf32_Addr
#define	Off	Elf32_Off
#define	Byte	unsigned char

#define	Ehdr	Elf32_Ehdr
#define	Shdr	Elf32_Shdr
#define	Sym	Elf32_Sym
#define	Rel	Elf32_Rela
#define	Phdr	Elf32_Phdr
#define	Dyn	Elf32_Dyn

/*
 * Make machine class dependent functions transparent to the common code
 */
#define	ELF_R_TYPE	ELF32_R_TYPE
#define	ELF_R_INFO	ELF32_R_INFO
#define	ELF_R_SYM	ELF32_R_SYM
#define	ELF_ST_BIND	ELF32_ST_BIND
#define	ELF_ST_TYPE	ELF32_ST_TYPE
#define	ELF_ST_INFO	ELF32_ST_INFO
#define	elf_fsize	elf32_fsize
#define	elf_getehdr	elf32_getehdr
#define	elf_newehdr	elf32_newehdr
#define	elf_newphdr	elf32_newphdr
#define	elf_getshdr	elf32_getshdr

/*
 * Other machine dependent entities
 */
#define	BYTE_ORDER	ELFDATA2MSB
#define	MACHINE_TYPE	EM_SPARC
#define	MACHINE_CLASS	ELFCLASS32
#define	FIRSTSEG_ORIGIN	(Addr)0x10000	/* From section 3. ABI	*/
#define	LIBFIRSTSEG_ORIGIN	(Addr) 0x7
#define	CHUNK_SIZE	0x10000
#define	WORD_ALIGN	ELF32_FSZ_WORD
#define	MASK(x)	((1 << (x)) - 1)
#define	ABS(x)	(((int)(x)) < 0 ? -((int)(x)) : (x))

/*
 * Sizes of GOT and PLT entries.
 */
#define	PLTENTSZ	12		/* size in bytes of PLT entry */
#define	PLT_INST_SZ	4		/* size in bytes of PLT instruction */
#define	GOTENTSZ	ELF32_FSZ_WORD	/* size in bytes of GOT entry */
#define	SMALL_GOT_ENTS	2048		/* maximum "small" GOTs */
#define	GOT_LARGE	(Word)(-SMALL_GOT_ENTS - 1)
#define	GOT_SMALL	(Word)(-SMALL_GOT_ENTS - 2)
					/* transition flags during GOT sizing */

#define	SETEHDR_FLAGS()	{ }

/* relocation type */
#define	DT_REL_TYPE	DT_RELA		/* relocation with addends */
#define	SHT_REL_TYPE	SHT_RELA	/* section header type */
#define	ELF_T_REL_TYPE	ELF_T_RELA	/* rawbits type */
					/* permissions on plt shdr */

#define	NOP		0x01000000		/* sethi 0, %o0 (nop) */

#endif	/* MACHDEP_DOT_H */
