/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)machdep.h	1.2	92/07/14 SMI"

/* 3B2 machine dependent definitions */

#define M_TYPE EM_SPARC
#define M_DATA ELFDATA2MSB
#define M_CLASS ELFCLASS32
#define ELF_EHDR Elf32_Ehdr
#define ELF_PHDR Elf32_Phdr
#define elf_getehdr elf32_getehdr
#define elf_getphdr elf32_getphdr
