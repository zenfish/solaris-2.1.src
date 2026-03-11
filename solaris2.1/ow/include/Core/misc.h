/*
 * @(#)misc.h 24.1 90/08/06
 */

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*
 * misc.h
 * Definitions for general server memory accounting
 * of non-core allocations.
 */

#ifndef _misc_h
#define _misc_h

enum misc_accounting_type {
    font_overhead,
    cachedfont,		
    num_misc_account_types	/* must be last */
};

extern unsigned		misc_family;

#endif /* _misc_h */
