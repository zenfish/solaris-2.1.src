/*
 * tt_c.cc
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * Implementation of ToolTalk C API routines called directly from
 * integrated applications.
 * 
 * Currently (April 4, 1990) these routines just turn around and call
 * the corresponding _tt_<name> routines defined in mp_api.h.  Before
 * shipping, these routines need to get changed to use dlopen() and
 * friends to conditionally dynamically load the real tt library.
 */

#include "tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"

caddr_t 
tt_malloc(size_t s)
{
	return _tt_malloc(s);
}

void 
tt_free(caddr_t p)
{
	_tt_free(p);
	return;
}

int 
tt_mark(void)
{
	return _tt_mark();
}

void 
tt_release(int mark)
{
	_tt_release(mark);
	return;
}

char           *
tt_status_message(Tt_status ttrc)
{
	return _tt_status_message(ttrc);
}

Tt_status
tt_pointer_error(void *pointer)
{
	return _tt_pointer_error(pointer);
}

Tt_status
tt_int_error(int return_val)
{
	return _tt_int_error(return_val);
}


void *
tt_error_pointer(Tt_status s)
{
	return _tt_error_pointer(s);
}

int
tt_error_int(Tt_status s)
{
	return _tt_error_int(s);
}

Tt_message
tt_pnotice_create(Tt_scope scope, const char *op)
{
	return _tt_pnotice_create(scope, op);
}

Tt_message
tt_prequest_create(Tt_scope scope, const char *op)
{
	return _tt_prequest_create(scope, op);
}

Tt_message
tt_onotice_create(const char *objid, const char *op)
{
	return _tt_onotice_create(objid, op);
}

Tt_message
tt_orequest_create(const char *objid, const char *op)
{
	return _tt_orequest_create(objid, op);
}

