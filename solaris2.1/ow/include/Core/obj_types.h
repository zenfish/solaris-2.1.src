/*
 * @(#)obj_types.h 24.9 91/11/28 SMI
 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _obj_types_h
#define _obj_types_h

/*
 * Definitions for server object types.  
 *
 * ***** Read *all* comments before making any changes to this file. *****
 *
 * If this list is changed, it is the responsibility of the programmer to:
 *
 *  1)  read *all* comments in this file before adding/deleting entries;
 *
 *  2)  change the constants defined at the end of this file, if necessary;
 *
 *  3)  update *all* server accounting processing to deal with the change: 
 *		reffinder
 *		objectdump (for allocated types)
 *		decode_object()
 *		REF_TRACE code in Core
 *		'type' operator (in PostScript.c initialization)
 *		etc.;
 *
 *  4)  send mail to the doc alias with information about the change: type
 *	name; added/deleted; if added, its use, etc.; other server/processing
 *	changes;
 *
 *  5)  update the comments in this file as appropriate;
 *
 *  6)  understand that changes to this list may necessitate a rebuild of all
 *	fonts, in addition to a server recompile, and schedule check-ins as
 *	appropriate.
 *
 * Object type list.  
 *	The order of this list is important.  New types must be added
 *	taking into account the following:
 *
 *	null_type must be the first entry in the list.
 *
 *	the numeric types must immediately follow "null_type" because
 *	    of assumptions in the numeric coercion macros and functions.
 *
 *	type >= REFCOUNTED_TYPE && type < BOUNDING_TYPE: 
 *	    Type is a valid refcounted type (and therefore has an
 *	    entity structure at the root of its data structure).
 *
 *	name_type < type > process_type: 
 *	    Type is represented by a corpus data structure.
 *
 *	access attribute information has been encoded into that array,
 *	    packedarray, file, and string types => 4 access-mode types
 *	    for each one. The group of access encoded types MUST stay
 *	    together, MUST stay in the same order and MUST start in a 
 *	    position that is a multiple of 4.
 *
 *	maximum_type must be the last entry in the list.
 */


#define first_encoded_type array_type
#define last_encoded_type  string_noaccess_type

/* use "CaseArrayType:" etc for "case array_type:" in switch statements */
#define CaseArrayType          \
        case array_type:                \
        case array_readonly_type:       \
        case array_executeonly_type:    \
        case array_noaccess_type

#define CasePackedarrayType                    \
        case packedarray_type:                  \
        case packedarray_readonly_type:         \
        case packedarray_executeonly_type:      \
        case packedarray_noaccess_type

#define CaseFileType                   \
        case file_type:                 \
        case file_readonly_type:        \
        case file_executeonly_type:     \
        case file_noaccess_type

#define CaseStringType         \
        case string_type:               \
        case string_readonly_type:      \
        case string_executeonly_type:   \
        case string_noaccess_type

enum type {

    null_type,			/* object not refcounted */
    integer_type,		/* WARNING:  The numeric coercion functions */
    f_i_x_e_d_type,		/*	     assume that the numeric types  */
    real_type,			/*	     immediately follow null_type.  */
    boolean_type,
    color_type,
    save_type,
    magic_variable_type,
    marker_type,
    fontid_type,
    operator_type,
    obptr_type,
    name_type,

    monitor_type		/* nucleus level - CORPUS */,
    opaque_type,
    shape_type,
    array_type, 			/* Start of access encoded types */
    array_readonly_type,		/* WARNING: Do not insert or delete  */
    array_executeonly_type,		/* in or before encoded type section */
    array_noaccess_type,		/* of table unless you know EXACTLY  */
    packedarray_type,			/* what you are doing!		     */
    packedarray_readonly_type,
    packedarray_executeonly_type,
    packedarray_noaccess_type,
    file_type,
    file_readonly_type,
    file_executeonly_type,
    file_noaccess_type,
    string_type,
    string_readonly_type,
    string_executeonly_type,
    string_noaccess_type, 		/* End of access encoded types */
    environ_type,
    event_type,
    dictionary_type,
    vm_type,

    process_type,		/* nucleus level - non-CORPUS */
    x_interest_type,
    visual_type,
    colormap_type,		

    orphan_canvas_type,		/* multi-level */
    xn_canvas_type,
    cs_gc_type,
    x_gc_type,

    cursor_type,		/* cscript level; used/ref'ed elsewhere */
    psfont_type,
    cs_color_cube_type,

    cs_font_type,		/* cscript only; not used/ref'ed elsewhere */
    cs_fontfamily_type,
    cs_transfers_type,
    cs_halftone_type,

    maximum_type

};

/*
 * Constants used in comparisons to determine:
 *	whether an object has an entity at its root (ENTITY_TYPE)
 *	whether an object is a refcounted type (REFCOUNTED_TYPE)
 *	whether an object is a legal type (less than maximum) (BOUNDING_TYPE)
 *
 * **************************************************************************
 * NOTE: Since the definitions are entries from the enum list above, they
 * 	 may require changing when a new type is added to the list.
 * **************************************************************************
 */

#define ENTITY_TYPE		monitor_type
#define REFCOUNTED_TYPE		monitor_type
#define BOUNDING_TYPE		maximum_type
#define NUMERIC_TYPE_MASK	3		/* == int | f_i_x_e_d | real */

#endif 	/* _obj_types_h */

