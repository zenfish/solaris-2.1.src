/*
 *
 * mp_s_arg.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_arg.h>
#include <stdlib.h>
#include <string.h>
#include <util/tt_enumname.h>
#include <util/tt_xdr_utils.h>

/* 
 * Returns 1 if 'this' is equal to arg where equality is determined by
 * comparing the mode, type, and value of both arguments. Values are
 * comparable because XDR encodes the same values to the same XDR string.
 */
//Commented out because its not used anywhere. RFM 10/25/90
//int _Tt_arg::
//is_equal(_Tt_arg_ptr &arg)
//{
//	// Comparing args works because XDR is defined as always
//	// padding with zeroes.
//	return (_mode == arg->_mode &&
//		_type == arg->_type &&
//		_data_type == arg->_data_type &&
//		(_data_type==INT && _data_int==arg->_data_int ||
//		 _data_type==STRING && _data_string==arg->_data_string));
//}

/* 
 * Returns 1 if 'this', which must be a pattern arg, matches
 * the given arg, which must be a message arg.  Matching is
 * less restrictive than equality, since the following exceptions
 * apply:
 * 1) If the pattern type is ANY, it matches any type in the message.
 * 2) If the message type is ANY, it matches any type in the pattern.
 *    [Somehow, the pattern type should get into the message, but
 *     I don't know how yet.]
 * 3) If the pattern value is not set, it matches any value in the
 *    message.
 */
int _Tt_arg::
is_match(_Tt_arg_ptr &arg)
{
	// Comparing args works because XDR is defined as always
	// padding with zeroes.


	// match modes

	if (_mode != arg->_mode) {
		return 0;
	}

	// match types

	if (_type == "ALL") {
		;		// pattern ALL matches everything
	} else if (arg->_type == "ALL") {
		;		// message ALL matches everything
	} else if (_type != arg->_type) {
		return 0;	// types mismatched
	}

	// match values

	if (_data_type == UNSET) {
		;		// pattern unset value matches everything
	} else if (_data_type != arg->_data_type ||
		   (_data_type==INT && _data_int!=arg->_data_int) ||
		   (_data_type==STRING && _data_string!=arg->_data_string)){
		return 0;	// pattern value mismatched
	}

	// everything matches

	return 1;
}
