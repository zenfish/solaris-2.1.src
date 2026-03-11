/*
 *
 * lm_xdr.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <lm/lm_xdr.h>
#include <lm/link.h>
#include <util/tt_xdr_utils.h>
/* 
 * Encode data into a Tt_string
 */
int
_ls_xdr_encode(xdrproc_t xdr_fn, void *data, _Tt_string &xdata)
{
	unsigned long	datasize;
	XDR		xdrs;

	if (!(datasize = tt_xdr_sizeof(xdr_fn, (char *)data))) {
		return 0;
	}
	_Tt_string s((int)datasize);
	// create an in-memory xdr stream
	xdrmem_create(&xdrs, (char *)s, (u_int)datasize, XDR_ENCODE);
	// encode the data
	if (! (*xdr_fn)(&xdrs, (caddr_t *)data)) {
		return 0;
	}
	xdata = s;
	return 1;
}

/* 
 * Decode data from a _Tt_string
 */
int
_ls_xdr_decode(xdrproc_t xdr_fn, void *data, _Tt_string xdata)
{
	char	*encoded = (char *)xdata;
	XDR	xdrs;

	xdrmem_create(&xdrs, encoded, (u_int)xdata.len(), XDR_DECODE);
	if (! (*xdr_fn)(&xdrs, (caddr_t *)data)) {
		return 0;
	}
	return 1;
}

/* 
 * XDR encode or decode a node list as a string list
 */
bool_t
_ls_xdr_node_list(XDR *xdrs, _Tt_string_list_ptr *nodes)
{
	return nodes->xdr(xdrs);
}

/* 
 * XDR encode or decode a list of changes
 */
bool_t
_ls_xdr_changes(XDR *xdrs, _Ls_link_change_list_ptr *changes)
{
	return changes->xdr(xdrs);
}
