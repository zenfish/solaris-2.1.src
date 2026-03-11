/*
 *
 * mp_s_session_prop.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_mp.h>
#include <mp/mp_rpc.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_xdr_functions.h>

Tt_status _Tt_session::
s_setprop(_Tt_string prop, _Tt_string val)
{
	_Tt_session_prop_list_cursor propc(_properties);
	while (propc.next()) {
		if (propc->_name == prop) {
			// found the property
			_Tt_string_list_cursor valp(propc->_values);
			// remove all of the existing values
			while (valp.next()) {
				valp.remove();
			}
			// append the new value
			propc->_values->append(val);
			break;
		}
	}
	if (!propc.is_valid()) {
		// we didn't find the property, so add it
		_properties->append(_Tt_session_prop_ptr
				    (new _Tt_session_prop(prop, val)));
	}
	return TT_OK;
}

Tt_status _Tt_session::
s_addprop(_Tt_string prop, _Tt_string val)
{
	_Tt_session_prop_list_cursor propc(_properties);
	while (propc.next()) {
		if (propc->_name == prop) {
			// found the property
			// append the new value
			propc->_values->append(val);
			break;
		}
	}
	if (!propc.is_valid()) {
		// we didn't find the property, so add it
		_properties->append(_Tt_session_prop_ptr
				    (new _Tt_session_prop(prop, val)));
	}
	return TT_OK;
}


Tt_status _Tt_session::
s_getprop(_Tt_string prop, int i, _Tt_string &value)
{
	_Tt_session_prop_list_cursor propc(_properties);

	while (propc.next()) {
		if (propc->_name == prop) {
			// found the property
			if (i >= propc->_values->count()) {
				return TT_ERR_NUM;
			} else {
				value = (*propc->_values)[i];
			}
			break;
		}
	}
	if (!propc.is_valid()) {
		// we didn't find the property
		return TT_ERR_PROPNAME;
	} else {
		return TT_OK;
	}
}


Tt_status _Tt_session::
s_propcount(_Tt_string prop, int &cnt)
{
	_Tt_session_prop_list_cursor propc(_properties);
	while (propc.next()) {
		if (propc->_name == prop) {
			// found the property
			cnt = propc->_values->count();
			return TT_OK;
		}
	}
	// we didn't find the property
	return TT_ERR_PROPNAME;
}


Tt_status _Tt_session::
s_propname(int i, _Tt_string &prop)
{
	if (i >= _properties->count()) {
		return TT_ERR_NUM;
	}
	prop = (*_properties)[i]->_name;
	return TT_OK;
}


Tt_status _Tt_session::
s_propnames_count(int &cnt)
{
	cnt = _properties->count();
	return TT_OK;
}
