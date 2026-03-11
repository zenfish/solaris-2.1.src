/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)globals.h	1.12	92/08/20 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * Include file for ld
 */

#ifndef	GLOBALS_DOT_H
#define	GLOBALS_DOT_H

#ifdef	__STDC__
#include	<stdlib.h>
#endif
#include	<libelf.h>
#include	"sgs.h"
#include	"machdep.h"

#ifndef	NULL
#define	NULL	0
#endif

/*
 * C Version Dependencies
 *
 * const is only known in ANSI C
 */
#ifdef __STDC__
#define	CONST	const
#else
#define	CONST
#endif

/*
 * The PROTO macro is used to declare prototypes for ANSI C but consumes its
 * second argument in pre-ANSI C.  This is declared here so that we can use it
 * in declaring prototypes below.  LPROTO is the local prototype version.
 */
#ifdef	__STDC__
#define	PROTO(F, A)	extern F A
#define	LPROTO(F, A)	static F A
#else
#define	PROTO(F, A)	extern F()
#define	LPROTO(F, A)	static F()
#endif

/*
 * The OLD_C macro expands to its argument in pre-ANSI C and to
 * nothing in ANSI C.  This macro is used in cases such as the
 * following:
 *
 * 		OLD_C(extern int strlen();)
 *
 * where this function will be declared in the standard C headers,
 * but not the old C headers.
 */
#ifdef	__STDC__
#define	OLD_C(x)
#else
#define	OLD_C(x)	x
#endif
								/* CSTYLED */
OLD_C(PROTO(int close, (int));)					/* CSTYLED */
OLD_C(PROTO(void exit, (int));)					/* CSTYLED */
OLD_C(PROTO(char * getenv, (char *));)				/* CSTYLED */
OLD_C(PROTO(long lseek, (int, long, int));)			/* CSTYLED */
OLD_C(PROTO(int read, (int, CONST char *, unsigned int));)
#ifndef	LD_4X_BUILD						/* CSTYLED */
OLD_C(PROTO(unsigned long umask, (int));)
#endif								/* CSTYLED */
OLD_C(PROTO(int unlink, (CONST char *));)			/* CSTYLED */

/*
 * EXIT_SUCCESS and EXIT_FAILURE are only available in ANSI C
 */
#ifndef	EXIT_SUCCESS
#define	EXIT_SUCCESS	0
#define	EXIT_FAILURE	1
#endif

/*
 * Get a new dynamically-allocated item T
 */
#define	NEWZERO(T)	((T *) mycalloc(sizeof (T)))

/*
 * Rounding
 */
#define	ROUND(A, B) (((A) + ((B) ? (B) : 1) - 1) & ~(((B) ? (B) : 1) - 1))

/*
 * Bit manipulation.
 */
#define	BIT_TEST(f, b)	((f) & (1 << (b)))	/* Test bit in flag. */
#define	BIT_SET(f, b)	((f) |= 1 << (b))	/* Set bit in flag. */
#define	BIT_CLEAR(f, b)	((f) &= ~(1 << (b)))	/* Clear bit in flag. */

/*
 * Turn on debugging by default.
 */
#ifdef	__STDC__
#define	DEBUG
#endif

/*
 * Typedefs
 */
typedef enum {
	FALSE = 0,
	TRUE = 1
} Boolean;

/*
 * Some flags can have three states
 */
typedef enum {
	NOT_SET = -1,
	SET_FALSE = 0,
	SET_TRUE = 1
} Setstate;

/*
 * Symbol reference and types (used for resolution purposes).
 */
typedef enum {
	REF_DYN_SEEN,		/* a .so symbol has been seen */
	REF_DYN_NEED,		/* a .so symbol satisfies a .o symbol */
	REF_REL_NEED,		/* a .o symbol */
	REF_NUM			/* the number of symbol references */
} Symref;

