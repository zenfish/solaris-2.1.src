/*
 *
 * ttdbck.h
 *
 * ToolTalk 1.0 spec data base inspect and repair tool global declarations
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _TTDBCK_H
#define _TTDBCK_H

#include "spec.h"
#include "options_tt.h"
#include "dm/dm.h"
#include "mp/mp_typedb.h"

extern char *progname;			// from argv[0]
extern Spec_list_ptr specs_to_repair;
extern _Tt_dbref_ptr *dbref_under_repair_ptr;
extern _Tt_typedb_ptr *tdb_ptr;
extern Dbck_specoptions *opts;

#define TYPE_PROP_NAME "_NODE_TYPE"

#endif /* _TTDBCK_H */
