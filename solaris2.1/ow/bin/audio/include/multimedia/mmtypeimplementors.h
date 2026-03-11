/*      @(#)mmtypeimplementors.h 1.7 89/08/23 Copyright 1988 Sun Microsystems	*/

#ifndef _nmw_mmtypeimplementors_h
#define _nmw_mmtypeimplementors_h

#include "c_varieties.h"

/*
 * This header file defines the structures used by type-implementors.
 * It does not hold any type-specific information, but, rather, it
 * contains items of use by all type implementors (and few, if any,
 * normal users of the Mm library).
 */

/* Define structures for mm_iskindof() routine */
struct mm_subtype {
	unsigned		minor_filetype;
	struct mm_subtype	*parent;
};

typedef struct {
	Mm_major_filetype	major_filetype;
	unsigned		num_minors;
	struct mm_subtype	*types;
} Mm_type_info;

EXTERN_FUNCTION ( int mm_is_kind_of,	(Mm_filetype, unsigned, Mm_type_info *));

#endif /* ! _nmw_mmtypeimplementors_h */
