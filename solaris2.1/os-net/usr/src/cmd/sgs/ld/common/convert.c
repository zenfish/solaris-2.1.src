/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)convert.c	1.5	92/07/14 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * General string conversion routines.  Definitions that consist of a
 * sequential set of integers are referenced via jump tables.
 */
#include	<string.h>
#include	<stdio.h>
#include	<sys/elf_SPARC.h>
#include	"globals.h"

#define	STRSIZE	10			/* Big enough for 0x%-7x strings */


CONST char *
#ifdef	__STDC__
conv_sectyp_str(unsigned int type)
#else
conv_sectyp_str(type)
	unsigned int	type;
#endif
{
	static char		string[STRSIZE] = { '\0' };
	static CONST char *	secs[] = {
		"[ SHT_NULL ]",		"[ SHT_PROGBITS ]",
		"[ SHT_SYMTAB ]",	"[ SHT_STRTAB ]",
		"[ SHT_RELA ]",		"[ SHT_HASH ]",
		"[ SHT_DYNAMIC ]",	"[ SHT_NOTE ]",
		"[ SHT_NOBITS ]",	"[ SHT_REL ]",
		"[ SHT_SHLIB ]",	"[ SHT_DYNSYM ]",
		"[ SHT_NUM ]",
		};

	if (type > SHT_NUM) {
		(void) sprintf(string, "0x%-7x", type);
		return ((CONST char *) string);
	} else
		return (secs[type]);
}

CONST char *
#ifdef	__STDC__
conv_shndx_str(Half shndx)
#else
conv_shndx_str(shndx)
	Half		shndx;
#endif
{
	static	char	string[STRSIZE] = { '\0' };

	if (shndx == SHN_UNDEF)
		return ("UNDEF");
	else if (shndx == SHN_ABS)
		return ("ABS");
	else if (shndx == SHN_COMMON)
		return ("COMMON");
	else {
		(void) sprintf(string, "%d", shndx);
		return ((CONST char *) string);
	}
}

CONST char *
#ifdef	__STDC__
conv_info_bind_str(unsigned char bind)
#else
conv_info_bind_str(bind)
	unsigned char bind;
#endif
{
	static char	string[STRSIZE] = { '\0' };
	static CONST char *	infobinds[STB_NUM] = {
		"LOCL",			"GLOB",
		"WEAK"
		};

	if (bind >= STB_NUM) {
		(void) sprintf(string, "0x%-7x", bind);
		return ((CONST char *) string);
	} else
		return (infobinds[bind]);
}

CONST char *
#ifdef	__STDC__
conv_info_type_str(unsigned char type)
#else
conv_info_type_str(type)
	unsigned char type;
#endif
{
	static char		string[STRSIZE] = { '\0' };
	static CONST char *	infotypes[STT_NUM] = {
		"NOTY",			"OBJT",
		"FUNC",			"SECT",
		"FILE"
		};

	if (type >= STT_NUM) {
		(void) sprintf(string, "0x%-7x", type);
		return ((CONST char *) string);
	} else
		return (infotypes[type]);
}


CONST char *
#ifdef	__STDC__
conv_rel_type_str(Word rtype)
#else
conv_rel_type_str(rtype)
	Word	rtype;
#endif
{
	static char		string[STRSIZE] = { '\0' };
	static CONST char *	rels[R_SPARC_NUM] = {
		"R_SPARC_NONE",		"R_SPARC_8",
		"R_SPARC_16",		"R_SPARC_32",
		"R_SPARC_DISP8",	"R_SPARC_DISP16",
		"R_SPARC_DISP32",	"R_SPARC_WDISP30",
		"R_SPARC_WDISP22",	"R_SPARC_HI22",
		"R_SPARC_22",		"R_SPARC_13",
		"R_SPARC_LO10",		"R_SPARC_GOT10",
		"R_SPARC_GOT13",	"R_SPARC_GOT22",
		"R_SPARC_PC10",		"R_SPARC_PC22",
		"R_SPARC_WPLT30",	"R_SPARC_COPY",
		"R_SPARC_GLOB_DAT",	"R_SPARC_JMP_SLOT",
		"R_SPARC_RELATIVE",	"R_SPARC_UA32"
		};

	if (rtype >= R_SPARC_NUM) {
		(void) sprintf(string, "0x%-7x", (int)rtype);
		return ((CONST char *) string);
	} else
		return (rels[rtype]);
}
