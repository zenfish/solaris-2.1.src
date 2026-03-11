/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)convert.c	1.4	92/07/14 SMI"

/* LINTLIBRARY */

/*
 * General string conversion routines.  Definitions that consist of a
 * sequential set of integers are referenced via jump tables.
 */
#include	<string.h>
#include	<stdio.h>
#include	<libelf.h>
#include	<link.h>
#include	"_debug.h"
#include	"machdep.h"

#define	STRSIZE	10			/* Big enough for 0x%-7x strings */

const char *
_conv_d_type_str(Elf_Type type)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	types[] = {
		"BYTE",		"ADDR",		"DYN",		"EHDR",
		"HALF",		"OFF",		"PHDR",		"RELA",
		"REL",		"SHDR",		"SWORD",	"SYM",
		"WORD",		"NUM"
		};

	if (type > ELF_T_NUM) {
		(void) sprintf(string, "0x%-7x", type);
		return ((const char *) string);
	} else
		return (types[type]);
}

const char *
_conv_eclass_str(Byte class)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	classes[] = {
		"ELFCLASSNONE",		"ELFCLASS32",	"ELFCLASS64"
		};

	if (class > ELFCLASSNUM) {
		(void) sprintf(string, "0x%-7x", class);
		return ((const char *) string);
	} else
		return (classes[class]);

}

const char *
_conv_edata_str(Byte data)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	datas[] = {
		"ELFDATANONE",		"ELFDATA2LSB", 	"ELFDATA2MSB"
		};

	if (data > ELFDATANUM) {
		(void) sprintf(string, "0x%-7x", data);
		return ((const char *) string);
	} else
		return (datas[data]);

}

const char *
_conv_emach_str(Half machine)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	machines[] = {
		"EM_NONE",	"EM_M32",	"EM_SPARC",
		"EM_386",	"EM_68K",	"EM_88K",
		"EM_486",	"EM_860"
		};

	if (machine > EM_NUM) {
		(void) sprintf(string, "0x%-7x", machine);
		return ((const char *) string);
	} else
		return (machines[machine]);

}

const char *
_conv_etype_str(Half etype)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	etypes[] = {
		"[ ET_NONE ]",		"[ ET_REL ]",
		"[ ET_EXEC ]",		"[ ET_DYN ]",
		"[ ET_CORE ]",		"[ ET_NUM ]"
		};

	if (etype > ET_NUM) {
		(void) sprintf(string, "0x%-7x", etype);
		return ((const char *) string);
	} else
		return (etypes[etype]);
}

const char *
_conv_ever_str(Word version)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	versions[] = {
		"EV_NONE",	"EV_CURRENT"
		};

	if (version > EV_NUM) {
		(void) sprintf(string, "0x%-7x", (int)version);
		return ((const char *) string);
	} else
		return (versions[version]);
}

const char *
_conv_deftag_str(Symref ref)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	reference[] = {
		"REF_DYN_SEEN",		"REF_DYN_NEED",
		"REF_REL_NEED"
		};

	if (ref > REF_REL_NEED) {
		(void) sprintf(string, "0x%-7x", ref);
		return ((const char *) string);
	} else
		return (reference[ref]);
}

const char *
_conv_phdrtyp_str(unsigned type)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	phdrs[] = {
		"[ PT_NULL ]",		"[ PT_LOAD ]",
		"[ PT_DYNAMIC ]",	"[ PT_INTERP ]",
		"[ PT_NOTE ]",		"[ PT_SHLIB ]",
		"[ PT_PHDR ]",		"[ PT_NUM ]"
		};

	if (type > PT_NUM) {
		(void) sprintf(string, "0x%-7x", type);
		return ((const char *) string);
	} else
		return (phdrs[type]);
}

const char *
_conv_phdrflg_str(unsigned int flags)
{
	static	char	string[22] = { '\0' };

	if (flags == 0)
		return ("0");
	else {
		(void) strcpy(string, "[");
		if (flags & PF_X)
			(void) strcat(string, " PF_X ");
		if (flags & PF_W)
			(void) strcat(string, " PF_W ");
		if (flags & PF_R)
			(void) strcat(string, " PF_R ");
		(void) strcat(string, "]");

		return ((const char *) string);
	}
}

