/*
 *
 * api_xdr.h
 *
 * XDR routines for datatypes visible at the API level.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _API_XDR_H
#define _API_XDR_H

#include <stdio.h>
#include <rpc/types.h>
#include <util/tt_rpc_xdr.h>

bool_t	_tt_xdr_cstring_list(XDR *xdrs, char ***ar);

#endif /* _API_XDR_H */
