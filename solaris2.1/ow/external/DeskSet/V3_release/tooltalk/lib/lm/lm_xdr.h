/*
 *
 * lm_xdr.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _LS_XDR_H
#define _LS_XDR_H

#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <util/tt_string.h>
#include <lm/link.h>

int _ls_xdr_encode(xdrproc_t xdr_fn, void *data, _Tt_string &xdata);
int _ls_xdr_decode(xdrproc_t xdr_fn, void *data, _Tt_string xdata);
bool_t _ls_xdr_node_list(XDR *xdrs, _Tt_string_list_ptr *nodes);
bool_t _ls_xdr_changes(XDR *xdrs, _Ls_link_change_list_ptr *changes);

#endif /* LS_XDR_H */