typedef	enum {
	SYM_DEFINED,		/* Defined symbol (SHN_ABS or shndx != 0) */
	SYM_UNDEFINED,		/* Undefined symbol (SHN_UNDEF) */
	SYM_TENTATIVE,		/* Tentative symbol (SHN_COMMON) */
	SYM_NUM			/* the number of symbol types */
} Symtype;

/*
 * Types of errors
 */
typedef enum {
	ERR_CONTINUE,
	ERR_WARNING,
	ERR_DEADLY,		/* Fatal, but with no exit(). */
	ERR_FATAL,
	ERR_ELF
} Error;

/*
 * Types of segment attributes
 */
typedef enum {
	SGA_VADDR,
	SGA_PADDR,
	SGA_LENGTH,
	SGA_ALIGN,
	SGA_FLAGS,
	SGA_TYPE
} Segment_attr;

/*
 * Input files are either explicitly or implicitly (needed) defined.
 */
#define	IFL_EXPLICIT	0x001
#define	IFL_IMPLICIT	0x002
#define	IFL_FROMAR	0x004

typedef struct ent_crit		Ent_crit;
typedef struct ifl_desc		Ifl_desc;
typedef struct os_desc		Os_desc;
typedef struct ofl_desc		Ofl_desc;
typedef struct is_desc		Is_desc;
typedef struct sg_desc		Sg_desc;
typedef struct ldsym		Ldsym;
typedef	struct sfl_desc		Sfl_desc;

/*
 * Two string compare the same with strcmp
 */
#define	SAME	0

#ifndef	FILENAME_MAX
#define	FILENAME_MAX	BUFSIZ	/* maximum length of a path name */
#endif

#define	SYM_NBKTS	10007	/* buckets in the internal symbol hash table */
#define	SYM_NOHASH	(~(unsigned long)0)
				/* No hash value -- this value will never */
				/* be returned from elf_hash() */
#define	AR_NBKTS	509	/* bucktes in archive member hash tables */


/*
 * Output file processing structure
 */
struct ofl_desc {
	CONST char *	ofl_name;	/* full file name */
	Elf *		ofl_elf;	/* elf structure describing this file */
	Ehdr *		ofl_ehdr;	/* elf header describing this file */
	Phdr *		ofl_phdr;	/* program header descriptor. */
	int		ofl_fd;		/* file descriptor */
	Word		ofl_libver;	/* max version that libelf can handle */
	Half		ofl_etype;	/* file type (EXEC, REL, ...) */
	CONST char *	ofl_entry;	/* user supplied program entry point */
	CONST char *	ofl_filter;	/* shared object we are a filter for */
	CONST char *	ofl_soname;	/* (-h option) output file name for */
					/*	dynamic structure */
	CONST char *	ofl_interp;	/* interpreter name used by exec() */
	CONST char *	ofl_rpath;	/* run path to store in .dynamic */
	char *		ofl_Llibdir;	/* -Y L library subpath */
	char *		ofl_Ulibdir;	/* -Y U library subpath */
	char *		ofl_libpath;	/* -Y P library path */
	Word		ofl_globcnt;	/* no. of global symbols to output */
	Word		ofl_globstrsz;	/*	and associated string size. */
	Word		ofl_locscnt;	/* no. of local symbols to output */
	Word		ofl_locsstrsz;	/*	and associated string size. */
	Word		ofl_dynstrsz;	/* strings applicable only to the */
					/*	.dynamic section. */
	Word		ofl_shdrcnt;	/* no. of output sections */
	Word		ofl_shdrstrsz;	/*	and associated string size. */
	Word		ofl_relasz;	/* size of output relocations */
	Word		ofl_relagotsz;	/* size of .got relocations */
	Word		ofl_relapltsz;	/* size of .plt relocations */
	Word		ofl_relabsssz;	/* size of .bss (copy) relocations */
	Word		ofl_gotcnt;	/* no. of .got entries */
	Word		ofl_pltcnt;	/* no. of .plt entries */
	Word		ofl_hashbkts;	/* no. of hash buckets required */
	Is_desc	*	ofl_isbss;	/* .bss input section */
	Is_desc	*	ofl_isdynamic;	/* .dynamic input section */
	Is_desc	*	ofl_isdynsym;	/* .dynsym input section */
	Is_desc	*	ofl_isdynstr;	/* .dynstr input section */
	Is_desc	*	ofl_isgot;	/* .got input section */
	Is_desc	*	ofl_ishash;	/* .hash input section */
	Is_desc	*	ofl_isinterp;	/* .interp input section */
	Is_desc	*	ofl_isplt;	/* .plt input section */
	Is_desc	*	ofl_isrela;	/* .rela input section (first) */
	Is_desc	*	ofl_isrelaplt;	/* .rela.plt input section (first) */
	Is_desc	*	ofl_isshstrtab;	/* .shstrtab input section */
	Is_desc	*	ofl_isstrtab;	/* .strtab input section */
	Is_desc	*	ofl_issymtab;	/* .symtab input section */
};

