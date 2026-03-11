/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)_debug.h	1.3	92/07/14 SMI"

#ifndef		_DEBUG_DOT_H
#define		_DEBUG_DOT_H

#include	<stdarg.h>
#include	<libelf.h>
#include	"machdep.h"
#include	"globals.h"


#define	DBG_ALL		0x7ffff
#define	DBG_OMASK	0x0ffff
#define	DBG_AMASK	0x70000

#define	DBG_DETAIL	0x10000

#define	DBG_ARGS	0x00001
#define	DBG_ECRIT	0x00002
#define	DBG_ELF		0x00004
#define	DBG_HELP	0x00008
#define	DBG_LIBS	0x00010
#define	DBG_MALLOC	0x00020
#define	DBG_MAP		0x00040
#define	DBG_OBJECTS	0x00080
#define	DBG_RELOC	0x00100
#define	DBG_SECTIONS	0x00200
#define	DBG_SEGMENTS	0x00400
#define	DBG_SYMBOLS	0x00800

/*
 * Define structures for debugging function and option information.
 */
typedef struct functions {
	void	(*	f_func)();	/* Function address (from dlsym) */
	int		f_mask;		/* Masks applicable to this function */
} DBG_functions, * DBG_funcs;

typedef	struct options {
	const char *	o_name;		/* command line argument name */
	int		o_mask;		/* associated bit mask for this name */
} DBG_options, * DBG_opts;

extern	int	_Dbg_mask;

/*
 * Internal interface routines.  These are ld(1) specific and called via
 * Dbg_call().
 */
extern	void		_Dbg_args_1(va_list);
extern	void		_Dbg_args_2(va_list);
extern	void		_Dbg_ecr_1(va_list);
extern	void		_Dbg_elf_1(va_list);
extern	void		_Dbg_elf_2(va_list);
extern	void		_Dbg_elf_3(va_list);
extern	void		_Dbg_libs_1(va_list);
extern	void		_Dbg_libs_2(va_list);
extern	void		_Dbg_libs_3(va_list);
extern	void		_Dbg_libs_4(va_list);
extern	void		_Dbg_libs_5(va_list);
extern	void		_Dbg_libs_6(va_list);
extern	void		_Dbg_map_1(va_list);
extern	void		_Dbg_map_2(va_list);
extern	void		_Dbg_map_3(va_list);
extern	void		_Dbg_map_4(va_list);
extern	void		_Dbg_map_5(va_list);
extern	void		_Dbg_map_6(va_list);
extern	void		_Dbg_map_7(va_list);
extern	void		_Dbg_map_8(va_list);
extern	void		_Dbg_obj_1(va_list);
extern	void		_Dbg_obj_2(va_list);
extern	void		_Dbg_rel_1(va_list);
extern	void		_Dbg_rel_2(va_list);
extern	void		_Dbg_rel_3(va_list);
extern	void		_Dbg_rel_4(va_list);
extern	void		_Dbg_rel_5(va_list);
extern	void		_Dbg_rel_6(va_list);
extern	void		_Dbg_sec_1(va_list);
extern	void		_Dbg_sec_2(va_list);
extern	void		_Dbg_sec_3(va_list);
extern	void		_Dbg_seg_1();
extern	void		_Dbg_seg_2(va_list);
extern	void		_Dbg_seg_3(va_list);
extern	void		_Dbg_seg_4(va_list);
extern	void		_Dbg_seg_5(va_list);
extern	void		_Dbg_syms_1(va_list);
extern	void		_Dbg_syms_2(va_list);
extern	void		_Dbg_syms_3(va_list);
extern	void		_Dbg_syms_4();
extern	void		_Dbg_syms_5(va_list);
extern	void		_Dbg_syms_6(va_list);
extern	void		_Dbg_syms_7(va_list);
extern	void		_Dbg_syms_8(va_list);
extern	void		_Dbg_syms_9();
extern	void		_Dbg_syms_10(va_list);
extern	void		_Dbg_syms_11();
extern	void		_Dbg_syms_12(va_list);
extern	void		_Dbg_syms_13(va_list);
extern	void		_Dbg_syms_14(va_list);
extern	void		_Dbg_syms_15(va_list);
extern	void		_Dbg_syms_16(va_list);
extern	void		_Dbg_syms_17(va_list);
extern	void		_Dbg_syms_18(va_list);
extern	void		_Dbg_syms_19(va_list);
extern	void		_Dbg_util_1();
extern	void		_Dbg_util_2(va_list);
extern	void		_Dbg_util_3(va_list);
extern	void		_Dbg_util_4(va_list);
extern	void		_Dbg_util_5(va_list);
extern	void		_Dbg_util_6(va_list);


extern	const char *	_conv_d_type_str(Elf_Type);
extern	const char *	_conv_deftag_str(Symref);
extern	const char *	_conv_dyntag_str(Elf32_Sword);
extern	const char *	_conv_eclass_str(Byte);
extern	const char *	_conv_edata_str(Byte);
extern	const char *	_conv_emach_str(Half);
extern	const char *	_conv_etype_str(Half);
extern	const char *	_conv_ever_str(Word);
extern	const char *	_conv_info_bind_str(unsigned char);
extern	const char *	_conv_info_type_str(unsigned char);
extern	const char *	_conv_phdrflg_str(unsigned int);
extern	const char *	_conv_phdrtyp_str(unsigned int);
extern	const char *	_conv_rel_type_str(Word);
extern	const char *	_conv_secflg_str(unsigned int);
extern	const char *	_conv_sectyp_str(unsigned int);
extern	const char *	_conv_segaflg_str(unsigned int);
extern	const char *	_conv_shndx_str(Half);


/*
 * External routines. These a not ld(1) specific and provide generic
 * routines for interpreting elf structures.
 */
extern	void		Dbg_print(const char *, ...);

extern	void		Elf_shdr_entry(Shdr *);
extern	void		Elf_ec_list_entry(Ent_crit *);
extern	void		Elf_is_desc_entry(Is_desc *, Boolean);
extern	void		Elf_os_desc_entry(Os_desc *, Boolean);
extern	void		Elf_os_desc_print(List *, Boolean);
extern	void		Elf_reloc_entry(const char *, const char *, Word,
				Word, const char *, const char *);
extern	void		Elf_sg_desc_entry(int, Sg_desc *);
extern	void		Elf_sym_table_entry(const char *, Sym *,
				const char *, const char *);
#endif
