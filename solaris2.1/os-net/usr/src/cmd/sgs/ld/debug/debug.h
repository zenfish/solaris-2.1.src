/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)debug.h	1.4	92/07/14 SMI"

/*
 * ld debugging.
 *
 * ld(1) now carries out all diagnostic debugging calls via dlopen'ing
 * this library, liblddbg.so.1.  Thus debugging is always enabled, and
 * calls are made through the DBG_call() entry point.  Internal routines
 * which have knowledge of ld(1) structures are named _Dbg_*() and are
 * called via the DBG_call() jump table mechanism.  Lower level routines
 * that provide generic ELF structure interpretation are named Elf_*().
 * These routines are also used by the elfdump utility (which uses the
 * local symbolic link liblddbg.so for building).
 */

#ifndef		DEBUG_DOT_H
#define		DEBUG_DOT_H

/*
 * Define our library name and setup entry poin.
 */

#define	DBG_LIBPATH	"liblddbg.so.1"
#define	DBG_SETUP	"Dbg_setup"

/*
 * Define an index into the Dbg_funcs[] array.  This is the value used by
 * the callers to select the debugging function call.
 */
typedef enum	{
	DBG_ARGS_1,	DBG_ARGS_2,
	DBG_ECR_1,
	DBG_ELF_1,	DBG_ELF_2,	DBG_ELF_3,
	DBG_LIBS_1,	DBG_LIBS_2,	DBG_LIBS_3,	DBG_LIBS_4,
	DBG_LIBS_5,	DBG_LIBS_6,
	DBG_MAP_1,	DBG_MAP_2,	DBG_MAP_3,	DBG_MAP_4,
	DBG_MAP_5,	DBG_MAP_6,	DBG_MAP_7,	DBG_MAP_8,
	DBG_OBJ_1,	DBG_OBJ_2,
	DBG_REL_1,	DBG_REL_2,	DBG_REL_3,	DBG_REL_4,
	DBG_REL_5,	DBG_REL_6,
	DBG_SEC_1,	DBG_SEC_2,	DBG_SEC_3,
	DBG_SEG_1,	DBG_SEG_2,	DBG_SEG_3,	DBG_SEG_4,
	DBG_SEG_5,
	DBG_SYMS_1,	DBG_SYMS_2,	DBG_SYMS_3,	DBG_SYMS_4,
	DBG_SYMS_5,	DBG_SYMS_6,	DBG_SYMS_7,	DBG_SYMS_8,
	DBG_SYMS_9,	DBG_SYMS_10,	DBG_SYMS_11,	DBG_SYMS_12,
	DBG_SYMS_13,	DBG_SYMS_14,	DBG_SYMS_15,	DBG_SYMS_16,
	DBG_SYMS_17,	DBG_SYMS_18,	DBG_SYMS_19,
	DBG_UTIL_1,	DBG_UTIL_2,	DBG_UTIL_3,	DBG_UTIL_4,
	DBG_UTIL_5,	DBG_UTIL_6,
	DBG_NUM
} DBG_ndx;

/*
 * Expand all debug calls into the appropriate mask test and function
 * call.
 */
extern int	dbg_mask;
#ifdef	__STDC__
extern void  (* dbg_call)(DBG_ndx, ...);
#endif

#ifdef	DEBUG
#define	DBG_CALL(args)	if (dbg_mask) { \
				dbg_call args; \
			}
#else
#define	DBG_CALL(args)
#endif

#endif
