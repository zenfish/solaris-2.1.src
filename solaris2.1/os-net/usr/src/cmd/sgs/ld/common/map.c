/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)map.c	1.11	92/07/21 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * Map file parsing.
 */
#include	<fcntl.h>
#include	<string.h>
#include	<stdio.h>
#ifdef	__STDC__
#include	<unistd.h>
#endif
#include	<sys/stat.h>
#include	<limits.h>
#include	<ctype.h>
#include	"globals.h"
#include	"debug.h"

extern	int	errno;

typedef enum {
	TK_STRING,	TK_COLON,	TK_SEMICOLON,	TK_EQUAL,
	TK_ATSIGN,	TK_EOF
} Token;			/* Possible return values from gettoken. */


static CONST char
	* Errmsg_bfag = "%s: %d: badly formed section flags `%s'",
	* Errmsg_cesa = "%s: %d: redefining %s attribute for `%s'",
	* Errmsg_easc = "%s: %d: expected a `;'",
	* Errmsg_eatk = "%s: %d: expected a `=', `:', or `@'",
	* Errmsg_emsa = "%s: %d: expected one or more segment attributes "
			"after an `='",
	* Errmsg_eof  = "%s: %d: premature EOF",
	* Errmsg_esna = "%s: %d: expected a symbol name after `@'",
	* Errmsg_esnb = "%s: %d: expected a segment name at the beginning "
			"of a line",
	* Errmsg_ilch = "%s: %d: illegal character `\\%03o'",
	* Errmsg_mfe  = "%s: %d: malformed entry",
	* Errmsg_naos = "%s: %d: %s not allowed on non-LOAD segments",
	* Errmsg_sahs = "%s: %d: segment `%s' already has a size symbol",
	* Errmsg_saol = "%s: %d: segment address or length `%s' %s",
	* Errmsg_scbc = "%s: %d: segments `interp' or `dynamic' may not "
			"be changed",
	* Errmsg_shsa = "%s: segments `%s' and `%s' have the same assigned "
			"virtual address",
	* Errmsg_siad = "%s: %d: symbol `%s' is already defined",
	* Errmsg_smto = "%s: %d: %s set more than once on same line",
	* Errmsg_twqm = "%s: %d: string does not terminate with a `\"'",
	* Errmsg_uist = "%s: %d: unknown internal segment type %d",
	* Errmsg_usa  = "%s: %d: unknown segment attribute `%s'",
	* Errmsg_usf  = "%s: %d: unknown segment flag `?%c'",
	* Errmsg_ust  = "%s: %d: unknown section type `%s'";


static char *		Mapspace;	/* Malloc space holding map file. */
static unsigned long	Line_num;	/* Current map file line number. */
static char *		Start_tok;	/* First character of current token. */


/*
 * Convert a string to lowercase.
 */
static void
lowercase(str)
	register char* str;		/* The string to convert. */
{
	while (*str = tolower(*str))
		str++;
}


/*
 * Get a token from the mapfile.
 */
static Token
#ifdef	__STDC__
gettoken(CONST char * mapfile)
#else
gettoken(mapfile)
	CONST char *	mapfile;
