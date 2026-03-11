/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)globals.c	1.11	92/08/20 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * Global variables
 */

#include	<stdio.h>
#include	"globals.h"

/*
 * Below are the global variables used by the linker.  Their meanings are
 * defined in globals.h
 */

Boolean		aflag, bflag, dmode = TRUE, mflag, rflag, sflag, tflag, zdflag,
		iflag, znflag, ztflag, Gflag, Bflag_symbolic, Bflag_dynamic;
Setstate	Qflag = NOT_SET;
Word		bss_align;
Word		ehdr_flags;
Addr		firstseg_origin = FIRSTSEG_ORIGIN;
List		Ifl_list;
List		Ar_list;
List *		Ldsym_bkt;
List		libdir_list;
List		seg_list;
Word		sizePHDR;
List		sodepended_list;
List		soneeded_list;
Boolean		textrel;

/*
 * Common (multiply used) strings.
 */
CONST char
	* Nullstr =	"(null)",	/* diagnositic `null' string */
	* Sgs =		SGS,		/* software generation string */
	* Sgu_pkg =	SGU_PKG,	/* software generation utilites */
	* Sgu_rel =	SGU_REL;	/* software generation release */

/*
 * Global error messages.
 */
CONST char
	* Errmsg_eahd =	"file %s: elf_getarhdr",
	* Errmsg_ebgn =	"file %s: elf_begin",
	* Errmsg_efsz =	"file %s: elf_fsize",
	* Errmsg_egdt =	"file %s: elf_getdata",
	* Errmsg_egeh =	"file %s: elf_getehdr",
	* Errmsg_egsc =	"file %s: elf_getscn",
	* Errmsg_egsh =	"file %s: elf_getshdr",
	* Errmsg_endt =	"file %s: elf_newdata",
	* Errmsg_eneh =	"file %s: elf_newehdr",
	* Errmsg_enph =	"file %s: elf_newphdr",
	* Errmsg_ensc =	"file %s: elf_newscn",
	* Errmsg_estr =	"file %s: elf_strptr",
	* Errmsg_eupd =	"file %s: elf_update",
	* Errmsg_exsc =	"file %s: elf_ndxscn",
	* Errmsg_file =	"file %s: cannot %s file; errno=%d",
	* Errmsg_ufte =	"file %s: unknown type, unable to process "
			"using elf(3E) libraries";
/*
 * Special symbol definitions.
 */
CONST char *	Dyn_sym =	"DYNAMIC";
CONST char *	Dyn_usym =	"_DYNAMIC";
CONST char *	Edata_sym =	"edata";
CONST char *	Edata_usym =	"_edata";
CONST char *	End_sym =	"end";
CONST char *	End_usym =	"_end";
CONST char *	Etext_sym =	"etext";
CONST char *	Etext_usym =	"_etext";
CONST char *	Fini_sym =	"_fini";
CONST char *	Got_sym =	"GLOBAL_OFFSET_TABLE_";
CONST char *	Got_usym =	"_GLOBAL_OFFSET_TABLE_";
CONST char *	Init_sym =	"_init";
CONST char *	Libv_sym =	"_lib_version";
