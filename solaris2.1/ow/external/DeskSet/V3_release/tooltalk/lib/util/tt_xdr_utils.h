/*
 *
 * tt_xdr_utils.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef TT_XDR_UTILS_H
#define TT_XDR_UTILS_H

unsigned long	tt_xdr_sizeof(xdrproc_t f, void *data);
XDR		*tt_xdr_size_stream();

#endif				/*  TT_XDR_UTILS_H */