/*
 * Input file processing structures
 */
struct ifl_desc {
	CONST char *	ifl_name;	/* full file name */
	CONST char *	ifl_soname;	/* shared object name */
	Elf *		ifl_elf;	/* elf structure describing this file */
	Ehdr *		ifl_ehdr;	/* elf header describing this file */
	int		ifl_type;	/* Explicit/implicit reference */
	Ldsym **	ifl_oldndx;	/* original symbol table indices */
	Ldsym *		ifl_locs;	/* Ldsym version of locals */
	Word		ifl_locscnt;	/* no. of local symbols to process */
	Word		ifl_symscnt;	/* total no. of symbols to process */
	Is_desc **	ifl_isdesc;	/* isdesc[scn ndx] = Is_desc ptr */
};

struct is_desc {			/* input section descriptor */
	Elf_Scn *	is_scn;		/* the elf section descriptor */
	CONST char *	is_name;	/* the section name */
	Shdr *		is_shdr;	/* The elf section header */
	Half		is_ndx;		/* section index */
	Ifl_desc *	is_file;	/* infile desc for this section */
	Os_desc *	is_osdesc;	/* new output section for this */
					/*	input section */
	Elf_Data *	is_indata;	/* input sections raw data */
	List		is_relisdesc;	/* reloc input section descriptors */
					/*	for this input section */
	Word		is_displ;	/* displacement w.r.t. to output */
					/*	sections */
	Word		is_offset;	/* offset of section in output file */
	Addr		is_vaddr;	/* relocated virtual address */
	Word		is_txtndx;	/* Index for section.  Used to decide */
					/*	where to insert section when */
					/* 	reordering sections */
};

/*
 * Map file and output file processing structures
 */
struct os_desc {			/* Output section descriptor */
	Elf_Scn *	os_scn;		/* the elf section descriptor */
	CONST char *	os_name;	/* the section name */
	Shdr *		os_shdr;	/* the elf section header */
	Word		os_szinrel;	/* the size of input relocations */
	Is_desc *	os_outrels;	/* the output relocation section */
	Word		os_szoutrel;	/* size of output relocation section */
	Word		os_szcopyrels;	/* size of output copy relocations */
	Word		os_ndxscnsym;	/* index in output symtab of section */
					/*	symbol for this section */
	List		os_isdescs;	/* list of input sections in output */
	Elf_Data *	os_outdata;	/* output sections raw data */
};

struct sg_desc {			/* output segment descriptor */
	Phdr		sg_phdr;	/* segment header for output file */
	CONST char *	sg_name;	/* segment name */
	Word		sg_length;	/* maximum segment length; if 0 */
					/*	segment is not specified */
	List		sg_osdescs;	/* list of output section descriptors */
	unsigned long	sg_flags;	/* bits set TRUE when attributes are */
					/*	specified */
	Ldsym *		sg_sizesym;	/* size symbol for this segment */
	unsigned	sg_order:1;	/* Has ordering been turned on for */
					/* this segment. i.e. ?[O] - Mapfiles */
};

