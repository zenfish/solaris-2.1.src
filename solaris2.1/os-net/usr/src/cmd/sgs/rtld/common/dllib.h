/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)dllib.h	1.7	92/07/14 SMI"

#ifndef	_DLLIB_DOT_H
#define	_DLLIB_DOT_H

#include "rtld.h"

/*
 * Information for dlopen, dlsym, dlclose on libraries linked by rtld.
 * Each shared object referred to in a dlopen call has an associated
 * dl_object structure.  For each such structure there is a list of
 * the link objects dependent on that shared object.
 */
#define	DL_MAGIC	0x580331
#define	DL_CIGAM	0x830504

typedef struct dl_obj {
	long		dl_magic;	/* DL_MAGIC */
	struct lm_list *dl_lmps;	/* list of dependent libraries */
	long		dl_refcnt;	/* count of dlopen invocations */
	long		dl_id;		/* id for this dlopen invocation */
	struct dl_obj  *dl_next;	/* for free dlp list maintenance */
	long		dl_cigam;	/* DL_CIGAM */
}Dl_obj;

#endif
