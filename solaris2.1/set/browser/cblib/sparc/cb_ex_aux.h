/* LINTLIBRARY */

#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif
#ident SW_HDR_IDENT(cb_ex_aux.h 15.9 92/03/02)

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
 */




#ifndef cb_ex_aux_h_INCLUDED
#define	cb_ex_aux_h_INCLUDED

#include <stdio.h>

#ifndef array_h_INCLUDED
#include "array.h"
#endif

#ifndef cb_frontend_h_INCLUDED
#include "cb_frontend.h"
#endif

#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif

#ifndef hash_h_INCLUDED
#include "hash.h"
#endif





typedef struct Cb_focus_aux_tag         *Cb_focus_aux, Cb_focus_aux_rec;
typedef struct Cb_focus_range_def_tag   *Cb_focus_range_def, 
                                                Cb_focus_range_def_rec;
typedef struct Cb_edge_tag         	*Cb_edge, Cb_edge_rec;



/* 
 * the language-independent portion of language aux structures
 * used in cb_write_one_focus_range
 */
struct Cb_focus_aux_tag {
	Cb_ex_aux_descr	descr;
	int		semtag;
	Array           focus_range_defs;   /* of Cb_focus_range_def */
	int		record_offset;
};

struct Cb_focus_range_def_tag {
	int		start_lineno;
	int		end_lineno;
};

struct Cb_edge_tag {
	Cb_ex_edge_descr	descr;
	int			semtag;
	int			lineno;
	Cb_focus_aux		from_node;
	Cb_focus_aux		to_node;
};


PORT_EXTERN(void	*cb_aux_record(PORT_4ARG(Hash*, char*, int, Cb_heap)));
PORT_EXTERN(void	*cb_edge_record(PORT_3ARG(Array*, int, Cb_heap)));
PORT_EXTERN(void        *cb_focus_range_record(PORT_2ARG(Array *, Cb_heap)));


#endif
