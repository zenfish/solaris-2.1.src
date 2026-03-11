/*
 *
 * tt_new.cc
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 * 
 * This is the _Tt_new class.
 */

#include <stdlib.h>
#include <stdio.h>
#include <util/tt_new.h>

void *_Tt_allocated::
operator new(size_t s)
{
	return (void *)malloc(s);
}

void _Tt_allocated::
operator  delete(void *p)
{
	free((char *)p);
}

_Tt_new::
_Tt_new()
{
	_refcount_ = 0;
}

_Tt_new::
~_Tt_new()
{
}

bool_t _Tt_new::
xdr(XDR * /* xdrs */)
{
	fprintf(stderr,"libtt error: _Tt_new::xdr called\n");
	abort();
	return 0;
}
