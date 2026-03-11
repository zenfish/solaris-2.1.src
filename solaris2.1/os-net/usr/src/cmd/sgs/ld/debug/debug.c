/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)debug.c	1.5	92/07/14 SMI"

/* LINTLIBRARY */

#include	<stdio.h>
#include	<string.h>
#include	<stdarg.h>
#include	<stdlib.h>
#include	"globals.h"
#include	"debug.h"
#include	"_debug.h"

int		_Dbg_mask;
static	int	_Dbg_count = 0;

const char *	Nullstr =	"(null)";	/* diagnositic `null' string */

/*
 * Debugging initialization and processing.  The options structure defines
 * a set of command line options that can accompany the -D flag.  For each
 * option a bit mask is specified that describes that option.
 */
static DBG_options _Dbg_options[] = {
	{"all",		DBG_ALL},
	{"args",	DBG_ARGS},
	{"detail",	DBG_DETAIL},
	{"ecrit",	DBG_ECRIT},
	{"elf",		DBG_ELF},
	{"help",	DBG_HELP},
	{"libs",	DBG_LIBS},
	{"malloc",	DBG_MALLOC},
	{"map",		DBG_MAP},
	{"objects",	DBG_OBJECTS},
	{"reloc",	DBG_RELOC},
	{"sections",	DBG_SECTIONS},
	{"segments",	DBG_SEGMENTS},
	{"symbols",	DBG_SYMBOLS},
	{NULL,		NULL},
};

/*
 * The functions structure defines all the externally accessible functions
 * available, and the bit mask that must be set to activate them.  Each
 * function must be associated with the approriate DBG_ndx enumeration.
 */
static DBG_functions _Dbg_functions[DBG_NUM] = {
	{_Dbg_args_1,	DBG_ARGS},
	{_Dbg_args_2,	DBG_ARGS},
	{_Dbg_ecr_1,	DBG_ECRIT},
	{_Dbg_elf_1,	DBG_ELF},
	{_Dbg_elf_2,	DBG_ELF},
	{_Dbg_elf_3,	DBG_ELF},
	{_Dbg_libs_1,	DBG_DETAIL | DBG_LIBS},
	{_Dbg_libs_2,	DBG_DETAIL | DBG_LIBS},
	{_Dbg_libs_3,	DBG_LIBS},
	{_Dbg_libs_4,	DBG_LIBS},
	{_Dbg_libs_5,	DBG_LIBS},
	{_Dbg_libs_6,	DBG_LIBS},
	{_Dbg_map_1,	DBG_MAP},
	{_Dbg_map_2,	DBG_DETAIL | DBG_MAP},
	{_Dbg_map_3,	DBG_DETAIL | DBG_MAP},
	{_Dbg_map_4,	DBG_MAP},
	{_Dbg_map_5,	DBG_MAP},
	{_Dbg_map_6,	DBG_MAP},
	{_Dbg_map_7,	DBG_MAP},
	{_Dbg_map_8,	DBG_MAP},
	{_Dbg_obj_1,	DBG_OBJECTS},
	{_Dbg_obj_2,	DBG_OBJECTS},
	{_Dbg_rel_1,	DBG_RELOC},
	{_Dbg_rel_2,	DBG_RELOC},
	{_Dbg_rel_3,	DBG_DETAIL | DBG_RELOC},
	{_Dbg_rel_4,	DBG_DETAIL | DBG_RELOC | DBG_SYMBOLS},
	{_Dbg_rel_5,	DBG_DETAIL | DBG_RELOC},
	{_Dbg_rel_6,	DBG_DETAIL | DBG_RELOC},
	{_Dbg_sec_1,	DBG_SECTIONS},
	{_Dbg_sec_2,	DBG_SECTIONS},
	{_Dbg_sec_3,	DBG_SECTIONS},
	{_Dbg_seg_1,	DBG_SEGMENTS},
	{_Dbg_seg_2,	DBG_SEGMENTS},
	{_Dbg_seg_3,	DBG_SEGMENTS},
	{_Dbg_seg_4,	DBG_SEGMENTS},
	{_Dbg_seg_5,	DBG_DETAIL | DBG_SEGMENTS},
	{_Dbg_syms_1,	DBG_SYMBOLS},
	{_Dbg_syms_2,	DBG_SYMBOLS},
	{_Dbg_syms_3,	DBG_SYMBOLS},
	{_Dbg_syms_4,	DBG_SYMBOLS},
	{_Dbg_syms_5,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_6,	DBG_SYMBOLS},
	{_Dbg_syms_7,	DBG_SYMBOLS},
	{_Dbg_syms_8,	DBG_SYMBOLS},
	{_Dbg_syms_9,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_10,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_11,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_12,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_13,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_14,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_15,	DBG_SYMBOLS},
	{_Dbg_syms_16,	DBG_SYMBOLS},
	{_Dbg_syms_17,	DBG_SYMBOLS},
	{_Dbg_syms_18,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_syms_19,	DBG_DETAIL | DBG_SYMBOLS},
	{_Dbg_util_1,	DBG_SYMBOLS},
	{_Dbg_util_2,	DBG_MALLOC},
	{_Dbg_util_3,	DBG_MALLOC},
	{_Dbg_util_4,	DBG_MALLOC},
	{_Dbg_util_5,	DBG_DETAIL | DBG_MALLOC},
	{_Dbg_util_6,	DBG_DETAIL | DBG_MALLOC}
};

