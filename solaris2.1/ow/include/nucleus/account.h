/*
 * @(#)account.h 24.4 91/06/20 SMI
 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * Definitions for server memory accounting
 * of non-core allocations.
 */

#ifndef	_account_h
#define _account_h

#include <palloc/memaccount.h>

enum accounting_type {
    name_data,
    name_overhead,
    name_hash,
    estack_data,
    ostack_data,
    dstack_data,
    parse_buffer,
    interest_backptr,
    save_set,
    event_cons_cell,
    x_resource,
    x_resource_overhead,
    x_property,
    x_atom,
    x_window_optional,
    x_io_buffer,
    x_client,
    num_accounting_types		/* must be last */
};

extern unsigned		interpreter_family;

#endif /* _account_h */