struct ent_crit {			/* input section entrance criteria */
	List		ec_files;	/* files from which to accept */
					/*	sections */
	CONST char *	ec_name;	/* name to match (NULL if none) */
	Word		ec_type;	/* section type */
	Half		ec_attrmask;	/* section attribute mask (AWX) */
	Half		ec_attrbits;	/* sections attribute bits */
	Sg_desc *	ec_segment;	/* output segment to enter if matched */
	Word		ec_ndx;		/* index to determine where section */
					/*	meeting this criteria should */
					/*	inserted. Used for reordering */
					/*	of sections. */
	Boolean		ec_used;	/* has entrance criteria been met? */
};

struct ldsym {				/* Symbol table node */
	Sym *		ls_sym;		/* pointer to symbol table entry */
	CONST char *	ls_name;	/* actual symbol name, keep a copy */
					/*	here for performance */
	Word		ls_hash;	/* the pure hash value of this symbol */
	Symref		ls_ref;		/* reference defintion of this symbol */
	List 		ls_rfiles;	/* files where symbol is referenced */
	List 		ls_dfiles;	/* files where symbol is defined */
	Ifl_desc *	ls_file;	/* file where symbol is taken */
	Is_desc *	ls_scn;		/* input section of symbol definition */
	Word		ls_outndx;	/* index in output symbol table */
	Word		ls_GOTndx;	/* index into GOT for this symbol */
	Word		ls_PLTndx;	/* index into PLT for this symbol */
	Word		ls_PLTGOTndx;	/* index of GOT entry for PLT */
					/*	indirection */
	Boolean		ls_COPYalloc;	/* copy reloc entry been allocated? */
	Boolean		ls_PLTdone;	/* plt entry created for this symbol */
	Boolean		ls_GOTdone;	/* got entry created for this symbol */
	Boolean		ls_COPYdone;	/* copy reloc entry created for this */
					/*	symbol */
	Word		ls_GLOBndx;	/* GLOB index for which this is a */
					/* WEAK alias */
};

/*
 * Structure to manage the sodepended list.
 */
struct	sfl_desc {
	CONST char *	sfl_soname;	/* DT_SONAME or library basename */
	char *		sfl_rpath;	/* library search path DT_RPATH */
	CONST char *	sfl_rfile;	/* referencing file for diagnostics */
};

/*
 * Structure to manage archive member caching.
 */
typedef struct ar_desc {
	const char *	ar_name;	/* archive file name */
	Elf *		ar_elf;		/* elf descriptor for the archive */
	Elf_Arsym *	ar_start;	/* archive symbol table start */
	List		ar_members;	/* members that have been extracted */
} Ar_desc;				/*	partially processed. */


typedef struct ar_mem {
	size_t		am_offset;	/* ar_off of this member */
	Elf *		am_elf;		/* elf descriptor for this member */
	char *		am_path;	/* path (ie. lib(foo.o)) */
	Sym *		am_syms;	/* start of global symbols */
	char *		am_strs;	/* associated string table start */
	int		am_symn;	/* no. of global symbols */
	Half		am_flags;	/* used for freeing unneeded members */
} Ar_mem;

#define	FLG_ARINITIAL	0x01		/* initial elf processing done */
#define	FLG_ARTENTCHK	0x02		/* tentative checking carried out */
#define	FLG_AREXTRACT	0x04		/* member has been extracted */


/*
 * Global Variables
 */

/*
 * command line flags
 */
