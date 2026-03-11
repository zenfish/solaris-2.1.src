/* LINTLIBRARY */
#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif

#ident SW_HDR_IDENT(cb_rw.h 15.8 92/03/02)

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

#ifndef cb_rw_h_INCLUDED
#define	cb_rw_h_INCLUDED

#ifndef FILE
#include <stdio.h>
#endif

#ifndef cb_cb_h_INCLUDED
#include "cb_cb.h"
#endif

#ifndef cb_directory_h_INCLUDED
#include "cb_directory.h"
#endif

#ifndef cb_ex_aux_h_INCLUDED
#include "cb_ex_aux.h"
#endif

#ifndef cb_frontend_h_INCLUDED
#include "cb_frontend.h"
#endif

#ifndef cb_lang_name_h_INCLUDED
#include "cb_lang_name.h"
#endif

#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif

#ifndef hash_h_INCLUDED
#include "hash.h"
#endif

#define CB_MAX_LINENO                   0x7fffffff

typedef	struct Cb_file_tag		*Cb_file, Cb_file_rec;
typedef struct Cb_read_refd_tag		*Cb_read_refd, Cb_read_refd_rec;
typedef struct Cb_read_symtab_tag	*Cb_read_symtab, Cb_read_symtab_rec;
typedef struct Cb_read_semtab_tag	*Cb_read_semtab, Cb_read_semtab_rec;
typedef struct Cb_read_foc_unit_tag	*Cb_read_foc_unit,Cb_read_foc_unit_rec;
typedef struct Cb_read_local_sym_tag    *Cb_read_local_sym,Cb_read_local_sym_rec;
typedef struct Cb_read_line_id_tag	*Cb_read_line_id, Cb_read_line_id_rec;
typedef struct Cb_read_edge_tag		*Cb_read_edge, Cb_read_edge_rec;
typedef	struct Cb_file_read_tag		*Cb_file_read, Cb_file_read_rec;
typedef struct Cb_one_refd_tag		*Cb_one_refd, Cb_one_refd_rec;
typedef	struct Cb_file_write_tag	*Cb_file_write, Cb_file_write_rec;
typedef struct Cb_saved_focus_tag       *Cb_saved_focus, Cb_saved_focus_rec;

/*
 *	This struct is used to represent .cb files.
 *	It contains the name of the .cb file and it's associated
 *	object and source files.
 */
struct Cb_file_tag {
	Cb_directory	directory;	/* Directory containing cb file */
	char		*sub_dir;	/* Partition with file */
	unsigned int	hash_value;	/* Hash value for file */
	char		*cb_file_name;	/* The string of the .cb file name */
	time_t		cb_file_timestamp; /* Timestamp of .cb file */
	int		size;		/* Size of the .cb file */
	Cb_src_file_im_rec src;		/* The source file described */
	char		*base_name;	/* Source file wo path */
	Cb_saved_focus  saved_focus;    /* Saved focus for save&restore */
	Array		focus;		/* Array(Cb_focus) */
	int             focus_complete; /* Flag used in 2-step focus process */
	int             foc_bit_v_len;  /* Focus bit vector length */
	unsigned int    line_range_map; /* Line # to focus range map offset */
	Array		funcs;		/* Array(Cb_func) */
	Array		refd_files;	/* Array of cb_files */
	Cb_lang		lang;		/* Language in .cb file */
	Cb_source_type	source_type;
	Cb_file_read	file_read;	/* Open file read object (or NULL) */
	Cb_heap		heap;
	Cb_file		unique;		/* Unique (base_name, hash) file obj */
	unsigned int	fnum : 16;	/* File number (used for writing) */
	unsigned int	needed : 1;	/* TRUE => needed in new qref file */
	unsigned int	dir : 1;	/* File is in directory listing */
	unsigned int	quickref : 1;	/* File is in quickref file */
	unsigned int	table : 1;	/* File is in quickref table */
	unsigned int	old : 1;	/* File is old */
	unsigned int	refd_focus : 1;	/* Did we do this file yet? */
	unsigned int	local : 1;	/* File is local to index file */
	unsigned int	pending_delete : 1; /* File is .pd file */
};