const char *
_conv_secflg_str(unsigned int flags)
{
	static	char	string[40] = { '\0' };

	if (flags == 0)
		return ("0");
	else {
		(void) strcpy(string, "[");
		if (flags & SHF_WRITE)
			(void) strcat(string, " SHF_WRITE ");
		if (flags & SHF_ALLOC)
			(void) strcat(string, " SHF_ALLOC ");
		if (flags & SHF_EXECINSTR)
			(void) strcat(string, " SHF_EXECINSTR ");
		(void) strcat(string, "]");

		return ((const char *) string);
	}
}

const char *
_conv_segaflg_str(unsigned int flags)
{
	static	char	string[70] = { '\0' };

	if (flags == 0)
		return ("0");
	else {
		(void) strcpy(string, "[");
		if (BIT_TEST(flags, SGA_TYPE))
			(void) strcat(string, " SGA_TYPE ");
		if (BIT_TEST(flags, SGA_VADDR))
			(void) strcat(string, " SGA_VADDR ");
		if (BIT_TEST(flags, SGA_PADDR))
			(void) strcat(string, " SGA_PADDR ");
		if (BIT_TEST(flags, SGA_ALIGN))
			(void) strcat(string, " SGA_ALIGN ");
		if (BIT_TEST(flags, SGA_LENGTH))
			(void) strcat(string, " SGA_LENGTH ");
		if (BIT_TEST(flags, SGA_FLAGS))
			(void) strcat(string, " SGA_FLAGS ");
		(void) strcat(string, "]");

		return ((const char *) string);
	}
}

const char *
_conv_dyntag_str(Elf32_Sword tag)
{
	static const char *	tags[DT_MAXPOSTAGS] = {
		"NULL",		"NEEDED",	"PLTRELSZ",	"PLTGOT",
		"HASH",		"STRTAB",	"SYMTAB",	"RELA",
		"RELASZ",	"RELAENT",	"STRSZ",	"SYMENT",
		"INIT",		"FINI",		"SONAME",	"RPATH",
		"SYMBOLIC",	"REL",		"RELSZ",	"RELENT",
		"PLTREL",	"DEBUG",	"TEXTREL",	"JMPREL"
	};

	if (tag < DT_MAXPOSTAGS)
		return (tags[tag]);
	else {
		if (tag == DT_SECTION)
			return ((const char *)"SECTION");
		else if (tag == DT_FILTER)
			return ((const char *)"FILTER");
		else
			return ((const char *)"(unknown)");
	}
}

const char *
_conv_sectyp_str(unsigned int type)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	secs[] = {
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
		return ((const char *) string);
	} else
		return (secs[type]);
}

const char *
_conv_shndx_str(Half shndx)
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
		return ((const char *) string);
	}
}

const char *
_conv_info_bind_str(unsigned char bind)
{
	static char	string[STRSIZE] = { '\0' };
	static const char *	infobinds[STB_NUM] = {
		"LOCL",			"GLOB",
		"WEAK"
		};

	if (bind >= STB_NUM) {
		(void) sprintf(string, "0x%-7x", bind);
		return ((const char *) string);
	} else
		return (infobinds[bind]);
}

const char *
_conv_info_type_str(unsigned char type)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	infotypes[STT_NUM] = {
		"NOTY",			"OBJT",
		"FUNC",			"SECT",
		"FILE"
		};

	if (type >= STT_NUM) {
		(void) sprintf(string, "0x%-7x", type);
		return ((const char *) string);
	} else
		return (infotypes[type]);
}


const char *
_conv_rel_type_str(Word rtype)
{
	static char		string[STRSIZE] = { '\0' };
	static const char *	rels[R_SPARC_NUM] = {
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
		return ((const char *) string);
	} else
		return (rels[rtype]);
}