#endif
{
	static char *	nextchr = NULL;	/* Next char in mapfile to examine. */
	static char	oldchr = '\0';	/* Char at end of current token. */
	char *		end;		/* End of the current token. */

	/* First time through. */
	if (nextchr == NULL)
		nextchr = Mapspace;

	/* Cycle through the characters looking for tokens. */
	for (;;) {
		if (oldchr != '\0') {
			*nextchr = oldchr;
			oldchr = '\0';
		}
		if (!isascii(*nextchr) ||
			(!isprint(*nextchr) && !isspace(*nextchr) &&
			*nextchr != '\0'))
			lderror(ERR_FATAL, Errmsg_ilch, mapfile, Line_num,
			    *((unsigned char*) nextchr));
		switch (*nextchr) {
		case '\0':	/* End of file. */
			return (TK_EOF);
		case ' ':	/* White space. */
		case '\t':
			nextchr++;
			break;
		case '\n':	/* White space too, but bump line number. */
			nextchr++;
			Line_num++;
			break;
		case '#':	/* Comment. */
			while (*nextchr != '\n' && *nextchr != '\0')
				nextchr++;
			break;
		case ':':
			nextchr++;
			return (TK_COLON);
		case ';':
			nextchr++;
			return (TK_SEMICOLON);
		case '=':
			nextchr++;
			return (TK_EQUAL);
		case '@':
			nextchr++;
			return (TK_ATSIGN);
		case '"':
			Start_tok = ++nextchr;
			if (((end = strpbrk(nextchr, "\"\n")) == NULL) ||
			    (*end != '"'))
				lderror(ERR_FATAL, Errmsg_twqm, mapfile,
				    Line_num);
			*end = '\0';
			nextchr = end + 1;
			return (TK_STRING);
		default:	/* string. */
			Start_tok = nextchr;		/* CSTYLED */
			end = strpbrk(nextchr, " \"\t\n:;=#");
			if (end == NULL)
				nextchr = Start_tok + strlen(Start_tok);
			else {
				nextchr = end;
				oldchr = *nextchr;
				*nextchr = '\0';
			}
			return (TK_STRING);
		}
	}
}


/*
 * Process a mapfile segment declaration definition.
 *	segment_name	= segment_attribute;
 * 	segment_attribute : segment_type  segment_flags  virtual_addr
 *			    physical_addr  lenght alignment
 */
static void
#ifdef	__STDC__
map_equal(CONST char * mapfile, Sg_desc * sgp)
#else
map_equal(mapfile, sgp)
	CONST char *	mapfile;
	Sg_desc *	sgp;		 /* Segment desc. being manipulated. */
