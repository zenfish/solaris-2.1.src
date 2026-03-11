/* LINTLIBRARY */
#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif

#ident SW_HDR_IDENT(cb_lang_name.h 15.4 92/03/02)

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

#ifndef cb_lang_name_h_INCLUDED
#define	cb_lang_name_h_INCLUDED

#ifndef array_h_INCLUDED
#include "array.h"
#endif

#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif


#define	CB_LANG_NAME_SIZE	32

typedef char				Cb_lang_name[CB_LANG_NAME_SIZE];
typedef	struct Cb_lang_tag		*Cb_lang, Cb_lang_rec;

/*
 *	This is used to represent a language.
 */
enum Cb_grepable_tag {
	cb_grepable_first_member,

	cb_dont_know_grepable,
	cb_is_grepable,
	cb_is_not_grepable,

	cb_grepable_last_member
};
typedef enum Cb_grepable_tag		*Cb_grepable_ptr, Cb_grepable;

struct Cb_lang_tag {
	char		*name;		/* Unique language name string */
	short		lnum;		/* Language number (or -1) */
	short		major_version;
	short		minor_version;
	short		active;
	Cb_grepable	grepable;
};

extern	Array		cb_lang_list;

PORT_EXTERN(Cb_lang	cb_lang_create(PORT_1ARG(char*)));
PORT_EXTERN(void	cb_lang_flush());

#endif
