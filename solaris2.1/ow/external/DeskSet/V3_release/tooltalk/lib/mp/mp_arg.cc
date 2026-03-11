/*
 * Tool Talk Message Passer (MP) - mp_arg.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Implementation of the _Tt_arg & _Tt_arg_list classes representing
 * arguments to a method or a procedure.
 */
#include <mp/mp_global.h>
#include <mp/mp_arg.h>
#include <stdlib.h>
#include <string.h>
#include <util/tt_enumname.h>
#include <util/tt_xdr_utils.h>


/* 
 * Construct a _Tt_arg with everything zeroed out
 */
_Tt_arg::
_Tt_arg()
{
	_mode = TT_MODE_UNDEFINED;
	_type = (char *)0;
	_matched_type = (char *)0;
	_name = (char *)0;
	_data_type = UNSET;
	_data_int = 0;
	_data_string = (char *)0;
}

/*
 * Copy constructor for _Tt_args.
 */
_Tt_arg::
_Tt_arg(_Tt_arg &a)
{
	_mode = a._mode;
	_type = a._type;
	_matched_type = a._matched_type;
	_name = a._name;
	_data_type = a._data_type;
	_data_int = a._data_int;
	_data_string = a._data_string;
}

/*
 * Copy the _Tt_arg pointed to by a _Tt_arg_ptr.
 */
_Tt_arg::
_Tt_arg(_Tt_arg_ptr &p)
{
	_mode = p->_mode;
	_type = p->_type;
	_matched_type = (char *)0;
	_name = p->_name;
	_data_type = p->_data_type;
	_data_int = p->_data_int;
	_data_string = p->_data_string;
}

_Tt_arg::
_Tt_arg(_Tt_string &t)
{
	_mode = TT_MODE_UNDEFINED;
	_type = t;
	_matched_type = (char *)0;
	_name = (char *)0;
	_data_type = UNSET;
	_data_int = 0;
	_data_string = (char *)0;
}

/* 
 * Constructs a _Tt_arg where the mode and type are known.
 * No valid data is yet known.
 * 
 */
_Tt_arg::
_Tt_arg(Tt_mode m, _Tt_string &t)
{
	_mode = m;
	_type = t;
	_matched_type = (char *)0;
	_data_type = UNSET;
	_data_int = 0;
	_data_string = (char *)0;
}


/* 
 * Destroys any memory associated with _Tt_arg
 */
_Tt_arg::
~_Tt_arg()
{
	// Do we really need to do this? Won't C++ call the destructor
	// for all the _Tt_strings anyway?
	_type = (char *)0;
	_data_string = (char *)0;
}


/* 
 * Sets the data associated with this arg as an integer
 */
Tt_status _Tt_arg::
set_data_int(int i)
{
	_data_type = INT;
	_data_int = i;
	return TT_OK;
}


/* 
 * Sets the data associated with this arg as a byte string
 */ 
Tt_status _Tt_arg::
set_data_string(_Tt_string &s)
{
	_data_type = STRING;
	_data_string = s;
	return TT_OK;
}


_Tt_string & _Tt_arg::
type()
{
	if (_type=="ANY") {
		return _matched_type;
	} else {
		return _type;
	}
}


/* 
 * Obtain the data for this arg as an int.
 * Return TT_ERR_NUM if the value is a string.
 */
Tt_status _Tt_arg::
data_int(int &i)
{
	if (_data_type != INT) return TT_ERR_NUM;
	i = _data_int;
	return TT_OK;
}

/* 
 * Obtain the data for this arg as a string.
 * Return TT_ERR_POINTER if the value is an int.
 */
Tt_status _Tt_arg::
data_string(_Tt_string &s)
{
	if (_data_type != STRING) return TT_ERR_POINTER;
	s = _data_string;
	return TT_OK;
}

/* 
 * Prints out a _Tt_arg. Mainly used for debugging purposes only.
 */
void _Tt_arg::
print(FILE *fs) const
{
	fprintf(fs, "\t\t(ARG: <%s ", _tt_enumname(_mode));
	_type.print(fs);

	if (_name.len() > 0) {
		fputs(" ", fs);
		_name.print(fs);
		fputs(">)\n", fs);
	} else if (_data_type==INT) {
		fprintf(fs, "> %d)\n", _data_int);
	} else {
		fprintf(fs,"> ",fs);
		_data_string->print(fs);
		fprintf(fs, ")\n");
	}
}	


/* 
 * XDR encodes and decodes a _Tt_arg object. Returns 1 if successful and
 * 0 otherwise. 
 */
bool_t _Tt_arg::
xdr(XDR *xdrs)
{
	if (! xdr_int(xdrs, (int *)&_mode)) {
		return(0);
	}
	if (! _type.xdr(xdrs)) {
		return(0);
	}
	if (! _matched_type.xdr(xdrs)) {
		return(0);
	}
	if (! _name.xdr(xdrs)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_data_type)) {
		return(0);
	}
	if (_data_type==INT) {
		if (! xdr_int(xdrs, &_data_int)) {
			return(0);
		}
	} else {		
		if (! _data_string.xdr(xdrs)) {
			return(0);
		}
	}
	return(1);
}

/*
 * update_value is used when merging a reply with the original message.
 * The value cells of this arg are updated with the value cells in the
 * given arg.
 */
Tt_status _Tt_arg::
update_value(_Tt_arg_ptr &x)
{
	_data_type = x->_data_type;
	_data_int = x->_data_int;
	_data_string = x->_data_string;
	return TT_OK;
}

/* 
 * Wrapper whose only purpose is to invoke the xdr method on the given
 * pointer. 
 */
bool_t
tt_xdr_arg(XDR *xdrs, _Tt_arg_ptr *ptr)
{
	return((*ptr)->xdr(xdrs));
}


/* 
 * XDR encodes and decodes a list of _Tt_arg objects. p is assumed to
 * point to the list on which to append/get the objects.
 */
bool_t
tt_xdr_arg_list(XDR *xdrs, _Tt_arg_list_ptr *p)
{
	return((*p).xdr(xdrs)); 
}


void 
_tt_arg_print(FILE *fs, const _Tt_object *obj)
{
	((_Tt_arg *)obj)->print(fs);
}