#endif
{
	Token	tok;			/* Current token. */
	Boolean	b_type  = FALSE;	/* True if seg types found. */
	Boolean	b_flags = FALSE;	/* True if seg flags found. */
	Boolean	b_len   = FALSE;	/* True if seg length found. */
	Boolean	b_vaddr = FALSE;	/* True if seg vitual addr found. */
	Boolean	b_paddr = FALSE;	/* True if seg physical addr found. */
	Boolean	b_align = FALSE;	/* True if seg alignment found. */

	while ((tok = gettoken(mapfile)) != TK_SEMICOLON) {
		if (tok == TK_EOF)
			lderror(ERR_FATAL, Errmsg_eof, mapfile, Line_num);
		if (tok != TK_STRING)
			lderror(ERR_FATAL, Errmsg_emsa, mapfile, Line_num);

		lowercase(Start_tok);

		/*
		 * Segment type.  Presently there can only be multiple
		 * PT_LOAD and PT_NOTE segments, other segment types are
		 * only defined in seg_desc[].
		 */
		if (strcmp(Start_tok, "load") == SAME) {
			if (b_type)
				lderror(ERR_FATAL, Errmsg_smto, mapfile,
				    Line_num, (CONST char *) "segment type");
			if (BIT_TEST(sgp->sg_flags, SGA_TYPE) &&
				sgp->sg_phdr.p_type != PT_LOAD)
				lderror(ERR_WARNING, Errmsg_cesa, mapfile,
				    Line_num, (CONST char *) "segment type",
				    sgp->sg_name);
			sgp->sg_phdr.p_type = PT_LOAD;
			BIT_SET(sgp->sg_flags, SGA_TYPE);
			b_type = TRUE;
		} else if (strcmp(Start_tok, "note") == SAME) {
			if (b_type)
				lderror(ERR_FATAL, Errmsg_smto, mapfile,
				    Line_num, (CONST char *) "segment type");
			if (BIT_TEST(sgp->sg_flags, SGA_TYPE) &&
				sgp->sg_phdr.p_type != PT_NOTE)
				lderror(ERR_WARNING, Errmsg_cesa, mapfile,
				    Line_num, (CONST char *) "segment type",
				    sgp->sg_name);
			sgp->sg_phdr.p_type = PT_NOTE;
			BIT_SET(sgp->sg_flags, SGA_TYPE);
			b_type = TRUE;
		}


		/* Segment Flags. */

		else if (*Start_tok == '?') {
			Word	tmp_flags = 0;
			char *	flag_tok = Start_tok + 1;

			if (b_flags)
				lderror(ERR_FATAL, Errmsg_smto, mapfile,
				    Line_num, (CONST char *) "segment flags");

			/*
			 * If ? has nothing following leave the flags cleared,
			 * otherwise or in any flags specified.
			 */
			if (*flag_tok) {
				while (*flag_tok) {
					switch (*flag_tok) {
					case 'r':
						tmp_flags |= PF_R;
						break;
					case 'w':
						tmp_flags |= PF_W;
						break;
					case 'x':
						tmp_flags |= PF_X;
						break;
					case 'o':
						sgp->sg_order = 1;
						break;
					default:
						lderror(ERR_FATAL, Errmsg_usf,
						    mapfile, Line_num,
						    *flag_tok);
					}
					flag_tok++;
				}
			}
			if (BIT_TEST(sgp->sg_flags, SGA_FLAGS) &&
				sgp->sg_phdr.p_flags != tmp_flags)
				lderror(ERR_WARNING, Errmsg_cesa, mapfile,
				    Line_num, (CONST char *) "segment flags",
				    sgp->sg_name);
			BIT_SET(sgp->sg_flags, SGA_FLAGS);
			sgp->sg_phdr.p_flags = tmp_flags;
			b_flags = TRUE;
		}


		/* Segment address, length or alignment number. */

		else if (Start_tok[0] == 'l' || Start_tok[0] == 'v' ||
			Start_tok[0] == 'a' || Start_tok[0] == 'p') {
			char		*end_tok;
			unsigned long	number;

#ifdef	__STDC__
			if ((number = strtoul(&Start_tok[1], &end_tok, 0))
				== ULONG_MAX) {
#else
			if ((number = strtol(&Start_tok[1], &end_tok, 0))
				== LONG_MAX || number == LONG_MIN) {
#endif
				lderror(ERR_FATAL, Errmsg_saol,
					mapfile, Line_num, Start_tok,
					(CONST char *) "exceeds internal "
					"limit");
			}

			if (end_tok != strchr(Start_tok, '\0'))
				lderror(ERR_FATAL, Errmsg_saol,
					mapfile, Line_num, Start_tok,
					(CONST char *) "number is badly "
					"formed");

			switch (*Start_tok) {
			case 'l':
				if (b_len)
					lderror(ERR_FATAL, Errmsg_smto,
					    mapfile, Line_num,
					    (CONST char *) "segment length");
				if (BIT_TEST(sgp->sg_flags, SGA_LENGTH) &&
					sgp->sg_length != number)
					lderror(ERR_WARNING, Errmsg_cesa,
					    mapfile, Line_num,
					    (CONST char *) "segment length",
					    sgp->sg_name);
				sgp->sg_length = number;
				BIT_SET(sgp->sg_flags, SGA_LENGTH);
				b_len = TRUE;
				break;
			case 'v':
				if (b_vaddr)
					lderror(ERR_FATAL, Errmsg_smto,
					    mapfile, Line_num,
					    (CONST char *) "segment "
					    "virtual address");
				if (BIT_TEST(sgp->sg_flags, SGA_VADDR) &&
					sgp->sg_phdr.p_vaddr != number)
					lderror(ERR_WARNING, Errmsg_cesa,
					    mapfile, Line_num,
					    (CONST char *) "segment "
					    "virtual address",
					    sgp->sg_name);
				sgp->sg_phdr.p_vaddr = number;
				BIT_SET(sgp->sg_flags, SGA_VADDR);
				b_vaddr = TRUE;
				break;
			case 'p':
				if (b_paddr)
					lderror(ERR_FATAL, Errmsg_smto,
					    mapfile, Line_num,
					    (CONST char *) "segment "
					    "physical address");
				if (BIT_TEST(sgp->sg_flags, SGA_PADDR) &&
					sgp->sg_phdr.p_paddr != number)
					lderror(ERR_WARNING, Errmsg_cesa,
					    mapfile, Line_num,
					    (CONST char *) "segment "
					    "physical address",
					    sgp->sg_name);
				sgp->sg_phdr.p_paddr = number;
				BIT_SET(sgp->sg_flags, SGA_PADDR);
				b_paddr = TRUE;
				break;
			case 'a':
				if (b_align)
					lderror(ERR_FATAL, Errmsg_smto,
					    mapfile, Line_num,
					    (CONST char *) "segment "
					    "alignment");
				if (BIT_TEST(sgp->sg_flags, SGA_ALIGN) &&
					sgp->sg_phdr.p_align != number)
					lderror(ERR_WARNING, Errmsg_cesa,
					    mapfile, Line_num,
					    (CONST char *) "segment "
					    "alignment", sgp->sg_name);
				sgp->sg_phdr.p_align = number;
				BIT_SET(sgp->sg_flags, SGA_ALIGN);
				b_align = TRUE;
				break;
			}
		} else
			lderror(ERR_FATAL, Errmsg_usa, mapfile, Line_num,
			    Start_tok);
	}


	/*
	 * All segment attributes have now been scanned.  Certain flags do not
	 * make sence if this is not a loadable segment, fix if necessary.
	 * Note, if the segment is of type PT_NULL it must be new, and any
	 * defaults will be applied back in map_parse().
	 * When clearing an attribute leave the flag set as an indicator for
	 * later entries re-specifying the same segment.
	 */
	if (sgp->sg_phdr.p_type != PT_NULL && sgp->sg_phdr.p_type != PT_LOAD) {
		if (BIT_TEST(sgp->sg_flags, SGA_FLAGS))
			if (sgp->sg_phdr.p_flags != 0) {
				lderror(ERR_WARNING, Errmsg_naos, mapfile,
				Line_num, (CONST char *) "segment flags");
				sgp->sg_phdr.p_flags = 0;
			}
		if (BIT_TEST(sgp->sg_flags, SGA_LENGTH))
			if (sgp->sg_length != 0) {
				lderror(ERR_WARNING, Errmsg_naos, mapfile,
				Line_num, (CONST char *) "segment length");
				sgp->sg_length = 0;
			}
		if (BIT_TEST(sgp->sg_flags, SGA_VADDR))
			if (sgp->sg_phdr.p_vaddr != 0) {
				lderror(ERR_WARNING, Errmsg_naos,
				mapfile, Line_num,
				(CONST char *) "segment virtual address");
				sgp->sg_phdr.p_vaddr = 0;
			}
		if (BIT_TEST(sgp->sg_flags, SGA_PADDR))
			if (sgp->sg_phdr.p_paddr != 0) {
				lderror(ERR_WARNING, Errmsg_naos,
				mapfile, Line_num,
				(CONST char *) "segment physical address");
				sgp->sg_phdr.p_paddr = 0;
			}
		if (BIT_TEST(sgp->sg_flags, SGA_ALIGN))
			if (sgp->sg_phdr.p_align != 0) {
				lderror(ERR_WARNING, Errmsg_naos,
				mapfile, Line_num,
				(CONST char *) "segment alignment");
				sgp->sg_phdr.p_align = 0;
			}
	}
}


/*
 * Process a mapfile mapping directives definition.
 * 	segment_name : section_attribute [ : file_name ]
 * 	segment_attribute : section_name section_type section_flags;
 */
static void
#ifdef	__STDC__
map_colon(CONST char * mapfile, Ent_crit * entcr)
#else
map_colon(mapfile, entcr)
	CONST char *	mapfile;
	Ent_crit *	entcr;		/* Segment entrance criteria. */
#endif
{
	Token		tok;		/* Current token. */

	Boolean		b_name = FALSE;
	Boolean		b_type = FALSE;
	Boolean		b_attr = FALSE;
	Boolean		b_bang = FALSE;
	static	Word	index = 0;


	while ((tok = gettoken(mapfile)) != TK_COLON && tok != TK_SEMICOLON) {
		if (tok == TK_EOF)
			lderror(ERR_FATAL, Errmsg_eof, mapfile, Line_num);

		/* Segment type. */

		if (*Start_tok == '$') {
			if (b_type)
				lderror(ERR_FATAL, Errmsg_smto, mapfile,
				    Line_num, (CONST char *) "section type");
			b_type = TRUE;
			Start_tok++;
			lowercase(Start_tok);
			if (strcmp(Start_tok, "progbits") == SAME)
				entcr->ec_type = SHT_PROGBITS;
			else if (strcmp(Start_tok, "symtab") == SAME)
				entcr->ec_type = SHT_SYMTAB;
			else if (strcmp(Start_tok, "dynsym") == SAME)
				entcr->ec_type = SHT_DYNSYM;
			else if (strcmp(Start_tok, "strtab") == SAME)
				entcr->ec_type = SHT_STRTAB;
			else if (strcmp(Start_tok, "rela") == SAME)
				entcr->ec_type = SHT_RELA;
			else if (strcmp(Start_tok, "rel") == SAME)
				entcr->ec_type = SHT_REL;
			else if (strcmp(Start_tok, "hash") == SAME)
				entcr->ec_type = SHT_HASH;
			else if (strcmp(Start_tok, "lib") == SAME)
				entcr->ec_type = SHT_SHLIB;
			else if (strcmp(Start_tok, "dynamic") == SAME)
				entcr->ec_type = SHT_DYNAMIC;
			else if (strcmp(Start_tok, "note") == SAME)
				entcr->ec_type = SHT_NOTE;
			else if (strcmp(Start_tok, "nobits") == SAME)
				entcr->ec_type = SHT_NOBITS;
			else
				lderror(ERR_FATAL, Errmsg_ust, mapfile,
					Line_num, Start_tok);

		/*
		 * Segment flags.
		 * If a segment flag is specified then the approriate bit is
		 * set in the ec_attrmask, the ec_attrbit fields determine
		 * whether the attrmask fields must be tested true or false
		 * ie.	for  ?A the attrmask is set and the attrbit is set,
		 *	for ?!A the attrmask is set and the attrbit is clear.
		 */
		} else if (*Start_tok == '?') {
			if (b_attr)
				lderror(ERR_FATAL, Errmsg_smto, mapfile,
				    Line_num, (CONST char *) "section flags");
			b_attr = TRUE;
			b_bang = FALSE;
			Start_tok++;
			lowercase(Start_tok);
			for (; *Start_tok != '\0'; Start_tok++)
				switch (*Start_tok) {
				case '!':
					if (b_bang)
					    lderror(ERR_FATAL, Errmsg_bfag,
						mapfile, Line_num, Start_tok);
					b_bang = TRUE;
					break;
				case 'a':
					if (entcr->ec_attrmask & SHF_ALLOC)
					    lderror(ERR_FATAL, Errmsg_bfag,
						mapfile, Line_num, Start_tok);
					entcr->ec_attrmask |= SHF_ALLOC;
					if (!b_bang)
					    entcr->ec_attrbits |= SHF_ALLOC;
					b_bang = FALSE;
					break;
				case 'w':
					if (entcr->ec_attrmask & SHF_WRITE)
					    lderror(ERR_FATAL, Errmsg_bfag,
						mapfile, Line_num, Start_tok);
					entcr->ec_attrmask |= SHF_WRITE;
					if (!b_bang)
					    entcr->ec_attrbits |= SHF_WRITE;
					b_bang = FALSE;
					break;
				case 'x':
					if (entcr->ec_attrmask & SHF_EXECINSTR)
					    lderror(ERR_FATAL, Errmsg_bfag,
						mapfile, Line_num, Start_tok);
					entcr->ec_attrmask |= SHF_EXECINSTR;
					if (!b_bang)
					    entcr->ec_attrbits |= SHF_EXECINSTR;
					b_bang = FALSE;
					break;
				default:
					lderror(ERR_FATAL, Errmsg_bfag,
					    mapfile, Line_num, Start_tok);
					break;
				}
		/*
		 * Section name.
		 */
		} else {
			if (b_name)
				lderror(ERR_FATAL, Errmsg_smto, mapfile,
				    Line_num, (CONST char *) "section name");
			b_name = TRUE;
			entcr->ec_name =
			    (char *)mymalloc(strlen(Start_tok) + 1);
			(void) strcpy((char *)entcr->ec_name, Start_tok);
			/* get the index for text reordering */
			entcr->ec_ndx = ++index;
		}
	}
	if (tok == TK_COLON)
		/*
		 * File names.
		 */
		while ((tok = gettoken(mapfile)) != TK_SEMICOLON) {
			char* file;

			if (tok == TK_EOF)
				lderror(ERR_FATAL, Errmsg_eof, mapfile,
				    Line_num);
			if (tok != TK_STRING)
				lderror(ERR_FATAL, Errmsg_mfe, mapfile,
					Line_num);
			file = (char*) mymalloc(strlen(Start_tok) + 1);
			(void) strcpy(file, Start_tok);
			list_append(&(entcr->ec_files), file);
		}
}


/*
 * Process a mapfile size symbol definition.
 * 	segment_name @ symbol_name;
 */
static void
#ifdef	__STDC__
map_atsign(CONST char * mapfile, Sg_desc * sgp)
#else
map_atsign(mapfile, sgp)
	CONST char *	mapfile;
	Sg_desc	*	sgp;		/* Segment desc being manipulated */
#endif
{
	Sym *		sym;		/* New symbol pointer */
	Ldsym *		lsp;		/* New symbol node pointer */
	char *		name;		/* Symbol name pointer */
	Ifl_desc *	ifl;		/* Dummy input file structure */

	if ((gettoken(mapfile)) == TK_STRING) {
		name = (char *)mymalloc(strlen(Start_tok) + 1);
		(void) strcpy(name, Start_tok);

		if (sgp->sg_sizesym != NULL)
			lderror(ERR_FATAL, Errmsg_sahs, mapfile, Line_num,
			    sgp->sg_name);

		if ((lsp = sym_find(name, SYM_NOHASH)) != NULL)
			lderror(ERR_FATAL, Errmsg_siad, mapfile, Line_num,
			    name);

		sym = NEWZERO(Sym);
		sym->st_shndx = SHN_ABS;
		sym->st_size = 0;
		sym->st_info = ELF_ST_INFO(STB_GLOBAL, STT_OBJECT);

		ifl = NEWZERO(Ifl_desc);
		ifl->ifl_name = mapfile;
		ifl->ifl_ehdr = NEWZERO(Ehdr);
		ifl->ifl_ehdr->e_type = ET_REL;

		lsp = sym_enter(name, sym, ifl);
		sgp->sg_sizesym = lsp;
		DBG_CALL((DBG_MAP_1, lsp));

	} else
		lderror(ERR_FATAL, Errmsg_esna, mapfile, Line_num);

	if (gettoken(mapfile) != TK_SEMICOLON)
		lderror(ERR_FATAL, Errmsg_easc, mapfile, Line_num);
}


/*
 * Sort the segment list by increasing virtual address.
 */
static void
#ifdef	__STDC__
sort_seg_list(CONST char * mapfile)
#else
sort_seg_list(mapfile)
	CONST char * mapfile;
#endif
{
	List 		seg1;
	List 		seg2;
	Listnode *	lnp1;
	Listnode *	lnp2;
	Listnode *	lnp3;
	Sg_desc *	sgp1;
	Sg_desc *	sgp2;

	seg1.head = seg1.tail = seg2.head = seg2.tail = NULL;

	/*
	 * Add the .phdr and .interp segments to our list. These segments must
	 * occur before any PT_LOAD segments (refer exec/elf/elf.c).
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp1)) {
		if ((sgp1->sg_phdr.p_type == PT_PHDR) ||
		    (sgp1->sg_phdr.p_type == PT_INTERP))
			list_append(&seg1, sgp1);
	}

	/*
	 * Add the loadable segments to another list in sorted order.
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp1)) {
		DBG_CALL((DBG_MAP_2, sgp1));
		if (sgp1->sg_phdr.p_type != PT_LOAD)
			continue;
		if (BIT_TEST(sgp1->sg_flags, SGA_VADDR) == 0)
			list_append(&seg2, sgp1);
		else {
			if (seg2.head == NULL) {
				list_append(&seg2, sgp1);
				continue;
			}
			lnp3 = NULL;
			for (LIST_TRAVERSE(&seg2, lnp2, sgp2)) {
				if (BIT_TEST(sgp2->sg_flags, SGA_VADDR) == 0) {
					if (lnp3 == NULL)
						(void) list_prepend(&seg2,
						    sgp1);
					else
						(void) list_insert(lnp3, sgp1);
					lnp3 = NULL;
					break;
				}
				if (sgp1->sg_phdr.p_vaddr <
				    sgp2->sg_phdr.p_vaddr) {
					if (lnp3 == NULL)
						(void) list_prepend(&seg2,
						    sgp1);
					else
						(void) list_insert(lnp3, sgp1);
					lnp3 = NULL;
					break;
				} else if (sgp1->sg_phdr.p_vaddr > sgp2->
				    sg_phdr.p_vaddr) {
					lnp3 = lnp2;
				} else
					lderror(ERR_FATAL, Errmsg_shsa,
					    mapfile, sgp1->sg_name,
					    sgp2->sg_name);
			}
			if (lnp3 != NULL)
				list_append(&seg2, sgp1);
		}
	}

	/*
	 * add the sorted loadable segments to our list
	 */
	for (LIST_TRAVERSE(&seg2, lnp1, sgp1)) {
		list_append(&seg1, sgp1);
	}

	/*
	 * add all other segments to our list
	 */
	for (LIST_TRAVERSE(&seg_list, lnp1, sgp1)) {
		if (sgp1->sg_phdr.p_type != PT_PHDR &&
		    sgp1->sg_phdr.p_type != PT_INTERP &&
		    sgp1->sg_phdr.p_type != PT_LOAD)
			list_append(&seg1, sgp1);
	}
	seg_list.head = seg_list.tail = NULL;

	/*
	 * Now rebuild the original list.
	 */
	for (LIST_TRAVERSE(&seg1, lnp1, sgp1)) {
		DBG_CALL((DBG_MAP_3, sgp1));
		list_append(&seg_list, sgp1);
	}

}


/*
 * Parse the mapfile.
 */
void
#ifdef	__STDC__
map_parse(CONST char * mapfile)
#else
map_parse(mapfile)
	CONST char *	mapfile;	/* name of the map file */
#endif
{
	struct stat	stat_buf;	/* stat of mapfile */
	int		mapfile_fd;	/* descriptor for mapfile */
	Listnode *	lnp1;		/* node pointer */
	Listnode *	lnp2;		/* node pointer */
	Sg_desc *	sgp1;		/* seg descriptor being manipulated */
	Sg_desc *	sgp2;		/* temp segment descriptor pointer */
	Ent_crit *	entcr;		/* Segment entrance criteria. */
	Token		tok;		/* current token. */
	Listnode *	ecrit_next = NULL;
					/* next place for entrance criterion */
	Boolean		new_segment;	/* If true, defines new segment. */

	DBG_CALL((DBG_MAP_4, mapfile));

	/*
	 * We read the entire mapfile into memory.
	 */
	if (stat(mapfile, &stat_buf) == -1)
		lderror(ERR_FATAL, Errmsg_file, mapfile,
		    (CONST char *) "stat", errno);

	Mapspace = (char *)mymalloc(stat_buf.st_size + 1);
	if ((mapfile_fd = open(mapfile, O_RDONLY)) == -1)
		lderror(ERR_FATAL, Errmsg_file, mapfile,
		    (CONST char *) "open", errno);

	if (read(mapfile_fd, Mapspace, stat_buf.st_size) != stat_buf.st_size)
		lderror(ERR_FATAL, Errmsg_file, mapfile,
		    (CONST char *) "read", errno);
	Mapspace[stat_buf.st_size] = '\0';


	/*
	 * Set up any global variables, the line number counter and file name.
	 */
	Line_num = 1;

	/*
	 * We now parse the mapfile until the gettoken routine returns EOF.
	 */
	while ((tok = gettoken(mapfile)) != TK_EOF) {

		/*
		 * Don't know which segment yet.
		 */
		sgp1 = NULL;

		/*
		 * At this point we are at the beginning of a line.
		 */
		if (tok != TK_STRING)
			lderror(ERR_FATAL, Errmsg_esnb, mapfile, Line_num);

		/*
		 * Find the segment named in the token.
		 */
		for (LIST_TRAVERSE(&seg_list, lnp1, sgp2))
			if (strcmp(sgp2->sg_name, Start_tok) == SAME) {
				sgp1 = sgp2;
				new_segment = FALSE;
				break;
			}

		/*
		 * If segment is still NULL then it does not exist.  Create a
		 * new segment, and leave its values as 0 so that map_equal()
		 * can detect changing attributes.
		 */
		if (sgp1 == NULL) {
			sgp1 = NEWZERO(Sg_desc);
			sgp1->sg_phdr.p_type = PT_NULL;
			sgp1->sg_name = (char *)mymalloc(strlen(Start_tok) + 1);
			(void) strcpy((char *)sgp1->sg_name, Start_tok);
			new_segment = TRUE;
		}

		if (strcmp(sgp1->sg_name, "interp")  == SAME ||
		    strcmp(sgp1->sg_name, "dynamic") == SAME)
			lderror(ERR_FATAL, Errmsg_scbc, mapfile, Line_num);

		/*
		 * Now check the second character on the line.
		 */
		if ((tok = gettoken(mapfile)) == TK_EQUAL) {
			map_equal(mapfile, sgp1);
			DBG_CALL((DBG_MAP_5, new_segment));
		} else if (tok == TK_COLON) {
			/*
			 * We are looking at a new entrance criteria line.
			 * Note that entrance criteria are added in the order
			 * they are found in the map file, but are placed
			 * before any default criteria.
			 */
			entcr = NEWZERO(Ent_crit);
			entcr->ec_segment = sgp1;
			if (ecrit_next == NULL)
				ecrit_next = list_prepend(&ecrit_list, entcr);
			else
				ecrit_next = list_insert(ecrit_next, entcr);

			map_colon(mapfile, entcr);
			DBG_CALL((DBG_MAP_6, new_segment, entcr));
		} else if (tok == TK_ATSIGN) {
			map_atsign(mapfile, sgp1);
			DBG_CALL((DBG_MAP_7, new_segment));
		} else
			lderror(ERR_FATAL, Errmsg_eatk, mapfile, Line_num);

		/*
		 * Having completed parsing an entry in the map file determine
		 * if the segment to which it applies is new.
		 */
		if (new_segment) {
			int	src_type, dst_type;

			/*
			 * If specific fields have not been supplied via
			 * map_equal(), make sure defaults are supplied.
			 */
			if  (sgp1->sg_phdr.p_type == PT_NULL) {
				sgp1->sg_phdr.p_type = PT_LOAD;
				BIT_SET(sgp1->sg_flags, SGA_TYPE);
			}
			if ((sgp1->sg_phdr.p_type == PT_LOAD) &&
				(BIT_TEST(sgp1->sg_flags, SGA_FLAGS) == 0)) {
				sgp1->sg_phdr.p_flags = PF_R + PF_W + PF_X;
				BIT_SET(sgp1->sg_flags, SGA_FLAGS);
			}

			/*
			 * Determine where the new segment should be inserted
			 * in the seg_desc[] list.  Presently the user can
			 * only add a LOAD or NOTE segment.
			 */
			switch (sgp1->sg_phdr.p_type) {
			case PT_LOAD:
				src_type = 2;
				break;
			case PT_NOTE:
				src_type = 5;
				break;
			default:
				lderror(ERR_FATAL, Errmsg_uist, mapfile,
				Line_num, sgp1->sg_phdr.p_type);
			}
			lnp2 = NULL;
			for (LIST_TRAVERSE(&seg_list, lnp1, sgp2)) {
				switch (sgp2->sg_phdr.p_type) {
				case PT_PHDR:
					dst_type = 0;
					break;
				case PT_INTERP:
					dst_type = 1;
					break;
				case PT_LOAD:
					dst_type = 2;
					break;
				case PT_DYNAMIC:
					dst_type = 3;
					break;
				case PT_SHLIB:
					dst_type = 4;
					break;
				case PT_NOTE:
					dst_type = 5;
					break;
				case PT_NULL:
					dst_type = 6;
					break;
				default:
					lderror(ERR_FATAL, Errmsg_uist,
						mapfile, Line_num,
						sgp2->sg_phdr.p_type);
				}
				if (src_type <= dst_type) {
				    if (lnp2 == NULL)
					(void) list_prepend(&seg_list, sgp1);
				    else
					(void) list_insert(lnp2, sgp1);
				    break;
				}
				lnp2 = lnp1;
			}
		}
		DBG_CALL((DBG_MAP_8, sgp1));
	}
	sort_seg_list(mapfile);
}
