/*
 *
 * tt_int_rec.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <util/tt_int_rec.h>

_Tt_int_rec::
_Tt_int_rec()
{
}


_Tt_int_rec::
_Tt_int_rec(int v)
{
	val = v;
}


_Tt_int_rec::
~_Tt_int_rec()
{
}



void _Tt_int_rec::
print(FILE *fs) const
{
	fprintf(fs,"%d ", val);
}


bool_t _Tt_int_rec::
xdr(XDR *xdrs)
{
	return(xdr_int(xdrs, &val));
}

implement_list_of(_Tt_int_rec)

_Tt_pid_t_rec::
_Tt_pid_t_rec()
{
}


_Tt_pid_t_rec::
_Tt_pid_t_rec(pid_t v)
{
	val = v;
}


_Tt_pid_t_rec::
~_Tt_pid_t_rec()
{
}



void _Tt_pid_t_rec::
print(FILE *fs) const
{
	fprintf(fs,"%d ", val);
}


bool_t _Tt_pid_t_rec::
xdr(XDR *xdrs)
{
#if defined(SVR4)
	return(xdr_long(xdrs, &val));
#else
	return(xdr_int(xdrs, &val));
#endif /* SVR4 */
}

implement_list_of(_Tt_pid_t_rec)
