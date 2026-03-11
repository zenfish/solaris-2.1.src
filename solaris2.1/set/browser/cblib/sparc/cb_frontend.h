/* LINTLIBRARY */
#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif

#ident SW_HDR_IDENT(cb_frontend.h 1.14 92/03/02)

/*
 *	Copyright (c) 1989-1992 Sun Microsystems, Inc.  All Rights Reserved.
 *	Sun considers its source code as an unpublished, proprietary
 *	trade secret, and it is available only under strict license
 *	provisions.  This copyright notice is placed here only to protect
 *	Sun in the event the source is deemed a published work.  Dissassembly,
 *	decompilation, or other means of reducing the object code to human
 *	readable form is prohibited by the license agreement under which
 *	this code is provided to the user or company in possession of this
 *	copy.
 *	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *	Government is subject to restrictions as set forth in subparagraph
 *	(c)(1)(ii) of the Rights in Technical Data and Computer Software
 *	clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *	NASA FAR Supplement.
 *
 * 1.5 91/10/21
 */

/*
 *	This file has all definitions needed by the compiler frontends.
 */

#ifndef cb_frontend_h_INCLUDED
#define	cb_frontend_h_INCLUDED

#include <stdio.h>

#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif


#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif


/*
 * The flag characters used to mark up nodes and focus items
 */
#define CB_NODE_MARK_L_ARGS	'a'
#define CB_NODE_MARK_U_ARGS	'A'
#define CB_NODE_MARK_L_CLASS	'c'
#define CB_NODE_MARK_U_CLASS	'C'
#define CB_NODE_MARK_L_FILE	'f'
#define CB_NODE_MARK_U_FILE	'F'
#define CB_NODE_MARK_L_FN_NAME	'n'
#define CB_NODE_MARK_U_FN_NAME	'N'
#define CB_NODE_MARK_L_SCOPE	's'
#define CB_NODE_MARK_U_SCOPE	'S'
#define CB_NODE_MARK_L_TYPE	't'
#define CB_NODE_MARK_U_TYPE	'T'

#define CB_NODE_MARK_DELIMITER	'#'
#define CB_NODE_MARK_L_END	'e'
#define CB_NODE_MARK_U_END	'E'
#define CB_NODE_MARK_L_IGNORE	'i'
#define CB_NODE_MARK_U_IGNORE	'I'

/*
 * Some definitions for dealing with C++ templates
 */
/* Last line number for synthetic focus ranges. Should be decremented */
#define CB_TEMPLATE_FOCUS_BASE	0x1ffff
/* printf style template for suppying filename and line number for */
/* template source locations. We also need to define semtag & filter. */
/* The format is "\177<template name> <definition filename> <line number>" */
#define CB_TEMPLATE_FOCUS_SRC	"\177%s %s %d"





#define cb_enter_tag_get_value(rec) ((rec)->name_ref.semtag)



typedef struct Cb_enter_state_tag	*Cb_enter_state, Cb_enter_state_rec;
typedef	union  Cb_semtab_if_tag		*Cb_semtab_if, Cb_semtab_if_rec;
typedef	struct Cb_line_id_tag		*Cb_line_id, Cb_line_id_rec;
typedef	struct Cb_line_id_chunk_tag	*Cb_line_id_chunk, Cb_line_id_chunk_rec;
typedef	struct Cb_ex_aux_descr_tag	*Cb_ex_aux_descr,
						Cb_ex_aux_descr_rec;
typedef	struct Cb_ex_language_descr_tag	*Cb_ex_language_descr,
						Cb_ex_language_descr_rec;
typedef	struct Cb_ex_edge_descr_tag	*Cb_ex_edge_descr,
						Cb_ex_edge_descr_rec;


/*
 *	The .bd file semtab section
 */
/*
 * The semantic table contains one list of semantic records for each symbol
 * in the symbol table. Each record is one word (32 bits).
 * The records are structured as:
 *	Record type - 2 bits
 *	Record data - 30 bits
 * The data portion is used differently for different records.
 * The name occurance record:
 *	Line number - 18 bits
 *	Semantic tag - 12 bits
 *
 * The "cb_extended_semrec" record type is used to expand the number of record
 * type that are available. It uses the data field as follows:
 *	Second record type - 6 bits
 *	Record data - 24 bits
 */