extern Boolean
	aflag,			/* Make the output executable */
	bflag,			/* Special handling for PIC reloc */
	dmode,			/* Default to dynamic mode */
	mflag,			/* Generate a memory map */
	iflag,			/* ignore LD_LIBRARY_PATH setting */
	rflag,			/* Retain relocation */
	sflag,			/* Strip output debugging information */
	tflag,			/* No warnings about multiple defs */
	zdflag,			/* Fatal error on undefined symbols */
	znflag,			/* Undefined symbols allowed */
	ztflag,			/* Error on text reloc */
	Gflag,			/* Shared object */
	Bflag_symbolic,		/* -B Symbolic seen */
	Bflag_dynamic;		/* Type of lib {.a, .so} to search for */
				/* (TRUE = dynamic, FALSE = static) */

extern Setstate		Qflag;		/* Add version stamp */
extern Word		bss_align;	/* Maximum alignments of tentatives */
extern Word		ehdr_flags;	/* flags for the a.out elf header */
extern Addr		firstseg_origin; /* start addr of first loadable seg */
extern List		Ifl_list;	/* list of infile descriptors */
extern List		Ar_list;	/* list of archive descriptors */
extern List		libdir_list;	/* list of dirs to search through */
extern List		seg_list;	/* list of segments */
extern List		ecrit_list;	/* list of entrance criteria */
extern Word		sizePHDR;	/* Size of the output file PHDR */
extern List		sodepended_list; /* list of .so's depended upon by */
					/*	other .os's */
extern List		soneeded_list;	/* list of .so names needed */
extern List *		Ldsym_bkt;	/* internal symbol (globals) table */
extern Boolean		textrel;	/* relocations against allocatable */
					/*	non-writable output sections */
					/*	= TRUE */

extern CONST char *	Nullstr;
extern CONST char *	Sgs;
extern CONST char *	Sgu_pkg;
extern CONST char *	Sgu_rel;

extern CONST char *	Errmsg_file;
extern CONST char *	Errmsg_ufte;
extern CONST char *	Errmsg_eahd;
extern CONST char *	Errmsg_ebgn;
extern CONST char *	Errmsg_efsz;
extern CONST char *	Errmsg_egdt;
extern CONST char *	Errmsg_egeh;
extern CONST char *	Errmsg_egsc;
extern CONST char *	Errmsg_egsh;
extern CONST char *	Errmsg_endt;
extern CONST char *	Errmsg_eneh;
extern CONST char *	Errmsg_enph;
extern CONST char *	Errmsg_ensc;
extern CONST char *	Errmsg_estr;
extern CONST char *	Errmsg_eupd;
extern CONST char *	Errmsg_exsc;

extern CONST char *	Dyn_sym;
extern CONST char *	Dyn_usym;
extern CONST char *	Edata_sym;
extern CONST char *	Edata_usym;
extern CONST char *	End_sym;
extern CONST char *	End_usym;
extern CONST char *	Etext_sym;
extern CONST char *	Etext_usym;
extern CONST char *	Fini_sym;
extern CONST char *	Got_sym;
extern CONST char *	Got_usym;
extern CONST char *	Init_sym;
extern CONST char *	Libv_sym;

/*
 * Function Declarations
 */
