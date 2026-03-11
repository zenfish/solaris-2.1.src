/*
 * Copyright (c) 1988, Sun Microsystems, Inc.  All Rights Reserved.
 * Sun considers its source code as an unpublished, proprietary
 * trade secret, and it is available only under strict license
 * provisions.  This copyright notice is placed here only to protect
 * Sun in the event the source is deemed a published work.  Dissassembly,
 * decompilation, or other means of reducing the object code to human
 * readable form is prohibited by the license agreement under which
 * this code is provided to the user or company in possession of this
 * copy.

 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
 * Government is subject to restrictions as set forth in subparagraph 
 * (c)(1)(ii) of the Rights in Technical Data and Computer Software 
 * clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
 * NASA FAR Supplement.
 */

#ifndef _NSE_H
#define _NSE_H

/*
 * Useful macros
 */
#define	STRDUP(str)		strcpy(malloc(strlen(str) + 1), str)
#define NEW(type)		((type) calloc(sizeof(struct type), 1))

/*
 * Names of shell environment variables with special
 * meanings.
 */
#define	NSE_ENV			"NSE_ENV"
#define	NSE_DEP			"NSE_DEP"
#define	SUNPRO_DEPENDENCIES	"SUNPRO_DEPENDENCIES"

/*
 * File names
 */
#define	DEPINFO			".nse_depinfo"
#define	DEPINFO_LOCK		".nse_depinfo.lock"
#define	MAKE_STATE		".make.state"
#define	MAKE_STATE_LOCK		".make.state.lock"

/*
 * Info for make to do a tfs push of the .make.state and
 * .nsedepinfo files.  This will become obsolete shortly.
 */
#define VARIANT_ENV         	"NSE_VARIANT"
#define TFS_PUSH            	"/usr/nse/bin/tfs_push"
#define TFS_PUSH_LEN        	8
#define RT_SOURCE_NAME      	"Shared_Source"

/*
 * Linked list of strings - used to keep lists of names
 * of directories or files.
 */
typedef	struct	Stritem		*Stritem;
typedef	struct	Stritem		Stritem_rec;

struct	Stritem {
	char		*str;			/* The string */
	Stritem		next;			/* Linked list */
};

char		*getenv();
char		*strcpy();
char		*index();
char		*file_lock();

#endif
