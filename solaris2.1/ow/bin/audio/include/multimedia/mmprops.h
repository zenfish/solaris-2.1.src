/* @(#)mmprops.h 2.12 89/08/23 Copyright 1988 Sun Microsystems	 */

#ifndef _nmw_mmprops_h
#define _nmw_mmprops_h

#include "c_varieties.h"

/*
 * Property Attributes:
 *
 *	MM_PROP_LIST - the property has a list value rather than
 *		a simple value.
 *
 *	MM_PROP_REF - the property value is the name of a file
 *		that is referenced.
 *
 *	MM_PROP_FILE - the property value is the name of a file
 *		from which shared properties should be read.
 *
 *	MM_PROP_NOCOPY - the property (whether list or simple)
 *		should not be copied unless it is understood by
 *		the program.  mm_prop_copy will use the callback
 *		mechanism to query the program to decide on whether
 *		the property will be copied or not.
 *
 *	MM_PROP_NOWRITE - the property should not be written to
 *		disk.
 */
#define MM_PROP_LIST	 (01)
#define MM_PROP_REF	 (02)
#define MM_PROP_FILE	 (04)
#define MM_PROP_NOCOPY	(010)
#define MM_PROP_NOWRITE	(020)

/*
 * Special property values
 *
 *	mm_prop_get_value will return MM_PROP_VALUE if the property
 *		had a simple value.
 *
 *
 *	mm_prop_create may take the special value MM_PROP_CREATE_LIST
 *		to specify that the following items should be made
 *		into a property list and substituted for the
 *		MM_PROP_CREATE_LIST.
 */
#define MM_PROP_VALUE		(0)
#define MM_PROP_CREATE_LIST	(2)

/*
 * A public "handle" for properties.
 *
 * By defining Mm_property as a dummy struct, lint will do the appropriate
 * kinds of type checking, without having to publish the actual structure
 * definition.
 */
typedef struct {int dummy;} *Mm_property;

/*
 * The property routines
 */
/* XXX - conditionally include varargs because it doesn't have header guards */
#ifndef va_start
#include <varargs.h>
#endif
EXTERN_FUNCTION ( void 	mm_prop_print,	(FILE *, char *, char *, Mm_property *));
EXTERN_FUNCTION ( void 	mm_prop_print_list,	(FILE *, char *, char *,
							Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_create_from_program_info,	(Mm_property *,
				int, char **, char **));
EXTERN_FUNCTION ( int 	mm_prop_create,	(va_tdcl(Mm_property **)));
EXTERN_FUNCTION ( int 	mm_prop_copy,	(Mm_property *, int (*)(Mm_property *),
						Mm_property **));
EXTERN_FUNCTION ( int 	mm_prop_copy_list,	(Mm_property *, int (*)(Mm_property *),
						Mm_property **));
EXTERN_FUNCTION ( int 	mm_prop_copy_accept_all,	(Mm_property *));
EXTERN_FUNCTION ( Mm_property *mm_prop_remove,	(Mm_property *));
EXTERN_FUNCTION ( void 	mm_prop_free_list,	(Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_get_value,	(Mm_property *, char **));
EXTERN_FUNCTION ( int 	mm_prop_set_value,	(va_tdcl(Mm_property *)));
EXTERN_FUNCTION ( int 	mm_prop_set_attributes,	(Mm_property *, unsigned));
EXTERN_FUNCTION ( int 	mm_prop_get_attributes,	(Mm_property *, unsigned *));
EXTERN_FUNCTION ( int 	mm_prop_isvalid,	(Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_islist,	(Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_get_name,	(Mm_property *, char **));
EXTERN_FUNCTION ( int 	mm_prop_get_dblvalue,	(Mm_property *, double *));
EXTERN_FUNCTION ( int 	mm_prop_set_dblvalue,	(Mm_property *, double));
EXTERN_FUNCTION ( int 	mm_prop_get_timevalue,	(Mm_property *, double *));
EXTERN_FUNCTION ( int 	mm_prop_set_timevalue,	(Mm_property *, double));
EXTERN_FUNCTION ( int 	mm_prop_get_longvalue,	(Mm_property *, long *));
EXTERN_FUNCTION ( int 	mm_prop_set_longvalue,	(Mm_property *, long));
EXTERN_FUNCTION ( double 	mm_str_to_timeval,	(char *));
EXTERN_FUNCTION ( void 	mm_timeval_to_str,	(double, char *));

EXTERN_FUNCTION ( Mm_property *mm_prop_next,	(Mm_property *));
EXTERN_FUNCTION ( Mm_property *mm_prop_previous,	(Mm_property *));
EXTERN_FUNCTION ( Mm_property *mm_prop_parent,	(Mm_property *));
EXTERN_FUNCTION ( Mm_property *mm_prop_child,	(Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_insert,	(Mm_property *, Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_append,	(Mm_property *, Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_cut,	(Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_extract,	(Mm_property *));
EXTERN_FUNCTION ( Mm_property *mm_prop_get_proplist,	(MM_FILE *));
EXTERN_FUNCTION ( int 	mm_prop_set_proplist,	(MM_FILE *, Mm_property *));
EXTERN_FUNCTION ( int 	mm_prop_insert_proplist,	(MM_FILE *, Mm_property *));
EXTERN_FUNCTION ( Mm_property *mm_prop_find_in_list,	(Mm_property *, char *));
EXTERN_FUNCTION ( Mm_property *mm_prop_find,	(Mm_property *, Mm_property **,
							va_tdcl(char *)));
EXTERN_FUNCTION ( Mm_property *mm_prop_find_match,	(Mm_property *, char *,
					Mm_property **, va_tdcl(char *)));

#endif /* ! _nmw_mmprops_h */