/*
 * Helper structs for the file read struct
 */
struct Cb_read_refd_tag {
	Cb_refd_file_if	next;
	Cb_refd_file_if	last;
#ifdef CB_SWAP
	int		swapped;
#endif
};

struct Cb_read_symtab_tag {
	Cb_symtab_if	next;
	Cb_symtab_if	last;
#ifdef CB_SWAP
	short		swapped;
#endif
};

struct Cb_read_semtab_tag {
	Cb_semtab_if	first;
	Cb_semtab_if	next;
#ifdef CB_SWAP
	char		*swapped;
#endif
};

struct Cb_read_foc_unit_tag {
	Cb_foc_range_if	last;
	Cb_foc_range_if	next;
};

struct Cb_read_line_id_tag {
	Cb_line_id	next;
	Cb_line_id	last;
#ifdef CB_SWAP
	int		swapped;
#endif
};

struct Cb_read_edge_tag {
	Cb_edge_if	last;
	Cb_edge_if	next;
};


struct Cb_read_local_sym_tag {
	char            *last;
	char       	*next;
};

struct Cb_saved_focus_tag {
        /* save each of the "three pieces" constituting the focus info */
        Array           focus;
	int             focus_complete;
	unsigned int    refd_focus : 1;
};

/*
 *	This struct corresponds to FILE from stdio.
 *	It is returned from cb_read_open and passed to the reader routines.
 */
struct Cb_file_read_tag {
	Cb_file			cb_file;
	short			fd;
	char			*buffer;
	unsigned short          *line_range_map;
	Cb_header		header;
	Cb_heap			heap;

	/*
	 * Fields used when stepping thru the various sections
	 */
	Cb_read_refd_rec	refd;
	Cb_read_symtab_rec	symtab;
	Cb_read_semtab_rec	semtab;
	Cb_read_foc_unit_rec    foc_unit;
	Cb_read_local_sym_rec   local_sym;
	Cb_read_edge_rec	edge;
	Cb_read_line_id_rec	line_id;
};



/*
 *	This struct represents one included file, with the linenumber
 *	of the line of the #include (or whatever) statement.
 */
struct Cb_one_refd_tag {
	char		*src_name;
	unsigned	hash_value;
	int		line_number;	/* Of the #include statement */
};

/*
 *	This struct corresponds to a .cb file for a source or header file
 *	for writing purposes. Used by the compiler to collect info
 *	about one source file.
 *	We need to save the source file string name until after we
 *	have collected all the data for the file. Only then do we know the
 *	hash value so we can construct the .cb file name.
 */
struct Cb_file_write_tag {
	Cb_file		cb_file;	/* Filled in at write time */
	Cb_src_file_im_rec src;		/* As given by cpp/ccom */
	short		relative;	/* The path was relative */
	unsigned int	hashs[(int)cb_section_id_last_member];
	Cb_heap		heap;		/* To allocate memory from */
	Hash		symtab;		/* Symbol => Cb_symtab_im */
	Array		refd_files;	/* Array of Cb_one_refd */
	Array		referenced_from;/* Array of Cb_one_refd */
	Array		inactive_list;	/* (Start, End) pairs */
	Array		line_id_chunks;	/* Array of Cb_line_id_chunk */
	Array		symtab_list;	/* List of symbols to output */
	Array		symrec_list;	/* List of corresponding symrec's */
	int		symtab_size;
	Hash            foc_unit_syms;  /* Symbol locations for focus units */
	char            *current_symloc;/* Offset of symbol being written */
	int		stack_depth;
	int		next_semtab_slot;
	FILE		*fd;
	Cb_header_rec	header;
	int		file_number;	/* Unique file number */
	void		*aux_handle;
	Cb_ex_language_descr language;
	Cb_source_type	top_source_type;
};

#endif