static const char *
	Errmsg_urdf = "warning: unrecognized debug flag `%s'";

/*
 * Provide a debugging usage message
 */
static void
_Dbg_usage()
{
	Dbg_print("args\t display input argument processing");
	Dbg_print("detail\t provide more information in conjunction with "
		"other options");
	Dbg_print("ecrit\t display entrance criteria");
	Dbg_print("elf\t display elf structures");
	Dbg_print("help\t display this help message");
	Dbg_print("libs\t display library search paths; detail flag shows "
		"actual\n\t\t library lookup (-l) processing");
	Dbg_print("malloc\t display memory allocations");
	Dbg_print("map\t display map file processing");
	Dbg_print("objects\t display input object processing "
		"(files and libraries)");
	Dbg_print("reloc\t display relocation processing");
	Dbg_print("sections  display input section processing");
	Dbg_print("segments  display available output segments and "
		"address/offset\n"
		"\t\t processing; detail flag shows associated sections");
	Dbg_print("symbols\t display symbol table processing;\n"
		"\t\t detail flag shows resolution and linker table addition");
}

/* VARARGS1 */
void
Dbg_call(DBG_ndx ndx, ...)
{
	DBG_funcs	dbg_funcs;
	int		dbg_mask;
	va_list		ap;

	va_start(ap, ndx);
	dbg_funcs = &_Dbg_functions[ndx];
	dbg_mask = dbg_funcs->f_mask;

	if (_Dbg_mask & dbg_mask & DBG_OMASK) {
		if ((dbg_mask & DBG_AMASK) && !(_Dbg_mask & DBG_AMASK))
			return;
		(dbg_funcs->f_func)(ap);
	}
}

/*
 * Define the debugging bits array.  Each option can be switched on by
 * specifying the option name on the command line, i.e., -Dargs,objects...
 */
void
Dbg_setup(const char * dbgstr, int * mask, void	(** call)(DBG_ndx, ...))
{
	char *		dbgname;	/* Temporary buffer in which to */
					/* perform strtok() operations. */
	DBG_opts 	opts;		/* Ptr to cycle thru _Dbg_options[]. */

	dbgname = (char *)malloc(strlen(dbgstr) + 1);
	(void) strcpy(dbgname, dbgstr);

	/*
	 * The option should be of the form "-Dopt,opt,opt,...".  Separate the
	 * pieces and build up the appropriate mask, unrecognized options are
	 * flagged.
	 */
	if ((dbgname = strtok(dbgname, ",")) != NULL) {
		Boolean		found, set;
		do {
			found = FALSE;
			set = TRUE;
			if (dbgname[0] == '!') {
				set = FALSE;
				dbgname++;
			}
			for (opts = _Dbg_options; opts->o_name != NULL;
				opts++) {
				if (strcmp(dbgname, opts->o_name) == SAME) {
					if (set == TRUE)
						_Dbg_mask |= opts->o_mask;
					else
						_Dbg_mask &= ~(opts->o_mask);
					found = TRUE;
					break;
				}
			}
			if (found == FALSE)
				Dbg_print(Errmsg_urdf, dbgname);
		} while ((dbgname = strtok(NULL, ",")) != NULL);
	}

	/*
	 * If the debug help option was specified dump a usage message.
	 */
	if ((_Dbg_mask & DBG_HELP) && !_Dbg_count)
		_Dbg_usage();

	_Dbg_count++;

	*mask = _Dbg_mask;
	*call = Dbg_call;
}

/*
 * Define a centralized print routine that may be overriden by the user if
 * necessary.
 */
void
Dbg_print(const char * format, ...)
{
	va_list		ap;

	(void) fputs("debug: ", stderr);
	va_start(ap, format);
	(void) vfprintf(stderr, format, ap);
	(void) fprintf(stderr, "\n");
}