PROTO(void	add_libdir,		(CONST char *));
PROTO(void	allocate_got,		(void));
PROTO(void	build_odynsym,		(Ofl_desc * ofl));
PROTO(void	build_ophdr,		(Ofl_desc * ofl));
PROTO(void	build_osymtab,		(Ofl_desc * ofl));
PROTO(void	build_odynamic,		(Ofl_desc * ofl));
PROTO(void	dbg_setup,		(CONST char *));
PROTO(void	check_ent_crit,		(void));
PROTO(void	check_flags,		(Ofl_desc *, int));
PROTO(void	count_relentries,	(Ofl_desc *));
PROTO(void	ecrit_setup,		(void));
PROTO(void	fillin_gotplt,		(Ofl_desc *));
PROTO(Error	find_library,		(CONST char *, Ofl_desc *));
PROTO(void	handle_browser_section, (Ofl_desc *));
PROTO(void	init_signals,		(Ofl_desc *));
PROTO(void	lderror,		(Error, CONST char *, ...));
PROTO(void	ldmap_out,		(void));
PROTO(void	lib_setup,		(Ofl_desc *));
PROTO(void	list_append,		(List *, CONST void *));
PROTO(Listnode *list_insert,		(Listnode *, CONST void *));
PROTO(Listnode *list_prepend,		(List *, CONST void *));
PROTO(Listnode *list_where,		(List *, Word));
PROTO(void	make_bss,		(Ofl_desc *));
PROTO(void	make_comment,		(Ofl_desc *));
PROTO(void	make_dynamic,		(Ofl_desc *));
PROTO(void	make_dynstr,		(Ofl_desc *));
PROTO(void	make_dynsym,		(Ofl_desc *));
PROTO(void	make_got,		(Ofl_desc *));
PROTO(void	make_hash,		(Ofl_desc *));
PROTO(void	make_interp,		(Ofl_desc *));
PROTO(void	make_plt,		(Ofl_desc *));
PROTO(void	make_shstrtab,		(Ofl_desc *));
PROTO(void	make_strtab,		(Ofl_desc *));
PROTO(void	make_symtab,		(Ofl_desc *));
PROTO(void	map_parse,		(CONST char *));
PROTO(void *	mycalloc,		(unsigned int));
PROTO(void *	mymalloc,		(unsigned int));
PROTO(void *	new_calloc,		(unsigned int));
PROTO(void	open_outfile,		(Ofl_desc *));
PROTO(void	place_section,		(Ofl_desc *, Is_desc *));
PROTO(void	prepend_argv,		(char *, int *, char ***));
PROTO(Error	process_archive,	(CONST char *, int, Elf *,
						Ofl_desc *));
PROTO(Error	finish_libs,		(Ofl_desc *));
PROTO(void	process_flags,		(Ofl_desc *, int, char **));
PROTO(Error	process_files,		(Ofl_desc *, int, char **));
PROTO(Error	process_ifl,		(CONST char *, CONST char *, int,
						Elf *, int, Ofl_desc *));
PROTO(void	rebuild_stab_table,	(Ofl_desc *));
PROTO(void	reloc_process,		(Ofl_desc *));
PROTO(void	reloc_count,		(Ofl_desc *, Is_desc *, Is_desc *,
						Os_desc *));
PROTO(void	reloc_remain_entry,	(CONST char *, Word, CONST char*));
PROTO(void	reloc_sec,		(Ofl_desc *, Is_desc *, Is_desc *,
						Os_desc *));
PROTO(void	remap_outfile,		(Ofl_desc *));
PROTO(void	update_outfile,		(Ofl_desc *));
PROTO(void	sym_add_usym,		(CONST char *));
PROTO(Ldsym *	sym_add_specsym,	(CONST char *, CONST char *));
PROTO(Ldsym *	sym_enter,		(CONST char *, Sym *, Ifl_desc *));
PROTO(Ldsym *	sym_find,		(CONST char *, unsigned long));
PROTO(Error	sym_process,		(Is_desc *, Ifl_desc *));
PROTO(Error	sym_resolve,		(Ldsym *, Sym *, Ifl_desc *,
						CONST char *, int));
PROTO(void	sym_update,		(Ofl_desc *));
PROTO(void	sym_validate,		(Ofl_desc *));
PROTO(void	update_index_section,	(void));

PROTO(CONST char * conv_info_bind_str,	(unsigned char));
PROTO(CONST char * conv_info_type_str,	(unsigned char));
PROTO(CONST char * conv_sectyp_str,	(unsigned int));
PROTO(CONST char * conv_shndx_str,	(Half));
PROTO(CONST char * conv_rel_type_str,	(Word));

#endif