enum Cb_semrec_size_tag {
	cb_semrec_type_width = 2,
	cb_semrec_non_type_width = 30,	/* word width -
					   cb_semrec_type_width */

	cb_semrec_semtag_width = 12,
	cb_semrec_line_number_width = 18,

	cb_semrec_extended_type_width = 6,
	cb_semrec_extended_non_type_width = 24
					/* word width -
					   cb_semrec_type_width -
					   cb_semrec_extended_type_width */
};
typedef enum Cb_semrec_size_tag		*Cb_semrec_size_ptr, Cb_semrec_size;

enum Cb_semtab_tag_tag {
	cb_semtab_tag_first_member,

	cb_name_ref_semrec = 1,
	cb_extended_semrec = 3,

	cb_semtab_tag_last_member
};
typedef enum Cb_semtab_tag_tag		*Cb_semtab_tag_ptr, Cb_semtab_tag;

enum Cb_semtab_extended_tag_tag {
	cb_semtab_extended_tag_first_member,

	cb_end2_semrec = 4,

	cb_semtab_extended_tag_last_member
};
typedef enum Cb_semtab_extended_tag_tag *Cb_semtab_extended_tag_ptr,
						Cb_semtab_extended_tag;

union Cb_semtab_if_tag {
	struct Name_ref_tag {
#ifdef CB_SWAP
		unsigned int	semtag:		cb_semrec_semtag_width;
		unsigned int	line_number:	cb_semrec_line_number_width;
		unsigned int	type:		cb_semrec_type_width;
#else
		unsigned int	type:		cb_semrec_type_width;
		unsigned int	line_number:	cb_semrec_line_number_width;
		unsigned int	semtag:		cb_semrec_semtag_width;
#endif
	} name_ref;
	struct End_rec_tag {
#ifdef CB_SWAP
		unsigned int	unused:		cb_semrec_extended_non_type_width;
		unsigned int	type2:		cb_semrec_extended_type_width;
		unsigned int	type:		cb_semrec_type_width;
#else
		unsigned int	type:		cb_semrec_type_width;
		unsigned int	type2:		cb_semrec_extended_type_width;
		unsigned int	unused:		cb_semrec_extended_non_type_width;
#endif
	} end;
	struct Extended_rec_tag {
#ifdef CB_SWAP
		unsigned int	unused:		cb_semrec_extended_non_type_width;
		unsigned int	type2:		cb_semrec_extended_type_width;
		unsigned int	type:		cb_semrec_type_width;
#else
		unsigned int	type:		cb_semrec_type_width;
		unsigned int	type2:		cb_semrec_extended_type_width;
		unsigned int	unused:		cb_semrec_extended_non_type_width;
#endif
	} extended;
	int swap;
};

/*
 *	The .cb file line_id section
 */
struct Cb_line_id_tag {
#ifdef CB_SWAP
	unsigned int	hash : 19;	/* Line hash value */
	unsigned int	is_inactive : 1; /* Is ifdefd out */
	unsigned int	length : 12;	/* Line length (exclude '\n') */
#else
	unsigned int	length : 12;	/* Line length (exclude '\n') */
	unsigned int	is_inactive : 1; /* Is ifdefd out */
	unsigned int	hash : 19;	/* Line hash value */
#endif
};

/*
 *	The compiler builds an array of Cb_line_id_chunk.
 */
struct Cb_line_id_chunk_tag {
	Cb_line_id	chunk;
	int		size;
};



struct Cb_ex_aux_descr_tag {
	char		*name;
	int		semtag;
	short		record_size;
	void		*focus_item_stack;
	void		(*focus)();
	void		*(*node)();
	void		(*detail)();
};

struct Cb_ex_language_descr_tag {
	char			*name;
	Cb_ex_aux_descr		descr;
	int			major_version;
	int			minor_version;
	void			(*dump)();
	char			*quick_filter;
	Cb_ex_aux_descr		src_descr;
	Cb_ex_aux_descr		obj_descr;
	Cb_ex_aux_descr		dir_descr;
	Cb_ex_edge_descr	src_src_descr;
	Cb_ex_edge_descr	obj_src_descr;
};

