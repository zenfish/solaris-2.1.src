/*      @(#)mmgetopt.h 1.10 89/08/23 Copyright 1988 Sun Microsystems	*/

#ifndef _nmw_mmgetopt_h
#define _nmw_mmgetopt_h

#include "c_varieties.h"

/*
 * This header file defines the items necessary for the mm_getopt()
 * command-line parsing routines.
 */

#include <stdio.h>

/*
 * Each command-line flag has an element in a MM_OPTION structure.
 * The fields are as follows:
 *	flag - a C-string pointing to the flag ("-foo")
 *	arguments - a C-string pointing to an arguments description.
 *		Each of the arguments for the flag should be described
 *		with a short word or words which may be printed to the
 *		user as part of the usage line.  If there is more than
 *		one argument to a flag, the arguments should be separated
 *		by colons (e.g.  "one arg" or "first:second" or "red:green:blue"
 *	retval - the integer that should be returned when the associated
 *		flag has been recognized and there are the correct number
 *		of arguments present.
 *	helpline - a line to be printed as part of the "usage" message.
 */
typedef struct {
	char	*flag;
	char	*arguments;
	int	retval;
	char	*helpline;
} MM_OPTION;

/*
 * External variables accessable to the programmer:
 *
 *	mm_optind - the index in argv of the flag
 *	mm_argind - the index in argv of the first argument for the flag
 *	mm_errfp - the FILE on which error messages should be printed.
 *		If set to NULL, no error messages are printed when illegal
 *		flags are found.
 */
extern int mm_optind;
extern int mm_argind;
extern FILE *mm_errfp;

#define MM_GETOPTS_DONE		-1
#define MM_GETOPTS_ERROR	-2
#define MM_GETOPTS_NARGS	-3

EXTERN_FUNCTION( int mm_getopt,	(int argc, char **argv,
					MM_OPTION cmd_line_args[]));
EXTERN_FUNCTION( void mm_getopt_skip_item,	(_VOID_));
EXTERN_FUNCTION( void mm_usage,		(FILE *fp, char *prog,
				MM_OPTION cmd_line_args[], char *trailer));
#endif /* ! _nmw_mmgetopt_h */
