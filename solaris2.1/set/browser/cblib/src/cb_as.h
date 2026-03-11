/* LINTLIBRARY */

/*	@(#)cb_as.h 1.13 91/03/06 */

/*
 *	Copyright (c) 1989,1990 Sun Microsystems, Inc.  All Rights Reserved.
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


#ifndef cb_as_h_INCLUDED
#define	cb_as_h_INCLUDED


/*
 * This must be included before any references to the macro SYSV
 */
#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif

#ifndef cb_cb_h_INCLUDED
#include "cb_cb.h"
#endif

#ifndef cb_enter_h_INCLUDED
#include "cb_enter.h"
#endif

#ifndef cb_libc_h_INCLUDED
#include "cb_libc.h"
#endif

#define CB_LINE_ID_MAX	100


extern	int			cb_as_hidden;
extern	int			cb_as_lineno;
extern	int			cb_as_using_cpp;
extern	Cb_line_id		cb_as_line_ids;
extern	Cb_line_id		cb_as_next_line_id;


#endif