struct Cb_ex_edge_descr_tag {
	char		*name;
	int		semtag;
	short		record_size;
	void		(*edge)();
};




extern	int			cb_flag;


PORT_EXTERN(void                cb_enter_start_sb_dump(PORT_0ARG));
PORT_EXTERN(void		cb_callback_write_stab(PORT_1ARG(char*)));


PORT_EXTERN(void                cb_enter_start_sb_dump(PORT_0ARG));
PORT_EXTERN(void                cb_enter_end_sb_dump(PORT_0ARG));
PORT_EXTERN(Cb_enter_state	cb_enter_start2(PORT_2ARG(int*,
							  Cb_ex_language_descr)));
PORT_EXTERN(void		cb_enter_pop_state(PORT_1ARG(Cb_enter_state)));
PORT_EXTERN(void		cb_enter_push_file2(PORT_8ARG(char*,
							      int,
							      int,
							      Cb_ex_aux_descr,
							      Cb_ex_aux_descr,
							      Cb_ex_aux_descr,
							      Cb_ex_edge_descr,
							      Cb_ex_edge_descr)));
PORT_EXTERN(void		cb_enter_pop_file(PORT_0ARG));
PORT_EXTERN(Cb_semtab_if	cb_enter_symbol(PORT_3ARG(char*,
							  int,
							  unsigned)));
PORT_EXTERN(Cb_semtab_if	cb_enter_symbol_in_file(PORT_4ARG(char*,
								  int,
								  unsigned,
								  int)));
PORT_EXTERN(Cb_semtab_if	cb_enter_unique_symbol(PORT_3ARG(char*,
								 int,
								 unsigned int)));
PORT_EXTERN(void		cb_enter_line_id_block(PORT_2ARG(Cb_line_id,
								 int)));
PORT_EXTERN(void		cb_enter_inactive_lines(PORT_2ARG(int, int)));
PORT_EXTERN(void		cb_enter_pound_line_seen2(PORT_2ARG(char*,
								     int)));
PORT_EXTERN(void		cb_enter_case_was_folded(PORT_0ARG));
PORT_EXTERN(void		cb_enter_set_multiple(PORT_0ARG));
PORT_EXTERN(void		cb_enter_adjust_tag(PORT_3ARG(int,
							      Cb_semtab_if,
							      unsigned)));
PORT_EXTERN(void		cb_enter_adjust_tag2(PORT_2ARG(Cb_semtab_if,
							       unsigned int)));
PORT_EXTERN(void		cb_enter_focus_item(PORT_4ARG(char *,
							      int,
							      int,
							      Cb_ex_aux_descr)));
PORT_EXTERN(void		cb_enter_focus_item2(PORT_5ARG(char *,
							       int,
							       int,
							       Cb_ex_aux_descr,
							       int)));
PORT_EXTERN(void		cb_enter_focus_item_start(PORT_3ARG(char*,
								    int,
								    Cb_ex_aux_descr)));
PORT_EXTERN(void		cb_enter_focus_item_start2(PORT_4ARG(char*,
								     int,
								     Cb_ex_aux_descr,
								     int)));
PORT_EXTERN(void		cb_enter_focus_item_end(PORT_2ARG(int,
								  Cb_ex_aux_descr)));
PORT_EXTERN(void		cb_enter_graph_edge(PORT_6ARG(char *,
							      Cb_ex_aux_descr,
							      char *,
							      Cb_ex_aux_descr,
							      Cb_ex_edge_descr,
							      int)));
PORT_EXTERN(void		cb_enter_graph_edge2(PORT_7ARG(char *,
							       Cb_ex_aux_descr,
							       char *,
							       Cb_ex_aux_descr,
							       Cb_ex_edge_descr,
							       int,
							       int)));
PORT_EXTERN(void		cb_enter_view_detail(PORT_4ARG(char *,
							       int,
							       Cb_ex_aux_descr,
							       ...)));
#endif
