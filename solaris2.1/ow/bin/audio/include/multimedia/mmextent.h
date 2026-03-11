/* @(#)mmextent.h 1.3 89/08/23 Copyright 1988 Sun Microsystems	 */

#ifndef _nmw_mm_extent_h
#define _nmw_mm_extent_h

/*
 * This header describes the structures for manipulating mmfile extents.
 */

/*
 * The basic extent descriptor is a slightly massaged in-core version
 * of the properties and headers of a file with pointers to its referenced
 * antecedents.
 * The theory is that this tree can be traversed by type-specific routines
 * that understand certain types of extents.
 */
typedef struct {
	MM_FILE		*fp;		/* mm file descriptor of current file */
	Mm_filetype	type;		/* major/minor type */
	Mm_property	*props;		/* property list */
	struct mm_extent *ext;		/* ptr to linked list of extents */
} Mm_extlist;

typedef struct mm_extent {
	struct mm_extent *next;		/* next pointer */
	struct mm_extent *prev;		/* previous pointer */
	Mm_property	*extprop;	/* property containing reference */
	Mm_extlist	*file;		/* extent list for referenced file */
} Mm_extent;

#include "mmerrno.h"
EXTERN_FUNCTION ( int 	mm_build_extentlist,	(MM_FILE *, char *, Mm_extlist **,
							Mm_user_err_func));
EXTERN_FUNCTION ( void 	mm_free_extentlist,	(Mm_extlist *));

#endif /*!_nmw_mm_extent_h*/
