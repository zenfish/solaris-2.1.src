#ifndef lint 
static char sccsid[] = "@(#)memaccount.c 23.2 90/07/12 SMI";
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * memaccount.c
 *	Memory usage accounting data.
 *
 *	This file defines the variables used by the memory
 *	accounting mechanism.
 */

#include <palloc/memaccount.h>

Family		family_list[MAXFAMILIES];
unsigned	num_families = 0;
