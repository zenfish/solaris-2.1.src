/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)util.c	1.2"
#ident	"@(#)dump:sparc/util.c	1.1"

#include <stdio.h>

/* Get definitions for the relocation types supported. */
#define ELF_TARGET_ALL
#include <elf.h>

/*
 * MACHINE DEPENDENT
 *
 * Print the ASCII representation of the ELF relocation type `type' to
 * stdout.  This function should work for any machine type supported by
 * ELF.  Since the set of machine-specific relocation types is machine-
 * specific (hah!), if a machine type or relocation type is not recognized,
 * the decimal value of the relocation type is printed.
 *
 * This function needs to be updated any time the set of machine types
 * supported by ELF is enlarged (tho' it won't malfunction, dump won't
 * be maximally helpful if print_reloc_type() isn't updated).
 */
void
print_reloc_type (machine, type)
int machine;
int type;
{
    switch(machine) {
    default:			/* unknown machine type */
				(void)printf("%-18d", type); break;

    case EM_M32:		/* WE 32x00 */
	switch(type) {
	case(R_M32_NONE):	(void)printf("%-18s", "R_M32_NONE"); break;
	case(R_M32_32):		(void)printf("%-18s", "R_M32_32"); break;
	case(R_M32_32_S):	(void)printf("%-18s", "R_M32_32_S"); break;
	case(R_M32_PC32_S):	(void)printf("%-18s", "R_M32_PC32_S"); break;
	case(R_M32_GOT32_S):	(void)printf("%-18s", "R_M32_GOT32_S"); break;
	case(R_M32_PLT32_S):	(void)printf("%-18s", "R_M32_PLT32_S"); break;
	case(R_M32_COPY):	(void)printf("%-18s", "R_M32_COPY"); break;
	case(R_M32_GLOB_DAT):	(void)printf("%-18s", "R_M32_GLOB_DAT"); break;
	case(R_M32_JMP_SLOT):	(void)printf("%-18s", "R_M32_JMP_SLOT"); break;
	case(R_M32_RELATIVE):	(void)printf("%-18s", "R_M32_RELATIVE"); break;
	case(R_M32_RELATIVE_S):	(void)printf("%-18s", "R_M32_RELATIVE_S");break;
	default:		(void)printf("%-18d", type); break;
	}
	break;

    case EM_SPARC:		/* SPARC */
	switch(type) {
	case(R_SPARC_NONE):	(void)printf("%-18s", "R_SPARC_NONE"); break;
	case(R_SPARC_8):	(void)printf("%-18s", "R_SPARC_8"); break;
	case(R_SPARC_16):	(void)printf("%-18s", "R_SPARC_16"); break;
	case(R_SPARC_32):	(void)printf("%-18s", "R_SPARC_32"); break;
	case(R_SPARC_DISP8):	(void)printf("%-18s", "R_SPARC_DISP8"); break;
	case(R_SPARC_DISP16):	(void)printf("%-18s", "R_SPARC_DISP16"); break;
	case(R_SPARC_DISP32):	(void)printf("%-18s", "R_SPARC_DISP32"); break;
	case(R_SPARC_WDISP30):	(void)printf("%-18s", "R_SPARC_WDISP30"); break;
	case(R_SPARC_WDISP22):	(void)printf("%-18s", "R_SPARC_WDISP22"); break;
	case(R_SPARC_HI22):	(void)printf("%-18s", "R_SPARC_HI22"); break;
	case(R_SPARC_22):	(void)printf("%-18s", "R_SPARC_22"); break;
	case(R_SPARC_13):	(void)printf("%-18s", "R_SPARC_13"); break;
	case(R_SPARC_LO10):	(void)printf("%-18s", "R_SPARC_LO10"); break;
	case(R_SPARC_GOT10):	(void)printf("%-18s", "R_SPARC_GOT10"); break;
	case(R_SPARC_GOT13):	(void)printf("%-18s", "R_SPARC_GOT13"); break;
	case(R_SPARC_GOT22):	(void)printf("%-18s", "R_SPARC_GOT22"); break;
	case(R_SPARC_PC10):	(void)printf("%-18s", "R_SPARC_PC10"); break;
	case(R_SPARC_PC22):	(void)printf("%-18s", "R_SPARC_PC22"); break;
	case(R_SPARC_WPLT30):	(void)printf("%-18s", "R_SPARC_WPLT30"); break;
	case(R_SPARC_COPY):	(void)printf("%-18s", "R_SPARC_COPY"); break;
	case(R_SPARC_GLOB_DAT):	(void)printf("%-18s", "R_SPARC_GLOB_DAT");break;
	case(R_SPARC_JMP_SLOT):	(void)printf("%-18s", "R_SPARC_JMP_SLOT");break;
	case(R_SPARC_RELATIVE):	(void)printf("%-18s", "R_SPARC_RELATIVE");break;
	case(R_SPARC_UA32):	(void)printf("%-18s", "R_SPARC_UA32"); break;
	default:		(void)printf("%-18d", type); break;
	}
	break;
    }
}
