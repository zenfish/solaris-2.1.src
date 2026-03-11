/*
 *
 * lsdbck.h
 *
 * ToolTalk 1.0 link data base inlinkt and repair tool global declarations
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _LSDBCK_H
#define _LSDBCK_H

#include "link.h"
#include "options_ls.h"
#include "dm/dm.h"
#include "mp/mp_typedb.h"

extern char *progname;			// from argv[0]
extern Link_list_ptr links_to_repair;
extern Dbck_linkoptions *opts;

#define TYPE_PROP_NAME "_NODE_TYPE"

#endif /* _LSDBCK_H */
